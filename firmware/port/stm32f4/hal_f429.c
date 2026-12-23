/*
 * hal_f429.c -- hal.h for the STM32F429 board (register level, no ST HAL
 * library, so it builds offline with only the CMSIS headers in third_party).
 * hal_f429.c —— STM32F429 电路板的 hal.h 实现（寄存器级，不用 ST HAL 库，
 * 因此只需 third_party 中的 CMSIS 头文件即可离线编译）。
 *
 * Power plan (values: docs/datasheets/FACTS.md, DS9405):
 * 电源规划（数值见 docs/datasheets/FACTS.md，DS9405）：
 *   Standby + RTC on LSE ~3 uA ......... between events / 事件之间
 *   Run on HSI 16 MHz    ~7-11 mA ...... telephone work / 电话工作
 *   Run on PLL 84 MHz    ~20-43 mA ..... camera + vision, ~3 s / 摄像头和视觉处理，约 3 s
 *   Stop                 >= 0.1 mA ..... waiting for a busy line / 等待忙线
 * An independent watchdog (~32 s) resets the MCU if the firmware ever
 * hangs; reset releases the hook relay, so the line can never stay seized.
 * 独立看门狗（约 32 s）在固件卡死时复位 MCU；复位会释放摘机继电器，因此线路绝不会一直被占用。
 */
#include "stm32f4xx.h"
#include "hal.h"
#include "board.h"
#include "lg_config.h"
#include "cvbs.h"

static volatile uint32_t s_ms;
static uint32_t s_hclk = 16000000u;
static uint32_t s_wake;
static uint32_t s_vdda_mv = 3300u;
static uint32_t s_periph;               /* users of the PERIPH rail (bit mask) / PERIPH 电源的使用者（位掩码） */

#define PERIPH_AUDIO  1
#define PERIPH_CAMERA 2

void SystemInit(void)
{
    SCB->CPACR |= (3uL << 20) | (3uL << 22);   /* FPU on / 打开 FPU */
}

void SysTick_Handler(void) { s_ms++; }

static void kick(void) { IWDG->KR = 0xAAAAu; }

static void systick_setup(void)
{
    SysTick->LOAD = s_hclk / 1000u - 1u;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;
}

void lg_delay_us(uint32_t us)
{
    uint32_t t0 = DWT->CYCCNT, n = us * (s_hclk / 1000000u);
    while (DWT->CYCCNT - t0 < n) {}
}

/* ------------------------------- GPIO ---------------------------------- */
static void pin(GPIO_TypeDef *g, int p, uint32_t mode, uint32_t af, uint32_t pupd)
{
    g->MODER = (g->MODER & ~(3u << (2 * p))) | (mode << (2 * p));
    g->PUPDR = (g->PUPDR & ~(3u << (2 * p))) | (pupd << (2 * p));
    if (mode == 2u) {
        volatile uint32_t *afr = &g->AFR[p >> 3];
        *afr = (*afr & ~(0xFu << (4 * (p & 7)))) | (af << (4 * (p & 7)));
    }
}
static void out(GPIO_TypeDef *g, int p, int v) { g->BSRR = v ? (1u << p) : (1u << (p + 16)); }
static int  in(GPIO_TypeDef *g, int p) { return (int)((g->IDR >> p) & 1u); }

static void gpio_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN |
                    RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN;
    /* Safe levels first, then outputs. Board pull resistors keep the same
     * levels in Standby, when these pins float.
     * 先设安全电平，再设为输出。待机时这些引脚悬空，板上的上下拉电阻保持同样的电平。 */
    out(GPIOB, 12, 1); out(GPIOB, 13, 0); out(GPIOB, 14, 0);
    out(GPIOC, 13, 0);
    out(GPIOD, 10, 0); out(GPIOD, 11, 0); out(GPIOD, 12, 0); out(GPIOD, 13, 0);
    pin(GPIOB, 12, 1, 0, 0); pin(GPIOB, 13, 1, 0, 0); pin(GPIOB, 14, 1, 0, 0);
    pin(GPIOC, 13, 1, 0, 0);
    pin(GPIOD, 10, 1, 0, 0); pin(GPIOD, 11, 1, 0, 0); pin(GPIOD, 12, 1, 0, 0); pin(GPIOD, 13, 1, 0, 0);
    pin(GPIOA, 0, 0, 0, 0);                       /* WKUP, external 100 k pull-down / 外部 100 k 下拉 */
    pin(GPIOC, 0, 0, 0, 0);                       /* LINE_IDLE#, external 220 k pull-up (R42) / 外部 220 k 上拉 */
    pin(GPIOC, 2, 0, 0, 0); pin(GPIOC, 3, 0, 0, 0); pin(GPIOC, 4, 0, 0, 0);
    pin(GPIOE, 2, 0, 0, 0);
    pin(GPIOA, 1, 3, 0, 0); pin(GPIOA, 3, 3, 0, 0); pin(GPIOA, 5, 3, 0, 0);
    pin(GPIOA, 6, 3, 0, 0);                       /* VIDEO_IN, ADC12_IN6 / 视频输入 */
    pin(GPIOC, 1, 3, 0, 0); pin(GPIOC, 5, 3, 0, 0);
    pin(GPIOA, 9, 2, 7, 0);                       /* USART1_TX */
}

