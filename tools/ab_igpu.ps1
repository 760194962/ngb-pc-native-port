# Before / after performance on the integrated GPU (the iron rule: nothing added may slow the game; docs/33 stage 0).
# Black's attract demo (-BlackSeconds) and Ninja Gaiden 2004's opening (-Ng04Seconds), old and new alternated -Runs times,
# each from an empty shader cache and its own copy of the hard disk, recorded with --perf-at; tools\perf_sum.py sums up.
#   -Old / -New: folders holding blackrt.dll (and the game programs if they changed; else -Bin's are used)
#   -Games: the folder holding x21\ and ng04\ (the player's own unpacked games, never in the repository)
#   -BlackHdd / -Ng04Hdd: hard disk folders to copy for each run (none: an empty one)
# Check first that no remote-control program (AweSun) is capturing the screen: it slows the desktop and fakes the
# numbers; its CPU time is printed before and after.
#   tools\ab_igpu.ps1 -Old <dir> -New <dir> -Bin <dir> -Games <dir> -Out <dir> [-Runs 2] [-Ng04Hdd <hdd>]
param([Parameter(Mandatory = $true)][string]$Old, [Parameter(Mandatory = $true)][string]$New, [Parameter(Mandatory = $true)][string]$Bin,
      [Parameter(Mandatory = $true)][string]$Games, [Parameter(Mandatory = $true)][string]$Out, [int]$Runs = 2,
      [int]$BlackSeconds = 160, [int]$Ng04Seconds = 44, [string]$BlackHdd, [string]$Ng04Hdd, [int]$Gpu = 1)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
# the games run from another folder: every path made absolute here
$Old, $New, $Bin, $Games = @($Old, $New, $Bin, $Games) | ForEach-Object { (Resolve-Path -LiteralPath $_).Path }
if ($BlackHdd) { $BlackHdd = (Resolve-Path -LiteralPath $BlackHdd).Path }
if ($Ng04Hdd) { $Ng04Hdd = (Resolve-Path -LiteralPath $Ng04Hdd).Path }
function Remote-Cpu { (@(Get-Process | Where-Object { $_.ProcessName -match 'AweSun|SunloginClient|TeamViewer|ToDesk' } | ForEach-Object { [math]::Round($_.CPU, 1) }) -join '/') }

function Run-One($tag, $side, $exeName, $xbe, $hdd, $sec) {
    $w = "$Out\_bin"
    Remove-Item -Recurse -Force -LiteralPath $w -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $w | Out-Null
    $exeSrc = if (Test-Path -LiteralPath "$side\$exeName") { "$side\$exeName" } else { "$Bin\$exeName" }
    Copy-Item -LiteralPath $exeSrc, "$side\blackrt.dll" $w
    foreach ($s in 'shader_seed.bin', 'texture_pool.txt', 'draw_states.bin', 'vertex_programs.bin', 'cpu_textures.bin') { Copy-Item -LiteralPath "$root\seed\$s" $w }
    $exe = "$w\$exeName"
    $o = "$Out\$tag"
    Remove-Item -Recurse -Force -LiteralPath $o -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $o | Out-Null
    if ($hdd) { Copy-Item -Recurse -LiteralPath $hdd "$o\hdd" } else { New-Item -ItemType Directory -Force "$o\hdd" | Out-Null }
    Set-ItemProperty $prefs -Name $exe -Value "GpuPreference=$Gpu;"
    try {
        $p = Start-Process -FilePath $exe -WorkingDirectory $w -PassThru -ArgumentList @(
            "`"$xbe`"", '--hdd', "`"$o\hdd`"", '--log', "`"$o\run.log`"", '--background', '--window', '1280x720', '--timeout', $sec,
            '--shot-every', '100000000', '--hitch-detail', '--perf-at', "3:$($sec - 10)")
        if (-not $p.WaitForExit(($sec + 130) * 1000)) { Stop-Process -Id $p.Id -Force; Write-Warning "$tag did not end" }
    } finally { Remove-ItemProperty $prefs -Name $exe -ErrorAction SilentlyContinue }
    $rec = Get-ChildItem "$w\perf" -Directory -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($rec) { Move-Item -LiteralPath $rec.FullName "$o\perf" }
    Remove-Item -Recurse -Force -LiteralPath "$o\hdd", $w
    "$tag done (exit $($p.ExitCode))"
}

"started $(Get-Date); remote-control CPU s: $(Remote-Cpu)"
foreach ($r in 1..$Runs) {
    Run-One "black_old_r$r" $Old 'Ninja Gaiden Black.exe' "$Games\x21\default.xbe" $BlackHdd $BlackSeconds
    Run-One "black_new_r$r" $New 'Ninja Gaiden Black.exe' "$Games\x21\default.xbe" $BlackHdd $BlackSeconds
    Run-One "ng04_old_r$r" $Old 'Ninja Gaiden.exe' "$Games\ng04\default.xbe" $Ng04Hdd $Ng04Seconds
    Run-One "ng04_new_r$r" $New 'Ninja Gaiden.exe' "$Games\ng04\default.xbe" $Ng04Hdd $Ng04Seconds
}
"done $(Get-Date); remote-control CPU s: $(Remote-Cpu) (a rise of more than a few seconds: it was capturing, the numbers are not good)"
& python -I "$root\tools\perf_sum.py" $Out
