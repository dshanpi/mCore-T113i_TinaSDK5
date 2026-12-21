#ifndef DSKVM_DIRECT_REPAIR_H
#define DSKVM_DIRECT_REPAIR_H

/* One ordered DSAV packet stream per process/session. The caller authenticates
 * both media and feedback before using this state. Sequence numbers start at
 * one and never wrap in a session. Callbacks run synchronously, without
 * reentry. now_ms is monotonic. A negative emit result ends this session. */
#include <stdint.h>
#include <string.h>

static int repair_emit(const unsigned char *plain, unsigned len);
static void repair_nack(uint64_t base, uint64_t mask);

enum {
    REPAIR_SLOTS = 512, REPAIR_MAX = 1420,
    REPAIR_RETRY_MS = 60, REPAIR_HOLD_MS = 295
};

/* Never regenerate the encrypted packet on a retry. A returned pointer is
 * borrowed until the next write of the same slot or a session reset. */
static struct {
    uint64_t seq;
    unsigned len;
    unsigned char wire[REPAIR_MAX];
} repair_tx[REPAIR_SLOTS];

static inline void repair_save(uint64_t seq, const unsigned char *wire, unsigned len)
{
    unsigned i = (unsigned)(seq % REPAIR_SLOTS);
    if (!seq || !wire || !len || len > REPAIR_MAX) return;
    memmove(repair_tx[i].wire, wire, len);
    repair_tx[i].len = len;
    repair_tx[i].seq = seq;
}

static inline int repair_get(uint64_t seq, const unsigned char **wire)
{
    unsigned i = (unsigned)(seq % REPAIR_SLOTS);
    if (!wire) return 0;
    *wire = NULL;
    if (!seq || repair_tx[i].seq != seq) return 0;
    *wire = repair_tx[i].wire;
    return (int)repair_tx[i].len;
}

/* lost counts expired/evicted holes; fixed counts holes filled in time,
 * including natural reordering. late includes duplicate arrivals. requested
 * counts requested packet numbers, including retries, not NACK messages. */
static uint64_t repair_lost, repair_fixed, repair_late, repair_requested;
static uint64_t repair_head, repair_high; /* retired through head, seen through high */
static int repair_stop;
struct repair_entry {
    uint64_t first, last;
    unsigned len, asked;
};
/* Metadata is kept separate to make scanning a long gap inexpensive. Each
 * sequence in (head,high] owns one slot. len == 0 means a known gap. */
static struct repair_entry repair_rx[REPAIR_SLOTS];
static unsigned char repair_buf[REPAIR_SLOTS][REPAIR_MAX];

static inline void repair_reset(void)
{
    repair_lost = repair_fixed = repair_late = repair_requested = 0;
    repair_head = repair_high = 0;
    repair_stop = 0;
    memset(repair_tx, 0, sizeof repair_tx);
    memset(repair_rx, 0, sizeof repair_rx);
    memset(repair_buf, 0, sizeof repair_buf);
}

static inline int repair_waiting(void)
{
    return !repair_stop && repair_head != repair_high;
}

/* Retire the ready prefix, skipping only expired holes or slots that the
 * next packet would overwrite. All holes get their own discovery time, even
 * behind a blocked head. A jump of arbitrary size costs at most one ring. */
static inline int repair_drain(uint64_t now_ms, uint64_t floor_seq)
{
    if (repair_stop) return repair_stop;
    while (repair_head < repair_high) {
        uint64_t seq = repair_head + 1;
        unsigned i = (unsigned)(seq % REPAIR_SLOTS);
        struct repair_entry *e = &repair_rx[i];
        if (!e->len) {
            if (seq > floor_seq && now_ms - e->first < REPAIR_HOLD_MS) break;
            ++repair_lost;
        } else {
            int rc = repair_emit(repair_buf[i], e->len);
            if (rc < 0) return repair_stop = rc;
        }
        repair_head = seq;
    }
    if (floor_seq > repair_high) {
        repair_lost += floor_seq - repair_high;
        repair_head = repair_high = floor_seq;
    }
    return 0;
}

static inline void repair_feedback(uint64_t now_ms)
{
    uint64_t base = 0, mask = 0;
    for (uint64_t s = repair_head; s < repair_high; ) {
        ++s;
        struct repair_entry *e = &repair_rx[s % REPAIR_SLOTS];
        if (e->len || (e->asked && now_ms - e->last < REPAIR_RETRY_MS)) continue;
        if (mask && s - base >= 64) {
            repair_nack(base, mask);
            mask = 0;
        }
        if (!mask) base = s;
        mask |= UINT64_C(1) << (s - base);
        e->asked = 1;
        e->last = now_ms;
        ++repair_requested;
    }
    if (mask) repair_nack(base, mask);
}

static inline int repair_tick(uint64_t now_ms)
{
    int rc = repair_drain(now_ms, 0);
    if (rc < 0) return rc;
    if (repair_waiting()) repair_feedback(now_ms);
    return 0;
}

static inline int repair_accept(uint64_t seq, const unsigned char *plain,
                                unsigned len, uint64_t now_ms)
{
    if (repair_stop) return repair_stop;
    if (!seq || !plain || !len || len > REPAIR_MAX) return repair_tick(now_ms);
    uint64_t floor_seq = seq > REPAIR_SLOTS ? seq - REPAIR_SLOTS : 0;
    /* Expire before inserting: a packet arriving at the deadline is already late.
     * Do not send any feedback until this arrival has been accounted for. */
    int rc = repair_drain(now_ms, floor_seq);
    if (rc < 0) return rc;
    unsigned i = (unsigned)(seq % REPAIR_SLOTS);
    if (seq <= repair_head || (seq <= repair_high && repair_rx[i].len)) {
        ++repair_late;
    } else if (repair_head == repair_high && seq == repair_head + 1) {
        /* Normal in-order traffic needs no per-packet copy. */
        rc = repair_emit(plain, len);
        if (rc < 0) return repair_stop = rc;
        repair_head = repair_high = seq;
        return 0;
    } else {
        if (seq > repair_high) {
            for (uint64_t s = repair_high + 1; s < seq; ++s)
                repair_rx[s % REPAIR_SLOTS] = (struct repair_entry){now_ms, 0, 0, 0};
            repair_high = seq;
        } else {
            ++repair_fixed;
        }
        memcpy(repair_buf[i], plain, len);
        repair_rx[i].len = len;
    }
    return repair_tick(now_ms);
}
#endif
