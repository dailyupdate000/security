[English](README.md) | **简体中文**

# <a id="lineguard-a-wired-battery-powered-home-security-camera-that-alerts-your-phone-over-the-telephone-line"></a>LineGuard：一款有线、电池供电、通过电话线向手机报警的家用安防摄像头

LineGuard 是一个基于 STM32F429 的小型设备。它接在家里的电话线上，
使用自带电池供电，并监视一个房间。当摄像头看到有人时，
它会**通过固定电话线呼叫你的手机**。LineGuard Android 应用
识别出家里的号码后，会**静默拒接该来电**（手机不会响铃），
并显示一条报警通知。连续呼叫的次数就是消息内容，即“代码”：

| 连续呼叫次数 | 含义 |
|---|---|
| 1 | 检测到有人（手机上响起报警声） |
| 2 | 测试（由你用 `*8#` 触发） |
| 3 | 设备电池电量低 |
| 4 | 设备故障（摄像头无视频信号） |

没有无线电，没有 Wi-Fi，没有蓝牙，没有 GSM 模块，不需要互联网，不需要云服务，
没有月费。被拒接、从未接通的呼叫通常是免费的；
请向你的电信运营商确认。

## <a id="what-the-project-guarantees-and-how"></a>本项目保证什么，以及如何做到