void lg_periph_power(int user_bit, int on)
{
    if (on) s_periph |= (uint32_t)user_bit; else s_periph &= ~(uint32_t)user_bit;
    out(GPIOB, 12, s_periph == 0);                /* PMOS: low = on / P 沟道 MOS：低 = 开 */
}

/* ------------------------------- UART ---------------------------------- */
static void uart_setup(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    USART1->CR1 = 0;
    USART1->BRR = (s_hclk + 57600u) / 115200u;   /* APB2 = HCLK in both clock modes / 两种时钟模式下 APB2 = HCLK */
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE;
}

void hal_puts(const char *s)
{
    for (; *s; s++) {
        uint32_t t = 0;
        while (!(USART1->SR & USART_SR_TXE) && ++t < 100000u) {}
        USART1->DR = (uint8_t)*s;
    }
}

/* -------------------------------- RTC ---------------------------------- */
static void rtc_unlock(void) { PWR->CR |= PWR_CR_DBP; RTC->WPR = 0xCAu; RTC->WPR = 0x53u; }
static void rtc_lock(void)   { RTC->WPR = 0xFFu; }

static void rtc_init(void)
{
    PWR->CR |= PWR_CR_DBP;
    if (!(RCC->BDCR & RCC_BDCR_RTCEN)) {
        /* First power-up: start the 32.768 kHz crystal; fall back to the
         * internal LSI (~32 kHz, less accurate) if there is none.
         * 首次上电：启动 32.768 kHz 晶振；没有晶振时退回内部 LSI（约 32 kHz，精度较低）。 */
        uint32_t prer = (127u << 16) | 255u;
        RCC->BDCR |= RCC_BDCR_LSEON;
        uint32_t t0 = s_ms;
        while (!(RCC->BDCR & RCC_BDCR_LSERDY) && s_ms - t0 < 3000u) {}
        if (RCC->BDCR & RCC_BDCR_LSERDY) {
            RCC->BDCR |= RCC_BDCR_RTCSEL_0;
        } else {
            RCC->BDCR &= ~RCC_BDCR_LSEON;
            RCC->CSR |= RCC_CSR_LSION;
            while (!(RCC->CSR & RCC_CSR_LSIRDY)) {}
            RCC->BDCR |= RCC_BDCR_RTCSEL_1;
            prer = (127u << 16) | 249u;
            hal_puts("RTC: no 32.768 kHz crystal, using LSI\r\n");
        }
        RCC->BDCR |= RCC_BDCR_RTCEN;
        rtc_unlock();
        RTC->ISR |= RTC_ISR_INIT;
        while (!(RTC->ISR & RTC_ISR_INITF)) {}
        RTC->PRER = prer & 0x7FFFu;               /* PREDIV_S first, then PREDIV_A (RM0090) / 先写 PREDIV_S，再写 PREDIV_A */
        RTC->PRER = prer;
        RTC->TR = 0;
        RTC->DR = (2u << 20) | (6u << 16) | (4u << 13) | (1u << 8) | 1u;   /* 2026-01-01, Thursday / 2026-01-01，星期四 */
        RTC->CR &= ~RTC_CR_FMT;
        RTC->ISR &= ~RTC_ISR_INIT;
        rtc_lock();
    }
    /* After Standby the calendar shadow registers must re-synchronise.
     * 待机唤醒后日历影子寄存器必须重新同步。 */
    rtc_unlock();
    RTC->ISR &= ~RTC_ISR_RSF;
    rtc_lock();
    uint32_t t0 = s_ms;
    while (!(RTC->ISR & RTC_ISR_RSF) && s_ms - t0 < 100u) {}
}

static uint32_t bcd2(uint32_t v) { return (v >> 4) * 10u + (v & 0xFu); }

