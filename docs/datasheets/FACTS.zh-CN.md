[English](FACTS.md) | **简体中文**

# <a id="lineguard-datasheet-facts-with-page-numbers"></a>LineGuard 数据手册事实汇总（附页码）

以下每个数值都是用 `pypdf` 从 PDF 文本中读取的，没有任何数值凭记忆填写。有两个 PC814 的数值是从扫描页面图像中读取的，对应行中已注明。

**Where**（出处）列的阅读方法：

- **p.N** 是 PDF 文件中从 1 开始计数的页面索引（即 PDF 阅读器页码框中显示的页码）。
- 如果纸面上印刷的页码与之不同，则以 "printed …"（印刷页码 …）的形式给出。
- 在 DS9405、RM0090 和 MCP6002 中，PDF 索引与印刷页码相同。
- "引号"中的文字是从文档中原样摘录的。
- **[方括号]** 中的数值是我们自己的计算或推断，并非数据手册原文。
- "not found"（未找到）表示我们在提取的文本中搜索过，但没有找到该数值。

---

## <a id="1-stm32f429-datasheet--stm32f429_datasheetpdf-st-ds9405-rev-14"></a>1. STM32F429 数据手册 — `STM32F429_datasheet.pdf`（ST DS9405 Rev 14）

### <a id="11-pins-and-alternate-functions-lqfp100"></a>1.1 引脚与复用功能（LQFP100）

来源：Table 10 "pin and ball definitions"（引脚和焊球定义）（p.56–70）以及 Table 12 "alternate function mapping"（复用功能映射）（p.75–78）。AF 编号取自 Table 12 的列标题：AF0 = SYS，AF7 = USART1/2/3，AF13 = DCMI。"Additional function"（附加功能）指模拟功能或特殊功能，没有 AF 编号。

| 引脚（LQFP100 引脚号） | 所需功能 | 是否存在？ | AF / 类型 | 出处 |
|---|---|---|---|---|
| PA0 (23) | WKUP | 是。引脚名为 "PA0-WKUP (PA0)"（PA0-WKUP (PA0)），其附加功能为 "ADC123_IN0/WKUP"（ADC123_IN0/WKUP）。 | 附加功能（无 AF） | p.57 Table 10 |
| PA1 (24) | ADC123_IN1 | 是："ADC123_IN1"（ADC123_IN1） | 附加功能 | p.57 Table 10 |
| PA3 (26) | ADC123_IN3 | 是："ADC123_IN3"（ADC123_IN3） | 附加功能 | p.58 Table 10 |
| PA5 (30) | DAC_OUT2 | 是："ADC12_IN5/DAC_OUT2"（ADC12_IN5/DAC_OUT2）。引脚类型为 TTa。 | 附加功能 | p.58 Table 10 |
| PA6 (31) | ADC12_IN6（模拟摄像头视频输入） | 是：附加功能列中有 "ADC12_ IN6"（ADC12_ IN6）；引脚类型为 FT。（该引脚还提供 DCMI_PIXCLK，现已不用。） | 附加功能 | p.58 Table 10 |
| PA9 (68) | USART1_TX | 是。注意 PA9 在 AF13 上还提供 "DCMI_D0"（DCMI_D0）。 | AF7 | p.65; p.75 |
| PA10 (69) | USART1_RX | 是。注意 PA10 在 AF13 上还提供 "DCMI_D1"（DCMI_D1）。 | AF7 | p.65; p.75 |
| PC1 (16) | ADC123_IN11 | 是："ADC123_ IN11"（ADC123_ IN11） | 附加功能 | p.56 Table 10 |
| PC5 (34) | ADC12_IN15 | 是："ADC12_ IN15"（ADC12_ IN15） | 附加功能 | p.59 Table 10 |

[结论：每个所需功能都存在于我们为其规划的引脚上。模拟摄像头只需要一个模拟引脚 PA6（ADC12_IN6）；早先数字摄像头方案用到的 DCMI 引脚（PA4、PA8、PB6–PB9、PC6–PC9、PC11）现在不再使用。PA5 上的 DAC_OUT2 用作音频输出。]

### <a id="12-supply-current"></a>1.2 电源电流

