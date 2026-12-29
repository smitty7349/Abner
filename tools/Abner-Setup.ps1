#requires -Version 5.1
<#
.SYNOPSIS
Installs or updates Abner for this Windows user. Close the game first.
.EXAMPLE
.\Abner-Setup.ps1 Install -Package .\Abner-v3.0.0-Windows-x64.zip
.EXAMPLE
.\Abner-Setup.ps1 Backup
.EXAMPLE
.\Abner-Setup.ps1 List
.EXAMPLE
.\Abner-Setup.ps1 Restore -Snapshot 20261220-103000-a1b2c3d4
.EXAMPLE
.\Abner-Setup.ps1 Rollback -Snapshot 20261220-103000-a1b2c3d4
.DESCRIPTION
Install requires the adjacent .zip.sha256 file. Restore replaces player
data only. Rollback restores game and data together. All three save a
recovery point first. No administrator rights, downloads or automatic launch.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory,Position=0)]
    [ValidateSet('Install','Backup','List','Restore','Rollback')] [string]$Action,
    [string]$Package,
    [ValidatePattern('\A[0-9]{8}-[0-9]{6}-[a-f0-9]{8}\z')] [string]$Snapshot
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$recover = $Action -in 'Restore','Rollback'
if ($recover -ne [bool]$Snapshot) { throw 'Supply -Snapshot only with Restore or Rollback.' }
if (($Action -eq 'Install') -ne [bool]$Package) { throw 'Supply -Package only with Install.' }
if ($env:LOCALAPPDATA -notmatch '^[a-z]:\\.+') { throw 'Expected a local Windows user folder.' }
$root = (Get-Item -LiteralPath $env:LOCALAPPDATA -Force).FullName
$programs = Join-Path $root 'Programs'
$live = @{ Game = (Join-Path $programs 'Abner'); Data = (Join-Path $root 'Abner') }
$history = Join-Path $root 'Abner-History'
$members = 'Abner.exe','PLAY.txt','RELEASE.txt'

function Assert-LocalFolder([string]$Folder) {
    if (Test-Path -LiteralPath $Folder) {
        $item = Get-Item -LiteralPath $Folder -Force
        if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Expected an ordinary folder at $Folder"
        }
    }
}

function Get-FlatFiles([string]$Folder) {
    Assert-LocalFolder $Folder
    foreach ($item in Get-ChildItem -LiteralPath $Folder -Force | Sort-Object Name) {
        if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Remove nested folders and links from $Folder before continuing."
        }
        $item
    }
}

function Get-GameLabel([string]$Folder) {
    $files = @(Get-FlatFiles $Folder)
    if ($files.Count -ne 3 -or @($files | Where-Object { !$_.Length -or $_.Name -cnotin $members }).Count) {
        throw "Expected only Abner.exe, PLAY.txt and RELEASE.txt in $Folder"
    }
    $exe = Join-Path $Folder 'Abner.exe'
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($exe))
    try {
        if ($reader.ReadUInt16() -ne 0x5a4d) { throw 'Missing Windows executable.' }
        $reader.BaseStream.Position = 60
        $reader.BaseStream.Position = $reader.ReadUInt32()
        if ($reader.ReadUInt32() -ne 0x4550 -or $reader.ReadUInt16() -ne 0x8664) {
            throw 'Expected Windows x64 executable.'
        }
    } finally { $reader.Dispose() }
    $label = [Diagnostics.FileVersionInfo]::GetVersionInfo($exe).ProductVersion
    if (!$label -or $label -cnotmatch '^v([0-9]+\.[0-9]+\.[0-9]+) \+ [a-f0-9]{8}$') {
        throw 'Missing Abner version information.'
    }
    $heading = Get-Content -LiteralPath (Join-Path $Folder 'RELEASE.txt') -TotalCount 1
    if (!$heading -or !$heading.TrimEnd().EndsWith("VERSION $($Matches[1])")) {
        throw 'Game and release note versions differ.'
    }
    $label
}

