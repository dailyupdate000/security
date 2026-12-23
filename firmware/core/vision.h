/*
 * vision.h -- "is the thing that moved a person?" from a few camera frames.
 * vision.h —— 根据几帧图像判断“移动的东西是不是人”。
 *
 * The PIR sensor already said "something warm moved". The camera checks
 * that the moving region has the size and shape of a person, so that
 * pets, curtains, sunlight and lamps do not cause calls.
 * Method (no training data needed): frame differences -> clean-up ->
 * largest connected region -> size / shape tests. docs/05_person_detection.md
 * PIR 传感器已经报告“有温暖的物体在动”。摄像头再检查移动区域的大小和形状是否像人，
 * 从而避免宠物、窗帘、阳光、灯光引起报警。
 * 方法（不需要训练数据）：帧差 → 清理 → 最大连通区域 → 大小/形状判断。见 docs/05_person_detection.md
 */
#ifndef VISION_H
#define VISION_H
#include <stdint.h>
#include "lg_config.h"

typedef struct { uint8_t px[LG_VIS_H][LG_VIS_W]; } vis_frame_t;

typedef enum {
    VIS_NO_PERSON = 0,
    VIS_PERSON,
    VIS_DARK,           /* too dark to judge / 太暗无法判断 */
    VIS_LIGHT_CHANGE    /* whole picture changed: lamp, sun, camera moved / 整幅画面变化：灯、阳光、摄像头移动 */
} vis_result_t;

typedef struct {        /* details, printed on the debug port / 细节，打印到调试串口 */
    int hits, pairs, light_pairs;
    int best_area, best_w, best_h, best_fill_pm;
    int mean;
} vis_report_t;

/* Analyse n frames (n <= LG_VIS_FRAMES), oldest first. With n = 1 only the
 * dark check is done (VIS_DARK or VIS_NO_PERSON).
 * 分析 n 帧（n ≤ LG_VIS_FRAMES），最早的在前。n = 1 时只检查是否太暗（VIS_DARK 或 VIS_NO_PERSON）。 */
vis_result_t vis_analyze(const vis_frame_t *frames, int n, vis_report_t *rep);

const char *vis_result_name(vis_result_t r);

#endif
