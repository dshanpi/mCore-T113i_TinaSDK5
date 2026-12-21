/* cc -O3 -std=c99 -Wall -Wextra -Werror test_erasure.c -o test_erasure */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "erasure.h"

static uint8_t encoded[44][1372], recvbuf[44][1372], expected[44][1372];
static uint32_t seed = UINT32_C(0xe511beef);
static unsigned tests, restored, failed;

static uint32_t next_random(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void check(int ok, unsigned k, unsigned r, unsigned losses)
{
    if (ok) return;
    fprintf(stderr, "check failed: k=%u r=%u losses=%u test=%u\n", k, r, losses, tests);
    exit(1);
}

static void trial(unsigned k, unsigned r, unsigned losses, int burst)
{
    uint8_t present[44] = {0};
    unsigned order[44], n = k + r, missing = 0;
    memcpy(recvbuf, encoded, sizeof recvbuf);
    memcpy(expected, encoded, sizeof expected);
    memset(present, 1, n);
    for (unsigned i = 0; i < n; ++i) order[i] = i;
    for (unsigned i = 0; i < losses; ++i) {
        unsigned j = burst ? i : i + next_random() % (n - i);
        unsigned slot = order[j];
        order[j] = order[i];
        present[slot] = 0;
        memset(recvbuf[slot], 0xa5, 1372);
        if (slot < k) ++missing;
        if (slot >= k || losses > r) memset(expected[slot], 0xa5, 1372);
    }
    int rc = ec_recover(k, r, recvbuf, present);
    check(rc == (losses > r ? -1 : 0), k, r, losses);
    check(!memcmp(recvbuf, expected, sizeof expected), k, r, losses);
    ++tests;
    if (rc) ++failed;
    else restored += missing;
}

int main(void)
{
    clock_t start = clock();
    uint8_t present[44] = {0};
    check(ec_recover(0, 1, recvbuf, present) == -1 &&
          ec_recover(33, 1, recvbuf, present) == -1 &&
          ec_recover(32, 0, recvbuf, present) == -1 &&
          ec_recover(32, 13, recvbuf, present) == -1, 0, 0, 0);
    for (unsigned k = 1; k <= 32; ++k) {
        for (unsigned r = 1; r <= 12; ++r) {
            memset(encoded, 0x3c, sizeof encoded);
            for (unsigned i = 0; i < k; ++i)
                for (unsigned b = 0; b < 1372; ++b)
                    encoded[i][b] = (uint8_t)next_random();
            unsigned tail = next_random() % 1372;
            memset(encoded[k - 1] + tail, 0, 1372 - tail);
            memcpy(expected, encoded, sizeof expected);
            ec_encode(k, r, encoded);
            check(!memcmp(expected, encoded, k * 1372), k, r, 0);
            if (k + r < 44)
                check(!memcmp(expected[k + r], encoded[k + r], (44 - k - r) * 1372), k, r, 0);
            for (unsigned b = 0; b < 1372; ++b) {
                uint8_t sum = 0;
                for (unsigned i = 0; i < k; ++i) sum ^= encoded[i][b];
                check(encoded[k][b] == sum, k, r, 0);
            }
            for (unsigned d = 0; d <= r + 1; ++d) trial(k, r, d, 0);
            trial(k, r, r, 1);
            trial(k, r, k + r, 1);
            for (unsigned i = 0; i < 16; ++i) trial(k, r, r, 0);
        }
    }
    printf("PASS 384 profiles, %u trials, %u data slices restored, "
           "%u insufficient groups rejected unchanged, %.3f s\n",
           tests, restored, failed, (double)(clock() - start) / CLOCKS_PER_SEC);
    return 0;
}
