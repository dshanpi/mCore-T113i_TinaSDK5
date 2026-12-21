package proto

import (
	"bytes"
	"errors"
	"hash/crc32"
	"math/rand"
	"reflect"
	"testing"
	"time"
)

func sample(k Kind, seq uint32, key bool, n int) Frame {
	f := Frame{Kind: k, Seq: seq, PTS: 1<<45 + uint64(seq)*16667, IDR: key, Data: make([]byte, n)}
	for i := range f.Data {
		f.Data[i] = byte(int(seq) + 17*i + 23)
	}
	return f
}
func split(t *testing.T, f Frame, mtu int) [][]byte {
	t.Helper()
	p, err := Fragment(f, mtu)
	if err != nil {
		t.Fatal(err)
	}
	for _, b := range p {
		if len(b) > mtu || len(b) <= HeaderSize {
			t.Fatal("bad packet length", len(b))
		}
	}
	return p
}
func push(t *testing.T, r *Receiver, at time.Time, packets ...[]byte) []Frame {
	t.Helper()
	var out []Frame
	for _, p := range packets {
		frames, err := r.Push(p, at)
		if err != nil {
			t.Fatal(err)
		}
		out = append(out, frames...)
	}
	return out
}
func check(t *testing.T, got []Frame, want ...Frame) {
	t.Helper()
	if !reflect.DeepEqual(got, want) {
		var ids []uint32
		for _, f := range got {
			ids = append(ids, f.Seq)
		}
		t.Fatalf("wrong payload or order: got %v, expected %d frames", ids, len(want))
	}
}

func TestSingleLossAndReorder(t *testing.T) {
	rng := rand.New(rand.NewSource(41))
	for _, k := range []Kind{Video, Audio} {
		for _, n := range []int{1, 19, 20, 21, 40, 41, 71, 121, 257} {
			frame := sample(k, 731, k == Video, n)
			parts := split(t, frame, HeaderSize+20)
			for missing := -1; missing < len(parts); missing++ {
				var wire [][]byte
				for i, p := range parts {
					if missing != i {
						wire = append(wire, p, p)
					}
				}
				rng.Shuffle(len(wire), func(i, j int) { wire[i], wire[j] = wire[j], wire[i] })
				r := NewReceiver(0)
				check(t, push(t, r, time.Time{}, wire...), frame)
				if missing >= 0 && missing < len(parts)-1 && r.Stats().Recovered != 1 {
					t.Fatal("failed to correct", missing)
				}
				if missing == len(parts)-1 && r.Stats().Recovered != 0 {
					t.Fatal("parity-only loss")
				}
				if r.Stats().Dropped != 0 || r.Stats().Invalid != 0 {
					t.Fatal(r.Stats())
				}
			}
		}
	}
}

func TestDecodeWithoutParityAndBufferOwnership(t *testing.T) {
	at := time.Unix(777, 0)
	r := &Receiver{}
	in := sample(Video, 991, true, 7111)
	parts := split(t, in, 1196)
	clear(in.Data)
	for _, p := range parts[:len(parts)-2] {
		check(t, push(t, r, at, p))
		clear(p)
	}
	last := parts[len(parts)-2]
	out := push(t, r, at, last)
	clear(last)
	check(t, out, sample(Video, 991, true, 7111))
	check(t, push(t, r, at, parts[len(parts)-1]))
	if r.NeedIDR() || r.Stats() != (Stats{}) {
		t.Fatal("normal parity counted as loss", r.Stats())
	}
}

func TestVideoReferenceAndAudioIsolation(t *testing.T) {
	r := NewReceiver(30 * time.Millisecond)
	t0 := time.Unix(42, 0)
	ms := func(n int) time.Time { return t0.Add(time.Duration(n) * time.Millisecond) }
	v := func(seq uint32, key bool) Frame { return sample(Video, seq, key, 144) }
	a := func(seq uint32) Frame { return sample(Audio, seq, false, 34) }
	send := func(n int, f Frame) []Frame { return push(t, r, ms(n), split(t, f, 80)...) }
	if !r.NeedIDR() {
		t.Fatal("must wait for first IDR")
	}
	check(t, send(0, v(8, false)))
	check(t, send(2, v(7, true)), v(7, true), v(8, false))
	damaged := split(t, v(9, false), 80)
	check(t, push(t, r, ms(3), damaged[2:]...)) // two data shards lost
	check(t, send(5, v(10, false)))
	check(t, send(6, a(50)), a(50))
	check(t, send(7, a(52)))
	check(t, send(8, a(51)), a(51), a(52))
	check(t, r.Flush(ms(32)))
	if r.NeedIDR() {
		t.Fatal("reference missed before its deadline")
	}
	check(t, r.Flush(ms(33)))
	if !r.NeedIDR() || r.Stats().Dropped != 2 {
		t.Fatal("damaged GOP retained", r.Stats())
	}
	check(t, push(t, r, ms(34), damaged[:2]...))
	check(t, send(35, v(11, false)))
	check(t, send(36, a(54)))
	check(t, send(37, v(12, true)), v(12, true))
	check(t, r.Flush(ms(66)), a(54))
	if r.NeedIDR() {
		t.Fatal("audio gap invalidated video")
	}
	check(t, send(67, v(13, false)), v(13, false))
}

