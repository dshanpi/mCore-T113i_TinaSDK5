package main

import (
	"bytes"
	"context"
	"encoding/binary"
	"errors"
	"io"
	"net/http"
	"strings"
	"testing"
	"time"

	"dskvm.link/proto"
)

type transport func(*http.Request) (*http.Response, error)

func (t transport) RoundTrip(r *http.Request) (*http.Response, error) { return t(r) }

const (
	fakeSession = "11111111-1111-1111-1111-111111111111"
	idle        = `{"record":{"Active":false,"Stopping":false},"stream":{"active":false,"waiting":false,"push":{"active":false}}}`
	replayIdle  = `{"active":false,"saving":false}`
)

func reply(body string) *http.Response {
	return &http.Response{StatusCode: 200, Header: make(http.Header), Body: io.NopCloser(strings.NewReader(body))}
}
func TestBusyOrUncertain(t *testing.T) {
	for _, pair := range [][2]string{
		{replayIdle, strings.Replace(idle, "Active\":false", "Active\":true", 1)},
		{replayIdle, strings.Replace(idle, "Stopping\":false", "Stopping\":true", 1)},
		{replayIdle, strings.Replace(idle, "waiting\":false", "waiting\":true", 1)},
		{replayIdle, strings.Replace(idle, "active\":false", "active\":true", 1)},
		{replayIdle, strings.Replace(idle, "push\":{\"active\":false", "push\":{\"active\":true", 1)},
		{strings.Replace(replayIdle, "false", "true", 1), idle},
		{`{"active":false,"saving":true}`, idle},
		{replayIdle, `{"record":{},"stream":{}}`},
	} {
		c := localClient()
		c.Transport = transport(func(r *http.Request) (*http.Response, error) {
			switch r.URL.Path {
			case "/api/replay/status":
				return reply(pair[0]), nil
			case "/api/media/status":
				return reply(pair[1]), nil
			default:
				t.Fatal("unexpected grant or stream")
			}
			return nil, errBusy
		})
		if _, err := open(context.Background(), c, fakeSession); err != errBusy && err != errStatus {
			t.Fatal("failed to reject", pair, err)
		}
	}
}
func TestScope(t *testing.T) {
	c := localClient()
	tr := c.Transport.(*http.Transport)
	if tr.Proxy != nil || c.CheckRedirect(nil, nil) != http.ErrUseLastResponse {
		t.Fatal("unsafe HTTP policy")
	}
	if _, err := tr.DialContext(context.Background(), "tcp", "example.invalid:80"); err == nil {
		t.Fatal("foreign dial allowed")
	}
	grant := strings.Repeat("l", 43)
	count := 0
	c.Transport = transport(func(r *http.Request) (*http.Response, error) {
		count++
		if r.URL.Host != endpoint || r.URL.Scheme != "http" || r.URL.RawQuery != "" {
			t.Fatal("unexpected target")
		}
		if count < 4 && (r.Header.Get("Cookie") != "authToken="+fakeSession || r.Header.Get("Authorization") != "") {
			t.Fatal("wrong control auth")
		}
		switch count {
		case 1:
			if r.Method != "GET" || r.URL.Path != "/api/replay/status" {
				t.Fatal("replay check")
			}
			return reply(replayIdle), nil
		case 2:
			if r.Method != "GET" || r.URL.Path != "/api/media/status" {
				t.Fatal("media check")
			}
			return reply(idle), nil
		case 3:
			b, _ := io.ReadAll(r.Body)
			if r.URL.Path != "/api/media/grant" || r.Method != "POST" || r.Header.Get("Origin") != origin || r.Host != endpoint || r.Header.Get("X-DsKVM-Action") != "media-grant" || string(b) != `{"Audio":true}` {
				t.Fatal("grant request")
			}
			return reply(`{"token":"` + grant + `"}`), nil
		case 4:
			if r.URL.Path != "/api/media/live.mp4" || r.Method != "GET" || r.Header.Get("Cookie") != "" || r.Header.Get("Authorization") != "Bearer "+grant {
				t.Fatal("pull auth")
			}
			resp := reply("mp4")
			resp.Header.Set("Content-Type", "video/mp4")
			return resp, nil
		}
		t.Fatal("unexpected request")
		return nil, errStream
	})
	body, err := open(context.Background(), c, fakeSession)
	if err != nil {
		t.Fatal(err)
	}
	body.Close()
	if count != 4 {
		t.Fatal(count)
	}
	c.Transport = transport(func(r *http.Request) (*http.Response, error) { return nil, errors.New(fakeSession) })
	if _, err = open(context.Background(), c, fakeSession); err == nil || strings.Contains(err.Error(), fakeSession) {
		t.Fatal("unsafe transport error")
	}
}

