**English** | [简体中文](FACTS.zh-CN.md)

# Facts extracted from the saved documents

All values come from the pypdf text of the saved PDFs or from the saved HTML pages.
"p.N" = 1-based PDF page index (same as the `=====PAGE N=====` markers in the `.txt`
files). For HTML pages "Where" gives the section heading. Text in quotes is verbatim.
My own arithmetic or comments are in [brackets]. "not found" means the item is not in
the extracted text.

## 1. ITU-T Q.23 (11/1988) — `ITU-T_Q.23_1988_DTMF_push-button_sets.pdf`

| Item | Value | Where |
|---|---|---|
| Code structure | "two frequencies emitted simultaneously when a button is pressed … 10 decimal digits and 6 reserve signals, making 16 signals in all … a code known as the "2 (1/4) code"" | p.4, §5 |
| Low group | "697, 770, 852, 941 Hz" | p.4, §6 |
| High group | "1209, 1336, 1477 and 1633 Hz" | p.4, §6 |
| Key assignment | "appears in Figure 1/Q.23" — the figure is a drawing; **not found** in extracted text. Same assignment as text: ETSI ES 203 021-3 Table 6 (see §5 below, p.17) | p.4 |
| Sending frequency tolerance | "each transmitted frequency must be within ± 1.8% of the nominal frequency" | p.4, §7.1 |
| Distortion | "total distortion products … must be at least 20 dB below the fundamental frequencies" | p.4, §7.2 |
| Sending level | Not standardized: "not practicable to specify a standardization of the levels … depend essentially on national transmission plans" | p.4, §8 |

## 2. ITU-T Q.24 (11/1988) — `ITU-T_Q.24_1988_MFPB_signal_reception.pdf`

The main text gives only principles (p.3–4). Numbers are in Annex A, Table A-1/Q.24 (p.5),
columns: NTT | AT&T | Danish Administration (a) | Australian | Brazilian.
**No China column. No national-administration table entry for China exists in this document.**

| Item | Value | Where |
|---|---|---|
| Check rule | "one and only one frequency from the high group and one and only one from the low group" | p.3, §2.2 |
| Frequency tolerance, operation | NTT ≤ 1.8 % · AT&T ≤ 1.5 % · Danish ≤ (1.5 % + 2 Hz) · Australian ≤ (1.5 % + 4 Hz) · Brazilian ≤ 1.8 % | p.5, Table A-1 |
| Frequency tolerance, non-operation | Extracted row: "≥ 3.0% ≥ 3.5% ≥ 7% ≥ 3%" — only 4 values for 5 columns, so the column mapping is ambiguous in the text extract [check the PDF table visually] | p.5, Table A-1 |
| Power level per frequency, operation | NTT −3 to −24 dBm · AT&T 0 to −25 dBm · Danish (A + 25) to A dBm · Australian −5 to −27 dBm · Brazilian −3 to −25 dBm | p.5 |
| Power level, non-operation | NTT max −29 dBm · AT&T max −55 dBm · Danish max (A − 9) dBm (A = −27) · Australian max −30 dBm · Brazilian max −50 dBm. Note a): "Values of A range from -22 to -30 to suit national conditions" | p.5 |
| Twist (level difference between the two frequencies) | NTT max 5 dB · AT&T +4 dB to −8 dB (note b: "high group … up to 4 dB more or 8 dB less than the low group") · Danish max 6 dB · Australian max 10 dB · Brazilian max 9 dB | p.5 |
| Signal duration, operation | Min. 40 ms (all five) | p.5 |
| Signal duration, non-operation | NTT max 24 ms · AT&T 23 ms · Danish 20 ms · Australian 25 ms · Brazilian 20 ms | p.5 |
| Pause duration | NTT min 30 ms · AT&T 40 ms · Danish 40 ms · Australian 70 ms · Brazilian 30 ms | p.5 |
| Signal interruption (bridged) | NTT max 10 ms (analogue receivers) · AT&T 10 ms · Danish 20 ms · Australian 12 ms · Brazilian 10 ms | p.5 |
| Signalling velocity | NTT min 120 ms/digit · AT&T 93 · Danish 100 · Australian 125 · Brazilian 120 | p.5 |
| Echo | "Should tolerate echos delayed up to 20 ms and at least 10 dB down" | p.5 |
| European value | Danish column; note a): "Same characteristics are used by several European Administrations" | p.5 |

