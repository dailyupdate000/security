/*
 * keypad.h -- commands typed on the HOUSE TELEPHONE in setup mode.
 * keypad.h —— 设置模式下在家里电话机上输入的命令。
 *
 *   <number> #        save as mobile number 1            保存为手机号码 1
 *   *1 <number> #     save as mobile number 1            保存为手机号码 1
 *   *2 <number> #     save as mobile number 2 (optional)  保存为手机号码 2（可选）
 *   *1#  / *2#        delete number 1 / 2                 删除号码 1 / 2
 *   *7#               read the numbers back (beeps)       用提示音读回号码
 *   *8#               test: send the TEST code after you hang up   测试：挂机后发送测试代码
 *   *0#               delete all numbers                  删除全部号码
 *   **                start the current entry again       重新开始当前输入
 * docs/03_user_guide.md
 */
#ifndef KEYPAD_H
#define KEYPAD_H
#include "lg_config.h"

typedef enum {
    KP_NONE = 0, KP_SAVE, KP_DELETE, KP_READBACK, KP_TEST, KP_CLEAR_ALL, KP_ERROR
} kp_action_t;

typedef struct {
    char buf[LG_NUMBER_MAX + 4];
    int  len;
    /* result of the last completed command / 最近完成的命令结果 */
    int  slot;                       /* 0 or 1 */
    char number[LG_NUMBER_MAX + 1];
} keypad_t;

void keypad_reset(keypad_t *k);
/* Feed one key; returns an action when a command is complete.
 * 输入一个按键；命令完整时返回动作。 */
kp_action_t keypad_key(keypad_t *k, char key);

#endif