function Expand-AbnerPackage([string]$ZipPath,[string]$Folder) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = Get-Item -LiteralPath $ZipPath
    if ($zip.Name -cnotmatch '^Abner-v([0-9]+\.[0-9]+\.[0-9]+)-Windows-x64\.zip$') {
        throw 'Use the original Abner Windows ZIP filename.'
    }
    $version = $Matches[1]
    $checksum = [IO.File]::ReadAllText($zip.FullName + '.sha256').TrimEnd()
    $archive = [IO.Compression.ZipFile]::OpenRead($zip.FullName)
    try {
        $hash = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256).Hash
        if ($checksum -ne "$hash  $($zip.Name)") { throw 'Package SHA-256 mismatch.' }
        if ($archive.Entries.Count -ne 3) { throw 'Unexpected ZIP contents.' }
        # Only extract the three literal filenames. No archive path becomes a destination.
        [void][IO.Directory]::CreateDirectory($Folder)
        foreach ($name in $members) {
            $entry = $archive.GetEntry($name)
            if (!$entry -or $entry.Length -le 0 -or $entry.Length -gt 256MB) {
                throw "Missing or invalid $name"
            }
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry, (Join-Path $Folder $name))
        }
    } finally { $archive.Dispose() }
    $label = Get-GameLabel $Folder
    if (!$label.StartsWith("v$version + ")) { throw 'Package and game versions differ.' }
}

function Get-FolderRecord([string]$Folder) {
    Assert-LocalFolder $Folder
    if (![IO.Directory]::Exists($Folder)) { return 'absent' }
    $lines = foreach ($file in Get-FlatFiles $Folder) {
        $hash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        "$hash  $($file.Name)"
    }
    return "folder|$($lines -join '|')"
}

function Copy-VerifiedFolder([string]$Source,[string]$Target,[string]$Record) {
    if ([IO.Directory]::Exists($Source)) {
        [void][IO.Directory]::CreateDirectory($Target)
        foreach ($file in Get-FlatFiles $Source) {
            [IO.File]::Copy($file.FullName,(Join-Path $Target $file.Name))
        }
    }
    if ((Get-FolderRecord $Target) -cne $Record) { throw "Copy verification failed for $Source" }
}