/* Seconds since 2000-01-01 and 1/256 s fraction. / 自 2000-01-01 起的秒数及 1/256 秒的小数部分。 */
static uint32_t rtc_read(uint32_t *frac256)
{
    uint32_t ssr = RTC->SSR, tr = RTC->TR, dr = RTC->DR;   /* SSR/TR lock DR until DR is read / 读 SSR/TR 会锁定 DR 直到读 DR */
    uint32_t y = bcd2((dr >> 16) & 0xFFu), m = bcd2((dr >> 8) & 0x1Fu), d = bcd2(dr & 0x3Fu);
    static const uint16_t before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    uint32_t days = y * 365u + (y + 3u) / 4u + before[(m - 1u) % 12u] + d - 1u;
    if (m > 2u && (y % 4u) == 0u) days++;
    uint32_t s = days * 86400u + bcd2((tr >> 16) & 0x3Fu) * 3600u + bcd2((tr >> 8) & 0x7Fu) * 60u + bcd2(tr & 0x7Fu);
    if (frac256) {
        uint32_t ps = RTC->PRER & 0x7FFFu;
        *frac256 = (ps - (ssr & 0xFFFFu)) * 256u / (ps + 1u);
    }
    return s;
}

uint32_t hal_now_s(void) { return rtc_read(0); }

static uint32_t rtc_time256(void) { uint32_t f; uint32_t s = rtc_read(&f); return s * 256u + f; }

/* Program the RTC wake-up timer. hz2048 = 1: units of 1/2048 s (max 32 s);
 * else units of 1 s (ck_spre). RM0090 RTC_CR WUCKSEL.
 * 设置 RTC 唤醒定时器。hz2048 = 1：单位 1/2048 s（最长 32 s）；否则单位 1 s（ck_spre）。 */
static void rtc_wakeup(uint32_t count, int hz2048)
{
    rtc_unlock();
    RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
    while (!(RTC->ISR & RTC_ISR_WUTWF)) {}
    RTC->CR &= ~RTC_CR_WUCKSEL;
    if (!hz2048) RTC->CR |= RTC_CR_WUCKSEL_2;      /* 100: ck_spre (1 Hz) */
    RTC->WUTR = count ? count - 1u : 0u;
    RTC->ISR &= ~RTC_ISR_WUTF;
    RTC->CR |= RTC_CR_WUTIE | RTC_CR_WUTE;
    rtc_lock();
    EXTI->PR = 1u << 22;
    EXTI->IMR |= 1u << 22;
    EXTI->RTSR |= 1u << 22;                       /* EXTI line 22 = RTC wake-up / EXTI 线 22 = RTC 唤醒 */
}

static void rtc_wakeup_off(void)
{
    rtc_unlock();
    RTC->CR &= ~(RTC_CR_WUTE | RTC_CR_WUTIE);
    RTC->ISR &= ~RTC_ISR_WUTF;
    rtc_lock();
    EXTI->PR = 1u << 22;
}

void RTC_WKUP_IRQHandler(void) { RTC->ISR &= ~RTC_ISR_WUTF; EXTI->PR = 1u << 22; }
void EXTI3_IRQHandler(void)    { EXTI->PR = 1u << 3; }
void EXTI4_IRQHandler(void)    { EXTI->PR = 1u << 4; }

/* -------------------------------- ADC ---------------------------------- */
static uint16_t adc_read(ADC_TypeDef *a, uint32_t ch)
{
    a->CR2 |= ADC_CR2_ADON;
    if (ch < 10u) a->SMPR2 |= 7u << (3u * ch); else a->SMPR1 |= 7u << (3u * (ch - 10u));   /* 480 cycles / 480 周期 */
    a->SQR1 = 0; a->SQR3 = ch;
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) {
        a->CR2 |= ADC_CR2_SWSTART;
        uint32_t t = 0;
        while (!(a->SR & ADC_SR_EOC) && ++t < 100000u) {}
        sum += a->DR;
    }
    return (uint16_t)(sum / 8u);
}

static uint32_t adc2_mv(uint32_t ch)
{
    RCC->APB2ENR |= RCC_APB2ENR_ADC2EN;
    uint32_t raw = adc_read(ADC2, ch);
    ADC2->CR2 &= ~ADC_CR2_ADON;
    return raw * s_vdda_mv / 4095u;
}

/* VDDA from the internal reference and its factory value (DS9405:
 * VREFINT_CAL at 0x1FFF7A2A, measured at VDDA = 3.3 V). Needs ADC1 free.
 * 用内部参考电压及其出厂校准值计算 VDDA（DS9405：VREFINT_CAL 位于 0x1FFF7A2A，在 VDDA = 3.3 V 下测得）。需要 ADC1 空闲。 */