| 要求 | LineGuard 如何满足 | 出处 |
|---|---|---|
| 接入家庭电话线 | 串接在墙上电话插座和家用电话机之间（2 个 RJ11） | [docs/06_hardware.zh-CN.md](docs/06_hardware.zh-CN.md) |
| 自带电池，耗电最少 | 一节 18650 电池。设备在待机（Standby）模式下休眠（MCU 约 3 µA，整机约 30 µA），由 15 µA 的 PIR 传感器唤醒。摄像头只在需要核实移动时才开启。每次充电可用几个月到一年，取决于 PIR 触发的频率（每次摄像头核实约 0.7 mAh）；此数值尚需实测 | [docs/06_hardware.zh-CN.md §6](docs/06_hardware.zh-CN.md#66-power-budget) |
| 摄像头检测到人 | 廉价模拟摄像头（CVBS /“AV”复合视频输出，PAL 或 NTSC），由 STM32 的 ADC 采样；在 STM32 上做人形判断（帧差 + 形状） | [docs/05_person_detection.zh-CN.md](docs/05_person_detection.zh-CN.md)、[docs/06_hardware.zh-CN.md §6.5](docs/06_hardware.zh-CN.md#65-analog-camera-input) |
| 报警送达 Android 手机 | 呼叫手机；应用读取来电号码和呼叫次数 | [docs/01_system_overview.zh-CN.md](docs/01_system_overview.zh-CN.md) |
| 不影响家用电话 | 电话振铃或有人使用时绝不占线；有人拿起话机时立即退出；设备失效时家用电话仍保持接通 | [docs/02_how_it_stays_out_of_the_way.zh-CN.md](docs/02_how_it_stays_out_of_the_way.zh-CN.md) |
| 不打扰手机用户 | 应用在响铃之前拒接设备的来电；每个事件只发一条通知 | [docs/02_how_it_stays_out_of_the_way.zh-CN.md](docs/02_how_it_stays_out_of_the_way.zh-CN.md) |
| 号码在应用中 / 家用电话上输入 | 家庭号码在应用中输入；手机号码在设置模式下用家用电话的按键输入 | [docs/03_user_guide.zh-CN.md](docs/03_user_guide.zh-CN.md) |
| 预算最低 | 元件约 ¥115-190，含一块双层电路板（估算） | [hardware/bom.csv](hardware/bom.csv) |
| 无任何无线设备 | 只有导线：电话线、USB 充电线 | - |
| 离线开发 | 一次性下载之后，固件和应用无需联网即可构建；所有数据手册和标准都以真实 PDF 的形式收录在项目中 | [docs/08_build_offline.zh-CN.md](docs/08_build_offline.zh-CN.md) |

## <a id="folder-map"></a>目录结构

| 目录 | 内容 |
|---|---|
| `firmware/core` | 可移植逻辑，已在 PC 上测试：信号音和 DTMF 检测、拨号器、人形检测、按键命令、设置、报警策略 |
| `firmware/app` | 每次唤醒要做的事（`app.c`）、`main.c` |
| `firmware/port/stm32f4` | 基于 ST HAL 库的 STM32F429 驱动、视频采集（ADC1 + DMA）、HAL 配置、启动代码、链接脚本 |
| `firmware/third_party/cmsis` | ARM CMSIS 和 ST 器件头文件（Apache-2.0 / BSD） |
| `firmware/third_party/stm32f4xx_hal_driver` | ST 的 STM32F4 HAL 库 v1.8.6，只包含固件用到的模块（BSD-3-Clause） |
| `tests/host` | PC 端测试，模拟了住宅、交换机、手机和模拟摄像头（PAL / NTSC 视频信号） |
| `tests/target` | 用 zig 构建固件（无需 Keil） |
| `android` | Android 应用（Java，不依赖任何库）和 `build_offline.ps1` |
| `hardware` | `pin_map.csv`、`bom.csv` |
| `hardware/pcb` | 用于 Altium Designer 15 的原理图和已布局的电路板（通过 EAGLE XML 导入）、网表、电路板图片、成品示意图：[docs/11_pcb_altium.zh-CN.md](docs/11_pcb_altium.zh-CN.md) |
| `docs` | 各篇指南（均有英文和中文版） |
| `docs/datasheets` | 26 份数据手册 / 手册（PDF），以及带页码的 `FACTS.md` |
| `docs/standards` | ITU-T 和 ETSI 电话标准、ITU-R BT.1700 / SMPTE 170M 视频标准（PDF）、Android 参考页面（HTML + 文本） |
| `tools` | 辅助脚本（离线工具包、ELF 大小、PCB 生成器 `tools/pcb`） |

## <a id="quick-start"></a>快速上手

1. 阅读 [docs/01_system_overview.zh-CN.md](docs/01_system_overview.zh-CN.md) 和 [docs/02_how_it_stays_out_of_the_way.zh-CN.md](docs/02_how_it_stays_out_of_the_way.zh-CN.md)。
2. 在联网时执行一次：`tools\offline\fetch_offline_kit.ps1`（Python wheel 包、Keil 支持包、JDK 和 Android 构建工具）。之后一切都可离线进行。
3. PC 测试：`powershell -ExecutionPolicy Bypass -File tests\host\build.ps1`（预期结果：`95 passed, 0 failed`）。
4. 固件：`powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1`，然后用 ST-Link 烧录 `build\fw\lineguard_f429.hex`，或者使用 Keil（[docs/08_build_offline.zh-CN.md](docs/08_build_offline.zh-CN.md)）。
5. 应用：`android\build_offline.ps1 -Jdk ... -BuildTools ... -Platform ...`，然后安装 `android\build\lineguard.apk`。
6. 逐个模块地搭建并调通硬件：[docs/07_bring_up_and_testing.zh-CN.md](docs/07_bring_up_and_testing.zh-CN.md)。
7. 日常使用：[docs/03_user_guide.zh-CN.md](docs/03_user_guide.zh-CN.md)。

## <a id="status-2026-12-22-be-honest-about-what-is-proven"></a>现状（2026-12-22）：如实说明哪些已经验证

| 项目 | 状态 |
|---|---|
| PC 测试（中国/德国/美国/英国节奏的信号音、DTMF、拨号规则、PAL/NTSC 模拟视频解码、视觉、按键命令、设置、策略、14 个整屋场景） | **95 / 95 通过** |
| STM32F429 固件构建（zig/clang，`-Wall -Wextra -Werror`） | **可以构建**：Flash 36 KB（含 ST HAL），RAM 139 KB（其中 66 KB 为视频缓冲区） |
| Android 应用构建（离线脚本，JDK 17，build-tools 34）及其解码器测试 | **可以构建，15 / 15 通过** |
| 固件在真实硬件上运行 | **尚未运行。** 从未烧录到电路板上 |
| 硬件 | **尚未制作。** 各参数取自数据手册；见 [docs/10_unconfirmed.zh-CN.md](docs/10_unconfirmed.zh-CN.md) |
| PCB | 原理图和电路板已生成并检查（0 个问题，电话线最小安全间距 3.18 mm）；**尚未布线，尚未在 Altium 中打开**（[docs/11_pcb_altium.zh-CN.md](docs/11_pcb_altium.zh-CN.md)） |
| 应用在真实手机上运行 | **尚未安装到手机上** |

所有尚未验证的内容都列在
[docs/10_unconfirmed.zh-CN.md](docs/10_unconfirmed.zh-CN.md) 中，并附有核实方法。

## <a id="safety-and-law"></a>安全与法规

电话线上有最高约 60 V 的直流电压和约 90 V 的交流振铃电压，还可能出现
雷击浪涌。所有接触电话线的部件都与电子电路隔离（继电器、光耦、
1500 V 隔离变压器），并加有保护（PTC 自恢复保险丝、浪涌保护晶闸管）。
电话线插着时不要在线路侧进行操作。各国关于将自制设备接入公用电话网的规定
各不相同；这是一个个人项目，不是经过认证的产品。请阅读 [docs/04_telephone_interface.zh-CN.md](docs/04_telephone_interface.zh-CN.md) §1。
