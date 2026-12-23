/*
 * policy.h -- the alarm rules: arming, exit and entry delays, limits on how
 * often the device may call, battery warnings, repeats.
 * policy.h —— 报警规则：布防、离开/进入延时、呼叫频率限制、电池警告、重复发送。
 *
 * The state lives in the RTC backup registers, which keep their value in
 * Standby mode (the MCU's deepest sleep), so it survives every wake-up.
 * 状态保存在 RTC 备份寄存器中，待机模式（MCU 最深的睡眠）下数值保持，因此每次唤醒都不会丢失。
 */
#ifndef POLICY_H
#define POLICY_H
#include <stdint.h>

#define PERSIST_MAGIC 0x4C470002u
#define PERSIST_WORDS 16             /* must fit the 20 backup registers / 必须放得下 20 个备份寄存器 */

typedef struct {
    uint32_t magic;
    uint32_t armed;          /* arm switch state last seen / 最后看到的布防开关状态 */
    uint32_t armed_at;       /* time it was armed (s) / 布防时间（秒） */
    uint32_t last_person;    /* last person alert (s) / 最近一次人员报警 */
    uint32_t day_start;
    uint32_t person_today;
    uint32_t last_lowbatt;
    uint32_t repeat_at;      /* 0 = no repeat pending / 0 = 无待发重复 */
    uint32_t repeat_code;
    uint32_t test_pending;   /* set by *8# in setup mode / 设置模式 *8# 置位 */
    uint32_t persons_total;
    uint32_t batt_mv;
    uint32_t motion_total;   /* PIR wake-ups (statistics) / PIR 唤醒次数（统计） */
    uint32_t calls_failed;
    uint32_t burst_end[2];   /* RTC s when the last burst to number 1 / 2 ended / 发往号码 1 / 2 的上一组结束时间（RTC 秒） */
} lg_persist_t;

typedef enum {
    MOT_CHECK = 0,           /* look with the camera / 用摄像头查看 */
    MOT_DISARMED,
    MOT_EXIT_DELAY,
    MOT_TOO_SOON,            /* a person alert was sent < 5 min ago / 5 分钟内已发过人员报警 */
    MOT_DAY_LIMIT
} mot_decision_t;

void policy_init(lg_persist_t *p);                 /* fresh start / 全新开始 */
int  policy_valid(const lg_persist_t *p);
/* Returns +1 just armed, -1 just disarmed, 0 no change.
 * 返回 +1 刚布防，-1 刚撤防，0 无变化。 */
int  policy_arm_update(lg_persist_t *p, int armed_now, uint32_t now);
mot_decision_t policy_motion(lg_persist_t *p, uint32_t now);
void policy_person_sent(lg_persist_t *p, uint32_t now);
/* Returns 1 when a LOW BATTERY alert is due now (once per 24 h).
 * 需要立即发送低电量报警时返回 1（每 24 小时一次）。 */
int  policy_battery(lg_persist_t *p, uint32_t now, uint32_t mv);
/* Repeat burst due now? Returns its code or 0 (and clears it).
 * 现在需要重复发送吗？返回其代码或 0（并清除）。 */
int  policy_take_repeat(lg_persist_t *p, uint32_t now);
/* Seconds until the device must wake by itself. / 设备必须自行唤醒前的秒数。 */
uint32_t policy_next_wake_s(const lg_persist_t *p, uint32_t now);
const char *policy_motion_name(mot_decision_t m);

#endif
