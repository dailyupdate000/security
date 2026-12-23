**English** | [简体中文](FACTS.zh-CN.md)

# LineGuard datasheet facts (with page numbers)

Every value below was read from the PDF text with `pypdf`. Nothing was filled in from memory. Two PC814 values were read from the scanned page images instead, and their rows say so.

How to read the **Where** column:

- **p.N** is the 1-based page index in the PDF file (what a PDF viewer shows in its page box).
- If the printed page number on the paper is different, it is given as "printed …".
- In DS9405, RM0090 and MCP6002, the PDF index and the printed page number are the same.
- Text in "quotes" is copied from the document.
- Values in **[brackets]** are our own arithmetic or inference, not datasheet text.
- "not found" means we searched the extracted text and did not find the value.

---

## 1. STM32F429 datasheet — `STM32F429_datasheet.pdf` (ST DS9405 Rev 14)

### 1.1 Pins and alternate functions (LQFP100)

Sources: Table 10 "pin and ball definitions" (p.56–70) and Table 12 "alternate function mapping" (p.75–78). The AF numbers come from the column headings of Table 12: AF0 = SYS, AF7 = USART1/2/3, AF13 = DCMI. "Additional function" means an analog or special function, which has no AF number.

| Pin (LQFP100 no.) | Requested function | Exists? | AF / kind | Where |
|---|---|---|---|---|
| PA0 (23) | WKUP | Yes. The pin name is "PA0-WKUP (PA0)" and its additional functions are "ADC123_IN0/WKUP". | Additional function (no AF) | p.57 Table 10 |
| PA1 (24) | ADC123_IN1 | Yes: "ADC123_IN1" | Additional function | p.57 Table 10 |
| PA3 (26) | ADC123_IN3 | Yes: "ADC123_IN3" | Additional function | p.58 Table 10 |
| PA5 (30) | DAC_OUT2 | Yes: "ADC12_IN5/DAC_OUT2". The pin is type TTa. | Additional function | p.58 Table 10 |
| PA6 (31) | ADC12_IN6 (analog camera video input) | Yes: "ADC12_ IN6" in the additional-functions column; pin type FT. (The same pin also offers DCMI_PIXCLK, no longer used.) | Additional function | p.58 Table 10 |
| PA9 (68) | USART1_TX | Yes. Note that PA9 also offers "DCMI_D0" on AF13. | AF7 | p.65; p.75 |
| PA10 (69) | USART1_RX | Yes. Note that PA10 also offers "DCMI_D1" on AF13. | AF7 | p.65; p.75 |
| PC1 (16) | ADC123_IN11 | Yes: "ADC123_ IN11" | Additional function | p.56 Table 10 |
| PC5 (34) | ADC12_IN15 | Yes: "ADC12_ IN15" | Additional function | p.59 Table 10 |

[Result: every requested function exists on the pin we planned for it. The analog camera needs only one analog pin, PA6 (ADC12_IN6); the DCMI pins of the earlier digital-camera design (PA4, PA8, PB6–PB9, PC6–PC9, PC11) are now unused. DAC_OUT2 on PA5 is the audio output.]

### 1.2 Supply current

