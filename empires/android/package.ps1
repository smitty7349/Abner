# Builds a directly installable preview and an unsigned bundle for the Play signing workflow.
$ErrorActionPreference = 'Stop'
$localRoot = Join-Path $env:LOCALAPPDATA 'AbnerAndroid'
$gradle = Join-Path $PSScriptRoot 'gradlew.bat'
if (!$env:ANDROID_HOME -and (Test-Path "$localRoot/sdk/platforms/android-36")) {
    $env:ANDROID_HOME = "$localRoot/sdk"
    $env:ANDROID_USER_HOME = "$localRoot/user"
    $env:GRADLE_USER_HOME = "$localRoot/cache"
    $env:JAVA_HOME = "$localRoot/jdk"
    if (Test-Path "$localRoot/gradle/bin/gradle.bat") {
        $gradle = "$localRoot/gradle/bin/gradle.bat"
    }
}
if (!$env:ANDROID_HOME) { throw "Set ANDROID_HOME to your Android SDK directory." }
$tools = Join-Path $env:ANDROID_HOME 'build-tools/36.0.0'
& $gradle -p $PSScriptRoot :app:assembleDebug :app:bundleRelease --console plain
if ($LASTEXITCODE) { throw "Android build failed." }
$apk = Join-Path $PSScriptRoot 'app/build/outputs/apk/debug/app-debug.apk'
$bundle = Join-Path $PSScriptRoot 'app/build/outputs/bundle/release/app-release.aab'
& "$tools/apksigner.bat" verify --verbose $apk
if ($LASTEXITCODE) { throw "Invalid preview signature." }
& "$tools/zipalign.exe" -c -P 16 4 $apk
if ($LASTEXITCODE) { throw "Invalid native library alignment." }
$info = Get-Content (Join-Path (Split-Path $apk) 'output-metadata.json') -Raw | ConvertFrom-Json
$version = $info.elements[0].versionName -replace '-preview$',''
$base = "Abner-Empires-v$version"
$output = Join-Path (Resolve-Path "$PSScriptRoot/../..") "out/$base-Android"
New-Item -ItemType Directory -Force $output | Out-Null
Copy-Item -LiteralPath $apk -Destination "$output/$base-preview.apk"
Copy-Item -LiteralPath $bundle -Destination "$output/$base-unsigned.aab"
Get-FileHash -LiteralPath "$output/$base-preview.apk","$output/$base-unsigned.aab" -Algorithm SHA256 |
    ForEach-Object { "$($_.Hash.ToLowerInvariant())  $(Split-Path $_.Path -Leaf)" } |
    Set-Content -LiteralPath "$output/SHA256SUMS.txt" -Encoding ASCII
Write-Host "Android artifacts in $output"
