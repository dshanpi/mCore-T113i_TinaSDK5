#ifndef DSKVM_DIRECT_FRAGMENTS_H
#define DSKVM_DIRECT_FRAGMENTS_H

/* One session, one caller per direction. Feed only authenticated datagrams.
 * Each part repeats the 24-byte DSAV v1 record header, followed by a
 * zero-based BE16 part index and exactly one payload slice. This compact
 * layout is distinct from the 36-byte CRC/FEC format in apps/dslink.
 * Callbacks must consume or copy their data before returning. */
#include <stdint.h>
#include <string.h>

enum {
    DSAV_RECORD_HEADER = 24, DSAV_PART_HEADER = 26,
    DSAV_MTU = 1370, DSAV_SLICE = DSAV_MTU - DSAV_PART_HEADER,
    DSAV_VIDEO_LIMIT = 4194304, DSAV_AUDIO_LIMIT = 4096,
    DSAV_PARTS_MAX = (DSAV_VIDEO_LIMIT + DSAV_SLICE - 1) / DSAV_SLICE
};

static struct {
    uint64_t video, audio, dropped_video, dropped_audio, errors;
    uint64_t sent_video, sent_audio, send_errors, duplicates, late;
} dsav_stats;

struct dsav_lane {
    uint32_t seq;
    unsigned initialized, complete, received;
    unsigned char seen[(DSAV_PARTS_MAX + 7) / 8];
};
static struct dsav_lane dsav_video_lane, dsav_audio_lane;
static unsigned char dsav_video_buf[DSAV_RECORD_HEADER + DSAV_VIDEO_LIMIT];
static unsigned char dsav_audio_buf[DSAV_RECORD_HEADER + DSAV_AUDIO_LIMIT];
static int dsav_need_idr = 1;

static inline void dsav_reset(void)
{
    memset(&dsav_video_lane, 0, sizeof(dsav_video_lane));
    memset(&dsav_audio_lane, 0, sizeof(dsav_audio_lane));
    memset(&dsav_stats, 0, sizeof(dsav_stats));
    dsav_need_idr = 1;
}

static inline uint32_t dsav_get32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

/* Caller checks that the entire header is present. The decoder accepts
 * a 52-bit microsecond PTS and separate 32-bit sequence numbers per track. */
static inline unsigned dsav_size(const unsigned char *h)
{
    if (memcmp(h, "DSAV\1", 5) || (h[5] != 1 && h[5] != 2) ||
        h[6] > (h[5] == 1) || h[7] || h[12] || (h[13] & 0xf0)) return 0;
    uint32_t n = dsav_get32(h + 20);
    return n <= (uint32_t)(h[5] == 1 ? DSAV_VIDEO_LIMIT : DSAV_AUDIO_LIMIT) ? n : 0;
}

static inline int dsav_send(const unsigned char *record, unsigned len,
                            int (*send_one)(const unsigned char *, unsigned))
{
    unsigned n;
    if (!send_one) return -1;
    if (!record || len <= DSAV_RECORD_HEADER || !(n = dsav_size(record)) ||
        n != len - DSAV_RECORD_HEADER) {
        ++dsav_stats.send_errors;
        return 0;
    }
    unsigned char part[DSAV_MTU];
    memcpy(part, record, DSAV_RECORD_HEADER);
    for (unsigned off = 0, i = 0; off < n; ++i) {
        unsigned size = n - off;
        if (size > DSAV_SLICE) size = DSAV_SLICE;
        part[24] = (unsigned char)(i >> 8);
        part[25] = (unsigned char)i;
        memcpy(part + DSAV_PART_HEADER, record + DSAV_RECORD_HEADER + off, size);
        int rc = send_one(part, DSAV_PART_HEADER + size);
        if (rc < 0) { ++dsav_stats.send_errors; return rc; }
        off += size;
    }
    if (record[5] == 1) ++dsav_stats.sent_video;
    else ++dsav_stats.sent_audio;
    return 0;
}

