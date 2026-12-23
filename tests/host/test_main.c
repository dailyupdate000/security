/*
 * test_main.c -- PC tests of the LineGuard firmware core and application.
 * test_main.c —— LineGuard 固件核心与应用程序的 PC 测试。
 *
 * Run: tests\host\build.ps1   (prints PASS/FAIL per check, exit code 0 = all passed)
 * Set LG_VERBOSE=1 to see the device's debug log.
 * 运行：tests\host\build.ps1（每项检查打印 PASS/FAIL，退出码 0 = 全部通过）。设置 LG_VERBOSE=1 可看到设备调试日志。
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lg_config.h"
#include "tones.h"
#include "tonegen.h"
#include "dialer.h"
#include "vision.h"
#include "cvbs.h"
#include "cvbs_synth.h"
#include "keypad.h"
#include "settings.h"
#include "policy.h"
#include "app.h"
#include "hal.h"
#include "fake_hal.h"

extern int g_verbose;
static int s_pass, s_fail;

#define CHECK(cond, ...) do { if (cond) s_pass++; else { s_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---------------------------- signal helpers ---------------------------- */
typedef struct { float f1, f2, a; uint32_t on, off; int pattern; } sig_t;   /* pattern 1 = UK double ring */
static uint32_t s_r = 1;
static float rnd(float a) { s_r = s_r * 1103515245u + 12345u; return a * ((float)((s_r >> 16) & 0x7FFF) / 16384.f - 1.f); }

static int sig_on(const sig_t *s, uint32_t t)
{
    if (s->pattern == 1) { uint32_t p = t % 3000u; return p < 400u || (p >= 600u && p < 1000u); }
    if (s->off == 0) return 1;
    return t % (s->on + s->off) < s->on;
}

/* Run a signal through the tone analyser for `ms`; count events.
 * 把信号送入音频分析器 ms 毫秒；统计各事件。 */
static void run_cp(const sig_t *s, uint32_t ms, float noise, int ev_count[5], int voice)
{
    cp_tracker_t t;
    cp_reset(&t);
    int16_t b[LG_BLOCK_N];
    uint64_t k = 0;
    memset(ev_count, 0, 5 * sizeof(int));
    for (uint32_t blk = 0; blk < ms / LG_BLOCK_MS; blk++) {
        for (int i = 0; i < LG_BLOCK_N; i++, k++) {
            uint32_t tm = (uint32_t)(k / 8u);
            float v = rnd(noise);
            if (voice) { if (tm % 300u < 200u) v += rnd(450.f); }
            else if (sig_on(s, tm)) {
                v += s->a * (float)sin(2 * 3.14159265 * s->f1 * (double)k / 8000.0);
                if (s->f2 > 0) v += s->a * (float)sin(2 * 3.14159265 * s->f2 * (double)k / 8000.0);
            }
            b[i] = (int16_t)v;
        }
        tone_block_t tb = tones_analyze(b, LG_BLOCK_N);
        ev_count[cp_feed(&t, &tb)]++;
    }
}

