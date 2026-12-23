[English](08_build_offline.md) | **简体中文**

# <a id="8-building-everything-offline"></a>8. 完全离线构建

目标是：只需**一次**下载，之后就能在完全没有互联网的 PC 上构建、烧录和修改固件与 App。

## <a id="81-what-is-already-inside-the-project"></a>8.1 项目中已包含的内容

| 内容 | 位置 |
|---|---|
| 全部源代码 | `firmware/`、`android/`、`tests/` |
| ARM CMSIS 内核头文件、ST 的 STM32F4 器件头文件，以及 ST 为 Keil 提供的启动文件 | `firmware/third_party/cmsis` |
| ST 的 STM32F4 HAL 库 v1.8.6（来自 github.com/STMicroelectronics/stm32f4xx-hal-driver，BSD-3-Clause）。只包含 `firmware/port/stm32f4/stm32f4xx_hal_conf.h` 中打开的 13 个模块 | `firmware/third_party/stm32f4xx_hal_driver` |
| 26 份数据手册 / 参考手册（PDF），以及带页码的 `FACTS.md` | `docs/datasheets` |
| ITU-T Q.23、Q.24、E.180 和 OB 955 附件；ETSI ES 203 021 第 1-3 部分；ITU-R BT.1700 和 SMPTE 170M（复合视频）（PDF） | `docs/standards` |
| App 所用的 Android 参考页面（HTML + 文本） | `docs/standards/android_*` |

## <a id="82-the-one-time-download-while-online"></a>8.2 一次性下载（联网时进行）

```
powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1
```

它会填充 `offline_kit\`（可将其拷贝到 U 盘）：

| 文件夹 | 内容 | 用途 |
|---|---|---|
| `python\` | `ziglang` 和 `pypdf` 的 wheel 包 | PC 测试和固件的编译器；读取 PDF |
| `packs\` | Keil 软件包 ARM.CMSIS 和 Keil.STM32F4xx_DFP | 仅在使用 Keil 时需要 |
| `android\` | Temurin JDK 17、Android build-tools 34、平台 android-34 | 不用 Android Studio 构建 App |

以下内容无法用脚本下载（需要登录或填写表单）：Keil MDK 安装程序、STM32CubeProgrammer、ST-Link 驱动。如有需要，请自行下载一次。

离线安装 Python wheel 包：

```
pip install --no-index --find-links offline_kit\python ziglang pypdf
```

## <a id="83-firmware-way-1-zig-recommended-no-keil"></a>8.3 固件方式 1：zig（推荐，无需 Keil）

```
set LG_PYTHON=C:\path\to\python.exe        (a Python with ziglang)
powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1
```

输出：`build\fw\lineguard_f429.elf/.hex/.bin` 以及一份大小报告（目前为 36 KB flash（含 ST HAL）、139 KB RAM）。构建使用 `-Wall -Wextra -Werror`。

可用以下任一工具烧录：

- STM32CubeProgrammer（`.hex`）；
- ST-Link Utility；
- OpenOCD：
  `openocd -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program build/fw/lineguard_f429.elf verify reset exit"`。

## <a id="84-firmware-way-2-keil-mdk"></a>8.4 固件方式 2：Keil MDK

1. 从 `offline_kit\packs` 导入软件包（Pack Installer > File > Import）。
2. 新建 µVision 工程。器件：**STM32F429VITx**（或你所用的 F429 型号）。
3. 添加文件：
   - `firmware/core`、`firmware/app` 和 `firmware/port/stm32f4` 中的所有 `.c` 文件，`startup_gcc.c` **除外**；
   - `firmware/third_party/stm32f4xx_hal_driver/Src` 中的所有 `.c` 文件（ST HAL）；
   - `firmware/third_party/cmsis/Device/ST/STM32F4xx/Source/startup_stm32f429xx.s`。
   不要让 Keil 的 “Manage Run-Time Environment” 再加入它自己的 HAL 或 `system_stm32f4xx.c`：项目中已经有了这两者（`SystemInit()`、`SystemCoreClock` 和时钟表都在 `hal_f429.c` 中）。
4. C/C++ 选项：
   - Define：`STM32F429xx,USE_HAL_DRIVER`；
   - Include paths：`firmware/core`、`firmware/hal`、`firmware/app`、`firmware/port/stm32f4`、`firmware/third_party/cmsis/Core/Include`、`firmware/third_party/cmsis/Device/ST/STM32F4xx/Include`、`firmware/third_party/stm32f4xx_hal_driver/Inc`；
   - 语言：C11（或带 GNU 扩展的 C99）。
5. Target 选项：
   - Floating Point Hardware：Single Precision。
   - **IROM1：起始地址 0x08000000，大小 0xE0000（896 KB）**，这样 flash 扇区 11 保持空闲，用于存放电话号码。
   - IRAM1：0x20000000，大小 0x30000。
   - 栈：在启动文件中至少设为 0x2000（8 KB）。
6. `SystemInit()` 由 `hal_f429.c` 提供。ST 启动文件先调用它，然后调用 `__main`，再由 `__main` 调用 `main()`。

Keil 方式尚未在此实际验证（这台 PC 上没有安装 Keil）。zig 方式已经构建成功。

## <a id="85-firmware-way-3-arm-none-eabi-gcc"></a>8.5 固件方式 3：arm-none-eabi-gcc

与 `build_fw.ps1` 相同的文件和编译选项，可配合
`arm-none-eabi-gcc -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard`
以及链接脚本 `firmware/port/stm32f4/stm32f429.ld` 使用。

## <a id="86-android-app-without-android-studio"></a>8.6 不用 Android Studio 构建 Android App

```
powershell -ExecutionPolicy Bypass -File android\build_offline.ps1 ^
   -Jdk offline_kit\android\jdk\jdk-17.0.21.1+2 ^
   -BuildTools offline_kit\android\build-tools\android-14 ^
   -Platform offline_kit\android\platforms\android-34
```

（JDK 文件夹名随每个 Temurin 版本而变化；请使用你在 `offline_kit\android\jdk` 中找到的那个。Google 的 build-tools 34 压缩包解压后的文件夹名为 `android-14`。）

它先运行解码器单元测试，然后依次执行 aapt2 → javac → d8 → zipalign → apksigner，并生成 `android\build\lineguard.apk`。App 不使用任何库，因此无需其他东西。如果使用 Android Studio，则直接打开 `android` 文件夹（Gradle 插件需要下载一次）。
