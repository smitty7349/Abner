#requires -Version 5.1
<#
.SYNOPSIS
Refresh the local Play Abner shortcuts after packaging a side-by-side build.
.EXAMPLE
.\tools\Update-PlayAbner.ps1
.DESCRIPTION
Root contains version.json and out\Abner-vX.Y.Z folders. This Windows helper
does not install a game, launch it, change profiles or move any build files.
#>
[CmdletBinding()]
param([string]$Root = (Split-Path -Parent $PSScriptRoot))
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$release = Get-Content -LiteralPath (Join-Path $Root 'version.json') -Raw | ConvertFrom-Json
if ($release.version -cnotmatch '^\d+\.\d+\.\d+$' -or $release.sha256 -cnotmatch '^[0-9a-f]{64}$') {
    throw 'Invalid version.json. Finish packaging the game first.'
}
$active = 'v' + $release.version
$expected = "$active + " + $release.sha256.Substring(0,8)
$out = (Get-Item -LiteralPath (Join-Path $Root 'out')).FullName
$library = Join-Path $out 'Play Abner'
$previous = Join-Path $library 'Previous versions'
$folders = Join-Path $library 'Version folders'
$shell = New-Object -ComObject WScript.Shell

function Assert-LocalItem([string]$Path, [bool]$Directory) {
    $item = Get-Item -LiteralPath $Path -Force
    if ($item.PSIsContainer -ne $Directory -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Unexpected file, folder or link at $Path"
    }
}

function Test-AbnerShortcut([string]$Path, [string]$Target, [string]$Working) {
    if (!(Test-Path -LiteralPath $Path)) { return $false }
    Assert-LocalItem $Path $false
    $link = $shell.CreateShortcut($Path)
    if ($link.TargetPath -ne $Target -or $link.WorkingDirectory -ne $Working -or $link.Arguments) {
        throw "Shortcut conflict. Preserving the existing file at $Path"
    }
    return $true
}

# Preflight the entire library before moving the previously featured shortcut.
foreach ($dir in $out,$library,$previous,$folders) {
    if (Test-Path -LiteralPath $dir) { Assert-LocalItem $dir $true }
}
$found = $false
$pending = foreach ($build in Get-ChildItem -LiteralPath $out -Directory) {
    if ($build.Name -cnotmatch '^Abner-(v\d+\.\d+\.\d+)$') { continue }
    $version = $Matches[1]
    $exe = Join-Path $build.FullName 'Abner.exe'
    Assert-LocalItem $build.FullName $true
    Assert-LocalItem $exe $false
    $info = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe)
    $label = '^' + [regex]::Escape($version) + ' \+ [0-9a-f]{8}$'
    if ($info.ProductName -cne 'Abner' -or $info.ProductVersion -cnotmatch $label) {
        throw "Product label does not match $exe"
    }
    $current = $version -eq $active
    if ($current) {
        if ($info.ProductVersion -cne $expected) { throw "Expected $expected at $exe" }
        $found = $true
    }
    $file = "Play Abner $version.lnk"
    $top = Join-Path $library $file
    $old = Join-Path $previous $file
    $destination, $source = if ($current) { $top,$old } else { $old,$top }
    $exists = Test-AbnerShortcut $destination $exe $build.FullName
    $move = Test-AbnerShortcut $source $exe $build.FullName
    if ($exists -and $move) { throw "Duplicate shortcuts for $version. Both have been preserved." }
    if (!$exists) {
        if (!$move) { $source = $null }
        @{ Path=$destination; Source=$source; Target=$exe; Working=$build.FullName
           Description="Launch Abner $version" }
    }
    $browse = Join-Path $folders "Abner $version.lnk"
    if (!(Test-AbnerShortcut $browse $build.FullName $out)) {
        @{ Path=$browse; Source=$null; Target=$build.FullName; Working=$out
           Description="Open the game files and player guides for Abner $version" }
    }
}
if (!$found) { throw "Missing the current build at $out\Abner-$active\Abner.exe" }

foreach ($dir in $library,$previous,$folders) { [void][IO.Directory]::CreateDirectory($dir) }
foreach ($job in $pending) {
    if ($job.Source) {
        Move-Item -LiteralPath $job.Source -Destination $job.Path
    } else {
        $link = $shell.CreateShortcut($job.Path)
        $link.TargetPath = $job.Target
        $link.WorkingDirectory = $job.Working
        $link.Description = $job.Description
        $link.Save()
    }
    if (!(Test-AbnerShortcut $job.Path $job.Target $job.Working)) { throw "Missing shortcut at $($job.Path)" }
}
Write-Output "Verified $library\Play Abner $active.lnk and the version library."
