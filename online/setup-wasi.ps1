#requires -Version 5.1
# The two game reactors use the same pinned C++17 toolchain.
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$sdk=Join-Path $root 'build\wasi-sdk'
if(Test-Path -LiteralPath "$sdk\bin\clang++.exe"){return}
$archive=Join-Path $root 'build\wasi-sdk-35-win64.tar.gz'
$url='https://github.com/WebAssembly/wasi-sdk/releases/download/wasi-sdk-35/wasi-sdk-35.0-x86_64-windows.tar.gz'
$sha='1b7b1a913800d15a033e70ec0d2ea5809023e683e08d0d57fd88c752545935ab'
New-Item -ItemType Directory -Path $sdk -Force | Out-Null
if(!(Test-Path -LiteralPath $archive) -or (Get-FileHash -LiteralPath $archive).Hash -ne $sha){
    & curl.exe -fsSL --retry 3 --output $archive $url
    if($LASTEXITCODE -or (Get-FileHash -LiteralPath $archive).Hash -ne $sha){
        throw 'Could not verify WASI SDK 35.0 for Windows x64.'
    }
}
& tar.exe -xzf $archive --strip-components 1 -C $sdk
if($LASTEXITCODE){throw 'Could not unpack the WASI SDK.'}
& "$sdk\bin\clang++.exe" --version
if($LASTEXITCODE){throw 'Unable to run the WASI compiler.'}