## 3. ITU-T E.180/Q.35 (03/1998) — `ITU-T_E.180_1998_tones.pdf`

| Item | Value | Where |
|---|---|---|
| Country values | Footnote 1: "See Supplement No. 2 at the end of the Blue Book, Fascicle II.2, for particular values of tone cadences and frequencies in actual use." | p.9 |
| Tone level (international) | "nominal value of –10 dBm0 … not more than –5 dBm0 nor less than –15 dBm0" | p.9, §2 |
| Dial tone level at the line | "normally in the range of –10 dBm ± 5 dB" | p.9, §2 |
| Dial tone | "should be a continuous tone"; new single-frequency dial tone: 425 Hz | p.11, §4.1, §4.3 |
| Ringing tone cadence | "tone period … from 0.67 to 1.5 seconds. For existing exchanges, the accepted upper limit for the tone period is 2.5 seconds." Silent period "3 to 5 seconds … accepted upper limit is 6 seconds." | p.11, §5.1 |
| Ringing tone frequency | recommended 400–450 Hz; accepted 340–500 Hz; may be modulated 16–100 Hz | p.11, §5.3 |
| Busy / congestion cadence | "total duration of a complete cycle (tone period E + silent period S) should be between 300 and 1100 milliseconds." E/S 0.67–1.5; accepted E ≥ S − 500 ms; tone ≥ 100 ms | p.12, §6.1 |
| Busy vs congestion | "the busy tone should have a slower cadence than the congestion tone" | p.13, §6.3 |
| Busy/congestion frequency | 400–450 Hz recommended; 340–500 Hz accepted; new: 425 Hz | p.13, §6.4 |
| Frequency tolerance | "a working frequency tolerance of ± 1% should be met" | p.16 |

## 4. National tones — `ITU-T_OB955_Annex_2010_national_tones_E.180.pdf`

Annex to ITU Operational Bulletin No. 955 (1 May 2010). Symbols (p.33): `f1×f2` = f1
modulated by f2; `f1+f2` = two tones together; `f1/f2` = f1 followed by f2; `f1//f2` =
different exchanges use f1 or f2. Cadence "on off" in seconds.

### 4.1 Requested countries

| Country | Dial tone | Ringing (ringback) tone | Busy tone | Congestion tone | Where |
|---|---|---|---|---|---|
| China | 450 Hz continuous | 450 Hz, 1.0 on 4.0 off | 450 Hz, 0.35 on 0.35 off | 450 Hz, 0.7 on 0.7 off | p.8 |
| United States | 600×120//600×133//600×140//600×160//350+440, continuous | 420×40//500×40//440+480, 2.0 on 4.0 off | 600×120//…//480+620, 0.5 on 0.5 off | not listed as "congestion"; "Re-order tone" 600×120//…//480+620, 0.3 on 0.2 off | p.29 |
| United Kingdom | 50//350+440 continuous | 400+450//400×25//400×16 2/3, 0.4 on 0.2 off 0.4 on 2.0 off | 400, 0.375 on 0.375 off | 400, 0.4 on 0.35 off 0.225 on 0.525 off | p.29 |
| Germany | 425 continuous | 425, 1.0 on 4.0 off | 425, 0.48 on 0.48 off | 425, 0.24 on 0.24 off | p.12 |
| France | 440 continuous | 440, 1.5 on 3.5 off | 440, 0.5 on 0.5 off | not found (not listed) | p.11 |
| India | 400×25 continuous | I (local): 400×25, 0.4 on 0.2 off 0.4 on 2.0 off (printed "2..0"); II (NSD/ISD): 400×25, 1.0 on 2.0 off | 400, 0.75 on 0.75 off | 400, 0.25 on 0.25 off | p.14 |
| Japan | I: 400 continuous (II pabx: 0.25/0.25; III: stutter) | I: 400×(15~20), 1.0 on 2.0 off; II pabx: 400×20, 1.0 on 2.0 off | 400, 0.5 on 0.5 off (note 3: also PABX) | not found (not listed) | p.15 |