| Item | Value | Where |
|---|---|---|
| Standby, backup SRAM OFF, LSE + RTC ON | Typ 3.10 µA at VDD = 3.3 V, 25 °C. Max 6.00 µA at 25 °C (max column is at VDD = 3.6 V). | p.106 Table 28 |
| Standby, backup SRAM OFF, RTC + LSE OFF | Typ 2.20 µA at 3.3 V, 25 °C. Max 5.00 µA at 25 °C (3.6 V). | p.106 Table 28 |
| Standby, backup SRAM ON, LSE + RTC ON | Typ 3.60 µA at 3.3 V. Max 7.00 µA at 25 °C. | p.106 Table 28 |
| Standby footnote | "The typical current consumption values are given with PDR OFF (internal reset OFF). When the PDR is OFF … reduced by an additional 1.2 µA." | p.106 Table 28 note 1 |
| Stop, main regulator, flash in Stop mode | Typ 0.40 mA. Max 1.50 mA at 25 °C. | p.105 Table 27 |
| Stop, low-power regulator, flash in Stop mode | Typ 0.29 mA. Max 1.10 mA at 25 °C. | p.105 Table 27 |
| Stop, low-power regulator, flash in deep power-down | Typ 0.23 mA. Max 1.10 mA. | p.105 Table 27 |
| Stop, low-power regulator + under-drive, flash in deep power-down | Typ 0.10 mA. Max 0.40 mA at 25 °C. | p.105 Table 27 |
| Run from flash (ART on), 16 MHz | All peripherals enabled: typ 11 mA, max 13 mA (25 °C). All peripherals disabled: typ 7 mA, max 9 mA. | p.102 Table 24 |
| Run from flash, 90 MHz (no 84 MHz row in the table; 90 MHz is the nearest) | All peripherals enabled: typ 43 mA, max 45 mA. Disabled: typ 20 mA, max 23 mA. | p.102 Table 24 |
| ADC extra current | "add an additional power consumption of 1.6 mA per ADC for the analog part" | p.102 Table 24 note 4 |
| VBAT domain, backup SRAM OFF, LSE + RTC ON | Typ 0.97 µA at VBAT = 3.3 V | p.106 Table 29 |

### 1.3 DAC and ADC

| Item | Value | Where |
|---|---|---|
| DAC RLOAD with the output buffer ON | Minimum 5 kΩ if the load goes to VSSA. Minimum 25 kΩ if the load goes to VDDA. | p.166 Table 86 |
| DAC CLOAD (buffer ON) | Max 50 pF | p.166 Table 86 |
| DAC output impedance with the buffer OFF | Max 15 kΩ. "Minimum resistive load between DAC_OUT and VSS to have a 1% accuracy is 1.5 MΩ." | p.166 Table 86 |
| DAC output range with the buffer ON | 0.2 V to VDDA − 0.2 V | p.166 Table 86 |
| ADC RAIN (external input impedance) | Max 50 kΩ. "See Equation 1 for details." | p.158 Table 75 |
| ADC RADC (sampling switch) | Min 1.5 kΩ, max 6 kΩ. Note 4: "RADC maximum value is given for VDD=1.7 V, and a minimum value for VDD=3.3 V." | p.158 Table 75; p.159 note 4 |
| ADC CADC (sample-and-hold capacitor) | Typ 4 pF, max 7 pF. [pypdf runs the table columns together as "--47pF": no condition, no minimum, typ 4, max 7.] | p.158 Table 75 |
| RAIN formula | RAIN = (k − 0.5) / (fADC × CADC × ln(2^(N+2))) − RADC. This gives the source impedance for an error below 1/4 LSB, where k is the sampling time in ADC cycles. | p.159 Equation 1 |
| Accuracy-table condition | The static accuracy tables are specified with "RAIN < 10 kΩ" | p.160 Table 77 |

---

## 2. RM0090 reference manual — `RM0090_STM32F429_reference_manual.pdf` (Rev 23)

