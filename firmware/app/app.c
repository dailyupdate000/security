/*
 * app.c -- the life of one wake-up. The device spends >99.9 % of its time in
 * Standby (a few microamps); every event below is short.
 * app.c —— 一次唤醒的全过程。设备 99.9 % 以上的时间处于待机（几微安）；下面每个事件都很短。
 *
 *   wake (PIR / SETUP key / arm switch / RTC timer / battery inserted)
 *     -> arm switch changed?   -> remember the time (exit delay starts)
 *     -> SETUP key?            -> setup mode: numbers typed on the house phone
 *     -> battery low?          -> LOW BATTERY code (once a day)
 *     -> PIR motion + armed?   -> camera check -> entry delay -> PERSON code
 *     -> repeat / test due?    -> send it
 *     -> back to Standby
 *   唤醒（PIR / 设置键 / 布防开关 / RTC 定时 / 装入电池）
 *     → 布防开关变化？ → 记下时间（开始离开延时）
 *     → 按了设置键？   → 设置模式：在家里电话机上输入号码
 *     → 电量低？       → 低电量代码（每天一次）
 *     → PIR 有运动且已布防？ → 摄像头检查 → 进入延时 → 人员代码
 *     → 需要重复/测试？ → 发送
 *     → 回到待机
 */
#include "app.h"
#include "hal.h"
#include "lg_config.h"
#include "tones.h"
#include "tonegen.h"
#include "dialer.h"
#include "vision.h"
#include "keypad.h"
#include "policy.h"
#include "settings.h"

static lg_persist_t  s_p;
static lg_settings_t s_set;
static player_t      s_player;
static vis_frame_t   s_frames[LG_VIS_FRAMES];          /* 6 x 4.8 KB */

/* ------------------------------ logging -------------------------------- */
static void say(const char *s) { hal_puts(s); hal_puts("\r\n"); }

static void say_num(const char *label, int32_t v)
{
    char b[12];
    int i = 11, neg = v < 0;
    uint32_t u = neg ? (uint32_t)(-v) : (uint32_t)v;
    b[i] = 0;
    do { b[--i] = (char)('0' + u % 10u); u /= 10u; } while (u && i > 1);
    if (neg) b[--i] = '-';
    hal_puts(label); hal_puts(b + i); hal_puts("\r\n");
}

/* ----------------------------- telephone ------------------------------- */
static void op_hook(void *c, int on)
{
    (void)c;
    if (on) { player_clear(&s_player); hal_hook(1); hal_audio_start(&s_player); }
    else    { hal_audio_stop(); hal_hook(0); }
}
static int   op_idle(void *c)  { (void)c; return hal_line_idle(); }
static int   op_ring(void *c)  { (void)c; return hal_ringing(); }
static float op_loop(void *c)  { (void)c; return hal_loop_current(); }
static void  op_dial(void *c, const char *d) { (void)c; player_add_digits(&s_player, d); }
static int   op_dbusy(void *c) { (void)c; return player_busy(&s_player); }
static void  op_log(void *c, const char *m) { (void)c; say(m); }

static const dial_ops_t k_ops = { op_hook, op_idle, op_ring, op_loop, op_dial, op_dbusy, op_log, 0 };

/* One burst to one number. / 向一个号码发送一组呼叫。 */
static int burst(const char *number, int code)
{
    dialer_t d;
    int16_t buf[LG_BLOCK_N];
    dialer_start(&d, &k_ops, number, code, hal_ms());
    for (;;) {
        tone_block_t blk, *pb = 0;
        if (dialer_offhook(&d)) {
            hal_audio_read(buf, LG_BLOCK_N);          /* paces the loop: 25 ms / 控制循环节奏：25 ms */
            blk = tones_analyze(buf, LG_BLOCK_N);
            pb = &blk;
        } else {
            uint32_t sl = dialer_sleep_ms(&d, hal_ms());
            if (sl >= 1000) hal_sleep_ms(sl);
            else hal_delay_ms(LG_BLOCK_MS);
        }
        dial_status_t st = dialer_tick(&d, hal_ms(), pb);
        if (st == DIAL_DONE) return 1;
        if (st == DIAL_FAILED) { say_num("alert burst FAILED, reason ", d.fail); return 0; }
    }
}

/* Keep two bursts to the same number LG_BURST_SEP_S apart, so the app does
 * not add them up into one wrong code (for example person 1 + low battery 3 = 4).
 * 让发往同一号码的两组至少相隔 LG_BURST_SEP_S，App 就不会把它们加成一个错误代码
 * （例如 有人 1 + 电量低 3 = 4）。 */
