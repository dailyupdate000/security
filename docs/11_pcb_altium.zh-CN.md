[English](11_pcb_altium.md) | **简体中文**

# <a id="11-pcb-for-altium-designer-15"></a>11. 用于 Altium Designer 15 的电路板（PCB）

[04](04_telephone_interface.zh-CN.md) 和 [06](06_hardware.zh-CN.md) 中的电路，做成了
原理图和已完成布局的电路板，可直接导入 Altium Designer 15。

![电路板顶视图](../hardware/pcb/lineguard_board.svg)

![成品设备（示意图）](../hardware/pcb/lineguard_product.svg)

## <a id="111-what-is-in-hardwarepcb"></a>11.1 `hardware/pcb` 中有什么

| 文件 | 内容 |
|---|---|
| `lineguard.sch` | 原理图，EAGLE 6.4 XML。一张图纸，每个功能块占一列（线路入口、振铃检测器、线路空闲检测、摘挂机、设置环路、音频、继电器驱动、MCU、电源、升压、摄像头、唤醒）。引脚通过网络标号相连 |
| `lineguard.brd` | 电路板，EAGLE 6.4 XML：170 x 120 mm 外框，全部 129 个元件已布局，全部 83 个网络以连接线（飞线）表示。**尚未布线** |
| `lineguard.net` | 同样的连接关系，以 Protel 网表形式给出，用于在 Altium 中交叉核对 |
| `lineguard_board.svg` | 已布局电路板的图片（见上） |
| `lineguard_product.svg` | 成品设备的示意图（见上）。这是插图，不是照片 |
| `check_report.txt` | 生成器检查的结果 |

以上文件全部由 `tools/pcb/gen_pcb.py` 生成，依据是一份电路描述
（`tools/pcb/pcb_design.py`）、封装（`tools/pcb/pcb_lib.py`）以及从数据手册中读出的
引脚编号（`tools/pcb/datasheet_pins.json`，附页码）。要修改电路板，请修改这些文件，然后运行：

```
python tools\pcb\gen_pcb.py
```

它只需要 Python 3.8 或更新版本，不需要其他任何包，并且可以离线运行。

**为什么用 EAGLE 文件？** Altium 自己的 `.SchDoc` / `.PcbDoc` 文件是封闭的二进制格式。
Altium Designer 的 Import Wizard（导入向导）可以读取 EAGLE 6.4（或更新版本）的 XML 设计，
这是一种结构公开的纯文本格式。这样无需手工抄录 350 个连接，就能在 Altium 中得到真正的
原理图和电路板。

## <a id="112-importing-into-altium-designer-15"></a>11.2 导入 Altium Designer 15

1. **File » Import Wizard » Next**（文件 » 导入向导 » 下一步）。选择 **EAGLE Projects and Designs**（EAGLE 工程和设计）。
2. 从 `hardware/pcb` 中添加 `lineguard.sch` 和 `lineguard.brd`。让向导新建一个 PCB 工程
   和一个集成库。
3. 完成后，工程中包含一个 SchDoc、一个 PcbDoc，以及含有全部符号和封装的库。
4. **Project » Compile PCB Project**（工程 » 编译 PCB 工程）。除了标为未使用的引脚
   （U1 上的 `IO_n`、BAT54 的 `NC_PIN`、K1/K2 空着的常闭触点、T1 的定位引脚、RJ11 的外侧引脚和定位柱）
   之外，不应出现引脚未连接的错误。
5. 交叉核对：把 `lineguard.net` 加入工程，然后执行 **Project » Show
   Differences**（工程 » 显示差异），将网表与 PcbDoc 比较。应当没有任何差异。

尚未在 Altium Designer 15 中实际测试（这里没有安装）。生成器会检查文件的一致性
（第 11.5 节），但如果你所用版本的向导中没有 EAGLE 选项，或拒绝某个文件，请记下提示信息。
这些 EAGLE 文件也能在 Autodesk EAGLE 和 KiCad（免费）中打开，借此可以判断问题出在文件
还是出在导入器。

## <a id="113-board-overview"></a>11.3 电路板概览

| 项目 | 数值 |
|---|---|
| 尺寸 | 170 x 120 mm，2 层，四角各有 1 个 M3 孔（共 4 x M3） |
| MCU | STM32F429VIT6（LQFP-100）直接焊在电路板上，带有自己的去耦电容、VCAP 电容、BOOT0 电阻、NRST 电容和 32.768 kHz 晶振（DS9405 Table 19 p97、Figure 22 p92、p106、p121）。不需要核心板 |
| 左侧部分（图中棕色） | **电话线侧**：RJ11 插座、PTC 保险丝、浪涌晶闸管、整流桥、保持电路、振铃检测器、薄膜电容 |
| x = 58 mm 处的虚线 | **隔离线。** 只有继电器、光耦和线路变压器跨越它：线路引脚在左，低压引脚在右 |
| 右侧部分 | 低压侧：MCU、电源、运放、升压模块、摄像头输入、PIR、按键、SWD 插针 |
| 顶部 | 18650 电池座 |
| 右边缘 | 黄色 RCA 视频输入（J4），通往摄像头的 12 V DC 插座（J6） |
| 下边缘 | SWD/调试插针（J5）、SETUP 按键（S1）、LED（D30）、PIR（U9）、布防开关插针（S2） |
| 模块 | TP4056 充电模块和两个 MT3608 升压模块插在排针上（常见模块尺寸；请核对你手上的模块） |