| Item | Value | Where |
|---|---|---|
| Sector 11, 1 MB single-bank (default, DB1M = 0) | "Sector 11 0x080E 0000 - 0x080F FFFF 128 Kbytes" | p.78 Table 8 |
| Sector 11, 2 MB dual-bank | "Sector 11 0x080E 0000 - 0x080F FFFF 128 Kbytes" (last sector of Bank 1) | p.77 Table 6 |
| Caution: 1 MB dual-bank mode (DB1M = 1) | Address 0x080E 0000 is **Sector 19** (Bank 2), not sector 11. Bank 2 starts with Sector 12 at 0x0808 0000. | p.79 Table 9 |
| SNB encoding (F42x/F43x, FLASH_CR bits 7:3 SNB[4:0]) | "0000: sector 0 … 01011: sector 11; 01100–01111: not allowed; 10000: section 12 … 11011 sector 23" [So sector n for n = 12–23 is coded as 0b10000 + (n − 12), which is n + 4.] | p.106 |
| WKUP pin already high when EWUP is set | "An additional wake-up event is detected if the WKUP pin is enabled (by setting the EWUP bit) when the WKUP pin level is already high." EWUP=1 means the pin is "forced in input pull down configuration (rising edge on WKUP pin wakes-up the system from Standby mode)". | p.149 PWR_CSR bit 0 WUF note and bit 8 EWUP |
| Standby entry condition | Standby is entered only if "WUF bit is cleared". Exit happens on a "WKUP pin rising edge". | p.137 Table 31 |
| [Consequence] | [If the PIR output is already high when EWUP is set, WUF gets set. Firmware must set EWUP, then clear WUF (CWUF), then enter Standby. Even then, wake-up needs a *new* rising edge. A pin that stays high will not wake the chip. So check that PA0 is low before entering Standby, or use the RTC wake-up timer as a backup.] | — |
| VOS scales, STM32F42x/43x | "VOS[1:0] = '0x01' [Scale 3]: max fHCLK 120 MHz; '0x10' [Scale 2]: 144 MHz, 168 MHz with over-drive; '0x11' [Scale 1]: 168 MHz, 180 MHz with over-drive". The over-drive is "not available when VDD ranges from 1.8 to 2.1 V". | p.80 note |
| VOS bits | PWR_CR bits 15:14: "01: Scale 3 mode; 10: Scale 2 mode; 11: Scale 1 mode (reset value)". "When the PLL is OFF, the voltage scale 3 is automatically selected." | p.146 |
| Flash wait states, 2.7–3.6 V (F42x/F43x) | 0 WS ≤ 30 MHz; 1 WS ≤ 60; 2 WS ≤ 90; 3 WS ≤ 120; 4 WS ≤ 150; 5 WS ≤ 180 MHz | p.81 Table 12 |
| ADC conversion time | "Tconv = Sampling time + 12 cycles" (12-bit). Minimum per resolution: "12 bits: 3 + 12 = 15 ADCCLK cycles; 10 bits: 3 + 10 = 13 ADCCLK cycles; 8 bits: 3 + 8 = 11; 6 bits: 3 + 6 = 9" | p.399; p.401 |
| ADC_CR1 RES[1:0] | "00: 12-bit (15 ADCCLK cycles); 01: 10-bit (13 ADCCLK cycles); 10: 8-bit (11 ADCCLK cycles); 11: 6-bit (9 ADCCLK cycles)" | p.418 |
| ADC_CR2 DDS (bit 9) | "1: DMA requests are issued as long as data are converted and DMA=1" [needed for circular DMA] | p.421 |
| ADC_CCR ADCPRE (bits 17:16) | "00: PCLK2 divided by 2; 01: PCLK2 divided by 4; 10: … by 6; 11: … by 8". "The clock is common for all the ADCs." | p.430 |
| ADC1 DMA request | DMA2 **Channel 0**, on **Stream 0** or **Stream 4** | p.310 Table 44 |
| [Video sampling settings] | [PCLK2 = 84 MHz / 4 = 21 MHz ADC clock (DS9405 Table 75 allows 0.6–36 MHz at VDDA 2.4–3.6 V); 10-bit with 3 sampling cycles = 13 cycles → 1.615 MS/s. Datasheet Table 75 gives 2 MS/s at 12 bits for fADC = 30 MHz.] | inference |
| RTC wake-up timer WUCKSEL[2:0] | "000: RTC/16; 001: RTC/8; 010: RTC/4; 011: RTC/2; 10x: ck_spre (usually 1 Hz); 11x: ck_spre and 2^16 is added to the WUT counter value" | p.816 RTC_CR |
| Backup registers | "20 backup registers (80 bytes)". They are reset by a tamper event. | p.795 |

---

