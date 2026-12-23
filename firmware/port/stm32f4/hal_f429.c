/*
 * hal_f429.c -- hal.h for the STM32F429 board, built on ST's STM32F4 HAL
 * library (firmware/third_party/stm32f4xx_hal_driver, v1.8.6). The HAL
 * sources are in the project, so it still builds offline.
 * hal_f429.c —— STM32F429 电路板的 hal.h 实现，基于 ST 的 STM32F4 HAL 库
 * （firmware/third_party/stm32f4xx_hal_driver，v1.8.6）。HAL 源码就在项目中，因此仍可离线编译。
 *
 * Every peripheral goes through HAL_* calls and __HAL_* macros, with these
 * exceptions:
 *  - the FPU switch in SystemInit() and the DWT cycle counter for
 *    lg_delay_us() (CMSIS core; the HAL has no function for them);
 *  - switching the VREFINT path off again, and the inside of the 8 kHz
 *    audio interrupt (ST's LL ADC / LL DAC inline functions, which ship
 *    with the HAL; see TIM6_DAC_IRQHandler for why).
 * 所有外设都通过 HAL_* 函数和 __HAL_* 宏访问，例外如下：
 *  - SystemInit() 中打开 FPU、lg_delay_us() 用的 DWT 周期计数器（CMSIS 内核；HAL 没有对应的函数）；
 *  - 重新关闭 VREFINT 通路，以及 8 kHz 音频中断的内部（用随 HAL 一起提供的 ST LL ADC / LL DAC
 *    内联函数；原因见 TIM6_DAC_IRQHandler）。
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
#include "stm32f4xx_hal.h"
#include "stm32f4xx_ll_dac.h"
#include "hal.h"
#include "board.h"
#include "lg_config.h"
#include "cvbs.h"

/* CMSIS system variables the HAL reads (normally in ST's
 * system_stm32f4xx.c). The CPU starts on HSI, 16 MHz.
 * HAL 会读取的 CMSIS 系统变量（通常在 ST 的 system_stm32f4xx.c 中）。CPU 从 HSI 16 MHz 启动。 */
uint32_t SystemCoreClock = 16000000u;
const uint8_t AHBPrescTable[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9 };
const uint8_t APBPrescTable[8]  = { 0, 0, 0, 0, 1, 2, 3, 4 };

static uint32_t s_wake;
static uint32_t s_vdda_mv = 3300u;
static uint32_t s_periph;               /* users of the PERIPH rail (bit mask) / PERIPH 电源的使用者（位掩码） */

#define PERIPH_AUDIO  1
#define PERIPH_CAMERA 2

static RTC_HandleTypeDef  s_rtc  = { .Instance = RTC };
static IWDG_HandleTypeDef s_iwdg = { .Instance = IWDG };
static UART_HandleTypeDef s_uart;
static ADC_HandleTypeDef  s_adc1;       /* audio in, VREFINT, video / 音频输入、VREFINT、视频 */
static ADC_HandleTypeDef  s_adc2;       /* battery, loop current, local loop / 电池、环路电流、本地环路 */
static DMA_HandleTypeDef  s_dma_video;
static DAC_HandleTypeDef  s_dac;
static TIM_HandleTypeDef  s_tim6;

void SystemInit(void)
{
    SCB->CPACR |= (3uL << 20) | (3uL << 22);   /* FPU on (CMSIS core; no HAL function) / 打开 FPU（CMSIS 内核；HAL 无此函数） */
}

void SysTick_Handler(void) { HAL_IncTick(); }

static void kick(void) { HAL_IWDG_Refresh(&s_iwdg); }

void lg_delay_us(uint32_t us)
{
    uint32_t t0 = DWT->CYCCNT, n = us * (SystemCoreClock / 1000000u);
    while (DWT->CYCCNT - t0 < n) {}
}

/* ------------------------------- GPIO ---------------------------------- */
static void pin(GPIO_TypeDef *g, uint32_t pins, uint32_t mode, uint32_t af)
{
    GPIO_InitTypeDef c = { 0 };
    c.Pin = pins;
    c.Mode = mode;
    c.Pull = GPIO_NOPULL;                   /* all pulls are on the board / 上下拉电阻都在板上 */
    c.Speed = GPIO_SPEED_FREQ_LOW;
    c.Alternate = af;
    HAL_GPIO_Init(g, &c);
}
static void out(GPIO_TypeDef *g, uint16_t p, int v) { HAL_GPIO_WritePin(g, p, v ? GPIO_PIN_SET : GPIO_PIN_RESET); }
static int  in(GPIO_TypeDef *g, uint16_t p) { return HAL_GPIO_ReadPin(g, p) == GPIO_PIN_SET; }

