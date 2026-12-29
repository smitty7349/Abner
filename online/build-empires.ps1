#requires -Version 5.1
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
& "$PSScriptRoot\setup-wasi.ps1"
$compiler=Join-Path $root 'build\wasi-sdk\bin\clang++.exe'
New-Item -ItemType Directory -Path "$PSScriptRoot\convex" -Force | Out-Null
Push-Location $root
try {
    # Campaign commands only. Disk saves, native menus and graphics are excluded.
    $src=@('empires/world.cpp','empires/atlas.cpp','empires/rival.cpp',
        'empires/android/native/engine.cpp','web/native/empires.cpp')
    $flags=@('-std=c++17','-O2','-DNDEBUG','-fno-exceptions','-fno-rtti','-Iempires',
        '-DEMPIRES_HEADLESS','-mexec-model=reactor','-Wl,--strip-all',
        '-Wl,--export=input,--export=run,--export=buffer,--export=save,--export=restore',
        '-Wl,-z,stack-size=1048576,--max-memory=67108864')
    & $compiler @flags @src -o online/convex/empires.wasm
    if($LASTEXITCODE){throw 'Could not build the Empires reactor.'}
} finally {
    Pop-Location
}
