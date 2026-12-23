/*
 * fake_hal.c -- see fake_hal.h. Time runs in audio samples (8 per ms), so
 * every signal is continuous and every test is exactly repeatable.
 * fake_hal.c —— 见 fake_hal.h。时间以音频样本为单位（每毫秒 8 个），所以所有信号连续，每个测试都可精确重复。
 */
#include "fake_hal.h"
#include "hal.h"
#include "lg_config.h"
#include "tones.h"
#include "tonegen.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

sim_t g_sim;
int g_verbose;

static uint64_t s_samp;                 /* simulated time in samples / 以样本计的模拟时间 */
static int s_hook, s_audio, s_setup, s_ir;
static player_t *s_player;
static uint32_t s_hook_on_ms, s_overlap_ms, s_setup_start;
static lg_persist_t s_persist;
static int s_persist_valid;
static uint32_t s_cam_rng = 99u;      /* camera timing randomness / 摄像头时序随机数 */
static lg_settings_t s_settings;
static int s_settings_valid;

/* exchange / 交换机 */
typedef enum { EX_IDLE, EX_DIAL, EX_COLLECT, EX_CONNECTING } ex_state_t;
static ex_state_t s_ex;
static char s_digits[24];
static int s_ndig;
static uint32_t s_last_digit_ms, s_conn_ms;
static int16_t s_txbuf[LG_DTMF_N];
static int s_ntx;
static dtmf_rx_t s_exrx;
static uint32_t s_rand = 12345;

uint32_t sim_time_ms(void) { return (uint32_t)(s_samp / 8u); }

static int in_spans(const span_t *s, int n, uint32_t t, uint32_t *start)
{
    for (int i = 0; i < n; i++)
        if (t >= s[i].start_ms && t < s[i].end_ms) { if (start) *start = s[i].start_ms; return 1; }
    return 0;
}
static int house_offhook(uint32_t t) { return in_spans(g_sim.house_offhook, g_sim.n_house, t, 0); }
static int ringing_at(uint32_t t)
{
    uint32_t st;
    if (!in_spans(g_sim.ringing, g_sim.n_ring, t, &st)) return 0;
    return (t - st) % 5000u < 1000u;      /* 1 s on, 4 s off (China) / 1 秒通 4 秒断（中国） */
}
static int rang_recently(uint32_t t, uint32_t window)
{
    for (uint32_t d = 0; d <= window && d <= t; d += 25) if (ringing_at(t - d)) return 1;
    return 0;
}

void sim_reset(void)
{
    memset(&g_sim, 0, sizeof g_sim);
    g_sim.armed = 1;
    g_sim.battery_mv = 3900;
    g_sim.wake_reason = WAKE_PIN;
    g_sim.now_s_base = 1000000;
    g_sim.setup_lift_ms = 2000;
    s_samp = 0; s_hook = 0; s_audio = 0; s_setup = 0; s_player = 0; s_overlap_ms = 0;
    s_ex = EX_IDLE; s_persist_valid = 0; s_settings_valid = 0; s_rand = 12345; s_cam_rng = 99u;
    g_sim.cam_chroma_mv = 150.0;
    memset(&s_settings, 0, sizeof s_settings);
}

static void step_checks(void)
{
    uint32_t t = sim_time_ms();
    if (s_hook && house_offhook(t)) {
        s_overlap_ms++;
        if (s_overlap_ms > g_sim.max_hook_overlap_ms) g_sim.max_hook_overlap_ms = s_overlap_ms;
    } else {
        s_overlap_ms = 0;
    }
    if (s_hook && ringing_at(t)) g_sim.violations++;       /* never off-hook during a ring / 振铃时绝不能摘机 */
}

void sim_advance(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++) { s_samp += 8; step_checks(); }
}

