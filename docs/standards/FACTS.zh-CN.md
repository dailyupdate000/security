[English](FACTS.md) | **简体中文**

# <a id="facts-extracted-from-the-saved-documents"></a>从已保存文档中提取的事实

所有数值均来自已保存 PDF 的 pypdf 文本，或来自已保存的 HTML 页面。
"p.N"（第 N 页）= 从 1 开始计数的 PDF 页码索引（与 `.txt` 文件中的 `=====PAGE N=====` 标记一致）。
对于 HTML 页面，"Where"（出处）一栏给出的是章节标题。引号内的文字为原文照录。
我本人的计算或评注放在 [方括号] 中。"not found"（未找到）表示该项不在提取出的文本中。

## <a id="1-itu-t-q23-111988--itu-t_q23_1988_dtmf_push-button_setspdf"></a>1. ITU-T Q.23 (11/1988) — `ITU-T_Q.23_1988_DTMF_push-button_sets.pdf`

| 项目 | 数值 | 出处 |
|---|---|---|
| 编码结构 | "two frequencies emitted simultaneously when a button is pressed … 10 decimal digits and 6 reserve signals, making 16 signals in all … a code known as the "2 (1/4) code""（按下按键时同时发出两个频率……10 个十进制数字和 6 个备用信号，共 16 个信号……一种称为 "2 (1/4) code"（"2 (1/4) 码"）的编码） | p.4, §5 |
| 低频组 | "697, 770, 852, 941 Hz"（697、770、852、941 Hz） | p.4, §6 |
| 高频组 | "1209, 1336, 1477 and 1633 Hz"（1209、1336、1477 和 1633 Hz） | p.4, §6 |
| 按键分配 | "appears in Figure 1/Q.23"（见图 1/Q.23）——该图为绘图；在提取文本中 **未找到**。以文本形式给出的相同分配见：ETSI ES 203 021-3 Table 6（见下文 §5，p.17） | p.4 |
| 发送频率容差 | "each transmitted frequency must be within ± 1.8% of the nominal frequency"（每个发送频率必须在标称频率的 ± 1.8% 以内） | p.4, §7.1 |
| 失真 | "total distortion products … must be at least 20 dB below the fundamental frequencies"（总失真产物……必须比基频至少低 20 dB） | p.4, §7.2 |
| 发送电平 | 未标准化："not practicable to specify a standardization of the levels … depend essentially on national transmission plans"（规定电平的标准化不可行……电平主要取决于各国的传输规划） | p.4, §8 |

## <a id="2-itu-t-q24-111988--itu-t_q24_1988_mfpb_signal_receptionpdf"></a>2. ITU-T Q.24 (11/1988) — `ITU-T_Q.24_1988_MFPB_signal_reception.pdf`

正文只给出原则（p.3–4）。具体数值在附件 A 的 Table A-1/Q.24（p.5）中，
各列为：NTT | AT&T | 丹麦主管部门 (a) | 澳大利亚 | 巴西。
**没有中国列。本文档中不存在中国国家主管部门的表格条目。**