**为电路板所做的修改**（`hardware/bom.csv` 中也已修改）：

- **K1 和 K2 现在改用 HK19F**（DPDT，两组触点并联），与 K3 相同。在较小的 HK4100F 上，
  线圈引脚距一个触点引脚只有 2.54 mm（HK4100F 规格书 p7），铜皮间隙只剩约 1 mm。
  这无法满足 [04](04_telephone_interface.zh-CN.md) §4.1 中 3 mm 的线路安全间距。HK19F
  的线圈与触点之间相距 7.62 mm（HK19F 规格书 p7），隔离耐压 1000 VAC（p.2）。
- **R62 现在为 1 W。** 在设置模式下拿起听筒时，它流过约 40 mA 电流：
  0.04² x 390 ≈ 0.62 W，对 1/2 W 电阻来说太大。
- **为 MCU 新增的元件：** C50（NRST）、C51/C52 2.2 µF（VCAP）、C53/C54
  （VDDA/VREF+）、C55 4.7 µF 以及 C70-C75（每个 VDD 引脚一个 100 nF）、R80（BOOT0）、
  Y1 32.768 kHz CL 6 pF 及 C62/C63 6.8 pF。另有 C32，运放处的 100 nF。
- **文档中未定的选择：** C23 为 1.65 V 偏置去耦；C24 把 DAC 缓冲器耦合到 R55，
  因此不会有直流流入变压器。

## <a id="114-before-routing-rules-to-set-in-altium"></a>11.4 布线之前：在 Altium 中设置的规则

生成器给出三个网络类：`LINE`（所有接触电话线的网络）、`POWER`（电池、3V3、12 V、24 V、
红外 LED）以及其余网络。

| 规则（Design » Rules，设计 » 规则） | 数值 |
|---|---|
| 安全间距（Clearance），`InNetClass('LINE')` 与其他所有对象之间 | **3 mm**（[04](04_telephone_interface.zh-CN.md) §4.1）。两个 LINE 网络之间 1 mm 即可 |
| 线宽（Width），`LINE` | 0.6 mm（环路电流最高 60 mA，还有浪涌脉冲） |
| 线宽（Width），`POWER` | 0.8 mm（摄像头升压从电池吸取约 0.6 A） |
| 线宽（Width），其他 | 0.25 mm |
| 敷铜（Polygon pour） | 底层敷 GND，**只在隔离线右侧**。电话线侧不敷铜 |
| 禁止布线区（Keep-out） | 低压侧的任何走线都不得布到虚线左侧，任何线路网络也不得布到虚线右侧。例外：K3 的常开触点（设置环路，`SETUP_T` 和 `GND`）位于 K3 的左端。请把它们直接引回右侧，并与线路焊盘保持 3 mm 距离 |

布线提示：

- 先布电话线侧：J1 → F1/F2 → D1 → 继电器触点，走线要短而宽。
- 让 R74/C42/R75/C43 靠近 PA6（它们就放在 U1 下方、第 31 脚处）。C43
  必须紧挨引脚本身（[06](06_hardware.zh-CN.md) §6.5）。
- 布线时把 C70-C75 移到各自的 VDD 引脚（11、19、28、50、75、100）旁边，把 C51/C52
  移到 VCAP_1（49）和 VCAP_2（73）旁。让 Y1 和 C62/C63 距第 8、9 脚不超过几毫米，
  周围用 GND 包围。
- 摄像头的 12 V（J6）和红外 LED 电流最大：从升压模块引出宽走线。

## <a id="115-what-was-checked-and-what-was-not"></a>11.5 已检查和未检查的内容

由 `gen_pcb.py` 检查（结果见 `check_report.txt`），并由一个独立的程序读取两个 XML 文件
进行检查：

- 每个元件的每个引脚都有焊盘，每个网络至少有 2 个焊盘，没有焊盘同时属于两个网络；
- MCU 引脚和网络与 `hardware/pin_map.csv`（固件的引脚规划）一致；
- 电路板上的元件与 `hardware/bom.csv` 一致；
- 没有两个元件互相重叠，所有元件都在电路板范围内；
- **电话线侧铜皮与低压侧铜皮之间的最小间隙为
  3.18 mm**（K3，常闭触点焊盘到常开触点焊盘）。要求：3 mm；
- EAGLE 文件中的每个引用（元件、符号、引脚、封装、焊盘）都能解析。结果：129 个元件、
  83 个网络、350 个连接、0 个错误。

未检查：

- **导入 Altium Designer 15** 本身（第 11.2 节）。
- **布线。** 电路板只做了布局，尚未布线。布局是初稿；布线时预计需要移动元件。
- `pcb_lib.py` 中标为“common”（通用）的封装：RJ11、RCA 和 DC 插座、18650 电池座、
  TP4056 和 MT3608 模块、轻触开关。它们的尺寸因厂家而异：**订购电路板之前，请逐一
  与你手上的实物核对。**
- HK19F：数据手册的图纸没有说明是否为底视图。这里按底视图处理，与 HK4100F 规格书相同。
  如果猜错，继电器将装不上（引脚排列不对称），因此请用实物核对。
- TY-305P：绕组引脚（2、3、6、7）按图纸放置。未使用的定位引脚（1、4、5、8）
  给了 2.8 mm 的孔，因为图纸中它们的确切偏移不清楚。
- 另见 [10_unconfirmed.zh-CN.md](10_unconfirmed.zh-CN.md) §10.5。
