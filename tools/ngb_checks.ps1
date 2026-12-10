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
#      Direct3D functions. -Games names the folder holding the installed games, one folder each: every one found is run,
#      by the program its title ID calls for. -Ng04UpdateHdd: hard disk folders (comma-separated) each with a 2004 title
#      update installed (TDATA\54430003\$u), copied for a second run of each 2004 disc it updates (the loader's rule,
#      title_update.h: the same region, newer; the US 1.06.04, the European 1.14.05). Without -Games, 3 is refused unless
#      -NoGames says so.
#      Each run's setup lines (build, tables, patches, hooks) are kept with -SaveGames <folder> and must match those in
#      -GameBaseline <folder>.
#      The bundled programs found beside them (shared/known_xbes.inc, need Bundled: Black's arcade game, the SNES trilogy)
#      run too, for -BundledSeconds, started as their game starts them (a launch data page); no load meter needed there.
# The games run on the integrated GPU (-Gpu 1, Windows' per-program preference, removed afterwards; 2 = the dedicated one).
#   tools\ngb_checks.ps1 -Bin <folder of the programs> -Games <folder> [-Ng04UpdateHdd <hdd>] [-NoGames] [-Seconds 40] [-BundledSeconds 20]
param([Parameter(Mandatory = $true)][string]$Bin, [string]$Games, [string[]]$Ng04UpdateHdd, [switch]$NoGames, [int]$Seconds = 40,
      [int]$BundledSeconds = 20,
      [int]$Gpu = 1, [string]$LauncherBaseline, [string]$SaveLauncher, [switch]$LauncherFull,
      [string]$SaveGames, [string]$GameBaseline)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Bin = (Resolve-Path -LiteralPath $Bin).Path
