// livefeed is a local, read-only consumer of the DsKVM pull slot.
// Its only output is a DSAV stream on stdout and counters on stderr.
package main

import (
	"context"
	"encoding/binary"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"os/signal"
	"regexp"
	"strings"
	"syscall"
	"time"

	"dskvm.link/fixture"
	"dskvm.link/proto"
)

const (
	endpoint  = "127.0.0.1:80"
	origin    = "http://" + endpoint
	configDir = "/overlay/aitvbox/ipkvm"
)

var (
	errConfig  = errors.New("local session unavailable")
	errBusy    = errors.New("recording, replay, push or pull slot already in use")
	errStatus  = errors.New("incomplete local media status")
	errStream  = errors.New("local live stream interrupted or invalid")
	errOutput  = errors.New("DSAV output unavailable")
	sessionKey = regexp.MustCompile(`^[A-Za-z0-9_-]{24,128}$`)
	pullKey    = regexp.MustCompile(`^[A-Za-z0-9_-]{43}$`)
)

// SaveConfig atomically publishes mode 0600 files in this private directory.
// Refuse a symlink, a replacement between checks or a malformed cookie.
func session() (string, error) {
	if os.Geteuid() != 0 {
		return "", errConfig
	}
	d, err := os.Lstat(configDir)
	if err != nil || !d.IsDir() || d.Mode().Perm() != 0700 {
		return "", errConfig
	}
	path := configDir + "/config.json"
	st, err := os.Lstat(path)
	if err != nil || !st.Mode().IsRegular() || st.Mode().Perm() != 0600 || st.Size() > 2<<20 {
		return "", errConfig
	}
	f, err := os.Open(path)
	if err != nil {
		return "", errConfig
	}
	defer f.Close()
	cur, err := f.Stat()
	if err != nil || !os.SameFile(st, cur) || cur.Mode().Perm() != 0600 {
		return "", errConfig
	}
	b, err := io.ReadAll(io.LimitReader(f, (2<<20)+1))
	defer clear(b)
	var cfg struct {
		Token string `json:"local_auth_token"`
	}
	if err != nil || len(b) > 2<<20 || json.Unmarshal(b, &cfg) != nil || !sessionKey.MatchString(cfg.Token) {
		return "", errConfig
	}
	return cfg.Token, nil
}

func localClient() *http.Client {
	return &http.Client{
		CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse },
		Transport: &http.Transport{
			// No environment proxy, automatic decompression, redirects or DNS.
			DialContext: func(ctx context.Context, network, addr string) (net.Conn, error) {
				if network != "tcp" || addr != endpoint {
					return nil, errStatus
				}
				return (&net.Dialer{Timeout: 2 * time.Second}).DialContext(ctx, "tcp4", endpoint)
			},
			DisableCompression: true, ResponseHeaderTimeout: 9 * time.Second,
			MaxResponseHeaderBytes: 32 << 10,
		},
	}
}

// Only the status and grant requests carry the session cookie. Never forward
// a response body, error text, URL parameter or credential to logs.
func control(ctx context.Context, c *http.Client, cookie, path string, out any) error {
	ctx, cancel := context.WithTimeout(ctx, 3*time.Second)
	defer cancel()
	method := http.MethodGet
	var body io.Reader
	switch path {
	case "/api/media/status", "/api/replay/status":
	case "/api/media/grant":
		method = http.MethodPost
		body = strings.NewReader(`{"Audio":true}`)
	default:
		return errStatus
	}
	req, err := http.NewRequestWithContext(ctx, method, origin+path, body)
	if err != nil {
		return errStatus
	}
	req.AddCookie(&http.Cookie{Name: "authToken", Value: cookie})
	if method == http.MethodPost {
		req.Header.Set("Content-Type", "application/json")
		req.Header.Set("Origin", origin)
		req.Header.Set("X-DsKVM-Action", "media-grant")
	}
	resp, err := c.Do(req)
	if err != nil {
		return errors.New("local control unavailable")
	}
	defer resp.Body.Close()
	if resp.StatusCode != http.StatusOK {
		return fmt.Errorf("local control HTTP %d", resp.StatusCode)
	}
	b, err := io.ReadAll(io.LimitReader(resp.Body, (256<<10)+1))
	defer clear(b)
	if err != nil || len(b) > 256<<10 || json.Unmarshal(b, out) != nil {
		return errStatus
	}
	return nil
}

