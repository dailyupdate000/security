/*
 * dialer.c -- see dialer.h for the rules. One state per step of a call.
 * dialer.c —— 规则见 dialer.h。每个呼叫步骤对应一个状态。
 *
 *  WAIT_QUIET --6.5 s without ring--> SENSE --idle--> WAIT_DIALTONE --tone--> DIALING
 *      ^                                |busy                 |no tone: blind dial / give up
 *      |                                v                      v
 *      +------------- every 5 s --- WAIT_LINE              PROGRESS --busy/voice/ring x2/25 s--> GAP
 *      +-------------------------------------------------------------- next call ------------------+
 */
#include "dialer.h"
#include "lg_config.h"

#define BURST_RESTART_MS (LG_BURST_SEP_S * 1000u)   /* app has closed the burst by then / 此时 App 已结束对该组的计数 */

/* Checks of the timing rules in lg_config.h (compile time).
 * lg_config.h 中时序规则的检查（编译时）。
 *  - our calls reach the phone more than the redial window apart, with 10 s spare;
 *  - a resumed burst: hang-up up to ~10 s after the call arrived, the resume
 *    limit, then up to ~15 s for dial tone, dialling and the network;
 *  - a restarted burst starts after the app has closed the old one.
 *  - 我们的来电到达间隔大于重拨窗口，并留 10 s 余量；
 *  - 继续发送的一组：来电到达后约 10 s 内挂机，加上继续发送的上限，再加约 15 s 的拨号音、拨号和网络时间；
 *  - 重发的一组在 App 结束旧的一组之后才开始。 */
typedef char gap_vs_redial[(LG_CALL_GAP_MS > LG_APP_REDIAL_MS + 10000) ? 1 : -1];
typedef char resume_vs_app[(10000 + LG_BURST_RESUME_MAX_MS + 15000 < LG_APP_BURST_END_MS) ? 1 : -1];
typedef char restart_vs_app[(BURST_RESTART_MS > LG_APP_BURST_END_MS + 10000) ? 1 : -1];
#define STUCK_DIALTONE_MS 3000u
#define MAX_INTERRUPTS 6
/* ETSI ES 203 021-2 (automatic repeat calls): at most 15 repeat attempts per
 * sequence and >= 5 s between attempts (our gap is 45 s).
 * ETSI ES 203 021-2（自动重复呼叫）：每个序列最多 15 次重复尝试，尝试之间 ≥ 5 s（我们的间隔是 45 s）。 */
#define MAX_ATTEMPTS 15

static void say(dialer_t *d, const char *m) { if (d->ops->log) d->ops->log(d->ops->ctx, m); }

static void go(dialer_t *d, dial_state_t s, uint32_t now) { d->state = s; d->t_state = now; }

static int digits_ok(const char *s)
{
    int n = 0;
    for (; *s; s++, n++) if (*s < '0' || *s > '9') return 0;
    return n > 0 && n <= LG_NUMBER_MAX;
}

void dialer_start(dialer_t *d, const dial_ops_t *ops, const char *number, int calls, uint32_t now)
{
    d->ops = ops;
    d->calls_total = (uint8_t)calls; d->calls_done = 0; d->tries = 0; d->interrupts = 0;
    d->attempts = 0;
    d->restart_burst = 0; d->last_outcome = OUT_NONE; d->fail = FAIL_NONE;
    d->last_ring = now; d->wait_start = 0; d->last_hangup = 0;
    /* Assume a ring just happened: forces 6.5 s of listening first.
     * 假设刚刚有过振铃：强制先监听 6.5 s。 */
    int i = 0;
    for (; number[i] && i < (int)sizeof d->number - 1; i++) d->number[i] = number[i];
    d->number[i] = 0;
    if (!digits_ok(d->number) || calls < 1) { d->fail = FAIL_BAD_NUMBER; d->state = D_IDLE; return; }
    go(d, D_WAIT_QUIET, now);
}

int dialer_offhook(const dialer_t *d)
{
    return d->state == D_WAIT_DIALTONE || d->state == D_DIALING || d->state == D_PROGRESS;
}