static void test_tones(void)
{
    int ev[5];
    struct { const char *name; sig_t s; int dial, ring, busy; } cases[] = {
        { "CN dial 450",          { 450, 0, 300, 0, 0, 0 },        1, 0, 0 },
        { "CN ringback 1/4",      { 450, 0, 200, 1000, 4000, 0 },  0, 1, 0 },
        { "CN busy .35/.35",      { 450, 0, 300, 350, 350, 0 },    0, 0, 1 },
        { "CN congestion .7/.7",  { 450, 0, 300, 700, 700, 0 },    0, 0, 1 },
        { "DE ringback 425 1/4",  { 425, 0, 200, 1000, 4000, 0 },  0, 1, 0 },
        { "DE busy 425 .48/.48",  { 425, 0, 300, 480, 480, 0 },    0, 0, 1 },
        { "US dial 350+440",      { 350, 440, 200, 0, 0, 0 },      1, 0, 0 },
        { "US ringback 2/4",      { 440, 480, 150, 2000, 4000, 0 },0, 1, 0 },
        { "US busy .5/.5",        { 480, 620, 200, 500, 500, 0 },  0, 0, 1 },
        { "US reorder .3/.2",     { 480, 620, 200, 300, 200, 0 },  0, 0, 1 },
        { "UK busy 400 .375",     { 400, 0, 300, 375, 375, 0 },    0, 0, 1 },
        { "UK double ring",       { 400, 450, 150, 0, 0, 1 },      0, 1, 0 },
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        run_cp(&cases[i].s, 15000, 6.f, ev, 0);
        int dial = ev[CP_DIALTONE] > 0, ring = ev[CP_RINGBACK] > 0, busy = ev[CP_BUSY] > 0;
        /* A ringback's 1-2 s burst may also count as a short "dial tone"; the dialer only looks for dial tone before dialing.
         * 回铃音 1-2 s 的音段也可能被算作短“拨号音”；拨号器只在拨号前寻找拨号音。 */
        CHECK((cases[i].dial ? dial : 1) && ring == cases[i].ring && busy == cases[i].busy && ev[CP_VOICE] == 0,
              "%s: dial %d ring %d busy %d voice %d", cases[i].name, ev[CP_DIALTONE], ev[CP_RINGBACK], ev[CP_BUSY], ev[CP_VOICE]);
    }
    sig_t none = { 0, 0, 0, 0, 0, 0 };
    run_cp(&none, 5000, 0.f, ev, 1);
    CHECK(ev[CP_VOICE] >= 1 && ev[CP_BUSY] == 0 && ev[CP_RINGBACK] == 0, "voice: voice %d", ev[CP_VOICE]);
    run_cp(&none, 5000, 6.f, ev, 0);
    CHECK(ev[CP_VOICE] == 0 && ev[CP_DIALTONE] == 0 && ev[CP_BUSY] == 0, "line noise only gives no event");
    sig_t weak = { 450, 0, 30, 350, 350, 0 };            /* -20 dB busy tone in noise / 噪声中 -20 dB 的忙音 */
    run_cp(&weak, 8000, 6.f, ev, 0);
    CHECK(ev[CP_BUSY] >= 1, "weak busy tone detected (%d)", ev[CP_BUSY]);
}

static void test_dtmf(void)
{
    player_t *p = malloc(sizeof *p);
    player_clear(p);
    const char *keys = "0123456789*#ABCD";
    CHECK(player_add_digits(p, keys), "queue digits");
    char got[32] = { 0 };
    int n = 0;
    dtmf_rx_t rx;
    dtmf_rx_reset(&rx);
    int16_t b[LG_DTMF_N];
    while (player_busy(p)) {
        for (int i = 0; i < LG_DTMF_N; i++) b[i] = (int16_t)(player_next(p) + rnd(5.f));
        char k = dtmf_rx_feed(&rx, b, LG_DTMF_N);
        if (k && n < 31) got[n++] = k;
    }
    CHECK(strcmp(got, keys) == 0, "DTMF round trip: got '%s'", got);
    CHECK(!player_add_digits(p, "12x"), "bad digit rejected");

    /* Pre-emphasis: high tone 2 dB above low tone (ETSI ES 203 021-3).
     * 预加重：高频音比低频音高 2 dB。 */
    player_clear(p);
    player_add_digits(p, "1");
    double e_lo = 0, e_hi = 0;
    for (int i = 0; i < 800; i++) {
        double v = player_next(p);
        e_lo += v * sin(2 * 3.14159265 * 697 * i / 8000.0);
        e_hi += v * sin(2 * 3.14159265 * 1209 * i / 8000.0);
    }
    double db = 20 * log10(fabs(e_hi) / fabs(e_lo));
    CHECK(db > 1.0 && db < 4.0, "DTMF high/low tone level difference %.2f dB (must be 1..4)", db);

    /* A single 1 kHz beep must never be read as a key. / 单个 1 kHz 提示音绝不能被识别为按键。 */
    player_clear(p);
    player_add(p, 1000, 0, LG_BEEP_AMPL, 500);
    int keys_seen = 0;
    dtmf_rx_reset(&rx);
    while (player_busy(p)) {
        for (int i = 0; i < LG_DTMF_N; i++) b[i] = player_next(p);
        keys_seen += dtmf_rx_feed(&rx, b, LG_DTMF_N) != 0;
    }
    CHECK(keys_seen == 0, "beep is not a key");

    /* Read-back of two 20-digit numbers fits the player. / 两个 20 位号码的读回能放进播放器。 */
    player_clear(p);
    int ok = 1;
    for (int k = 0; k < 40; k++) ok &= player_add_digit_beeps(p, '0');
    CHECK(ok, "player holds the longest read-back");
    free(p);
}

