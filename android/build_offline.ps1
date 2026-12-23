# build_offline.ps1 -- build the LineGuard APK WITHOUT Gradle and without
# internet, using only a JDK and two Android SDK packages:
#   build-tools (aapt2, d8, zipalign, apksigner) and platforms;android-34 (android.jar).
# build_offline.ps1 —— 不用 Gradle、不联网，只用 JDK 和两个 Android SDK 包构建 LineGuard APK：
#   build-tools（aapt2、d8、zipalign、apksigner）和 platforms;android-34（android.jar）。
#
# Usage / 用法:
#   powershell -ExecutionPolicy Bypass -File android\build_offline.ps1 `
#       -Jdk C:\jdk-17 -BuildTools C:\android\build-tools\34.0.0 -Platform C:\android\platforms\android-34
# Output / 输出: android\build\lineguard.apk (signed with a local debug key / 用本地调试密钥签名)
# Also runs the BurstDecoder unit test on the PC. / 同时在 PC 上运行 BurstDecoder 单元测试。
param(
    [Parameter(Mandatory = $true)][string]$Jdk,
    [Parameter(Mandatory = $true)][string]$BuildTools,
    [Parameter(Mandatory = $true)][string]$Platform
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$src = Join-Path $here 'app\src\main'
$out = Join-Path $here 'build'
$javac = Join-Path $Jdk 'bin\javac.exe'
$java = Join-Path $Jdk 'bin\java.exe'
$keytool = Join-Path $Jdk 'bin\keytool.exe'
$jar = Join-Path $Jdk 'bin\jar.exe'
$aapt2 = Join-Path $BuildTools 'aapt2.exe'
$d8 = Join-Path $BuildTools 'd8.bat'
$zipalign = Join-Path $BuildTools 'zipalign.exe'
$apksigner = Join-Path $BuildTools 'apksigner.bat'
$androidJar = Join-Path $Platform 'android.jar'
foreach ($f in @($javac, $aapt2, $d8, $zipalign, $apksigner, $androidJar)) {
    if (-not (Test-Path $f)) { throw "missing: $f" }
}
# d8.bat / apksigner.bat look for java on PATH / d8.bat 和 apksigner.bat 在 PATH 中查找 java
$env:JAVA_HOME = $Jdk
$env:PATH = (Join-Path $Jdk 'bin') + ';' + $env:PATH

function Check($what) { if ($LASTEXITCODE -ne 0) { throw "$what failed (exit $LASTEXITCODE)" } }

Remove-Item -Recurse -Force $out -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force "$out\gen", "$out\classes", "$out\dex", "$out\test" | Out-Null

# 0. Unit test of the burst decoder (plain Java). / 突发解码器单元测试（纯 Java）。
& $javac -encoding UTF-8 -d "$out\test" "$src\java\com\lineguard\app\BurstDecoder.java" "$here\app\src\test\java\com\lineguard\app\BurstDecoderTest.java"; Check 'javac (test)'
& $java -cp "$out\test" com.lineguard.app.BurstDecoderTest; Check 'BurstDecoderTest'

# 1. Resources -> R.java and a resource-only APK. / 资源 → R.java 和只含资源的 APK。
& $aapt2 compile --dir "$src\res" -o "$out\res.zip"; Check 'aapt2 compile'
# Gradle takes the package name from build.gradle (namespace); aapt2 needs it in
# the manifest, so a copy with package="..." is made here.
# Gradle 从 build.gradle（namespace）获取包名；aapt2 需要清单中有包名，所以这里生成带 package="..." 的副本。
$man = (Get-Content -Raw -Encoding UTF8 "$src\AndroidManifest.xml") -replace '<manifest ', '<manifest package="com.lineguard.app" '
[IO.File]::WriteAllText("$out\AndroidManifest.xml", $man, (New-Object Text.UTF8Encoding($false)))
& $aapt2 link -o "$out\unsigned.apk" -I $androidJar --manifest "$out\AndroidManifest.xml" `
    --java "$out\gen" --min-sdk-version 29 --target-sdk-version 34 "$out\res.zip"; Check 'aapt2 link'

# 2. Java -> classes -> classes.dex / Java → class → classes.dex
$java_src = @(Get-ChildItem -Recurse "$src\java", "$out\gen" -Filter *.java | ForEach-Object { $_.FullName })
& $javac -source 11 -target 11 -encoding UTF-8 -Xlint:-options -classpath $androidJar -d "$out\classes" $java_src; Check 'javac'
$classes = @(Get-ChildItem -Recurse "$out\classes" -Filter *.class | ForEach-Object { $_.FullName })
& $d8 --lib $androidJar --min-api 29 --output "$out\dex" $classes; Check 'd8'

# 3. Add classes.dex, align, sign. / 加入 classes.dex，对齐，签名。
Push-Location "$out\dex"
& $jar uf "$out\unsigned.apk" classes.dex; Check 'jar (add dex)'
Pop-Location
& $zipalign -f -p 4 "$out\unsigned.apk" "$out\aligned.apk"; Check 'zipalign'
$ks = Join-Path $here 'debug.keystore'
if (-not (Test-Path $ks)) {
    & $keytool -genkeypair -keystore $ks -storepass android -keypass android -alias lineguard `
        -keyalg RSA -keysize 2048 -validity 10000 -dname 'CN=LineGuard Debug'; Check 'keytool'
}
& $apksigner sign --ks $ks --ks-pass pass:android --key-pass pass:android --out "$out\lineguard.apk" "$out\aligned.apk"; Check 'apksigner'
& $apksigner verify "$out\lineguard.apk"; Check 'apksigner verify'
Write-Host "OK: $out\lineguard.apk"
Write-Host "Install / 安装: adb install -r `"$out\lineguard.apk`"  (or copy the file to the phone / 或把文件拷到手机上安装)"
