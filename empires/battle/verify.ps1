# Run against the standalone target or a copy extracted from a portable archive.
param([string]$Executable = '.\build\empires-battle\Theater.exe')
$ErrorActionPreference = 'Stop'
$exe = (Get-Item -LiteralPath $Executable).FullName
$root = Join-Path ([IO.Path]::GetTempPath()) ('Empires trials ' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
function Invoke-TheaterTrial([string]$Mission,[string]$Mode,[int]$Expected) {
    $dir = Join-Path $root ([guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($dir)
    $order = Join-Path $dir 'mission.txt'
    $out = Join-Path $dir 'outcome.txt'
    Set-Content -LiteralPath $order -Value $Mission -Encoding Ascii
    $p = Start-Process -FilePath $exe -ArgumentList ($Mode + ' "' + $dir + '"') -WindowStyle Hidden -WorkingDirectory $dir -PassThru -Wait
    if ($p.ExitCode -ne $Expected) { throw "Unexpected exit code $($p.ExitCode) for $Mission" }
    if ($Expected -eq 0) {
        $row = Get-Content -LiteralPath $out -First 1
        if ($row -notmatch '^1 [01] (\d+) (\d+)$' -or [int]$Matches[1] -lt 35 -or
            [int]$Matches[1] -gt 100 -or [int]$Matches[2] -gt 65) { throw "Invalid outcome $row" }
        Write-Output "Passed $Mission -> $row"
        Remove-Item -LiteralPath $out
    } elseif (Test-Path -LiteralPath $out) { throw 'An incomplete match committed a result' }
    Remove-Item -LiteralPath $order
    [IO.Directory]::Delete($dir)
}
foreach ($t in 0..5) {
    Invoke-TheaterTrial "1 147 $t 25 20 $t" '--verify' 0
}
Invoke-TheaterTrial '1 2147483647 2 1 999 5' '--verify' 0
Invoke-TheaterTrial '1 91 4 20 20 2' '--abort' 2
Invoke-TheaterTrial '1 3 6 21 20 2' '--verify' 1
Invoke-TheaterTrial '1 3 0 21 20 2 extra' '--verify' 1
[IO.Directory]::Delete($root)
Write-Output 'Field command passed six maps, extreme odds, withdrawal and invalid orders.'