| 项目 | 数值 | 出处 |
|---|---|---|
| 待机模式，备份 SRAM 关闭，LSE + RTC 开启 | 典型值 3.10 µA（VDD = 3.3 V，25 °C）。最大值 6.00 µA（25 °C）（最大值列的条件为 VDD = 3.6 V）。 | p.106 Table 28 |
| 待机模式，备份 SRAM 关闭，RTC + LSE 关闭 | 典型值 2.20 µA（3.3 V，25 °C）。最大值 5.00 µA（25 °C，3.6 V）。 | p.106 Table 28 |
| 待机模式，备份 SRAM 开启，LSE + RTC 开启 | 典型值 3.60 µA（3.3 V）。最大值 7.00 µA（25 °C）。 | p.106 Table 28 |
| 待机模式脚注 | "The typical current consumption values are given with PDR OFF (internal reset OFF). When the PDR is OFF … reduced by an additional 1.2 µA."（典型电流消耗值是在 PDR 关闭（内部复位关闭）的条件下给出的。当 PDR 关闭时……额外降低 1.2 µA。） | p.106 Table 28 note 1 |
| 停止模式，主调压器，闪存处于停止模式 | 典型值 0.40 mA。最大值 1.50 mA（25 °C）。 | p.105 Table 27 |
| 停止模式，低功耗调压器，闪存处于停止模式 | 典型值 0.29 mA。最大值 1.10 mA（25 °C）。 | p.105 Table 27 |
| 停止模式，低功耗调压器，闪存处于深度掉电 | 典型值 0.23 mA。最大值 1.10 mA。 | p.105 Table 27 |
| 停止模式，低功耗调压器 + 欠驱动，闪存处于深度掉电 | 典型值 0.10 mA。最大值 0.40 mA（25 °C）。 | p.105 Table 27 |
| 从闪存运行（ART 开启），16 MHz | 所有外设使能：典型值 11 mA，最大值 13 mA（25 °C）。所有外设禁用：典型值 7 mA，最大值 9 mA。 | p.102 Table 24 |
| 从闪存运行，90 MHz（表中没有 84 MHz 行；90 MHz 是最接近的） | 所有外设使能：典型值 43 mA，最大值 45 mA。禁用：典型值 20 mA，最大值 23 mA。 | p.102 Table 24 |
| ADC 额外电流 | "add an additional power consumption of 1.6 mA per ADC for the analog part"（每个 ADC 的模拟部分需额外增加 1.6 mA 的功耗） | p.102 Table 24 note 4 |
| VBAT 域，备份 SRAM 关闭，LSE + RTC 开启 | 典型值 0.97 µA（VBAT = 3.3 V） | p.106 Table 29 |

### <a id="13-dac-and-adc"></a>1.3 DAC 与 ADC

| 项目 | 数值 | 出处 |
|---|---|---|
| 输出缓冲器开启时的 DAC RLOAD | 负载接 VSSA 时最小值 5 kΩ。负载接 VDDA 时最小值 25 kΩ。 | p.166 Table 86 |
| DAC CLOAD（缓冲器开启） | 最大值 50 pF | p.166 Table 86 |
| 缓冲器关闭时的 DAC 输出阻抗 | 最大值 15 kΩ。"Minimum resistive load between DAC_OUT and VSS to have a 1% accuracy is 1.5 MΩ."（为达到 1% 精度，DAC_OUT 与 VSS 之间的最小电阻负载为 1.5 MΩ。） | p.166 Table 86 |
| 缓冲器开启时的 DAC 输出范围 | 0.2 V 至 VDDA − 0.2 V | p.166 Table 86 |
| ADC RAIN（外部输入阻抗） | 最大值 50 kΩ。"See Equation 1 for details."（详见 Equation 1。） | p.158 Table 75 |
| ADC RADC（采样开关） | 最小值 1.5 kΩ，最大值 6 kΩ。注 4："RADC maximum value is given for VDD=1.7 V, and a minimum value for VDD=3.3 V."（RADC 最大值对应 VDD=1.7 V，最小值对应 VDD=3.3 V。） | p.158 Table 75; p.159 note 4 |
| ADC CADC（采样保持电容） | 典型值 4 pF，最大值 7 pF。[pypdf 把表格各列连在一起提取成 "--47pF"：无条件、无最小值、典型值 4、最大值 7。] | p.158 Table 75 |
| RAIN 公式 | RAIN = (k − 0.5) / (fADC × CADC × ln(2^(N+2))) − RADC。该公式给出误差小于 1/4 LSB 时的信号源阻抗，其中 k 为以 ADC 周期计的采样时间。 | p.159 Equation 1 |
| 精度表的条件 | 静态精度表的规格条件为 "RAIN < 10 kΩ"（RAIN < 10 kΩ） | p.160 Table 77 |