static void gpio_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    /* Safe levels first, then outputs. Board pull resistors keep the same
     * levels in Standby, when these pins float.
     * 先设安全电平，再设为输出。待机时这些引脚悬空，板上的上下拉电阻保持同样的电平。 */
    out(GPIOB, GPIO_PIN_12, 1); out(GPIOB, GPIO_PIN_13, 0); out(GPIOB, GPIO_PIN_14, 0);
    out(GPIOC, GPIO_PIN_13, 0);
    out(GPIOD, GPIO_PIN_10, 0); out(GPIOD, GPIO_PIN_11, 0); out(GPIOD, GPIO_PIN_12, 0); out(GPIOD, GPIO_PIN_13, 0);
    pin(GPIOB, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14, GPIO_MODE_OUTPUT_PP, 0);
    pin(GPIOC, GPIO_PIN_13, GPIO_MODE_OUTPUT_PP, 0);
    pin(GPIOD, GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13, GPIO_MODE_OUTPUT_PP, 0);
    pin(GPIOA, GPIO_PIN_0, GPIO_MODE_INPUT, 0);       /* WKUP, external 100 k pull-down / 外部 100 k 下拉 */
    pin(GPIOC, GPIO_PIN_0, GPIO_MODE_INPUT, 0);       /* LINE_IDLE#, external 220 k pull-up (R42) / 外部 220 k 上拉 */
    pin(GPIOC, GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4, GPIO_MODE_INPUT, 0);
    pin(GPIOE, GPIO_PIN_2, GPIO_MODE_INPUT, 0);
    pin(GPIOA, GPIO_PIN_1 | GPIO_PIN_3 | GPIO_PIN_5, GPIO_MODE_ANALOG, 0);
    pin(GPIOA, GPIO_PIN_6, GPIO_MODE_ANALOG, 0);      /* VIDEO_IN, ADC12_IN6 / 视频输入 */
    pin(GPIOC, GPIO_PIN_1 | GPIO_PIN_5, GPIO_MODE_ANALOG, 0);
    pin(GPIOA, GPIO_PIN_9, GPIO_MODE_AF_PP, GPIO_AF7_USART1);   /* USART1_TX */
}

void lg_periph_power(int user_bit, int on)
{
    if (on) s_periph |= (uint32_t)user_bit; else s_periph &= ~(uint32_t)user_bit;
    out(GPIOB, GPIO_PIN_12, s_periph == 0);           /* PMOS: low = on / P 沟道 MOS：低 = 开 */
}

/* ------------------------------- UART ---------------------------------- */
/* HAL_UART_Init computes the baud rate from the present PCLK2, so it is
 * called again after every clock change.
 * HAL_UART_Init 按当前 PCLK2 计算波特率，所以每次改变时钟后都要重新调用。 */
static void uart_setup(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    s_uart.Instance = USART1;
    s_uart.Init.BaudRate = 115200u;
    s_uart.Init.WordLength = UART_WORDLENGTH_8B;
    s_uart.Init.StopBits = UART_STOPBITS_1;
    s_uart.Init.Parity = UART_PARITY_NONE;
    s_uart.Init.Mode = UART_MODE_TX;
    s_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    s_uart.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&s_uart);
}

void hal_puts(const char *s)
{
    uint16_t n = 0;
    while (s[n] && n < 0xFFFFu) n++;
    if (n) HAL_UART_Transmit(&s_uart, (const uint8_t *)s, n, 10u + n);   /* ~0.09 ms per byte / 每字节约 0.09 ms */
}

/* -------------------------------- RTC ---------------------------------- */
static void rtc_init(void)
{
    HAL_PWR_EnableBkUpAccess();
    s_rtc.Instance = RTC;
    s_rtc.Init.HourFormat = RTC_HOURFORMAT_24;
    s_rtc.Init.AsynchPrediv = 127u;
    s_rtc.Init.SynchPrediv = 255u;                    /* 32768 / 128 / 256 = 1 Hz */
    s_rtc.Init.OutPut = RTC_OUTPUT_DISABLE;
    s_rtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
    s_rtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
    int first = __HAL_RCC_GET_RTC_SOURCE() == 0u;     /* no RTC clock chosen yet = backup domain is new / 尚未选择 RTC 时钟 = 备份域是新的 */
    if (first) {
        /* First power-up: start the 32.768 kHz crystal; fall back to the
         * internal LSI (~32 kHz, less accurate) if there is none
         * (LSE_STARTUP_TIMEOUT = 3 s in stm32f4xx_hal_conf.h).
         * 首次上电：启动 32.768 kHz 晶振；没有晶振时退回内部 LSI（约 32 kHz，精度较低）
         * （stm32f4xx_hal_conf.h 中 LSE_STARTUP_TIMEOUT = 3 s）。 */
        RCC_OscInitTypeDef o = { 0 };
        RCC_PeriphCLKInitTypeDef pc = { 0 };
        o.OscillatorType = RCC_OSCILLATORTYPE_LSE;
        o.LSEState = RCC_LSE_ON;
        o.PLL.PLLState = RCC_PLL_NONE;
        pc.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
        if (HAL_RCC_OscConfig(&o) != HAL_OK) {
            o.LSEState = RCC_LSE_OFF;
            HAL_RCC_OscConfig(&o);
            o.OscillatorType = RCC_OSCILLATORTYPE_LSI;
            o.LSIState = RCC_LSI_ON;
            HAL_RCC_OscConfig(&o);
            pc.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;
            s_rtc.Init.SynchPrediv = 249u;            /* 32000 / 128 / 250 = 1 Hz */
            hal_puts("RTC: no 32.768 kHz crystal, using LSI\r\n");
        }
        pc.PeriphClockSelection = RCC_PERIPHCLK_RTC;
        HAL_RCCEx_PeriphCLKConfig(&pc);
        __HAL_RCC_RTC_ENABLE();
    }
    /* HAL_RTC_Init leaves a calendar that already runs (INITS set) alone,
     * so the time survives every wake-up from Standby.
     * HAL_RTC_Init 不会改动已在运行的日历（INITS 置位），所以每次从待机唤醒后时间都保持不变。 */
    HAL_RTC_Init(&s_rtc);
    if (first) {
        RTC_TimeTypeDef t = { 0 };
        RTC_DateTypeDef d = { 0 };
        t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
        t.StoreOperation = RTC_STOREOPERATION_RESET;
        d.Year = 26u; d.Month = RTC_MONTH_JANUARY; d.Date = 1u;
        d.WeekDay = RTC_WEEKDAY_THURSDAY;             /* 2026-01-01 */
        HAL_RTC_SetTime(&s_rtc, &t, RTC_FORMAT_BIN);
        HAL_RTC_SetDate(&s_rtc, &d, RTC_FORMAT_BIN);
    }
    /* After Standby the calendar shadow registers must re-synchronise.
     * 待机唤醒后日历影子寄存器必须重新同步。 */
    __HAL_RTC_WRITEPROTECTION_DISABLE(&s_rtc);
    HAL_RTC_WaitForSynchro(&s_rtc);
    __HAL_RTC_WRITEPROTECTION_ENABLE(&s_rtc);
}