/* ------------------------------ signals -------------------------------- */
static float tone(float f, float a, uint64_t k) { return a * (float)sin(2.0 * 3.14159265358979 * f * (double)k / 8000.0); }
static int cad(uint32_t t, uint32_t on, uint32_t off) { return t % (on + off) < on; }
static float noise(float a)
{
    s_rand = s_rand * 1103515245u + 12345u;
    return a * ((float)((s_rand >> 16) & 0x7FFF) / 16384.0f - 1.0f);
}
static float voice(uint32_t t) { return cad(t, 200, 100) ? noise(450.f) : noise(8.f); }

static void exchange_tx(int16_t tx)
{
    if (s_ex != EX_DIAL && s_ex != EX_COLLECT) return;
    s_txbuf[s_ntx++] = tx;
    if (s_ntx < LG_DTMF_N) return;
    s_ntx = 0;
    char k = dtmf_rx_feed(&s_exrx, s_txbuf, LG_DTMF_N);
    if (k && s_ndig < 23) {
        s_digits[s_ndig++] = k; s_digits[s_ndig] = 0;
        s_last_digit_ms = sim_time_ms();
        s_ex = EX_COLLECT;
    }
}

static void exchange_step(uint32_t t)
{
    if (s_ex == EX_COLLECT && (s_ndig >= 11 || t - s_last_digit_ms > 3000)) {
        if (g_sim.n_calls < SIM_MAX_CALLS) {
            strcpy(g_sim.called[g_sim.n_calls], s_digits);
            g_sim.call_ms[g_sim.n_calls] = t;
            g_sim.n_calls++;
        }
        s_conn_ms = t + 2000;           /* network needs ~2 s to reach the mobile / 网络约 2 s 找到手机 */
        s_ex = EX_CONNECTING;
    }
}

/* What the device hears on the line at sample k. / 设备在第 k 个样本听到的线路信号。 */
static float line_signal(uint64_t k)
{
    uint32_t t = (uint32_t)(k / 8u);
    float v = noise(4.f);
    if (s_setup) {                                   /* house phone wired to the device / 电话机接到设备 */
        uint32_t ts = t - s_setup_start;
        const char *keys = g_sim.setup_keys ? g_sim.setup_keys : "";
        uint32_t at = g_sim.setup_lift_ms + 1500;
        for (; *keys; keys++) {
            if (*keys == '|') { at += 25000; continue; }
            if (*keys == ',') { at += 1000; continue; }
            if (ts >= at && ts < at + 100) {
                uint16_t lo, hi;
                if (dtmf_freqs(*keys, &lo, &hi)) v += tone(lo, 300, k) + tone(hi, 350, k);
            }
            at += 250;
        }
        return v;
    }
    if (!s_hook) return v;
    if (house_offhook(t) && t - s_hook_on_ms > 1000) v += voice(t);    /* person says "hello?" / 有人说“喂？” */
    switch (s_ex) {
    case EX_DIAL: v += tone(450, 300, k); break;
    case EX_CONNECTING:
        if (t < s_conn_ms) break;
        switch (g_sim.mobile) {
        case MOB_REJECT:       if (t >= s_conn_ms + 1000 && cad(t - s_conn_ms - 1000, 350, 350)) v += tone(450, 300, k); break;
        case MOB_RING_FOREVER: if (cad(t - s_conn_ms, 1000, 4000)) v += tone(450, 200, k); break;
        case MOB_ANSWER:
            if (t < s_conn_ms + 5000) { if (cad(t - s_conn_ms, 1000, 4000)) v += tone(450, 200, k); }
            else v += voice(t);
            break;
        case MOB_OFF:          if (t >= s_conn_ms + 500) v += voice(t); break;
        }
        break;
    default: break;
    }
    return v;
}

