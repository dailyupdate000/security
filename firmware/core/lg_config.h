/*
 * lg_config.h -- every tunable number of LineGuard in one place.
 * lg_config.h —— LineGuard 所有可调参数集中在这里。
 *
 * Change values here, rebuild, reflash. Each value says what it does and
 * which document explains it (docs/...).
 * 在这里修改数值，重新编译并烧录。每个数值都注明了作用和对应的说明文档 (docs/...)。
 */
#ifndef LG_CONFIG_H
#define LG_CONFIG_H

/* ---------------------------------------------------------------------- */
/* Audio (telephone line) sampling. docs/04_telephone_interface.md        */
/* 音频（电话线）采样。见 docs/04_telephone_interface.md                    */
/* ---------------------------------------------------------------------- */
#define LG_FS_HZ             8000   /* sample rate of ADC and DAC / ADC 与 DAC 的采样率 */
#define LG_BLOCK_N            200   /* samples per analysis block = 25 ms / 每个分析块的采样数 = 25 ms */
#define LG_BLOCK_MS            25   /* LG_BLOCK_N * 1000 / LG_FS_HZ */
#define LG_DTMF_N             205   /* DTMF block (ITU standard choice at 8 kHz) / DTMF 分析块长度 */

/* A block counts as "signal" when its RMS (ADC counts, after removing DC)
 * is at least this. 12-bit ADC, RX gain x4: about -45 dBm on the line.
 * 当一个块的有效值（ADC 计数，已去直流）不小于此值时，认为“有信号”。
 * 12 位 ADC，接收增益 4 倍：约等于线路上 -45 dBm。 */
#define LG_SIGNAL_RMS_MIN    12.0f

/* Tone purity: share of block energy inside one call-progress tone group.
 * Pure tone = 1.0, speech is usually < 0.3.
 * 音调纯度：一个块的能量中落在某个呼叫进程音组内的比例。纯音 = 1.0，语音通常 < 0.3。 */
#define LG_TONE_PURITY_MIN   0.55f
#define LG_VOICE_PURITY_MAX  0.35f

/* Cadence rules (ms). Work for China, Europe and North America; see the
 * tone table in docs/standards/FACTS.md and docs/04_telephone_interface.md.
 * 节奏规则（毫秒）。适用于中国、欧洲、北美；见 docs/standards/FACTS.md 中的信号音表。 */
#define LG_DIALTONE_MIN_MS    800   /* continuous tone this long = dial tone / 连续这么长 = 拨号音 */
#define LG_BUSY_ON_MAX_MS     900   /* busy / congestion: short on ... / 忙音/拥塞音：通 ≤ 0.9 s */
#define LG_BUSY_OFF_MAX_MS    900   /* ... and short off              / 断 ≤ 0.9 s */
#define LG_RINGBACK_OFF_MIN_MS 1800 /* ringback: long off             / 回铃音：断 ≥ 1.8 s */
#define LG_BUSY_CYCLES_NEEDED   2   /* busy cycles before we believe it / 确认忙音所需的周期数 */

/* Voice: this many "voice-like" blocks inside the last 8 blocks (200 ms).
 * 语音：最近 8 个块（200 ms）中至少这么多个块“像语音”。 */
#define LG_VOICE_BLOCKS_OF_8    4

/* ---------------------------------------------------------------------- */
/* DTMF sending. docs/04_telephone_interface.md                           */
/* DTMF 发送。                                                             */
/* ---------------------------------------------------------------------- */
#define LG_DTMF_ON_MS         100   /* tone time per digit  / 每位数字发音时间 */
#define LG_DTMF_OFF_MS        100   /* pause between digits / 数字之间的间隔   */
/* Peak amplitude of EACH of the two tones, in DAC counts (4095 = 3.3 V).
 * 两个单音中每一个的峰值幅度，单位 DAC 计数（4095 = 3.3 V）。 */
/* 950 counts = 0.77 V peak at the DAC; through R55 (300 ohm) into the 600 ohm
 * line and the 1.5 dB transformer loss this gives about -10 dBV for the high
 * tone, inside the ETSI ES 203 021-3 range -9 dBV +2/-2.5 (docs/04_telephone_interface.md).
 * 950 计数 = DAC 端 0.77 V 峰值；经 R55（300 欧）进入 600 欧线路及变压器 1.5 dB 损耗后，
 * 高频音约为 -10 dBV，在 ETSI ES 203 021-3 规定的 -9 dBV +2/-2.5 范围内。 */
#define LG_DTMF_AMPL          950
#define LG_BEEP_AMPL          700   /* setup-mode beeps to the handset / 设置模式下给话筒的提示音 */