static void test_keypad(void)
{
    keypad_t k;
    keypad_reset(&k);
    const char *seq = "13800138000#";
    kp_action_t a = KP_NONE;
    for (const char *c = seq; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_SAVE && k.slot == 0 && strcmp(k.number, "13800138000") == 0, "plain number saved to slot 1");
    a = KP_NONE;
    for (const char *c = "*2075512345678#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_SAVE && k.slot == 1 && strcmp(k.number, "075512345678") == 0, "*2 number");
    a = KP_NONE; for (const char *c = "*1#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_DELETE && k.slot == 0, "*1# delete");
    a = KP_NONE; for (const char *c = "*7#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_READBACK, "*7#");
    a = KP_NONE; for (const char *c = "*8#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_TEST, "*8#");
    a = KP_NONE; for (const char *c = "*0#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_CLEAR_ALL, "*0#");
    a = KP_NONE; for (const char *c = "*9#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_ERROR, "*9# is an error");
    a = KP_NONE; for (const char *c = "123**13800#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_ERROR, "'*' inside a number is an error");
    a = KP_NONE; for (const char *c = "**13800#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_SAVE && strcmp(k.number, "13800") == 0, "** restarts the entry");
    a = KP_NONE; for (const char *c = "123456789012345678901#"; *c; c++) a = keypad_key(&k, *c);
    CHECK(a == KP_ERROR, "21 digits too long");
    a = keypad_key(&k, '#');
    CHECK(a == KP_ERROR, "lone # is an error");
}

static void test_settings(void)
{
    static uint8_t area[1024];
    memset(area, 0xFF, sizeof area);
    lg_settings_t s, t;
    uint32_t seq, next;
    CHECK(!settings_scan(area, sizeof area, &t, &seq, &next) && next == 0 && settings_count(&t) == 0, "empty area");
    memset(&s, 0, sizeof s);
    strcpy(s.num[0], "13800138000");
    settings_encode(&s, 1, area);
    strcpy(s.num[1], "0755123");
    settings_encode(&s, 2, area + 64);
    CHECK(settings_scan(area, sizeof area, &t, &seq, &next) && seq == 2 && next == 128 &&
          strcmp(t.num[0], "13800138000") == 0 && strcmp(t.num[1], "0755123") == 0, "newest record wins");
    /* A torn write (power lost) is skipped. / 写了一半的记录（掉电）被跳过。 */
    strcpy(s.num[0], "999");
    settings_encode(&s, 3, area + 128);
    area[128 + 20] ^= 0x01;
    CHECK(settings_scan(area, sizeof area, &t, &seq, &next) && seq == 2 && next == 192, "corrupt record ignored");
    for (uint32_t o = 0; o < sizeof area; o += 64) settings_encode(&s, 10 + o / 64, area + o);
    CHECK(settings_scan(area, sizeof area, &t, &seq, &next) && next == sizeof area, "full area reported");
    CHECK(lg_crc32((const uint8_t *)"123456789", 9) == 0xCBF43926u, "CRC-32 check value");
}

static void test_policy(void)
{
    lg_persist_t p;
    policy_init(&p);
    CHECK(policy_motion(&p, 100) == MOT_DISARMED, "disarmed ignores motion");
    CHECK(policy_arm_update(&p, 1, 1000) == 1, "armed");
    CHECK(policy_motion(&p, 1000 + LG_EXIT_DELAY_S - 1) == MOT_EXIT_DELAY, "exit delay");
    CHECK(policy_motion(&p, 1000 + LG_EXIT_DELAY_S) == MOT_CHECK, "after exit delay");
    policy_person_sent(&p, 2000);
    CHECK(policy_motion(&p, 2000 + LG_PERSON_MIN_GAP_S - 1) == MOT_TOO_SOON, "5 min gap");
    CHECK(policy_take_repeat(&p, 2000 + LG_REPEAT_DELAY_S - 1) == 0, "repeat not yet");
    CHECK(policy_next_wake_s(&p, 2000) == LG_REPEAT_DELAY_S, "wake for the repeat");
    CHECK(policy_take_repeat(&p, 2000 + LG_REPEAT_DELAY_S) == LG_CODE_PERSON, "repeat due");
    CHECK(policy_take_repeat(&p, 2000 + LG_REPEAT_DELAY_S + 5) == 0, "repeat only once");
    uint32_t t = 3000;
    for (int i = 1; i < LG_PERSON_MAX_PER_DAY; i++) { t += LG_PERSON_MIN_GAP_S; policy_person_sent(&p, t); }
    t += LG_PERSON_MIN_GAP_S;
    CHECK(policy_motion(&p, t) == MOT_DAY_LIMIT, "daily limit");
    CHECK(policy_motion(&p, 2000 + 86400) == MOT_CHECK, "new day");
    CHECK(policy_battery(&p, 5000, 3300) == 1 && policy_battery(&p, 6000, 3300) == 0 &&
          policy_battery(&p, 5000 + 86400, 3300) == 1, "low battery once per day");
    CHECK(policy_arm_update(&p, 0, 9000) == -1 && p.repeat_at == 0, "disarm clears repeat");
}

/* ------------------- analog camera (composite video) ------------------- */
static uint8_t s_pat[SYN_H * SYN_W], s_patcol[SYN_H * SYN_W];

static void make_pattern(void)
{
    for (int y = 0; y < SYN_H; y++)
        for (int x = 0; x < SYN_W; x++) {
            int v = 30 + x + (int)(40.0 * sin(y / 12.0));      /* smooth: easy to compare / 平滑：便于比较 */
            if (x >= 60 && x < 100 && y >= 40 && y < 80) v = 230; /* a bright window / 一扇亮窗 */
            s_pat[y * SYN_W + x] = (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
            s_patcol[y * SYN_W + x] = (uint8_t)(x >= 110 && x < 150 && y >= 10 && y < 50);
        }
}

/* Mean |decoded - expected| over the picture (edges of the bright window
 * excluded), -1 if decoding failed. / 全图平均误差（不含亮窗边缘），解码失败返回 -1。 */
static double decode_error(synth_t *syn, cvbs_info_t *inf, double *color_err)
{
    static vis_frame_t fr;
    if (fake_capture(syn, &fr, inf) != CVBS_OK) return -1.0;
    double sum = 0, csum = 0; int n = 0, cn = 0;
    for (int y = 2; y < LG_VIS_H - 2; y++)
        for (int x = 2; x < LG_VIS_W - 2; x++) {
            int ex = synth_expect(syn, x, y);
            int edge = (x >= 28 && x <= 31) || (x >= 48 && x <= 51) || (y >= 18 && y <= 21) || (y >= 38 && y <= 41);
            if (edge) continue;
            double e = fabs((double)fr.px[y][x] - ex);
            sum += e; n++;
            if (x >= 57 && x < 73 && y >= 7 && y < 23) { csum += e; cn++; }   /* inside the coloured area / 彩色区域内 */
        }
    if (color_err) *color_err = cn ? csum / cn : 0;
    return sum / n;
}

static void test_cvbs(void)
{
    synth_t syn;
    cvbs_info_t inf;
    double e, ce;
    make_pattern();
    struct { const char *name; int ntsc; double ppm, gain, noise, drift, chroma, maxerr; } cases[] = {
        { "PAL nominal",                  0,      0, 1.0, 2, 0,   0,   6 },
        { "NTSC nominal",                 1,      0, 1.0, 2, 0,   0,   6 },
        { "PAL, sample clock +1 %",       0,  10000, 1.0, 2, 0,   0,   6 },
        { "PAL, sample clock -1 %",       0, -10000, 1.0, 2, 0,   0,   6 },
        { "NTSC, sample clock +1 %",      1,  10000, 1.0, 2, 0,   0,   6 },
        { "PAL, weak signal (60 %) + noise", 0,   0, 0.6, 4, 0,   0,   8 },
        { "NTSC, clamp drift 40 mV",      1,      0, 1.0, 2, 40,  0,   6 },
        { "PAL, strong colour 300 mV",    0,      0, 1.0, 2, 0, 300,   8 },
        { "NTSC, strong colour 300 mV",   1,      0, 1.0, 2, 0, 300,   8 },
    };
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        synth_defaults(&syn);
        syn.ntsc = cases[i].ntsc; syn.ppm = cases[i].ppm; syn.gain = cases[i].gain;
        syn.noise_mv = cases[i].noise; syn.drift_mv = cases[i].drift; syn.chroma_mv = cases[i].chroma;
        syn.img = s_pat; syn.color = s_patcol;
        e = decode_error(&syn, &inf, &ce);
        CHECK(e >= 0 && e <= cases[i].maxerr && ce <= cases[i].maxerr + 4 &&
              inf.std == (cases[i].ntsc ? CVBS_NTSC : CVBS_PAL),
              "video %s: %s, std %d, half-lines %d, error %.1f (colour area %.1f), sync %d counts, missed %d",
              cases[i].name, cvbs_err_name(inf.err), inf.std, inf.half_lines, e, ce, inf.sync_amp, inf.missed);
    }
    /* The capture may start anywhere, including in field 2. / 采集可从任意位置开始，包括第二场。 */
    int bad = 0;
    for (int std = 0; std < 2; std++)
        for (int k = 0; k < 10; k++) {
            synth_defaults(&syn);
            syn.ntsc = std; syn.img = s_pat; syn.color = s_patcol; syn.chroma_mv = 150;
            syn.t0_us = 3917.0 * k + 123.0; syn.rng = 1000u + (uint32_t)k;
            e = decode_error(&syn, &inf, 0);
            if (!(e >= 0 && e <= 6)) { bad++; printf("  start %.0f us %s: %s error %.1f\n", syn.t0_us, std ? "NTSC" : "PAL", cvbs_err_name(inf.err), e); }
        }
    CHECK(bad == 0, "video: 20 captures starting at different times (%d bad)", bad);
    /* A still scene must look still: no false motion from sync jitter or colour.
     * 静止场景必须保持静止：同步抖动或彩色不能造成假运动。 */
    for (int std = 0; std < 2; std++) {
        static vis_frame_t fr[LG_VIS_FRAMES];
        int ok = 1;
        for (int i = 0; i < LG_VIS_FRAMES; i++) {
            synth_defaults(&syn);
            syn.ntsc = std; syn.img = s_pat; syn.color = s_patcol; syn.chroma_mv = 200; syn.noise_mv = 3;
            syn.t0_us = 5000.0 + 6007.0 * i; syn.rng = 50u + (uint32_t)i; syn.ppm = 3000;
            ok &= fake_capture(&syn, &fr[i], &inf) == CVBS_OK;
        }
        vis_report_t r;
        vis_result_t v = vis_analyze(fr, LG_VIS_FRAMES, &r);
        CHECK(ok && v == VIS_NO_PERSON && r.hits == 0, "video %s: still scene stays still -> %s (hits %d, area %d)",
              std ? "NTSC" : "PAL", vis_result_name(v), r.hits, r.best_area);
    }
    /* No camera signal. / 没有摄像头信号。 */
    synth_defaults(&syn);
    syn.img = s_pat; syn.gain = 0.0;
    e = decode_error(&syn, &inf, 0);
    CHECK(e < 0 && inf.err == CVBS_NO_SIGNAL, "video: flat input -> %s", cvbs_err_name(inf.err));
}

static vis_result_t run_scene(cam_scene_t sc, int ntsc, vis_report_t *rep)
{
    static vis_frame_t fr[LG_VIS_FRAMES];
    sim_reset();
    g_sim.scene = sc;
    g_sim.cam_ntsc = ntsc;
    hal_cam_on();
    for (int i = 0; i < LG_CAM_WARMUP_FRAMES; i++) hal_cam_frame(&fr[0]);
    for (int i = 0; i < LG_VIS_FRAMES; i++) hal_cam_frame(&fr[i]);
    return vis_analyze(fr, LG_VIS_FRAMES, rep);
}

static void test_vision(void)
{
    vis_report_t r;
    vis_result_t v;
    for (int ntsc = 0; ntsc < 2; ntsc++) {
        const char *sd = ntsc ? "NTSC" : "PAL";
        v = run_scene(CAM_PERSON, ntsc, &r);
        CHECK(v == VIS_PERSON, "%s walking person -> %s (hits %d area %d w %d h %d)", sd, vis_result_name(v), r.hits, r.best_area, r.best_w, r.best_h);
        v = run_scene(CAM_CAT, ntsc, &r);
        CHECK(v == VIS_NO_PERSON, "%s cat -> %s (hits %d area %d w %d h %d)", sd, vis_result_name(v), r.hits, r.best_area, r.best_w, r.best_h);
        v = run_scene(CAM_EMPTY, ntsc, &r);
        CHECK(v == VIS_NO_PERSON, "%s empty room -> %s (hits %d area %d)", sd, vis_result_name(v), r.hits, r.best_area);
        v = run_scene(CAM_LIGHT, ntsc, &r);
        CHECK(v == VIS_LIGHT_CHANGE || v == VIS_NO_PERSON, "%s lamp switched on -> %s (hits %d)", sd, vis_result_name(v), r.hits);
        v = run_scene(CAM_DARK, ntsc, &r);
        CHECK(v == VIS_DARK, "%s dark -> %s (mean %d)", sd, vis_result_name(v), r.mean);
    }
    vis_frame_t one;
    for (int y = 0; y < LG_VIS_H; y++) for (int x = 0; x < LG_VIS_W; x++) one.px[y][x] = 3;
    CHECK(vis_analyze(&one, 1, &r) == VIS_DARK, "one dark frame -> dark (IR light check)");
    for (int y = 0; y < LG_VIS_H; y++) for (int x = 0; x < LG_VIS_W; x++) one.px[y][x] = 120;
    CHECK(vis_analyze(&one, 1, &r) == VIS_NO_PERSON, "one bright frame -> not dark");
}

/* ------------------------ whole-device scenarios ------------------------ */
static void save_number(const char *n)
{
    lg_settings_t s;
    memset(&s, 0, sizeof s);
    strcpy(s.num[0], n);
    hal_settings_save(&s);
}

/* Device armed long ago, PIR fires at t = 0. / 设备早已布防，t = 0 时 PIR 触发。 */
static void prepare_armed(void)
{
    save_number("13800138000");
    lg_persist_t p;
    policy_init(&p);
    p.armed = 1; p.armed_at = g_sim.now_s_base - 3600;
    hal_persist_save(&p);
    g_sim.pir = 1;
}

/* What the Android app makes of the calls: a simple mirror of
 * BurstDecoder.java. Returns the number of codes; *quick = calls that came
 * within the redial window (the app would let them ring: never allowed for
 * the device's own calls).
 * Android App 对这些来电的理解：BurstDecoder.java 的简单镜像。返回代码个数；
 * *quick = 在重拨窗口内到达的来电（App 会放行响铃：设备自己的来电绝不允许如此）。 */
static int app_view(int *codes, int max, int *quick)
{
    int n = 0;
    *quick = 0;
    for (int i = 0; i < g_sim.n_calls; i++) {
        uint32_t d = i ? g_sim.call_ms[i] - g_sim.call_ms[i - 1] : 0xFFFFFFFFu;
        if (i && d <= LG_APP_REDIAL_MS) { (*quick)++; continue; }
        if (d > LG_APP_BURST_END_MS) { if (n < max) codes[n] = 0; n++; }
        if (n <= max) codes[n - 1]++;
    }
    return n;
}

static void test_scenarios(void)
{
    int codes[8], nc, quick;
    /* 1. Person, free line, app rejects: exactly one call to the right number.
     * 1. 有人、线路空闲、App 拒接：正好一次呼叫，号码正确。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_REJECT; prepare_armed();
    app_wake();
    CHECK(g_sim.n_calls == 1 && strcmp(g_sim.called[0], "13800138000") == 0 && g_sim.violations == 0,
          "person -> 1 call (calls %d '%s', violations %d)", g_sim.n_calls, g_sim.called[0], g_sim.violations);
    CHECK(g_sim.call_ms[0] > LG_ENTRY_DELAY_S * 1000u && g_sim.call_ms[0] < LG_ENTRY_DELAY_S * 1000u + 30000u,
          "call placed after the entry delay (at %u ms)", g_sim.call_ms[0]);

    /* 2. Same, but a family member is on the house phone for 10 minutes.
     *    The device must wait, never touch the line, then call.
     * 2. 同上，但家人用家里电话通话 10 分钟。设备必须等待、绝不碰线路，之后再拨。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_REJECT; prepare_armed();
    g_sim.house_offhook[0] = (span_t){ 20000, 620000 }; g_sim.n_house = 1;
    app_wake();
    CHECK(g_sim.n_calls == 1 && g_sim.violations == 0 && g_sim.call_ms[0] > 620000u && g_sim.call_ms[0] < 660000u,
          "busy house line: waited, then called at %u ms (calls %d, violations %d)", g_sim.call_ms[0], g_sim.n_calls, g_sim.violations);

    /* 3. Incoming call ringing when the alert is due: no answer by mistake.
     * 3. 报警时正好有来电振铃：不能误接。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_REJECT; prepare_armed();
    g_sim.ringing[0] = (span_t){ 25000, 60000 }; g_sim.n_ring = 1;
    app_wake();
    CHECK(g_sim.n_calls == 1 && g_sim.violations == 0 && g_sim.call_ms[0] > 60000u,
          "ringing line: waited (call at %u ms, violations %d)", g_sim.call_ms[0], g_sim.violations);

    /* 4. Someone lifts a house phone during our call: hang up fast, retry later.
     * 4. 通话中家人拿起电话：迅速挂机，稍后重试。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_RING_FOREVER; prepare_armed();
    g_sim.house_offhook[0] = (span_t){ LG_ENTRY_DELAY_S * 1000u + 12000u, LG_ENTRY_DELAY_S * 1000u + 70000u }; g_sim.n_house = 1;
    app_wake();
    CHECK(g_sim.max_hook_overlap_ms > 0 && g_sim.max_hook_overlap_ms <= LG_LOOP_SETTLE_MS + 100u,
          "extension lifted: we left the line after %u ms", g_sim.max_hook_overlap_ms);
    CHECK(g_sim.n_calls >= 1 && g_sim.violations == 0, "extension case: calls %d violations %d", g_sim.n_calls, g_sim.violations);

    /* 5. Cat walks by: no call. / 5. 猫走过：不打电话。 */
    sim_reset(); g_sim.scene = CAM_CAT; prepare_armed();
    app_wake();
    CHECK(g_sim.n_calls == 0 && g_sim.hook_events == 0, "cat: no call (calls %d)", g_sim.n_calls);

    /* 6. Disarmed: PIR fires, camera stays off. / 6. 撤防：PIR 触发，摄像头不开。 */
    sim_reset(); g_sim.scene = CAM_PERSON; prepare_armed(); g_sim.armed = 0;
    app_wake();
    CHECK(g_sim.n_calls == 0 && g_sim.cam_frames == 0, "disarmed: nothing");

    /* 7. Mobile without the app (it would ring): hang up after 2 ringbacks.
     * 7. 手机没装 App（会响铃）：两次回铃后挂机。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_RING_FOREVER; prepare_armed();
    app_wake();
    CHECK(g_sim.n_calls == 1, "mobile rings: 1 call (calls %d)", g_sim.n_calls);

    /* 8. TEST code via the keypad, then 2 calls with gaps the app groups.
     * 8. 通过键盘发送测试代码，然后 2 次呼叫，间隔让 App 能归为一组。 */
    sim_reset(); g_sim.mobile = MOB_REJECT; g_sim.pir = 0; g_sim.setup_btn = 1; g_sim.wake_reason = WAKE_PIN;
    g_sim.setup_keys = "13800138000#|*8#,";
    app_wake();
    lg_settings_t s;
    hal_settings_load(&s);
    CHECK(strcmp(s.num[0], "13800138000") == 0, "setup: number typed on the house phone was saved ('%s')", s.num[0]);
    CHECK(g_sim.n_calls == LG_CODE_TEST && g_sim.violations == 0, "test code: %d calls (want %d)", g_sim.n_calls, LG_CODE_TEST);
    if (g_sim.n_calls >= 2) {
        uint32_t gap = g_sim.call_ms[1] - g_sim.call_ms[0];
        CHECK(gap > LG_APP_REDIAL_MS + 10000u && gap < LG_APP_BURST_END_MS - 10000u,
              "calls of one burst %u ms apart (> redial window 25 s, < app burst end 120 s)", gap);
    }
    nc = app_view(codes, 8, &quick);
    CHECK(nc == 1 && codes[0] == LG_CODE_TEST && quick == 0, "app sees code %d (codes %d, quick calls %d)", codes[0], nc, quick);

    /* 9. Owner comes home and disarms during the entry delay: no call.
     * 9. 主人回家并在进入延时内撤防：不打电话。 */
    sim_reset(); g_sim.scene = CAM_PERSON; prepare_armed();
    g_sim.armed = 1;
    app_wake();   /* baseline: would call / 基线：会打电话 */
    int base = g_sim.n_calls;
    sim_reset(); g_sim.scene = CAM_PERSON; prepare_armed();
    /* disarm switch is read during the entry delay; simulate by disarming now (armed persisted) */
    /* 进入延时中会读取布防开关；这里直接撤防来模拟（持久状态仍是布防） */
    g_sim.armed = 0;
    app_wake();
    CHECK(base == 1 && g_sim.n_calls == 0, "disarm in time -> no call");

    /* 10. Camera broken: PIR alone still raises the alarm.
     * 10. 摄像头损坏：仅凭 PIR 仍然报警。 */
    sim_reset(); g_sim.scene = CAM_BROKEN; g_sim.mobile = MOB_REJECT; prepare_armed();
    app_wake();
    CHECK(g_sim.n_calls == 1, "camera broken -> PIR alarm (calls %d)", g_sim.n_calls);

    /* 11. Low battery: LOW BATTERY code, once. / 11. 电量低：发送一次低电量代码。 */
    sim_reset(); g_sim.mobile = MOB_REJECT; prepare_armed(); g_sim.pir = 0; g_sim.wake_reason = WAKE_RTC;
    g_sim.battery_mv = 3400;
    app_wake();
    int first = g_sim.n_calls;
    app_wake();
    CHECK(first == LG_CODE_LOW_BATTERY && g_sim.n_calls == first, "low battery: %d calls, then none (%d)", first, g_sim.n_calls);
    nc = app_view(codes, 8, &quick);
    CHECK(nc == 1 && codes[0] == LG_CODE_LOW_BATTERY && quick == 0, "app sees low battery (codes %d, first %d, quick %d)", nc, codes[0], quick);

    /* 12. Mobile switched off (announcement): call ends on voice, quickly.
     * 12. 手机关机（录音通知）：听到语音即结束，很快。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_OFF; prepare_armed();
    app_wake();
    CHECK(g_sim.n_calls == 1 && g_sim.violations == 0, "mobile off: 1 call");

    /* 13. Person and low battery in the same wake-up: two separate codes,
     *     never one merged "4" (the app must see 1, then 3).
     * 13. 同一次唤醒中既有人又电量低：两个独立代码，绝不能合并成“4”（App 必须看到 1，然后 3）。 */
    sim_reset(); g_sim.scene = CAM_PERSON; g_sim.mobile = MOB_REJECT; prepare_armed();
    g_sim.battery_mv = 3400;
    app_wake();
    nc = app_view(codes, 8, &quick);
    CHECK(g_sim.n_calls == 4 && nc == 2 && codes[0] == LG_CODE_PERSON && codes[1] == LG_CODE_LOW_BATTERY && quick == 0 && g_sim.violations == 0,
          "person + low battery -> app sees %d codes (%d, %d), quick %d, calls %d", nc, codes[0], nc > 1 ? codes[1] : 0, quick, g_sim.n_calls);

    /* 14. Family takes the line for 3 minutes between two calls of a burst:
     *     the device sends the whole code again, and the app's last code is right.
     * 14. 一组呼叫的两次之间家人占线 3 分钟：设备整组重发，App 最后看到的代码正确。 */
    sim_reset(); g_sim.mobile = MOB_REJECT; prepare_armed(); g_sim.pir = 0; g_sim.wake_reason = WAKE_RTC;
    g_sim.battery_mv = 3400;
    app_wake();
    uint32_t c0 = g_sim.call_ms[0];
    sim_reset(); g_sim.mobile = MOB_REJECT; prepare_armed(); g_sim.pir = 0; g_sim.wake_reason = WAKE_RTC;
    g_sim.battery_mv = 3400;
    g_sim.house_offhook[0] = (span_t){ c0 + 10000u, c0 + 190000u }; g_sim.n_house = 1;
    app_wake();
    nc = app_view(codes, 8, &quick);
    CHECK(nc >= 2 && codes[nc - 1] == LG_CODE_LOW_BATTERY && quick == 0 && g_sim.violations == 0,
          "busy between calls -> code resent; app's last code %d (codes %d, quick %d, violations %d)",
          nc ? codes[nc - 1] : 0, nc, quick, g_sim.violations);
}

int main(void)
{
    g_verbose = getenv("LG_VERBOSE") != NULL;
    tones_init();
    tonegen_init();
    test_tones();
    test_dtmf();
    test_keypad();
    test_settings();
    test_policy();
    test_cvbs();
    test_vision();
    test_scenarios();
    printf("%d passed, %d failed\n", s_pass, s_fail);
    return s_fail ? 1 : 0;
}