static void burst_spacing(int k)
{
    uint32_t last = s_p.burst_end[k];
    int said = 0;
    for (;;) {
        uint32_t now = hal_now_s();
        if (!last || (int32_t)(now - last) < 0 || now - last >= LG_BURST_SEP_S) return;
        if (!said) { say("waiting, so the app sees two separate codes"); said = 1; }
        /* sleep_ms returns early on a ring or a key: loop until the time is over.
         * 振铃或按键会让 sleep_ms 提前返回：循环到时间真正到为止。 */
        hal_sleep_ms((LG_BURST_SEP_S - (now - last)) * 1000u);
        hal_delay_ms(LG_BLOCK_MS);
    }
}

int app_send_alert(int code)
{
    if (!settings_count(&s_set)) { say("alert: no mobile number saved (use setup mode)"); return 0; }
    if (hal_battery_mv() < LG_BATT_EMPTY_MV) { say("alert: battery empty, cannot use the line"); return 0; }
    say_num("alert: sending code ", code);
    int ok = 1;
    for (int k = 0; k < 2; k++)
        if (s_set.num[k][0]) {
            burst_spacing(k);
            if (!burst(s_set.num[k], code)) { ok = 0; s_p.calls_failed++; }
            s_p.burst_end[k] = hal_now_s();
        }
    return ok;
}

/* ------------------------------- camera -------------------------------- */
/* Returns the vision result, or -1 when the camera does not work.
 * 返回视觉结果；摄像头不工作时返回 -1。 */
static int look(void)
{
    vis_report_t rep;
    int res = -1;
    hal_clock_fast(1);
    if (!hal_cam_on()) { say("camera: no video signal"); goto out; }
    for (int i = 0; i < LG_CAM_WARMUP_FRAMES; i++) {   /* the camera's exposure settles / 等摄像头曝光稳定 */
        hal_delay_ms(LG_CAM_FRAME_GAP_MS);
        if (!hal_cam_frame(&s_frames[0])) { say("camera: video signal lost"); goto out; }
        if (i == LG_CAM_WARMUP_FRAMES / 2) {           /* dark? switch the IR light on / 太暗？打开红外灯 */
            vis_report_t r0;
            if (vis_analyze(&s_frames[0], 1, &r0) == VIS_DARK) hal_ir_led(1);
        }
    }
    for (int i = 0; i < LG_VIS_FRAMES; i++) {
        if (i) hal_delay_ms(LG_CAM_FRAME_GAP_MS);
        if (!hal_cam_frame(&s_frames[i])) { say("camera: video signal lost"); goto out; }
    }
    res = (int)vis_analyze(s_frames, LG_VIS_FRAMES, &rep);
    hal_puts("vision: "); say(vis_result_name((vis_result_t)res));
    say_num("  hits ", rep.hits); say_num("  best area ", rep.best_area);
    say_num("  best w ", rep.best_w); say_num("  best h ", rep.best_h); say_num("  mean ", rep.mean);
out:
    hal_ir_led(0);
    hal_cam_off();
    hal_clock_fast(0);
    return res;
}

/* Entry delay: the owner may come home and switch the device off.
 * Returns 1 if it is still armed afterwards.
 * 进入延时：主人可能回家并关闭布防。之后仍处于布防状态时返回 1。 */
static int entry_delay(void)
{
    for (int s = 0; s < LG_ENTRY_DELAY_S; s++) {
        if (!hal_armed()) { policy_arm_update(&s_p, 0, hal_now_s()); say("disarmed during entry delay"); return 0; }
        hal_led(s & 1);
        hal_sleep_ms(1000);
    }
    hal_led(0);
    return hal_armed();
}

/* ----------------------------- setup mode ------------------------------ */
static void beep(uint16_t f, uint16_t ms, uint16_t gap)
{
    player_add(&s_player, f, 0, LG_BEEP_AMPL, ms);
    player_add(&s_player, 0, 0, 0, gap);
}
static void beep_ok(void)    { beep(1000, 600, 300); }
static void beep_error(void) { for (int i = 0; i < 3; i++) beep(400, 100, 100); }
static void beep_number(const char *n)
{
    for (; *n; n++) player_add_digit_beeps(&s_player, *n);
}

static int handset_up(void) { return hal_local_loop_mv() < LG_SETUP_OFFHOOK_MV; }