/* Seconds since 2000-01-01 and 1/256 s fraction. HAL_RTC_GetTime must be
 * followed by HAL_RTC_GetDate (it unlocks the shadow registers).
 * 自 2000-01-01 起的秒数及 1/256 秒的小数部分。HAL_RTC_GetTime 之后必须调用
 * HAL_RTC_GetDate（它会解锁影子寄存器）。 */
static uint32_t rtc_read(uint32_t *frac256)
{
    RTC_TimeTypeDef t;
    RTC_DateTypeDef d;
    HAL_RTC_GetTime(&s_rtc, &t, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&s_rtc, &d, RTC_FORMAT_BIN);
    uint32_t y = d.Year, m = d.Month, dd = d.Date;
    static const uint16_t before[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    uint32_t days = y * 365u + (y + 3u) / 4u + before[(m - 1u) % 12u] + dd - 1u;
    if (m > 2u && (y % 4u) == 0u) days++;
    uint32_t s = days * 86400u + t.Hours * 3600u + t.Minutes * 60u + t.Seconds;
    if (frac256) *frac256 = (t.SecondFraction - t.SubSeconds) * 256u / (t.SecondFraction + 1u);
    return s;
}

uint32_t hal_now_s(void) { return rtc_read(0); }

static uint32_t rtc_time256(void) { uint32_t f; uint32_t s = rtc_read(&f); return s * 256u + f; }

/* Program the RTC wake-up timer. hz2048 = 1: units of 1/2048 s
 * (RTCCLK / 16, max 32 s); else units of 1 s (ck_spre). The HAL also sets
 * up EXTI line 22 (RTC wake-up).
 * 设置 RTC 唤醒定时器。hz2048 = 1：单位 1/2048 s（RTCCLK / 16，最长 32 s）；否则单位 1 s（ck_spre）。
 * HAL 同时配置 EXTI 线 22（RTC 唤醒）。 */
static void rtc_wakeup(uint32_t count, int hz2048)
{
    __HAL_RTC_WAKEUPTIMER_EXTI_CLEAR_FLAG();
    HAL_RTCEx_SetWakeUpTimer_IT(&s_rtc, count ? count - 1u : 0u,
                                hz2048 ? RTC_WAKEUPCLOCK_RTCCLK_DIV16 : RTC_WAKEUPCLOCK_CK_SPRE_16BITS);
    __HAL_RTC_WAKEUPTIMER_EXTI_CLEAR_FLAG();
}

static void rtc_wakeup_off(void)
{
    HAL_RTCEx_DeactivateWakeUpTimer(&s_rtc);
    __HAL_RTC_WAKEUPTIMER_CLEAR_FLAG(&s_rtc, RTC_FLAG_WUTF);
    __HAL_RTC_WAKEUPTIMER_EXTI_CLEAR_FLAG();
}

void RTC_WKUP_IRQHandler(void) { HAL_RTCEx_WakeUpTimerIRQHandler(&s_rtc); }
void EXTI3_IRQHandler(void)    { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3); }
void EXTI4_IRQHandler(void)    { HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4); }

/* -------------------------------- ADC ---------------------------------- */
/* All ADC set-ups use PCLK2 / 4: 4 MHz at 16 MHz, 21 MHz at 84 MHz (max
 * 36 MHz, DS9405 Table 75). The prescaler is shared by the three ADCs, so
 * one value for all means ADC2 reads can never upset ADC1 audio or video.
 * 所有 ADC 设置都用 PCLK2 / 4：16 MHz 时为 4 MHz，84 MHz 时为 21 MHz（最大 36 MHz，DS9405 表 75）。
 * 三个 ADC 共用这个分频器，所以统一取值后，ADC2 读数绝不会干扰 ADC1 的音频或视频。 */