static inline void dsav_loss(unsigned kind, uint32_t n)
{
    if (kind == 1) {
        dsav_stats.dropped_video += n;
        dsav_need_idr = 1;
    } else dsav_stats.dropped_audio += n;
}

/* Optional end-of-session accounting for a trailing partial record.
 * Call dsav_reset() before accepting any traffic from another session. */
static inline void dsav_finish(void)
{
    if (dsav_video_lane.initialized && !dsav_video_lane.complete) dsav_loss(1, 1);
    if (dsav_audio_lane.initialized && !dsav_audio_lane.complete) dsav_loss(2, 1);
    dsav_video_lane.complete = dsav_audio_lane.complete = 1;
    dsav_need_idr = 1;
}

/* One bounded assembly per track. Parts can arrive in any order within
 * the current frame. A newer frame on that track supersedes a partial
 * predecessor immediately, so a missing part never delays a restart IDR. */
static inline int dsav_receive(const unsigned char *part, unsigned len,
                               int (*deliver)(const unsigned char *, unsigned))
{
    unsigned n;
    if (!deliver) return -1;
    if (!part || len <= DSAV_PART_HEADER || len > DSAV_MTU || !(n = dsav_size(part))) {
        ++dsav_stats.errors;
        return 0;
    }
    unsigned count = (n + DSAV_SLICE - 1) / DSAV_SLICE;
    unsigned i = ((unsigned)part[24] << 8) | part[25];
    unsigned off = i * DSAV_SLICE;
    if (i >= count || len - DSAV_PART_HEADER != (i + 1 == count ? n - off : DSAV_SLICE)) {
        ++dsav_stats.errors;
        return 0;
    }
    unsigned kind = part[5];
    struct dsav_lane *lane = kind == 1 ? &dsav_video_lane : &dsav_audio_lane;
    unsigned char *buf = kind == 1 ? dsav_video_buf : dsav_audio_buf;
    uint32_t seq = dsav_get32(part + 8);
    if (!lane->initialized || lane->seq != seq) {
        if (lane->initialized) {
            uint32_t d = seq - lane->seq;
            if (d >= UINT32_C(0x80000000)) { ++dsav_stats.late; return 0; }
            if (d > 1 || !lane->complete) dsav_loss(kind, d - lane->complete);
        }
        lane->initialized = 1;
        lane->seq = seq;
        lane->received = lane->complete = 0;
        if (kind == 1 && dsav_need_idr && !part[6]) {
            dsav_loss(1, 1);
            lane->complete = 1;
            return 0;
        }
        memset(lane->seen, 0, (count + 7) / 8);
        memcpy(buf, part, DSAV_RECORD_HEADER);
    } else if (lane->complete) {
        ++dsav_stats.duplicates;
        return 0;
    }
    unsigned char mask = (unsigned char)(1u << (i % 8));
    unsigned char *slot = &lane->seen[i / 8];
    unsigned char *dst = buf + DSAV_RECORD_HEADER + off;
    const unsigned char *src = part + DSAV_PART_HEADER;
    unsigned payload = len - DSAV_PART_HEADER;
    if (memcmp(buf, part, DSAV_RECORD_HEADER) ||
        ((*slot & mask) && memcmp(dst, src, payload))) {
        ++dsav_stats.errors;
        dsav_loss(kind, 1);
        lane->complete = 1;
        return 0;
    }
    if (*slot & mask) { ++dsav_stats.duplicates; return 0; }
    memcpy(dst, src, payload);
    *slot |= mask;
    if (++lane->received != count) return 0;
    lane->complete = 1;
    int rc = deliver(buf, DSAV_RECORD_HEADER + n);
    if (rc < 0) { dsav_loss(kind, 1); return rc; }
    if (kind == 1) { ++dsav_stats.video; dsav_need_idr = 0; }
    else ++dsav_stats.audio;
    return 0;
}
#endif