### 4.2 Countries that break the classifier assumption

Assumption: busy = on ≤ 0.9 s and off ≤ 0.9 s; ringback = off ≥ 2 s; and ask: ringback
on < 0.8 s. Found by a script over the whole text, then checked by eye.

| Problem | Countries (cadence) | Where |
|---|---|---|
| Ringback double burst "0.4 on 0.2 off 0.4 on 2.0 off" (burst 0.4 s < 0.8 s; the 0.4/0.2 part looks like a fast tone) | United Kingdom, India (local), Australia, Ireland, Gibraltar, Jersey, Bahrain, Botswana, Cambodia, Cuba (IV), Fiji, Kiribati, Malaysia (I), Maldives, Namibia, Nauru (pabx), New Zealand (I), Oman, Papua New Guinea, Qatar (II), Saint Vincent, Seychelles, South Africa, Tanzania (II), Uganda (II), United Arab Emirates; variants: Ascension 0.384/0.192/0.384/2.016, Bhutan …2.6 off, Dominican Rep. …2.2 off, Hong Kong …3.0 off, Swaziland …4.0 off, Qatar (I) 0.38/0.25/0.38/2.0, Saint Lucia 0.375/0.25/0.375/2.0 | p.4–29 |
| Ringback printed only as "0.4 on 0.2 off" (no long gap; on < 0.8 and off < 2) | Channel Islands: Guernsey (p.7), Cook Islands (p.8), Falkland Islands (p.11), Guinea (p.13), Saint Helena (p.23), Solomon Islands (p.25), Samoa (p.24), Tokelau (p.27), Uganda III (p.28); Brunei "0.4 on 0.2 off 0.4 on 0.2 off" (p.6) | as listed |
| Other short ringback | Peru 425 Hz, 0.15 on 0.30 off (p.22); Kenya 0.67 on 3.0 off 1.5 on 5.0 off (p.15); Turkmenistan 25 Hz 0.4 on 4.0 off (p.28) | as listed |
| Ringback off < 2 s | Comoros 1.71 on 0.05 off (p.8); Egypt 2.0 on 1.0 off (p.10); Suriname 1.0 on 1.0 off (p.26); Syria 1.0 on 0.5 off (p.27); New Zealand II (call waiting) …0.4 on 1.2 off (p.20) | as listed |
| Busy on > 0.9 s | Egypt 425×50, 1.0 on 4.0 off (p.10) [looks like ringback]; Georgia 1.0 on 3.0 off (p.12); Iraq 1.0 on 1.0 off (p.14); Lao PDR 1.0/1.0 (p.16); Lesotho (I) 1.0/1.0 (p.17); Sudan 1.0/1.0 (p.26); Tanzania (I) 1.0/1.0 (p.27) | as listed |

[Japan and India-II ringback off = 2.0 s exactly, so the rule must be "off ≥ 2 s", not "> 2 s".]

## 5. ETSI ES 203 021 (parts 1–3)

ZR (reference impedance) = "270 Ω in series with a parallel combination of 750 Ω and
150 nF" (part 3 p.7; part 1 p.7). Test feed voltage 50 V DC is "only a harmonized test
value" (part 3 p.9, §4.2).

