**English** | [简体中文](README.zh-CN.md)

# LineGuard offline datasheet library

All files in this folder are real PDF documents that were downloaded once and are kept here so the project can be developed offline. Every file was checked: it starts with `%PDF`, it opens in `pypdf`, and its page count is listed below. `SHA256SUMS` holds a checksum for each file. To check them, run `sha256sum -c SHA256SUMS` in Git Bash.

The facts we took from these PDFs, with page numbers, are in [FACTS.md](FACTS.md).

"Manufacturer" means the file came from the maker's own website. "Mirror" means the maker does not offer the file (or blocks downloads), so a copy of the maker's own document was taken from another website. The site is named in the table. A mirror copy is still the maker's document, but the revision may be older than the maker's current one.

Note: some files (DW01x, MCP6002) carry a PDF "owner password". They open normally in any reader with no password, and printing and copying text work.

## 1. Microcontroller and battery

| File | Pages | What it is | Publisher / doc number / revision | Source |
|---|---|---|---|---|
| STM32F429_datasheet.pdf | 240 | STM32F427xx/STM32F429xx datasheet (pins, alternate functions, electrical characteristics) | STMicroelectronics DS9405 Rev 14 | **Not included in this repository.** Download it from st.com by its document number |
| RM0090_STM32F429_reference_manual.pdf | 1743 (printed 1/1741 …) | STM32F405/415/407/417/427/437/429/439 reference manual (registers) | STMicroelectronics RM0090 Rev 23 | **Not included in this repository.** Download it from st.com by its document number |
| Samsung_INR18650-35E_spec.pdf | 19 | Samsung 18650 Li-ion cell, 3500 mAh class | Samsung SDI, spec INR18650-35E Ver. 1.1 (9 July 2015) | Mirror (orbtronic.com), copied from the battery-guardian project |

## 2. Camera and motion sensor

| File | Pages | What it is | Publisher / doc number / revision | Source |
|---|---|---|---|---|
| AM312_PIR_datasheet.pdf | 6 | AM312 digital pyroelectric (PIR) sensor manual | Nanyang Senba Optical & Electronic Co. (nysenba.com), "Sensor Manual" | Mirror (image.micros.com.pl) |
| (analog camera) | – | Any cheap CCTV / FPV camera with a composite-video (CVBS, "AV") output. These have no useful datasheet; the signal is defined by ITU-R BT.1700 and SMPTE 170M, saved in `docs/standards` | – | – |

## 3. Power supply

| File | Pages | What it is | Publisher / doc number / revision | Source |
|---|---|---|---|---|
| HT73xx_LDO_datasheet.pdf | 9 | HT73xx series low-power LDO (includes HT7333, 3.3 V) | Holtek, Rev. 1.60, 4 Aug 2018 | Mirror (static.chipdip.ru) |
| TP4056_datasheet.pdf | 3 | TP4056 1 A standalone linear Li-ion charger (English version) | NanJing Top Power ASIC Corp. | Mirror (SparkFun CDN) |
| DW01x_DW01A_datasheet.pdf | 19 | DW01x one-cell Li-ion/polymer protection IC (includes DW01A-G) | Fortune Semiconductor, DW01x-DS-17_EN, Rev. 1.7 (cover says "REV. 1.77"), May 2014 | Mirror (atta.szlcsc.com = LCSC) |
| MT3608_datasheet.pdf | 7 | MT3608 1.2 MHz 2 A step-up converter | Aerosemi Technology | Mirror (olimex.com) |
| AO3401A_datasheet.pdf | 5 | AO3401A 30 V P-channel MOSFET | Alpha & Omega Semiconductor | Manufacturer (aosmd.com) |
| AO3400A_datasheet.pdf | 5 | AO3400A 30 V N-channel MOSFET | Alpha & Omega Semiconductor | Manufacturer (aosmd.com) |

## 4. Telephone-line interface

