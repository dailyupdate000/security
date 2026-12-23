/*
 * cvbs_synth.c -- see cvbs_synth.h. Timing and levels from ITU-R BT.1700
 * (625 PAL) and SMPTE 170M (NTSC), docs/standards.
 * cvbs_synth.c —— 见 cvbs_synth.h。时序和电平取自 ITU-R BT.1700（625 PAL）和 SMPTE 170M（NTSC），见 docs/standards。
 */
#include "cvbs_synth.h"
#include <math.h>

#define SYN_PI 3.14159265358979323846
#define OS 4                                /* fine steps per ADC sample (for the RC filter) / 每个 ADC 采样的细分步数 */

typedef struct {
    double h, sync_v, white_v, setup_v, a_start, a_len, burst0, burst1, burst_v, eq, fsc;
    int    half_lines, nb, ne, first, nlines;
    int    skip, nact;                      /* decoder window (core/cvbs.c) / 解码器窗口 */
} syn_std_t;

static const syn_std_t PAL  = { 64.0,   -0.300, 0.700, 0.0,           10.5, 52.0,   5.6, 7.85, 0.150, 2.35, 4.43361875,
                                625, 5, 5, 22, 288, 26, 280 };
static const syn_std_t NTSC = { 63.556, -0.286, 0.714, 0.075 * 0.714, 9.2,  52.856, 5.3, 7.8,  0.143, 2.3,  3.579545,
                                525, 6, 6, 17, 243, 18, 240 };

static const syn_std_t *std_of(const synth_t *s) { return s->ntsc ? &NTSC : &PAL; }

void synth_defaults(synth_t *s)
{
    s->ntsc = 0; s->ppm = 0; s->t0_us = 1000.0; s->tip_v = 0.40; s->gain = 1.0;
    s->noise_mv = 2.0; s->chroma_mv = 0.0; s->drift_mv = 0.0; s->vdda = 3.3;
    s->fs_hz = 1615385.0; s->img = 0; s->color = 0; s->rng = 777u;
}

void synth_start(synth_t *s)
{
    s->t = s->t0_us;
    s->dt = 1e6 / (s->fs_hz * (1.0 + s->ppm * 1e-6)) / OS;
    /* Two RC sections, 330 ohm + 560 pF each (the 37.5 ohm source adds to the
     * first). Modelled as two independent poles; the real loaded network is a
     * little slower. / 两节 RC，每节 330 欧 + 560 pF（37.5 欧信号源内阻加在第一节）。
     * 按两个独立极点模拟；实际带负载的网络略慢一些。 */
    double tau1 = (330.0 + 37.5) * 560e-12 * 1e6, tau2 = 330.0 * 560e-12 * 1e6;   /* us */
    s->k = 1.0 - exp(-s->dt / tau1);
    s->k2 = 1.0 - exp(-s->dt / tau2);
    s->y = s->tip_v;
    s->y2 = s->tip_v;
}

static double urand(synth_t *s)
{
    s->rng = s->rng * 1664525u + 1013904223u;
    return (double)(s->rng >> 8) / 16777216.0;
}

static int pix(const uint8_t *p, int row, int col)
{
    if (row < 0) row = 0;
    if (row >= SYN_H) row = SYN_H - 1;
    if (col < 0) col = 0;
    if (col >= SYN_W) col = SYN_W - 1;
    return p[row * SYN_W + col];
}

/* Signal in volts relative to blanking at time t (us). / t 时刻相对消隐电平的信号（伏）。 */
static double signal_at(const synth_t *s, double t)
{
    const syn_std_t *d = std_of(s);
    double hh = d->h / 2.0, field = d->half_lines * hh, frame = 2.0 * field;
    double tm = fmod(t, frame);
    int f2 = tm >= field;
    double tf = tm - (f2 ? field : 0.0);
    int h = (int)(tf / hh);
    double th = tf - h * hh;
    if (h < d->nb) return th < hh - 4.7 ? d->sync_v : 0.0;                       /* broad pulses / 宽脉冲 */
    if (h < d->nb + d->ne || h >= d->half_lines - d->ne) return th < d->eq ? d->sync_v : 0.0;   /* equalizing / 均衡脉冲 */
    int par = f2 ? 1 : 0;
    int rel = h - par;
    double tl = (rel % 2 == 0) ? th : th + hh;
    int lf = rel / 2;
    if (tl < 4.7) return d->sync_v;
    if (tl >= d->burst0 && tl < d->burst1) return d->burst_v * sin(2.0 * SYN_PI * d->fsc * t);
    if (tl >= d->a_start && tl < d->a_start + d->a_len && lf >= d->first && lf < d->first + d->nlines) {
        int row = (int)((double)(lf - d->first) * SYN_H / d->nlines);
        int col = (int)((tl - d->a_start) / d->a_len * SYN_W);
        double v = d->setup_v + pix(s->img, row, col) / 255.0 * (d->white_v - d->setup_v);
        if (s->color && pix(s->color, row, col)) v += s->chroma_mv * 1e-3 * sin(2.0 * SYN_PI * d->fsc * t);
        return v;
    }
    return 0.0;
}

uint16_t synth_next(synth_t *s)
{
    const syn_std_t *d = std_of(s);
    for (int i = 0; i < OS; i++) {
        double x = s->tip_v + (signal_at(s, s->t) - d->sync_v) * s->gain
                 + s->drift_mv * 1e-3 * sin(2.0 * SYN_PI * s->t / 37000.0);
        s->y += (x - s->y) * s->k;
        s->y2 += (s->y - s->y2) * s->k2;
        s->t += s->dt;
    }
    double n = 0;
    for (int i = 0; i < 4; i++) n += urand(s) - 0.5;          /* ~gaussian, rms 0.577 / 近似高斯 */
    double v = s->y2 + n * s->noise_mv * 1e-3 / 0.577;
    int c = (int)floor(v / s->vdda * 1024.0);
    if (c < 0) c = 0;
    if (c > 1023) c = 1023;
    return (uint16_t)c;
}

int synth_expect(const synth_t *s, int x, int y)
{
    const syn_std_t *d = std_of(s);
    double t = d->a_start + 0.8 + (x + 0.5) * (d->a_len - 1.6) / 80.0;
    int col = (int)((t - d->a_start) / d->a_len * SYN_W);
    int sum = 0, n = 0;
    for (int j = 0; j < 4; j++) {
        int lf = d->skip + y * d->nact / 60 + j;
        int row = (int)((double)(lf - d->first) * SYN_H / d->nlines);
        for (int dc = -1; dc <= 1; dc++) { sum += pix(s->img, row, col + dc); n++; }
    }
    return sum / n;
}
