/*
 * board.h -- which STM32F429 pin does what. Must match hardware/pin_map.csv
 * and docs/06_hardware.md.
 * board.h —— STM32F429 每个引脚的用途。必须与 hardware/pin_map.csv 和 docs/06_hardware.md 一致。
 *
 *  Pin    Dir  Function                                        功能
 *  PA0    in   WKUP: PIR | SETUP key | arm pulse (diode OR)    唤醒：PIR / 设置键 / 布防脉冲（二极管或）
 *  PA1    an   ADC1_IN1  line audio in (op-amp, 1.65 V bias)    线路音频输入
 *  PA3    an   ADC2_IN3  loop current (optocoupler U6)          环路电流
 *  PA5    an   DAC_OUT2  audio out (to op-amp -> line/handset)  音频输出
 *  PA6    an   ADC1_IN6  VIDEO_IN: analog camera, composite video   模拟摄像头复合视频输入
 *              (75 ohm, sync-tip clamp ~0.4 V, 2 x RC low-pass)   （75 欧，同步头钳位约 0.4 V，两级 RC 低通）
 *  PA9    AF7  USART1_TX debug 115200                           调试串口
 *  PB12   out  PERIPH_EN#  low = op-amp + video clamp bias on    低 = 运放和视频钳位偏置上电
 *  PB13   out  IR_LED      high = infrared LEDs on               高 = 红外灯亮
 *  PB14   out  CAM_PWR_EN  high = 12 V boost -> camera on        高 = 12 V 升压 → 摄像头上电
 *  PC0    in   LINE_IDLE#  low = line voltage present (idle), 220 k pull-up   低 = 线路有电压（空闲），220 k 上拉
 *  PC1    an   ADC2_IN11 local loop voltage / 11 (setup mode)    本地环路电压 / 11（设置模式）
 *  PC2    in   PIR output                                       PIR 输出
 *  PC3    in   RING        high = ringing (EXTI3)                高 = 振铃
 *  PC4    in   SETUP key   high = pressed (EXTI4)                高 = 按下
 *  PC5    an   ADC2_IN15 battery / 2                             电池电压 / 2
 *  PC13   out  status LED                                       状态灯
 *  PD10   out  K1 hook relay       high = off-hook               高 = 摘机
 *  PD11   out  K2 line-sense relay high = sensing                高 = 检测
 *  PD12   out  K3 setup relay      high = house phone -> device  高 = 电话机接到本设备
 *  PD13   out  BOOST_EN            high = 24 V boost on          高 = 24 V 升压开
 *  PE2    in   ARMED      high = arm switch on (PIR powered)     高 = 布防开关打开（PIR 供电）
 */
#ifndef BOARD_H
#define BOARD_H

#define VBAT_DIVIDER      2u     /* 2.2 M / 2.2 M */
#define LOCAL_LOOP_DIV   11u     /* 100 k / 10 k  */
#define SETTINGS_ADDR    0x080E0000u   /* flash sector 11 / 闪存扇区 11 */
#define SETTINGS_SIZE    0x20000u      /* 128 KB */
#define SETTINGS_SECTOR  11u

#endif
