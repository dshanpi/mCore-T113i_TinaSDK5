// Package fixture streams recordings written by DsKVM 122.3's replay.Movie.
// This is deliberately not a general MP4 demuxer. It accepts IP-only AVC
// with four-byte NAL lengths and optional stereo Opus in 20 ms packets.
package fixture

import (
	"encoding/binary"
	"errors"
	"io"
	"sort"

	"dskvm.link/proto"
)

var be = binary.BigEndian
var malformed = errors.New("invalid or unsupported DsKVM 122.3 recording")

type reader struct {
	prefix []byte
	audio  bool
	seq    [3]uint32
	end    [3]uint64 // native track ticks, 1 MHz and 48 kHz
	queue  []proto.Frame
	bytes  int
	last   uint64
}

func header(r io.Reader) (string, int, error) {
	var b [8]byte
	if _, err := io.ReadFull(r, b[:]); err != nil {
		return "", 0, err
	}
	n := be.Uint32(b[:4])
	if n < 8 || n > 5<<20 {
		return "", 0, malformed
	}
	return string(b[4:]), int(n) - 8, nil
}

func boxes(b []byte, visit func(string, []byte) error) error {
	for len(b) > 0 {
		if len(b) < 8 {
			return malformed
		}
		size := be.Uint32(b)
		if size < 8 || uint64(size) > uint64(len(b)) {
			return malformed
		}
		if err := visit(string(b[4:8]), b[8:size]); err != nil {
			return err
		}
		b = b[size:]
	}
	return nil
}

func (s *reader) init(b []byte, depth int) error {
	if depth > 10 {
		return malformed
	}
	return boxes(b, func(kind string, data []byte) error {
		switch kind {
		case "trak", "mdia", "minf", "stbl":
			return s.init(data, depth+1)
		case "stsd", "avc1", "Opus":
			skip := 8
			if kind == "avc1" {
				skip = 78
			}
			if kind == "Opus" {
				skip = 28
			}
			if len(data) < skip {
				return malformed
			}
			return s.init(data[skip:], depth+1)
		case "dOps":
			if len(data) != 11 || data[0] != 0 || data[1] != 2 || be.Uint32(data[4:]) != 48000 || data[10] != 0 {
				return malformed
			}
			s.audio = true
		case "avcC":
			if s.prefix != nil || len(data) < 6 || data[0] != 1 || data[4]&3 != 3 || data[5]&31 != 1 {
				return malformed
			}
			data = data[6:]
			for _, typ := range []byte{7, 8} {
				if typ == 8 {
					if len(data) < 1 || data[0] != 1 {
						return malformed
					}
					data = data[1:]
				}
				if len(data) < 2 {
					return malformed
				}
				n := int(be.Uint16(data))
				data = data[2:]
				if n < 2 || n > len(data) || data[0]&31 != typ {
					return malformed
				}
				s.prefix = append(s.prefix, 0, 0, 0, 1)
				s.prefix = append(s.prefix, data[:n]...)
				data = data[n:]
			}
		}
		return nil
	})
}

// Replace each length in place. The caller allocated a private buffer for
// the sample so no emitted frame aliases a subsequent fragment.
func annexB(b []byte, key bool) error {
	idr := false
	for len(b) > 0 {
		if len(b) < 5 {
			return malformed
		}
		n := be.Uint32(b)
		if n == 0 || uint64(n) > uint64(len(b)-4) {
			return malformed
		}
		switch b[4] & 31 {
		case 5:
			idr = true
		case 1:
		default:
			return malformed
		}
		be.PutUint32(b, 1)
		b = b[4+n:]
	}
	if key != idr {
		return malformed
	}
	return nil
}