| Item | Value | Where |
|---|---|---|
| Connector | RJ11-type 6-contact; line on contacts 3/4 | Part 1 p.9, §4.2.1 |
| On-hook DC leakage | At 100, 50 and 25 V DC the current "shall not exceed that which would be drawn by a 4 MΩ resistor" (1 MΩ if single terminal). [≤ 12.5 µA at 50 V; ≤ 25 µA at 100 V] | Part 3 p.9, §4.4.1 |
| Ringer impedance | At 25 and 50 Hz "shall not be less than 16 kΩ when tested at 30 V rms" (4 kΩ if single terminal) | Part 3 p.9–10, §4.4.2.1 |
| Ringing transient | ≤ 25 mA 1 ms after start, ≤ 10 mA after 6 ms | Part 3 p.10, §4.4.2.2 |
| DC current during ringing | 90 V rms at 25/50 Hz, with or without 60 V DC: "shall be less than 0,6 mA" | Part 3 p.10, §4.4.2.3 |
| Earth resistance (on-hook) | ≥ 40 MΩ at 100 V DC | Part 3 p.10, §4.4.3 |
| On-hook AC impedance | ≥ 40 kΩ at 0.2–4.3 kHz; ≥ 5 kΩ at 12 and 16 kHz | Part 3 p.10, Table 1 |
| Ring detection | must respond to "30 V rms or higher at 25 Hz and 50 Hz with a cadence of 1 s ON and 5 s OFF"; Note 3: some networks "as low as 24 Vrms"; Note 4: up to 16 Vrms false signals may appear | Part 3 p.11, §4.5 |
| Ringing voltage/frequency range of the network | not found as a network range; only the test values above (25/50 Hz, 30 V, 90 V rms) | Part 3 |
| Seizure (loop current rise) | With 50 V / 2.8 kΩ: > 15.0 mA within 30 ms, then ≥ 14.6 mA to 1200 ms; 400 Ω: 47.2 mA | Part 3 p.13, Table 3 |
| Off-hook DC mask (voltage must not exceed) | A 9.0 V @ 0 mA; B 9.0 V @ 20 mA; C 14.5 V @ 42 mA; D 40.0 V @ 50 mA (straight lines between) | Part 3 p.15, Table 5 |
| Loop range | "50 V DC in series with a resistor within the range of 2 800 Ω to 400 Ω" [≈ 15–47 mA loop current] | Part 3 p.15, §4.7 |
| Off-hook return loss | ≥ 8 dB (300–4000 Hz) vs ZR | Part 3 p.16, §4.7.2 |
| Blind dialling | "start dialling not earlier than 2,7 s and before 8 s has elapsed after the loop state is established" | Part 3 p.16, §4.8.1.1 |
| Dialling with dial-tone detection | start within 8 s; dial tone 300–500 Hz, −35.7 to −0.7 dBV | Part 3 p.17, §4.8.1.2 |
| DTMF table (key assignment) | rows 697: 1 2 3 A · 770: 4 5 6 B · 852: 7 8 9 C · 941: * 0 # D; columns 1209, 1336, 1477, 1633 Hz; tolerance ±1.5 % | Part 3 p.17, Table 6 |
| DTMF levels | high group "-9,0 dBV +2,0/-2,5 dB"; low group "-11,0 dBV +2,5/-2,0 dB" (into ZR) | Part 3 p.18, §4.8.2.2.1 |
| DTMF twist | high-group tone "1 dB to 4 dB higher" than low-group tone | Part 3 p.18, §4.8.2.2.2 |
| DTMF unwanted components | ≥ 20 dB below low-group tone (250–4300 Hz) | Part 3 p.18, §4.8.2.3 |
| DTMF tone / pause | each ≥ 65 ms; note: tone bursts "no longer than 90 ms" for supplementary services | Part 3 p.18, §4.8.2.4–5 |
| Low-voltage line | must dial at 38 V / 750 Ω | Part 3 p.19, §4.8.5 |
| Release | current < 0.5 mA within 200 ms; for automatic re-seizure stay < 0.5 mA for a further 1.5 s | Part 3 p.19, §4.9 |
| Mean sending level (not DTMF) | ≤ −9.7 dBV over one minute, 200–3800 Hz | Part 2 p.9, §4.2.1 |
| Peak voltage | ≤ 5 Vpp, 200–3800 Hz | Part 2 p.10, §4.2.2 |
| DC feeding | "The TE shall not feed DC power to the network interface." | Part 2 p.12, §4.3 |
| Automatic repeat calls | "shall not automatically initiate an internally generated repeat call attempt less than 5 s after the termination of the previous call attempt … no more than 15 repeated call attempts in a repeated call attempt sequence." | Part 2 p.13, §4.4 |

