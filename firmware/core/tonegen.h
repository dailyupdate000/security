/*
 * tonegen.h -- makes the sounds the device sends: DTMF digits (to dial the
 * mobile phone) and beeps (to talk to the user in setup mode).
 * tonegen.h —— 生成设备发出的声音：DTMF 数字（拨打手机）和提示音（设置模式下与用户交互）。
 *
 * A "player" holds a list of segments (f1, f2, amplitude, duration). The
 * 8 kHz timer interrupt calls player_next() once per sample.
 * “播放器”保存一串音段（f1, f2, 幅度, 时长）。8 kHz 定时器中断每个样本调用一次 player_next()。
 */
#ifndef TONEGEN_H
#define TONEGEN_H
#include <stdint.h>

typedef struct {
    uint16_t f1, f2;      /* Hz; 0 = unused (f1 = 0 and f2 = 0 means silence) / 0 = 不用（都为 0 表示静音） */
    uint16_t a1, a2;      /* peak of each tone, DAC counts / 每个单音的峰值，DAC 计数 */
    uint16_t ms;          /* duration / 时长 */
} tone_seg_t;

#define PLAYER_MAX_SEGS 1024   /* read-back of 2 x 20 digits needs up to ~850 / 读回 2 x 20 位数字最多需要约 850 */

typedef struct {
    tone_seg_t seg[PLAYER_MAX_SEGS];
    volatile uint16_t count;   /* segments queued / 已排队的音段数 */
    volatile uint16_t idx;     /* segment playing / 正在播放的音段 */
    uint32_t left;             /* samples left in it / 本音段剩余样本数 */
    uint32_t ph1, ph2, inc1, inc2;
} player_t;

void tonegen_init(void);                       /* builds the sine table / 生成正弦表 */
/* DTMF frequencies of a key; returns 0 for an unknown key.
 * 某个按键的 DTMF 频率；未知按键返回 0。 */
int dtmf_freqs(char key, uint16_t *lo, uint16_t *hi);

void player_clear(player_t *p);
/* One segment; f2's amplitude is the same as f1's. / 一个音段；f2 的幅度与 f1 相同。 */
int  player_add(player_t *p, uint16_t f1, uint16_t f2, uint16_t ampl, uint16_t ms);
/* One segment with separate amplitudes. / 一个音段，两个单音幅度分别指定。 */
int  player_add2(player_t *p, uint16_t f1, uint16_t a1, uint16_t f2, uint16_t a2, uint16_t ms);
/* Queue a whole number as DTMF; returns 0 if a character is not a key.
 * 把整个号码排成 DTMF；有非法字符时返回 0。 */
int  player_add_digits(player_t *p, const char *digits);
/* Beeps that tell a digit d: d short beeps (0 -> 10), then a pause.
 * 用提示音报数字 d：d 声短音（0 → 10 声），然后停顿。 */
int  player_add_digit_beeps(player_t *p, char d);
int  player_busy(const player_t *p);
/* Next sample, signed, centred on 0 (add 2048 for the DAC).
 * 下一个样本，有符号，以 0 为中心（送 DAC 前加 2048）。 */
int16_t player_next(player_t *p);

#endif