# the games run from another folder: every path made absolute here
if ($Games) { $Games = (Resolve-Path -LiteralPath $Games).Path }
$Ng04UpdateHdd = @($Ng04UpdateHdd | Where-Object { $_ } | ForEach-Object { (Resolve-Path -LiteralPath $_).Path })
. "$PSScriptRoot\ng04_updates.ps1"
if ($LauncherBaseline) { $LauncherBaseline = (Resolve-Path -LiteralPath $LauncherBaseline).Path }
if ($GameBaseline) { $GameBaseline = (Resolve-Path -LiteralPath $GameBaseline).Path }
if ($SaveGames) { $SaveGames = [IO.Path]::GetFullPath((Join-Path (Get-Location).Path $SaveGames)) }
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
        foreach ($h in @('image', 'installed', 'register', 'dlc') + (0..27 | ForEach-Object { "$_" })) { $shots.Add(@("help-$h", @('--show-help', $h, '0'))) }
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
        # Every installed game under -Games (a folder with default.xbe and the game's files; one with the program alone is
        # skipped), each by its own program (the XBE's title ID: 54430003 Ninja Gaiden 2004, else Ninja Gaiden Black), so a
        # build added to the port is run as soon as its files are there (docs/34 §3). 2004 also with its title update.
        $runs = @()
        # The bundled programs (shared/known_xbes.inc, need Bundled), each run as its game starts it: with the launch data
        # page XAPI's XLaunchNewImage leaves (kernel/k_misc.cpp), the program's own title ID in it (with another the SNES
        # trilogy goes back at once) and the game's return path in the title's data.
        $bundled = @{}
        foreach ($m in [regex]::Matches((Get-Content -LiteralPath "$root\shared\known_xbes.inc" -Raw), 'X\("([0-9a-f]{64})", "([^"]+)", [^,]+, Bundled,')) { $bundled[$m.Groups[1].Value] = $m.Groups[2].Value }
        function New-LaunchPage([string]$file, [uint32]$title, [string]$out) {
            $p = New-Object byte[] 4096
            $put = { param($at, [string]$s) $b = [Text.Encoding]::ASCII.GetBytes($s); [Array]::Copy($b, 0, $p, $at, $b.Length) }
            [BitConverter]::GetBytes($title).CopyTo($p, 4)
            & $put 8 "\Device\CdRom0;$file"
            # XAPI's own copy of the path, device and file apart (its length with the 0 at +0x216)
            [BitConverter]::GetBytes([uint16]1).CopyTo($p, 0x214); [BitConverter]::GetBytes([uint16]15).CopyTo($p, 0x216)
            & $put 0x21C '\Device\CdRom0'; & $put 0x22B $file
            # the title's data (+0x400): the game's "go back to D:\default.xbe" (2 at +0x220); what Black keeps after it
            # (+0x328 on, its own state) is left out: no bundled program needs it to start
            [BitConverter]::GetBytes([uint32]2).CopyTo($p, 0x620); & $put 0x624 'D:\default.xbe'
            [IO.File]::WriteAllBytes($out, $p)
        }
        foreach ($dir in Get-ChildItem -LiteralPath $Games -Directory | Sort-Object Name) {
            $x = Join-Path $dir.FullName 'default.xbe'
            if (-not (Test-Path -LiteralPath $x)) { continue }
            if (@(Get-ChildItem -LiteralPath $dir.FullName -File).Count + @(Get-ChildItem -LiteralPath $dir.FullName -Directory).Count -lt 6) {
                Write-Warning "$($dir.Name): default.xbe without the game's files, skipped"
                continue
            }
            $b = [IO.File]::ReadAllBytes($x)
            $cert = [BitConverter]::ToUInt32($b, 0x118) - [BitConverter]::ToUInt32($b, 0x104)
            $ng04 = [BitConverter]::ToUInt32($b, [int]$cert + 8) -eq 0x54430003
            $exe = if ($ng04) { 'Ninja Gaiden.exe' } else { 'Ninja Gaiden Black.exe' }
            $runs += @{ exe = $exe; xbe = "$($dir.Name)\default.xbe"; name = $dir.Name; hdd = '' }
            # with each title update it takes (tools\ng04_updates.ps1, the loader's rule)
            if ($ng04) {
                foreach ($uh in Get-Ng04UpdateHdds $b $Ng04UpdateHdd) {
                    $runs += @{ exe = $exe; xbe = "$($dir.Name)\default.xbe"; name = "$($dir.Name) title update"; hdd = $uh }
                }
            }
            foreach ($f in Get-ChildItem -LiteralPath $dir.FullName -File -Filter *.xbe | Sort-Object Name) {
                $h = (Get-FileHash -LiteralPath $f.FullName -Algorithm SHA256).Hash.ToLower()
                if (-not $bundled.ContainsKey($h)) { continue }
                $fb = [IO.File]::ReadAllBytes($f.FullName)
                $fc = [BitConverter]::ToUInt32($fb, 0x118) - [BitConverter]::ToUInt32($fb, 0x104)
                $runs += @{ exe = $exe; xbe = "$($dir.Name)\$($f.Name)"; name = "$($dir.Name) $($f.BaseName)"; hdd = ''; page = $f.Name; title = [BitConverter]::ToUInt32($fb, [int]$fc + 8) }
            }
        }
        if (-not $runs) { throw "no installed game under $Games" }
        foreach ($r in $runs) {
            $xbe = Join-Path $Games $r.xbe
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
            $secs = if ($r.page) { $BundledSeconds } else { $Seconds }
            $more = @()
            if ($r.page) { New-LaunchPage $r.page $r.title "$d\launch.bin"; $more = @('--launch-data', "`"$d\launch.bin`"") }
            try {
                $proc = Start-Process -FilePath $prog -WorkingDirectory $d -PassThru -ArgumentList (@(
                    "`"$xbe`"", '--background', '--offline', '--window', '1280x720', '--timeout', $secs, '--shot-every', '100000000',
                    '--hdd', "`"$d\hdd`"", '--log', "`"$log`"") + $more)
                if (-not $proc.WaitForExit(($secs + 120) * 1000)) { Stop-Process -Id $proc.Id -Force; throw "$($r.name): still running $($secs + 120) s after start" }
            } finally { Remove-ItemProperty $prefs -Name $prog -ErrorAction SilentlyContinue }
            $text = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
            $faults = [regex]::Matches($text, 'UNIMPLEMENTED|exiting with code 1 \(unhandled').Count
            $frames = ([regex]::Matches($text, 'frame (\d+) presented') | ForEach-Object { [int]$_.Groups[1].Value } | Measure-Object -Maximum).Maximum
            $timed = if ($text -match 'the time of (\d+) Direct3D functions') { [int]$Matches[1] } else { 0 }
            $timeout = $text -match 'exit requested: timeout'
            # the title update's run must really be the update (main.cpp: the disc's program swapped for it)
            if ($r.hdd -and $text -notmatch 'the title update on the hard disk runs instead') { throw "$($r.name): the disc's program ran, not the update in $($r.hdd)" }
            # the load meter times the main programs' Direct3D only (the bundled ones have no loading)
            if ($faults -or -not $timeout -or $frames -lt 300 -or ($timed -lt 1 -and -not $r.page)) {
                $keep = "$root\dist\check-$($r.name -replace '[^\w]', '_').log"
                Copy-Item -LiteralPath $log $keep -ErrorAction SilentlyContinue
                throw "$($r.name): $faults faults, $([int]$frames) frames, $timed Direct3D functions timed, ran to the timeout: $timeout (exit $($proc.ExitCode); log $keep)"
            }
            # What the program was given before it started: its build, tables, patches and hooks, as the log's setup lines say
            # (docs/34 §3: a patch quietly not installed shows nowhere else). Kept with -SaveGames, compared with -GameBaseline.
            $setup = @()
            foreach ($line in (Get-Content -LiteralPath $log)) {
                $t = $line -replace '^\s*[\d.]+ \[\s*\d+\] ', ''
                if ($t -match '^starting XBE entry point') { break }
                if ($t -match '^(xbe: sha256|fs patch:|kernel: |hooks:|\[dsound\] I3DL2|game load:|fiber:|rdtsc:|exit menu:|ng04 exit menu:|music 5\.1:|\[cputex\]|\[sound\]|\[hud\]|live boxes:|image: game code|aspect|wide)') { $setup += $t }
            }
            $tag = $r.name -replace '[^\w]', '_'
            if ($SaveGames) {
                New-Item -ItemType Directory -Force $SaveGames | Out-Null
                $setup | Set-Content -LiteralPath "$SaveGames\$tag.setup.txt" -Encoding utf8
            }
            if ($GameBaseline) {
                $base = "$GameBaseline\$tag.setup.txt"
                if (-not (Test-Path -LiteralPath $base)) { throw "$($r.name): no setup baseline $base" }
                $diff = Compare-Object (Get-Content -LiteralPath $base) $setup
                if ($diff) { throw "$($r.name): set up differently from $base`n$(($diff | ForEach-Object { "  $($_.SideIndicator) $($_.InputObject)" }) -join "`n")" }
            }
            "$($r.name): $secs s, $frames frames, $timed Direct3D functions timed, no faults, $($setup.Count) setup lines$(if ($GameBaseline) { ' as the baseline' })"
        }
    } else { Write-Warning 'the games were not run (-NoGames)' }
} finally {
    Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
}
'all checks passed'