func TestRestartWindowAndWrap(t *testing.T) {
	r := NewReceiver(20 * time.Millisecond)
	now := time.Unix(1, 0)
	v := func(seq uint32, key bool) Frame { return sample(Video, seq, key, 84) }
	send := func(f Frame) []Frame { return push(t, r, now, split(t, f, 65)...) }
	const max = ^uint32(0)
	check(t, send(v(max-1, true)), v(max-1, true))
	check(t, send(v(0, false)))
	check(t, send(v(max, false)), v(max, false), v(0, false))
	check(t, send(v(2, false)))
	check(t, send(v(3, true)), v(3, true)) // no need to wait for missing seq 1
	check(t, send(v(1, true)))             // stale IDR must not rewind
	for i := uint32(4); i < 1000; i++ {
		check(t, push(t, r, now, split(t, v(i, false), 65)[0]))
	}
	if !r.NeedIDR() {
		t.Fatal("window overrun must require a restart")
	}
	check(t, send(v(1000, true)), v(1000, true))
	r.Reset()
	if r.Stats() != (Stats{}) || !r.NeedIDR() {
		t.Fatal("bad reset")
	}
	check(t, send(v(0, true)), v(0, true))
}

func TestCorruptionAndConflict(t *testing.T) {
	r := NewReceiver(time.Second)
	now := time.Unix(5, 0)
	v := sample(Video, 0, true, 129)
	p := split(t, v, 80)
	for i := 0; i < len(p[0]); i++ {
		test := bytes.Clone(p[0])
		test[i] ^= 1
		if got, err := r.Push(test, now); err == nil || len(got) != 0 {
			t.Fatal("corruption accepted", i)
		}
	}
	check(t, push(t, r, now, p[0]))
	wrong := sample(Video, 0, true, 130)
	if _, err := r.Push(split(t, wrong, 80)[1], now); !errors.Is(err, ErrConflict) {
		t.Fatal(err)
	}
	// Valid packet CRC, bad frame payload: exercise the end-to-end CRC as
	// well as eventual recovery from the original, unmodified data shard.
	badParity := bytes.Clone(p[len(p)-1])
	badParity[HeaderSize] ^= 1
	be.PutUint32(badParity[32:], packetCRC(badParity))
	check(t, push(t, r, now, p[1]))
	if _, err := r.Push(badParity, now); !errors.Is(err, ErrChecksum) {
		t.Fatal(err)
	}
	check(t, push(t, r, now, p[2]), v)
	if r.Stats().Invalid != uint64(len(p[0])+2) {
		t.Fatal(r.Stats())
	}
}

func TestBounds(t *testing.T) {
	f := sample(Video, 0, true, MaxFragments+1)
	for _, mtu := range []int{-1, HeaderSize, HeaderSize + 1, MaxMTU + 1} {
		if _, err := Fragment(f, mtu); !errors.Is(err, ErrMTU) {
			t.Fatal("mtu", mtu, err)
		}
	}
	for _, bad := range []Frame{sample(Audio, 0, true, 1), sample(Audio, 0, false, MaxAudioSize+1),
		sample(Video, 0, true, MaxVideoSize+1), sample(Video, 0, false, 0), sample(3, 0, false, 12)} {
		if _, err := Fragment(bad, 1200); !errors.Is(err, ErrFrame) {
			t.Fatal("size", len(bad.Data), err)
		}
	}
	for _, n := range []int{1, MaxVideoSize} {
		frame := sample(Video, 1, true, n)
		p := split(t, frame, MaxMTU)
		check(t, push(t, NewReceiver(0), time.Time{}, p[1:]...), frame)
	}
}

func FuzzPacket(f *testing.F) {
	p, _ := Fragment(sample(Video, 1, true, 317), 140)
	for _, part := range p {
		f.Add(part)
	}
	f.Add([]byte{})
	f.Fuzz(func(t *testing.T, b []byte) {
		if len(b) > HeaderSize && len(b) <= MaxMTU {
			b = bytes.Clone(b)
			be.PutUint32(b[32:], packetCRC(b))
		}
		r := NewReceiver(0)
		out, _ := r.Push(b, time.Time{})
		for _, frame := range out {
			if !valid(frame.Kind, frame.IDR, len(frame.Data)) || crc32.Checksum(frame.Data, table) != be.Uint32(b[28:]) {
				t.Fatal("invalid frame emitted")
			}
		}
		r.Flush(time.Time{}.Add(time.Second))
	})
}

func BenchmarkFrame(b *testing.B) {
	for _, c := range []struct {
		name string
		size int
	}{{"P-12KiB", 12 << 10}, {"IDR-200KiB", 200 << 10}} {
		b.Run(c.name, func(b *testing.B) {
			f := sample(Video, 0, true, c.size)
			r := NewReceiver(0)
			now := time.Now()
			b.ReportAllocs()
			b.SetBytes(int64(c.size))
			b.ResetTimer()
			for i := 0; i < b.N; i++ {
				f.Seq = uint32(i)
				p, err := Fragment(f, 1200)
				if err != nil {
					b.Fatal(err)
				}
				for _, shard := range p[1:] {
					if _, err = r.Push(shard, now); err != nil {
						b.Fatal(err)
					}
				}
			}
			if r.Stats().Recovered != uint64(b.N) {
				b.Fatal("incorrect recovery count")
			}
		})
	}
}