---

## <a id="2-rm0090-reference-manual--rm0090_stm32f429_reference_manualpdf-rev-23"></a>2. RM0090 参考手册 — `RM0090_STM32F429_reference_manual.pdf`（Rev 23）

| 项目 | 数值 | 出处 |
|---|---|---|
| 扇区 11，1 MB 单 Bank（默认，DB1M = 0） | "Sector 11 0x080E 0000 - 0x080F FFFF 128 Kbytes"（扇区 11，0x080E 0000 - 0x080F FFFF，128 KB） | p.78 Table 8 |
| 扇区 11，2 MB 双 Bank | "Sector 11 0x080E 0000 - 0x080F FFFF 128 Kbytes"（扇区 11，0x080E 0000 - 0x080F FFFF，128 KB）（Bank 1 的最后一个扇区） | p.77 Table 6 |
| 注意：1 MB 双 Bank 模式（DB1M = 1） | 地址 0x080E 0000 是 **Sector 19**（扇区 19，位于 Bank 2），而不是扇区 11。Bank 2 从地址 0x0808 0000 的 Sector 12（扇区 12）开始。 | p.79 Table 9 |
| SNB 编码（F42x/F43x，FLASH_CR 位 7:3 SNB[4:0]） | "0000: sector 0 … 01011: sector 11; 01100–01111: not allowed; 10000: section 12 … 11011 sector 23"（0000：扇区 0 … 01011：扇区 11；01100–01111：不允许；10000：扇区 12 … 11011：扇区 23）[因此对于 n = 12–23，扇区 n 的编码为 0b10000 + (n − 12)，即 n + 4。] | p.106 |
| 设置 EWUP 时 WKUP 引脚已为高电平 | "An additional wake-up event is detected if the WKUP pin is enabled (by setting the EWUP bit) when the WKUP pin level is already high."（如果在 WKUP 引脚电平已经为高时使能 WKUP 引脚（通过置位 EWUP 位），则会检测到一个额外的唤醒事件。）EWUP=1 表示该引脚被 "forced in input pull down configuration (rising edge on WKUP pin wakes-up the system from Standby mode)"（强制配置为输入下拉（WKUP 引脚上的上升沿将系统从待机模式唤醒））。 | p.149 PWR_CSR bit 0 WUF note and bit 8 EWUP |
| 进入待机模式的条件 | 只有在 "WUF bit is cleared"（WUF 位已清零）时才会进入待机模式。退出条件为 "WKUP pin rising edge"（WKUP 引脚上升沿）。 | p.137 Table 31 |
| [推论] | [如果设置 EWUP 时 PIR 输出已经为高电平，WUF 就会被置位。固件必须先置位 EWUP，然后清除 WUF（CWUF），再进入待机模式。即便如此，唤醒也需要一个*新的*上升沿。一直保持高电平的引脚不会唤醒芯片。因此在进入待机模式前应检查 PA0 是否为低电平，或使用 RTC 唤醒定时器作为后备。] | — |
| VOS 电压调节档位，STM32F42x/43x | "VOS[1:0] = '0x01' [Scale 3]: max fHCLK 120 MHz; '0x10' [Scale 2]: 144 MHz, 168 MHz with over-drive; '0x11' [Scale 1]: 168 MHz, 180 MHz with over-drive"（VOS[1:0] = '0x01' [Scale 3]：fHCLK 最大 120 MHz；'0x10' [Scale 2]：144 MHz，开启过驱动时 168 MHz；'0x11' [Scale 1]：168 MHz，开启过驱动时 180 MHz）。过驱动在 "not available when VDD ranges from 1.8 to 2.1 V"（VDD 在 1.8 至 2.1 V 范围内时不可用）。 | p.80 note |
| VOS 位 | PWR_CR 位 15:14："01: Scale 3 mode; 10: Scale 2 mode; 11: Scale 1 mode (reset value)"（01：Scale 3 模式；10：Scale 2 模式；11：Scale 1 模式（复位值））。"When the PLL is OFF, the voltage scale 3 is automatically selected."（PLL 关闭时，自动选择电压档位 3。） | p.146 |
| 闪存等待周期，2.7–3.6 V（F42x/F43x） | 0 WS ≤ 30 MHz；1 WS ≤ 60；2 WS ≤ 90；3 WS ≤ 120；4 WS ≤ 150；5 WS ≤ 180 MHz | p.81 Table 12 |
| ADC 转换时间 | "Tconv = Sampling time + 12 cycles"（Tconv = 采样时间 + 12 个周期）（12 位）。各分辨率的最短时间："12 bits: 3 + 12 = 15 ADCCLK cycles; 10 bits: 3 + 10 = 13 ADCCLK cycles; 8 bits: 3 + 8 = 11; 6 bits: 3 + 6 = 9"（12 位 15 个、10 位 13 个、8 位 11 个、6 位 9 个 ADCCLK 周期） | p.399; p.401 |
| ADC_CR1 RES[1:0] | "00: 12-bit (15 ADCCLK cycles); 01: 10-bit (13 ADCCLK cycles); 10: 8-bit (11 ADCCLK cycles); 11: 6-bit (9 ADCCLK cycles)"（00：12 位；01：10 位；10：8 位；11：6 位） | p.418 |
| ADC_CR2 DDS（位 9） | "1: DMA requests are issued as long as data are converted and DMA=1"（1：只要有数据转换且 DMA=1，就持续发出 DMA 请求）[循环 DMA 需要此位] | p.421 |
| ADC_CCR ADCPRE（位 17:16） | "00: PCLK2 divided by 2; 01: PCLK2 divided by 4; 10: … by 6; 11: … by 8"（PCLK2 的 2、4、6、8 分频）。"The clock is common for all the ADCs."（所有 ADC 共用该时钟。） | p.430 |
| ADC1 DMA 请求 | DMA2 **通道 0**，位于 **数据流 0** 或 **数据流 4** | p.310 Table 44 |
| [视频采样设置] | [PCLK2 = 84 MHz / 4 = 21 MHz ADC 时钟（DS9405 表 75 允许 VDDA 2.4–3.6 V 时 0.6–36 MHz）；10 位、3 个采样周期 = 13 个周期 → 1.615 MS/s。数据手册表 75 给出 fADC = 30 MHz、12 位时为 2 MS/s。] | 推论 |
| RTC 唤醒定时器 WUCKSEL[2:0] | "000: RTC/16; 001: RTC/8; 010: RTC/4; 011: RTC/2; 10x: ck_spre (usually 1 Hz); 11x: ck_spre and 2^16 is added to the WUT counter value"（000：RTC/16；001：RTC/8；010：RTC/4；011：RTC/2；10x：ck_spre（通常为 1 Hz）；11x：ck_spre，并且 WUT 计数器值加上 2^16） | p.816 RTC_CR |
| 备份寄存器 | "20 backup registers (80 bytes)"（20 个备份寄存器（80 字节））。它们会在发生入侵（tamper）事件时被复位。 | p.795 |

