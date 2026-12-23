/*
 * policy.c -- see policy.h. Times are seconds from the RTC.
 * policy.c —— 见 policy.h。时间单位为 RTC 的秒。
 */
#include "policy.h"
#include "lg_config.h"

typedef char persist_fits[(sizeof(lg_persist_t) == PERSIST_WORDS * 4) ? 1 : -1];

void policy_init(lg_persist_t *p)
{
    uint32_t *w = (uint32_t *)p;
    for (int i = 0; i < PERSIST_WORDS; i++) w[i] = 0;
    p->magic = PERSIST_MAGIC;
}

int policy_valid(const lg_persist_t *p) { return p->magic == PERSIST_MAGIC; }

int policy_arm_update(lg_persist_t *p, int armed_now, uint32_t now)
{
    if (armed_now && !p->armed) {
        p->armed = 1; p->armed_at = now;
        return 1;
    }
    if (!armed_now && p->armed) {
        p->armed = 0;
        p->repeat_at = 0; p->repeat_code = 0;    /* owner is home: no repeat / 主人在家：不再重复 */
        return -1;
    }
    return 0;
}

static void new_day(lg_persist_t *p, uint32_t now)
{
    if (p->day_start == 0 || now - p->day_start >= 86400u) { p->day_start = now; p->person_today = 0; }
}

mot_decision_t policy_motion(lg_persist_t *p, uint32_t now)
{
    p->motion_total++;
    if (!p->armed) return MOT_DISARMED;
    if (now - p->armed_at < LG_EXIT_DELAY_S) return MOT_EXIT_DELAY;
    if (p->last_person && now - p->last_person < LG_PERSON_MIN_GAP_S) return MOT_TOO_SOON;
    new_day(p, now);
    if (p->person_today >= LG_PERSON_MAX_PER_DAY) return MOT_DAY_LIMIT;
    return MOT_CHECK;
}

void policy_person_sent(lg_persist_t *p, uint32_t now)
{
    new_day(p, now);
    p->last_person = now;
    p->person_today++;
    p->persons_total++;
    if (LG_REPEAT_PERSON) { p->repeat_at = now + LG_REPEAT_DELAY_S; p->repeat_code = LG_CODE_PERSON; }
}

int policy_battery(lg_persist_t *p, uint32_t now, uint32_t mv)
{
    p->batt_mv = mv;
    if (mv >= LG_BATT_LOW_MV) return 0;
    if (p->last_lowbatt && now - p->last_lowbatt < 86400u) return 0;
    p->last_lowbatt = now;
    return 1;
}

int policy_take_repeat(lg_persist_t *p, uint32_t now)
{
    if (!p->repeat_at || (int32_t)(now - p->repeat_at) < 0) return 0;
    int c = (int)p->repeat_code;
    p->repeat_at = 0; p->repeat_code = 0;
    return p->armed ? c : 0;
}

uint32_t policy_next_wake_s(const lg_persist_t *p, uint32_t now)
{
    uint32_t s = LG_BATT_CHECK_S;
    if (p->repeat_at) {
        int32_t d = (int32_t)(p->repeat_at - now);
        uint32_t r = d > 1 ? (uint32_t)d : 1u;
        if (r < s) s = r;
    }
    return s;
}

const char *policy_motion_name(mot_decision_t m)
{
    switch (m) {
    case MOT_CHECK:      return "motion: checking with camera";
    case MOT_DISARMED:   return "motion: disarmed, ignored";
    case MOT_EXIT_DELAY: return "motion: exit delay, ignored";
    case MOT_TOO_SOON:   return "motion: alert sent < 5 min ago, ignored";
    case MOT_DAY_LIMIT:  return "motion: daily limit reached, ignored";
    default:             return "motion: ?";
    }
}
