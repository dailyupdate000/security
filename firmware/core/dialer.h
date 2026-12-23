/*
 * dialer.h -- places one "burst" of alert calls to the mobile phone without
 * ever getting in the way of the people using the house telephone.
 * dialer.h —— 向手机拨出一“组”报警呼叫，同时绝不妨碍家人使用电话。
 *
 * Rules (docs/02_how_it_stays_out_of_the_way.md):
 * 规则（见 docs/02_how_it_stays_out_of_the_way.md）：
 *  1. Never take the line while it rings, or within 6.5 s of the last ring.
 *     振铃期间或最后一次振铃后 6.5 s 内绝不占线。
 *  2. Never take the line while a house phone is off-hook. The "line idle"
 *     check draws no current from a line that is in use, so it is silent.
 *     While the line is busy we re-check every 5 s, sleeping in between.
 *     家里电话摘机时绝不占线。“线路空闲”检测在线路使用中不取任何电流，所以完全无声。
 *     线路忙时每 5 s 复查一次，其间休眠。
 *  3. If someone picks up a house phone during our call (loop current
 *     drops, or speech is heard), hang up at once and try again later.
 *     我们通话期间如果家里有人拿起电话（环路电流下降或听到说话），立即挂机，稍后再试。
 *  4. Keep every call short: hang up on busy, voice, ringback x2 or 25 s.
 *     每次呼叫都尽量短：听到忙音、语音、两次回铃或满 25 s 即挂机。
 */
#ifndef DIALER_H
#define DIALER_H
#include <stdint.h>
#include "tones.h"

typedef struct {
    void  (*hook)(void *ctx, int offhook);   /* hook relay K1 / 摘挂机继电器 K1 */
    int   (*line_idle)(void *ctx);           /* pulse sense relay K2: 1 = nobody on the line / 脉冲检测继电器 K2：1 = 无人使用 */
    int   (*ringing)(void *ctx);             /* ring detector now / 当前振铃检测 */
    float (*loop_current)(void *ctx);        /* relative loop current (any unit) / 相对环路电流 */
    void  (*dial)(void *ctx, const char *digits);  /* queue DTMF / 排队 DTMF */
    int   (*dial_busy)(void *ctx);           /* DTMF still playing / DTMF 仍在播放 */
    void  (*log)(void *ctx, const char *msg);
    void  *ctx;
} dial_ops_t;

typedef enum { DIAL_RUNNING = 0, DIAL_DONE, DIAL_FAILED } dial_status_t;

typedef enum {
    D_IDLE = 0, D_WAIT_QUIET, D_SENSE, D_WAIT_LINE, D_WAIT_DIALTONE,
    D_DIALING, D_PROGRESS, D_GAP
} dial_state_t;

typedef enum {   /* how one call ended / 单次呼叫如何结束 */
    OUT_NONE = 0,
    OUT_RANG,         /* ringback heard: the phone was ringing / 听到回铃：手机在响 */
    OUT_BUSY,         /* busy tone: usually the app rejected the call / 忙音：通常是 App 拒接 */
    OUT_VOICE,        /* announcement or a person / 录音通知或有人说话 */
    OUT_TIMEOUT,      /* nothing recognised within 25 s / 25 s 内无法识别 */
    OUT_NO_DIALTONE,  /* no dial tone (and blind dial off) / 无拨号音（且未开启盲拨） */
    OUT_STUCK,        /* dial tone did not stop: digits not accepted / 拨号音不停：号码未被接受 */
    OUT_INTERRUPTED   /* a house phone was picked up / 家里电话被拿起 */
} dial_outcome_t;

typedef enum {
    FAIL_NONE = 0, FAIL_LINE_BUSY, FAIL_NO_DIALTONE, FAIL_TOO_MANY_INTERRUPTS, FAIL_BAD_NUMBER, FAIL_ATTEMPT_LIMIT
} dial_fail_t;

typedef struct {
    const dial_ops_t *ops;
    dial_state_t state;
    char number[24];
    uint8_t calls_total, calls_done, tries, interrupts, ring_count, loop_low;
    uint8_t attempts;               /* calls placed in this burst, max 15 / 本组已拨次数，最多 15 */
    uint8_t restart_burst;          /* burst was cut: start again from call 1 / 一组被打断：从第 1 次重来 */
    dial_outcome_t last_outcome;
    dial_fail_t fail;
    uint32_t t_state, t_hook, last_ring, wait_start, next_poll, last_hangup;
    float loop_base;
    cp_tracker_t cp;
} dialer_t;

/* Start a burst of `calls` calls to `number` (digits only).
 * 开始向 number（仅数字）拨出 calls 次呼叫的一组。 */
void dialer_start(dialer_t *d, const dial_ops_t *ops, const char *number, int calls, uint32_t now_ms);

/* Call every 25 ms. `blk` = analysis of the last audio block while
 * off-hook, NULL while on-hook.
 * 每 25 ms 调用一次。blk = 摘机时最近一个音频块的分析结果，挂机时为 NULL。 */
dial_status_t dialer_tick(dialer_t *d, uint32_t now_ms, const tone_block_t *blk);

/* While on-hook and just waiting: ms the caller may sleep before the next
 * tick is needed (a ring wakes the MCU anyway). 0 = keep ticking.
 * 挂机等待时：在下一次需要 tick 之前可以休眠的毫秒数（振铃会唤醒 MCU）。0 = 继续 tick。 */
uint32_t dialer_sleep_ms(const dialer_t *d, uint32_t now_ms);

int dialer_offhook(const dialer_t *d);
const char *dialer_outcome_name(dial_outcome_t o);

#endif