/* ---------------------------------------------------------------------- */
/* Line use rules. docs/02_how_it_stays_out_of_the_way.md                 */
/* 线路使用规则。见 docs/02_how_it_stays_out_of_the_way.md                 */
/* ---------------------------------------------------------------------- */
#define LG_NO_RING_BEFORE_MS  6500  /* no ringing for this long before we take the line / 占线前至少这么久没有振铃 */
#define LG_LINE_POLL_MS       5000  /* line busy: re-check every 5 s (inaudible)  / 线路忙：每 5 s 复查（听不见） */
#define LG_LINE_WAIT_MAX_S    7200  /* give up waiting for a free line after 2 h  / 等待空闲线路最多 2 小时 */
#define LG_DIALTONE_WAIT_MS   3000  /* wait for dial tone after going off-hook   / 摘机后等待拨号音 */
#define LG_BLIND_DIAL         1     /* 1 = dial even without a dial tone (some ONT ports) / 1 = 无拨号音也拨号 */
#define LG_CALL_MAX_MS       25000  /* hang up at the latest after this         / 最迟这么久后挂机 */
#define LG_RINGBACK_HANGUP      2   /* hang up after this many ringback bursts  / 听到这么多次回铃后挂机 */
#define LG_CALL_GAP_MS       45000  /* on-hook pause between calls of one burst / 同一组呼叫之间的挂机间隔 */
#define LG_CALL_TRIES           3   /* attempts per call when it fails         / 每次呼叫失败时的尝试次数 */
/* Extension pick-up: our loop current falls below this share of its
 * settled value -> someone in the house lifted a phone -> hang up at once.
 * 分机摘机：我们的环路电流降到稳定值的这个比例以下 → 家里有人拿起电话 → 立即挂机。 */
#define LG_LOOP_DROP_RATIO    0.70f
/* Timing the Android app relies on (BurstDecoder.java). MUST match the app.
 *  - Redial rule: the app lets a home call ring when it comes within 25 s of
 *    the previous home call (a person at home calling again). Our own calls
 *    must therefore reach the phone more than 25 s apart: LG_CALL_GAP_MS.
 *  - The app closes a burst 120 s after its last call. The next call of a
 *    burst must come sooner; if the house phone holds the line too long
 *    between two calls, the whole burst is sent again later.
 *  - Two bursts to the same phone are kept at least 150 s apart, so the app
 *    never merges two codes into one (for example 1 + 3 into 4).
 * 安卓 App 依赖的时序（BurstDecoder.java）。必须与 App 一致。
 *  - 重拨规则：家里来电距上一次家里来电不到 25 s 时，App 放行响铃（家里有人在重拨）。
 *    因此我们自己的来电到达手机的间隔必须大于 25 s：见 LG_CALL_GAP_MS。
 *  - 一组的最后一次来电之后 120 s，App 结束这一组。同一组的下一次呼叫必须更早到达；
 *    如果两次呼叫之间家里电话占线太久，整组稍后重发。
 *  - 发往同一部手机的两组之间至少相隔 150 s，App 就不会把两个代码合并成一个（例如 1 + 3 变成 4）。 */
#define LG_APP_REDIAL_MS     25000  /* app: BurstDecoder.REDIAL_WINDOW_MS */
#define LG_APP_BURST_END_MS 120000  /* app: BurstDecoder.BURST_GAP_MS */
#define LG_BURST_RESUME_MAX_MS 80000 /* go off-hook for the next call within this after the last hang-up, else resend the burst / 上次挂机后在此时间内摘机拨下一次，否则整组重发 */
#define LG_BURST_SEP_S         150  /* at least this long between two bursts to one number / 发往同一号码的两组之间至少间隔这么久 */
#define LG_LOOP_SETTLE_MS      600

/* ---------------------------------------------------------------------- */
/* Alarm policy. docs/03_user_guide.md                                    */
/* 报警策略。见 docs/03_user_guide.md                                       */
/* ---------------------------------------------------------------------- */
#define LG_EXIT_DELAY_S         60  /* after arming: time to leave the house / 布防后离开房间的时间 */
#define LG_ENTRY_DELAY_S        30  /* after a person is seen: time to disarm / 看到人后可撤防的时间 */
#define LG_PERSON_MIN_GAP_S    300  /* at most one person alert per 5 minutes / 人员报警最多每 5 分钟一次 */
#define LG_PERSON_MAX_PER_DAY   12  /* protects the battery and phone bill / 保护电池和话费 */
#define LG_REPEAT_PERSON        1   /* send the person burst once more ... / 人员报警再发一次…… */
#define LG_REPEAT_DELAY_S      180  /* ... after 3 minutes (app treats it as a repeat) / ……3 分钟后（App 视为重复） */
#define LG_BATT_CHECK_S      21600  /* RTC wake every 6 h to check the battery / 每 6 小时 RTC 唤醒检查电池 */
#define LG_BATT_LOW_MV        3450  /* below this: send LOW BATTERY (once a day) / 低于此值：发送低电量（每天一次） */
#define LG_BATT_EMPTY_MV      3250  /* below this: stop using relays / camera  / 低于此值：不再使用继电器/摄像头 */
#define LG_DARK_ALERT           1   /* too dark to see: 1 = trust the PIR and alert / 太暗看不清：1 = 相信 PIR 并报警 */