| 项目 | 数值 | 出处 |
|---|---|---|
| 校验规则 | "one and only one frequency from the high group and one and only one from the low group"（高频组中有且仅有一个频率，低频组中有且仅有一个频率） | p.3, §2.2 |
| 频率容差，应动作 | NTT ≤ 1.8 % · AT&T ≤ 1.5 % · 丹麦 ≤ (1.5 % + 2 Hz) · 澳大利亚 ≤ (1.5 % + 4 Hz) · 巴西 ≤ 1.8 % | p.5, Table A-1 |
| 频率容差，不应动作 | 提取到的行："≥ 3.0% ≥ 3.5% ≥ 7% ≥ 3%"——5 列只有 4 个值，因此在文本提取中列的对应关系不明确 [需目视核对 PDF 表格] | p.5, Table A-1 |
| 每个频率的功率电平，应动作 | NTT −3 至 −24 dBm · AT&T 0 至 −25 dBm · 丹麦 (A + 25) 至 A dBm · 澳大利亚 −5 至 −27 dBm · 巴西 −3 至 −25 dBm | p.5 |
| 功率电平，不应动作 | NTT 最大 −29 dBm · AT&T 最大 −55 dBm · 丹麦 最大 (A − 9) dBm (A = −27) · 澳大利亚 最大 −30 dBm · 巴西 最大 −50 dBm。注 a)："Values of A range from -22 to -30 to suit national conditions"（A 的取值范围为 -22 至 -30，以适应各国情况） | p.5 |
| 电平差（两个频率之间的电平差，twist） | NTT 最大 5 dB · AT&T +4 dB 至 −8 dB（注 b："high group … up to 4 dB more or 8 dB less than the low group"（高频组……比低频组最多高 4 dB 或低 8 dB）） · 丹麦 最大 6 dB · 澳大利亚 最大 10 dB · 巴西 最大 9 dB | p.5 |
| 信号持续时间，应动作 | 最小 40 ms（全部五列） | p.5 |
| 信号持续时间，不应动作 | NTT 最大 24 ms · AT&T 23 ms · 丹麦 20 ms · 澳大利亚 25 ms · 巴西 20 ms | p.5 |
| 间隔持续时间 | NTT 最小 30 ms · AT&T 40 ms · 丹麦 40 ms · 澳大利亚 70 ms · 巴西 30 ms | p.5 |
| 信号中断（被桥接） | NTT 最大 10 ms（模拟接收器） · AT&T 10 ms · 丹麦 20 ms · 澳大利亚 12 ms · 巴西 10 ms | p.5 |
| 信令速度 | NTT 最小 120 ms/digit · AT&T 93 · 丹麦 100 · 澳大利亚 125 · 巴西 120 | p.5 |
| 回波 | "Should tolerate echos delayed up to 20 ms and at least 10 dB down"（应能容忍延迟最多 20 ms 且至少低 10 dB 的回波） | p.5 |
| 欧洲取值 | 丹麦列；注 a)："Same characteristics are used by several European Administrations"（若干欧洲主管部门采用相同的特性） | p.5 |

## <a id="3-itu-t-e180q35-031998--itu-t_e180_1998_tonespdf"></a>3. ITU-T E.180/Q.35 (03/1998) — `ITU-T_E.180_1998_tones.pdf`

| 项目 | 数值 | 出处 |
|---|---|---|
| 各国取值 | 脚注 1："See Supplement No. 2 at the end of the Blue Book, Fascicle II.2, for particular values of tone cadences and frequencies in actual use."（实际使用的信号音节奏和频率的具体取值，见蓝皮书 Fascicle II.2 末尾的 Supplement No. 2。） | p.9 |
| 信号音电平（国际） | "nominal value of –10 dBm0 … not more than –5 dBm0 nor less than –15 dBm0"（标称值 –10 dBm0……不高于 –5 dBm0，也不低于 –15 dBm0） | p.9, §2 |
| 线路上的拨号音电平 | "normally in the range of –10 dBm ± 5 dB"（通常在 –10 dBm ± 5 dB 范围内） | p.9, §2 |
| 拨号音 | "should be a continuous tone"（应为连续音）；新的单频拨号音：425 Hz | p.11, §4.1, §4.3 |
| 回铃音节奏 | "tone period … from 0.67 to 1.5 seconds. For existing exchanges, the accepted upper limit for the tone period is 2.5 seconds."（音持续期……0.67 至 1.5 秒。对于现有交换机，可接受的音持续期上限为 2.5 秒。）静默期 "3 to 5 seconds … accepted upper limit is 6 seconds."（3 至 5 秒……可接受的上限为 6 秒。） | p.11, §5.1 |
| 回铃音频率 | 推荐 400–450 Hz；可接受 340–500 Hz；可用 16–100 Hz 调制 | p.11, §5.3 |
| 忙音 / 拥塞音节奏 | "total duration of a complete cycle (tone period E + silent period S) should be between 300 and 1100 milliseconds."（一个完整周期（音持续期 E + 静默期 S）的总时长应在 300 至 1100 毫秒之间。）E/S 为 0.67–1.5；可接受 E ≥ S − 500 ms；音 ≥ 100 ms | p.12, §6.1 |
| 忙音与拥塞音的区别 | "the busy tone should have a slower cadence than the congestion tone"（忙音的节奏应比拥塞音慢） | p.13, §6.3 |
| 忙音/拥塞音频率 | 推荐 400–450 Hz；可接受 340–500 Hz；新：425 Hz | p.13, §6.4 |
| 频率容差 | "a working frequency tolerance of ± 1% should be met"（应满足 ± 1% 的工作频率容差） | p.16 |