static int s_audio_on;
static void measure_vdda(void)
{
    if (s_audio_on) return;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    ADC123_COMMON->CCR = (ADC123_COMMON->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_TSVREFE;   /* ADC clock = PCLK2 / 2 */
    lg_delay_us(20);
    uint32_t raw = adc_read(ADC1, 17u);
    ADC123_COMMON->CCR &= ~ADC_CCR_TSVREFE;
    ADC1->CR2 &= ~ADC_CR2_ADON;
    uint32_t cal = *(const volatile uint16_t *)0x1FFF7A2Au;
    if (raw > 1000u && cal > 1000u) s_vdda_mv = 3300u * cal / raw;
}

/* ------------------------------- start --------------------------------- */
uint32_t hal_wake_reason(void) { return s_wake; }

static void iwdg_start(void)
{
    IWDG->KR = 0xCCCCu;                /* start (LSI starts by itself) / 启动（LSI 自动开启） */
    IWDG->KR = 0x5555u;
    IWDG->PR = 6u;                     /* /256 */
    IWDG->RLR = 4095u;                 /* 4096 * 256 / 32 kHz = ~32 s (LSI 17..47 kHz: 22..60 s) */
    uint32_t t = 0;
    while (IWDG->SR && ++t < 1000000u) {}
    kick();
}

void hal_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    PWR->CR |= PWR_CR_DBP;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Why did we start? (RM0090 PWR_CSR, RCC_CSR) / 为什么启动？ */
    uint32_t w = 0;
    int iwdg = (RCC->CSR & RCC_CSR_IWDGRSTF) != 0;
    int sb = (PWR->CSR & PWR_CSR_SBF) != 0;
    int rtcw = (RTC->ISR & RTC_ISR_WUTF) != 0;
    if (iwdg) w |= WAKE_WATCHDOG;
    if (sb) { if (rtcw) w |= WAKE_RTC; else if (!iwdg) w |= WAKE_PIN; }
    else if (!iwdg) w |= WAKE_POWER_ON;
    RCC->CSR |= RCC_CSR_RMVF;
    PWR->CR |= PWR_CR_CSBF | PWR_CR_CWUF;
    RTC->ISR &= ~RTC_ISR_WUTF;                     /* bits 13:8 of RTC_ISR are not write-protected / RTC_ISR 的 13:8 位不受写保护 */

    /* Voltage scale 3 (enough up to 120 MHz) saves power. / 电压等级 3（最高 120 MHz）以省电。 */
    PWR->CR = (PWR->CR & ~PWR_CR_VOS) | PWR_CR_VOS_0;

    gpio_init();
    if (in(GPIOA, 0)) w |= WAKE_PIN;               /* PIR / key still high / PIR 或按键仍为高 */
    s_wake = w;
    iwdg_start();                                  /* a watchdog reset stops the watchdog: restart it / 看门狗复位后看门狗停止：重新启动 */
    if (w == WAKE_WATCHDOG) return;                /* nothing to do: main() goes back to Standby at once / 无事可做：main() 立即回到待机 */
    systick_setup();
    uart_setup();
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;     /* watchdog pauses at a breakpoint / 断点时看门狗暂停 */
#ifdef LG_DEBUG_LOWPOWER
    /* Keep the debugger alive in Stop/Standby (costs current). / 在停止/待机模式保持调试器连接（会增加电流）。 */
    DBGMCU->CR |= DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP | DBGMCU_CR_DBG_STANDBY;
#endif
    rtc_init();

    /* EXTI 3 (ring, PC3) and 4 (SETUP key, PC4) end a Stop-mode sleep.
     * EXTI 3（振铃，PC3）和 4（设置键，PC4）可结束停止模式休眠。 */
    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(0xFu << 12)) | (2u << 12);
    SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~0xFu) | 2u;
    EXTI->RTSR |= (1u << 3) | (1u << 4);
    EXTI->IMR  |= (1u << 3) | (1u << 4);
    EXTI->PR = (1u << 3) | (1u << 4);
    NVIC_EnableIRQ(EXTI3_IRQn);
    NVIC_EnableIRQ(EXTI4_IRQn);
    NVIC_EnableIRQ(RTC_WKUP_IRQn);
    measure_vdda();
}

/* ------------------------------- clocks -------------------------------- */
void hal_clock_fast(int on)
{
    if (on) {
        /* HSI 16 MHz / M 16 * N 336 / P 4 = 84 MHz. VCO input 1 MHz, VCO 336 MHz.
         * 16 MHz / 16 * 336 / 4 = 84 MHz。VCO 输入 1 MHz，VCO 336 MHz。 */
        RCC->PLLCFGR = (16u << RCC_PLLCFGR_PLLM_Pos) | (336u << RCC_PLLCFGR_PLLN_Pos) |
                       (1u << RCC_PLLCFGR_PLLP_Pos) | (7u << RCC_PLLCFGR_PLLQ_Pos);
        RCC->CR |= RCC_CR_PLLON;
        while (!(RCC->CR & RCC_CR_PLLRDY)) {}
        FLASH->ACR = FLASH_ACR_LATENCY_2WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
        RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2 | RCC_CFGR_HPRE)) | RCC_CFGR_PPRE1_DIV2;
        RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
        s_hclk = 84000000u;
    } else {
        RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {}
        RCC->CFGR &= ~(RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
        RCC->CR &= ~RCC_CR_PLLON;
        FLASH->ACR = FLASH_ACR_LATENCY_0WS | FLASH_ACR_ICEN | FLASH_ACR_DCEN;
        s_hclk = 16000000u;
    }
    systick_setup();
    uart_setup();
}

