**English** | [简体中文](README.zh-CN.md)

# LineGuard offline standards library

Real documents, saved as files on 2026-12-22, so the project can be developed with no
network. Every PDF was checked: it starts with `%PDF` and opens in pypdf (page counts
below are pypdf counts). Each PDF has a `.txt` beside it: the pypdf text extract, with
`=====PAGE N=====` markers (N = 1-based PDF page index, the same "p.N" used in
[FACTS.md](FACTS.md)). The PDF is authoritative; the text is for `grep`.

Checksums: [SHA256SUMS](SHA256SUMS). Licences and attribution: [ATTRIBUTION.txt](ATTRIBUTION.txt).
Extracted numbers with page references: [FACTS.md](FACTS.md).

| File | Pages | What it is | Publisher / number / version or date | Source site |
|---|---|---|---|---|
| `ITU-T_Q.23_1988_DTMF_push-button_sets.pdf` (+ `.txt`) | 4 | DTMF: the 8 frequencies, ±1.8 % sending tolerance, distortion ≥ 20 dB down | ITU-T Rec. Q.23, Blue Book Fascicle VI.1 (11/1988) | itu.int (rec/T-REC-Q.23) |
| `ITU-T_Q.24_1988_MFPB_signal_reception.pdf` (+ `.txt`) | 5 | DTMF receiver parameters; Annex A table of values used by NTT, AT&T, Danish, Australian, Brazilian administrations | ITU-T Rec. Q.24, Blue Book Fascicle VI.1 (11/1988) | itu.int (rec/T-REC-Q.24) |
| `ITU-T_E.180_1998_tones.pdf` (+ `.txt`) | 19 | General limits for dial, ringing, busy, congestion and other tones (frequencies, cadences, levels) | ITU-T Rec. E.180/Q.35 (03/1998) | itu.int (rec/T-REC-E.180) |
| `ITU-T_OB955_Annex_2010_national_tones_E.180.pdf` (+ `.txt`) | 33 | **The country list**: "Various tones used in national networks (according to ITU-T Recommendation E.180 (03/1998))", position on 1 May 2010. This is the maintained successor of E.180 Supplement 2 | Annex to ITU Operational Bulletin No. 955 (1.V.2010), ITU TSB (publication T-SP-E.180-2010) | itu.int (pub/T-SP-E.180-2010) |
| `ETSI_ES_203_021-1_v020101.pdf` (+ `.txt`) | 19 | Part 1: General aspects (definitions incl. reference impedance ZR, RJ11 connector contacts 3/4) | ETSI ES 203 021-1 V2.1.1 (2005-08) | etsi.org/deliver |
| `ETSI_ES_203_021-2_v020102.pdf` (+ `.txt`) | 28 | Part 2: Basic transmission and protection of the network from harm (sending levels, no DC feeding, **automatically repeated call attempts**) | ETSI ES 203 021-2 V2.1.2 (2006-01) | etsi.org/deliver |
| `ETSI_ES_203_021-3_v020102.pdf` (+ `.txt`) | 50 | Part 3: Basic interworking with the PSTN (on-hook leakage, ringer impedance, ring detection, loop current, off-hook DC mask, automatic dialling, **DTMF table, levels and timing**, release) | ETSI ES 203 021-3 V2.1.2 (2006-01) | etsi.org/deliver |
| `ITU-R_BT.1700-0_2005_composite_video.pdf` (+ `.txt`) | 23 | Composite video (the "AV" signal of analog cameras): 625-line PAL line and field timing, levels (blanking 0, white 700 mV, sync -300 mV), field-sync pulses | ITU-R Rec. BT.1700-0 (02/2005, editorial amendments 2007) | itu.int (rec/R-REC-BT.1700, zip "ZPF-E") |
| `SMPTE_170M-2004_NTSC_from_ITU-R_BT.1700.pdf` (+ `.txt`) | 21 | NTSC composite video: line timing (63.556 us, sync 4.7 us), levels in IRE (sync -40, setup 7.5, white 100; 140 IRE = 1 V p-p), vertical sync block | SMPTE 170M-2004, included by ITU in the BT.1700 download (BT.1700 Part A refers to it) | itu.int (same zip) |
| `android_CallScreeningService.html` / `.txt` | – | API reference: CallScreeningService (lifecycle, 5 s limit, which calls are screened, manifest example) | Android Developers, page last updated 2026-12-17 | developer.android.com |
| `android_CallScreeningService.CallResponse.Builder.html` / `.txt` | – | API reference: setDisallowCall / setRejectCall / setSilenceCall / setSkipCallLog / setSkipNotification … | Android Developers, 2026-12-17 | developer.android.com |
| `android_RoleManager.html` / `.txt` | – | API reference: RoleManager, ROLE_CALL_SCREENING, createRequestRoleIntent | Android Developers, 2026-12-17 | developer.android.com |
| `android_Call.Details.html` / `.txt` | – | API reference: Call.Details (getHandle, getCallDirection …) | Android Developers, 2026-12-17 | developer.android.com |
| `android_broadcast-exceptions.html` / `.txt` | – | Guide: implicit broadcast exceptions (Android 8.0+) | Android Developers, 2026-02-26 | developer.android.com |
| `ATTRIBUTION.txt` | – | Licence / attribution notes | – | – |
| `FACTS.md` | – | Extracted values with page / section references | – | – |
| `SHA256SUMS` | – | SHA-256 of every file above | – | – |

## Notes

- **E.180 Supplement 2** itself (Blue Book Fascicle II.2, 1988) was not found as a
  separate free download; ITU now maintains that list as the Operational Bulletin annex
  above (OB 955, 2010). Later changes are published only as numbered amendments in
  individual Operational Bulletins and are **not** included in this file.
- **Q.23 Figure 1** (key-to-frequency layout) is a drawing; pypdf extracts no text from
  it. The same assignment appears as a text table in ETSI ES 203 021-3, Table 6 (p.17).
- **ETSI TBR 21 / EG 201 188** were not downloaded: ES 203 021 parts 1-3 is the
  "update of the technical contents of TBR 021" (its own title) and contains every item
  needed.
- The Android `.html` files are raw pages; offline they show without site styling. Use
  the `.txt` files to search.