## <a id="4-national-tones--itu-t_ob955_annex_2010_national_tones_e180pdf"></a>4. 各国信号音 — `ITU-T_OB955_Annex_2010_national_tones_E.180.pdf`

ITU 业务公报第 955 期（2010 年 5 月 1 日）的附件。符号说明（p.33）：`f1×f2` = f1
被 f2 调制；`f1+f2` = 两个音同时发出；`f1/f2` = f1 之后接 f2；`f1//f2` =
不同交换机使用 f1 或 f2。节奏 "on off"（通 断）以秒为单位。

### <a id="41-requested-countries"></a>4.1 所需国家

| 国家 | 拨号音 | 回铃音（ringback） | 忙音 | 拥塞音 | 出处 |
|---|---|---|---|---|---|
| 中国 | 450 Hz 连续 | 450 Hz, 1.0 on 4.0 off | 450 Hz, 0.35 on 0.35 off | 450 Hz, 0.7 on 0.7 off | p.8 |
| 美国 | 600×120//600×133//600×140//600×160//350+440，连续 | 420×40//500×40//440+480, 2.0 on 4.0 off | 600×120//…//480+620, 0.5 on 0.5 off | 未以 "congestion"（拥塞音）列出；"Re-order tone"（重拨提示音）600×120//…//480+620, 0.3 on 0.2 off | p.29 |
| 英国 | 50//350+440 连续 | 400+450//400×25//400×16 2/3, 0.4 on 0.2 off 0.4 on 2.0 off | 400, 0.375 on 0.375 off | 400, 0.4 on 0.35 off 0.225 on 0.525 off | p.29 |
| 德国 | 425 连续 | 425, 1.0 on 4.0 off | 425, 0.48 on 0.48 off | 425, 0.24 on 0.24 off | p.12 |
| 法国 | 440 连续 | 440, 1.5 on 3.5 off | 440, 0.5 on 0.5 off | 未找到（未列出） | p.11 |
| 印度 | 400×25 连续 | I（本地）：400×25, 0.4 on 0.2 off 0.4 on 2.0 off（印作 "2..0"）；II（NSD/ISD）：400×25, 1.0 on 2.0 off | 400, 0.75 on 0.75 off | 400, 0.25 on 0.25 off | p.14 |
| 日本 | I：400 连续（II pabx：0.25/0.25；III：断续音） | I：400×(15~20), 1.0 on 2.0 off；II pabx：400×20, 1.0 on 2.0 off | 400, 0.5 on 0.5 off（注 3：PABX 亦同） | 未找到（未列出） | p.15 |

### <a id="42-countries-that-break-the-classifier-assumption"></a>4.2 违反分类器假设的国家

假设：忙音 = 通 ≤ 0.9 s 且断 ≤ 0.9 s；回铃音 = 断 ≥ 2 s；并要求：回铃音
通 < 0.8 s。先用脚本在全文中查找，再逐一人工核对。