func (s *reader) traf(b []byte, r *io.LimitedReader, extent int64) error {
	var id uint32
	var base uint64
	var haveTime bool
	var tr []byte
	err := boxes(b, func(kind string, data []byte) error {
		switch kind {
		case "tfhd":
			if len(data) != 8 || be.Uint32(data) != 0x20000 || id != 0 {
				return malformed
			}
			id = be.Uint32(data[4:])
		case "tfdt":
			if len(data) != 12 || be.Uint32(data) != 0x1000000 || haveTime {
				return malformed
			}
			base = be.Uint64(data[4:])
			haveTime = true
		case "trun":
			if tr != nil {
				return malformed
			}
			tr = data
		}
		return nil
	})
	if err != nil {
		return err
	}
	if id != 1 && (id != 2 || !s.audio) || !haveTime || base < s.end[id] || base > 12*3600*1000000 ||
		len(tr) < 24 || be.Uint32(tr) != 0x701 || uint64(be.Uint32(tr[4:]))*12 != uint64(len(tr)-12) ||
		int64(be.Uint32(tr[8:])) != extent-r.N {
		return malformed
	}
	for tr = tr[12:]; len(tr) > 0; tr = tr[12:] {
		duration, n, flags := be.Uint32(tr), be.Uint32(tr[4:]), be.Uint32(tr[8:])
		if n == 0 || int64(n) > r.N || duration == 0 {
			return malformed
		}
		frame := proto.Frame{Kind: proto.Kind(id), PTS: base, Seq: s.seq[id]}
		var prefix []byte
		if id == 2 {
			if duration != 960 || n > 1200 || flags != 0x02000000 {
				return malformed
			}
			frame.PTS = base * 1000 / 48
		} else {
			frame.IDR = flags == 0x02000000
			if !frame.IDR && (flags != 0x01010000 || s.seq[id] == 0) {
				return malformed
			}
			if frame.IDR {
				prefix = s.prefix
			}
			if int(n) > proto.MaxVideoSize-len(prefix) {
				return malformed
			}
		}
		s.bytes += len(prefix) + int(n)
		if len(s.queue) >= 768 || s.bytes > 12<<20 {
			return malformed
		}
		frame.Data = make([]byte, len(prefix)+int(n))
		copy(frame.Data, prefix)
		data := frame.Data[len(prefix):]
		if _, err := io.ReadFull(r, data); err != nil {
			return io.ErrUnexpectedEOF
		}
		if id == 1 {
			if err := annexB(data, frame.IDR); err != nil {
				return err
			}
		}
		s.queue = append(s.queue, frame)
		base += uint64(duration)
		s.seq[id]++
	}
	s.end[id] = base
	return nil
}

func (s *reader) drain(emit func(proto.Frame) error, final bool) error {
	// Opus PTS accounts for the preceding 20 ms capture period. A following
	// fragment can contain audio earlier than the previous fragment's last
	// video frame. Hold the overlap, but bound it during a long audio outage.
	limit := s.end[1]
	if s.audio {
		limit = min(limit, s.end[2]*1000/48)
		if s.end[1] > 250000 {
			limit = max(limit, s.end[1]-250000)
		}
	}
	sort.Slice(s.queue, func(i, j int) bool {
		a, b := s.queue[i], s.queue[j]
		if a.PTS != b.PTS {
			return a.PTS < b.PTS
		}
		return a.Kind < b.Kind
	})
	i := 0
	for i < len(s.queue) && (final || s.queue[i].PTS < limit) {
		f := s.queue[i]
		if f.PTS < s.last {
			return malformed
		}
		if err := emit(f); err != nil {
			return err
		}
		s.last = f.PTS
		s.bytes -= len(f.Data)
		i++
	}
	left := copy(s.queue, s.queue[i:])
	clear(s.queue[left:])
	s.queue = s.queue[:left]
	return nil
}

// Read emits frames in presentation order. Each track starts at sequence
// zero. PTS is in microseconds. emit owns the data and may stop by returning
// an error. Only the current box table and a bounded frame window are kept.
func Read(r io.Reader, emit func(proto.Frame) error) error {
	if r == nil || emit == nil {
		return malformed
	}
	var s reader
	for _, want := range []string{"ftyp", "moov"} {
		tag, n, err := header(r)
		if err != nil {
			return err
		}
		if tag != want || n > 256<<10 {
			return malformed
		}
		b := make([]byte, n)
		if _, err = io.ReadFull(r, b); err != nil {
			return io.ErrUnexpectedEOF
		}
		if tag == "moov" {
			if err = s.init(b, 0); err != nil {
				return err
			}
		}
	}
	if s.prefix == nil {
		return malformed
	}
	for {
		tag, n, err := header(r)
		if err == io.EOF {
			if s.seq[1] == 0 || s.audio && s.seq[2] == 0 {
				return malformed
			}
			return s.drain(emit, true)
		}
		if err != nil {
			return err
		}
		if tag != "moof" || n > 64<<10 {
			return malformed
		}
		b := make([]byte, n)
		if _, err = io.ReadFull(r, b); err != nil {
			return io.ErrUnexpectedEOF
		}
		tag, size, err := header(r)
		if err != nil || tag != "mdat" {
			return malformed
		}
		data := &io.LimitedReader{R: r, N: int64(size)}
		before := s.seq[1]
		err = boxes(b, func(tag string, p []byte) error {
			if tag == "traf" {
				return s.traf(p, data, int64(n+16+size))
			}
			return nil
		})
		if err != nil {
			return err
		}
		if data.N != 0 || before == s.seq[1] {
			return malformed
		}
		if err = s.drain(emit, false); err != nil {
			return err
		}
	}
}
