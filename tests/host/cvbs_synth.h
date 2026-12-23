/*
 * cvbs_synth.h -- a simulated cheap analog camera for the PC tests: makes the
 * ADC samples the STM32 would see on PA6, sample by sample.
 * cvbs_synth.h —— PC 测试用的模拟廉价摄像头：逐个生成 STM32 在 PA6 上会看到的 ADC 采样。
 *
 * Modelled: PAL or NTSC field structure (broad and equalizing pulses, half-line
 * offset of field 2), line sync, colour burst, a colour subcarrier on coloured
 * areas, the sync-tip clamp, the two-section RC input filter (2 x 330 ohm /
 * 560 pF, plus the 37.5 ohm source), slow drift, noise, a wrong sample clock (HSI tolerance), 10-bit
 * quantization at VDDA.
 * 模拟内容：PAL 或 NTSC 场结构（宽脉冲和均衡脉冲、第二场的半行偏移）、行同步、色同步、彩色区域
 * 上的彩色副载波、同步头钳位、两节 RC 输入滤波（2 x 330 欧 / 560 pF，加 37.5 欧信号源内阻）、缓慢漂移、噪声、
 * 不准的采样时钟（HSI 误差）、以 VDDA 为基准的 10 位量化。
 */
#ifndef CVBS_SYNTH_H
#define CVBS_SYNTH_H
#include <stdint.h>

#define SYN_W 160
#define SYN_H 120

typedef struct {
    /* settings / 设置 */
    int    ntsc;           /* 0 = PAL, 1 = NTSC */
    double ppm;            /* sample-clock error / 采样时钟误差 */
    double t0_us;          /* start time after the field-1 sync / 相对第一场同步的起始时间 */
    double tip_v;          /* clamped sync-tip voltage at the pin / 引脚上被钳位的同步头电压 */
    double gain;           /* 1.0 = standard 1 Vpp / 1.0 = 标准 1 Vpp */
    double noise_mv;       /* rms / 有效值 */
    double chroma_mv;      /* subcarrier amplitude on coloured pixels / 彩色像素上的副载波幅度 */
    double drift_mv;       /* slow wander of the clamp level / 钳位电平的缓慢漂移 */
    double vdda;           /* ADC reference / ADC 参考电压 */
    double fs_hz;          /* nominal sample rate / 标称采样率 */
    const uint8_t *img;    /* SYN_H x SYN_W luma 0..255 / 亮度 */
    const uint8_t *color;  /* SYN_H x SYN_W, 1 = saturated colour (may be 0) / 1 = 饱和色（可为空） */
    /* state / 状态 */
    double t, dt, y, k, y2, k2;
    uint32_t rng;
} synth_t;

void     synth_defaults(synth_t *s);
void     synth_start(synth_t *s);           /* call after changing settings / 修改设置后调用 */
uint16_t synth_next(synth_t *s);
/* Luma the decoder should give for output pixel (x, y) of an 80 x 60 picture,
 * using the decoder's crop window (for comparing). -1 if outside the picture.
 * 解码器对 80 x 60 输出像素 (x, y) 应给出的亮度（按解码器的裁剪窗口，用于比较）。 */
int      synth_expect(const synth_t *s, int x, int y);

#endif