| 问题 | 国家（节奏） | 出处 |
|---|---|---|
| 回铃音为双脉冲 "0.4 on 0.2 off 0.4 on 2.0 off"（脉冲 0.4 s < 0.8 s；其中 0.4/0.2 部分看起来像快节奏音） | 英国、印度（本地）、澳大利亚、爱尔兰、直布罗陀、泽西岛、巴林、博茨瓦纳、柬埔寨、古巴 (IV)、斐济、基里巴斯、马来西亚 (I)、马尔代夫、纳米比亚、瑙鲁 (pabx)、新西兰 (I)、阿曼、巴布亚新几内亚、卡塔尔 (II)、圣文森特、塞舌尔、南非、坦桑尼亚 (II)、乌干达 (II)、阿拉伯联合酋长国；变体：阿森松岛 0.384/0.192/0.384/2.016、不丹 …2.6 off、多米尼加共和国 …2.2 off、香港 …3.0 off、斯威士兰 …4.0 off、卡塔尔 (I) 0.38/0.25/0.38/2.0、圣卢西亚 0.375/0.25/0.375/2.0 | p.4–29 |
| 回铃音仅印作 "0.4 on 0.2 off"（无长间隔；通 < 0.8 且断 < 2） | 海峡群岛：根西岛 (p.7)、库克群岛 (p.8)、福克兰群岛 (p.11)、几内亚 (p.13)、圣赫勒拿 (p.23)、所罗门群岛 (p.25)、萨摩亚 (p.24)、托克劳 (p.27)、乌干达 III (p.28)；文莱 "0.4 on 0.2 off 0.4 on 0.2 off" (p.6) | 见所列 |
| 其他短回铃音 | 秘鲁 425 Hz, 0.15 on 0.30 off (p.22)；肯尼亚 0.67 on 3.0 off 1.5 on 5.0 off (p.15)；土库曼斯坦 25 Hz 0.4 on 4.0 off (p.28) | 见所列 |
| 回铃音断 < 2 s | 科摩罗 1.71 on 0.05 off (p.8)；埃及 2.0 on 1.0 off (p.10)；苏里南 1.0 on 1.0 off (p.26)；叙利亚 1.0 on 0.5 off (p.27)；新西兰 II（呼叫等待）…0.4 on 1.2 off (p.20) | 见所列 |
| 忙音通 > 0.9 s | 埃及 425×50, 1.0 on 4.0 off (p.10) [看起来像回铃音]；格鲁吉亚 1.0 on 3.0 off (p.12)；伊拉克 1.0 on 1.0 off (p.14)；老挝 1.0/1.0 (p.16)；莱索托 (I) 1.0/1.0 (p.17)；苏丹 1.0/1.0 (p.26)；坦桑尼亚 (I) 1.0/1.0 (p.27) | 见所列 |

[日本和印度 II 的回铃音断 = 恰好 2.0 s，因此规则必须是 "off ≥ 2 s"（断 ≥ 2 s），而不是 "> 2 s"（> 2 s）。]

## <a id="5-etsi-es-203-021-parts-13"></a>5. ETSI ES 203 021（第 1–3 部分）

ZR（参考阻抗）= "270 Ω in series with a parallel combination of 750 Ω and
150 nF"（270 Ω 串联 750 Ω 与 150 nF 的并联组合）（part 3 p.7；part 1 p.7）。测试馈电电压 50 V DC "only a harmonized test
value"（仅是一个协调统一的测试值）（part 3 p.9, §4.2）。

