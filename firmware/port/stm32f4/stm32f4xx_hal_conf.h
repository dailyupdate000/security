/*
 * stm32f4xx_hal_conf.h -- configuration of ST's STM32F4 HAL library
 * (firmware/third_party/stm32f4xx_hal_driver, v1.8.6, BSD-3-Clause).
 * Made from ST's stm32f4xx_hal_conf_template.h. Only the modules that
 * hal_f429.c uses are switched on; their sources are the only HAL files in
 * the build and in third_party.
 * stm32f4xx_hal_conf.h —— ST STM32F4 HAL 库（firmware/third_party/stm32f4xx_hal_driver，
 * v1.8.6，BSD-3-Clause）的配置。由 ST 的 stm32f4xx_hal_conf_template.h 改写。
 * 只打开 hal_f429.c 用到的模块；构建和 third_party 中也只有这些模块的源文件。
 *
 * To use another module (for example SPI): copy its .c / .h from ST's
 * stm32f4xx-hal-driver into third_party, add the .c to the build, and add
 * its #define and #include below.
 * 要使用其他模块（例如 SPI）：从 ST 的 stm32f4xx-hal-driver 把它的 .c / .h 复制到
 * third_party，把 .c 加入构建，并在下面加上它的 #define 和 #include。
 */
#ifndef STM32F4xx_HAL_CONF_H
#define STM32F4xx_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------- modules / 模块 ------------------------------ */
#define HAL_MODULE_ENABLED
#define HAL_ADC_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DAC_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_IWDG_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_RTC_MODULE_ENABLED
#define HAL_TIM_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED

/* ----------------------- oscillators / 振荡器 -------------------------- */
/* The board has no HSE crystal: the CPU runs from HSI (16 MHz) or the PLL
 * fed by HSI. HSE_VALUE is only here because the RCC driver needs it.
 * 电路板没有 HSE 晶振：CPU 用 HSI（16 MHz）或由 HSI 驱动的 PLL。HSE_VALUE 只是 RCC 驱动需要。 */
#if !defined(HSE_VALUE)
#define HSE_VALUE              8000000U
#endif
#if !defined(HSE_STARTUP_TIMEOUT)
#define HSE_STARTUP_TIMEOUT    100U
#endif
#if !defined(HSI_VALUE)
#define HSI_VALUE              16000000U
#endif
#if !defined(LSI_VALUE)
#define LSI_VALUE              32000U      /* typical; 17..47 kHz / 典型值；17..47 kHz */
#endif
#if !defined(LSE_VALUE)
#define LSE_VALUE              32768U      /* Y1 */
#endif
/* Give up on the 32.768 kHz crystal after 3 s and use LSI (hal_f429.c rtc_init).
 * 3 s 后仍未起振则放弃 32.768 kHz 晶振，改用 LSI（hal_f429.c 的 rtc_init）。 */
#if !defined(LSE_STARTUP_TIMEOUT)
#define LSE_STARTUP_TIMEOUT    3000U
#endif
#if !defined(EXTERNAL_CLOCK_VALUE)
#define EXTERNAL_CLOCK_VALUE   12288000U   /* I2S_CKIN, not used / 未使用 */
#endif

/* --------------------------- system / 系统 ----------------------------- */
#define VDD_VALUE                  3300U
#define TICK_INT_PRIORITY          0x0FU   /* SysTick lowest; the audio timer uses 1 / SysTick 最低；音频定时器用 1 */
#define USE_RTOS                   0U
/* Prefetch costs current and gives nothing at 16 MHz with 0 wait states;
 * hal_clock_fast() switches it on for 84 MHz.
 * 16 MHz、0 等待周期时预取只耗电而无益处；hal_clock_fast() 在 84 MHz 时打开它。 */
#define PREFETCH_ENABLE            0U
#define INSTRUCTION_CACHE_ENABLE   1U
#define DATA_CACHE_ENABLE          1U

#define USE_HAL_ADC_REGISTER_CALLBACKS    0U
#define USE_HAL_DAC_REGISTER_CALLBACKS    0U
#define USE_HAL_RTC_REGISTER_CALLBACKS    0U
#define USE_HAL_TIM_REGISTER_CALLBACKS    0U
#define USE_HAL_UART_REGISTER_CALLBACKS   0U
#define USE_SPI_CRC                       0U

/* Uncomment to let the HAL check every argument (bigger and slower).
 * 取消注释可让 HAL 检查每个参数（代码更大、更慢）。 */
/* #define USE_FULL_ASSERT 1U */

/* -------------------------- headers / 头文件 --------------------------- */
#include "stm32f4xx_hal_rcc.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_dma.h"
#include "stm32f4xx_hal_cortex.h"
#include "stm32f4xx_hal_adc.h"
#include "stm32f4xx_hal_dac.h"
#include "stm32f4xx_hal_flash.h"
#include "stm32f4xx_hal_iwdg.h"
#include "stm32f4xx_hal_pwr.h"
#include "stm32f4xx_hal_rtc.h"
#include "stm32f4xx_hal_tim.h"
#include "stm32f4xx_hal_uart.h"

#ifdef USE_FULL_ASSERT
#define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
void assert_failed(uint8_t *file, uint32_t line);
#else
#define assert_param(expr) ((void)0U)
#endif

#ifdef __cplusplus
}
#endif

#endif /* STM32F4xx_HAL_CONF_H */