---

## <a id="3-analog-camera-input-no-camera-datasheet"></a>3. 模拟摄像头输入（没有摄像头数据手册）

廉价模拟摄像头没有像样的数据手册；关键是信号标准，它在 `docs/standards` 中（ITU-R BT.1700 和 SMPTE 170M，见 `docs/standards/FACTS.md` 第 7 节）。输入电路用到本文件中的以下事实：

| 项目 | 数值 | 出处 |
|---|---|---|
| 1.6 MS/s 采样的 ADC 限制 | fADC ≤ 36 MHz，采样时间 ≥ 3 个周期，CADC 典型 4 / 最大 7 pF，RADC 1.5–6 kΩ，RAIN 公式 | DS9405 p.158–159 Table 75, Equation 1（见上文 1.3 节） |
| 同步头钳位二极管 | BAT54：0.1 mA 时 VF 典型 0.22 V、最大 0.24 V；1 mA 时典型 0.29 V；1 V 时电容典型 7.6 pF | BAT54 p.2（第 8 节） |
| 摄像头的 12 V | MT3608 升压：输入 2–24 V，"Up to 28V Output Voltage"（输出电压最高 28 V），EN 高电平 ≥ 1.5 V，关断电流 0.1 µA | MT3608 p.1–3（第 5 节） |
| [RAIN 核算] | [按 Equation 1，取 k = 3、fADC = 21 MHz、N = 10、CADC = 7 pF、RADC = 1.5 kΩ（VDD = 3.3 V），在没有外接电容时 RAIN ≤ 约 0.55 kΩ。输入端在引脚上直接接 560 pF，是 CADC 的 80 倍，因此每次采样的电荷取自这个电容：误差最多为相对上一个采样变化量的 7/567 ≈ 1.2 %，前面的 RC 滤波节可以容忍这一点。] | 推论 |

