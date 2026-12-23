/*
 * cvbs.c -- composite video samples -> 80 x 60 grey picture. See cvbs.h.
 * cvbs.c —— 复合视频采样 → 80 x 60 灰度图。见 cvbs.h。
 *
 * Steps / 步骤:
 *  1. Levels: the lowest 2 % of the samples are sync tips.
 *     电平：最低的 2 % 采样是同步头。
 *  2. Field start: the first sample of a low run longer than 15 us (a broad
 *     field-sync pulse; line syncs are only 4.7 us).
 *     场起点：低电平持续超过 15 us 的第一个采样（场同步宽脉冲；行同步只有 4.7 us）。
 *  3. Line tracking: each line sync is looked for where the previous one plus
 *     one line length predicts it (+-6 %). The next field sync ends the field;
 *     the number of half-lines between the two tells PAL (625) from NTSC (525).
 *     行跟踪：在“上一个行同步 + 一行长度”预测的位置（±6 %）寻找下一个行同步。
 *     下一个场同步结束本场；两次场同步之间的半行数区分 PAL（625）和 NTSC（525）。
 *  4. Per line: the sync tip level is the black reference (the input circuit
 *     clamps the tips, the decoder removes what is left of the drift); the edge
 *     time is found to a fraction of a sample at the half-amplitude point, as
 *     the standards define it.
 *     每行：以同步头电平为黑电平参考（输入电路钳位同步头，解码器去掉剩余漂移）；在半幅度点
 *     （标准定义的位置）求出边沿时间，精度达到零点几个采样。
 *  5. Picture: each output row is the average of 4 neighbouring lines. This
 *     also cancels most of the colour subcarrier, whose phase turns by 180 deg
 *     (NTSC) or 270 deg (PAL) from line to line.
 *     图像：每个输出行是 4 条相邻扫描行的平均。这同时抵消了大部分彩色副载波，因为它的相位
 *     每行转 180 度（NTSC）或 270 度（PAL）。
 */
#include "cvbs.h"
#include "lg_config.h"

#define MAX_LINES      340
#define HIST           1024
#define THR_ABOVE_TIP    45   /* counts, ~0.145 V: between sync tip and blanking (0.3 V apart) / 约 0.145 V：介于同步头和消隐电平之间 */
#define MIN_SWING        40   /* counts, ~0.13 V: less = no video (a dark picture still has 0.3 V of sync) / 约 0.13 V：小于此值 = 无视频（全黑画面仍有 0.3 V 同步） */
#define MIN_SYNC_AMP     30   /* counts, ~0.1 V / 约 0.1 V */
#define ROW_LINES         4   /* scan lines averaged per output row / 每个输出行平均的扫描行数 */

/* Slicing level for sync detection: 45 counts above the tips, less when the
 * whole signal is small (weak camera, dark picture), so it stays below the
 * blanking level. / 同步检测的判决电平：同步头上方 45，信号整体较小时（摄像头输出弱、画面暗）
 * 相应降低，保证低于消隐电平。 */
static int slice(int lo, int hi)
{
    int d = (hi - lo) / 4;
    return lo + (d < THR_ABOVE_TIP ? d : THR_ABOVE_TIP);
}

/* ------------------------------------------------------------------ */
/* Ring buffer access / 环形缓冲区访问                                   */
/* ------------------------------------------------------------------ */
typedef struct { const uint16_t *r; uint32_t len, start, count; } src_t;

static int S(const src_t *s, int32_t i)
{
    if (i < 0) i = 0;
    if ((uint32_t)i >= s->count) i = (int32_t)s->count - 1;
    uint32_t k = s->start + (uint32_t)i;
    if (k >= s->len) k -= s->len;
    int v = s->r[k];
    return v > 1023 ? 1023 : v;
}

static float SF(const src_t *s, float t)               /* linear interpolation / 线性插值 */
{
    if (t < 0.f) return (float)S(s, 0);
    int32_t i = (int32_t)t;
    float f = t - (float)i;
    return (float)S(s, i) * (1.f - f) + (float)S(s, i + 1) * f;
}

static int low_run(const src_t *s, int32_t j, int thr, int cap)
{
    int n = 0;
    while (n < cap && S(s, j + n) < thr) n++;
    return n;
}

/* Falling crossing of level `lv` between j-1 and j, to a fraction of a sample.
 * 电平 lv 在 j-1 和 j 之间的下降沿交点，精确到采样的小数部分。 */
