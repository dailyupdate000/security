[English](06_hardware.md) | **简体中文**

# <a id="6-hardware"></a>6. 硬件

带价格的元件清单：[hardware/bom.csv](../hardware/bom.csv)。引脚：
[hardware/pin_map.csv](../hardware/pin_map.csv)（与 `firmware/port/stm32f4/board.h` 一致）。
电话侧详细说明：[04_telephone_interface.zh-CN.md](04_telephone_interface.zh-CN.md)。

## <a id="61-block-diagram"></a>6.1 框图

```
          USB 5 V (charging only)
               │
          ┌────┴─────┐  VBAT 3.0-4.2 V         ┌──────────┐ 3V3 (always on)
 18650 ───┤ TP4056 + ├──────────┬──────────────┤ HT7333   ├──────┬──────────┬───────────┬───────────┐
 cell     │ DW01A    │          │              │ LDO 3.5uA│      │          │           │           │
          └──────────┘          │              └──────────┘   STM32F429   relay coils  S2 arm switch  Q1 AO3401
                                │                              (Standby    K1 K2 K3     │             │ PERIPH_3V3
                          Q5 AO3401 (Q8 drives the gate)       3 uA)       (3.3 V)      PIR rail      ├─ MCP6002 op-amp
                                │                                                       ├─ AM312 PIR  └─ video clamp bias
                          MT3608 boost 24 V (setup only)                                ├─ PE2 sense
                                │                                                       └─ C31 -> WKUP pulse
                          R62 390 Ω -> K3 NO -> house phone
                                │
                          Q9 AO3401 (Q10 drives the gate) -> MT3608 boost 12 V -> J6 -> analog camera
          Q6 AO3400 -> IR LEDs (from VBAT, only while the camera looks)

 analog camera VIDEO (yellow RCA, J4) -> 75 Ω, clamp, 2 x RC -> PA6 (ADC1_IN6)
```

（图中：charging only = 仅用于充电；always on = 常开；relay coils = 继电器线圈；arm switch = 布防开关；
PIR rail = PIR 电源轨；Q8 drives the gate = Q8 驱动栅极；Q10 drives the gate = Q10 驱动栅极；
setup only = 仅设置时；house phone = 家用电话；op-amp = 运放；video clamp bias = 视频钳位偏置；
PE2 sense = PE2 检测；WKUP pulse = WKUP 脉冲；MT3608 boost 12 V = MT3608 升压模块 12 V；
analog camera = 模拟摄像头；IR LEDs (from VBAT, only while the camera looks) = 红外 LED（由 VBAT 供电，仅在摄像头拍摄时点亮）；
analog camera VIDEO (yellow RCA, J4) = 模拟摄像头视频输出（黄色 RCA，J4）；clamp = 钳位；2 x RC = 两级 RC 低通滤波。）

## <a id="62-power-section"></a>6.2 电源部分

| 器件 | 说明 | 来源 |
|---|---|---|
| 电池 | 18650 锂离子电池，例如 Samsung INR18650-35E：最小 3350 mAh，标称 3.6 V，截止电压 2.65 V | Samsung 规格书 p.3 |
| 充电器 | 带 DW01A + FS8205 保护的 TP4056 模块。拔掉 USB 时从电池吸取 < 2 µA（TP4056 p.2），DW01A 另需 3 µA | TP4056、DW01A 数据手册 |
| LDO | HT7333：典型静态电流 3.5 µA，250 mA，40 mA 时压差 90 mV | HT73xx p.4 |
| 继电器线圈 | HK19F（三个继电器都用它；K1、K2 两组触点并联）**3 V、0.15 W（60 Ω）** 版本，由 **3V3** 供电。满电电池（4.2 V）超过线圈 130 % 的上限（3.9 V）。在 3.3 V 下每个线圈吸取 55 mA | 继电器规格书 p.1 |
| PIR | AM312 工作电压 2.7 至 3.3 V，绝对最大值 3.6 V，因此必须使用 3V3，绝不能接 VBAT。它经由布防开关供电 | AM312 p.3 |
| PERIPH_3V3 | Q1 AO3401 高边开关（栅极由 R31 上拉到 3V3，因此在待机时关断）。为运放和视频钳位偏置供电 | AO3401A p.2 |
| 升压 | MT3608 模块设为 24 V。其输入由 Q5（AO3401）开关。Q5 的栅极由 R40 上拉到 VBAT，并由 Q8（AO3400，栅极 = PD13）下拉。若直接用 3.3 V 引脚驱动 Q5，在 VBAT 为 4.2 V 时它会处于半导通状态 | MT3608 p.3 |
| 摄像头电源 | 第二个 MT3608 模块（U11）设为 **12 V**，开关方式相同：Q9（AO3401）从 VBAT 取电，栅极由 R76 上拉到 VBAT，由 Q10（AO3400，栅极 = PB14，R77 下拉）下拉。除检测期间外，摄像头完全不通电。典型的廉价摄像头在 12 V 下吸取 100-150 mA，从电池吸取约 0.5-0.6 A | MT3608 p.1-3 |

