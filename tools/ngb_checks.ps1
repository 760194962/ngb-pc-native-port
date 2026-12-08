# The checks a release must pass (tools\make_release.ps1 runs them on the package's own files before it zips them;
# docs/33 stage 0). Throws at the first failure.
#   1. the launcher: no click area drawn that nothing handles (check_launcher_hits.py); the loader: no game address
#      written into its shared code (check_addresses.py)
#   2. the launcher draws its 9 pages for both games in both languages (--snap) and exits cleanly; with -LauncherBaseline
#      the pictures must be the same pixel for pixel as those saved there (-SaveLauncher <folder> saves them).
#      -LauncherFull adds what opens over the pages: the "?" panels, the confirmations, the drop-down lists (for a change
#      to the launcher; about 380 pictures, a few minutes)
#   3. each game program on the player's own unpacked games (never in the repository) runs to the timeout from an empty
#      hard disk: no unimplemented function, no unhandled exception, at least 300 frames, its load meter timing some
#      Direct3D functions. -Games names the folder holding x21\ (Ninja Gaiden Black Hurricane vb-zh-x2.1) and ng04\
#      (Ninja Gaiden 2004's disc); -Ng04UpdateHdd a hard disk folder with 2004's title update installed (TDATA\54430003\$u),
#      copied for its run. A game missing is skipped with a warning. Without -Games, 3 is refused unless -NoGames says so.
# The games run on the integrated GPU (-Gpu 1, Windows' per-program preference, removed afterwards; 2 = the dedicated one).
#   tools\ngb_checks.ps1 -Bin <folder of the programs> -Games <folder> [-Ng04UpdateHdd <hdd>] [-NoGames] [-Seconds 40]
param([Parameter(Mandatory = $true)][string]$Bin, [string]$Games, [string]$Ng04UpdateHdd, [switch]$NoGames, [int]$Seconds = 40,
      [int]$Gpu = 1, [string]$LauncherBaseline, [string]$SaveLauncher, [switch]$LauncherFull)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Bin = (Resolve-Path -LiteralPath $Bin).Path