/* -------------------------------- HAL ---------------------------------- */
void hal_init(void) {}
uint32_t hal_wake_reason(void) { return g_sim.wake_reason; }
void hal_clock_fast(int on) { (void)on; }
uint32_t hal_now_s(void) { return g_sim.now_s_base + sim_time_ms() / 1000u; }
uint32_t hal_ms(void) { return sim_time_ms(); }
void hal_delay_ms(uint32_t ms) { sim_advance(ms); }
void hal_sleep_ms(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i += 25) { sim_advance(25); if (ringing_at(sim_time_ms())) break; }
}
void hal_standby(uint32_t s) { (void)s; }

int hal_pir(void) { return g_sim.pir; }
int hal_setup_button(void) { return g_sim.setup_btn; }
int hal_armed(void) { return g_sim.armed; }
int hal_ringing(void) { return ringing_at(sim_time_ms()); }
uint32_t hal_battery_mv(void) { return g_sim.battery_mv; }
void hal_led(int on) { (void)on; }

int hal_line_idle(void) { sim_advance(60); return !house_offhook(sim_time_ms()); }

void hal_hook(int on)
{
    uint32_t t = sim_time_ms();
    if (on && !s_hook) {
        g_sim.hook_events++;
        /* The safety rules / 安全规则 */
        if (house_offhook(t)) { g_sim.violations++; if (g_verbose) printf("  VIOLATION: off-hook while house phone in use @%u\n", t); }
        if (rang_recently(t, 6000)) { g_sim.violations++; if (g_verbose) printf("  VIOLATION: off-hook within 6 s of a ring @%u\n", t); }
        if (s_setup) g_sim.violations++;
        s_hook_on_ms = t;
        s_ex = EX_DIAL; s_ndig = 0; s_digits[0] = 0; s_ntx = 0;
        dtmf_rx_reset(&s_exrx);
    }
    if (!on) s_ex = EX_IDLE;
    s_hook = on;
}

float hal_loop_current(void)
{
    if (!s_hook) return 0.f;
    return house_offhook(sim_time_ms()) ? 19.f : 40.f;   /* mA, shared with the extension / 与分机分流 */
}

void hal_setup_mode(int on)
{
    if (on && s_hook) g_sim.violations++;
    s_setup = on; g_sim.setup_mode_on = on;
    if (on) s_setup_start = sim_time_ms();
}

uint32_t hal_local_loop_mv(void)
{
    if (!s_setup) return 0;
    uint32_t ts = sim_time_ms() - s_setup_start;
    const char *keys = g_sim.setup_keys ? g_sim.setup_keys : "";
    uint32_t end = g_sim.setup_lift_ms + 1500;
    for (; *keys; keys++) end += *keys == '|' ? 25000u : *keys == ',' ? 1000u : 250u;
    end += 2000;                                          /* then hangs up / 然后挂机 */
    return (ts >= g_sim.setup_lift_ms && ts < end) ? 900u : 2200u;
}

void hal_audio_start(player_t *p) { s_player = p; s_audio = 1; }
void hal_audio_stop(void) { s_audio = 0; }

int hal_audio_read(int16_t *buf, int n)
{
    for (int i = 0; i < n; i++) {
        int16_t tx = s_player ? player_next(s_player) : 0;
        if (s_hook) exchange_tx(tx);
        float v = line_signal(s_samp) + 0.3f * (float)tx;   /* we also hear what we send / 也会听到自己发送的信号 */
        if (v > 2047.f) v = 2047.f;
        if (v < -2048.f) v = -2048.f;
        buf[i] = (int16_t)v;
        s_samp++;
        if ((s_samp & 7u) == 0) { step_checks(); exchange_step(sim_time_ms()); }
    }
    return n;
}

/* ------------------------------- camera -------------------------------- */
static uint16_t s_ring[LG_CVBS_BUF];
static uint8_t  s_img[SYN_H * SYN_W], s_col[SYN_H * SYN_W];
static int s_fidx;

