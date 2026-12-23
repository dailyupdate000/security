/*
 * app.h -- what the device does each time it wakes up.
 * app.h —— 设备每次唤醒时做的事情。
 */
#ifndef APP_H
#define APP_H
#include <stdint.h>

/* Handle one wake-up completely (motion check, alerts, setup mode, battery)
 * and return the seconds until the RTC must wake the device again. main()
 * then calls hal_standby() with that value.
 * 完整处理一次唤醒（运动检查、报警、设置模式、电池），并返回 RTC 下次必须唤醒设备前的秒数。
 * 随后 main() 用这个值调用 hal_standby()。 */
uint32_t app_wake(void);

/* Send one alert burst (code = number of calls) to every saved number.
 * Returns 1 if every burst finished. Used by app_wake and the tests.
 * 向每个已保存的号码发送一组报警（代码 = 呼叫次数）。全部完成时返回 1。供 app_wake 和测试使用。 */
int app_send_alert(int code);

#endif
