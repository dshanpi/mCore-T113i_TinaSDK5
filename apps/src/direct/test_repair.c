/* cc -std=c99 -O2 -Wall -Wextra -Werror test_repair.c -o test-repair */
#include "repair81.h"
#include <assert.h>
#include <stdio.h>

static uint64_t delivered[1024], bases[1024], masks[1024], fail_at;
static unsigned count, requests;

static int repair_emit(const unsigned char *p, unsigned n)
{
    uint64_t seq;
    assert(n == sizeof seq && count < 1024);
    memcpy(&seq, p, n);
    assert(!count || delivered[count-1] < seq);
    if (seq == fail_at) return -17;
    delivered[count++] = seq;
    return 0;
}

static void repair_nack(uint64_t base, uint64_t mask)
{
    assert(base && (mask & 1) && requests < 1024);
    bases[requests] = base;
    masks[requests++] = mask;
}

static void reset(void)
{
    repair_reset();
    fail_at = count = requests = 0;
    assert(!repair_waiting() && !repair_requested && !repair_lost &&
           !repair_fixed && !repair_late);
}

static int take(uint64_t seq, uint64_t now)
{
    return repair_accept(seq, (const unsigned char *)&seq, sizeof seq, now);
}

static void cache(void)
{
    const unsigned char *w;
    unsigned char buf[REPAIR_MAX+1];
    reset();
    memset(buf, 0xa5, sizeof buf);
    repair_save(0, buf, 1);
    repair_save(1, buf, 0);
    repair_save(1, NULL, 1);
    repair_save(1, buf, sizeof buf);
    assert(!repair_get(0, &w) && !w && !repair_get(1, &w) && !w);
    assert(!repair_accept(1, NULL, 1, 0) && !repair_accept(1, buf, 0, 0));
    assert(!repair_accept(1, buf, sizeof buf, 0) && !take(0, 0));
    assert(!count && !repair_waiting());
    repair_save(1, buf, REPAIR_MAX);
    buf[0] = 0x11;
    assert(!repair_get(1, NULL) && repair_get(1, &w) == REPAIR_MAX);
    assert(w[0] == 0xa5 && !memcmp(w+1, buf+1, REPAIR_MAX-1));
    repair_save(1+REPAIR_SLOTS, buf, 1);
    assert(!repair_get(1, &w) && !w);
    assert(repair_get(1+REPAIR_SLOTS, &w) == 1 && *w == 0x11);
    reset();
    assert(!repair_get(1+REPAIR_SLOTS, &w) && !w);
    puts("PASS cache copy, wrap, reset and input bounds");
}

static void reorder(void)
{
    reset();
    assert(!take(4, 0) && repair_waiting() && !count);
    assert(requests == 1 && bases[0] == 1 && masks[0] == 7);
    assert(!repair_tick(59) && requests == 1);
    assert(!repair_tick(60) && requests == 2 && masks[1] == 7);
    assert(!take(2, 61) && !take(2, 62) && !count && repair_late == 1);
    assert(!repair_tick(120) && requests == 3 && bases[2] == 1 && masks[2] == 5);
    assert(!take(3, 121) && !take(1, 122) && !repair_waiting());
    assert(count == 4 && repair_fixed == 3 && repair_requested == 8);
    for (unsigned i = 0; i < count; ++i) assert(delivered[i] == i+1);
    assert(!take(1, 123) && repair_late == 2 && !repair_lost);
    assert(!take(5, 124) && delivered[4] == 5);
    reset();
    assert(!take(130, 0) && requests == 3 && repair_requested == 129);
    assert(bases[0] == 1 && masks[0] == UINT64_MAX);
    assert(bases[1] == 65 && masks[1] == UINT64_MAX);
    assert(bases[2] == 129 && masks[2] == 1);
    puts("PASS reordering, duplicate suppression, 60 ms retry, sparse and full masks");
}

static void expiry(void)
{
    reset();
    assert(!take(5, 0) && !take(7, 5));
    assert(!take(1, 294) && count == 1 && repair_fixed == 1);
    assert(!take(2, 295) && repair_lost == 3 && repair_late == 1);
    assert(count == 2 && delivered[1] == 5 && repair_waiting());
    assert(!repair_tick(299) && count == 2 && repair_waiting());
    assert(!repair_tick(300) && count == 3 && delivered[2] == 7);
    assert(repair_lost == 4 && !repair_waiting());
    reset();
    assert(!take(2, 0) && !take(512, 1) && !take(513, 2));
    assert(count == 1 && delivered[0] == 2 && repair_lost == 1);
    assert(!take(1, 3) && repair_late == 1);
    assert(!take(UINT64_MAX, 4) && count == 3);
    assert(delivered[1] == 512 && delivered[2] == 513);
    assert(requests == 17 && bases[16] == UINT64_MAX-63);
    assert(masks[16] == UINT64_MAX/2);
    assert(!repair_tick(299) && !repair_waiting() && count == 4);
    assert(delivered[3] == UINT64_MAX && repair_lost == UINT64_MAX-4);
    assert(!take(UINT64_MAX, 300) && repair_late == 2);
    puts("PASS independent 295 ms deadlines, eviction and UINT64_MAX jump");
}

/* Drop some initial transmissions, then return requested cached bytes in
 * reverse order. Withhold selected retries to exercise expiry and continued
 * delivery across multiple ring wraps. No feedback callback reentry. */
static void roundtrip(void)
{
    const unsigned char *wire;
    unsigned dropped = 0, recovered = 0;
    reset();
    for (unsigned batch = 0; batch < 64; ++batch) {
        uint64_t first = 1 + batch * 256, now = batch * 400;
        count = requests = 0;
        for (uint64_t seq = first; seq < first+256; ++seq) {
            repair_save(seq, (const unsigned char *)&seq, sizeof seq);
            if (seq % 7 && seq % 19) assert(!take(seq, now));
            else if (!(seq % 256)) assert(!take(seq, now));
        }
        unsigned initial = requests;
        for (unsigned j = initial; j; --j) {
            for (int bit = 63; bit >= 0; --bit) {
                if (!(masks[j-1] & (UINT64_C(1) << bit))) continue;
                uint64_t seq = bases[j-1] + bit;
                assert(!(seq % 7) || !(seq % 19));
                assert(repair_get(seq, &wire) == (int)sizeof seq);
                if (seq % 5) {
                    assert(!repair_accept(seq, wire, sizeof seq, now+4));
                    ++recovered;
                }
            }
        }
        assert(!repair_tick(now+295) && !repair_waiting());
        unsigned pos = 0;
        for (uint64_t seq = first; seq < first+256; ++seq) {
            if (seq % 256 && !(seq % 5) && (!(seq % 7) || !(seq % 19))) ++dropped;
            else { assert(pos < count && delivered[pos] == seq); ++pos; }
        }
        assert(pos == count && repair_fixed == recovered && repair_lost == dropped);
    }
    assert(!repair_late && repair_requested == dropped+recovered);
    printf("PASS 16384 simulated packets, %u retransmitted, %u withheld and expired\n",
           recovered, dropped);
}

int main(void)
{
    cache();
    reorder();
    expiry();
    roundtrip();
    reset();
    fail_at = 1;
    assert(take(1, 0) == -17 && take(2, 1) == -17 && repair_tick(2) == -17);
    reset();
    fail_at = 2;
    assert(!take(2, 0) && take(1, 1) == -17 && count == 1);
    assert(!repair_waiting() && repair_tick(60) == -17 && count == 1);
    puts("PASS sticky callback errors on direct and buffered delivery");
    return 0;
}
