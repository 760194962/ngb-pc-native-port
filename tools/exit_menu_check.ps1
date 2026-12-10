# The EXIT GAME row, used as a player uses it (docs/34): each installed game under -Games whose program installs the row
# is driven by scripted presses from an empty hard disk to its menu, down to the last row, Ⓐ (the box opens), Ⓑ (it
# closes), Ⓐ, Ⓐ: the log must show the box asked twice, closed once and the exit, and the program end with code 0.
# A build without the row (its log says so) is listed as such, not failed. -Shots keeps the pictures of each run.
#   tools\exit_menu_check.ps1 -Bin <folder of the programs> -Games <folder> [-Ng04UpdateHdd <hdd>[,<hdd>]] [-Shots <folder>]
# Timing (2026-12-09, --skip-videos): Black's title takes presses from about 60 s; 2004's title from about 100 s and
# only after the pad was used once (a press before START), and it goes back to its movie if left alone for long.
param([Parameter(Mandatory = $true)][string]$Bin, [Parameter(Mandatory = $true)][string]$Games, [string[]]$Ng04UpdateHdd,
      [string]$Shots)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Bin = (Resolve-Path $Bin).Path
$Games = (Resolve-Path $Games).Path
$Ng04UpdateHdd = @($Ng04UpdateHdd | Where-Object { $_ } | ForEach-Object { (Resolve-Path $_).Path })
. "$PSScriptRoot\ng04_updates.ps1"

function Downs([double]$from) { (0..7 | ForEach-Object { "$($from + $_ * 0.6)s:down" }) -join ',' }
$scripts = @{
    black = @{ exe = 'Ninja Gaiden Black.exe'; press = "65s:start,$(Downs 69),75s:a,77s:b,79s:a,81s:a"; timeout = 95; shot = 66 }
    ng04  = @{ exe = 'Ninja Gaiden.exe'; press = "104s:start*1200,108s:a*600,112s:start*80,$(Downs 116),122s:a,124s:b,126s:a,128s:a"
               timeout = 136; shot = 112 }
}
$runs = @()
foreach ($dir in Get-ChildItem -LiteralPath $Games -Directory | Sort-Object Name) {
    $x = Join-Path $dir.FullName 'default.xbe'
    if (-not (Test-Path -LiteralPath $x)) { continue }
    $b = [IO.File]::ReadAllBytes($x)
    $cert = [BitConverter]::ToUInt32($b, 0x118) - [BitConverter]::ToUInt32($b, 0x104)
    $ng04 = [BitConverter]::ToUInt32($b, [int]$cert + 8) -eq 0x54430003
    $runs += @{ name = $dir.Name; xbe = $x; s = $scripts[$(if ($ng04) { 'ng04' } else { 'black' })]; hdd = '' }
    foreach ($uh in $(if ($ng04) { Get-Ng04UpdateHdds $b $Ng04UpdateHdd })) {
        $runs += @{ name = "$($dir.Name) title update"; xbe = $x; s = $scripts.ng04; hdd = $uh }
    }
}
$work = "$root\dist\_exit_menu_work"
$failed = @()
foreach ($r in $runs) {
    Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $work | Out-Null
    if ($r.hdd) { Copy-Item -Recurse -LiteralPath $r.hdd "$work\hdd" } else { New-Item -ItemType Directory -Force "$work\hdd" | Out-Null }
    $s = $r.s
    $opts = @("`"$($r.xbe)`"", '--background', '--offline', '--skip-videos', '--timeout', $s.timeout, '--window', '1280x720',
              '--hdd', "`"$work\hdd`"", '--log', "`"$work\game.log`"", '--press', $s.press)
    $tag = $r.name -replace '[^\w]', '_'
    if ($Shots) { $opts += @('--screenshot', "`"$Shots\$tag`"", '--shot-every', '30', '--shot-start', $s.shot) }
    $p = Start-Process -FilePath "$Bin\$($s.exe)" -ArgumentList $opts -WorkingDirectory $work -PassThru -Wait
    $log = Get-Content -LiteralPath "$work\game.log" -Raw
    $asked = [regex]::Matches($log, 'exit menu: EXIT GAME selected').Count
    $closed = [regex]::Matches($log, 'exit menu: no, back to the menu').Count
    $left = $log -match 'exit requested: EXIT GAME'
    if ($log -match 'no EXIT GAME row' -or $log -notmatch 'EXIT GAME row installed') {
        "$($r.name): no EXIT GAME row in this build"
    } elseif ($asked -eq 2 -and $closed -eq 1 -and $left -and $p.ExitCode -eq 0) {
        "$($r.name): EXIT GAME asked, closed, asked, left (exit 0)"
    } else {
        $keep = "$root\dist\exit-menu-$tag.log"
        Copy-Item -LiteralPath "$work\game.log" $keep
        $failed += "$($r.name): asked $asked, closed $closed, left $left, exit $($p.ExitCode) (log $keep)"
    }
}
Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
if ($failed) { throw "EXIT GAME failed:`n$($failed -join "`n")" }
'EXIT GAME checks passed'
