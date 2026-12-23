/*
 * startup_gcc.c -- reset handler and vector table for GCC / clang / zig
 * builds. Keil uses ST's assembler startup file instead
 * (third_party/cmsis/Device/ST/STM32F4xx/Source/startup_stm32f429xx.s); the
 * handler names below are the same, so hal_f429.c works with both.
 * startup_gcc.c —— GCC / clang / zig 编译用的复位处理和中断向量表。
 * Keil 使用 ST 的汇编启动文件（third_party/cmsis/.../startup_stm32f429xx.s）；
 * 下面的处理函数名与之相同，所以 hal_f429.c 两种情况都能用。
 *
 * IRQ numbers from stm32f429xx.h: RTC_WKUP = 3, EXTI3 = 9, EXTI4 = 10,
 * TIM6_DAC = 54. Unused vectors stop in Default_Handler; the independent
 * watchdog then resets the MCU, which releases the line relay.
 * 中断号来自 stm32f429xx.h：RTC_WKUP = 3，EXTI3 = 9，EXTI4 = 10，TIM6_DAC = 54。
 * 未使用的向量停在 Default_Handler；随后独立看门狗复位 MCU，线路继电器随之释放。
 */
#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);
void SystemInit(void);

void Reset_Handler(void);
void Default_Handler(void) { for (;;) {} }
void NMI_Handler(void)            __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)      __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)      __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)            __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)         __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void RTC_WKUP_IRQHandler(void)    __attribute__((weak, alias("Default_Handler")));
void EXTI3_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void EXTI4_IRQHandler(void)       __attribute__((weak, alias("Default_Handler")));
void TIM6_DAC_IRQHandler(void)    __attribute__((weak, alias("Default_Handler")));

#define N_IRQ 91
typedef void (*vec_t)(void);

__attribute__((section(".isr_vector"), used))
const vec_t g_vectors[16 + N_IRQ] = {
    [0]  = (vec_t)&_estack,
    [1]  = Reset_Handler,
    [2]  = NMI_Handler,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [5]  = BusFault_Handler,
    [6]  = UsageFault_Handler,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,
    [16 + 0 ... 16 + 2]         = Default_Handler,
    [16 + 3]                    = RTC_WKUP_IRQHandler,
    [16 + 4 ... 16 + 8]         = Default_Handler,
    [16 + 9]                    = EXTI3_IRQHandler,
    [16 + 10]                   = EXTI4_IRQHandler,
    [16 + 11 ... 16 + 53]       = Default_Handler,
    [16 + 54]                   = TIM6_DAC_IRQHandler,
    [16 + 55 ... 16 + N_IRQ - 1] = Default_Handler,
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;          /* initialised data: flash -> RAM / 已初始化数据：闪存 → RAM */
    for (dst = &_sbss; dst < &_ebss;) *dst++ = 0;   /* zero-initialised data / 清零数据 */
    SystemInit();
    main();
    for (;;) {}
}

/* The compiler may turn struct copies / loops into memcpy / memset calls.
 * 编译器可能把结构体复制或循环变成 memcpy / memset 调用。 */
void *memcpy(void *d, const void *s, unsigned int n)
{
    uint8_t *dd = (uint8_t *)d; const uint8_t *ss = (const uint8_t *)s;
    while (n--) *dd++ = *ss++;
    return d;
}
void *memset(void *d, int v, unsigned int n)
{
    uint8_t *dd = (uint8_t *)d;
    while (n--) *dd++ = (uint8_t)v;
    return d;
}
