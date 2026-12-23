/*
 * hal.h -- everything the application needs from the hardware. The real
 * board implements it in port/stm32f4/hal_f429.c; the PC tests implement it
 * with a simulated house, line and phone (tests/host/fake_hal.c).
 * hal.h —— 应用程序需要的全部硬件功能。实际电路板在 port/stm32f4/hal_f429.c 中实现；
 * PC 测试用模拟的房屋、电话线和手机来实现（tests/host/fake_hal.c）。
 */
#ifndef HAL_H
#define HAL_H
#include <stdint.h>
#include <stddef.h>
#include "policy.h"
#include "settings.h"
#include "tonegen.h"
#include "vision.h"

/* ---- start-up, clocks, time / 启动、时钟、时间 ---- */
#define WAKE_POWER_ON  1u   /* battery connected or reset / 接上电池或复位 */
#define WAKE_PIN       2u   /* WKUP pin: PIR, SETUP button or arm switch / WKUP 引脚：PIR、设置键或布防开关 */
#define WAKE_RTC       4u   /* RTC wake-up timer / RTC 唤醒定时器 */
#define WAKE_WATCHDOG  8u   /* independent watchdog reset (every ~32 s in Standby) / 独立看门狗复位（待机时约每 32 s 一次） */
void     hal_init(void);                 /* HSI 16 MHz, safe pin states / HSI 16 MHz，安全的引脚状态 */
uint32_t hal_wake_reason(void);
void     hal_clock_fast(int on);         /* 84 MHz PLL for the camera work / 摄像头处理用 84 MHz PLL */
uint32_t hal_now_s(void);                /* RTC seconds / RTC 秒数 */
uint32_t hal_ms(void);                   /* ms since boot, keeps counting in hal_sleep_ms / 开机以来的毫秒，hal_sleep_ms 期间也计数 */
void     hal_delay_ms(uint32_t ms);
void     hal_sleep_ms(uint32_t ms);      /* Stop mode; a ring or the SETUP key ends it early / 停止模式；振铃或设置键会提前结束 */
/* Deepest sleep, never returns. wake_after_s = 0 keeps the RTC timer running as it is.
 * 最深睡眠，不返回。wake_after_s = 0 表示 RTC 定时器保持原样继续运行。 */
void     hal_standby(uint32_t wake_after_s);

/* ---- inputs / 输入 ---- */
int      hal_pir(void);                  /* 1 = motion now / 1 = 现在有运动 */
int      hal_setup_button(void);
int      hal_armed(void);                /* arm switch / 布防开关 */
int      hal_ringing(void);              /* ring detector / 振铃检测 */
uint32_t hal_battery_mv(void);
void     hal_led(int on);

/* ---- telephone line / 电话线 ---- */
int      hal_line_idle(void);            /* pulses relay K2 for ~60 ms / 让 K2 继电器吸合约 60 ms */
void     hal_hook(int offhook);          /* relay K1 / 继电器 K1 */
float    hal_loop_current(void);         /* relative, from the loop-current optocoupler / 相对值，来自环路电流光耦 */
void     hal_setup_mode(int on);         /* relay K3 + 24 V boost: house phone -> device / 继电器 K3 + 24 V 升压：电话机 → 本设备 */
uint32_t hal_local_loop_mv(void);        /* voltage of the local loop in setup mode / 设置模式下本地环路的电压 */

/* ---- audio (8 kHz) / 音频（8 kHz） ---- */
void     hal_audio_start(player_t *p);   /* ADC in + DAC out from player p / ADC 输入 + DAC 输出（来自播放器 p） */
void     hal_audio_stop(void);
/* Blocks until n new samples are there (n <= 256); returns n.
 * 阻塞直到有 n 个新样本（n ≤ 256）；返回 n。 */
int      hal_audio_read(int16_t *buf, int n);

/* ---- camera / 摄像头 ---- */
/* Analog camera on the AV (composite video) input.
 * 接在 AV（复合视频）输入上的模拟摄像头。 */
int      hal_cam_on(void);               /* 12 V on, wait for a video signal; 0 = no signal / 打开 12 V，等待视频信号；0 = 无信号 */
void     hal_cam_off(void);
/* One field, decoded to an LG_VIS_W x LG_VIS_H grey picture; 0 = no / bad signal.
 * 一场图像，解码为 LG_VIS_W x LG_VIS_H 灰度图；0 = 无信号或信号不良。 */
int      hal_cam_frame(vis_frame_t *out);
void     hal_ir_led(int on);

/* ---- storage / 存储 ---- */
void     hal_persist_load(lg_persist_t *p);
void     hal_persist_save(const lg_persist_t *p);
int      hal_settings_load(lg_settings_t *s);
int      hal_settings_save(const lg_settings_t *s);

/* ---- debug serial port (115200 8N1) / 调试串口 ---- */
void     hal_puts(const char *s);

#endif
