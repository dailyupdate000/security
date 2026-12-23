/*
 * keypad.c -- see keypad.h. Keys collect in a buffer until '#'.
 * keypad.c —— 见 keypad.h。按键先存入缓冲区，直到按下 '#'。
 */
#include "keypad.h"

void keypad_reset(keypad_t *k) { k->len = 0; k->buf[0] = 0; k->slot = 0; k->number[0] = 0; }

static int is_digit(char c) { return c >= '0' && c <= '9'; }

static kp_action_t finish(keypad_t *k)
{
    const char *s = k->buf;
    int n = k->len;
    k->len = 0;
    k->number[0] = 0;
    k->slot = 0;
    if (n == 0) return KP_ERROR;
    if (s[0] != '*') {                                  /* plain number / 普通号码 */
        if (n > LG_NUMBER_MAX) return KP_ERROR;
        for (int i = 0; i < n; i++) { if (!is_digit(s[i])) return KP_ERROR; k->number[i] = s[i]; }
        k->number[n] = 0;
        return KP_SAVE;
    }
    if (n < 2) return KP_ERROR;
    char cmd = s[1];
    if (cmd == '1' || cmd == '2') {
        k->slot = cmd - '1';
        int m = n - 2;
        if (m == 0) return KP_DELETE;
        if (m > LG_NUMBER_MAX) return KP_ERROR;
        for (int i = 0; i < m; i++) { if (!is_digit(s[2 + i])) return KP_ERROR; k->number[i] = s[2 + i]; }
        k->number[m] = 0;
        return KP_SAVE;
    }
    if (n != 2) return KP_ERROR;
    switch (cmd) {
    case '7': return KP_READBACK;
    case '8': return KP_TEST;
    case '0': return KP_CLEAR_ALL;
    default:  return KP_ERROR;
    }
}

kp_action_t keypad_key(keypad_t *k, char key)
{
    if (key == '#') return finish(k);
    if (key == '*' && k->len == 1 && k->buf[0] == '*') { k->len = 0; return KP_NONE; }   /* "**" = restart / 重新开始 */
    if (k->len >= (int)sizeof k->buf - 1) { k->len = 0; return KP_ERROR; }
    k->buf[k->len++] = key;
    k->buf[k->len] = 0;
    return KP_NONE;
}
