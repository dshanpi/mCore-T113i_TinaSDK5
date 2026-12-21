package proto

import (
	"bytes"
	"hash/crc32"
	"sync"
	"time"
)

const (
	// Four frames bound memory and prevent a long backlog at 60 fps.
	// A 4 MiB video AU is the hard limit, not the normal allocation.
	WindowSize     = 4
	DefaultTimeout = 30 * time.Millisecond
)

type assembly struct {
	header
	at           time.Time
	data, parity []byte
	seen         []bool
	received     int
	complete     bool
}

func (a *assembly) chunk(i int) []byte {
	return a.data[i*a.stride : min((i+1)*a.stride, a.size)]
}

func (a *assembly) add(index int, payload []byte, stats *Stats) error {
	if a.complete {
		if index < a.count {
			stats.Duplicates++
		}
		return nil
	}
	if index == a.count {
		if a.parity != nil {
			if !bytes.Equal(a.parity, payload) {
				return ErrConflict
			}
			stats.Duplicates++
			return nil
		}
		a.parity = bytes.Clone(payload)
	} else {
		dst := a.chunk(index)
		if a.seen[index] {
			if !bytes.Equal(dst, payload) {
				return ErrConflict
			}
			stats.Duplicates++
			return nil
		}
		copy(dst, payload)
		a.seen[index] = true
		a.received++
	}
	recovered := a.received != a.count
	if recovered {
		if a.parity == nil || a.received != a.count-1 {
			return nil
		}
		missing := 0
		for a.seen[missing] {
			missing++
		}
		dst := a.chunk(missing)
		copy(dst, a.parity)
		for i, present := range a.seen {
			if present {
				xor(dst, a.chunk(i))
			}
		}
	}
	if crc32.Checksum(a.data, table) != a.checksum {
		// If only the parity was bad, the true data shard can still arrive.
		a.parity = nil
		return ErrChecksum
	}
	if recovered {
		stats.Recovered++
	}
	a.complete = true
	a.seen = nil
	a.parity = nil
	return nil
}

type lane struct {
	slots                    [WindowSize]*assembly
	next                     uint32
	active, advanced, synced bool
}

// Signed deltas are valid within a half sequence space. Reset the receiver
// when pairing or restarting a sender, rather than inferring a new session.
func (l *lane) skip(next uint32, s *Stats) {
	s.Dropped += uint64(next - l.next)
	l.next = next
	l.synced = false
	l.advanced = true
	for i, a := range l.slots {
		if a != nil && a.seq-next >= WindowSize {
			l.slots[i] = nil
		}
	}
}

func (l *lane) add(h header, index int, payload []byte, now time.Time, s *Stats) error {
	if !l.active {
		l.next = h.seq
		l.active = true
	}
	d := int32(h.seq - l.next)
	if d < 0 {
		// The first P-frame may have arrived before the first IDR.
		if !l.advanced && h.idr && d > -WindowSize {
			l.next = h.seq
			for i, a := range l.slots {
				if a != nil && a.seq-l.next >= WindowSize {
					l.slots[i] = nil
				}
			}
		} else {
			// Normal data-first delivery leaves an unused parity packet.
			if index != h.count {
				s.Duplicates++
			}
			return nil
		}
	} else if d >= WindowSize {
		l.skip(h.seq-(WindowSize-1), s)
	}
	slot := h.seq % WindowSize
	a := l.slots[slot]
	if a == nil {
		a = &assembly{header: h, at: now, data: make([]byte, h.size), seen: make([]bool, h.count)}
		l.slots[slot] = a
	} else if a.header != h {
		return ErrConflict
	}
	return a.add(index, payload, s)
}

func (l *lane) drain(out []Frame, video bool, now time.Time, timeout time.Duration, s *Stats) []Frame {
	for l.active {
		slot := l.next % WindowSize
		first := l.slots[slot]
		if first != nil && first.complete && (!video || l.synced || first.idr) {
			out = append(out, Frame{first.kind, first.seq, first.pts, first.idr, first.data})
			l.slots[slot] = nil
			l.next++
			l.advanced = true
			l.synced = true
			continue
		}
		// A newer complete IDR is already usable. Do not hold it behind a
		// damaged reference chain, regardless of the missing frame's age.
		var restart uint32
		haveRestart, expired := false, false
		for _, a := range l.slots {
			if a == nil {
				continue
			}
			// A large IDR arrives as a burst of many shards. Give only that
			// restart point a second interval. Complete frames never wait.
			budget := timeout
			if a.idr && a.count >= 32 {
				budget *= 2
			}
			if now.Sub(a.at) >= budget {
				expired = true
			}
			if a.idr && a.complete && (!haveRestart || a.seq-l.next > restart-l.next) {
				restart, haveRestart = a.seq, true
			}
		}
		if haveRestart {
			l.skip(restart, s)
			continue
		}
		if expired || (video && l.advanced && !l.synced && first != nil && !first.idr) {
			l.skip(l.next+1, s)
			continue
		}
		break
	}
	return out
}

// Stats counts corrected frames, duplicate/late data fragments, skipped
// sequence numbers, and malformed fragments. It contains no media payloads.
type Stats struct {
	Recovered, Duplicates, Dropped, Invalid uint64
}

// Receiver tracks one paired stream. Its zero value uses DefaultTimeout.
// Push and Flush can be called concurrently. To preserve output order,
// serialize their calls and delivery in the same receive loop.
type Receiver struct {
	mu           sync.Mutex
	timeout      time.Duration
	video, audio lane
	stats        Stats
}

func NewReceiver(timeout time.Duration) *Receiver {
	if timeout <= 0 {
		timeout = DefaultTimeout
	}
	return &Receiver{timeout: timeout}
}

// Push consumes one fragment. Returned frames own their payload and never
// alias packet. Frames from either lane may be emitted when a gap expires.
// Process any returned frames even when the new fragment causes an error.
func (r *Receiver) Push(packet []byte, now time.Time) ([]Frame, error) {
	r.mu.Lock()
	defer r.mu.Unlock()
	out := r.drain(now)
	h, i, err := decode(packet)
	if err == nil {
		l := &r.video
		if h.kind == Audio {
			l = &r.audio
		}
		err = l.add(h, i, packet[HeaderSize:], now, &r.stats)
		out = l.drain(out, h.kind == Video, now, r.timeout, &r.stats)
	}
	if err != nil {
		r.stats.Invalid++
	}
	return out, err
}

func (r *Receiver) drain(now time.Time) []Frame {
	if r.timeout <= 0 {
		r.timeout = DefaultTimeout
	}
	out := r.video.drain(nil, true, now, r.timeout, &r.stats)
	return r.audio.drain(out, false, now, r.timeout, &r.stats)
}

// Flush advances deadlines even when no packets arrive. Use the same
// monotonic clock as Push. It never forces an incomplete frame out.
func (r *Receiver) Flush(now time.Time) []Frame {
	r.mu.Lock()
	defer r.mu.Unlock()
	return r.drain(now)
}

func (r *Receiver) NeedIDR() bool {
	r.mu.Lock()
	defer r.mu.Unlock()
	return !r.video.synced
}

func (r *Receiver) Stats() Stats {
	r.mu.Lock()
	defer r.mu.Unlock()
	return r.stats
}

// Reset clears both lanes, references and counters for a new stream.
func (r *Receiver) Reset() {
	r.mu.Lock()
	defer r.mu.Unlock()
	r.video = lane{}
	r.audio = lane{}
	r.stats = Stats{}
}