| 项目 | 数值 | 出处 |
|---|---|---|
| 连接器 | RJ11 型 6 触点；线路接在触点 3/4 | Part 1 p.9, §4.2.1 |
| 挂机直流漏电流 | 在 100、50 和 25 V DC 下，电流 "shall not exceed that which would be drawn by a 4 MΩ resistor"（不得超过 4 MΩ 电阻所汲取的电流）（单端子时为 1 MΩ）。[50 V 时 ≤ 12.5 µA；100 V 时 ≤ 25 µA] | Part 3 p.9, §4.4.1 |
| 振铃器阻抗 | 在 25 和 50 Hz 下 "shall not be less than 16 kΩ when tested at 30 V rms"（以 30 V rms 测试时不得小于 16 kΩ）（单端子时为 4 kΩ） | Part 3 p.9–10, §4.4.2.1 |
| 振铃瞬态 | 开始后 1 ms 时 ≤ 25 mA，6 ms 后 ≤ 10 mA | Part 3 p.10, §4.4.2.2 |
| 振铃期间的直流电流 | 25/50 Hz 下 90 V rms，叠加或不叠加 60 V DC："shall be less than 0,6 mA"（应小于 0,6 mA） | Part 3 p.10, §4.4.2.3 |
| 对地电阻（挂机） | 100 V DC 下 ≥ 40 MΩ | Part 3 p.10, §4.4.3 |
| 挂机交流阻抗 | 0.2–4.3 kHz 下 ≥ 40 kΩ；12 和 16 kHz 下 ≥ 5 kΩ | Part 3 p.10, Table 1 |
| 振铃检测 | 必须响应 "30 V rms or higher at 25 Hz and 50 Hz with a cadence of 1 s ON and 5 s OFF"（25 Hz 和 50 Hz 下 30 V rms 或更高、节奏为 1 s 通 5 s 断的振铃信号）；注 3：某些网络 "as low as 24 Vrms"（低至 24 Vrms）；注 4：可能出现最高 16 Vrms 的虚假信号 | Part 3 p.11, §4.5 |
| 网络的振铃电压/频率范围 | 未找到作为网络范围的规定；只有上述测试值（25/50 Hz、30 V、90 V rms） | Part 3 |
| 占线（环路电流上升） | 50 V / 2.8 kΩ 时：30 ms 内 > 15.0 mA，之后至 1200 ms 保持 ≥ 14.6 mA；400 Ω 时：47.2 mA | Part 3 p.13, Table 3 |
| 摘机直流模板（电压不得超过） | A 9.0 V @ 0 mA；B 9.0 V @ 20 mA；C 14.5 V @ 42 mA；D 40.0 V @ 50 mA（各点之间为直线） | Part 3 p.15, Table 5 |
| 环路范围 | "50 V DC in series with a resistor within the range of 2 800 Ω to 400 Ω"（50 V DC 串联一个阻值在 2 800 Ω 至 400 Ω 范围内的电阻）[环路电流 ≈ 15–47 mA] | Part 3 p.15, §4.7 |
| 摘机回波损耗 | 相对 ZR ≥ 8 dB（300–4000 Hz） | Part 3 p.16, §4.7.2 |
| 盲拨 | "start dialling not earlier than 2,7 s and before 8 s has elapsed after the loop state is established"（在环路状态建立后不早于 2,7 s、且在 8 s 之前开始拨号） | Part 3 p.16, §4.8.1.1 |
| 带拨号音检测的拨号 | 8 s 内开始；拨号音 300–500 Hz，−35.7 至 −0.7 dBV | Part 3 p.17, §4.8.1.2 |
| 双音多频 (DTMF) 表（按键分配） | 行 697: 1 2 3 A · 770: 4 5 6 B · 852: 7 8 9 C · 941: * 0 # D；列 1209、1336、1477、1633 Hz；容差 ±1.5 % | Part 3 p.17, Table 6 |
| DTMF 电平 | 高频组 "-9,0 dBV +2,0/-2,5 dB"；低频组 "-11,0 dBV +2,5/-2,0 dB"（加在 ZR 上） | Part 3 p.18, §4.8.2.2.1 |
| DTMF 电平差（twist） | 高频组音比低频组音 "1 dB to 4 dB higher"（高 1 dB 至 4 dB） | Part 3 p.18, §4.8.2.2.2 |
| DTMF 无用分量 | 比低频组音至少低 20 dB（250–4300 Hz） | Part 3 p.18, §4.8.2.3 |
| DTMF 音 / 间隔 | 各自 ≥ 65 ms；注：用于补充业务时音脉冲 "no longer than 90 ms"（不长于 90 ms） | Part 3 p.18, §4.8.2.4–5 |
| 低电压线路 | 必须能在 38 V / 750 Ω 下拨号 | Part 3 p.19, §4.8.5 |
| 释放 | 200 ms 内电流 < 0.5 mA；若要自动重新占线，须再保持 < 0.5 mA 达 1.5 s | Part 3 p.19, §4.9 |
| 平均发送电平（非 DTMF） | 一分钟内 ≤ −9.7 dBV，200–3800 Hz | Part 2 p.9, §4.2.1 |
| 峰值电压 | ≤ 5 Vpp，200–3800 Hz | Part 2 p.10, §4.2.2 |
| 直流馈电 | "The TE shall not feed DC power to the network interface."（TE 不得向网络接口馈送直流电源。） | Part 2 p.12, §4.3 |
| 自动重拨 | "shall not automatically initiate an internally generated repeat call attempt less than 5 s after the termination of the previous call attempt … no more than 15 repeated call attempts in a repeated call attempt sequence."（在前一次呼叫尝试结束后不足 5 s 时，不得自动发起内部生成的重复呼叫尝试……在一个重复呼叫尝试序列中，重复呼叫尝试不得超过 15 次。） | Part 2 p.13, §4.4 |

