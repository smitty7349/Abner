#requires -Version 5.1
param(
    [Parameter(Mandatory)] [string]$Previous,
    [Parameter(Mandatory)] [string]$Current
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot 'Abner-Setup.ps1'
$original = $env:LOCALAPPDATA
$temp = (Get-Item -LiteralPath ([IO.Path]::GetTempPath())).FullName.TrimEnd('\')
$name = 'AbnerSetupTest-' + [Guid]::NewGuid().ToString('N')
$folder = Join-Path $temp $name
if (Test-Path -LiteralPath $folder) { throw 'Nonempty test location.' }
[void][IO.Directory]::CreateDirectory($folder)
try {
    $env:LOCALAPPDATA = $folder
    $data = Join-Path $folder 'Abner'
    $exe = Join-Path $folder 'Programs\Abner\Abner.exe'
    $profile = Join-Path $data 'profiles.txt'
    $battle = Join-Path $data 'checkpoint-1.bin'
    $controls = Join-Path $data 'controls.txt'
    function Assert-Rejected([scriptblock]$Run,[string]$Reason) {
        try { & $Run } catch {
            if ($_.Exception.Message -notmatch $Reason) { throw }
            return
        }
        throw "Expected rejection matching $Reason"
    }
    function Assert-Setup([bool]$Result,[string]$Step) {
        if (!$Result) { throw "Setup test failed during $Step" }
    }
    $first = & $setup Install -Package $Previous
    Assert-Setup ((Test-Path -LiteralPath $exe) -and !(Test-Path -LiteralPath $data)) 'fresh install'
    $old = (Get-FileHash -LiteralPath $exe).Hash
    [void][IO.Directory]::CreateDirectory($data)
    [IO.File]::WriteAllText($profile,'First commander')
    [IO.File]::WriteAllBytes($battle,[byte[]](7,0,255,4,8))
    $saved = (Get-FileHash -LiteralPath $battle).Hash
    $safe = & $setup Backup
    $upgrade = & $setup Install -Package $Current
    $new = (Get-FileHash -LiteralPath $exe).Hash
    Assert-Setup ($old -ne $new -and (Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'update preserving saves'
    [IO.File]::WriteAllText($profile,'Second commander')
    [IO.File]::WriteAllText($controls,'New controls')
    [IO.File]::WriteAllBytes($battle,[byte[]](1,2,3))
    $resume = & $setup Restore -Snapshot $safe.Snapshot
    Assert-Setup ((Get-FileHash -LiteralPath $exe).Hash -eq $new -and
        [IO.File]::ReadAllText($profile) -eq 'First commander' -and
        !(Test-Path -LiteralPath $controls) -and (Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'data restore'
    [void](& $setup Restore -Snapshot $resume.Snapshot)
    Assert-Setup ((Test-Path -LiteralPath $controls) -and [IO.File]::ReadAllText($profile) -eq 'Second commander') 'undo restore'
    [void](& $setup Rollback -Snapshot $upgrade.Snapshot)
    Assert-Setup ((Get-FileHash -LiteralPath $exe).Hash -eq $old -and
        !(Test-Path -LiteralPath $controls) -and (Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'rollback'
    $points = @(& $setup List)
    Assert-Setup ($points.Count -eq 6 -and $points.Snapshot -contains $upgrade.Snapshot) 'verified listing'
    Assert-Rejected { & $setup Rollback -Snapshot $first.Snapshot } 'No game'
    Assert-Rejected { & $setup Restore -Snapshot '..\bad' } 'Snapshot'
    $bad = Join-Path $folder (Split-Path -Leaf $Current)
    Copy-Item -LiteralPath $Current -Destination $bad
    [IO.File]::WriteAllText("$bad.sha256",'bad')
    Assert-Rejected { & $setup Install -Package $bad } 'SHA-256 mismatch'
    $archive = [IO.Compression.ZipFile]::Open($bad,'Update')
    try { [void]$archive.CreateEntry('unexpected.txt') } finally { $archive.Dispose() }
    [IO.File]::WriteAllText("$bad.sha256","$((Get-FileHash -LiteralPath $bad).Hash)  $(Split-Path -Leaf $bad)")
    Assert-Rejected { & $setup Install -Package $bad } 'Unexpected ZIP contents'
    $broken = Join-Path $folder "Abner-History\$($safe.Snapshot)\Data\profiles.txt"
    [IO.File]::WriteAllText($broken,'Damaged snapshot')
    Assert-Rejected { & $setup Restore -Snapshot $safe.Snapshot } 'Snapshot verification failed'
    Assert-Setup ((Get-FileHash -LiteralPath $exe).Hash -eq $old -and
        [IO.File]::ReadAllText($profile) -eq 'First commander' -and
        (Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'rejection preserving current files'
    # Simulate a stopped update after the old folder was moved away. A verified
    # recovery point must still restore the package and its compatible profile.
    $installed = (Get-Item -LiteralPath $exe).Directory
    if ($installed.FullName -ne (Join-Path $folder 'Programs\Abner')) { throw 'Unexpected install folder.' }
    [IO.Directory]::Move($installed.FullName,(Join-Path $folder 'interrupted'))
    [void](& $setup Rollback -Snapshot $upgrade.Snapshot)
    Assert-Setup ((Get-FileHash -LiteralPath $exe).Hash -eq $old -and
        [IO.File]::ReadAllText($profile) -eq 'First commander' -and
        (Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'interrupted update recovery'
    [void](& $setup Restore -Snapshot $first.Snapshot)
    Assert-Setup (!(Test-Path -LiteralPath $data)) 'restore empty profile'
    [void](& $setup Restore -Snapshot $upgrade.Snapshot)
    Assert-Setup ((Get-FileHash -LiteralPath $battle).Hash -eq $saved) 'restore missing profile'
    Write-Output 'Passed isolated install, update, backup, restore, rollback, interruption, checksum and damaged file tests.'
} finally {
    $env:LOCALAPPDATA = $original
    $created = Get-Item -LiteralPath $folder -Force
    if ($created.Parent.FullName -eq $temp -and $created.Name -eq $name -and
        !($created.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $created.FullName -Recurse -Force
    }
}
