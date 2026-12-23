/*
 * main.c -- wake, do the work, sleep again. Each wake-up starts here
 * (leaving Standby is like a reset; only the RTC backup registers remain).
 * main.c —— 唤醒、工作、再睡眠。每次唤醒都从这里开始
 * （退出待机相当于复位；只有 RTC 备份寄存器保留数据）。
 */
#include "hal.h"
#include "app.h"

int main(void)
{
    hal_init();
    /* The watchdog keeps running in Standby and resets the MCU about every
     * 32 s. Such a wake-up has nothing to do: sleep again at once (~2 ms),
     * leaving the RTC timer untouched.
     * 看门狗在待机时继续运行，约每 32 s 复位一次 MCU。这种唤醒无事可做：立即再次睡眠（约 2 ms），不改动 RTC 定时器。 */
    if (hal_wake_reason() == WAKE_WATCHDOG) hal_standby(0);
    uint32_t sleep_s = app_wake();
    hal_standby(sleep_s);        /* does not return / 不会返回 */
    for (;;) {}
}