static void setup_mode(void)
{
    keypad_t kp;
    dtmf_rx_t rx;
    int16_t buf[LG_DTMF_N];
    uint32_t t0 = hal_ms();
    int on_hook_blocks = 0, was_up = 0;

    say("setup: lift the house phone handset");
    hal_setup_mode(1);
    player_clear(&s_player);
    hal_audio_start(&s_player);
    keypad_reset(&kp);
    dtmf_rx_reset(&rx);
    while (hal_ms() - t0 < (uint32_t)LG_SETUP_TIMEOUT_S * 1000u) {
        hal_audio_read(buf, LG_DTMF_N);                 /* ~26 ms */
        if (!was_up) {
            if (handset_up()) { was_up = 1; say("setup: handset lifted"); beep(1000, 150, 150); beep(1000, 150, 300); }
            continue;
        }
        if (!handset_up()) {                            /* hung up for ~0.5 s: done / 挂机约 0.5 s：结束 */
            if (++on_hook_blocks > 20) break;
            continue;
        }
        on_hook_blocks = 0;
        /* Keep listening while beeping: our beeps are single tones, never a
         * DTMF key (tested). A key pressed during a read-back stops it.
         * 播放提示音时也继续监听：提示音是单音，绝不会被当作 DTMF 按键（已测试）。读回过程中按键会中止读回。 */
        char key = dtmf_rx_feed(&rx, buf, LG_DTMF_N);
        if (!key) continue;
        if (player_busy(&s_player)) player_clear(&s_player);
        t0 = hal_ms();                                  /* activity restarts the timeout / 有操作则重新计时 */
        switch (keypad_key(&kp, key)) {
        case KP_NONE: break;
        case KP_SAVE:
            for (int i = 0; i <= LG_NUMBER_MAX; i++) s_set.num[kp.slot][i] = kp.number[i];
            if (hal_settings_save(&s_set)) { say("setup: number saved"); beep_ok(); beep_number(kp.number); }
            else { say("setup: flash write FAILED"); beep_error(); }
            break;
        case KP_DELETE:
            s_set.num[kp.slot][0] = 0;
            if (hal_settings_save(&s_set)) beep_ok(); else beep_error();
            break;
        case KP_CLEAR_ALL:
            s_set.num[0][0] = 0; s_set.num[1][0] = 0;
            if (hal_settings_save(&s_set)) beep_ok(); else beep_error();
            break;
        case KP_READBACK:
            if (!settings_count(&s_set)) { beep_error(); break; }
            for (int k = 0; k < 2; k++)
                if (s_set.num[k][0]) { player_add_digit_beeps(&s_player, (char)('1' + k)); beep_ok(); beep_number(s_set.num[k]); }
            break;
        case KP_TEST:
            s_p.test_pending = 1; say("setup: test alert after hang-up"); beep_ok();
            break;
        default:
            say("setup: unknown command"); beep_error();
            break;
        }
    }
    hal_audio_stop();
    hal_setup_mode(0);
    say("setup: finished");
}

/* ------------------------------ one wake ------------------------------- */
uint32_t app_wake(void)
{
    uint32_t why = hal_wake_reason();
    hal_persist_load(&s_p);
    if (!policy_valid(&s_p)) { policy_init(&s_p); say("state: fresh start"); }
    hal_settings_load(&s_set);
    tones_init();
    tonegen_init();

    uint32_t now = hal_now_s();
    say_num("LineGuard wake, reason ", (int32_t)why);

    int arm = policy_arm_update(&s_p, hal_armed(), now);
    if (arm > 0) { say("armed: exit delay started"); for (int i = 0; i < 3; i++) { hal_led(1); hal_delay_ms(100); hal_led(0); hal_delay_ms(150); } }
    if (arm < 0) say("disarmed");

    if (hal_setup_button()) setup_mode();

    uint32_t mv = hal_battery_mv();
    say_num("battery mV ", (int32_t)mv);
    if (mv < LG_BATT_EMPTY_MV) {
        say("battery empty: only sleeping");
        hal_persist_save(&s_p);
        return LG_BATT_CHECK_S;
    }
    int low = policy_battery(&s_p, now, mv);

    if ((why & WAKE_PIN) && hal_pir()) {
        mot_decision_t m = policy_motion(&s_p, now);
        say(policy_motion_name(m));
        if (m == MOT_CHECK) {
            int r = look();
            int alert = r == VIS_PERSON || r < 0 || (r == VIS_DARK && LG_DARK_ALERT);
            if (alert && entry_delay()) {
                app_send_alert(LG_CODE_PERSON);
                policy_person_sent(&s_p, hal_now_s());
            }
        }
    }

    if (s_p.test_pending) { s_p.test_pending = 0; app_send_alert(LG_CODE_TEST); }
    int rep = policy_take_repeat(&s_p, hal_now_s());
    if (rep) { say("repeat of the last alert"); app_send_alert(rep); }
    if (low) app_send_alert(LG_CODE_LOW_BATTERY);

    if (why & WAKE_POWER_ON) {                         /* self test after inserting the battery / 装电池后自检 */
        hal_clock_fast(1);
        int ok = hal_cam_on();
        hal_cam_off();
        hal_clock_fast(0);
        say(ok ? "self test: camera OK" : "self test: camera FAULT");
        if (!ok) app_send_alert(LG_CODE_FAULT);
    }

    hal_persist_save(&s_p);
    return policy_next_wake_s(&s_p, hal_now_s());
}