## 3. Analog camera input (no camera datasheet)

A cheap analog camera has no datasheet worth the name; what matters is the signal standard, which is in `docs/standards` (ITU-R BT.1700 and SMPTE 170M, see `docs/standards/FACTS.md` section 7). The input circuit uses these facts from this file:

| Item | Value | Where |
|---|---|---|
| ADC limits for 1.6 MS/s | fADC ≤ 36 MHz, sampling time ≥ 3 cycles, CADC typ 4 / max 7 pF, RADC 1.5–6 kΩ, RAIN formula | DS9405 p.158–159 Table 75, Equation 1 (section 1.3 above) |
| Sync-tip clamp diode | BAT54: VF at 0.1 mA typ 0.22 V, max 0.24 V; at 1 mA typ 0.29 V; capacitance typ 7.6 pF at 1 V | BAT54 p.2 (section 8) |
| 12 V for the camera | MT3608 boost: input 2–24 V, "Up to 28V Output Voltage", EN high ≥ 1.5 V, shutdown 0.1 µA | MT3608 p.1–3 (section 5) |
| [RAIN check] | [Equation 1 with k = 3, fADC = 21 MHz, N = 10, CADC = 7 pF, RADC = 1.5 kΩ (VDD = 3.3 V) gives RAIN ≤ about 0.55 kΩ without an external capacitor. The input has 560 pF directly on the pin, 80 times CADC, so each sample takes its charge from that capacitor: the error is at most 7/567 ≈ 1.2 % of the change since the previous sample, which the following RC filter section tolerates.] | inference |

---

## 4. AM312 PIR — `AM312_PIR_datasheet.pdf`

| Item | Value | Where |
|---|---|---|
| Supply range (operating) | 2.7 – 3.0 (typ) – 3.3 V | p.3 "Working Conditions" |
| Absolute max supply | −0.3 to **3.6 V** | p.3 "Maximum Ratings" |
| Working current | Min 12, typ 15, max **20 µA** (25 °C, VDD = 3 V) | p.3 |
| Output high | IOH −10 mA with "VOH>(VDD-1V)" | p.3 |
| Output high delay (hold) time TOH | 2.3 s typ (no "adjustable" note on this row) | p.3 |
| Blockade time TOL | 2.3 s, "Non-adjustable" | p.3 |
| Detection distance / angle | not found as a number in the text. The "X-Y sectional view" figure axis runs 3–12 m on each side. | p.6 |

[This sensor must run from the 3.3 V rail. It must never be fed straight from a Li-ion cell, because 4.2 V is more than the 3.6 V absolute maximum.]

---

## 5. Power parts

| Part | Item | Value | Where |
|---|---|---|---|
| HT7333 | Quiescent current | Typ 3.5 µA, max 7.0 µA (no load) | HT73xx p.4 "HT7333, +3.3V Output Type" |
| HT7333 | Dropout | Typ 90 mV at IOUT = 40 mA | p.4 |
| HT7333 | Max output current | 250 mA min (VIN 4.3 V, VOUT ≥ 2.97 V) | p.4 |
| HT7333 | Input voltage | Max 12 V | p.4 |
| TP4056 | Battery drain when the input is removed | "TP4056 enters low power sleep mode, dropping BAT pin's current to less than 2uA". The table gives standby-mode BAT current at VBAT = 4.2 V as typ −2.5, max −6 [µA; the unit cell did not extract cleanly]. | p.2 |
| TP4056 | Charge voltage | 4.137 / 4.2 / 4.263 V | p.2 |
| DW01A-G | Supply current | Typ 3.0 µA, max 6.0 µA at VCC = 3.9 V | p.9 (printed 9/19) |
| DW01A-G | Overcharge / overdischarge trip | 4.30 V / 2.40 V | p.9 |
| MT3608 | Input range | 2 – 24 V | p.3 |
| MT3608 | Max output | "Up to 28V Output Voltage" | p.1 |
| MT3608 | Shutdown current | Typ 0.1 µA, max 1 µA (VEN = 0 V) | p.3 |
| MT3608 | EN | "A high input at EN turns on the converter, and a low input turns it off." EN high ≥ 1.5 V, low ≤ 0.4 V. | p.2, p.3 |
| MT3608 | No-load current while running | 100 µA (PFM, no switching) / 1.6 mA (PWM) | p.3 |
| AO3401A | VDS | −30 V | p.1 |
| AO3401A | VGS(th) | −0.5 / −0.9 / −1.3 V | p.2 |
| AO3401A | RDS(on) | At VGS −4.5 V: typ 47, max 60 mΩ. At −2.5 V: typ 60, max 85 mΩ. | p.2 |
| AO3400A | VDS | 30 V | p.1 |
| AO3400A | VGS(th) | 0.65 / 1.05 / 1.45 V | p.2 |
| AO3400A | RDS(on) | At VGS 4.5 V: typ 19, max 32 mΩ. At 2.5 V: typ 24, max 48 mΩ. | p.2 |
| AO3400A / AO3401A | VGS limit | IGSS is tested at ±12 V [±12 V gate rating] | p.2 |