| File | Pages | What it is | Publisher / doc number / revision | Source |
|---|---|---|---|---|
| HK4100F_relay_spec.pdf | 7 | HK4100F SPDT (1C) subminiature relay, coils 3–24 V (bilingual Chinese/English spec) | Ningbo Huike New Era Electrical Appliances Co. | Mirror (atta.szlcsc.com = LCSC) |
| HK19F_relay_spec.pdf | 7 | HK19F DPDT (2C) signal relay, coils 3–24 V (bilingual Chinese/English spec) | Ningbo Huike New Era Electrical Appliances Co. | Mirror (atta.szlcsc.com = LCSC) |
| PC817_datasheet.pdf | 14 | PC817XxNSZ1B series DC-input phototransistor optocoupler | Sharp, Sheet No. OP18002EN, 15 Jan 2018 | Manufacturer (global.sharp) |
| PC814_datasheet.pdf | 12 | PC814X AC-input (bidirectional LED) phototransistor optocoupler, scanned spec sheet | Sharp, spec ED-96197XB, 23 Jan 1998 | Mirror (hobbielektronika.hu). Sharp no longer publishes it (part is old). This is a scan, so most text is not searchable. |
| MB6S_datasheet.pdf | 5 | MB2S/MB4S/MB6S 0.5 A miniature bridge rectifier | Vishay General Semiconductor, doc 88661, rev. 31-Oct-2025 | Manufacturer (vishay.com) |
| BAT54_datasheet.pdf | 6 | BAT54L Schottky barrier diode | onsemi, BAT54LT1/D Rev. 18, Nov 2024 | Manufacturer (onsemi.com) |
| 1N4148_datasheet.pdf | 4 | 1N4148 small-signal fast switching diode | Vishay, doc 81857 Rev. 1.6, 07-Nov-2024 | Manufacturer (vishay.com) |
| BZX55_datasheet.pdf | 6 | BZX55 series 500 mW zener diodes | Vishay, doc 85604 Rev. 2.0, 07-Nov-2024 | Manufacturer (vishay.com) |
| BZX79_datasheet.pdf | 6 | BZX79C2V4–BZX79C18 500 mW zener diodes | onsemi, BZX79C2V4/D Rev. 5, Dec 2023 | Manufacturer (onsemi.com) |
| MJE340_datasheet.pdf | 6 | MJE340 300 V NPN medium-power transistor | onsemi, MJE340/D Rev. 15, Apr 2026 | Manufacturer (onsemi.com) |
| MCP6002_datasheet.pdf | 50 | MCP6001/1R/1U/2/4 1 MHz low-power rail-to-rail op-amp | Microchip, DS20001733L | Manufacturer (microchip.com) |
| P3100SB_SIDACtor_datasheet.pdf | 5 | Pxxx0SxL SIDACtor protection thyristors, DO-214AA (lists P3100SBLRP) | Littelfuse, revised 02/23/17 | Mirror (farnell.com). littelfuse.com blocked automated download. |
| TRF250-120_PTC_spec.pdf | 2 | TRF250-120 PolySwitch telecom PTC, 0.12 A hold, 250 V-rated | Littelfuse, SCD26212 Rev G, 26 Jul 2016 | Mirror (cdn.components.ru) |
| TY-305P_line_transformer.pdf | 1 | TY-305P 600 Ω : 600 Ω data/voice coupling transformer, 100 mA DC allowed | Triad Magnetics, published 31 May 2019 | Manufacturer (triadmagnetics.com) |
| TY-307P_line_transformer.pdf | 1 | TY-307P 600 Ω : 600 Ω data/voice coupling transformer, no DC allowed (use with a series capacitor) | Triad Magnetics, published 31 May 2019 | Manufacturer (triadmagnetics.com) |

## 5. Illumination

| File | Pages | What it is | Publisher / doc number / revision | Source |
|---|---|---|---|---|
| TSHG6200_IR_LED_datasheet.pdf | 5 | TSHG6200 850 nm, 5 mm (T-1¾) high-speed IR emitting diode | Vishay, doc 81078 Rev. 2.1, 17-Mar-2025 | Manufacturer (vishay.com) |

## Documents we could not get, and what we used instead

| Wanted | What happened | Used instead |
|---|---|---|
| Bourns SM-LP-5001 600:600 Ω transformer | bourns.com returned an HTML page, not a PDF | Triad TY-305P and TY-307P (manufacturer PDFs) |
| Everlight IR333 850 nm LED | No real PDF found | Vishay TSHG6200 (manufacturer PDF) |
| Littelfuse TR600-150 (600 V PTC) | Not searched further after TRF250-120 was found | TRF250-120 spec (mirror) |
| Sharp PC814 from sharp's own site | Not on global.sharp anymore (old part) | Sharp spec ED-96197XB scan (mirror) |
| Littelfuse P3100SB from littelfuse.com | Site returned HTTP 403 / HTML to the downloader | Littelfuse Pxxx0SxL datasheet copy from Farnell |
| Holtek HT73xx from holtek.com | No direct PDF link found | Holtek Rev. 1.60 copy (mirror) |
| Songle SRD-03VDC-SL-C | Not needed: both Huike relays were found | None |

Other mirror files that were downloaded and then left out (they duplicate the files above or are older versions): OV7670 datasheet v1.01 (2005), HT73xx-1 and HT73xx-7 variant datasheets, a Huike HK4100F datasheet from chipdip, an Ever-way HK19F datasheet, the Littelfuse telecom PTC catalog, a Vishay MB6S 2013 revision, and the Songle SRD sheet.