## <a id="6-android-saved-html-page-dates-2026-12-17-broadcast-guide-2026-02-26"></a>6. Android（已保存的 HTML，页面日期 2026-12-17；广播指南 2026-02-26）

| 项目 | 数值 | 出处 |
|---|---|---|
| 谁会收到 onScreenCall | "This service can be implemented by the default dialer (see TelecomManager.getDefaultDialerPackage()) or a third party app"（此服务可由默认拨号器（见 TelecomManager.getDefaultDialerPackage()）或第三方应用实现）… "Telecom will bind to a single app chosen by the user which implements the CallScreeningService API"（Telecom 将绑定到用户选定的、实现了 CallScreeningService API 的单个应用）… "The framework binds to the CallScreeningService implemented by the user-chosen app filling the RoleManager.ROLE_CALL_SCREENING role when incoming calls are received (prior to ringing)"（收到来电时（振铃之前），框架会绑定到由用户选定、担任 RoleManager.ROLE_CALL_SCREENING 角色的应用所实现的 CallScreeningService） | CallScreeningService：类简介；"Becoming the CallScreeningService"（成为 CallScreeningService）；"CallScreeningService Lifecycle"（CallScreeningService 生命周期） |
| 联系人 | "Only calls where the handle scheme is PhoneAccount.SCHEME_TEL are passed for call screening. Further, only calls which are not in the user's contacts are passed for screening, unless the CallScreeningService holds the Manifest.permission.READ_CONTACTS permission or, on Build.VERSION_CODES_FULL.CINNAMON_BUN_2 and above, the MANAGE_CONTACTS permission."（只有 handle scheme 为 PhoneAccount.SCHEME_TEL 的来电才会被交给来电筛选。此外，只有不在用户联系人中的来电才会被交给筛选，除非 CallScreeningService 持有 Manifest.permission.READ_CONTACTS 权限，或在 Build.VERSION_CODES_FULL.CINNAMON_BUN_2 及以上版本中持有 MANAGE_CONTACTS 权限。） | CallScreeningService → onScreenCall |
| 隐藏来电号码 | PRESENTATION_RESTRICTED / UNKNOWN / UNAVAILABLE / PAYPHONE 的来电 "are not provided to the CallScreeningService"（不会提供给 CallScreeningService） | onScreenCall |
| 可用字段 | 仅 getCallDirection、getCallerNumberVerificationStatus、getConnectTimeMillis、getCreationTimeMillis、getHandle | onScreenCall |
| 响应时间 | "must call respondToCall(Call.Details,CallResponse) within 5 seconds of being bound"（必须在被绑定后 5 秒内调用 respondToCall(Call.Details,CallResponse)）；"After this time, the framework will unbind … and ignore its response."（超过此时间后，框架将解除绑定……并忽略其响应。） | Lifecycle；onScreenCall |
| 被拦截来电的通话记录 | "Calls which are blocked/rejected will be logged to the system call log with a call type of CallLog.Calls.BLOCKED_TYPE"（被拦截/拒接的来电将以 CallLog.Calls.BLOCKED_TYPE 通话类型记录到系统通话记录中） | respondToCall |
| setDisallowCall | API 24。"Sets whether the incoming call should be blocked."（设置是否应拦截该来电。） | CallResponse.Builder |
| setRejectCall | API 24。"disconnected as if the user had manually rejected it. This property should only be set to true if the call is disallowed."（像用户手动拒接一样断开。仅当来电被禁止时才应将此属性设为 true。） | CallResponse.Builder |
| setSkipCallLog | API 24。"should only be set to true if the call is disallowed. Note: Calls will still be logged with type CallLog.Calls.BLOCKED_TYPE … Note: Only the carrier and system call screening apps can use this parameter; this parameter is ignored otherwise."（仅当来电被禁止时才应设为 true。注：来电仍会以 CallLog.Calls.BLOCKED_TYPE 类型被记录……注：只有运营商和系统的来电筛选应用可以使用此参数；否则此参数会被忽略。） | CallResponse.Builder |
| setSkipNotification | API 24。"Sets whether a missed call notification should not be shown … should only be set to true if the call is disallowed."（设置是否不显示未接来电通知……仅当来电被禁止时才应设为 true。） | CallResponse.Builder |
| setSilenceCall | API 29。"the Telecom framework will not play a ringtone … The call will, however, still be sent to the default dialer app if it is not blocked … only makes sense when the call has not been disallowed"（Telecom 框架将不播放铃声……不过，如果来电未被拦截，它仍会被发送到默认拨号器应用……仅在来电未被禁止时才有意义） | CallResponse.Builder |
| setRejectedAsMissed | "Added in version 37.2"（在版本 37.2 中添加）；若该值为 true 而未同时设置 disallow+reject，build() 会抛出 IllegalStateException | CallResponse.Builder → build, setRejectedAsMissed |
| 清单 (Manifest) | `<service … android:permission="android.permission.BIND_SCREENING_SERVICE">` 并带有 `<action android:name="android.telecom.CallScreeningService"/>` | CallScreeningService 简介 |
| 角色 | ROLE_CALL_SCREENING API 29，取值 "android.app.role.CALL_SCREENING"；通过 createRequestRoleIntent (API 29) 请求，授予时结果为 RESULT_OK | RoleManager |
| Call.Details | 类 API 23；getHandle API 23（"The handle (e.g., phone number)"（handle（例如电话号码）））；getCallDirection API 29；DIRECTION_INCOMING API 29 | Call.Details |
| PHONE_STATE 广播 | 是："ACTION_CARRIER_CONFIG_CHANGED, TelephonyIntents.ACTION_*_SUBSCRIPTION_CHANGED, TelephonyIntents.SECRET_CODE_ACTION, ACTION_PHONE_STATE_CHANGED, …"——"OEM telephony apps might need to receive these broadcasts."（OEM 电话应用可能需要接收这些广播。）（链接 → TelephonyManager#ACTION_PHONE_STATE_CHANGED）。该页面还写道："avoid registering listeners for them."（避免为它们注册监听器。） | 隐式广播例外 |