**电路板（PCB）**（[11_pcb_altium.zh-CN.md](11_pcb_altium.zh-CN.md)）直接搭载 STM32F429VIT6
本身及其晶振和电容，因此不需要核心板。如果你改用洞洞板加核心板来制作：

**修改核心板。**

- 拆掉核心板上的电源指示 LED，它可能消耗 1-3 mA，是整个待机预算的 100 倍。
- 将 3.3 V 直接接入其 3V3 引脚，并让板上自带的 5 V 稳压器（通常是 AMS1117，静态电流达 mA 级）不通电。
- 核心板必须带有 32.768 kHz 晶振（LSE）。没有它时，固件会退回使用精度较低的内部 LSI，并打印警告。

## <a id="63-wake-up-wiring-pa0--wkup"></a>6.3 唤醒接线（PA0 = WKUP）

```
 3V3 ──S1 (SETUP key)──┬── PC4 (R32 100k to GND)
                       └──|>|── D21 ──┐
 PIR out ───────────────┬─ PC2        │
                        └──|>|── D20 ─┤
 3V3 ──S2 (arm)── PIR rail ─┬─ AM312 VDD
                            ├─ PE2 (R65 1M to GND: 0 V when disarmed)
                            └─ C31 100n ──┬─|>|── D22 ─┤
                                          R66 100k     │
                                          GND          ├── PA0 / WKUP
                                                       R30 100k to GND
```

- 三只 BAT54 二极管构成一个接入 PA0 的"或"门。任何上升沿都会将 MCU 从待机中唤醒。
- 打开设备（布防）时为 PIR 电源轨供电。C31 随即向 PA0 发送一个短脉冲，使 MCU 记录布防时间（退出延时的起点）。
- 关闭设备时只是切断 PIR 的电源。无需唤醒，因此不消耗电池电量。

## <a id="64-relay-and-switch-drivers"></a>6.4 继电器与开关驱动

| 驱动管 | 栅极引脚 | 上/下拉电阻（在待机时保持关断） | 负载 |
|---|---|---|---|
| Q2 AO3400 | PD10 | R37 100 k 接 GND | K1 线圈，1N4148 续流二极管 D10 |
| Q3 AO3400 | PD11 | R38 100 k 接 GND | K2 线圈，D11 |
| Q4 AO3400 | PD12 | R39 100 k 接 GND | K3 线圈，D12 |
| Q6 AO3400 | PB13 | R36 100 k 接 GND | 2 x TSHG6200 红外 LED，每只经 33 Ω 接 VBAT（每只约 60 mA） |
| Q8 AO3400 | PD13 | R35 100 k 接 GND | Q5 栅极 |
| Q10 AO3400 | PB14 | R77 100 k 接 GND | Q9 栅极（12 V 摄像头升压模块） |
| Q1 AO3401 | PB12 | R31 100 k 接 3V3 | PERIPH_3V3 |

AO3400 在栅极电压 2.5 V 时即可完全导通（最大 48 mΩ，p.2）。在待机时所有 MCU 引脚都处于浮空状态，
因此由上/下拉电阻决定状态。此时所有负载都关断，家用电话通过 K3 的静止触点保持接在线路上。

