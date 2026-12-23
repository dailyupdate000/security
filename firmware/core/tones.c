/*
 * tones.c -- see tones.h. Method: Goertzel filters (one DFT bin each).
 * tones.c —— 见 tones.h。方法：Goertzel 滤波器（每个滤波器计算一个 DFT 频点）。
 *
 * Purity of a group of frequencies F in a block of N samples x[n]:
 *     purity = 2 * sum_f |X(f)|^2 / (N * sum_n x[n]^2)
 * For a pure sine on one of the frequencies this is 1.0, because
 * |X|^2 = (N A / 2)^2 and sum x^2 = N A^2 / 2. Noise and speech spread their
 * energy over many frequencies, so their purity is low.
 * 一组频率 F 在 N 个样本 x[n] 中的纯度：
 *     purity = 2 * Σ_f |X(f)|² / (N * Σ_n x[n]²)
 * 若信号恰好是其中一个频率的正弦波，结果为 1.0，因为 |X|² = (N A / 2)²，Σx² = N A² / 2。
 * 噪声和语音的能量分散在很多频率上，所以纯度低。
 */
#include "tones.h"
#include "lg_config.h"
#include "lg_math.h"

/* Call-progress frequencies used anywhere in the world we care about
 * (China 450, Europe 425, UK 350/400/450, North America 350/440/480/620).
 * 我们关心的地区所用的呼叫进程音频率（中国 450，欧洲 425，英国 350/400/450，北美 350/440/480/620）。 */
static const float k_cp_freq[] = { 350.f, 400.f, 425.f, 440.f, 450.f, 480.f, 620.f };
#define N_CP (int)(sizeof k_cp_freq / sizeof k_cp_freq[0])

/* Tone groups as bit masks over k_cp_freq. A tone is "present" when one
 * group holds most of the energy.
 * 音组：对 k_cp_freq 的位掩码。当某个音组占据大部分能量时，认为“有音”。 */
static const uint8_t k_groups[] = {
    1u << 4,                /* 450        China dial/ringback/busy / 中国 */
    1u << 2,                /* 425        Europe / 欧洲 */
    1u << 1,                /* 400        UK busy / 英国忙音 */
    (1u << 0) | (1u << 3),  /* 350+440    US dial tone / 美国拨号音 */
    (1u << 3) | (1u << 5),  /* 440+480    US ringback / 美国回铃音 */
    (1u << 5) | (1u << 6),  /* 480+620    US busy / reorder / 美国忙音 */
    (1u << 0) | (1u << 4),  /* 350+450    UK dial tone / 英国拨号音 */
    (1u << 1) | (1u << 4),  /* 400+450    UK ringback / 英国回铃音 */
};
#define N_GROUPS (int)(sizeof k_groups / sizeof k_groups[0])

static const float k_dtmf_freq[8] = { 697.f, 770.f, 852.f, 941.f, 1209.f, 1336.f, 1477.f, 1633.f };
static const char  k_keys[4][4] = { {'1','2','3','A'}, {'4','5','6','B'}, {'7','8','9','C'}, {'*','0','#','D'} };

static float s_cp_coef[N_CP];
static float s_dtmf_coef[8];

void tones_init(void)
{
    for (int i = 0; i < N_CP; i++)
        s_cp_coef[i] = (float)(2.0 * lg_cos(2.0 * LG_PI * k_cp_freq[i] / LG_FS_HZ));
    for (int i = 0; i < 8; i++)
        s_dtmf_coef[i] = (float)(2.0 * lg_cos(2.0 * LG_PI * k_dtmf_freq[i] / LG_FS_HZ));
}

/* Removes the DC level; returns sum of squares. y gets the centred samples.
 * 去掉直流分量；返回平方和。y 存放去直流后的样本。 */
static float centre(const int16_t *x, int n, float *y)
{
    float mean = 0.f, e = 0.f;
    for (int i = 0; i < n; i++) mean += (float)x[i];
    mean /= (float)n;
    for (int i = 0; i < n; i++) { y[i] = (float)x[i] - mean; e += y[i] * y[i]; }
    return e;
}

/* |X(f)|^2 by the Goertzel recurrence s[n] = x[n] + c s[n-1] - s[n-2].
 * 用 Goertzel 递推 s[n] = x[n] + c s[n-1] - s[n-2] 计算 |X(f)|²。 */
static float goertzel(const float *y, int n, float coef)
{
    float s1 = 0.f, s2 = 0.f;
    for (int i = 0; i < n; i++) {
        float s = y[i] + coef * s1 - s2;
        s2 = s1;
        s1 = s;
    }
    return s1 * s1 + s2 * s2 - coef * s1 * s2;
}

#define MAXN 256
tone_block_t tones_analyze(const int16_t *x, int n)
{
    tone_block_t r = { 0.f, 0.f, -1, 0, 0 };
    float y[MAXN];
    if (n > MAXN) n = MAXN;
    float e = centre(x, n, y);
    r.rms2 = e / (float)n;
    if (r.rms2 < LG_SIGNAL_RMS_MIN * LG_SIGNAL_RMS_MIN)
        return r;                                   /* silence / 静音 */
    float p[N_CP];
    for (int i = 0; i < N_CP; i++) p[i] = goertzel(y, n, s_cp_coef[i]);
    for (int g = 0; g < N_GROUPS; g++) {
        float sum = 0.f;
        for (int i = 0; i < N_CP; i++)
            if (k_groups[g] & (1u << i)) sum += p[i];
        float pur = 2.f * sum / ((float)n * e);
        if (pur > r.purity) { r.purity = pur; r.group = g; }
    }
    r.tone = r.purity >= LG_TONE_PURITY_MIN;
    r.voice = r.purity < LG_VOICE_PURITY_MAX;
    return r;
}

