[English](README.md) | **简体中文**

# <a id="lineguard-offline-datasheet-library"></a>LineGuard 离线数据手册库

本文件夹中的所有文件都是真实的 PDF 文档，均已下载一次并保存在此处，以便项目可以离线开发。每个文件都经过检查：文件以 `%PDF` 开头，可以用 `pypdf` 打开，其页数列于下表。`SHA256SUMS` 保存了每个文件的校验和。如需校验，请在 Git Bash 中运行 `sha256sum -c SHA256SUMS`。

我们从这些 PDF 中提取的事实（附页码）见 [FACTS.zh-CN.md](FACTS.zh-CN.md)。

"Manufacturer"（制造商）表示文件来自制造商自己的网站。"Mirror"（镜像）表示制造商不提供该文件（或阻止下载），因此从其他网站获取了制造商原始文档的副本，表中注明了具体网站。镜像副本仍是制造商的文档，但其版本可能比制造商当前的版本旧。

注意：部分文件（DW01x、MCP6002）带有 PDF "owner password"（所有者密码）。它们在任何阅读器中都无需密码即可正常打开，且可以打印和复制文本。

## <a id="1-microcontroller-and-battery"></a>1. 微控制器与电池

| 文件 | 页数 | 内容 | 发布方 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| STM32F429_datasheet.pdf | 240 | STM32F427xx/STM32F429xx 数据手册（引脚、复用功能、电气特性） | STMicroelectronics DS9405 Rev 14 | 制造商（st.com），复制自 battery-guardian 项目 |
| RM0090_STM32F429_reference_manual.pdf | 1743（印刷页码 1/1741 …） | STM32F405/415/407/417/427/437/429/439 参考手册（寄存器） | STMicroelectronics RM0090 Rev 23 | 制造商（st.com），复制自 battery-guardian 项目 |
| Samsung_INR18650-35E_spec.pdf | 19 | 三星 18650 锂离子电芯，3500 mAh 级 | Samsung SDI，规格书 INR18650-35E Ver. 1.1（2015 年 7 月 9 日） | 镜像（orbtronic.com），复制自 battery-guardian 项目 |

## <a id="2-camera-and-motion-sensor"></a>2. 摄像头与运动传感器

| 文件 | 页数 | 内容 | 发布方 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| AM312_PIR_datasheet.pdf | 6 | AM312 数字热释电（PIR）传感器手册 | 南阳森霸光电股份有限公司（Nanyang Senba Optical & Electronic Co.，nysenba.com），"Sensor Manual"（传感器手册） | 镜像（image.micros.com.pl） |
| （模拟摄像头） | – | 任何带复合视频（CVBS，"AV"）输出的廉价监控 / FPV 摄像头。这类产品没有有用的数据手册；信号由 ITU-R BT.1700 和 SMPTE 170M 规定，已保存在 `docs/standards` 中 | – | – |

## <a id="3-power-supply"></a>3. 电源

| 文件 | 页数 | 内容 | 发布方 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| HT73xx_LDO_datasheet.pdf | 9 | HT73xx 系列低功耗 LDO（含 HT7333，3.3 V） | Holtek（合泰），Rev. 1.60，2018 年 8 月 4 日 | 镜像（static.chipdip.ru） |
| TP4056_datasheet.pdf | 3 | TP4056 1 A 独立式线性锂离子电池充电器（英文版） | NanJing Top Power ASIC Corp.（南京拓微集成电路） | 镜像（SparkFun CDN） |
| DW01x_DW01A_datasheet.pdf | 19 | DW01x 单节锂离子/锂聚合物电池保护 IC（含 DW01A-G） | Fortune Semiconductor（富晶半导体），DW01x-DS-17_EN，Rev. 1.7（封面写的是 "REV. 1.77"（版本 1.77）），2014 年 5 月 | 镜像（atta.szlcsc.com = 立创商城 LCSC） |
| MT3608_datasheet.pdf | 7 | MT3608 1.2 MHz 2 A 升压转换器 | Aerosemi Technology | 镜像（olimex.com） |
| AO3401A_datasheet.pdf | 5 | AO3401A 30 V P 沟道 MOSFET | Alpha & Omega Semiconductor（AOS） | 制造商（aosmd.com） |
| AO3400A_datasheet.pdf | 5 | AO3400A 30 V N 沟道 MOSFET | Alpha & Omega Semiconductor（AOS） | 制造商（aosmd.com） |

## <a id="4-telephone-line-interface"></a>4. 电话线路接口