static void adc_setup(ADC_HandleTypeDef *h, ADC_TypeDef *inst, uint32_t resolution, int continuous)
{
    h->Instance = inst;
    h->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    h->Init.Resolution = resolution;
    h->Init.ScanConvMode = DISABLE;
    h->Init.ContinuousConvMode = continuous ? ENABLE : DISABLE;
    h->Init.DiscontinuousConvMode = DISABLE;
    h->Init.NbrOfDiscConversion = 0;
    h->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    h->Init.ExternalTrigConv = ADC_SOFTWARE_START;
    h->Init.DataAlign = ADC_DATAALIGN_RIGHT;
    h->Init.NbrOfConversion = 1;
    h->Init.DMAContinuousRequests = continuous ? ENABLE : DISABLE;   /* video: DMA requests keep coming (DDS) / 视频：持续发出 DMA 请求 */
    h->Init.EOCSelection = continuous ? ADC_EOC_SEQ_CONV : ADC_EOC_SINGLE_CONV;
    HAL_ADC_Init(h);
}

static void adc_channel(ADC_HandleTypeDef *h, uint32_t ch, uint32_t sample_time)
{
    ADC_ChannelConfTypeDef c = { 0 };
    c.Channel = ch;
    c.Rank = 1;
    c.SamplingTime = sample_time;
    HAL_ADC_ConfigChannel(h, &c);
}

/* Mean of 8 conversions, sampled 480 cycles each; the ADC is off afterwards.
 * 8 次转换的平均值，每次采样 480 个周期；之后关闭 ADC。 */
static uint16_t adc_read(ADC_HandleTypeDef *h, uint32_t ch)
{
    adc_channel(h, ch, ADC_SAMPLETIME_480CYCLES);
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) {
        HAL_ADC_Start(h);
        HAL_ADC_PollForConversion(h, 5u);
        sum += HAL_ADC_GetValue(h);
    }
    HAL_ADC_Stop(h);
    return (uint16_t)(sum / 8u);
}

static uint32_t adc2_mv(uint32_t ch)
{
    __HAL_RCC_ADC2_CLK_ENABLE();
    adc_setup(&s_adc2, ADC2, ADC_RESOLUTION_12B, 0);
    return adc_read(&s_adc2, ch) * s_vdda_mv / 4095u;
}

/* VDDA from the internal reference and its factory value (DS9405:
 * VREFINT_CAL at 0x1FFF7A2A, measured at VDDA = 3.3 V). Needs ADC1 free.
 * HAL_ADC_ConfigChannel switches the VREFINT path on by itself.
 * 用内部参考电压及其出厂校准值计算 VDDA（DS9405：VREFINT_CAL 位于 0x1FFF7A2A，在 VDDA = 3.3 V 下测得）。
 * 需要 ADC1 空闲。HAL_ADC_ConfigChannel 会自动打开 VREFINT 通路。 */
static int s_audio_on, s_video_on;
static void measure_vdda(void)
{
    if (s_audio_on || s_video_on) return;
    __HAL_RCC_ADC1_CLK_ENABLE();
    adc_setup(&s_adc1, ADC1, ADC_RESOLUTION_12B, 0);
    uint32_t raw = adc_read(&s_adc1, ADC_CHANNEL_VREFINT);
    LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), LL_ADC_PATH_INTERNAL_NONE);   /* no HAL function / HAL 无此函数 */
    uint32_t cal = *VREFINT_CAL_ADDR;
    if (raw > 1000u && cal > 1000u) s_vdda_mv = __LL_ADC_CALC_VREFANALOG_VOLTAGE(raw, LL_ADC_RESOLUTION_12B);
}

/* ------------------------------- start --------------------------------- */
uint32_t hal_wake_reason(void) { return s_wake; }

static void iwdg_start(void)
{
    s_iwdg.Instance = IWDG;
    s_iwdg.Init.Prescaler = IWDG_PRESCALER_256;
    s_iwdg.Init.Reload = 4095u;        /* 4096 * 256 / 32 kHz = ~32 s (LSI 17..47 kHz: 22..60 s) */
    HAL_IWDG_Init(&s_iwdg);            /* starts LSI and the watchdog, then reloads / 启动 LSI 和看门狗，然后重装 */
}

void hal_init(void)
{
    HAL_Init();                        /* flash caches, NVIC grouping, 1 ms SysTick on 16 MHz HSI / 闪存缓存、NVIC 分组、16 MHz HSI 上的 1 ms SysTick */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;   /* DWT cycle counter for lg_delay_us / lg_delay_us 用的 DWT 周期计数器 */
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    /* Why did we start? (RM0090 PWR_CSR, RCC_CSR) / 为什么启动？ */
    uint32_t w = 0;
    int iwdg = __HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) != 0u;
    int sb = __HAL_PWR_GET_FLAG(PWR_FLAG_SB) != 0u;
    int rtcw = __HAL_RTC_WAKEUPTIMER_GET_FLAG(&s_rtc, RTC_FLAG_WUTF) != 0u;
    if (iwdg) w |= WAKE_WATCHDOG;
    if (sb) { if (rtcw) w |= WAKE_RTC; else if (!iwdg) w |= WAKE_PIN; }
    else if (!iwdg) w |= WAKE_POWER_ON;
    __HAL_RCC_CLEAR_RESET_FLAGS();
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    __HAL_RTC_WAKEUPTIMER_CLEAR_FLAG(&s_rtc, RTC_FLAG_WUTF);   /* bits 13:8 of RTC_ISR are not write-protected / RTC_ISR 的 13:8 位不受写保护 */

    /* Voltage scale 3 (enough up to 120 MHz) saves power. / 电压等级 3（最高 120 MHz）以省电。 */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

    gpio_init();
    if (in(GPIOA, GPIO_PIN_0)) w |= WAKE_PIN;         /* PIR / key still high / PIR 或按键仍为高 */
    s_wake = w;
    iwdg_start();                                     /* a watchdog reset stops the watchdog: restart it / 看门狗复位后看门狗停止：重新启动 */
    if (w == WAKE_WATCHDOG) return;                   /* nothing to do: main() goes back to Standby at once / 无事可做：main() 立即回到待机 */
    uart_setup();
    __HAL_DBGMCU_FREEZE_IWDG();                       /* watchdog pauses at a breakpoint / 断点时看门狗暂停 */
