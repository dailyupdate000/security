/*
 * cvbs.h -- composite video (CVBS, the yellow "AV" plug of a cheap analog
 * camera) to a small grey picture, from raw ADC samples. Portable C: the
 * STM32 port fills a ring buffer with ADC samples, the PC tests fill it with
 * a simulated camera signal (tests/host/cvbs_synth.c).
 * cvbs.h —— 把复合视频（CVBS，廉价模拟摄像头黄色 "AV" 插头输出的信号）的原始 ADC 采样
 * 转换成小尺寸灰度图。可移植 C 代码：STM32 端用 ADC 采样填充环形缓冲区，PC 测试用模拟的
 * 摄像头信号填充（tests/host/cvbs_synth.c）。
 *
 * Signal facts used (docs/standards/FACTS.md, section "Composite video"):
 * 用到的信号参数（docs/standards/FACTS.md 的 "Composite video" 一节）：
 *   PAL  (625 lines, 50 fields/s): line 64 us, sync pulse 4.7 us, sync -300 mV,
 *        white +700 mV above blanking, field-sync (broad) pulses 27.3 us.
 *   NTSC (525 lines, 59.94 fields/s): line 63.556 us, sync 4.7 us, sync -40 IRE,
 *        white 100 IRE, black ("setup") 7.5 IRE, broad pulses 27.1 us.
 *   (ITU-R BT.1700 Table 2 and 3; SMPTE 170M Tables 1 and 2.)
 *
 * How the samples must look / 对采样的要求:
 *   10-bit, about 1.6 MS/s, the sync tips clamped to a fixed level by the
 *   input circuit (docs/06_hardware.md, "analog camera input"). Higher values
 *   = brighter.
 *   10 位，约 1.6 MS/s，同步头由输入电路钳位到固定电平（见 docs/06_hardware.md
 *   "模拟摄像头输入"）。数值越大越亮。
 */
#ifndef CVBS_H
#define CVBS_H
#include <stdint.h>
#include "vision.h"

typedef enum {
    CVBS_OK = 0,
    CVBS_NO_SIGNAL,     /* flat input: camera off, cable loose / 输入平坦：摄像头没电、线松了 */
    CVBS_NO_VSYNC,      /* no field-sync pulses found / 找不到场同步脉冲 */
    CVBS_LOST_LINES     /* too many line-sync pulses missing / 丢失的行同步脉冲太多 */
} cvbs_err_t;

typedef enum { CVBS_STD_UNKNOWN = 0, CVBS_PAL, CVBS_NTSC } cvbs_std_t;

typedef struct {
    cvbs_err_t err;
    cvbs_std_t std;
    int   half_lines;   /* half-lines from one field sync to the next (625 PAL, 525 NTSC) / 两次场同步之间的半行数 */
    int   sync_tip;     /* ADC counts / ADC 计数值 */
    int   sync_amp;     /* blanking minus sync tip, counts (about 93 at 1 Vpp) / 消隐电平减同步头，计数值 */
    int   missed;       /* line syncs not found and guessed / 没找到、靠推算的行同步数 */
    float line_len;     /* samples per line, measured / 每行采样数（实测） */
} cvbs_info_t;

/* Streaming search for the start of a field (the first broad field-sync
 * pulse after at least 1 ms without one). Feed every sample in order.
 * 流式查找一场的开始（至少 1 ms 没有场同步宽脉冲之后的第一个宽脉冲）。按顺序送入每个采样。 */
typedef struct {
    uint32_t n;          /* samples fed so far / 已送入的采样数 */
    uint32_t warm;       /* samples used to learn the levels / 用于学习电平的采样数 */
    uint32_t min_run;    /* samples = 15 us / 15 us 对应的采样数 */
    uint32_t quiet_need; /* samples = 1 ms / 1 ms 对应的采样数 */
    uint32_t run, quiet;
    int      vmin, vmax, thr, armed;
    uint32_t found_at;   /* sample index where the broad pulse began / 宽脉冲开始处的采样序号 */
} cvbs_hunt_t;

void cvbs_hunt_init(cvbs_hunt_t *h, uint32_t fs_hz);
/* Returns 1 once, when the field start has been found (h->found_at). / 找到场起点时返回 1（一次）。 */
int  cvbs_hunt_feed(cvbs_hunt_t *h, uint16_t s);
/* 1 when the hunt has seen a real video signal (not a flat line). / 看到真实视频信号（非平直）时为 1。 */
int  cvbs_hunt_signal(const cvbs_hunt_t *h);

/* Decode one field. ring[ring_len] holds the samples; the field starts
 * shortly after index `start` and `count` samples (wrapping) are valid.
 * fs_hz = nominal sample rate (the decoder measures the real line length).
 * Writes an LG_VIS_W x LG_VIS_H grey picture: 0 = black, 255 = white.
 * 解码一场。ring[ring_len] 存放采样；场在 start 之后不远处开始，从 start 起（可回绕）
 * 共有 count 个有效采样。fs_hz = 标称采样率（解码器会实测真实行长）。
 * 输出 LG_VIS_W x LG_VIS_H 灰度图：0 = 黑，255 = 白。 */
cvbs_err_t cvbs_decode(const uint16_t *ring, uint32_t ring_len, uint32_t start, uint32_t count,
                       uint32_t fs_hz, vis_frame_t *out, cvbs_info_t *info);

const char *cvbs_err_name(cvbs_err_t e);

#endif