/* Event codes = number of calls in one burst. MUST match the Android app.
 * 事件代码 = 一组呼叫中的呼叫次数。必须与安卓 App 一致。 */
#define LG_CODE_PERSON          1
#define LG_CODE_TEST            2
#define LG_CODE_LOW_BATTERY     3
#define LG_CODE_FAULT           4

/* ---------------------------------------------------------------------- */
/* Setup mode (entering the mobile number with the house telephone).      */
/* 设置模式（用家里的电话机输入手机号）。                                     */
/* ---------------------------------------------------------------------- */
#define LG_SETUP_TIMEOUT_S     180  /* leave setup mode after 3 min / 3 分钟后退出设置模式 */
#define LG_SETUP_OFFHOOK_MV   1400  /* local loop sense below this = handset lifted / 本地环路检测低于此值 = 话筒已拿起 */
#define LG_NUMBER_MAX           20  /* digits per phone number / 每个电话号码的最大位数 */

/* ---------------------------------------------------------------------- */
/* Camera / person detection. docs/05_person_detection.md                 */
/* 摄像头/人形检测。见 docs/05_person_detection.md                          */
/* ---------------------------------------------------------------------- */
/* Analog camera (composite video, PAL or NTSC, found automatically), sampled
 * by ADC1 on PA6: PCLK2 84 MHz / 4 = 21 MHz ADC clock, 10-bit = 3 + 10 cycles
 * (RM0090 p.401) -> 1.615 MS/s, about 84 samples across the active line.
 * 模拟摄像头（复合视频，PAL 或 NTSC，自动识别），由 PA6 上的 ADC1 采样：PCLK2 84 MHz / 4
 * = 21 MHz ADC 时钟，10 位 = 3 + 10 个周期（RM0090 第 401 页）→ 1.615 MS/s，每个有效行约 84 个采样。 */
#define LG_CVBS_FS_HZ      1615385  /* 21 MHz / 13 */
#define LG_CVBS_BUF          33100  /* samples (66 KB): one PAL field (20 ms) + margin / 采样数：一个 PAL 场（20 ms）+ 余量 */
#define LG_CAM_START_MS       3000  /* camera power-on until a picture is there / 摄像头上电到出图的最长时间 */
#define LG_VIS_W                80  /* analysed image / 分析用图像 */
#define LG_VIS_H                60
#define LG_VIS_FRAMES            6  /* frames analysed per wake-up / 每次唤醒分析的帧数 */
#define LG_CAM_WARMUP_FRAMES    10  /* frames thrown away (150 ms apart) while exposure settles / 曝光稳定期间丢弃的帧（间隔 150 ms） */
#define LG_CAM_FRAME_GAP_MS    150  /* time between analysed frames / 分析帧之间的间隔 */
#define LG_VIS_DIFF_MIN         14  /* pixel change threshold floor (0..255) / 像素变化阈值下限 */
#define LG_VIS_AREA_MIN_PM      15  /* blob area min, per mille of image (1.5 %) / 目标面积下限（千分比） */
#define LG_VIS_AREA_MAX_PM     550  /* blob area max (55 %) / 目标面积上限 */
#define LG_VIS_GLOBAL_PM       600  /* >60 % changed = light switched, not a person / >60 % 变化 = 灯光变化 */
#define LG_VIS_MIN_HEIGHT       12  /* blob height min in rows of 60 / 目标高度下限（60 行中的行数） */
#define LG_VIS_ASPECT_X10       11  /* height/width >= 1.1 (standing person) / 高宽比 ≥ 1.1（站立的人） */
#define LG_VIS_FILL_PM         220  /* blob fills >= 22 % of its box / 目标占其外框 ≥ 22 % */
#define LG_VIS_HITS_NEEDED       2  /* frame pairs that must agree / 需要一致的帧对数量 */
#define LG_VIS_DARK_MEAN        10  /* mean brightness below this = dark / 平均亮度低于此值 = 太暗 */

#endif
