# build_fw.ps1 -- build the real firmware image (.elf / .hex / .bin) WITHOUT
# Keil, using zig (clang + lld) as the ARM cross-compiler. Also a quick
# "does it compile and fit?" check before opening Keil.
# build_fw.ps1 —— 不用 Keil，用 zig（clang + lld）作为 ARM 交叉编译器生成固件（.elf / .hex / .bin）。
# 也可在打开 Keil 之前快速检查“能否编译、是否放得下”。
#
# Needs Python with "ziglang" (offline: pip install --no-index --find-links offline_kit\python ziglang).
# Python path: $env:LG_PYTHON (default: python).
# 需要装有 "ziglang" 的 Python。Python 路径：$env:LG_PYTHON（默认 python）。
#
# Usage / 用法: powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1
# Output / 输出: build\fw\lineguard_f429.elf / .hex / .bin and a size report / 以及容量报告
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$fw = Join-Path $root 'firmware'
$py = if ($env:LG_PYTHON) { $env:LG_PYTHON } else { 'python' }
$out = Join-Path $root 'build\fw'
New-Item -ItemType Directory -Force $out | Out-Null
$cmsis = "$fw\third_party\cmsis"
# ST's STM32F4 HAL library (only the modules switched on in
# firmware\port\stm32f4\stm32f4xx_hal_conf.h). / ST 的 STM32F4 HAL 库（只包含
# firmware\port\stm32f4\stm32f4xx_hal_conf.h 中打开的模块）。
$haldrv = "$fw\third_party\stm32f4xx_hal_driver"
$halsrc = @(Get-ChildItem "$haldrv\Src\*.c" | ForEach-Object { $_.FullName })
$src = @("$fw\core\tones.c", "$fw\core\tonegen.c", "$fw\core\dialer.c", "$fw\core\vision.c",
         "$fw\core\keypad.c", "$fw\core\settings.c", "$fw\core\policy.c", "$fw\core\cvbs.c",
         "$fw\app\app.c", "$fw\app\main.c",
         "$fw\port\stm32f4\hal_f429.c", "$fw\port\stm32f4\startup_gcc.c") + $halsrc
$elf = Join-Path $out 'lineguard_f429.elf'
$args = @('-m', 'ziglang', 'cc', '-target', 'thumb-freestanding-eabihf', '-mcpu=cortex_m4', '-mfpu=fpv4-sp-d16',
          '-mfloat-abi=hard', '-mthumb', '-std=c11', '-Os', '-ffreestanding', '-fno-builtin',
          '-ffunction-sections', '-fdata-sections', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter',
          '-DSTM32F429xx', '-DUSE_HAL_DRIVER', "-I$cmsis\Core\Include", "-I$cmsis\Device\ST\STM32F4xx\Include",
          "-I$haldrv\Inc",
          "-I$fw\core", "-I$fw\hal", "-I$fw\app", "-I$fw\port\stm32f4",
          "-T$fw\port\stm32f4\stm32f429.ld", '-Wl,--gc-sections', '-o', $elf) + $src
$ErrorActionPreference = 'Continue'
$res = & $py $args 2>&1
$ErrorActionPreference = 'Stop'
if ($LASTEXITCODE -ne 0) { Write-Host 'FIRMWARE BUILD FAILED'; Write-Host ($res | Out-String); exit 1 }
& $py -m ziglang objcopy -O hex $elf (Join-Path $out 'lineguard_f429.hex')
& $py -m ziglang objcopy -O binary $elf (Join-Path $out 'lineguard_f429.bin')
& $py "$root\tools\elf_size.py" $elf 917504 196608
exit $LASTEXITCODE