#ifdef LG_DEBUG_LOWPOWER
    /* Keep the debugger alive in Stop/Standby (costs current). / 在停止/待机模式保持调试器连接（会增加电流）。 */
    HAL_DBGMCU_EnableDBGSleepMode();
    HAL_DBGMCU_EnableDBGStopMode();
    HAL_DBGMCU_EnableDBGStandbyMode();
#endif
    rtc_init();

    /* EXTI 3 (ring, PC3) and 4 (SETUP key, PC4) end a Stop-mode sleep.
     * EXTI 3（振铃，PC3）和 4（设置键，PC4）可结束停止模式休眠。 */
    pin(GPIOC, GPIO_PIN_3 | GPIO_PIN_4, GPIO_MODE_IT_RISING, 0);
    __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_3 | GPIO_PIN_4);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);
    HAL_NVIC_EnableIRQ(RTC_WKUP_IRQn);
    measure_vdda();
}

/* ------------------------------- clocks -------------------------------- */
void hal_clock_fast(int on)
{
    RCC_OscInitTypeDef o = { 0 };
    RCC_ClkInitTypeDef c = { 0 };
    o.OscillatorType = RCC_OSCILLATORTYPE_NONE;       /* HSI stays as it is / HSI 保持不变 */
    c.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    c.AHBCLKDivider = RCC_SYSCLK_DIV1;
    c.APB2CLKDivider = RCC_HCLK_DIV1;
    if (on) {
        /* HSI 16 MHz / M 16 * N 336 / P 4 = 84 MHz. VCO input 1 MHz, VCO 336 MHz.
         * 16 MHz / 16 * 336 / 4 = 84 MHz。VCO 输入 1 MHz，VCO 336 MHz。 */
        o.PLL.PLLState = RCC_PLL_ON;
        o.PLL.PLLSource = RCC_PLLSOURCE_HSI;
        o.PLL.PLLM = 16u;
        o.PLL.PLLN = 336u;
        o.PLL.PLLP = RCC_PLLP_DIV4;
        o.PLL.PLLQ = 7u;
        HAL_RCC_OscConfig(&o);
        c.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
        c.APB1CLKDivider = RCC_HCLK_DIV2;             /* APB1 max 45 MHz / APB1 最高 45 MHz */
        HAL_RCC_ClockConfig(&c, FLASH_LATENCY_2);     /* also re-times SysTick / 同时重新设置 SysTick */
        __HAL_FLASH_PREFETCH_BUFFER_ENABLE();
    } else {
        c.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
        c.APB1CLKDivider = RCC_HCLK_DIV1;
        HAL_RCC_ClockConfig(&c, FLASH_LATENCY_0);
        __HAL_FLASH_PREFETCH_BUFFER_DISABLE();
        o.PLL.PLLState = RCC_PLL_OFF;
        HAL_RCC_OscConfig(&o);
    }
    uart_setup();
}

/* -------------------------------- time --------------------------------- */
uint32_t hal_ms(void) { return HAL_GetTick(); }

void hal_delay_ms(uint32_t ms)
{
    uint32_t t0 = HAL_GetTick();
    while (HAL_GetTick() - t0 < ms) { kick(); __WFI(); }
}

/* Stop mode in chunks of <= 15 s (shorter than the watchdog). The RTC
 * measures the time slept, because SysTick stops in Stop mode; the slept
 * time is added to the HAL tick (uwTick), so HAL_GetTick() stays right.
 * 以每段 ≤ 15 s 的方式进入停止模式（短于看门狗时间）。停止模式下 SysTick 停止，所以用 RTC
 * 计量睡眠时间，并把它加到 HAL 节拍（uwTick）上，使 HAL_GetTick() 保持正确。 */
void hal_sleep_ms(uint32_t ms)
{
    while (ms > 0) {
        if (hal_ringing() || hal_setup_button()) return;
        uint32_t chunk = ms > 15000u ? 15000u : ms;
        if (chunk < 5u) { hal_delay_ms(chunk); return; }
        uint32_t t0 = rtc_time256();
        kick();
        rtc_wakeup(chunk * 2048u / 1000u, 1);
        HAL_SuspendTick();
        HAL_PWREx_EnableFlashPowerDown();
        HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFI);
        HAL_ResumeTick();                             /* clock is HSI again after Stop / 退出停止模式后时钟仍为 HSI */
        rtc_wakeup_off();
        kick();
        uint32_t slept = (rtc_time256() - t0) * 1000u / 256u;
        uwTick += slept;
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
    if (wake_after_s == 0 && !__HAL_RTC_WAKEUPTIMER_GET_IT_SOURCE(&s_rtc, RTC_IT_WUT))
        wake_after_s = LG_BATT_CHECK_S;               /* timer lost: restart it / 定时器丢失：重新启动 */
    int pa0_high = in(GPIOA, GPIO_PIN_0);
    if (pa0_high && (wake_after_s == 0 || wake_after_s > 5u)) wake_after_s = 5u;
    if (wake_after_s) rtc_wakeup(wake_after_s > 65535u ? 65535u : wake_after_s, 0);
    /* WKUP pin: only when it is low now, otherwise the wake-up is lost
     * (RM0090: a pin already high sets WUF at once). / WKUP 引脚：只在它当前为低时使能，否则会丢失唤醒。 */
    if (!pa0_high) HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1); else HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);
    __HAL_RTC_WAKEUPTIMER_CLEAR_FLAG(&s_rtc, RTC_FLAG_WUTF);
    __HAL_RTC_WAKEUPTIMER_EXTI_CLEAR_FLAG();
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    HAL_PWR_EnterSTANDBYMode();
    for (;;) {}
}