function Get-RecoveryPoint([string]$Folder) {
    Assert-LocalFolder $Folder
    $manifest = Get-Item -LiteralPath (Join-Path $Folder 'snapshot.txt') -Force
    if ($manifest.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Unexpected snapshot link.' }
    $lines = [IO.File]::ReadAllLines($manifest.FullName)
    $record = @{}
    foreach ($part in 'Game','Data') { $record[$part] = Get-FolderRecord (Join-Path $Folder $part) }
    if ($lines.Count -ne 2 -or $lines[0] -cne $record.Game -or $lines[1] -cne $record.Data) {
        throw "Snapshot verification failed in $Folder"
    }
    $record
}

foreach ($folder in $root,$programs,$history) { Assert-LocalFolder $folder }
if ($Action -eq 'List') {
    if (!(Test-Path -LiteralPath $history)) { return }
    foreach ($entry in Get-ChildItem -LiteralPath $history -Directory | Sort-Object Name -Descending) {
        if ($entry.Name -cnotmatch '^[0-9]{8}-[0-9]{6}-[a-f0-9]{8}$') { continue }
        try {
            $record = Get-RecoveryPoint $entry.FullName
            $label = if ($record.Game -eq 'absent') { 'Data only' } else { Get-GameLabel (Join-Path $entry.FullName 'Game') }
            [pscustomobject]@{ Snapshot=$entry.Name; Game=$label; Data=($record.Data -ne 'absent') }
        } catch { Write-Warning "Unavailable snapshot $($entry.Name). $_" }
    }
    return
}
$regularUser = $root -eq [Environment]::GetFolderPath('LocalApplicationData')
foreach ($process in Get-Process -Name Abner -ErrorAction SilentlyContinue) {
    if ($regularUser -or $process.Path -eq (Join-Path $live.Game 'Abner.exe')) {
        throw 'Close Abner before continuing.'
    }
}
[void][IO.Directory]::CreateDirectory($history)
$lock = [IO.File]::Open((Join-Path $history 'setup.lock'),'OpenOrCreate','ReadWrite','None')
try {
    $id = (Get-Date -Format 'yyyyMMdd-HHmmss-') + [Guid]::NewGuid().ToString('N').Substring(0,8)
    $stage = Join-Path $history "staging-$id"
    $point = Join-Path $history $id
    if ((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $point)) { throw 'Retry setup.' }
    $replace = @()
    if ($Action -eq 'Install') {
        Expand-AbnerPackage $Package (Join-Path $stage 'Game')
        $replace += 'Game'
    } elseif ($recover) {
        $from = Join-Path $history $Snapshot
        $source = Get-RecoveryPoint $from
        if ($Action -eq 'Rollback') {
            if ($source.Game -eq 'absent') { throw 'No game in this snapshot. Use Restore for data only.' }
            $replace += 'Game'
        }
        $replace += 'Data'
        foreach ($part in $replace) {
            Copy-VerifiedFolder (Join-Path $from $part) (Join-Path $stage $part) $source[$part]
        }
    }
    if ('Game' -in $replace) {
        [void](Get-GameLabel (Join-Path $stage 'Game'))
        [void][IO.Directory]::CreateDirectory($programs)
    }
    # Create a verified, standalone restore point before swapping either live folder.
    $before = @{}
    foreach ($part in 'Game','Data') {
        $before[$part] = Get-FolderRecord $live[$part]
        if ($part -eq 'Game' -and $before.Game -ne 'absent') { [void](Get-GameLabel $live.Game) }
        Copy-VerifiedFolder $live[$part] (Join-Path $point $part) $before[$part]
    }
    [void][IO.Directory]::CreateDirectory($point)
    [IO.File]::WriteAllLines((Join-Path $point 'snapshot.txt'), [string[]]($before.Game,$before.Data))
    [void](Get-RecoveryPoint $point)
    $moved = @()
    try {
        foreach ($part in $replace) {
            $old = Join-Path $stage "old-$part"
            $new = Join-Path $stage $part
            if ((Get-FolderRecord $live[$part]) -cne $before[$part]) { throw 'Game files changed. Retry setup.' }
            [void][IO.Directory]::CreateDirectory($stage)
            if ($before[$part] -ne 'absent') { [IO.Directory]::Move($live[$part],$old) }
            $moved = @($part) + $moved
            if ([IO.Directory]::Exists($new)) { [IO.Directory]::Move($new,$live[$part]) }
        }
    } catch {
        Write-Warning "Switch failed. Recovery point $id has your previous files."
        foreach ($part in $moved) {
            $old = Join-Path $stage "old-$part"
            if ([IO.Directory]::Exists($live[$part])) { [IO.Directory]::Move($live[$part],(Join-Path $stage $part)) }
            if ([IO.Directory]::Exists($old)) { [IO.Directory]::Move($old,$live[$part]) }
        }
        throw
    }
    [pscustomobject]@{ Action=$Action; Snapshot=$id; Game=$live.Game; Data=$live.Data }
    # Remove only redundant verified files. Never recursively remove a user folder.
    try {
        foreach ($part in $moved) {
            $old = Join-Path $stage "old-$part"
            if ($before[$part] -eq 'absent') { continue }
            if ((Get-FolderRecord $old) -cne $before[$part]) { throw 'Staged files changed.' }
            foreach ($file in Get-FlatFiles $old) { [IO.File]::Delete($file.FullName) }
            [IO.Directory]::Delete($old)
        }
        if ([IO.Directory]::Exists($stage)) { [IO.Directory]::Delete($stage) }
    } catch { Write-Warning "Kept temporary copies in $stage. $_" }
} finally { $lock.Dispose() }