// Minimal replay.Movie fMP4 layout with one AVC IDR and one stereo Opus packet.
func fragment() []byte {
	u := func(words ...uint32) []byte {
		var out []byte
		for _, w := range words {
			out = binary.BigEndian.AppendUint32(out, w)
		}
		return out
	}
	box := func(tag string, data ...[]byte) []byte {
		b := append(u(0), tag...)
		for _, p := range data {
			b = append(b, p...)
		}
		binary.BigEndian.PutUint32(b, uint32(len(b)))
		return b
	}
	init := box("moov", box("avcC", []byte{1, 66, 0, 30, 255, 225, 0, 2, 103, 2, 1, 0, 2, 104, 3}),
		box("dOps", []byte{0, 2, 0, 0}, u(48000), []byte{0, 0, 0}))
	video := []byte{0, 0, 0, 2, 101, 7}
	audio := []byte{252, 255, 254}
	traf := func(track, offset, duration, n uint32) []byte {
		return box("traf", box("tfhd", u(0x20000, track)), box("tfdt", u(1<<24, 0, 0)),
			box("trun", u(0x701, 1, offset, duration, n, 0x02000000)))
	}
	head := func(offset uint32) []byte {
		return box("moof", traf(1, offset, 16667, uint32(len(video))), traf(2, offset+uint32(len(video)), 960, uint32(len(audio))))
	}
	return bytes.Join([][]byte{box("ftyp"), init, head(uint32(len(head(0)) + 8)), box("mdat", video, audio)}, nil)
}
func TestStreamingBeforeEOF(t *testing.T) {
	reader, writer := io.Pipe()
	defer reader.Close()
	defer writer.Close()
	var log, out bytes.Buffer
	sinkReader, sinkWriter := io.Pipe()
	defer sinkReader.Close()
	defer sinkWriter.Close()
	done := make(chan error, 1)
	f := &feed{out: sinkWriter, log: &log, pace: true}
	go func() { done <- f.stream(context.Background(), reader) }()
	go func() { _, _ = writer.Write(fragment()) }()
	ready := make(chan error, 1)
	go func() { _, err := io.CopyN(&out, sinkReader, 2*24+18+3); ready <- err }()
	select {
	case <-time.After(2 * time.Second):
		t.Fatal("demux waited for EOF")
	case err := <-ready:
		if err != nil {
			t.Fatal(err)
		}
	}
	writer.Close()
	if err := <-done; err != nil {
		t.Fatal(err)
	}
	for i, h := range [][]byte{out.Bytes()[:24], out.Bytes()[42:66]} {
		if string(h[:4]) != "DSAV" || h[4] != 1 || h[5] != byte(i+1) || h[6] != byte(1-i) || h[7] != 0 ||
			binary.BigEndian.Uint32(h[8:]) != 1 || binary.BigEndian.Uint64(h[12:]) != 0 ||
			binary.BigEndian.Uint32(h[20:]) != []uint32{18, 3}[i] {
			t.Fatal("wrong header", i)
		}
	}
	if !strings.Contains(log.String(), "video=1 audio=1 idr=1") {
		t.Fatal("counters missing")
	}
	f.out = io.Discard
	if err := f.emit(context.Background(), proto.Frame{Kind: proto.Audio, Seq: 1, PTS: 20000, Data: []byte{1}}); err != nil {
		t.Fatal(err)
	}
	if err := f.emit(context.Background(), proto.Frame{Kind: proto.Video, Seq: 1, PTS: 5000, Data: []byte{1}}); err != errStream {
		t.Fatal("nonmonotonic presentation timeline accepted")
	}
}