---

## 6. Relays (Huike)

| Item | HK4100F (SPDT) | HK19F (DPDT) | Where |
|---|---|---|---|
| 3 V coil current (three power options) | 50 / 67 / 120 mA | 50 / 67 / 120 mA | HK4100F p.1; HK19F p.1 |
| 3 V coil resistance | 60 / 45 / 25 Ω | 60 / 45 / 25 Ω | p.1 |
| Coil power options | 0.15 W / 0.2 W / 0.36 W | same | p.1 |
| Pick-up (must operate) | "75% of the Rated Voltage" [= 2.25 V for the 3 V coil] | "80% of the Rated Voltage" [= 2.4 V] | p.1 |
| Must release | "10% of the Rated Voltage" [= 0.3 V] | "10%" [= 0.3 V] | p.1 |
| **Max allowable coil voltage** | "130% of the Rated Voltage" [= **3.9 V**] | "130%" [= **3.9 V**] | p.1 |
| Contact rating | 3 A 250 VAC, 3 A 30 VDC | 1 A 125 VAC, 1 A 24 VDC | p.1 |
| Dielectric strength, coil to contact | 1,000 VAC for 1 min | 1,000 VAC for 1 min | HK4100F p.2; HK19F p.2 |
| Dielectric strength, between open contacts | 500 VAC | 550 VAC | p.2 |
| Operate / release time | 6 ms / 4 ms max | 6 ms / 4 ms max | p.1–2 |

[A full Li-ion cell (4.2 V) is above the 3.9 V maximum. The coil must be driven from the 3.3 V rail, not from the battery directly. The 3 V, 0.15 W coil draws 50 mA, so any relay that is held on for long periods costs battery life. Prefer the off-hook relay only during a call.]

---

## 7. Optocouplers

| Item | PC817 (Sharp PC817XxNSZ1B) | PC814 (Sharp PC814X) | Where |
|---|---|---|---|
| CTR | "50% to 400% (at IF=5mA,VCE=5V,Ta=25℃)". IC 2.5–30 mA at IF 5 mA. | IC 0.2–3.0 mA at IF = ±1 mA, VCE = 5 V [= CTR 20 %–300 %] | PC817 p.1, p.4; PC814 p.6 (printed 5/8), read from the scan image |
| Isolation voltage | Viso(rms) 5 kV | Viso 5 kVrms, "AC for 1 min, 40 to 60%RH" | PC817 p.1, p.4; PC814 p.5 (printed 4/8), read from the scan image |
| LED forward voltage | Typ 1.2 V, max 1.4 V at IF 20 mA | Typ 1.2 V, max 1.4 V at IF ±20 mA | PC817 p.4; PC814 p.6 (scan) |
| VCEO | BVCEO min 80 V | 35 V | PC817 p.4; PC814 p.5 |
| Input forward current max | — | ±50 mA | PC814 p.5 |

