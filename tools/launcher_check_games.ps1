# What the launcher makes of game folders (install::check_game, through its --check-game test option): for each installed
# game under -Games, the folder as it is and with each other program missing or replaced by another file, plus an empty
# folder. Only the .xbe files are copied (check_game reads nothing else). One line per case into -Out; run on two
# launchers and compare the files (docs/34 §3: the launcher's recognition of builds).
#   tools\launcher_check_games.ps1 -Exe <launcher.exe> -Games <folder> -Out <file>
param([Parameter(Mandatory = $true)][string]$Exe, [Parameter(Mandatory = $true)][string]$Games, [Parameter(Mandatory = $true)][string]$Out)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Exe = (Resolve-Path -LiteralPath $Exe).Path
$Games = (Resolve-Path -LiteralPath $Games).Path
$work = "$root\dist\_check_games"
Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $work | Out-Null
$lines = @()
function Check($name, $dir) {
    $o = "$work\result.txt"
    Remove-Item -LiteralPath $o -ErrorAction SilentlyContinue
    Start-Process -FilePath $Exe -ArgumentList @('--check-game', "`"$dir`"", "`"$o`"") -WorkingDirectory $work -Wait | Out-Null
    $r = if (Test-Path -LiteralPath $o) { (Get-Content -LiteralPath $o -Encoding UTF8) -join ' ' } else { '(no answer)' }
    "$name`t$r"
}
try {
    $lines += Check 'empty' (New-Item -ItemType Directory -Force "$work\empty").FullName
    foreach ($g in Get-ChildItem -LiteralPath $Games -Directory | Sort-Object Name) {
        $xbes = @(Get-ChildItem -LiteralPath $g.FullName -Filter *.xbe -File)
        if (-not ($xbes | Where-Object Name -eq 'default.xbe')) { continue }
        $case = "$work\case"
        $make = {
            param($skip, $swap)
            Remove-Item -Recurse -Force -LiteralPath $case -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force $case | Out-Null
            foreach ($x in $xbes) {
                if ($x.Name -eq $skip) { continue }
                if ($x.Name -eq $swap) { [IO.File]::WriteAllBytes("$case\$($x.Name)", [byte[]](1..64)) } else { Copy-Item -LiteralPath $x.FullName "$case\$($x.Name)" }
            }
        }
        & $make '' ''
        $lines += Check "$($g.Name)" $case
        foreach ($x in $xbes | Where-Object Name -ne 'default.xbe') {
            & $make $x.Name ''
            $lines += Check "$($g.Name) without $($x.Name)" $case
            & $make '' $x.Name
            $lines += Check "$($g.Name) with another $($x.Name)" $case
        }
    }
} finally { Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue }
$lines | Set-Content -LiteralPath $Out -Encoding utf8
"$($lines.Count) cases written to $Out"