## <a id="65-analog-camera-input"></a>6.5 模拟摄像头输入

**选用哪种摄像头。** 任何带复合视频输出（CVBS，黄色 RCA "AV" 插头）的廉价 CCTV "板机"摄像头或 FPV 摄像头，
PAL 或 NTSC 均可（固件会自行判断是哪一种）。大多数使用 12 V 供电；许多 FPV 摄像头接受 5-12 V。

- **将其设为 CVBS。** 许多较新的"模拟" CCTV 摄像头默认输出 AHD、TVI 或 CVI（高清模拟）。固件无法解码这些信号。
  请购买"仅 CVBS"（700-1200 TVL）的摄像头，或用摄像头的菜单线或按键将输出切换为 CVBS（通常：按住按键 5 s）。
- 黑白或彩色摄像头都可以。固件只使用亮度。
- 自带红外 LED 的摄像头就不再需要 D26/D27。它在夜间耗电更多。

**输入电路**（信号标准：`docs/standards/FACTS.md` §7）：

```
 J4 (RCA) ──┬── C40 470n ──┬──────── R74 330 ──┬── R75 330 ──┬── PA6 (ADC1_IN6)
            │              │                   │             │
          R70 75 Ω      D31 BAT54 (K)        C42 560p      C43 560p
            │              │ (A)               │             │
           GND          Vb ≈ 0.6 V            GND           GND
                           │
                    R71 10k from PERIPH_3V3,
                    R72 2.2k + C41 1 µF to GND
                           R73 220k from the C40/D31 node to GND
```

（图中：(K) = 阴极；(A) = 阳极；R71 10k from PERIPH_3V3 = R71 10k 接自 PERIPH_3V3；
R72 2.2k + C41 1 µF to GND = R72 2.2k 和 C41 1 µF 接 GND；R73 220k from the C40/D31 node to GND = R73 220k 从 C40/D31 节点接 GND。）

| 器件 | 作用 |
|---|---|
| R70 75 Ω | 摄像头输出按 75 Ω 负载设计；接上它后信号为标准的 1 V p-p（同步 0.3 V，画面 0.7 V） |
| C40 + D31 + R73 | **同步头钳位。** 耦合电容去除摄像头的直流电平。二极管把信号最负的部分（同步头）钳在 Vb − VF ≈ 0.6 − 0.2 = 0.4 V（BAT54 在 0.1 mA 时 VF 典型值 0.22 V）。R73 让电平缓慢下滑，使钳位在每一行都起作用。于是画面位于约 0.4-1.4 V，完全处于 0 至 3.3 V 的 ADC 范围之内 |
| R71/R72/C41 | 由 PERIPH_3V3 产生 Vb，因此在待机时关断 |
| R74/C42, R75/C43 | **两级低通滤波**（约 0.5 MHz）。它保留 80 像素宽的图像所需的画面细节，并将彩色副载波（3.58 / 4.43 MHz）削弱约 20-30 倍（每一级：1 / sqrt(1 + (f / 0.8 MHz)²)）。否则以 1.6 MHz 采样会把它折叠进画面，形成条纹。C43 直接接在引脚上：每次 ADC 采样（最大 7 pF）都从它取电荷 |

**采样**（`hal_f429.c`，`video_field()`）：

- ADC1 连续转换 PA6：ADC 时钟 84 MHz / 4 = 21 MHz，10 位，3 周期采样，因此每个采样 13 个周期 = 1.615 MS/s
  （RM0090 p.401；DS9405 Table 75 允许最高 36 MHz）。
- DMA2 stream 0 将采样值循环复制到一个 66 KB 的缓冲区中（33,100 个采样 = 一个 20 ms 的 PAL 场再加余量）。
- CPU 监视采样值的到来。当一场开始时（长于 15 µs 的同步脉冲），它让 DMA 再写一个缓冲区长度，然后停止 DMA。
  `core/cvbs.c` 将这一场转换为 80 x 60 的灰度画面。