/* ------------------------------- inputs -------------------------------- */
int hal_pir(void)          { return in(GPIOC, GPIO_PIN_2); }
int hal_setup_button(void) { return in(GPIOC, GPIO_PIN_4); }
int hal_armed(void)        { return in(GPIOE, GPIO_PIN_2); }
int hal_ringing(void)      { return in(GPIOC, GPIO_PIN_3); }
void hal_led(int on)       { out(GPIOC, GPIO_PIN_13, on); }

uint32_t hal_battery_mv(void) { measure_vdda(); return adc2_mv(ADC_CHANNEL_15) * VBAT_DIVIDER; }

/* --------------------------- telephone line ---------------------------- */
int hal_line_idle(void)
{
    out(GPIOD, GPIO_PIN_11, 1);       /* K2 connects the sense optocoupler / K2 接通检测光耦 */
    hal_delay_ms(60);                 /* relay operate time + opto / 继电器吸合时间 + 光耦 */
    int idle = !in(GPIOC, GPIO_PIN_0);   /* opto on = line voltage high = nobody using it / 光耦导通 = 线路电压高 = 无人使用 */
    out(GPIOD, GPIO_PIN_11, 0);
    hal_delay_ms(15);
    return idle;
}

void  hal_hook(int offhook) { out(GPIOD, GPIO_PIN_10, offhook); }
float hal_loop_current(void) { return (float)adc2_mv(ADC_CHANNEL_3); }

void hal_setup_mode(int on)
{
    if (on) { out(GPIOD, GPIO_PIN_13, 1); hal_delay_ms(50); out(GPIOD, GPIO_PIN_12, 1); }   /* boost on, then K3 / 先开升压，再吸合 K3 */
    else    { out(GPIOD, GPIO_PIN_12, 0); hal_delay_ms(20); out(GPIOD, GPIO_PIN_13, 0); }
}

uint32_t hal_local_loop_mv(void) { return adc2_mv(ADC_CHANNEL_11); }

/* -------------------------------- audio -------------------------------- */
#define RB 1024u
static volatile int16_t  s_rb[RB];
static volatile uint32_t s_wr, s_rd;
static player_t *volatile s_pl;

/* 8 kHz (TIM6 update): read the last conversion, start the next, output
 * one DAC sample. This runs 8000 times a second at 16 MHz, so it does not
 * go through HAL_TIM_IRQHandler / HAL_ADC_Start / HAL_DAC_SetValue (flag
 * checks, locks, state updates). It uses ST's inline helpers instead: the
 * __HAL_TIM macro and the LL ADC / LL DAC functions, each one register
 * access. HAL functions set up and stop the peripherals
 * (hal_audio_start / hal_audio_stop). The vector is shared with the DAC
 * underrun interrupt, which is never enabled (no DAC DMA).
 * 8 kHz（TIM6 更新）：读取上次转换结果，启动下一次转换，输出一个 DAC 样本。它在 16 MHz 下
 * 每秒运行 8000 次，所以不经过 HAL_TIM_IRQHandler / HAL_ADC_Start / HAL_DAC_SetValue
 * （标志检查、加锁、状态更新），而是用 ST 的内联辅助函数：__HAL_TIM 宏以及 LL ADC / LL DAC
 * 函数，每个都只是一次寄存器访问。外设的设置和停止仍由 HAL 函数完成（hal_audio_start /
 * hal_audio_stop）。该中断向量与 DAC 下溢中断共用，而下溢中断从不打开（不用 DAC DMA）。 */
void TIM6_DAC_IRQHandler(void)
{
    __HAL_TIM_CLEAR_IT(&s_tim6, TIM_IT_UPDATE);
    int16_t x = (int16_t)((int32_t)LL_ADC_REG_ReadConversionData12(ADC1) - 2048);
    LL_ADC_REG_StartConversionSWStart(ADC1);
    s_rb[s_wr % RB] = x;
    s_wr++;
    int32_t y = 2048;
    if (s_pl) y += player_next(s_pl);
    if (y < 0) y = 0;
    if (y > 4095) y = 4095;
    LL_DAC_ConvertData12RightAligned(DAC, LL_DAC_CHANNEL_2, (uint32_t)y);
}

/* Timer clock: PCLK1, doubled when APB1 is divided (RM0090 clock tree).
 * 定时器时钟：PCLK1；APB1 分频时加倍（RM0090 时钟树）。 */
static uint32_t tim_apb1_hz(void)
{
    uint32_t f = HAL_RCC_GetPCLK1Freq();
    return f == HAL_RCC_GetHCLKFreq() ? f : 2u * f;
}

