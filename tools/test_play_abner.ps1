#requires -Version 5.1
param(
    [Parameter(Mandatory)] [string]$Previous,
    [Parameter(Mandatory)] [string]$Current
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$update = Join-Path $PSScriptRoot 'Update-PlayAbner.ps1'
$temp = (Get-Item -LiteralPath ([IO.Path]::GetTempPath())).FullName.TrimEnd('\')
$name = 'Play Abner Test ' + [Guid]::NewGuid().ToString('N')
$root = Join-Path $temp $name
$out = Join-Path $root 'out'
$library = Join-Path $out 'Play Abner'
$manifest = Join-Path $root 'version.json'
$shell = New-Object -ComObject WScript.Shell

function Add-TestBuild([string]$Folder) {
    $source = Get-Item -LiteralPath (Join-Path $Folder 'Abner.exe')
    $version,$short = $source.VersionInfo.ProductVersion -split ' \+ '
    $destination = Join-Path $out "Abner-$version"
    [void][IO.Directory]::CreateDirectory($destination)
    Copy-Item -LiteralPath $source.FullName -Destination $destination
    @{ version=$version.Substring(1); sha256=$short + ('0' * 56) } |
        ConvertTo-Json | Set-Content -LiteralPath $manifest
    return $version
}

function Assert-Target([string]$Relative, [string]$Target) {
    $path = Join-Path $library $Relative
    if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
        $shell.CreateShortcut($path).TargetPath -ne (Join-Path $out $Target)) {
        throw "Incorrect library entry at $path"
    }
}

function Assert-Rejected([string]$Message) {
    try { & $update -Root $root } catch {
        if ($_.Exception.Message -notmatch $Message) { throw }
        return
    }
    throw "Expected rejection matching $Message"
}

if (Test-Path -LiteralPath $root) { throw 'Test folder already exists.' }
[void][IO.Directory]::CreateDirectory($out)
try {
    $prior = Add-TestBuild $Previous
    & $update -Root $root
    $priorLink = Join-Path $library "Play Abner $prior.lnk"
    Assert-Target "Play Abner $prior.lnk" "Abner-$prior\Abner.exe"
    $saved = (Get-FileHash -LiteralPath $priorLink).Hash
    $note = Join-Path $library 'custom notes.txt'
    Set-Content -LiteralPath $note -Value 'keep this'
    $next = Add-TestBuild $Current
    if ($next -eq $prior) { throw 'Use two different version folders.' }

    $staged = Join-Path $out "Abner-$next"
    Rename-Item -LiteralPath $staged -NewName "Abner-$next.0"
    Assert-Rejected 'Missing the current build'
    Rename-Item -LiteralPath "$staged.0" -NewName 'Abner-v999.999.999'
    Assert-Rejected 'Product label does not match'
    Rename-Item -LiteralPath (Join-Path $out 'Abner-v999.999.999') -NewName "Abner-$next"

    $valid = Get-Content -LiteralPath $manifest -Raw
    Set-Content -LiteralPath $manifest -Value ($valid -replace '[a-f0-9]{64}',('f' * 64))
    Assert-Rejected 'Expected v'
    Set-Content -LiteralPath $manifest -Value $valid
    $collision = Join-Path $library "Play Abner $next.lnk"
    $custom = $shell.CreateShortcut($collision)
    $custom.TargetPath = $note
    $custom.Save()
    Assert-Rejected 'Shortcut conflict'
    if ($shell.CreateShortcut($collision).TargetPath -ne $note -or
        (Get-FileHash -LiteralPath $priorLink).Hash -ne $saved) { throw 'Conflict changed the library.' }
    Rename-Item -LiteralPath $collision -NewName 'My notes.lnk'

    & $update -Root $root
    & $update -Root $root
    Assert-Target "Play Abner $next.lnk" "Abner-$next\Abner.exe"
    Assert-Target "Previous versions\Play Abner $prior.lnk" "Abner-$prior\Abner.exe"
    foreach ($version in $prior,$next) { Assert-Target "Version folders\Abner $version.lnk" "Abner-$version" }
    if ((Test-Path -LiteralPath $priorLink) -or (Get-Content -LiteralPath $note) -ne 'keep this' -or
        $shell.CreateShortcut((Join-Path $library 'My notes.lnk')).TargetPath -ne $note) { throw 'Unexpected library change.' }
    Write-Output 'Passed isolated first setup, build label check, conflict handling, upgrade and rerun.'
} finally {
    $created = Get-Item -LiteralPath $root -Force
    if ($created.Parent.FullName -eq $temp -and $created.Name -eq $name -and
        !($created.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $created.FullName -Force -Recurse
    }
}