/* -------------------------------- time --------------------------------- */
uint32_t hal_ms(void) { return s_ms; }

void hal_delay_ms(uint32_t ms)
{
    uint32_t t0 = s_ms;
    while (s_ms - t0 < ms) { kick(); __WFI(); }
}

/* Stop mode in chunks of <= 15 s (shorter than the watchdog). The RTC
 * measures the time slept, because SysTick stops in Stop mode.
 * 以每段 ≤ 15 s 的方式进入停止模式（短于看门狗时间）。停止模式下 SysTick 停止，所以用 RTC 计量睡眠时间。 */
void hal_sleep_ms(uint32_t ms)
{
    while (ms > 0) {
        if (hal_ringing() || hal_setup_button()) return;
        uint32_t chunk = ms > 15000u ? 15000u : ms;
        if (chunk < 5u) { hal_delay_ms(chunk); return; }
        uint32_t t0 = rtc_time256();
        kick();
        rtc_wakeup(chunk * 2048u / 1000u, 1);
        SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
        PWR->CR = (PWR->CR & ~PWR_CR_PDDS) | PWR_CR_LPDS | PWR_CR_FPDS;
        SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
        __DSB();
        __WFI();
        SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
        SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;     /* clock is HSI again after Stop / 退出停止模式后时钟仍为 HSI */
        rtc_wakeup_off();
        kick();
        uint32_t slept = (rtc_time256() - t0) * 1000u / 256u;
        s_ms += slept;
        if (slept + 20u < chunk) return;              /* woken early by ring / key / 被振铃或按键提前唤醒 */
        ms -= chunk;
    }
}

void hal_standby(uint32_t wake_after_s)
{
    hal_audio_stop();
    hal_hook(0);
    hal_setup_mode(0);
    hal_cam_off();
    kick();
    if (wake_after_s == 0 && !(RTC->CR & RTC_CR_WUTE)) wake_after_s = LG_BATT_CHECK_S;   /* timer lost: restart it / 定时器丢失：重新启动 */
    int pa0_high = in(GPIOA, 0);
    if (pa0_high && (wake_after_s == 0 || wake_after_s > 5u)) wake_after_s = 5u;
    if (wake_after_s) rtc_wakeup(wake_after_s > 65535u ? 65535u : wake_after_s, 0);
    /* WKUP pin: only when it is low now, otherwise the wake-up is lost
     * (RM0090: a pin already high sets WUF at once). / WKUP 引脚：只在它当前为低时使能，否则会丢失唤醒。 */
    if (!pa0_high) PWR->CSR |= PWR_CSR_EWUP; else PWR->CSR &= ~PWR_CSR_EWUP;
    RTC->ISR &= ~RTC_ISR_WUTF;
    EXTI->PR = 1u << 22;
    PWR->CR |= PWR_CR_CWUF;
    PWR->CR |= PWR_CR_PDDS;
    SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;
    __DSB();
    for (;;) __WFI();
}

/* ------------------------------- inputs -------------------------------- */
int hal_pir(void)          { return in(GPIOC, 2); }
int hal_setup_button(void) { return in(GPIOC, 4); }
int hal_armed(void)        { return in(GPIOE, 2); }
int hal_ringing(void)      { return in(GPIOC, 3); }
void hal_led(int on)       { out(GPIOC, 13, on); }

uint32_t hal_battery_mv(void) { measure_vdda(); return adc2_mv(15u) * VBAT_DIVIDER; }

/* --------------------------- telephone line ---------------------------- */
int hal_line_idle(void)
{
    out(GPIOD, 11, 1);             /* K2 connects the sense optocoupler / K2 接通检测光耦 */
    hal_delay_ms(60);              /* relay operate time + opto / 继电器吸合时间 + 光耦 */
    int idle = !in(GPIOC, 0);      /* opto on = line voltage high = nobody using it / 光耦导通 = 线路电压高 = 无人使用 */
    out(GPIOD, 11, 0);
    hal_delay_ms(15);
    return idle;
}

void  hal_hook(int offhook) { out(GPIOD, 10, offhook); }
float hal_loop_current(void) { return (float)adc2_mv(3u); }