void hal_audio_start(player_t *p)
{
    measure_vdda();
    s_audio_on = 1;
    lg_periph_power(PERIPH_AUDIO, 1);                 /* op-amp on the PERIPH rail / 运放在 PERIPH 电源上 */
    __HAL_RCC_TIM6_CLK_ENABLE();
    __HAL_RCC_DAC_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    adc_setup(&s_adc1, ADC1, ADC_RESOLUTION_12B, 0);
    adc_channel(&s_adc1, ADC_CHANNEL_1, ADC_SAMPLETIME_84CYCLES);   /* (84 + 12) / 4 MHz = 24 us < 125 us */

    DAC_ChannelConfTypeDef dc = { 0 };
    s_dac.Instance = DAC;
    HAL_DAC_Init(&s_dac);
    dc.DAC_Trigger = DAC_TRIGGER_NONE;
    dc.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;    /* buffer on: load >= 5 k (DS9405) / 缓冲开：负载 ≥ 5 k */
    HAL_DAC_ConfigChannel(&s_dac, &dc, DAC_CHANNEL_2);
    HAL_DAC_SetValue(&s_dac, DAC_CHANNEL_2, DAC_ALIGN_12B_R, 2048u);
    HAL_DAC_Start(&s_dac, DAC_CHANNEL_2);

    s_wr = s_rd = 0;
    s_pl = p;
    s_tim6.Instance = TIM6;
    s_tim6.Init.Prescaler = 0;
    s_tim6.Init.CounterMode = TIM_COUNTERMODE_UP;
    s_tim6.Init.Period = tim_apb1_hz() / LG_FS_HZ - 1u;
    s_tim6.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    s_tim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&s_tim6);
    HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
    HAL_ADC_Start(&s_adc1);
    HAL_TIM_Base_Start_IT(&s_tim6);
}

