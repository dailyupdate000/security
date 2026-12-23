# build.ps1 -- build and run the PC tests (tests/host). No hardware needed.
# build.ps1 —— 编译并运行 PC 测试（tests/host），不需要硬件。
#
# Needs a C compiler for the PC. Default: "python -m ziglang cc"
#   (offline install: pip install --no-index --find-links offline_kit\python ziglang).
#   Another compiler: set $env:CC_HOST, e.g. 'gcc' (MinGW / MSYS2) or 'clang'.
# Python for zig: $env:LG_PYTHON (default: python).
# 需要 PC 上的 C 编译器。默认使用 "python -m ziglang cc"
#   （离线安装：pip install --no-index --find-links offline_kit\python ziglang）。
#   使用其他编译器：设置 $env:CC_HOST，例如 'gcc'（MinGW / MSYS2）或 'clang'。
# 运行 zig 的 Python：$env:LG_PYTHON（默认 python）。
#
# Usage / 用法: powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$fw = Join-Path $root 'firmware'
$py = if ($env:LG_PYTHON) { $env:LG_PYTHON } else { 'python' }
$cc = if ($env:CC_HOST) { $env:CC_HOST -split ' ' } else { @($py, '-m', 'ziglang', 'cc') }
$out = Join-Path $root 'build\host'
New-Item -ItemType Directory -Force $out | Out-Null
$exe = Join-Path $out 'lg_tests.exe'
$src = @("$PSScriptRoot\test_main.c", "$PSScriptRoot\fake_hal.c",
         "$fw\core\tones.c", "$fw\core\tonegen.c", "$fw\core\dialer.c", "$fw\core\vision.c",
         "$fw\core\keypad.c", "$fw\core\settings.c", "$fw\core\policy.c", "$fw\core\cvbs.c",
         "$PSScriptRoot\cvbs_synth.c", "$fw\app\app.c")
$inc = @("-I$fw\core", "-I$fw\hal", "-I$fw\app", "-I$PSScriptRoot")
$flags = @('-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter',
           '-fsanitize=undefined', '-fno-sanitize-trap=undefined')
if ($env:CC_HOST) { $flags = $flags | Where-Object { $_ -notlike '-fsanitize*' -and $_ -notlike '-fno-sanitize*' } }
& $cc[0] ($cc[1..($cc.Length - 1)] + $flags + $inc + $src + @('-o', $exe, '-lm'))
if ($LASTEXITCODE -ne 0) { Write-Host 'BUILD FAILED'; exit 1 }
& $exe
exit $LASTEXITCODE