/* Hang up and book the result of this call.
 * 挂机并记录本次呼叫的结果。 */
static void hang_up(dialer_t *d, dial_outcome_t o, uint32_t now)
{
    d->ops->hook(d->ops->ctx, 0);
    d->last_outcome = o;
    d->last_hangup = now;
    say(d, dialer_outcome_name(o));
    go(d, D_GAP, now);
    switch (o) {
    case OUT_RANG: case OUT_BUSY: case OUT_VOICE: case OUT_TIMEOUT:
        d->calls_done++; d->tries = 0;
        if (d->calls_done >= d->calls_total) go(d, D_IDLE, now);
        break;
    case OUT_INTERRUPTED:
        if (++d->interrupts > MAX_INTERRUPTS) d->fail = FAIL_TOO_MANY_INTERRUPTS;
        else if (d->calls_done > 0) d->restart_burst = 1;
        break;
    default:   /* no dial tone / stuck / 无拨号音、卡住 */
        if (++d->tries >= LG_CALL_TRIES) d->fail = FAIL_NO_DIALTONE;
        break;
    }
}

/* Extension pick-up: two blocks in a row well below the settled current.
 * 分机摘机：连续两个块的电流明显低于稳定值。 */
static int extension_lifted(dialer_t *d, uint32_t now, uint32_t t_hook)
{
    if (!d->ops->loop_current) return 0;
    float i = d->ops->loop_current(d->ops->ctx);
    if (now - t_hook < LG_LOOP_SETTLE_MS) return 0;
    if (d->loop_base <= 0.f) { d->loop_base = i; return 0; }
    if (i < LG_LOOP_DROP_RATIO * d->loop_base) {
        if (++d->loop_low >= 2) return 1;
    } else {
        d->loop_low = 0;
    }
    return 0;
}