---

## <a id="7-composite-video--itu-r_bt1700-0_2005_composite_videopdf-bt1700-and-smpte_170m-2004_ntsc_from_itu-r_bt1700pdf-170m"></a>7. 复合视频 — `ITU-R_BT.1700-0_2005_composite_video.pdf`（BT.1700）和 `SMPTE_170M-2004_NTSC_from_ITU-R_BT.1700.pdf`（170M）

用于模拟摄像头解码器（`firmware/core/cvbs.c`）及其测试信号（`tests/host/cvbs_synth.c`）。

| 项目 | 625 行 PAL | 525 行 NTSC | 出处 |
|---|---|---|---|
| 每帧行数、有效行数 | 625，576 | 525 | BT.1700 p.4 Table 1 items 1, 1a；170M p.8 §11.3 |
| 行频 | 15 625 Hz | 15 734.265 Hz（"227.5 subcarrier cycles per video line"（每行 227.5 个副载波周期）） | BT.1700 p.4 item 2；170M p.8 §11.2 |
| 场频 | 2fH/625 = 50 Hz | 59.94 Hz；"Field period (derived) 16.6833 ms"（场周期（推导值）16.6833 ms） | BT.1700 p.4 item 3；170M p.8 §11.3，p.13 Table 3 |
| 行周期 H | "Nominally 64 µs"（标称 64 µs） | "Total line period (derived) 63.556 µs"（总行周期（推导值）63.556 µs） | BT.1700 p.7 Table 2；170M p.9 Table 2 |
| 行同步脉冲 | "4.7 ± 0.2 µs" | "4.70 ± 0.10 µs" | BT.1700 p.7 item d；170M p.9 Table 2 |
| 同步边沿（OH）到行消隐结束 | 10.5 µs | 9.20 µs（+0.20 / −0.10） | BT.1700 p.7 item b；170M p.9 Table 2 |
| 前肩（消隐开始到 OH） | 1.5 µs | 1.5 ± 0.1 µs | BT.1700 p.7 item c；170M p.9 Table 2 |
| 色同步 | OH 后 5.6 ± 0.1 µs 开始，2.25 µs（10 ± 1 个周期） | 9 ± 1 个周期，在 OH 后第 19 个副载波周期开始 | BT.1700 p.8 items g, h；170M p.9 Table 2 |
| 副载波 | 4 433 618.75 Hz | 3.579545 MHz | BT.1700 p.4 item 5；170M p.2 §3.1 |
| 电平 | 消隐 0，白 700 mV，同步 −300 mV，黑电平抬高 0 mV | 消隐 0，白 100 IRE，"Black (setup) level 7.5"（黑电平（抬高）7.5），同步 −40 IRE | BT.1700 p.8 items 1–4；170M p.8 Table 1 |
| IRE 标度 | – | "Composite video systems are normally operated with 140 IRE units = 1.0 V p-p"（复合视频系统通常以 140 IRE = 1.0 V 峰峰值工作）[因此 1 IRE ≈ 7.14 mV，同步 ≈ −286 mV] | 170M p.19 Annex B |
| 场同步（宽）脉冲 | 27.3 ± 0.1 µs；共 2.5 H | 27.1 µs（525 行数值）；3 行，带 "six serrations"（六个开槽） | BT.1700 p.11 items m, q；170M p.13 §13.3 |
| 均衡脉冲 | 2.35 ± 0.1 µs；前后各 2.5 H | 2.3 ± 0.1 µs；"six pre-equalizing pulses"（六个前均衡脉冲）、"six post-equalizing pulses"（六个后均衡脉冲） | BT.1700 p.11 items l, n, p；170M p.13 §13.3 |
| 第二场时序 | "At the beginning of each second field, the edge of the field-synchronizing pulse, OV, falls midway between the edges of two line-synchronizing pulses"（每个第二场开始时，场同步脉冲边沿 OV 位于两个行同步脉冲边沿的正中间） | （同样原理，2:1 隔行） | BT.1700 p.9 Note 3 |
| [对解码器的意义] | [持续超过 15 µs 的低电平只能是场同步脉冲（行同步 4.7 µs，均衡脉冲 2.35 µs）。两次场同步之间的半行数为 625（PAL）或 525（NTSC），数一下就知道制式。PAL 中彩色副载波每行前进 283.75 个周期（fsc = (1135/4 + 1/625) fH），所以相邻 4 行可以抵消；NTSC 每行 227.5 个周期，所以相邻 2 行可以抵消。] | | 由 BT.1700 p.4 item 6、170M p.8 §11.2 推出 |