void hal_setup_mode(int on)
{
    if (on) { out(GPIOD, 13, 1); hal_delay_ms(50); out(GPIOD, 12, 1); }   /* boost on, then K3 / 先开升压，再吸合 K3 */
    else    { out(GPIOD, 12, 0); hal_delay_ms(20); out(GPIOD, 13, 0); }
}

uint32_t hal_local_loop_mv(void) { return adc2_mv(11u); }

/* -------------------------------- audio -------------------------------- */
#define RB 1024u
static volatile int16_t  s_rb[RB];
static volatile uint32_t s_wr, s_rd;
static player_t *volatile s_pl;

/* 8 kHz: read the last conversion, start the next, output one DAC sample.
 * 8 kHz：读取上次转换结果，启动下一次转换，输出一个 DAC 样本。 */
void TIM6_DAC_IRQHandler(void)
{
    TIM6->SR = 0;
    int16_t x = (int16_t)((int32_t)ADC1->DR - 2048);
    ADC1->CR2 |= ADC_CR2_SWSTART;
    s_rb[s_wr % RB] = x;
    s_wr++;
    int32_t y = 2048;
    if (s_pl) y += player_next(s_pl);
    if (y < 0) y = 0;
    if (y > 4095) y = 4095;
    DAC->DHR12R2 = (uint32_t)y;
}

void hal_audio_start(player_t *p)
{
    measure_vdda();
    s_audio_on = 1;
    lg_periph_power(PERIPH_AUDIO, 1);               /* op-amp on the PERIPH rail / 运放在 PERIPH 电源上 */
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN | RCC_APB1ENR_DACEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    ADC123_COMMON->CCR &= ~ADC_CCR_ADCPRE;          /* PCLK2 / 2 = 8 MHz */
    ADC1->CR1 = 0;
    ADC1->SMPR2 = (ADC1->SMPR2 & ~(7u << 3)) | (4u << 3);   /* ch1: 84 cycles / 通道 1：84 周期 */
    ADC1->SQR1 = 0; ADC1->SQR3 = 1u;
    ADC1->CR2 = ADC_CR2_ADON;
    DAC->CR |= DAC_CR_EN2;                          /* buffer on: load >= 5 k (DS9405) / 缓冲开：负载 ≥ 5 k */
    DAC->DHR12R2 = 2048u;
    s_wr = s_rd = 0;
    s_pl = p;
    TIM6->PSC = 0;
    TIM6->ARR = s_hclk / LG_FS_HZ - 1u;             /* APB1 not divided at 16 MHz / 16 MHz 时 APB1 不分频 */
    TIM6->DIER = TIM_DIER_UIE;
    NVIC_SetPriority(TIM6_DAC_IRQn, 1);
    NVIC_EnableIRQ(TIM6_DAC_IRQn);
    ADC1->CR2 |= ADC_CR2_SWSTART;
    TIM6->CR1 = TIM_CR1_CEN;
}

void hal_audio_stop(void)
{
    if (!s_audio_on) return;
    TIM6->CR1 = 0;
    NVIC_DisableIRQ(TIM6_DAC_IRQn);
    s_pl = 0;
    DAC->CR &= ~DAC_CR_EN2;
    ADC1->CR2 = 0;
    s_audio_on = 0;
    lg_periph_power(PERIPH_AUDIO, 0);
}

int hal_audio_read(int16_t *buf, int n)
{
    if (!s_audio_on) { hal_delay_ms((uint32_t)n / 8u); for (int i = 0; i < n; i++) buf[i] = 0; return n; }
    while (s_wr - s_rd < (uint32_t)n) { kick(); __WFI(); }
    if (s_wr - s_rd > RB) s_rd = s_wr - (uint32_t)n;  /* we were too slow: drop old samples / 处理太慢：丢弃旧样本 */
    for (int i = 0; i < n; i++) buf[i] = s_rb[(s_rd + (uint32_t)i) % RB];
    s_rd += (uint32_t)n;
    return n;
}

/* ------------------------------- camera -------------------------------- */
/* Analog camera, composite video on PA6 (ADC12_IN6). ADC1 runs continuously
 * at 1.615 MS/s and DMA2 stream 0 channel 0 (RM0090 Table 44) writes the
 * samples round and round into s_vbuf. The CPU watches the samples as they
 * arrive; when a field starts it lets the DMA fill one more buffer length,
 * then stops it and decodes (core/cvbs.c).
 * 模拟摄像头，复合视频接 PA6（ADC12_IN6）。ADC1 以 1.615 MS/s 连续转换，DMA2 数据流 0
 * 通道 0（RM0090 表 44）把采样循环写入 s_vbuf。CPU 边接收边检查；发现一场开始后，让 DMA
 * 再写满一个缓冲区长度，然后停止并解码（core/cvbs.c）。 */
