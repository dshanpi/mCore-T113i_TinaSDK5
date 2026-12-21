#ifndef DSKVM_DIRECT_ERASURE_H
#define DSKVM_DIRECT_ERASURE_H

/* Systematic Cauchy Reed-Solomon for padded media slices, single caller.
 * Only verified, complete slices may be marked present. This code repairs
 * known erasures, not undetected corruption. No allocations or retries.
 *
 * GF(256), polynomial 0x11d. Data coordinates i=0..31 and parity
 * coordinates 32+j are disjoint. Scaling each Cauchy column by i XOR 32
 * gives a plain XOR first parity row without changing recoverability. */
#include <stdint.h>
#include <string.h>

static uint8_t ec_mul[256][256], ec_inv[256], ec_coeff[12][32];

static inline void ec_init(void)
{
    if (ec_inv[1]) return;
    uint8_t power[510], logv[256];
    unsigned v = 1;
    for (unsigned i = 0; i < 255; ++i) {
        power[i] = power[i + 255] = (uint8_t)v;
        logv[v] = (uint8_t)i;
        v <<= 1;
        if (v & 256) v ^= 0x11d;
    }
    for (unsigned a = 1; a < 256; ++a) {
        ec_inv[a] = power[255 - logv[a]];
        for (unsigned b = 1; b < 256; ++b)
            ec_mul[a][b] = power[logv[a] + logv[b]];
    }
    for (unsigned j = 0; j < 12; ++j)
        for (unsigned i = 0; i < 32; ++i)
            ec_coeff[j][i] = ec_mul[i ^ 32][ec_inv[i ^ (32 + j)]];
}

static inline void ec_add(uint8_t *restrict dst, const uint8_t *restrict src,
                          uint8_t factor)
{
    if (factor == 1) {
        for (unsigned b = 0; b < 1372; ++b) dst[b] ^= src[b];
    } else if (factor) {
        const uint8_t *table = ec_mul[factor];
        for (unsigned b = 0; b < 1372; ++b) dst[b] ^= table[src[b]];
    }
}

static inline void ec_encode(unsigned k, unsigned r, uint8_t blocks[44][1372])
{
    if (!blocks || !k || k > 32 || !r || r > 12) return;
    ec_init();
    for (unsigned j = 0; j < r; ++j) {
        uint8_t *out = blocks[k + j];
        memset(out, 0, 1372);
        for (unsigned i = 0; i < k; ++i)
            ec_add(out, blocks[i], ec_coeff[j][i]);
    }
}

static inline int ec_recover(unsigned k, unsigned r, uint8_t blocks[44][1372],
                             const uint8_t present[44])
{
    if (!blocks || !present || !k || k > 32 || !r || r > 12) return -1;
    unsigned lost[12], count = 0;
    for (unsigned i = 0; i < k; ++i) {
        if (present[i]) continue;
        if (count == r) return -1;
        lost[count++] = i;
    }
    if (!count) return 0;
    ec_init();

    /* Eliminate only the unknown columns. Each row is an equation over
     * the original block indices, including a selected parity block. */
    uint8_t rows[12][44] = {{0}};
    unsigned n = 0;
    for (unsigned j = 0; j < r && n < count; ++j) {
        if (!present[k + j]) continue;
        memcpy(rows[n], ec_coeff[j], k);
        rows[n++][k + j] = 1;
    }
    if (n < count) return -1;
    for (unsigned i = 0; i < count; ++i) {
        /* Every leading minor of the selected Cauchy submatrix is
         * nonsingular, so no row swaps are needed. */
        uint8_t scale = ec_inv[rows[i][lost[i]]];
        if (!scale) return -1;
        for (unsigned b = 0; b < k + r; ++b)
            rows[i][b] = ec_mul[scale][rows[i][b]];
        for (unsigned j = 0; j < count; ++j) {
            if (j == i) continue;
            const uint8_t *table = ec_mul[rows[j][lost[i]]];
            for (unsigned b = 0; b < k + r; ++b)
                rows[j][b] ^= table[rows[i][b]];
        }
    }
    /* Only now modify missing data. Existing slices and all parity,
     * including missing parity slots, remain byte-for-byte unchanged. */
    for (unsigned i = 0; i < count; ++i) {
        uint8_t *out = blocks[lost[i]];
        memset(out, 0, 1372);
        for (unsigned b = 0; b < k + r; ++b)
            if (present[b] && rows[i][b]) ec_add(out, blocks[b], rows[i][b]);
    }
    return 0;
}
#endif