static float cross(const src_t *s, int32_t j, float lv)
{
    float a = (float)S(s, j - 1), b = (float)S(s, j);
    float f = (a - b) > 0.5f ? (a - lv) / (a - b) : 0.5f;
    if (f < 0.f) f = 0.f;
    if (f > 1.f) f = 1.f;
    return (float)(j - 1) + f;
}

/* ------------------------------------------------------------------ */
/* Streaming field-start search / 流式查找场起点                          */
/* ------------------------------------------------------------------ */
void cvbs_hunt_init(cvbs_hunt_t *h, uint32_t fs_hz)
{
    h->n = 0; h->run = 0; h->quiet = 0; h->armed = 0; h->found_at = 0;
    h->warm = 0;
    h->min_run = fs_hz / 1000u * 15u / 1000u;          /* 15 us */
    h->quiet_need = fs_hz / 1000u;                     /* 1 ms */
    h->vmin = 1023; h->vmax = 0; h->thr = 0;
}

int cvbs_hunt_signal(const cvbs_hunt_t *h) { return h->thr != 0; }

int cvbs_hunt_feed(cvbs_hunt_t *h, uint16_t s)
{
    h->n++;
    int v = s > 1023u ? 1023 : (int)s;
    if (h->thr == 0) {
        /* Learn the levels over 1.25 ms (about 20 lines); start again if the
         * input is flat (no camera signal yet).
         * 用 1.25 ms（约 20 行）学习电平；输入平坦（还没有摄像头信号）就重新开始。 */
        if (v < h->vmin) h->vmin = v;
        if (v > h->vmax) h->vmax = v;
        if (++h->warm >= h->quiet_need + h->quiet_need / 4u) {
            if (h->vmax - h->vmin >= MIN_SWING) h->thr = slice(h->vmin, h->vmax);
            h->warm = 0; h->vmin = 1023; h->vmax = 0;
        }
        return 0;
    }
    h->quiet++;
    if (v < h->thr) {
        h->run++;
        if (h->run == h->min_run) {
            if (h->armed) { h->found_at = h->n - h->run; h->armed = 0; h->quiet = 0; return 1; }
            h->quiet = 0;                              /* inside a vertical interval: wait / 在场消隐期内：继续等 */
        }
    } else {
        h->run = 0;
    }
    if (h->quiet >= h->quiet_need) h->armed = 1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Field decoder / 场解码                                                 */
/* ------------------------------------------------------------------ */
typedef struct {
    float h_us;        /* line period / 行周期 */
    float a_start_us;  /* sync edge -> active picture / 同步边沿 → 有效图像 */
    float a_len_us;    /* active picture / 有效图像长度 */
    int   skip;        /* lines from field sync to the first used line / 从场同步到第一条使用行的行数 */
    int   nact;        /* lines used / 使用的行数 */
    float gain;        /* (white - black) / sync amplitude / （白 − 黑）/ 同步幅度 */
    float setup;       /* (black - blanking) / sync amplitude / （黑 − 消隐）/ 同步幅度 */
} std_t;

/* ITU-R BT.1700 Table 2 (625 PAL); SMPTE 170M Tables 1, 2 (NTSC).
 * PAL: active lines 23-310 of field 1 (288 lines); NTSC: lines 21-263.
 * We use a slightly smaller window (cameras overscan). / 我们使用略小的窗口（摄像头有过扫描）。 */
static const std_t STD_PAL  = { 64.0f,   10.5f, 52.0f,   26, 280, 700.f / 300.f, 0.f };
static const std_t STD_NTSC = { 63.556f,  9.2f, 52.856f, 18, 240, 92.5f / 40.f, 7.5f / 40.f };

const char *cvbs_err_name(cvbs_err_t e)
{
    switch (e) {
    case CVBS_OK:         return "ok";
    case CVBS_NO_SIGNAL:  return "no video signal";
    case CVBS_NO_VSYNC:   return "no field sync";
    case CVBS_LOST_LINES: return "line syncs lost";
    default:              return "?";
    }
}

static uint32_t s_hist[HIST];
static float    s_edge[MAX_LINES];
static int16_t  s_tip[MAX_LINES];
static uint8_t  s_guess[MAX_LINES];
static float    s_acc[LG_VIS_W];

static int percentile(uint32_t total, uint32_t pm)    /* per mille / 千分位 */
{
    uint32_t want = total * pm / 1000u, sum = 0;      /* total <= 33100: no overflow / 不会溢出 */
    for (int v = 0; v < HIST; v++) { sum += s_hist[v]; if (sum > want) return v; }
    return HIST - 1;
}

cvbs_err_t cvbs_decode(const uint16_t *ring, uint32_t ring_len, uint32_t start, uint32_t count,
                       uint32_t fs_hz, vis_frame_t *out, cvbs_info_t *info)
{
    cvbs_info_t inf;
    inf.err = CVBS_OK; inf.std = CVBS_STD_UNKNOWN; inf.half_lines = 0;
    inf.sync_tip = 0; inf.sync_amp = 0; inf.missed = 0; inf.line_len = 0.f;
    if (count > ring_len) count = ring_len;
    src_t s = { ring, ring_len, start % ring_len, count };
    const float spus = (float)fs_hz / 1e6f;            /* nominal samples per us / 标称每微秒采样数 */
    const int min_run = (int)(15.f * spus);
    const int hs_min = (int)(3.5f * spus);             /* line sync 4.7 us, equalizing pulse 2.35 us / 行同步 4.7 us，均衡脉冲 2.35 us */

    /* 1. levels / 电平 */
    for (int v = 0; v < HIST; v++) s_hist[v] = 0;
    for (uint32_t i = 0; i < count; i++) s_hist[S(&s, (int32_t)i)]++;
    int p2 = percentile(count, 20), p98 = percentile(count, 980);
    inf.sync_tip = p2;
    if (count < 1000u || p98 - p2 < MIN_SWING) { inf.err = CVBS_NO_SIGNAL; goto done; }
    int thr = slice(p2, p98);

    /* 2. field start / 场起点 */
    int32_t ov = -1;
    for (int32_t j = 1; j < 4000 && j < (int32_t)count; j++)
        if (S(&s, j) < thr && low_run(&s, j, thr, min_run) >= min_run) { ov = j; break; }
    if (ov < 0) { inf.err = CVBS_NO_VSYNC; goto done; }

    /* 3. line tracking / 行跟踪 */
    float L = 64.0f * spus;                            /* first guess; NTSC is 0.7 % shorter / 初始猜测；NTSC 短 0.7 % */
    int n = 0;
    int32_t next_ov = -1;
    {
        int32_t j0 = ov + (int32_t)(8.f * L), j;       /* past the equalizing pulses / 越过均衡脉冲 */
        for (j = j0; j < j0 + (int32_t)(2.f * L); j++)
            if (S(&s, j - 1) >= thr && S(&s, j) < thr) {
                int r = low_run(&s, j, thr, min_run);
                if (r >= hs_min && r < min_run) break;
            }
        if (j >= j0 + (int32_t)(2.f * L)) { inf.err = CVBS_LOST_LINES; goto done; }
        s_edge[n] = cross(&s, j, (float)thr); s_guess[n] = 0; n++;
    }
    while (n < MAX_LINES) {
        float pred = s_edge[n - 1] + L;
        if (pred + 0.2f * L >= (float)count) break;
        int32_t lo = (int32_t)(pred - 0.06f * L), hi = (int32_t)(pred + 0.06f * L);
        int32_t f = -1;
        for (int32_t j = lo; j <= hi; j++)
            if (S(&s, j - 1) >= thr && S(&s, j) < thr) { f = j; break; }
        if (f >= 0) {
            int r = low_run(&s, f, thr, min_run);
            if (r >= min_run) { next_ov = f; break; }  /* the next field sync / 下一个场同步 */
            if (r >= hs_min) {
                float e = cross(&s, f, (float)thr);
                if (!s_guess[n - 1]) L += 0.2f * ((e - s_edge[n - 1]) - L);
                s_edge[n] = e; s_guess[n] = 0; n++;
                continue;
            }
        }
        s_edge[n] = pred; s_guess[n] = 1; n++;         /* equalizing pulse or noise: guess / 均衡脉冲或噪声：推算 */
    }

    /* line length from the first and last real edges / 用第一个和最后一个实际边沿求行长 */
    {
        int a = -1, b = -1;
        for (int k = 0; k < n; k++) if (!s_guess[k]) { if (a < 0) a = k; b = k; }
        if (a < 0 || b - a < 50) { inf.err = CVBS_LOST_LINES; goto done; }
        L = (s_edge[b] - s_edge[a]) / (float)(b - a);
    }
    inf.line_len = L;

    /* standard / 制式 */
    const std_t *sd;
    if (next_ov >= 0) {
        inf.half_lines = (int)(2.f * (float)(next_ov - ov) / L + 0.5f);
        if (inf.half_lines >= 600 && inf.half_lines <= 650) { inf.std = CVBS_PAL; sd = &STD_PAL; }
        else if (inf.half_lines >= 505 && inf.half_lines <= 545) { inf.std = CVBS_NTSC; sd = &STD_NTSC; }
        else { inf.err = CVBS_NO_VSYNC; goto done; }
    } else if (n >= 300) {
        inf.std = CVBS_PAL; sd = &STD_PAL;             /* capture ended before the next field / 采集在下一场前结束 */
    } else { inf.err = CVBS_NO_VSYNC; goto done; }
    const float spu = L / sd->h_us;                    /* real samples per us / 实际每微秒采样数 */

    /* 4. per-line sync tip; global sync amplitude; precise edges
     *    每行同步头电平；全局同步幅度；精确边沿 */
    for (int k = 0; k < n; k++) {
        int32_t a = (int32_t)(s_edge[k] + 1.2f * spu), b = (int32_t)(s_edge[k] + 3.8f * spu);
        int32_t sum = 0, m = 0;
        for (int32_t j = a; j <= b; j++) { sum += S(&s, j); m++; }
        s_tip[k] = (int16_t)(m ? sum / m : p2);
    }
    for (int v = 0; v < HIST; v++) s_hist[v] = 0;
    uint32_t m = 0;
    for (int k = 0; k < n; k++) {
        if (s_guess[k]) continue;
        int d = (int)SF(&s, s_edge[k] + 8.3f * spu) - s_tip[k];   /* back porch: after the colour burst, before the picture / 后肩：色同步之后、图像之前 */
        if (d < 0) d = 0;
        if (d >= HIST) d = HIST - 1;
        s_hist[d]++; m++;
    }
    inf.sync_amp = percentile(m, 500);
    if (inf.sync_amp < MIN_SYNC_AMP) { inf.err = CVBS_NO_SIGNAL; goto done; }
    for (int k = 0; k < n; k++) {
        if (s_guess[k]) continue;
        float mid = (float)s_tip[k] + 0.5f * (float)inf.sync_amp;
        int32_t c = (int32_t)s_edge[k];
        for (int32_t j = c - 3; j <= c + 4; j++)
            if ((float)S(&s, j - 1) >= mid && (float)S(&s, j) < mid) { s_edge[k] = cross(&s, j, mid); break; }
    }

    /* 5. picture / 图像 */
    int k0 = -1;
    for (int k = 0; k < n; k++)
        if (s_edge[k] >= (float)ov + ((float)sd->skip - 0.25f) * L) { k0 = k; break; }
    if (k0 < 0 || k0 + sd->nact > n) { inf.err = CVBS_LOST_LINES; goto done; }
    for (int k = k0; k < k0 + sd->nact; k++) inf.missed += s_guess[k];
    if (inf.missed > sd->nact / 8) { inf.err = CVBS_LOST_LINES; goto done; }

    const float x0 = sd->a_start_us + 0.8f, xw = (sd->a_len_us - 1.6f) / (float)LG_VIS_W;
    const float scale = 255.f / (sd->gain * (float)inf.sync_amp);
    for (int r = 0; r < LG_VIS_H; r++) {
        int a = k0 + r * sd->nact / LG_VIS_H;
        for (int x = 0; x < LG_VIS_W; x++) s_acc[x] = 0.f;
        for (int k = a; k < a + ROW_LINES; k++) {
            float black = (float)s_tip[k] + (1.f + sd->setup) * (float)inf.sync_amp;
            for (int x = 0; x < LG_VIS_W; x++)
                s_acc[x] += SF(&s, s_edge[k] + (x0 + ((float)x + 0.5f) * xw) * spu) - black;
        }
        for (int x = 0; x < LG_VIS_W; x++) {
            float g = s_acc[x] * scale / (float)ROW_LINES;
            out->px[r][x] = (uint8_t)(g < 0.f ? 0 : g > 255.f ? 255 : (int)(g + 0.5f));
        }
    }

done:
    if (info) *info = inf;
    return inf.err;
}
