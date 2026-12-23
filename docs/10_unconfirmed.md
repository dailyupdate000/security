**English** | [简体中文](10_unconfirmed.zh-CN.md)

# 10. What is not confirmed yet

This is a list of known open points. Everything was designed from the
datasheets and standards in `docs/` and tested on a PC simulation. **No
hardware has been built, the firmware has never run on a real STM32F429, and
the app has never been installed on a real phone.** Check each point below
during bring-up ([07_bring_up_and_testing.md](07_bring_up_and_testing.md)).

## 10.1 Telephone line

| # | Point | Why it is open | How to check |
|---|---|---|---|
| 1 | **Line-idle check vs. the on-hook leakage limit.** The check draws about 0.18 mA for 60 ms every 5 s. ETSI ES 203 021-3 §4.4.1 allows only the current of a 4 MΩ resistor (≤ 12.5 µA at 50 V). | Averaged over 5 s it is about 2 µA, but the limit is not written as an average. This is a documented deviation. | Ask whether your exchange or line test reports "leakage". If it does, raise `LG_LINE_POLL_MS` or replace the check with a high-impedance comparator |
| 2 | **Call waiting.** If the line has call waiting, a call to the home number during the device's call is heard as a beep, not a busy tone. | The simulation has no call waiting | Test once; most lines let you turn the service off |
| 3 | **Ringback / busy cadence in your country.** The classifier wants ringback "off" ≥ 1.8 s. Some countries use shorter gaps (Egypt 1.0 s, Syria 0.5 s; ITU OB 955 annex). | Only CN, DE, US and UK cadences were simulated | Listen on the debug port: the call result must be "ringback heard" or "busy tone". Change `LG_RINGBACK_OFF_MIN_MS` if needed |
| 4 | **Loop current sense with the PC817 (U7).** The firmware reads the optocoupler as an analog value and treats a drop below 70 % as "house phone lifted". | The PC817 current-transfer ratio varies 50-600 % between parts and with temperature | Lift a phone during a test call (§7.2.7). Adjust `LG_LOOP_DROP_RATIO` or R52 |
| 5 | **DTMF send level.** About -10 dBV high tone was calculated from the DAC, op-amp and the transformer data. | The transformer loss and the line impedance are estimates | Measure across the line with a 600 Ω load, or simply check that the exchange accepts the digits. Trim `LG_DTMF_AMPL` |
| 6 | **Carrier charges and voicemail.** A rejected call is normally free. If the mobile is switched off, the network may divert the call to voicemail, which answers and may charge. | Depends on your carrier | The device hangs up when it hears a voice. Check your bill after the first tests |
| 7 | **Line voltage rules in your country.** The ring detector and the line protection follow ETSI and typical CN values | Many countries differ | Read [04_telephone_interface.md](04_telephone_interface.md) §4.6 |
| 27 | **Mains power cut on a fibre line.** The device runs on its own battery, but a fibre modem (光猫) needs mains power. Without a UPS on the modem, the device cannot send alerts during a power cut | Depends on how your line is delivered | Test as in [03_user_guide.md](03_user_guide.md) §3.1: switch off the modem's power and listen for a dial tone |

## 10.2 MCU and power

| # | Point | Why it is open | How to check |
|---|---|---|---|
| 8 | **LSE crystal on the core board.** Without it, timing uses the LSI (±~50 %), so delays and the 24 h counters drift | Depends on your board | The debug port prints "RTC: no 32.768 kHz crystal, using LSI" |
| 9 | **Standby current including the watchdog wake-ups** (~3 µA + ~0.6 µA estimated) | The wake-up cost is a guess | §7.3 |
| 10 | **Relay pull-in at a low cell.** The coils run from 3V3 (pull-in 75 % = 2.25 V). Below about 3.4 V the LDO stops regulating and the rail falls with the cell | Datasheet margin only | Run a test at a cell voltage of 3.3 V |
| 11 | **Total standby current ~29 µA** | Sum of datasheet typicals | §7.3 |

## 10.3 Camera and vision

| # | Point | Why it is open | How to check |
|---|---|---|---|
| 12 | **Real cameras vs. the standard.** The decoder was tested only with a simulated signal built from ITU-R BT.1700 / SMPTE 170M. Cheap cameras may have unusual sync shapes, a wrong line count, or a signal level far from 1 V p-p | Not tried on a camera | The debug line `camera: PAL/NTSC, sync amplitude ... mV`; [07](07_bring_up_and_testing.md) §7.2 step 4 |
| 13 | **AHD / TVI / CVI cameras.** Many "analog" CCTV cameras send high-definition analog formats by default; those are not decoded | Depends on the camera | Check on a TV first; set the camera to CVBS |
| 14 | **Can the CPU keep up while hunting for the field start?** At 84 MHz it has about 52 CPU cycles per sample. The loop is short, but this was not measured; if it falls behind it skips ahead and tries again (up to 120 ms) | Not run on the MCU | If `no field sync` appears with a good signal, raise the clock or check the loop with a scope on a spare pin |
| 15 | **Input filter and clamp values** (2 x 330 Ω / 560 pF, BAT54 clamp to ~0.4 V) come from calculation and simulation | Not built | Look at PA6 with a scope: sync tips at ~0.4 V, white at ~1.4 V |
| 16 | **Camera current and start-up time** (0.5-0.6 A from the cell for ~4 s per check; picture within 3 s) are typical values, not measured | Depends on the camera | Measure the battery current during a check (§7.3) |
| 17 | **Person-detection accuracy.** Only synthetic scenes were tested | No real images | Walk tests in your room, §5.5 |

## 10.4 Android

| # | Point | Why it is open | How to check |
|---|---|---|---|
| 18 | **Phone makers' changes.** Some brands (e.g. with aggressive battery savers) restrict or replace call screening | Only the Android reference was read | Use the "sample alarm" and `*8#` test after installing |
| 19 | **Contacts.** With the home number saved in Contacts, the app needs READ_CONTACTS (per the reference). Not tried | Not installed on a phone | Test both ways |
| 20 | **The home number is shown in full.** If the exchange hides the caller ID ("private number"), Android does not pass the call to the app at all, and the phone rings | Depends on your line | Make sure the home line sends caller ID (CLIP) |
| 21 | **Redial rule on a real network.** What a caller at home hears when the first try is rejected (busy tone or an announcement), and whether a second call within 25 s gets through quickly, depend on the operator. The device side (45 s between its calls) was tested only in the simulator | Not tried on a phone line | Call the mobile from the house phone twice within 25 s; the second call must ring |

## 10.5 PCB

| # | Point | Why it is open | How to check |
|---|---|---|---|
| 22 | **Import into Altium Designer 15.** The EAGLE XML files are checked for consistency, but were not opened in Altium | Altium is not installed here | [11_pcb_altium.md](11_pcb_altium.md) §11.2 |
| 23 | **Footprints marked "common"** (RJ11, RCA, DC socket, 18650 holder, TP4056 / MT3608 modules, tactile switch) are typical sizes, not from a datasheet in `docs/datasheets` | Makers differ | Lay each part on a 1:1 print of the board before ordering |
| 24 | **HK19F view direction.** The drawing does not say "bottom view"; it is taken as one | Not printed in the spec | Try the relay on a 1:1 print; with the coil pins at the right end the pattern must match |
| 25 | **TY-305P key pins** 1, 4, 5, 8: their offset is unclear in the drawing, so they get 2.8 mm holes | Drawing hard to read | Fit a real transformer |
| 26 | **The board is not routed.** Placement is a first draft | Routing is left to Altium | Rules in [11_pcb_altium.md](11_pcb_altium.md) §11.4 |