| 文件 | 页数 | 内容 | 发布方 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| HK4100F_relay_spec.pdf | 7 | HK4100F 单刀双掷（1C）超小型继电器，线圈 3–24 V（中英双语规格书） | 宁波汇科新时代电器有限公司（Ningbo Huike New Era Electrical Appliances Co.） | 镜像（atta.szlcsc.com = 立创商城 LCSC） |
| HK19F_relay_spec.pdf | 7 | HK19F 双刀双掷（2C）信号继电器，线圈 3–24 V（中英双语规格书） | 宁波汇科新时代电器有限公司（Ningbo Huike New Era Electrical Appliances Co.） | 镜像（atta.szlcsc.com = 立创商城 LCSC） |
| PC817_datasheet.pdf | 14 | PC817XxNSZ1B 系列直流输入光电晶体管光耦 | Sharp（夏普），Sheet No. OP18002EN，2018 年 1 月 15 日 | 制造商（global.sharp） |
| PC814_datasheet.pdf | 12 | PC814X 交流输入（双向 LED）光电晶体管光耦，扫描版规格书 | Sharp（夏普），规格书 ED-96197XB，1998 年 1 月 23 日 | 镜像（hobbielektronika.hu）。夏普已不再发布该文档（器件较老）。这是扫描件，大部分文字无法搜索。 |
| MB6S_datasheet.pdf | 5 | MB2S/MB4S/MB6S 0.5 A 微型桥式整流器 | Vishay General Semiconductor，文档 88661，rev. 31-Oct-2025 | 制造商（vishay.com） |
| BAT54_datasheet.pdf | 6 | BAT54L 肖特基势垒二极管 | onsemi（安森美），BAT54LT1/D Rev. 18，2024 年 11 月 | 制造商（onsemi.com） |
| 1N4148_datasheet.pdf | 4 | 1N4148 小信号快速开关二极管 | Vishay，文档 81857 Rev. 1.6，07-Nov-2024 | 制造商（vishay.com） |
| BZX55_datasheet.pdf | 6 | BZX55 系列 500 mW 稳压二极管 | Vishay，文档 85604 Rev. 2.0，07-Nov-2024 | 制造商（vishay.com） |
| BZX79_datasheet.pdf | 6 | BZX79C2V4–BZX79C18 500 mW 稳压二极管 | onsemi（安森美），BZX79C2V4/D Rev. 5，2023 年 12 月 | 制造商（onsemi.com） |
| MJE340_datasheet.pdf | 6 | MJE340 300 V NPN 中功率晶体管 | onsemi（安森美），MJE340/D Rev. 15，2026 年 4 月 | 制造商（onsemi.com） |
| MCP6002_datasheet.pdf | 50 | MCP6001/1R/1U/2/4 1 MHz 低功耗轨到轨运算放大器 | Microchip，DS20001733L | 制造商（microchip.com） |
| P3100SB_SIDACtor_datasheet.pdf | 5 | Pxxx0SxL SIDACtor 保护晶闸管，DO-214AA（列有 P3100SBLRP） | Littelfuse，修订于 02/23/17 | 镜像（farnell.com）。littelfuse.com 阻止了自动下载。 |
| TRF250-120_PTC_spec.pdf | 2 | TRF250-120 PolySwitch 电信用 PTC，保持电流 0.12 A，额定 250 V | Littelfuse，SCD26212 Rev G，2016 年 7 月 26 日 | 镜像（cdn.components.ru） |
| TY-305P_line_transformer.pdf | 1 | TY-305P 600 Ω : 600 Ω 数据/话音耦合变压器，允许 100 mA 直流 | Triad Magnetics，发布于 2019 年 5 月 31 日 | 制造商（triadmagnetics.com） |
| TY-307P_line_transformer.pdf | 1 | TY-307P 600 Ω : 600 Ω 数据/话音耦合变压器，不允许直流（需串联电容使用） | Triad Magnetics，发布于 2019 年 5 月 31 日 | 制造商（triadmagnetics.com） |

## <a id="5-illumination"></a>5. 照明

| 文件 | 页数 | 内容 | 发布方 / 文档编号 / 版本 | 来源 |
|---|---|---|---|---|
| TSHG6200_IR_LED_datasheet.pdf | 5 | TSHG6200 850 nm、5 mm（T-1¾）高速红外发光二极管 | Vishay，文档 81078 Rev. 2.1，17-Mar-2025 | 制造商（vishay.com） |

## <a id="documents-we-could-not-get-and-what-we-used-instead"></a>未能获取的文档及替代方案

| 需要的文档 | 情况 | 替代使用 |
|---|---|---|
| Bourns SM-LP-5001 600:600 Ω 变压器 | bourns.com 返回的是 HTML 页面而不是 PDF | Triad TY-305P 和 TY-307P（制造商 PDF） |
| Everlight（亿光）IR333 850 nm LED | 未找到真实的 PDF | Vishay TSHG6200（制造商 PDF） |
| Littelfuse TR600-150（600 V PTC） | 找到 TRF250-120 后未再继续搜索 | TRF250-120 规格书（镜像） |
| 夏普官网上的 Sharp PC814 | global.sharp 上已不再提供（器件较老） | Sharp 规格书 ED-96197XB 扫描件（镜像） |
| littelfuse.com 上的 Littelfuse P3100SB | 网站向下载程序返回 HTTP 403 / HTML | 来自 Farnell 的 Littelfuse Pxxx0SxL 数据手册副本 |
| holtek.com 上的 Holtek HT73xx | 未找到直接的 PDF 链接 | Holtek Rev. 1.60 副本（镜像） |
| Songle（松乐）SRD-03VDC-SL-C | 不需要：两款汇科继电器均已找到 | 无 |

其他已下载但最终未收录的镜像文件（它们与上述文件重复或为旧版本）：OV7670 数据手册 v1.01（2005）、HT73xx-1 和 HT73xx-7 变体数据手册、来自 chipdip 的汇科 HK4100F 数据手册、Ever-way HK19F 数据手册、Littelfuse 电信 PTC 产品目录、Vishay MB6S 2013 年版本，以及 Songle SRD 规格书。
