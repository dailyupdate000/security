/*
 * tones.h -- listening to the telephone line: call-progress tones
 * (dial / ringback / busy), voice, and DTMF keys.
 * tones.h —— 监听电话线：呼叫进程音（拨号音/回铃音/忙音）、语音和 DTMF 按键。
 *
 * Input: blocks of signed audio samples at 8 kHz (ADC value minus 2048).
 * Everything here is plain C with float math (the Cortex-M4F has an FPU),
 * and is tested on the PC (tests/host).
 * 输入：8 kHz 的有符号音频样本块（ADC 值减 2048）。
 * 这里全部是普通 C 代码，使用浮点运算（Cortex-M4F 有 FPU），并在 PC 上测试（tests/host）。
 */
#ifndef TONES_H
#define TONES_H
#include <stdint.h>

/* ---- one analysed block / 单个分析块的结果 ---- */
typedef struct {
    float rms2;        /* mean square after DC removal / 去直流后的均方值 */
    float purity;      /* best tone-group purity 0..~1 / 最佳音组纯度 0..~1 */
    int   group;       /* index of that group, -1 if silent / 该音组编号，静音时为 -1 */
    uint8_t tone;      /* 1 = call-progress tone present / 1 = 有呼叫进程音 */
    uint8_t voice;     /* 1 = signal that is not a tone (speech etc.) / 1 = 非纯音信号（语音等） */
} tone_block_t;

void tones_init(void);   /* computes filter coefficients / 计算滤波器系数 */

/* Analyse LG_BLOCK_N samples. / 分析 LG_BLOCK_N 个样本。 */
tone_block_t tones_analyze(const int16_t *x, int n);

/* ---- call progress tracker / 呼叫进程跟踪器 ---- */
typedef enum {
    CP_NONE = 0,
    CP_DIALTONE,     /* continuous tone >= LG_DIALTONE_MIN_MS / 连续音 */
    CP_RINGBACK,     /* one ringback burst finished (long pause) / 一次回铃结束（长间隔） */
    CP_BUSY,         /* busy or congestion confirmed / 确认忙音或拥塞音 */
    CP_VOICE         /* speech or announcement / 语音或录音通知 */
} cp_event_t;

typedef struct {
    uint8_t  last_tone;       /* previous block had tone / 上一个块有音 */
    uint32_t on_ms, off_ms;   /* length of current run / 当前连续段长度 */
    uint32_t prev_on_ms;      /* length of the last finished tone burst / 上一次音段长度 */
    uint8_t  busy_cycles;
    uint8_t  dial_reported;
    uint8_t  voice_hist;      /* last 8 blocks, bit = voice / 最近 8 个块，1 位 = 语音 */
    uint8_t  voice_reported;
} cp_tracker_t;

void cp_reset(cp_tracker_t *t);
/* Feed one block result; returns an event or CP_NONE.
 * 输入一个块的结果；返回事件或 CP_NONE。 */
cp_event_t cp_feed(cp_tracker_t *t, const tone_block_t *b);

/* ---- DTMF receiver (setup mode) / DTMF 接收器（设置模式） ---- */
typedef struct {
    char cand;        /* key seen in the last block / 上一个块看到的键 */
    char held;        /* key reported and still held / 已报告且仍按住的键 */
    uint8_t gap;      /* blocks without a key / 无按键的块数 */
} dtmf_rx_t;

void dtmf_rx_reset(dtmf_rx_t *r);
/* Raw detection on one LG_DTMF_N block: returns '0'..'9','*','#','A'..'D' or 0.
 * 对一个 LG_DTMF_N 块的原始检测：返回按键字符或 0。 */
char dtmf_detect_block(const int16_t *x, int n);
/* Debounced: returns a key once per press, else 0.
 * 去抖动：每次按键只返回一次，否则返回 0。 */
char dtmf_rx_feed(dtmf_rx_t *r, const int16_t *x, int n);

#endif