static uint16_t s_vbuf[LG_CVBS_BUF];
static vis_frame_t s_probe;
#define VMARGIN 64u                                    /* samples kept free for the stop delay / 为停止延迟预留的采样数 */

static void video_stop(void)
{
    ADC1->CR2 = 0;
    DMA2_Stream0->CR = 0;
    while (DMA2_Stream0->CR & DMA_SxCR_EN) {}
    ADC123_COMMON->CCR &= ~ADC_CCR_ADCPRE;             /* back to PCLK2 / 2 for the 16 MHz audio and sense ADC / 恢复 PCLK2/2，供 16 MHz 下的音频和检测 ADC 使用 */
}

static void video_start(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    video_stop();
    DMA2->LIFCR = 0x3Du;                               /* clear stream 0 flags / 清除数据流 0 标志 */
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)s_vbuf;
    DMA2_Stream0->NDTR = LG_CVBS_BUF;
    /* channel 0, high priority, 16-bit -> 16-bit, memory increment, circular
     * 通道 0，高优先级，16 位 → 16 位，存储器地址递增，循环模式 */
    DMA2_Stream0->CR = DMA_SxCR_PL_1 | DMA_SxCR_MSIZE_0 | DMA_SxCR_PSIZE_0 | DMA_SxCR_MINC | DMA_SxCR_CIRC;
    DMA2_Stream0->CR |= DMA_SxCR_EN;
    /* PCLK2 84 MHz / 4 = 21 MHz (max 36 MHz, DS9405 Table 75); 10-bit; channel 6
     * sampled for 3 cycles; continuous; DMA requests keep coming (DDS).
     * PCLK2 84 MHz / 4 = 21 MHz（最大 36 MHz，DS9405 表 75）；10 位；通道 6 采样 3 个周期；
     * 连续转换；持续发出 DMA 请求（DDS）。 */
    ADC123_COMMON->CCR = (ADC123_COMMON->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0;
    ADC1->CR1 = ADC_CR1_RES_0;
    ADC1->SMPR2 &= ~ADC_SMPR2_SMP6;
    ADC1->SQR1 = 0;
    ADC1->SQR3 = 6u;
    ADC1->CR2 = ADC_CR2_ADON | ADC_CR2_CONT | ADC_CR2_DMA | ADC_CR2_DDS;
    lg_delay_us(5);                                    /* tSTAB max 3 us / 最大 3 us */
    ADC1->CR2 |= ADC_CR2_SWSTART;
}

/* Capture and decode one field. Needs the 84 MHz clock (hal_clock_fast).
 * 采集并解码一场。需要 84 MHz 时钟（hal_clock_fast）。 */
static cvbs_err_t video_field(vis_frame_t *out, cvbs_info_t *inf)
{
    cvbs_hunt_t h;
    cvbs_hunt_init(&h, LG_CVBS_FS_HZ);
    video_start();
    uint32_t total = 0, last = 0, rd = 0, ri = 0, from = 0;
    int found = 0;
    uint32_t t0 = s_ms;
    for (;;) {
        uint32_t w = LG_CVBS_BUF - DMA2_Stream0->NDTR;  /* next write index / 下一个写入位置 */
        if (w >= LG_CVBS_BUF) w = 0;
        total += (w + LG_CVBS_BUF - last) % LG_CVBS_BUF;
        last = w;
        if (!found) {
            if (total - rd > LG_CVBS_BUF - 1000u) {    /* fell behind: skip ahead / 跟不上：跳过 */
                rd = total - 1000u; ri = rd % LG_CVBS_BUF;
            }
            while (rd < total) {
                uint16_t v = s_vbuf[ri];
                rd++; if (++ri == LG_CVBS_BUF) ri = 0;
                if (cvbs_hunt_feed(&h, v)) { found = 1; from = h.found_at - 32u; break; }
            }
        } else if (total >= from + LG_CVBS_BUF - VMARGIN) {
            video_stop();
            break;
        }
        if (s_ms - t0 > 120u) {                        /* a field takes 20 ms; 120 ms = nothing usable / 一场 20 ms；120 ms 仍无结果 = 不可用 */
            video_stop();
            inf->err = cvbs_hunt_signal(&h) ? CVBS_NO_VSYNC : CVBS_NO_SIGNAL;
            return inf->err;
        }
    }
    return cvbs_decode(s_vbuf, LG_CVBS_BUF, from % LG_CVBS_BUF, LG_CVBS_BUF - VMARGIN,
                       LG_CVBS_FS_HZ, out, inf);
}

