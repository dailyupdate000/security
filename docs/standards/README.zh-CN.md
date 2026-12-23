[English](README.md) | **简体中文**

# <a id="lineguard-offline-standards-library"></a>LineGuard 离线标准资料库

真实文档，于 2026-12-22 保存为文件，使本项目可以在没有网络的情况下开发。每个 PDF 都已检查：文件以 `%PDF` 开头，并能在 pypdf 中打开（下面的页数是 pypdf 统计的页数）。每个 PDF 旁边都有一个 `.txt` 文件：即 pypdf 提取的文本，带有 `=====PAGE N=====` 标记（N 为从 1 开始的 PDF 页序号，与 [FACTS.zh-CN.md](FACTS.zh-CN.md) 中使用的 "p.N" 相同）。以 PDF 为准；文本仅供 `grep` 搜索。

校验和：[SHA256SUMS](SHA256SUMS)。许可与署名：[ATTRIBUTION.txt](ATTRIBUTION.txt)。
提取出的数值及页码引用：[FACTS.zh-CN.md](FACTS.zh-CN.md)。

| 文件 | 页数 | 内容 | 发布机构 / 编号 / 版本或日期 | 来源网站 |
|---|---|---|---|---|
| `ITU-T_Q.23_1988_DTMF_push-button_sets.pdf`（+ `.txt`） | 4 | DTMF：8 个频率、±1.8 % 的发送容差、失真分量至少低 20 dB | ITU-T 建议书 Q.23，蓝皮书 Fascicle VI.1（11/1988） | itu.int (rec/T-REC-Q.23) |
| `ITU-T_Q.24_1988_MFPB_signal_reception.pdf`（+ `.txt`） | 5 | DTMF 接收器参数；附件 A 列出了 NTT、AT&T 以及丹麦、澳大利亚、巴西主管部门所用数值的表格 | ITU-T 建议书 Q.24，蓝皮书 Fascicle VI.1（11/1988） | itu.int (rec/T-REC-Q.24) |
| `ITU-T_E.180_1998_tones.pdf`（+ `.txt`） | 19 | 拨号音、振铃音、忙音、拥塞音及其他信号音的一般限值（频率、节奏、电平） | ITU-T 建议书 E.180/Q.35（03/1998） | itu.int (rec/T-REC-E.180) |
| `ITU-T_OB955_Annex_2010_national_tones_E.180.pdf`（+ `.txt`） | 33 | **国家列表**："Various tones used in national networks (according to ITU-T Recommendation E.180 (03/1998))"（各国网络中使用的各种信号音（依据 ITU-T 建议书 E.180 (03/1998)）），截至 2010 年 5 月 1 日。这是 E.180 增补 2 的持续维护后继版本 | ITU 业务公报第 955 期附件（1.V.2010），ITU TSB（出版物 T-SP-E.180-2010） | itu.int (pub/T-SP-E.180-2010) |
| `ETSI_ES_203_021-1_v020101.pdf`（+ `.txt`） | 19 | 第 1 部分：一般要求（定义，包括参考阻抗 ZR、RJ11 连接器触点 3/4） | ETSI ES 203 021-1 V2.1.1（2005-08） | etsi.org/deliver |
| `ETSI_ES_203_021-2_v020102.pdf`（+ `.txt`） | 28 | 第 2 部分：基本传输及防止对网络造成损害（发送电平、不得馈送直流、**自动重复呼叫尝试**） | ETSI ES 203 021-2 V2.1.2（2006-01） | etsi.org/deliver |
| `ETSI_ES_203_021-3_v020102.pdf`（+ `.txt`） | 50 | 第 3 部分：与 PSTN 的基本互通（挂机漏电流、振铃器阻抗、振铃检测、环路电流、摘机直流特性模板、自动拨号、**DTMF 表格、电平和时序**、释放） | ETSI ES 203 021-3 V2.1.2（2006-01） | etsi.org/deliver |
| `ITU-R_BT.1700-0_2005_composite_video.pdf`（+ `.txt`） | 23 | 复合视频（模拟摄像头的 "AV" 信号）：625 行 PAL 的行、场时序，电平（消隐 0、白 700 mV、同步 -300 mV），场同步脉冲 | ITU-R 建议书 BT.1700-0（2005 年 2 月，2007 年编辑性修订） | itu.int（rec/R-REC-BT.1700，zip "ZPF-E"） |
| `SMPTE_170M-2004_NTSC_from_ITU-R_BT.1700.pdf`（+ `.txt`） | 21 | NTSC 复合视频：行时序（63.556 us，同步 4.7 us），以 IRE 表示的电平（同步 -40、黑电平抬高 7.5、白 100；140 IRE = 1 V 峰峰值），场同步段 | SMPTE 170M-2004，ITU 把它放在 BT.1700 的下载包中（BT.1700 A 部分引用它） | itu.int（同一 zip） |
| `android_CallScreeningService.html` / `.txt` | – | API 参考：CallScreeningService（生命周期、5 s 时限、哪些来电会被筛选、清单文件示例） | Android Developers，页面最后更新于 2026-12-17 | developer.android.com |
| `android_CallScreeningService.CallResponse.Builder.html` / `.txt` | – | API 参考：setDisallowCall / setRejectCall / setSilenceCall / setSkipCallLog / setSkipNotification … | Android Developers，2026-12-17 | developer.android.com |
| `android_RoleManager.html` / `.txt` | – | API 参考：RoleManager、ROLE_CALL_SCREENING、createRequestRoleIntent | Android Developers，2026-12-17 | developer.android.com |
| `android_Call.Details.html` / `.txt` | – | API 参考：Call.Details（getHandle、getCallDirection …） | Android Developers，2026-12-17 | developer.android.com |
| `android_broadcast-exceptions.html` / `.txt` | – | 指南：隐式广播的例外情况（Android 8.0+） | Android Developers，2026-02-26 | developer.android.com |
| `ATTRIBUTION.txt` | – | 许可 / 署名说明 | – | – |
| `FACTS.md` | – | 提取出的数值及页码 / 章节引用 | – | – |
| `SHA256SUMS` | – | 以上每个文件的 SHA-256 | – | – |

## <a id="notes"></a>说明

- **E.180 增补 2** 本身（蓝皮书 Fascicle II.2，1988）未能找到可单独免费下载的版本；ITU 现在以上述业务公报附件（OB 955，2010）的形式维护该列表。之后的修改只作为编号修正案发布在各期业务公报中，**未**包含在本文件中。
- **Q.23 图 1**（按键与频率的对应布局）是一幅图；pypdf 无法从中提取文本。同样的对应关系以文本表格形式出现在 ETSI ES 203 021-3 的表 6（p.17）中。
- **ETSI TBR 21 / EG 201 188** 未下载：ES 203 021 第 1-3 部分是 "update of the technical contents of TBR 021"（TBR 021 技术内容的更新，即其自身标题所述），并且包含所需的全部内容。
- Android 的 `.html` 文件是原始页面；离线时显示没有网站样式。搜索请使用 `.txt` 文件。