func open(ctx context.Context, c *http.Client, cookie string) (io.ReadCloser, error) {
	if !sessionKey.MatchString(cookie) {
		return nil, errConfig
	}
	var replay struct{ Active, Saving *bool }
	var m struct {
		Record struct{ Active, Stopping *bool }
		Stream struct {
			Active, Waiting *bool
			Push            struct{ Active *bool }
		}
	}
	if err := control(ctx, c, cookie, "/api/replay/status", &replay); err != nil {
		return nil, err
	}
	if err := control(ctx, c, cookie, "/api/media/status", &m); err != nil {
		return nil, err
	}
	for _, b := range []*bool{replay.Active, replay.Saving, m.Record.Active, m.Record.Stopping, m.Stream.Active, m.Stream.Waiting, m.Stream.Push.Active} {
		if b == nil {
			return nil, errStatus
		}
		if *b {
			return nil, errBusy
		}
	}
	var grant struct{ Token string }
	if err := control(ctx, c, cookie, "/api/media/grant", &grant); err != nil {
		return nil, err
	}
	if !pullKey.MatchString(grant.Token) {
		return nil, errStatus
	}
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, origin+"/api/media/live.mp4", nil)
	if err != nil {
		return nil, errStream
	}
	req.Header.Set("Authorization", "Bearer "+grant.Token)
	resp, err := c.Do(req)
	if err != nil {
		return nil, errStream
	}
	if resp.StatusCode != http.StatusOK || strings.SplitN(resp.Header.Get("Content-Type"), ";", 2)[0] != "video/mp4" {
		resp.Body.Close()
		return nil, fmt.Errorf("pull rejected or invalid type, HTTP %d", resp.StatusCode)
	}
	// Closing this response cancels only our own pull. A global revoke could
	// terminate a newer viewer after an HTTP error or session timeout.
	return resp.Body, nil
}

type feed struct {
	out, log      io.Writer
	pace          bool
	seq           [3]uint32
	idr           uint32
	last          uint64
	start, report time.Time
}

func (f *feed) stats() {
	fmt.Fprintf(f.log, "livefeed video=%d audio=%d idr=%d pts_us=%d\n", f.seq[proto.Video], f.seq[proto.Audio], f.idr, f.last)
}
func (f *feed) emit(ctx context.Context, p proto.Frame) error {
	if ctx.Err() != nil {
		return ctx.Err()
	}
	if (p.Kind != proto.Video && p.Kind != proto.Audio) || p.Seq != f.seq[p.Kind] || p.PTS < f.last || p.PTS > 12*3600*1000000 {
		return errStream
	}
	if f.start.IsZero() {
		if p.Kind != proto.Video || !p.IDR || p.PTS != 0 {
			return errStream
		}
		f.start = time.Now()
	}
	if f.pace {
		if delay := time.Until(f.start.Add(time.Duration(p.PTS) * time.Microsecond)); delay > 0 {
			t := time.NewTimer(delay)
			select {
			case <-t.C:
			case <-ctx.Done():
				t.Stop()
				return ctx.Err()
			}
		}
	}
	h := [24]byte{'D', 'S', 'A', 'V', proto.Version, byte(p.Kind)}
	if p.IDR {
		h[6] = 1
	}
	binary.BigEndian.PutUint32(h[8:12], p.Seq+1)
	binary.BigEndian.PutUint64(h[12:20], p.PTS)
	binary.BigEndian.PutUint32(h[20:], uint32(len(p.Data)))
	for _, b := range [][]byte{h[:], p.Data} {
		if n, err := f.out.Write(b); err != nil || n != len(b) {
			return errOutput
		}
	}
	f.seq[p.Kind]++
	if p.IDR {
		f.idr++
	}
	f.last = p.PTS
	if time.Since(f.report) >= 2*time.Second {
		f.stats()
		f.report = time.Now()
	}
	return nil
}
func (f *feed) stream(ctx context.Context, r io.Reader) error {
	defer f.stats()
	err := fixture.Read(r, func(p proto.Frame) error { return f.emit(ctx, p) })
	if errors.Is(err, errOutput) {
		return errOutput
	}
	if ctx.Err() != nil {
		return ctx.Err()
	}
	if err != nil || f.seq[proto.Video] == 0 {
		return errStream
	}
	return nil
}

func run(ctx context.Context, pace bool) error {
	st, err := os.Stdout.Stat()
	if err != nil || st.Mode()&(os.ModeNamedPipe|os.ModeSocket) == 0 {
		return errOutput
	}
	token, err := session()
	if err != nil {
		return err
	}
	c := localClient()
	defer c.CloseIdleConnections()
	r, err := open(ctx, c, token)
	if err != nil {
		return err
	}
	defer r.Close()
	return (&feed{out: os.Stdout, log: os.Stderr, pace: pace}).stream(ctx, r)
}
func main() {
	seconds := flag.Int("seconds", 3600, "upper bound for this pull, 1..3600 seconds")
	pace := flag.Bool("pace", true, "pace fragmented MP4 by the shared presentation clock")
	flag.Parse()
	if flag.NArg() != 0 || *seconds < 1 || *seconds > 3600 {
		fmt.Fprintln(os.Stderr, "usage: livefeed [-seconds 1..3600] [-pace=false] | sender")
		os.Exit(2)
	}
	parent, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer stop()
	ctx, cancel := context.WithTimeout(parent, time.Duration(*seconds)*time.Second)
	defer cancel()
	done := make(chan error, 1)
	go func() { done <- run(ctx, *pace) }()
	select {
	case err := <-done:
		if err != nil && ctx.Err() == nil {
			fmt.Fprintln(os.Stderr, "livefeed:", err)
			os.Exit(1)
		}
	case <-ctx.Done():
		// A blocked pipe reader must not keep a pull alive beyond its lease.
		select {
		case <-done:
		case <-time.After(200 * time.Millisecond):
		}
	}
}