---

## <a id="4-am312-pir--am312_pir_datasheetpdf"></a>4. AM312 PIR — `AM312_PIR_datasheet.pdf`

| 项目 | 数值 | 出处 |
|---|---|---|
| 电源电压范围（工作） | 2.7 – 3.0（典型值）– 3.3 V | p.3 "Working Conditions"（工作条件） |
| 电源电压绝对最大额定值 | −0.3 至 **3.6 V** | p.3 "Maximum Ratings"（最大额定值） |
| 工作电流 | 最小值 12，典型值 15，最大值 **20 µA**（25 °C，VDD = 3 V） | p.3 |
| 输出高电平 | IOH −10 mA，条件为 "VOH>(VDD-1V)"（VOH>(VDD-1V)） | p.3 |
| 输出高电平延时（保持）时间 TOH | 典型值 2.3 s（该行没有 "adjustable"（可调）的说明） | p.3 |
| 封锁时间 TOL | 2.3 s，"Non-adjustable"（不可调） | p.3 |
| 探测距离 / 角度 | 文本中未找到具体数值（not found）。"X-Y sectional view"（X-Y 截面图）图中的坐标轴两侧各为 3–12 m。 | p.6 |

[该传感器必须由 3.3 V 电源轨供电。绝不能直接由锂离子电芯供电，因为 4.2 V 超过了 3.6 V 的绝对最大额定值。]

---

## <a id="5-power-parts"></a>5. 电源器件

| 器件 | 项目 | 数值 | 出处 |
|---|---|---|---|
| HT7333 | 静态电流 | 典型值 3.5 µA，最大值 7.0 µA（空载） | HT73xx p.4 "HT7333, +3.3V Output Type"（HT7333，+3.3V 输出型） |
| HT7333 | 压差 | 典型值 90 mV（IOUT = 40 mA） | p.4 |
| HT7333 | 最大输出电流 | 最小值 250 mA（VIN 4.3 V，VOUT ≥ 2.97 V） | p.4 |
| HT7333 | 输入电压 | 最大值 12 V | p.4 |
| TP4056 | 移除输入电源后的电池耗电 | "TP4056 enters low power sleep mode, dropping BAT pin's current to less than 2uA"（TP4056 进入低功耗睡眠模式，BAT 引脚电流降至 2uA 以下）。表中给出的待机模式下 BAT 电流（VBAT = 4.2 V）为典型值 −2.5，最大值 −6 [µA；单位单元格未能正确提取]。 | p.2 |
| TP4056 | 充电电压 | 4.137 / 4.2 / 4.263 V | p.2 |
| DW01A-G | 电源电流 | 典型值 3.0 µA，最大值 6.0 µA（VCC = 3.9 V） | p.9 (printed 9/19) |
| DW01A-G | 过充 / 过放保护阈值 | 4.30 V / 2.40 V | p.9 |
| MT3608 | 输入范围 | 2 – 24 V | p.3 |
| MT3608 | 最大输出 | "Up to 28V Output Voltage"（输出电压最高 28V） | p.1 |
| MT3608 | 关断电流 | 典型值 0.1 µA，最大值 1 µA（VEN = 0 V） | p.3 |
| MT3608 | EN | "A high input at EN turns on the converter, and a low input turns it off."（EN 输入高电平时开启转换器，输入低电平时关闭转换器。）EN 高电平 ≥ 1.5 V，低电平 ≤ 0.4 V。 | p.2, p.3 |
| MT3608 | 运行时的空载电流 | 100 µA（PFM，不开关）/ 1.6 mA（PWM） | p.3 |
| AO3401A | VDS | −30 V | p.1 |
| AO3401A | VGS(th) | −0.5 / −0.9 / −1.3 V | p.2 |
| AO3401A | RDS(on) | VGS −4.5 V 时：典型值 47，最大值 60 mΩ。−2.5 V 时：典型值 60，最大值 85 mΩ。 | p.2 |
| AO3400A | VDS | 30 V | p.1 |
| AO3400A | VGS(th) | 0.65 / 1.05 / 1.45 V | p.2 |
| AO3400A | RDS(on) | VGS 4.5 V 时：典型值 19，最大值 32 mΩ。2.5 V 时：典型值 24，最大值 48 mΩ。 | p.2 |
| AO3400A / AO3401A | VGS 极限 | IGSS 在 ±12 V 下测试 [栅极额定值 ±12 V] | p.2 |