dial_status_t dialer_tick(dialer_t *d, uint32_t now, const tone_block_t *blk)
{
    if (d->fail != FAIL_NONE) return DIAL_FAILED;
    if (d->state == D_IDLE) return DIAL_DONE;
    if (!dialer_offhook(d) && d->ops->ringing(d->ops->ctx)) d->last_ring = now;

    cp_event_t ev = CP_NONE;
    if (blk && dialer_offhook(d)) ev = cp_feed(&d->cp, blk);

    switch (d->state) {
    case D_WAIT_QUIET:
        if (now - d->last_ring >= LG_NO_RING_BEFORE_MS) go(d, D_SENSE, now);
        break;

    case D_SENSE:
        if (d->ops->line_idle(d->ops->ctx)) {
            if (!d->restart_burst && d->calls_done > 0 && now - d->last_hangup > LG_BURST_RESUME_MAX_MS) {
                /* The house phone held the line too long: the app has closed (or is
                 * about to close) this burst, so the rest would count as a new code.
                 * 家里电话占线太久：App 已经（或即将）结束这一组，剩下的呼叫会被当成新代码。 */
                d->restart_burst = 1;
                say(d, "line was busy too long between calls: the whole code is sent again");
            }
            if (d->restart_burst && now - d->last_hangup < BURST_RESTART_MS) {
                /* Cut burst: wait until the app has closed it, then redo it all.
                 * 被打断的一组：等 App 结束对它的计数，再整组重来。 */
                go(d, D_WAIT_LINE, now);
                d->next_poll = d->last_hangup + BURST_RESTART_MS;
                break;
            }
            if (d->restart_burst) { d->restart_burst = 0; d->calls_done = 0; }
            if (++d->attempts > MAX_ATTEMPTS) { d->fail = FAIL_ATTEMPT_LIMIT; say(d, "too many attempts: giving up"); return DIAL_FAILED; }
            d->wait_start = 0;
            d->loop_base = 0.f; d->loop_low = 0; d->ring_count = 0;
            cp_reset(&d->cp);
            d->ops->hook(d->ops->ctx, 1);
            d->t_hook = now;
            go(d, D_WAIT_DIALTONE, now);
        } else {
            if (!d->wait_start) { d->wait_start = now; say(d, "line in use: waiting"); }
            if (now - d->wait_start >= (uint32_t)LG_LINE_WAIT_MAX_S * 1000u) {
                d->fail = FAIL_LINE_BUSY; say(d, "line busy too long: giving up");
                return DIAL_FAILED;
            }
            d->next_poll = now + LG_LINE_POLL_MS;
            go(d, D_WAIT_LINE, now);
        }
        break;

    case D_WAIT_LINE:
        if ((int32_t)(now - d->next_poll) >= 0) go(d, D_WAIT_QUIET, now);
        break;

    case D_WAIT_DIALTONE:
        if (extension_lifted(d, now, d->t_hook) || ev == CP_VOICE) { hang_up(d, OUT_INTERRUPTED, now); break; }
        if (ev == CP_DIALTONE || (LG_BLIND_DIAL && now - d->t_state >= LG_DIALTONE_WAIT_MS)) {
            d->ops->dial(d->ops->ctx, d->number);
            go(d, D_DIALING, now);
        } else if (now - d->t_state >= LG_DIALTONE_WAIT_MS) {
            hang_up(d, OUT_NO_DIALTONE, now);
        }
        break;

    case D_DIALING:
        /* Our own DTMF is heard on the line: ignore tone events now, but
         * still watch the loop current.
         * 线路上会听到我们自己的 DTMF：此时忽略音频事件，但仍监视环路电流。 */
        if (extension_lifted(d, now, d->t_hook)) { hang_up(d, OUT_INTERRUPTED, now); break; }
        if (!d->ops->dial_busy(d->ops->ctx)) { cp_reset(&d->cp); go(d, D_PROGRESS, now); }
        break;

    case D_PROGRESS:
        if (extension_lifted(d, now, d->t_hook)) { hang_up(d, OUT_INTERRUPTED, now); break; }
        if (ev == CP_BUSY)  { hang_up(d, OUT_BUSY, now); break; }
        if (ev == CP_VOICE) { hang_up(d, OUT_VOICE, now); break; }
        if (ev == CP_RINGBACK && ++d->ring_count >= LG_RINGBACK_HANGUP) { hang_up(d, OUT_RANG, now); break; }
        if (d->cp.last_tone && d->cp.on_ms >= STUCK_DIALTONE_MS) { hang_up(d, OUT_STUCK, now); break; }
        if (now - d->t_state >= LG_CALL_MAX_MS) {
            hang_up(d, d->ring_count ? OUT_RANG : OUT_TIMEOUT, now);
        }
        break;

    case D_GAP:
        if (now - d->t_state >= LG_CALL_GAP_MS) go(d, D_WAIT_QUIET, now);
        break;

    default:
        break;
    }
    if (d->fail) return DIAL_FAILED;
    return d->state == D_IDLE ? DIAL_DONE : DIAL_RUNNING;
}

uint32_t dialer_sleep_ms(const dialer_t *d, uint32_t now)
{
    uint32_t until;
    switch (d->state) {
    case D_WAIT_LINE:  until = d->next_poll; break;
    case D_GAP:        until = d->t_state + LG_CALL_GAP_MS; break;
    case D_WAIT_QUIET: until = d->last_ring + LG_NO_RING_BEFORE_MS; break;
    default: return 0;
    }
    return (int32_t)(until - now) > 0 ? until - now : 0;
}

const char *dialer_outcome_name(dial_outcome_t o)
{
    switch (o) {
    case OUT_RANG:        return "call ended: ringback heard";
    case OUT_BUSY:        return "call ended: busy tone (app rejected)";
    case OUT_VOICE:       return "call ended: voice / announcement";
    case OUT_TIMEOUT:     return "call ended: 25 s timeout";
    case OUT_NO_DIALTONE: return "call failed: no dial tone";
    case OUT_STUCK:       return "call failed: dial tone did not stop";
    case OUT_INTERRUPTED: return "call stopped: house phone picked up";
    default:              return "call: -";
    }
}
