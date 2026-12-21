// Package proto fragments H.264 access units and Opus packets for a
// message-oriented transport. The caller supplies protection and peer identity.
// CRC32C detects corrupt data; it provides no authentication.
//
// Version 1 uses big-endian fields and a 36-byte header:
//
//	0..3   ASCII DSAV
//	4..7   version, kind, flags (bit 0 IDR, bit 1 parity), reserved zero
//	8..11  per-kind frame sequence
//	12..19 presentation time in microseconds
//	20..23 original frame size in bytes
//	24..25 nominal data bytes per shard
//	26..27 shard index, starting at zero
//	28..31 CRC32C of the original frame
//	32..35 CRC32C of bytes 0..31 followed by payload bytes
//
// The data shard count N is ceil(size / stride). Index N carries the XOR
// of data shards 0 through N-1. The last shard has no padding on the wire.
// A one-shard frame has one duplicate-sized parity shard. Receivers never
// delay a complete frame to wait for parity.
package proto

import (
	"encoding/binary"
	"errors"
	"hash/crc32"
)

type Kind uint8

const (
	Video        Kind = 1
	Audio        Kind = 2
	HeaderSize        = 36
	MaxMTU            = 65535
	MaxVideoSize      = 4 << 20
	MaxAudioSize      = 4096
	MaxFragments      = 8192 // data shards per frame, excluding parity
	Version           = 1
	magic             = 0x44534156 // DSAV
	flagIDR           = 1
	flagXOR           = 2
)

// Seq increments once per frame, independently for each Kind, wrapping at
// 2^32. PTS is a shared microsecond clock. IDR must identify a self-contained
// decoder restart point, including any required H.264 parameter sets.
type Frame struct {
	Kind Kind
	Seq  uint32
	PTS  uint64
	IDR  bool
	Data []byte
}

var (
	ErrFrame    = errors.New("invalid media frame")
	ErrMTU      = errors.New("invalid MTU or too many fragments")
	ErrPacket   = errors.New("invalid media fragment")
	ErrChecksum = errors.New("media checksum mismatch")
	ErrConflict = errors.New("inconsistent fragments for one sequence")
	table       = crc32.MakeTable(crc32.Castagnoli)
	be          = binary.BigEndian
)

type header struct {
	kind                Kind
	idr                 bool
	seq                 uint32
	pts                 uint64
	size, stride, count int
	checksum            uint32
}

func valid(kind Kind, idr bool, n int) bool {
	return n > 0 && ((kind == Video && n <= MaxVideoSize) || (kind == Audio && !idr && n <= MaxAudioSize))
}

// CRC covers the fixed header up to the packet CRC, then the payload.
func packetCRC(p []byte) uint32 {
	return crc32.Update(crc32.Checksum(p[:32], table), table, p[HeaderSize:])
}

func xor(dst, src []byte) {
	for i, v := range src[:min(len(dst), len(src))] {
		dst[i] ^= v
	}
}

// Wire format uses big-endian integers. Every shard carries the full metadata,
// so the first data shard can be reconstructed just like any other. The XOR
// shard has index count. The last data shard is zero-padded for XOR only.
func (h header) encode(p []byte, index int) {
	be.PutUint32(p, magic)
	p[4], p[5] = Version, byte(h.kind)
	if h.idr {
		p[6] |= flagIDR
	}
	if index == h.count {
		p[6] |= flagXOR
	}
	// Byte 7 is reserved and zero in v1.
	be.PutUint32(p[8:], h.seq)
	be.PutUint64(p[12:], h.pts)
	be.PutUint32(p[20:], uint32(h.size))
	be.PutUint16(p[24:], uint16(h.stride))
	be.PutUint16(p[26:], uint16(index))
	be.PutUint32(p[28:], h.checksum)
	be.PutUint32(p[32:], packetCRC(p))
}

func decode(p []byte) (h header, index int, err error) {
	if len(p) <= HeaderSize || len(p) > MaxMTU || be.Uint32(p) != magic || p[4] != Version ||
		p[6] & ^byte(flagIDR|flagXOR) != 0 || p[7] != 0 {
		return h, 0, ErrPacket
	}
	if be.Uint32(p[32:]) != packetCRC(p) {
		return h, 0, ErrChecksum
	}
	h = header{kind: Kind(p[5]), idr: p[6]&flagIDR != 0, seq: be.Uint32(p[8:]), pts: be.Uint64(p[12:]),
		size: int(be.Uint32(p[20:])), stride: int(be.Uint16(p[24:])), checksum: be.Uint32(p[28:])}
	if !valid(h.kind, h.idr, h.size) || h.stride <= 0 || h.stride > min(h.size, MaxMTU-HeaderSize) {
		return h, 0, ErrPacket
	}
	h.count = (h.size + h.stride - 1) / h.stride
	index = int(be.Uint16(p[26:]))
	if h.count > MaxFragments || index > h.count || (index == h.count) != (p[6]&flagXOR != 0) {
		return h, 0, ErrPacket
	}
	length := h.stride
	if index == h.count-1 {
		length = h.size - index*h.stride
	}
	if len(p) != HeaderSize+length {
		return h, 0, ErrPacket
	}
	return h, index, nil
}

// Fragment returns data shards followed by one XOR shard. mtu includes this
// protocol's header but excludes any transport-specific overhead. Each result
// can be modified independently. Input Data may be reused immediately.
func Fragment(f Frame, mtu int) ([][]byte, error) {
	if !valid(f.Kind, f.IDR, len(f.Data)) {
		return nil, ErrFrame
	}
	if mtu <= HeaderSize || mtu > MaxMTU {
		return nil, ErrMTU
	}
	stride := min(mtu-HeaderSize, len(f.Data))
	count := (len(f.Data) + stride - 1) / stride
	if count > MaxFragments {
		return nil, ErrMTU
	}
	h := header{f.Kind, f.IDR, f.Seq, f.PTS, len(f.Data), stride, count, crc32.Checksum(f.Data, table)}
	out := make([][]byte, count+1)
	buf := make([]byte, len(f.Data)+stride+(count+1)*HeaderSize)
	parity := buf[len(buf)-stride:]
	for i := 0; i < count; i++ {
		chunk := f.Data[i*stride : min((i+1)*stride, len(f.Data))]
		n := HeaderSize + len(chunk)
		out[i] = buf[:n:n]
		buf = buf[n:]
		copy(out[i][HeaderSize:], chunk)
		xor(parity, chunk)
		h.encode(out[i], i)
	}
	out[count] = buf
	h.encode(buf, count)
	return out, nil
}
