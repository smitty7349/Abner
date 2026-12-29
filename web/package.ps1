#requires -Version 5.1
[CmdletBinding()]
param([switch]$SkipBuild)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$version='0.1.0'
$out=Join-Path $root 'out'
$package=Join-Path $out "Abner-Web-v$version"
$archive="$package-Windows-x64.zip"
if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot 'build.cmd')
    if ($LASTEXITCODE) { throw 'Unable to build both engines' }
}
& node (Join-Path $PSScriptRoot 'test.mjs')
if ($LASTEXITCODE) { throw 'Browser host tests failed' }
$assets=@('index.html','crest.svg','lobby.js','lobby.css','covers.js','abner.js','abner.css','abner-art.js','empires.js','empires.css','empires-map.js')
$files=@('server.mjs','rooms.mjs','Play.cmd','Stop.cmd','README.txt')
New-Item -ItemType Directory -Path "$package\public","$package\bin" -Force | Out-Null
foreach ($name in $assets) {
    Copy-Item -LiteralPath (Join-Path "$PSScriptRoot\public" $name) -Destination "$package\public"
}
foreach ($name in $files) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $package
}
foreach ($name in 'abner.exe','empires.exe','roster.bin') {
    Copy-Item -LiteralPath (Join-Path "$root\build\web" $name) -Destination "$package\bin"
}
$expected=$files+@($assets|ForEach-Object {"public\$_"})+@('bin\abner.exe','bin\empires.exe','bin\roster.bin')
$staged=Get-ChildItem -LiteralPath $package -File -Recurse -Force
foreach ($entry in $staged) {
    if (!$entry.Length -or $entry.FullName.Substring($package.Length+1) -notin $expected) {
        throw "Unexpected or empty file in package: $($entry.Name)"
    }
}
Compress-Archive -LiteralPath $package -DestinationPath $archive -Force
$hash=(Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
Set-Content -LiteralPath "$archive.sha256" -Value "$hash  $(Split-Path -Leaf $archive)" -Encoding Ascii
Write-Output "$archive  $hash"
