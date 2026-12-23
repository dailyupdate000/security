/*
 * fake_hal.h -- a simulated house for the PC tests: telephone exchange,
 * house phones, incoming rings, the mobile phone (with or without the app),
 * the camera scene, battery, switches. It also checks the safety rules:
 * the device must never take the line while a house phone is in use or
 * while it is ringing.
 * fake_hal.h —— PC 测试用的模拟房屋：电话交换机、家里的电话机、来电振铃、手机（装或不装 App）、
 * 摄像头场景、电池、开关。它同时检查安全规则：设备绝不能在家里电话使用中或振铃时占用线路。
 */
#ifndef FAKE_HAL_H
#define FAKE_HAL_H
#include <stdint.h>
#include "cvbs.h"
#include "cvbs_synth.h"

typedef enum { MOB_REJECT = 0, MOB_RING_FOREVER, MOB_ANSWER, MOB_OFF } mobile_mode_t;
typedef enum { CAM_EMPTY = 0, CAM_PERSON, CAM_CAT, CAM_LIGHT, CAM_DARK, CAM_BROKEN } cam_scene_t;

#define SIM_MAX_CALLS 64
#define SIM_MAX_SPANS 8

typedef struct { uint32_t start_ms, end_ms; } span_t;

typedef struct {
    /* scenario inputs / 场景输入 */
    mobile_mode_t mobile;
    cam_scene_t   scene;
    span_t house_offhook[SIM_MAX_SPANS]; int n_house;   /* a house phone in use / 家里电话使用中 */
    span_t ringing[SIM_MAX_SPANS];       int n_ring;    /* incoming call rings / 来电振铃 */
    int pir, setup_btn, armed;
    uint32_t battery_mv;
    uint32_t wake_reason;
    const char *setup_keys;      /* keys the user types in setup mode / 设置模式下用户按的键 */
    uint32_t setup_lift_ms;      /* when the handset is lifted (from setup start) / 拿起话筒的时间 */
    uint32_t now_s_base;
    /* results / 结果 */
    int n_calls;
    char called[SIM_MAX_CALLS][24];
    uint32_t call_ms[SIM_MAX_CALLS];       /* time the exchange connected the call / 交换机接通时间 */
    int violations;                        /* safety rule broken / 违反安全规则次数 */
    int hook_events;
    uint32_t max_hook_overlap_ms;          /* longest time we stayed off-hook while a house phone was too / 与家里电话同时摘机的最长时间 */
    int setup_mode_on;
    int cam_frames;
    /* analog camera / 模拟摄像头 */
    int    cam_ntsc;               /* 0 = PAL, 1 = NTSC */
    double cam_ppm;                /* sample-clock error / 采样时钟误差 */
    double cam_chroma_mv;          /* colour subcarrier on the red poster / 红色海报上的彩色副载波 */
    cvbs_info_t cam_info;          /* last decode / 最近一次解码 */
} sim_t;

extern sim_t g_sim;
void sim_reset(void);
uint32_t sim_time_ms(void);
void sim_advance(uint32_t ms);
/* Capture one field from a simulated camera exactly as the STM32 port does
 * (ring buffer, streaming field-start search, decode). Returns the decoder result.
 * 按 STM32 端完全相同的方式从模拟摄像头采集一场（环形缓冲、流式找场起点、解码）。返回解码结果。 */
cvbs_err_t fake_capture(synth_t *syn, vis_frame_t *out, cvbs_info_t *info);

#endif
