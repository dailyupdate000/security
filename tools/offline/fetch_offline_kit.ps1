# fetch_offline_kit.ps1
# Run ONCE while online. Downloads everything needed to build and test
# LineGuard with no internet, into offline_kit\ (copy that folder to a USB stick).
# 联网时运行一次。下载离线构建和测试 LineGuard 所需的全部文件到 offline_kit\
# （可把该文件夹复制到 U 盘）。
#
# Usage / 用法:
#   powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1 [-Out offline_kit] [-SkipAndroid] [-SkipKeil]
#
# Needs: Windows PowerShell 5.1+, and a Python with pip for the wheels
# (set LG_PYTHON, or "python" must be on PATH).
# 需要：Windows PowerShell 5.1 以上；下载 wheel 需要带 pip 的 Python
# （设置 LG_PYTHON，或 PATH 中有 "python"）。

param(
    [string]$Out = "",
    [switch]$SkipAndroid,
    [switch]$SkipKeil
)
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"     # much faster Invoke-WebRequest / 大幅加快下载

$root = Resolve-Path (Join-Path $PSScriptRoot "..\..")
if (-not $Out) { $Out = Join-Path $root "offline_kit" }
New-Item -ItemType Directory -Force $Out | Out-Null
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

# Download one file unless it is already there.
# 下载一个文件；已存在则跳过。
function Get-KitFile([string]$Url, [string]$Dest) {
    if (Test-Path $Dest) { Write-Host "have  $Dest"; return }
    New-Item -ItemType Directory -Force (Split-Path $Dest) | Out-Null
    Write-Host "fetch $Url"
    Invoke-WebRequest -Uri $Url -OutFile "$Dest.part" -UseBasicParsing
    Move-Item -Force "$Dest.part" $Dest
}

# Unpack a zip into a folder unless the folder exists.
# 把 zip 解压到文件夹；文件夹已存在则跳过。
function Expand-KitZip([string]$Zip, [string]$Dest) {
    if (Test-Path $Dest) { return }
    Write-Host "unzip $Zip"
    Expand-Archive -Path $Zip -DestinationPath $Dest
}

# 1. Python wheels: zig compiler (via ziglang) and pypdf.
#    Python wheel：zig 编译器（ziglang 包）和 pypdf。
$py = $env:LG_PYTHON
if (-not $py) { $py = "python" }
$wheels = Join-Path $Out "python"
New-Item -ItemType Directory -Force $wheels | Out-Null
& $py -m pip download --only-binary=:all: --dest $wheels ziglang pypdf
if ($LASTEXITCODE -ne 0) { throw "pip download failed / pip 下载失败" }

# 2. Keil packs (only needed for the Keil MDK route).
#    Keil 支持包（仅 Keil MDK 方式需要）。
if (-not $SkipKeil) {
    $packs = Join-Path $Out "packs"
    Get-KitFile "https://www.keil.com/pack/ARM.CMSIS.5.9.0.pack"           (Join-Path $packs "ARM.CMSIS.5.9.0.pack")
    Get-KitFile "https://www.keil.com/pack/Keil.STM32F4xx_DFP.2.17.1.pack" (Join-Path $packs "Keil.STM32F4xx_DFP.2.17.1.pack")
}

# 3. Android build kit: JDK 17, build-tools 34, platform 34 (no Android Studio needed).
#    Android 构建工具：JDK 17、build-tools 34、platform 34（不需要 Android Studio）。
if (-not $SkipAndroid) {
    $a = Join-Path $Out "android"
    Get-KitFile "https://api.adoptium.net/v3/binary/latest/17/ga/windows/x64/jdk/hotspot/normal/eclipse" (Join-Path $a "jdk17.zip")
    Get-KitFile "https://dl.google.com/android/repository/build-tools_r34-windows.zip"                 (Join-Path $a "build-tools34.zip")
    Get-KitFile "https://dl.google.com/android/repository/platform-34-ext7_r03.zip"                     (Join-Path $a "platform34.zip")
    Expand-KitZip (Join-Path $a "jdk17.zip")         (Join-Path $a "jdk")
    Expand-KitZip (Join-Path $a "build-tools34.zip") (Join-Path $a "build-tools")
    Expand-KitZip (Join-Path $a "platform34.zip")    (Join-Path $a "platforms")
    # By downloading the Android SDK parts you accept Google's Android SDK licence.
    # 下载 Android SDK 组件即表示接受 Google 的 Android SDK 许可协议。
}

# 4. Checksums, so the copy on the USB stick can be verified later.
#    生成校验和，以便日后核对 U 盘上的副本。
$sums = Join-Path $Out "SHA256SUMS"
Get-ChildItem -Recurse -File $Out | Where-Object { $_.Extension -in ".whl", ".pack", ".zip" } |
    ForEach-Object {
        $h = (Get-FileHash -Algorithm SHA256 $_.FullName).Hash.ToLower()
        $rel = $_.FullName.Substring($Out.Length).TrimStart('\')
        "$h  $rel"
    } | Set-Content -Encoding ascii $sums

Write-Host ""
Write-Host "Done. Kit is in $Out"
Write-Host "Not downloaded (need a login or installer): Keil MDK, STM32CubeProgrammer, ST-Link driver."
Write-Host "Install the wheels offline with:"
Write-Host "  pip install --no-index --find-links `"$wheels`" ziglang pypdf"