cvbs_err_t fake_capture(synth_t *syn, vis_frame_t *out, cvbs_info_t *info)
{
    const uint32_t N = LG_CVBS_BUF, VMARGIN = 64u;
    cvbs_hunt_t h;
    cvbs_hunt_init(&h, LG_CVBS_FS_HZ);
    synth_start(syn);
    uint32_t total = 0, from = 0;
    int found = 0;
    /* same rules as video_field() in hal_f429.c; 6 fields = the 120 ms timeout
     * 与 hal_f429.c 中 video_field() 规则相同；6 场 = 120 ms 超时 */
    while (total < 6u * N) {
        uint16_t v = synth_next(syn);
        s_ring[total % N] = v;
        total++;
        if (!found) { if (cvbs_hunt_feed(&h, v)) { found = 1; from = h.found_at - 32u; } }
        else if (total >= from + N - VMARGIN) break;
    }
    if (!found) {
        info->err = cvbs_hunt_signal(&h) ? CVBS_NO_VSYNC : CVBS_NO_SIGNAL;
        return info->err;
    }
    return cvbs_decode(s_ring, N, from % N, N - VMARGIN, LG_CVBS_FS_HZ, out, info);
}

int hal_cam_on(void) { s_fidx = 0; return g_sim.scene != CAM_BROKEN; }
void hal_cam_off(void) {}
void hal_ir_led(int on) { s_ir = on; }

int hal_cam_frame(vis_frame_t *out)
{
    int f = s_fidx++;
    g_sim.cam_frames++;
    sim_advance(40);
    if (g_sim.scene == CAM_BROKEN) return 0;
    for (int y = 0; y < SYN_H; y++)
        for (int x = 0; x < SYN_W; x++) {
            int v = 80 + ((x * 7 + y * 3) % 50) + (int)noise(3.f);
            switch (g_sim.scene) {
            case CAM_PERSON: { int x0 = (10 + 4 * f) % 140; if (x >= x0 && x < x0 + 14 && y >= 30 && y < 100) v = 200 + (y % 7); } break;
            case CAM_CAT:    { int x0 = (10 + 4 * f) % 130; if (x >= x0 && x < x0 + 30 && y >= 100 && y < 112) v = 190; } break;
            case CAM_LIGHT:  if (f >= LG_CAM_WARMUP_FRAMES + 2 && x < SYN_W / 2) v += 90; break;
            case CAM_DARK:   v = 4; break;
            default: break;
            }
            if (v < 0) v = 0;
            if (v > 255) v = 255;
            s_img[y * SYN_W + x] = (uint8_t)v;
            s_col[y * SYN_W + x] = (uint8_t)(x >= 120 && x < 150 && y >= 10 && y < 40);   /* a red poster / 一张红色海报 */
        }
    synth_t syn;
    synth_defaults(&syn);
    syn.ntsc = g_sim.cam_ntsc;
    syn.ppm = g_sim.cam_ppm;
    syn.chroma_mv = g_sim.cam_chroma_mv;
    syn.img = s_img;
    syn.color = s_col;
    s_cam_rng = s_cam_rng * 1103515245u + 12345u;
    syn.t0_us = (double)((s_cam_rng >> 8) % 40000u);  /* capture starts anywhere in the frame / 采集从帧内任意位置开始 */
    syn.rng = s_cam_rng;
    return fake_capture(&syn, out, &g_sim.cam_info) == CVBS_OK;
}

/* ------------------------------- storage ------------------------------- */
void hal_persist_load(lg_persist_t *p) { if (s_persist_valid) *p = s_persist; else memset(p, 0, sizeof *p); }
void hal_persist_save(const lg_persist_t *p) { s_persist = *p; s_persist_valid = 1; }
int hal_settings_load(lg_settings_t *s) { if (s_settings_valid) { *s = s_settings; return 1; } memset(s, 0, sizeof *s); return 0; }
int hal_settings_save(const lg_settings_t *s) { s_settings = *s; s_settings_valid = 1; return 1; }

void hal_puts(const char *s) { if (g_verbose) fputs(s, stdout); }