void cp_reset(cp_tracker_t *t)
{
    t->last_tone = 0; t->on_ms = 0; t->off_ms = 0; t->prev_on_ms = 0;
    t->busy_cycles = 0; t->dial_reported = 0; t->voice_hist = 0; t->voice_reported = 0;
}

static int popcount8(uint8_t v) { int c = 0; while (v) { c += v & 1u; v >>= 1; } return c; }

cp_event_t cp_feed(cp_tracker_t *t, const tone_block_t *b)
{
    cp_event_t ev = CP_NONE;

    /* Voice: enough non-tone blocks in the last 200 ms.
     * 语音：最近 200 ms 内有足够多的非纯音块。 */
    t->voice_hist = (uint8_t)((t->voice_hist << 1) | (b->voice ? 1u : 0u));
    if (t->voice_hist == 0) t->voice_reported = 0;
    if (!t->voice_reported && popcount8(t->voice_hist) >= LG_VOICE_BLOCKS_OF_8) {
        t->voice_reported = 1;
        ev = CP_VOICE;
    }

    if (b->tone) {
        if (t->last_tone) {
            t->on_ms += LG_BLOCK_MS;
        } else {
            /* A pause just ended: judge the pair (last burst, this pause).
             * 一个间隔刚结束：判断（上一音段，本间隔）这一对。 */
            if (t->prev_on_ms > 0) {
                if (t->prev_on_ms <= LG_BUSY_ON_MAX_MS && t->off_ms <= LG_BUSY_OFF_MAX_MS) {
                    if (++t->busy_cycles >= LG_BUSY_CYCLES_NEEDED && ev == CP_NONE) ev = CP_BUSY;
                } else {
                    t->busy_cycles = 0;
                }
            }
            t->on_ms = LG_BLOCK_MS;
        }
        t->off_ms = 0;
        if (t->on_ms >= LG_DIALTONE_MIN_MS && !t->dial_reported && ev == CP_NONE) {
            t->dial_reported = 1;
            ev = CP_DIALTONE;
        }
    } else {
        if (t->last_tone) {
            t->prev_on_ms = t->on_ms;     /* a tone burst just ended / 一个音段刚结束 */
            t->on_ms = 0;
            t->off_ms = LG_BLOCK_MS;
            t->dial_reported = 0;
        } else {
            t->off_ms += LG_BLOCK_MS;
        }
        /* Ringback: a burst followed by a long pause (reported once).
         * 回铃音：一个音段之后是长间隔（只报告一次）。 */
        if (t->prev_on_ms >= 300 && t->off_ms >= LG_RINGBACK_OFF_MIN_MS && ev == CP_NONE) {
            t->prev_on_ms = 0;
            t->busy_cycles = 0;
            ev = CP_RINGBACK;
        }
    }
    t->last_tone = b->tone;
    return ev;
}

/* ------------------------------ DTMF ---------------------------------- */

void dtmf_rx_reset(dtmf_rx_t *r) { r->cand = 0; r->held = 0; r->gap = 0; }

static int argmax4(const float *v, float *second)
{
    int m = 0;
    for (int i = 1; i < 4; i++) if (v[i] > v[m]) m = i;
    float s = 0.f;
    for (int i = 0; i < 4; i++) if (i != m && v[i] > s) s = v[i];
    *second = s;
    return m;
}

char dtmf_detect_block(const int16_t *x, int n)
{
    float y[MAXN];
    if (n > MAXN) n = MAXN;
    float e = centre(x, n, y);
    if (e / (float)n < LG_SIGNAL_RMS_MIN * LG_SIGNAL_RMS_MIN) return 0;
    float p[8];
    for (int i = 0; i < 8; i++) p[i] = goertzel(y, n, s_dtmf_coef[i]);
    float row2, col2;
    int r = argmax4(&p[0], &row2), c = argmax4(&p[4], &col2);
    float pr = p[r], pc = p[4 + c];
    if (2.f * (pr + pc) / ((float)n * e) < 0.6f) return 0;       /* not two pure tones / 不是两个纯音 */
    if (row2 > 0.25f * pr || col2 > 0.25f * pc) return 0;          /* a second strong tone / 有第二个强音 */
    float twist = pc / pr;                                         /* high group / low group */
    if (twist < 0.158f || twist > 2.51f) return 0;                 /* -8 dB .. +4 dB */
    return k_keys[r][c];
}

char dtmf_rx_feed(dtmf_rx_t *r, const int16_t *x, int n)
{
    char k = dtmf_detect_block(x, n);
    char out = 0;
    if (k) {
        r->gap = 0;
        /* Same key in two blocks in a row (>= 51 ms) and not yet reported.
         * 连续两个块是同一个键（≥ 51 ms）且尚未报告。 */
        if (k == r->cand && k != r->held) { r->held = k; out = k; }
        r->cand = k;
    } else {
        r->cand = 0;
        if (++r->gap >= 2) r->held = 0;   /* released / 已松开 */
    }
    return out;
}