- 解码过程见 [05_person_detection.zh-CN.md](05_person_detection.zh-CN.md) §5.2。

**线缆。** 摄像头可以与电路板分开放置，使用普通 AV 线（几米）或电源与视频合一的 CCTV 线缆（可长得多）。
PIR 必须对准与摄像头相同的区域。

## <a id="66-power-budget"></a>6.6 功耗预算

### <a id="standby-armed-waiting"></a>待机（已布防，等待中）

| 耗电项 | µA（典型） | 来源 |
|---|---|---|
| STM32F429 待机，RTC 使用 LSE | 3.1（考虑 PDR 说明时最高约 4.3） | DS9405 Table 28 |
| 看门狗唤醒（每约 32 s 一次约 2 ms 的启动，约 10 mA） | ~0.6（估算） | 自行估算 |
| HT7333 LDO | 3.5 | HT73xx p.4 |
| AM312 PIR | 15 | AM312 p.3 |
| TP4056 + DW01A 从电池吸取 | ~2.5 + 3 | TP4056 p.2，DW01A p.9 |
| 电池分压器 R33/R34（2 x 2.2 MΩ） | ~0.9 | 4 V / 4.4 MΩ |
| **合计** | **≈ 29 µA ≈ 每天 0.7 mAh** | |

撤防时 PIR 不通电：约 14 µA。

### <a id="events"></a>事件

| 事件 | 电流 x 时间 | mAh |
|---|---|---|
| PIR 唤醒并进行摄像头检测（摄像头启动约 1 s，10 帧稳定帧，6 帧分析帧；MCU 运行于 84 MHz） | ~0.6 A x 4 s | ~0.7 |
| 进入延时（停止模式） | 0.3 mA x 30 s | 0.003 |
| 一次报警呼叫（在停止模式中等待 6.5 s，摘机约 15 s：K1 55 mA + MCU 11 mA + 光耦约 5 mA） | | ~0.3 |
| 有人报警，发送两次 | | ~0.6 |
| 设置过程（升压 + K3 + 话机，2 min） | ~300 mA x 120 s | ~10 |

### <a id="example"></a>示例

房屋每天布防 10 h，每天 3 次 PIR 唤醒（有人经过窗外、宠物），每月一次真实报警：

0.7 + 3 x 0.7 + 0.6 / 30 ≈ **每天 3 mAh**

现在摄像头检测是最大的耗电部分：模拟摄像头需要 12 V，功耗也比小型数字摄像头模块大，但每次唤醒只开启约 4 s。
在人来人往的位置，每天 20 次 PIR 唤醒将消耗约每天 15 mAh（每次充电约可用 7 个月）。安装 PIR 时，
应避免它看到街道、暖气或阳光。

理论上，3350 mAh 可以使用约 3 年。实际上，锂离子电池的自放电（每月百分之几）和电池老化才是限制因素，
因此 **每 6-12 个月充电一次**。电压低于 3.45 V 时，设备会发送"电池电量低"（代码 3）。这些数字是根据数据手册得出的估算值；
请按照 [07_bring_up_and_testing.zh-CN.md](07_bring_up_and_testing.zh-CN.md) §7.3 中的说明实测你的电路板。

## <a id="67-building-it"></a>6.7 制作

- **PCB 或洞洞板。** 将线路侧（继电器、光耦和变压器的左侧）放在单独的区域，与其他所有部分保持至少 3 mm
  的间距，并标注"LINE - HIGH VOLTAGE"（线路 - 高压）。
- **承受线路电压的元件：**
  - C20 必须是额定 400 V 的薄膜电容。
  - C22 必须是额定 250 V 或更高的薄膜电容。
  - R20 必须至少为 1/2 W。
- **外壳：** 塑料外壳，为 PIR 透镜留一个窗口。布防开关安装在内部或底部。摄像头可以装在旁边它自己的外壳里
  （或放得更远，见 §6.5）。
- **视频：** 将 R74/C42/R75/C43 靠近 PA6 引脚放置，并以较短的地线回流到 MCU 板。
