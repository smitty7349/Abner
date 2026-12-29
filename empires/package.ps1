#requires -Version 5.1
param([switch]$Check)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$version = "1.18.0"
$base = "Abner-Empires-v$version"
$output = Join-Path $root 'out'
$dir = Join-Path $output $base
$zip = Join-Path $output "$base-Windows-x64.zip"
$payload = [ordered]@{
    'Empires.exe' = Join-Path $root 'build\empires\Empires.exe'
    'Theater.exe' = Join-Path $root 'build\empires\Theater.exe'
    'PLAY.txt' = Join-Path $PSScriptRoot 'PLAY.txt'
}
foreach ($name in 'Empires.exe','Theater.exe') {
    $info = (Get-Item -LiteralPath $payload[$name]).VersionInfo
    if ($info.ProductVersion -ne $version -or $info.ProductName -ne 'Abner Empires') {
        throw "Build label mismatch in $name"
    }
}
if (!(Get-Content -LiteralPath $payload['PLAY.txt'] -First 1).Contains($version)) { throw 'Check the player guide version.' }
function Get-EmpiresHash([string]$path) {
    return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}
if (!$Check) {
    if ((Test-Path -LiteralPath $dir) -or (Test-Path -LiteralPath $zip) -or (Test-Path -LiteralPath "$zip.sha256")) {
        throw "An output for $base exists. Verify it with -Check or choose a new version."
    }
    [void][IO.Directory]::CreateDirectory($dir)
    foreach ($name in $payload.Keys) { Copy-Item -LiteralPath $payload[$name] -Destination (Join-Path $dir $name) }
    Compress-Archive -LiteralPath @($payload.Values) -DestinationPath $zip -CompressionLevel Optimal
    Set-Content -LiteralPath "$zip.sha256" -Encoding ASCII -Value "$(Get-EmpiresHash $zip)  $(Split-Path $zip -Leaf)"
}
if ((Get-Content -LiteralPath "$zip.sha256" -First 1) -cne "$(Get-EmpiresHash $zip)  $(Split-Path $zip -Leaf)") { throw 'Archive checksum mismatch' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    if ($archive.Entries.Count -ne $payload.Count) { throw 'Unexpected archive contents' }
    foreach ($name in $payload.Keys) {
        $hash = Get-EmpiresHash $payload[$name]
        if ($hash -ne (Get-EmpiresHash (Join-Path $dir $name))) { throw "Folder mismatch in $name" }
        $stream = $archive.GetEntry($name).Open()
        try {
            $packed = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
            if ($hash -ne $packed) { throw "Archive mismatch in $name" }
        } finally { $stream.Dispose() }
    }
} finally { $archive.Dispose() }
Write-Output "Verified $zip"
Get-Content -LiteralPath "$zip.sha256"