void hal_audio_stop(void)
{
    if (!s_audio_on) return;
    HAL_TIM_Base_Stop_IT(&s_tim6);
    HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
    s_pl = 0;
    HAL_DAC_Stop(&s_dac, DAC_CHANNEL_2);
    HAL_ADC_Stop(&s_adc1);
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
 * samples round and round into s_vbuf (HAL_ADC_Start_DMA, circular mode).
 * The CPU watches the samples as they arrive; when a field starts it lets
 * the DMA fill one more buffer length, then stops it and decodes
 * (core/cvbs.c). The DMA interrupt stays off in the NVIC: the CPU polls the
 * DMA counter instead.
 * 模拟摄像头，复合视频接 PA6（ADC12_IN6）。ADC1 以 1.615 MS/s 连续转换，DMA2 数据流 0
 * 通道 0（RM0090 表 44）把采样循环写入 s_vbuf（HAL_ADC_Start_DMA，循环模式）。CPU 边接收边检查；
 * 发现一场开始后，让 DMA 再写满一个缓冲区长度，然后停止并解码（core/cvbs.c）。
 * NVIC 中不打开 DMA 中断：CPU 改为轮询 DMA 计数器。 */
static uint16_t s_vbuf[LG_CVBS_BUF] __attribute__((aligned(4)));
static vis_frame_t s_probe;
#define VMARGIN 64u                                    /* samples kept free for the stop delay / 为停止延迟预留的采样数 */

static void video_stop(void)
{
    if (!s_video_on) return;
    HAL_ADC_Stop_DMA(&s_adc1);
    s_video_on = 0;
}

static void video_start(void)
{
    __HAL_RCC_DMA2_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    video_stop();
    s_dma_video.Instance = DMA2_Stream0;
    s_dma_video.Init.Channel = DMA_CHANNEL_0;
    s_dma_video.Init.Direction = DMA_PERIPH_TO_MEMORY;
    s_dma_video.Init.PeriphInc = DMA_PINC_DISABLE;
    s_dma_video.Init.MemInc = DMA_MINC_ENABLE;
    s_dma_video.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;   /* 16-bit -> 16-bit */
    s_dma_video.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    s_dma_video.Init.Mode = DMA_CIRCULAR;
    s_dma_video.Init.Priority = DMA_PRIORITY_HIGH;
    s_dma_video.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    HAL_DMA_Init(&s_dma_video);
    __HAL_LINKDMA(&s_adc1, DMA_Handle, s_dma_video);
    /* 10-bit; channel 6 sampled for 3 cycles: (3 + 10) / 21 MHz = 1.615 MS/s;
     * continuous. / 10 位；通道 6 采样 3 个周期：(3 + 10) / 21 MHz = 1.615 MS/s；连续转换。 */
    adc_setup(&s_adc1, ADC1, ADC_RESOLUTION_10B, 1);
    adc_channel(&s_adc1, ADC_CHANNEL_6, ADC_SAMPLETIME_3CYCLES);
    HAL_ADC_Start_DMA(&s_adc1, (uint32_t *)(void *)s_vbuf, LG_CVBS_BUF);   /* waits tSTAB, then SWSTART / 等待 tSTAB 后启动 */
    s_video_on = 1;
}

/* Capture and decode one field. Needs the 84 MHz clock (hal_clock_fast).
 * 采集并解码一场。需要 84 MHz 时钟（hal_clock_fast）。 */
static cvbs_err_t video_field(vis_frame_t *out_frame, cvbs_info_t *inf)
{
    cvbs_hunt_t h;
    cvbs_hunt_init(&h, LG_CVBS_FS_HZ);
    video_start();
    uint32_t total = 0, last = 0, rd = 0, ri = 0, from = 0;
    int found = 0;
    uint32_t t0 = HAL_GetTick();
    for (;;) {
        uint32_t w = LG_CVBS_BUF - __HAL_DMA_GET_COUNTER(&s_dma_video);   /* next write index / 下一个写入位置 */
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
        if (HAL_GetTick() - t0 > 120u) {               /* a field takes 20 ms; 120 ms = nothing usable / 一场 20 ms；120 ms 仍无结果 = 不可用 */
            video_stop();
            inf->err = cvbs_hunt_signal(&h) ? CVBS_NO_VSYNC : CVBS_NO_SIGNAL;
            return inf->err;
        }
    }
    return cvbs_decode(s_vbuf, LG_CVBS_BUF, from % LG_CVBS_BUF, LG_CVBS_BUF - VMARGIN,
                       LG_CVBS_FS_HZ, out_frame, inf);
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
    out(GPIOB, GPIO_PIN_14, 1);                        /* CAM_PWR_EN: Q10 -> Q9 -> 12 V boost / 12 V 升压 */
    pin(GPIOA, GPIO_PIN_6, GPIO_MODE_ANALOG, 0);
    kick();
    cvbs_info_t inf;
    inf.err = CVBS_NO_SIGNAL; inf.sync_amp = 0;
    uint32_t t0 = HAL_GetTick();
    while (HAL_GetTick() - t0 < LG_CAM_START_MS) {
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
    out(GPIOB, GPIO_PIN_14, 0);
    lg_periph_power(PERIPH_CAMERA, 0);
}

void hal_ir_led(int on) { out(GPIOB, GPIO_PIN_13, on); }

int hal_cam_frame(vis_frame_t *out_frame)
{
    cvbs_info_t inf;
    kick();
    if (video_field(out_frame, &inf) == CVBS_OK) return 1;
    say_info(&inf);                                    /* bring-up help / 调试帮助 */
    return 0;
}

/* ------------------------------- storage ------------------------------- */
/* lg_persist_t lives in the RTC backup registers (kept in Standby).
 * lg_persist_t 保存在 RTC 备份寄存器中（待机时保持）。 */
void hal_persist_load(lg_persist_t *p)
{
    uint32_t *w = (uint32_t *)p;
    for (int i = 0; i < PERSIST_WORDS; i++) w[i] = HAL_RTCEx_BKUPRead(&s_rtc, RTC_BKP_DR0 + (uint32_t)i);
}

void hal_persist_save(const lg_persist_t *p)
{
    const uint32_t *w = (const uint32_t *)p;
    HAL_PWR_EnableBkUpAccess();
    for (int i = 0; i < PERSIST_WORDS; i++) HAL_RTCEx_BKUPWrite(&s_rtc, RTC_BKP_DR0 + (uint32_t)i, w[i]);
}

int hal_settings_load(lg_settings_t *s)
{
    return settings_scan((const uint8_t *)SETTINGS_ADDR, SETTINGS_SIZE, s, 0, 0);
}

int hal_settings_save(const lg_settings_t *s)
{
    lg_settings_t old;
    uint32_t seq = 0, off = 0;
    settings_scan((const uint8_t *)SETTINGS_ADDR, SETTINGS_SIZE, &old, &seq, &off);
    uint8_t rec[SETTINGS_REC_SIZE];
    settings_encode(s, seq + 1u, rec);

    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
    if (off + SETTINGS_REC_SIZE > SETTINGS_SIZE) {    /* full: erase sector 11 (1-2 s) / 写满：擦除扇区 11 */
        FLASH_EraseInitTypeDef e = { 0 };
        uint32_t bad = 0;
        e.TypeErase = FLASH_TYPEERASE_SECTORS;
        e.Sector = SETTINGS_SECTOR;
        e.NbSectors = 1;
        e.VoltageRange = FLASH_VOLTAGE_RANGE_3;       /* 32-bit steps (VDD 2.7..3.6 V) / 32 位（VDD 2.7..3.6 V） */
        kick();
        HAL_FLASHEx_Erase(&e, &bad);                  /* also flushes the flash caches / 同时清空闪存缓存 */
        kick();
        off = 0;
    }
    for (uint32_t i = 0; i < SETTINGS_REC_SIZE / 4u; i++) {
        uint32_t word = (uint32_t)rec[4 * i] | (uint32_t)rec[4 * i + 1] << 8 |
                        (uint32_t)rec[4 * i + 2] << 16 | (uint32_t)rec[4 * i + 3] << 24;
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, SETTINGS_ADDR + off + 4u * i, word);
    }
    HAL_FLASH_Lock();
    /* settings_scan() read this area through the data cache before it was
     * written: reset the cache so the check below reads the new bytes.
     * settings_scan() 在写入之前经数据缓存读过这片区域：复位缓存，使下面的检查读到新数据。 */
    __HAL_FLASH_DATA_CACHE_DISABLE();
    __HAL_FLASH_DATA_CACHE_RESET();
    __HAL_FLASH_DATA_CACHE_ENABLE();
    kick();
    lg_settings_t chk;
    return settings_decode((const uint8_t *)(SETTINGS_ADDR + off), &chk, 0);
}
