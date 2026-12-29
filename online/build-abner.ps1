#requires -Version 5.1
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
& "$PSScriptRoot\setup-wasi.ps1"
$compiler=Join-Path $root 'build\wasi-sdk\bin\clang++.exe'
New-Item -ItemType Directory -Path "$PSScriptRoot\convex" -Force | Out-Null
Push-Location $root
try {
    # Match the headless game sources used in web/build.cmd. No rendering,
    # network or user profile code is linked into a cloud match.
    $units='game orders forecast ai terrain landscape templates access waves tiers opening campaign career commander dominion resources crew space facilities academy unit_drills support_drills supply_pods specialists recovery battle_economy'
    $src=$units.Split(' ') | ForEach-Object {"src/$_.cpp"}
    $flags=@('-std=c++17','-O2','-DNDEBUG','-fno-exceptions','-fno-rtti','-Isrc',
        '-mexec-model=reactor','-Wl,--export=input,--export=run,--strip-all',
        '-Wl,-z,stack-size=1048576,--max-memory=67108864')
    & $compiler @flags @src web/native/abner.cpp -o online/convex/abner.wasm
    if($LASTEXITCODE){throw 'Could not build the Abner reactor.'}
} finally {
    Pop-Location
}
