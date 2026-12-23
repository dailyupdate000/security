/*
 * settings.c -- see settings.h.
 * settings.c —— 见 settings.h。
 */
#include "settings.h"

/* CRC-32 (IEEE 802.3, reflected, poly 0xEDB88320), bit by bit: small code,
 * speed does not matter for a 60-byte record.
 * CRC-32（IEEE 802.3，反射，多项式 0xEDB88320），逐位计算：代码小，60 字节记录不在乎速度。 */
uint32_t lg_crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

void settings_encode(const lg_settings_t *s, uint32_t seq, uint8_t rec[SETTINGS_REC_SIZE])
{
    for (uint32_t i = 0; i < SETTINGS_REC_SIZE; i++) rec[i] = 0;
    put32(rec, SETTINGS_MAGIC);
    put32(rec + 4, seq);
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < LG_NUMBER_MAX && s->num[k][i]; i++) rec[8 + 24 * k + i] = (uint8_t)s->num[k][i];
    put32(rec + 60, lg_crc32(rec, 60));
}

int settings_decode(const uint8_t rec[SETTINGS_REC_SIZE], lg_settings_t *s, uint32_t *seq)
{
    if (get32(rec) != SETTINGS_MAGIC) return 0;
    if (get32(rec + 60) != lg_crc32(rec, 60)) return 0;
    for (int k = 0; k < 2; k++) {
        int i = 0;
        for (; i < LG_NUMBER_MAX; i++) {
            uint8_t c = rec[8 + 24 * k + i];
            if (c == 0) break;
            if (c < '0' || c > '9') return 0;
            s->num[k][i] = (char)c;
        }
        s->num[k][i] = 0;
    }
    if (seq) *seq = get32(rec + 4);
    return 1;
}

static int erased(const uint8_t *p)
{
    for (uint32_t i = 0; i < SETTINGS_REC_SIZE; i++) if (p[i] != 0xFF) return 0;
    return 1;
}

int settings_scan(const uint8_t *area, uint32_t size, lg_settings_t *s, uint32_t *seq, uint32_t *next_off)
{
    int found = 0;
    uint32_t best = 0, off = 0;
    for (; off + SETTINGS_REC_SIZE <= size; off += SETTINGS_REC_SIZE) {
        if (erased(area + off)) break;         /* first free slot / 第一个空位 */
        lg_settings_t t;
        uint32_t q;
        /* A record cut by a power loss fails its CRC and is skipped.
         * 掉电写了一半的记录 CRC 校验失败，被跳过。 */
        if (settings_decode(area + off, &t, &q) && (!found || q > best)) { *s = t; best = q; found = 1; }
    }
    if (seq) *seq = found ? best : 0;
    if (next_off) *next_off = off;
    if (!found) { s->num[0][0] = 0; s->num[1][0] = 0; }
    return found;
}

int settings_count(const lg_settings_t *s) { return (s->num[0][0] != 0) + (s->num[1][0] != 0); }
