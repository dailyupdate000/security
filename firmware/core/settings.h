/*
 * settings.h -- the mobile numbers, kept in flash as 64-byte records.
 * settings.h —— 手机号码，以 64 字节记录的形式保存在闪存中。
 *
 * Records are appended one after another in a flash sector; the newest
 * valid record wins. The sector is erased only when it is full (128 KB /
 * 64 B = 2048 saves), which keeps flash wear tiny.
 * 记录在闪存扇区中依次追加；最新的有效记录生效。扇区写满才擦除
 * （128 KB / 64 B = 2048 次保存），因此闪存磨损极小。
 *
 * Record layout (little-endian) / 记录格式（小端）:
 *   0  u32 magic "LGS1"   4 u32 sequence number   8 char num[0][24]
 *  32  char num[1][24]   56 u32 reserved (0)     60 u32 CRC-32 of bytes 0..59
 */
#ifndef SETTINGS_H
#define SETTINGS_H
#include <stdint.h>
#include "lg_config.h"

#define SETTINGS_REC_SIZE 64u
#define SETTINGS_MAGIC    0x3153474Cu   /* "LGS1" */

typedef struct {
    char num[2][LG_NUMBER_MAX + 1];     /* "" = not set / "" = 未设置 */
} lg_settings_t;

uint32_t lg_crc32(const uint8_t *p, uint32_t n);
void settings_encode(const lg_settings_t *s, uint32_t seq, uint8_t rec[SETTINGS_REC_SIZE]);
int  settings_decode(const uint8_t rec[SETTINGS_REC_SIZE], lg_settings_t *s, uint32_t *seq);

/* Scan a flash area: loads the newest valid record (returns 1) and gives
 * the offset where the next record can be written (== size when full).
 * 扫描闪存区域：载入最新的有效记录（返回 1），并给出下一条记录可写入的偏移（写满时 == size）。 */
int settings_scan(const uint8_t *area, uint32_t size, lg_settings_t *s, uint32_t *seq, uint32_t *next_off);

int settings_count(const lg_settings_t *s);   /* numbers set / 已设置的号码数 */

#endif