---

## 8. Diodes, transistor, op-amp, protection, transformer, LED, cell

| Part | Item | Value | Where |
|---|---|---|---|
| MB6S (Vishay) | VRRM | 600 V | p.1 |
| MB6S | IF(AV) | 0.5 A on glass-epoxy PCB (0.8 A on aluminium substrate). IFSM 35 A. | p.1 |
| BAT54 (onsemi BAT54L) | VF at 1 mA | Typ 0.29 V, max 0.32 V | p.2 |
| 1N4148 (Vishay) | VRRM / IF | 100 V / 300 mA. VF max 1 V at 10 mA. | p.1, p.2 |
| BZX55 / BZX79 | Power | 500 mW | BZX55 p.1; BZX79 p.1 |
| MJE340 | VCEO | 300 V | p.1 |
| MJE340 | PD | 20 W at TC = 25 °C (case temperature, so a heatsink is assumed) | p.1 |
| MJE340 | hFE | 30 – 240 at IC = 50 mA, VCE = 10 V | p.1 |
| MCP6002 | Supply | 1.8 – 6.0 V | p.1, p.3 |
| MCP6002 | IQ per amplifier | Min 50, typ 100, max 170 µA | p.3 |
| MCP6002 | GBW | 1.0 MHz typ | p.4 |
| MCP6002 | Rail-to-rail | "Rail-to-Rail Input/Output". VCMR VSS − 0.3 to VDD + 0.3 V. Output swing within 25 mV of the rails. | p.1, p.3 |
| P3100SB (P3100SBLRP) | VDRM | 275 V min at IDRM = 5 µA | p.2 |
| P3100SB | VS (switching) | 350 V max at 100 V/µs | p.2 |
| P3100SB | IH (holding) | 150 mA min | p.2 |
| P3100SB | Capacitance | 20 – 35 pF (1 MHz, 2 V) | p.2 |
| TRF250-120 | Hold / trip current | 0.120 A / 0.240 A at 20 °C | p.1 Table II |
| TRF250-120 | Max voltage | "Maximum Continuous Operating Voltage (VMCO): 60VDC". The fault rating is "250 VRMS, 3A, 10 applications". | p.1 |
| TRF250-120 | Resistance | 4.0 – 8.0 Ω (R1max 16 Ω one hour after a trip) | p.1 |
| TY-305P (Triad) | Impedance | 600 Ω : 600 Ω | p.1 |
| TY-305P | Max DC current | 100 mA | p.1 |
| TY-305P | DCR | Primary 108 Ω, secondary 61 Ω | p.1 |
| TY-305P | Isolation | "Dielectric Strength: (FCC 68.304) – 1500VAC" | p.1 |
| TY-305P | Insertion loss / band | 1.5 dB typ. Voice/data 300 – 3500 Hz. | p.1 |
| TY-307P | DC current / DCR | 0 mA DC (needs a series capacitor). DCR 43 Ω / 61 Ω. Insertion loss 1.0 dB. | p.1 |
| TSHG6200 (Vishay) | Wavelength | λp 850 nm | p.1, p.2 |
| TSHG6200 | IF max | 100 mA DC. IFSM 1 A (tp = 100 µs). | p.1 |
| TSHG6200 | Radiant intensity | Min 100, typ 230, max 420 mW/sr at IF 100 mA. Half-angle ±10°. | p.2 |
| TSHG6200 | VF | Typ 1.6 V, max 1.8 V at 100 mA | p.2 |
| Samsung INR18650-35E | Capacity | Min 3,350 mAh (0.2 C discharge to 2.65 V) | p.3 §3.1 |
| Samsung 35E | Nominal voltage | 3.60 V | p.3 §3.3 |
| Samsung 35E | Discharge cut-off | 2.65 V | p.3 §3.9 |
| Samsung 35E | Charge voltage | 4.2 V | p.3 §3.2 |