---

## <a id="6-relays-huike"></a>6. 继电器（汇科）

| 项目 | HK4100F（单刀双掷） | HK19F（双刀双掷） | 出处 |
|---|---|---|---|
| 3 V 线圈电流（三种功率可选） | 50 / 67 / 120 mA | 50 / 67 / 120 mA | HK4100F p.1; HK19F p.1 |
| 3 V 线圈电阻 | 60 / 45 / 25 Ω | 60 / 45 / 25 Ω | p.1 |
| 线圈功率可选 | 0.15 W / 0.2 W / 0.36 W | 相同 | p.1 |
| 吸合电压（必须动作） | "75% of the Rated Voltage"（额定电压的 75%）[3 V 线圈 = 2.25 V] | "80% of the Rated Voltage"（额定电压的 80%）[= 2.4 V] | p.1 |
| 释放电压（必须释放） | "10% of the Rated Voltage"（额定电压的 10%）[= 0.3 V] | "10%"（10%）[= 0.3 V] | p.1 |
| **线圈最大允许电压** | "130% of the Rated Voltage"（额定电压的 130%）[= **3.9 V**] | "130%"（130%）[= **3.9 V**] | p.1 |
| 触点额定值 | 3 A 250 VAC，3 A 30 VDC | 1 A 125 VAC，1 A 24 VDC | p.1 |
| 介电强度，线圈与触点之间 | 1,000 VAC，1 min | 1,000 VAC，1 min | HK4100F p.2; HK19F p.2 |
| 介电强度，断开触点之间 | 500 VAC | 550 VAC | p.2 |
| 动作 / 释放时间 | 最大值 6 ms / 4 ms | 最大值 6 ms / 4 ms | p.1–2 |

[充满电的锂离子电芯（4.2 V）高于 3.9 V 的最大值。线圈必须由 3.3 V 电源轨驱动，而不能直接由电池驱动。3 V、0.15 W 线圈的电流为 50 mA，因此任何长时间保持吸合的继电器都会消耗电池续航。建议只在通话期间使用摘机继电器。]

---

## <a id="7-optocouplers"></a>7. 光耦

| 项目 | PC817（Sharp PC817XxNSZ1B） | PC814（Sharp PC814X） | 出处 |
|---|---|---|---|
| CTR | "50% to 400% (at IF=5mA,VCE=5V,Ta=25℃)"（50% 至 400%（IF=5mA，VCE=5V，Ta=25℃））。IF 5 mA 时 IC 为 2.5–30 mA。 | IF = ±1 mA、VCE = 5 V 时 IC 为 0.2–3.0 mA [= CTR 20 %–300 %] | PC817 p.1, p.4; PC814 p.6 (printed 5/8)，从扫描图像中读取 |
| 隔离电压 | Viso(rms) 5 kV | Viso 5 kVrms，"AC for 1 min, 40 to 60%RH"（交流 1 分钟，相对湿度 40 至 60%RH） | PC817 p.1, p.4; PC814 p.5 (printed 4/8)，从扫描图像中读取 |
| LED 正向电压 | 典型值 1.2 V，最大值 1.4 V（IF 20 mA） | 典型值 1.2 V，最大值 1.4 V（IF ±20 mA） | PC817 p.4; PC814 p.6（扫描件） |
| VCEO | BVCEO 最小值 80 V | 35 V | PC817 p.4; PC814 p.5 |
| 输入正向电流最大值 | — | ±50 mA | PC814 p.5 |

---

## <a id="8-diodes-transistor-op-amp-protection-transformer-led-cell"></a>8. 二极管、晶体管、运算放大器、保护器件、变压器、LED、电芯