static void say_info(const cvbs_info_t *inf)
{
    char b[12]; int i;
    hal_puts("camera: ");
    hal_puts(inf->err == CVBS_OK ? (inf->std == CVBS_PAL ? "PAL" : "NTSC") : cvbs_err_name(inf->err));
    hal_puts(", sync amplitude ");
    uint32_t v = (uint32_t)(inf->sync_amp > 0 ? inf->sync_amp : 0) * s_vdda_mv / 1024u;
    i = 11; b[i] = 0;
    do { b[--i] = (char)('0' + v % 10u); v /= 10u; } while (v && i);
    hal_puts(&b[i]); hal_puts(" mV (want ~300)\r\n");
}

int hal_cam_on(void)
{
    lg_periph_power(PERIPH_CAMERA, 1);                 /* clamp bias for the video input / 视频输入钳位偏置 */
    out(GPIOB, 14, 1);                                 /* CAM_PWR_EN: Q10 -> Q9 -> 12 V boost / 12 V 升压 */
    pin(GPIOA, 6, 3, 0, 0);
    kick();
    cvbs_info_t inf;
    inf.err = CVBS_NO_SIGNAL; inf.sync_amp = 0;
    uint32_t t0 = s_ms;
    while (s_ms - t0 < LG_CAM_START_MS) {
        hal_delay_ms(100);
        kick();
        if (video_field(&s_probe, &inf) == CVBS_OK) { say_info(&inf); return 1; }
    }
    say_info(&inf);
    return 0;
}

void hal_cam_off(void)
{
    video_stop();
    out(GPIOB, 14, 0);
    lg_periph_power(PERIPH_CAMERA, 0);
}

void hal_ir_led(int on) { out(GPIOB, 13, on); }

int hal_cam_frame(vis_frame_t *out_frame)
{
    cvbs_info_t inf;
    kick();
    if (video_field(out_frame, &inf) == CVBS_OK) return 1;
    say_info(&inf);                                    /* bring-up help / 调试帮助 */
    return 0;
}

/* ------------------------------- storage ------------------------------- */
void hal_persist_load(lg_persist_t *p)
{
    uint32_t *w = (uint32_t *)p;
    for (int i = 0; i < PERSIST_WORDS; i++) w[i] = (&RTC->BKP0R)[i];
}

void hal_persist_save(const lg_persist_t *p)
{
    const uint32_t *w = (const uint32_t *)p;
    PWR->CR |= PWR_CR_DBP;
    for (int i = 0; i < PERSIST_WORDS; i++) (&RTC->BKP0R)[i] = w[i];
}

int hal_settings_load(lg_settings_t *s)
{
    return settings_scan((const uint8_t *)SETTINGS_ADDR, SETTINGS_SIZE, s, 0, 0);
}

static void flash_wait(void) { while (FLASH->SR & FLASH_SR_BSY) kick(); }

int hal_settings_save(const lg_settings_t *s)
{
    lg_settings_t old;
    uint32_t seq = 0, off = 0;
    settings_scan((const uint8_t *)SETTINGS_ADDR, SETTINGS_SIZE, &old, &seq, &off);
    uint8_t rec[SETTINGS_REC_SIZE];
    settings_encode(s, seq + 1u, rec);

    FLASH->KEYR = 0x45670123u;                       /* unlock keys (RM0090) / 解锁密钥 */
    FLASH->KEYR = 0xCDEF89ABu;
    flash_wait();
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_OPERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | FLASH_SR_PGPERR | FLASH_SR_PGSERR;
    if (off + SETTINGS_REC_SIZE > SETTINGS_SIZE) {    /* full: erase sector 11 (1-2 s) / 写满：擦除扇区 11 */
        FLASH->CR = FLASH_CR_SER | (SETTINGS_SECTOR << FLASH_CR_SNB_Pos) | FLASH_CR_PSIZE_1;
        FLASH->CR |= FLASH_CR_STRT;
        flash_wait();
        off = 0;
    }
    FLASH->CR = FLASH_CR_PG | FLASH_CR_PSIZE_1;       /* 32-bit writes (VDD 2.7..3.6 V) / 32 位写入 */
    volatile uint32_t *dst = (volatile uint32_t *)(SETTINGS_ADDR + off);
    for (uint32_t i = 0; i < SETTINGS_REC_SIZE / 4u; i++) {
        dst[i] = (uint32_t)rec[4 * i] | (uint32_t)rec[4 * i + 1] << 8 | (uint32_t)rec[4 * i + 2] << 16 | (uint32_t)rec[4 * i + 3] << 24;
        flash_wait();
    }
    FLASH->CR = FLASH_CR_LOCK;
    lg_settings_t chk;
    return settings_decode((const uint8_t *)(SETTINGS_ADDR + off), &chk, 0);
}
