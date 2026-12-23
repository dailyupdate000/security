**English** | [简体中文](08_build_offline.zh-CN.md)

# 8. Building everything offline

The aim is that, after **one** download session, firmware and app can be
built, flashed and changed on a PC with no internet at all.

## 8.1 What is already inside the project

| Item | Where |
|---|---|
| All source code | `firmware/`, `android/`, `tests/` |
| ARM CMSIS core headers and ST's STM32F4 device headers, plus ST's startup file for Keil | `firmware/third_party/cmsis` |
| ST's STM32F4 HAL library v1.8.6 (from github.com/STMicroelectronics/stm32f4xx-hal-driver, BSD-3-Clause). Only the 13 modules switched on in `firmware/port/stm32f4/stm32f4xx_hal_conf.h` are included | `firmware/third_party/stm32f4xx_hal_driver` |
| 26 datasheets / reference manuals (PDF) and `FACTS.md` with page numbers | `docs/datasheets` |
| ITU-T Q.23, Q.24, E.180 and OB 955 annex; ETSI ES 203 021 parts 1-3; ITU-R BT.1700 and SMPTE 170M (composite video) (PDF) | `docs/standards` |
| Android reference pages used by the app (HTML + text) | `docs/standards/android_*` |

## 8.2 The one-time download (while online)

```
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1
```

It fills `offline_kit\` (copy it to a USB stick):

| Folder | Contents | Used for |
|---|---|---|
| `python\` | `ziglang` and `pypdf` wheels | compiler for the PC tests and the firmware; reading PDFs |
| `packs\` | Keil packs ARM.CMSIS and Keil.STM32F4xx_DFP | only if you use Keil |
| `android\` | Temurin JDK 17, Android build-tools 34, platform android-34 | building the app without Android Studio |

Not downloadable by script (they need a login or a form): the Keil MDK
installer, STM32CubeProgrammer, the ST-Link driver. Get them once yourself if
you want them.

Install the Python wheels offline:

```
pip install --no-index --find-links offline_kit\python ziglang pypdf
```

## 8.3 Firmware, way 1: zig (recommended, no Keil)

```
set LG_PYTHON=C:\path\to\python.exe        (a Python with ziglang)
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1
```

Output: `build\fw\lineguard_f429.elf/.hex/.bin` and a size report (now
36 KB flash including the ST HAL, 139 KB RAM). The build uses `-Wall -Wextra -Werror`.

Flash it with any of:

- STM32CubeProgrammer (`.hex`);
- ST-Link Utility;
- OpenOCD:
  `openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/fw/lineguard_f429.elf verify reset exit"`.

## 8.4 Firmware, way 2: Keil MDK

1. Import the packs from `offline_kit\packs` (Pack Installer > File >
   Import).
2. New µVision project. Device: **STM32F429VITx** (or your F429 part).
3. Add the files:
   - every `.c` file in `firmware/core`, `firmware/app` and
     `firmware/port/stm32f4`, **except** `startup_gcc.c`;
   - every `.c` file in `firmware/third_party/stm32f4xx_hal_driver/Src`
     (the ST HAL);
   - `firmware/third_party/cmsis/Device/ST/STM32F4xx/Source/startup_stm32f429xx.s`.
   Do not let Keil's "Manage Run-Time Environment" add its own HAL or
   `system_stm32f4xx.c`: the project already has both (`SystemInit()`,
   `SystemCoreClock` and the clock tables are in `hal_f429.c`).
4. C/C++ options:
   - Define: `STM32F429xx,USE_HAL_DRIVER`;
   - Include paths: `firmware/core`, `firmware/hal`, `firmware/app`,
     `firmware/port/stm32f4`, `firmware/third_party/cmsis/Core/Include`,
     `firmware/third_party/cmsis/Device/ST/STM32F4xx/Include`,
     `firmware/third_party/stm32f4xx_hal_driver/Inc`;
   - Language: C11 (or C99 with GNU extensions).
5. Target options:
   - Floating Point Hardware: Single Precision.
   - **IROM1: start 0x08000000, size 0xE0000 (896 KB)**, so flash sector 11
     stays free for the phone numbers.
   - IRAM1: 0x20000000, size 0x30000.
   - Stack: at least 0x2000 (8 KB) in the startup file.
6. `SystemInit()` is provided by `hal_f429.c`. The ST startup file calls it,
   then `__main`, which calls `main()`.

The Keil route has not been tried here (Keil is not installed on this PC).
The zig route has been built.

## 8.5 Firmware, way 3: arm-none-eabi-gcc

The same files and flags as `build_fw.ps1` work with
`arm-none-eabi-gcc -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard`
and the linker script `firmware/port/stm32f4/stm32f429.ld`.

## 8.6 Android app without Android Studio

```
powershell -ExecutionPolicy Bypass -File android\build_offline.ps1 ^
   -Jdk offline_kit\android\jdk\jdk-17.0.21.1+2 ^
   -BuildTools offline_kit\android\build-tools\android-14 ^
   -Platform offline_kit\android\platforms\android-34
```

(The JDK folder name changes with each Temurin release; use the one you
find inside `offline_kit\android\jdk`. Google's build-tools 34 zip unpacks
to a folder called `android-14`.)

It runs the decoder unit test, then aapt2 → javac → d8 → zipalign →
apksigner, and writes `android\build\lineguard.apk`. The app uses no
libraries, so nothing else is needed. With Android Studio, open the
`android` folder instead (the Gradle plugin must be downloaded once).