# the games run from another folder: every path made absolute here
if ($Games) { $Games = (Resolve-Path -LiteralPath $Games).Path }
if ($Ng04UpdateHdd) { $Ng04UpdateHdd = (Resolve-Path -LiteralPath $Ng04UpdateHdd).Path }
if ($LauncherBaseline) { $LauncherBaseline = (Resolve-Path -LiteralPath $LauncherBaseline).Path }
if ($SaveLauncher) { $SaveLauncher = [IO.Path]::GetFullPath((Join-Path (Get-Location).Path $SaveLauncher)) }
if (-not $Games -and -not $NoGames) { throw 'name the unpacked games with -Games <folder>, or say -NoGames to leave the game checks out' }
# On the project's drive, not C:
$work = "$root\dist\_checks-$PID"
New-Item -ItemType Directory -Force $work | Out-Null
$prefs = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
try {
    # 1
    & python -I "$root\tools\check_launcher_hits.py" "$root\launcher\src\main.cpp"
    if ($LASTEXITCODE) { throw 'the launcher has a click area nothing handles' }
    # 1b: no game address written into the loader's shared code (check_addresses.py; docs/33 stage 1)
    & python -I "$root\tools\check_addresses.py"
    if ($LASTEXITCODE) { throw "a game's address is written into the loader's shared code" }

    # 2: a copy of the launcher in a folder of its own (it writes launcher.ini beside itself). A game program running
    # anywhere adds "the game is running" to the settings pages, so the pictures would not compare: refused then.
    # The launcher tells it by the window class BlackLoaderWindow, which Dead or Alive's port uses too: a picture is taken
    # when no such window is open (waiting up to 10 minutes) and taken again when one opened meanwhile.
    Add-Type -Namespace NgbChecks -Name Win -MemberDefinition '[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowW(string c, string t);'
    function Game-Window { [NgbChecks.Win]::FindWindowW('BlackLoaderWindow', $null) -ne [IntPtr]::Zero }
    function Wait-NoGame {
        $until = (Get-Date).AddMinutes(10)
        while (Game-Window) {
            if ((Get-Date) -gt $until) { throw 'a game window (BlackLoaderWindow: this port or Dead or Alive''s) stayed open 10 minutes: the launcher''s pages show it' }
            Start-Sleep -Seconds 2
        }
    }
    $l = "$work\launcher"
    New-Item -ItemType Directory -Force $l | Out-Null
    Copy-Item -LiteralPath "$Bin\Ninja Gaiden Black&2004 PC Launcher.exe" $l
    $exe = "$l\Ninja Gaiden Black&2004 PC Launcher.exe"
    # Each picture: a page, and with -LauncherFull also what opens over the pages (every "?" panel, every confirmation,
    # every drop-down list on the pages that hold them, the pad tab): what a change to the launcher's clicks must keep
    $shots = [System.Collections.Generic.List[object]]::new()
    foreach ($p in 0..8) { $shots.Add(@("p$p", @("$p"))) }
    if ($LauncherFull) {
        foreach ($h in @('image', 'installed', 'register') + (0..27 | ForEach-Object { "$_" })) { $shots.Add(@("help-$h", @('--show-help', $h, '0'))) }
        foreach ($a in 1..14) { $shots.Add(@("ask-$a", @('--show-ask', "$a", '0'))) }
        foreach ($list in 'gpu', 'mode', 'aspect', 'window', 'shadow', 'aniso', 'aa', 'language', 'res', 'uninstall', 'padmap0') {
            foreach ($p in 1..4) { $shots.Add(@("list-$list-p$p", @('--tab', '1', '--show-list', $list, "$p"))) }
        }
        $shots.Add(@('pad-tab', @('--tab', '1', '4')))
    }
    $n = 0
    foreach ($module in 'black', 'ng04') {
        foreach ($lang in 'zh', 'en') {
            foreach ($s in $shots) {
                $png = "$l\$module-$lang-$($s[0]).png"
                $page = $s[1][-1]
                $opts = @($s[1] | Select-Object -SkipLast 1)
                do {
                    Wait-NoGame
                    $proc = Start-Process -FilePath $exe -ArgumentList (@('--module', $module, '--lang', $lang) + $opts + @('--snap', "`"$png`"", $page)) -WorkingDirectory $l -PassThru -Wait
                } while (Game-Window)
                if ($proc.ExitCode -or -not (Test-Path -LiteralPath $png) -or (Get-Item -LiteralPath $png).Length -lt 10000) {
                    throw "the launcher did not draw $($s[0]) of $module in $lang (exit $($proc.ExitCode))"
                }
                $n++
            }
        }
    }
    "launcher: $n pictures drawn ($($shots.Count) per game and language$(if ($LauncherFull) { ': pages, panels, confirmations, lists' } else { ': the 9 pages' }))"
    if ($SaveLauncher) {
        New-Item -ItemType Directory -Force $SaveLauncher | Out-Null
        Copy-Item "$l\*.png" $SaveLauncher -Force
        "launcher: pictures saved in $SaveLauncher"
    }
    if ($LauncherBaseline) {
        & python -I "$root\tools\same_pictures.py" $LauncherBaseline $l
        if ($LASTEXITCODE) { throw "the launcher's pages differ from $LauncherBaseline" }
    }

    # 3
    if ($Games) {
        $runs = @(
            @{ exe = 'Ninja Gaiden Black.exe'; xbe = 'x21\default.xbe'; name = 'Ninja Gaiden Black (x2.1)'; hdd = '' },
            @{ exe = 'Ninja Gaiden.exe'; xbe = 'ng04\default.xbe'; name = 'Ninja Gaiden 2004 (disc)'; hdd = '' },
            @{ exe = 'Ninja Gaiden.exe'; xbe = 'ng04\default.xbe'; name = 'Ninja Gaiden 2004 (title update)'; hdd = $Ng04UpdateHdd })
        foreach ($r in $runs) {
            $xbe = Join-Path $Games $r.xbe
            if (-not (Test-Path -LiteralPath $xbe)) { Write-Warning "$($r.name): no $xbe, skipped"; continue }
            if ($r.name -match 'title update' -and -not $r.hdd) { Write-Warning "$($r.name): no -Ng04UpdateHdd, skipped"; continue }
            # the program, its runtime and seed files in a folder of their own (the caches it writes stay there)
            $d = "$work\game"
            Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force $d | Out-Null
            Copy-Item -LiteralPath "$Bin\$($r.exe)", "$Bin\blackrt.dll" $d
            foreach ($s in 'shader_seed.bin', 'texture_pool.txt', 'draw_states.bin', 'vertex_programs.bin', 'cpu_textures.bin') {
                $f = if (Test-Path -LiteralPath "$Bin\$s") { "$Bin\$s" } else { "$root\seed\$s" }
                Copy-Item -LiteralPath $f $d
            }
            if ($r.hdd) { Copy-Item -Recurse -LiteralPath $r.hdd "$d\hdd" } else { New-Item -ItemType Directory -Force "$d\hdd" | Out-Null }
            $prog = "$d\$($r.exe)"
            Set-ItemProperty $prefs -Name $prog -Value "GpuPreference=$Gpu;"
            $log = "$d\game.log"
            try {
                $proc = Start-Process -FilePath $prog -WorkingDirectory $d -PassThru -ArgumentList @(
                    "`"$xbe`"", '--background', '--offline', '--window', '1280x720', '--timeout', $Seconds, '--shot-every', '100000000',
                    '--hdd', "`"$d\hdd`"", '--log', "`"$log`"")
                if (-not $proc.WaitForExit(($Seconds + 120) * 1000)) { Stop-Process -Id $proc.Id -Force; throw "$($r.name): still running $($Seconds + 120) s after start" }
            } finally { Remove-ItemProperty $prefs -Name $prog -ErrorAction SilentlyContinue }
            $text = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
            $faults = [regex]::Matches($text, 'UNIMPLEMENTED|exiting with code 1 \(unhandled').Count
            $frames = ([regex]::Matches($text, 'frame (\d+) presented') | ForEach-Object { [int]$_.Groups[1].Value } | Measure-Object -Maximum).Maximum
            $timed = if ($text -match 'the time of (\d+) Direct3D functions') { [int]$Matches[1] } else { 0 }
            $timeout = $text -match 'exit requested: timeout'
            # the title update's run must really be the update (main.cpp: the disc's program swapped for it)
            if ($r.hdd -and $text -notmatch 'the title update on the hard disk runs instead') { throw "$($r.name): the disc's program ran, not the update in $($r.hdd)" }
            if ($faults -or -not $timeout -or $frames -lt 300 -or $timed -lt 1) {
                $keep = "$root\dist\check-$($r.name -replace '[^\w]', '_').log"
                Copy-Item -LiteralPath $log $keep -ErrorAction SilentlyContinue
                throw "$($r.name): $faults faults, $([int]$frames) frames, $timed Direct3D functions timed, ran to the timeout: $timeout (exit $($proc.ExitCode); log $keep)"
            }
            "$($r.name): $Seconds s, $frames frames, $timed Direct3D functions timed, no faults"
        }
    } else { Write-Warning 'the games were not run (-NoGames)' }
} finally {
    Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
}
'all checks passed'
