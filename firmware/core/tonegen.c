/*
 * tonegen.c -- see tonegen.h. Direct digital synthesis: a 32-bit phase
 * accumulator per tone indexes a 256-entry sine table.
 * tonegen.c —— 见 tonegen.h。直接数字合成：每个单音用一个 32 位相位累加器去索引 256 点正弦表。
 *
 * Frequency step: inc = f * 2^32 / fs. At 8 kHz the error of the 32-bit
 * step is below 0.001 Hz; the table (8-bit index) adds harmonics around
 * -48 dB, far below the -20 dB that DTMF receivers tolerate.
 * 频率步进：inc = f * 2^32 / fs。8 kHz 时 32 位步进的误差小于 0.001 Hz；
 * 查表（8 位索引）引入约 -48 dB 的谐波，远低于 DTMF 接收器可容忍的 -20 dB。
 */
#include "tonegen.h"
#include "lg_config.h"
#include "lg_math.h"

static int16_t s_sine[256];      /* Q15 sine / Q15 格式正弦表 */

void tonegen_init(void)
{
    for (int i = 0; i < 256; i++)
        s_sine[i] = (int16_t)(32767.0 * lg_sin(2.0 * LG_PI * i / 256.0));
}

int dtmf_freqs(char key, uint16_t *lo, uint16_t *hi)
{
    static const char keys[] = "123A456B789C*0#D";
    static const uint16_t row[4] = { 697, 770, 852, 941 };     /* ITU-T Q.23 */
    static const uint16_t col[4] = { 1209, 1336, 1477, 1633 };
    for (int i = 0; i < 16; i++)
        if (keys[i] == key) { *lo = row[i / 4]; *hi = col[i % 4]; return 1; }
    return 0;
}

void player_clear(player_t *p)
{
    p->count = 0; p->idx = 0; p->left = 0;
    p->ph1 = p->ph2 = p->inc1 = p->inc2 = 0;
}

int player_add2(player_t *p, uint16_t f1, uint16_t a1, uint16_t f2, uint16_t a2, uint16_t ms)
{
    if (p->count >= PLAYER_MAX_SEGS) return 0;
    tone_seg_t *s = &p->seg[p->count];
    s->f1 = f1; s->f2 = f2; s->a1 = a1; s->a2 = a2; s->ms = ms;
    p->count++;               /* published last: the ISR may read it now / 最后发布：中断此后才可读取 */
    return 1;
}

int player_add(player_t *p, uint16_t f1, uint16_t f2, uint16_t ampl, uint16_t ms)
{
    return player_add2(p, f1, ampl, f2, ampl, ms);
}

int player_add_digits(player_t *p, const char *digits)
{
    for (; *digits; digits++) {
        uint16_t lo, hi;
        if (!dtmf_freqs(*digits, &lo, &hi)) return 0;
        /* ETSI ES 203 021-3: the high tone must be 1..4 dB louder than the
         * low tone (docs/standards/FACTS.md). Low tone = 0.79 x = -2 dB.
         * ETSI ES 203 021-3：高频音必须比低频音强 1..4 dB（见 docs/standards/FACTS.md）。低频音 = 0.79 倍 = -2 dB。 */
        if (!player_add2(p, lo, (uint16_t)(LG_DTMF_AMPL * 79u / 100u), hi, LG_DTMF_AMPL, LG_DTMF_ON_MS)) return 0;
        if (!player_add(p, 0, 0, 0, LG_DTMF_OFF_MS)) return 0;
    }
    return 1;
}

int player_add_digit_beeps(player_t *p, char d)
{
    if (d < '0' || d > '9') return 0;
    int n = d == '0' ? 10 : d - '0';
    for (int i = 0; i < n; i++) {
        if (!player_add(p, 1000, 0, LG_BEEP_AMPL, 120)) return 0;
        if (!player_add(p, 0, 0, 0, 180)) return 0;
    }
    return player_add(p, 0, 0, 0, 700);
}

int player_busy(const player_t *p) { return p->idx < p->count || p->left > 0; }

static uint32_t step(uint16_t f) { return (uint32_t)(((uint64_t)f << 32) / LG_FS_HZ); }

int16_t player_next(player_t *p)
{
    if (p->left == 0) {
        if (p->idx >= p->count) return 0;              /* nothing to play / 无内容 */
        const tone_seg_t *s = &p->seg[p->idx++];
        p->left = (uint32_t)s->ms * LG_FS_HZ / 1000u;
        p->inc1 = s->f1 ? step(s->f1) : 0;
        p->inc2 = s->f2 ? step(s->f2) : 0;
        p->ph1 = p->ph2 = 0;
        if (p->left == 0) return 0;
    }
    const tone_seg_t *s = &p->seg[p->idx - 1];
    int32_t v = 0;
    if (p->inc1) { v += s_sine[p->ph1 >> 24] * (int32_t)s->a1; p->ph1 += p->inc1; }
    if (p->inc2) { v += s_sine[p->ph2 >> 24] * (int32_t)s->a2; p->ph2 += p->inc2; }
    p->left--;
    return (int16_t)(v >> 15);
}