## 6. Android (saved HTML, page dates 2026-12-17; broadcast guide 2026-02-26)

| Item | Value | Where |
|---|---|---|
| Who gets onScreenCall | "This service can be implemented by the default dialer (see TelecomManager.getDefaultDialerPackage()) or a third party app" … "Telecom will bind to a single app chosen by the user which implements the CallScreeningService API" … "The framework binds to the CallScreeningService implemented by the user-chosen app filling the RoleManager.ROLE_CALL_SCREENING role when incoming calls are received (prior to ringing)" | CallScreeningService: class intro; "Becoming the CallScreeningService"; "CallScreeningService Lifecycle" |
| Contacts | "Only calls where the handle scheme is PhoneAccount.SCHEME_TEL are passed for call screening. Further, only calls which are not in the user's contacts are passed for screening, unless the CallScreeningService holds the Manifest.permission.READ_CONTACTS permission or, on Build.VERSION_CODES_FULL.CINNAMON_BUN_2 and above, the MANAGE_CONTACTS permission." | CallScreeningService → onScreenCall |
| Hidden caller ID | Calls with PRESENTATION_RESTRICTED / UNKNOWN / UNAVAILABLE / PAYPHONE "are not provided to the CallScreeningService" | onScreenCall |
| Fields available | only getCallDirection, getCallerNumberVerificationStatus, getConnectTimeMillis, getCreationTimeMillis, getHandle | onScreenCall |
| Response time | "must call respondToCall(Call.Details,CallResponse) within 5 seconds of being bound"; "After this time, the framework will unbind … and ignore its response." | Lifecycle; onScreenCall |
| Blocked call log | "Calls which are blocked/rejected will be logged to the system call log with a call type of CallLog.Calls.BLOCKED_TYPE" | respondToCall |
| setDisallowCall | API 24. "Sets whether the incoming call should be blocked." | CallResponse.Builder |
| setRejectCall | API 24. "disconnected as if the user had manually rejected it. This property should only be set to true if the call is disallowed." | CallResponse.Builder |
| setSkipCallLog | API 24. "should only be set to true if the call is disallowed. Note: Calls will still be logged with type CallLog.Calls.BLOCKED_TYPE … Note: Only the carrier and system call screening apps can use this parameter; this parameter is ignored otherwise." | CallResponse.Builder |
| setSkipNotification | API 24. "Sets whether a missed call notification should not be shown … should only be set to true if the call is disallowed." | CallResponse.Builder |
| setSilenceCall | API 29. "the Telecom framework will not play a ringtone … The call will, however, still be sent to the default dialer app if it is not blocked … only makes sense when the call has not been disallowed" | CallResponse.Builder |
| setRejectedAsMissed | "Added in version 37.2"; build() throws IllegalStateException if it is true without disallow+reject | CallResponse.Builder → build, setRejectedAsMissed |
| Manifest | `<service … android:permission="android.permission.BIND_SCREENING_SERVICE">` with `<action android:name="android.telecom.CallScreeningService"/>` | CallScreeningService intro |
| Role | ROLE_CALL_SCREENING API 29, value "android.app.role.CALL_SCREENING"; request with createRequestRoleIntent (API 29), result RESULT_OK if granted | RoleManager |
| Call.Details | class API 23; getHandle API 23 ("The handle (e.g., phone number)"); getCallDirection API 29; DIRECTION_INCOMING API 29 | Call.Details |
| PHONE_STATE broadcast | Yes: "ACTION_CARRIER_CONFIG_CHANGED, TelephonyIntents.ACTION_*_SUBSCRIPTION_CHANGED, TelephonyIntents.SECRET_CODE_ACTION, ACTION_PHONE_STATE_CHANGED, …" — "OEM telephony apps might need to receive these broadcasts." (link → TelephonyManager#ACTION_PHONE_STATE_CHANGED). Page also says: "avoid registering listeners for them." | Implicit broadcast exceptions |

---

## 7. Composite video — `ITU-R_BT.1700-0_2005_composite_video.pdf` (BT.1700) and `SMPTE_170M-2004_NTSC_from_ITU-R_BT.1700.pdf` (170M)

Used by the analog-camera decoder (`firmware/core/cvbs.c`) and its test signal (`tests/host/cvbs_synth.c`).

| Item | 625-line PAL | 525-line NTSC | Where |
|---|---|---|---|
| Lines per frame, active lines | 625, 576 | 525 | BT.1700 p.4 Table 1 items 1, 1a; 170M p.8 §11.3 |
| Line frequency | 15 625 Hz | 15 734.265 Hz ("227.5 subcarrier cycles per video line") | BT.1700 p.4 item 2; 170M p.8 §11.2 |
| Field frequency | 2fH/625 = 50 Hz | 59.94 Hz; "Field period (derived) 16.6833 ms" | BT.1700 p.4 item 3; 170M p.8 §11.3, p.13 Table 3 |
| Line period H | "Nominally 64 µs" | "Total line period (derived) 63.556 µs" | BT.1700 p.7 Table 2; 170M p.9 Table 2 |
| Line sync pulse | "4.7 ± 0.2 µs" | "4.70 ± 0.10 µs" | BT.1700 p.7 item d; 170M p.9 Table 2 |
| Sync edge (OH) to end of line blanking | 10.5 µs | 9.20 µs (+0.20 / −0.10) | BT.1700 p.7 item b; 170M p.9 Table 2 |
| Front porch (blanking start to OH) | 1.5 µs | 1.5 ± 0.1 µs | BT.1700 p.7 item c; 170M p.9 Table 2 |
| Colour burst | starts 5.6 ± 0.1 µs after OH, 2.25 µs (10 ± 1 cycles) | 9 ± 1 cycles, starting 19 subcarrier cycles after OH | BT.1700 p.8 items g, h; 170M p.9 Table 2 |
| Subcarrier | 4 433 618.75 Hz | 3.579545 MHz | BT.1700 p.4 item 5; 170M p.2 §3.1 |
| Levels | blanking 0, white 700 mV, sync −300 mV, set-up 0 mV | blanking 0, white 100 IRE, "Black (setup) level 7.5", sync −40 IRE | BT.1700 p.8 items 1–4; 170M p.8 Table 1 |
| IRE scale | – | "Composite video systems are normally operated with 140 IRE units = 1.0 V p-p" [so 1 IRE ≈ 7.14 mV, sync ≈ −286 mV] | 170M p.19 Annex B |
| Field-sync (broad) pulse | 27.3 ± 0.1 µs; 2.5 H of them | 27.1 µs (525-line values); 3 lines with "six serrations" | BT.1700 p.11 items m, q; 170M p.13 §13.3 |
| Equalizing pulse | 2.35 ± 0.1 µs; 2.5 H before and after | 2.3 ± 0.1 µs; "six pre-equalizing pulses", "six post-equalizing pulses" | BT.1700 p.11 items l, n, p; 170M p.13 §13.3 |
| Field 2 timing | "At the beginning of each second field, the edge of the field-synchronizing pulse, OV, falls midway between the edges of two line-synchronizing pulses" | (same principle, 2:1 interlace) | BT.1700 p.9 Note 3 |
| [Consequence for the decoder] | [A low run longer than 15 µs can only be a field-sync pulse (line syncs 4.7 µs, equalizing 2.35 µs). Half-lines from one field sync to the next: 625 (PAL) or 525 (NTSC), so counting them tells the standard. The colour subcarrier phase advances by 283.75 cycles per line in PAL (fsc = (1135/4 + 1/625) fH), so 4 neighbouring lines cancel; by 227.5 cycles in NTSC, so 2 lines cancel.] | | inference from BT.1700 p.4 item 6; 170M p.8 §11.2 |