| 器件 | 项目 | 数值 | 出处 |
|---|---|---|---|
| MB6S（Vishay） | VRRM | 600 V | p.1 |
| MB6S | IF(AV) | 玻璃环氧 PCB 上为 0.5 A（铝基板上为 0.8 A）。IFSM 35 A。 | p.1 |
| BAT54（onsemi BAT54L） | 1 mA 时的 VF | 典型值 0.29 V，最大值 0.32 V | p.2 |
| 1N4148（Vishay） | VRRM / IF | 100 V / 300 mA。10 mA 时 VF 最大值 1 V。 | p.1, p.2 |
| BZX55 / BZX79 | 功率 | 500 mW | BZX55 p.1; BZX79 p.1 |
| MJE340 | VCEO | 300 V | p.1 |
| MJE340 | PD | 20 W（TC = 25 °C）（为管壳温度，因此假定使用散热器） | p.1 |
| MJE340 | hFE | 30 – 240（IC = 50 mA，VCE = 10 V） | p.1 |
| MCP6002 | 电源电压 | 1.8 – 6.0 V | p.1, p.3 |
| MCP6002 | 每个放大器的 IQ | 最小值 50，典型值 100，最大值 170 µA | p.3 |
| MCP6002 | GBW | 典型值 1.0 MHz | p.4 |
| MCP6002 | 轨到轨 | "Rail-to-Rail Input/Output"（轨到轨输入/输出）。VCMR 为 VSS − 0.3 至 VDD + 0.3 V。输出摆幅距电源轨 25 mV 以内。 | p.1, p.3 |
| P3100SB（P3100SBLRP） | VDRM | 最小值 275 V（IDRM = 5 µA） | p.2 |
| P3100SB | VS（转折电压） | 最大值 350 V（100 V/µs） | p.2 |
| P3100SB | IH（维持电流） | 最小值 150 mA | p.2 |
| P3100SB | 电容 | 20 – 35 pF（1 MHz，2 V） | p.2 |
| TRF250-120 | 保持 / 动作电流 | 0.120 A / 0.240 A（20 °C） | p.1 Table II |
| TRF250-120 | 最大电压 | "Maximum Continuous Operating Voltage (VMCO): 60VDC"（最大连续工作电压（VMCO）：60VDC）。故障额定值为 "250 VRMS, 3A, 10 applications"（250 VRMS，3A，10 次施加）。 | p.1 |
| TRF250-120 | 电阻 | 4.0 – 8.0 Ω（动作后一小时 R1max 16 Ω） | p.1 |
| TY-305P（Triad） | 阻抗 | 600 Ω : 600 Ω | p.1 |
| TY-305P | 最大直流电流 | 100 mA | p.1 |
| TY-305P | 直流电阻（DCR） | 初级 108 Ω，次级 61 Ω | p.1 |
| TY-305P | 隔离 | "Dielectric Strength: (FCC 68.304) – 1500VAC"（介电强度：（FCC 68.304）– 1500VAC） | p.1 |
| TY-305P | 插入损耗 / 频带 | 典型值 1.5 dB。话音/数据 300 – 3500 Hz。 | p.1 |
| TY-307P | 直流电流 / 直流电阻（DCR） | 0 mA 直流（需串联电容）。DCR 43 Ω / 61 Ω。插入损耗 1.0 dB。 | p.1 |
| TSHG6200（Vishay） | 波长 | λp 850 nm | p.1, p.2 |
| TSHG6200 | IF 最大值 | 100 mA 直流。IFSM 1 A（tp = 100 µs）。 | p.1 |
| TSHG6200 | 辐射强度 | IF 100 mA 时最小值 100，典型值 230，最大值 420 mW/sr。半角 ±10°。 | p.2 |
| TSHG6200 | VF | 典型值 1.6 V，最大值 1.8 V（100 mA） | p.2 |
| Samsung INR18650-35E | 容量 | 最小值 3,350 mAh（0.2 C 放电至 2.65 V） | p.3 §3.1 |
| Samsung 35E | 标称电压 | 3.60 V | p.3 §3.3 |
| Samsung 35E | 放电截止电压 | 2.65 V | p.3 §3.9 |
| Samsung 35E | 充电电压 | 4.2 V | p.3 §3.2 |
