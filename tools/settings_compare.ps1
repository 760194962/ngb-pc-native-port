# The settings code, old program against new (docs/33 stage 3): each case is a black.ini and a command line; both
# programs parse them (--dump-settings: every setting as black.ini would get it, and the keys the command line set) and
# the two outputs must be the same. -Old / -New: folders holding "Ninja Gaiden Black.exe" and blackrt.dll.
#   tools\settings_compare.ps1 -Old <dir> -New <dir>
param([Parameter(Mandatory = $true)][string]$Old, [Parameter(Mandatory = $true)][string]$New)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Old = (Resolve-Path -LiteralPath $Old).Path
$New = (Resolve-Path -LiteralPath $New).Path

# Every key black.ini has, away from its default
$full = @'
render = 1080
render_factor = 1.50
scale = 2.500
aa = 0
fps = 30
widescreen = 0
fullscreen = 2
fullscreen_kind = 2
aspect = 21:9
window = 1600x900
fullscreen_res = window
gain = 1.40
gamma = 0.80
mouse_sens = 3.500
mouse_invert = 1
reverb = 0
reverb_gain = 2.50
hrtf = 0
gpfx = 0
autoaim = 0
fov = 95.0
skipanymovie = 0
language = 3
audio_mode = surround
audio_ac3 = 1
audio_dts = 1
online = 1
online_eeprom = D:\some folder\eeprom.bin
online_hdd = "D:\xemu disk\xbox_hdd.qcow2"
online_dns = 1.2.3.4
online_dns_mode = console
online_insigniadns = 192.168.1.9
seamfill = 0
effectsnative = 1
shadowsoft = 0
compile_budget = 2.5
low_latency_present = 1
exclusive_60hz = 0
timer_vblank = 1
move_flash = 0
shadow = 2
vsync = 1
perfhud = 1
aniso = 8
multicore = 1
msaa = 4
hud_centre = 1
kb_a = J,Space
kb_start = F5
padmap_a = b
key_fire = Mouse2
key_objectives = Num3
'@
$odd = @'
render = native
window = auto
aspect = 16:10
fullscreen = 1
audio_mode = mono
online_dns_mode = insigniadns
compile_budget = -1
shadow = 40
aniso = 0
language = 12
fov = 200
gain = 9
fps = 45
render_factor = 3
scale = 0.1
msaa = 99
# a comment
not_a_setting = 5
'@
$cases = @(
    @{ name = 'nothing'; ini = $null; args = @() },
    @{ name = 'full ini'; ini = $full; args = @() },
    @{ name = 'odd ini'; ini = $odd; args = @() },
    @{ name = 'render scale'; ini = "render = scale`nscale = 4"; args = @() },
    @{ name = 'flags over the ini'; ini = $full; args = @('--multicore', '--msaa', '2', '--normal-aspect', '--aspect', '16:10', '--fullscreen-res', 'screen',
        '--no-reverb', '--compile-budget', '7', '--keep-refresh', '--present-early', '0', '--no-aa', '--no-seamfill', '--vsync', '--perfhud',
        '--aniso', '4', '--reverb-gain', '1.5', '--fps', '60', '--mouse-sens', '4', '--mouse-invert', '--autoaim', '--language', '5',
        '--fov', '80', '--no-movie-skip', '--timer-vblank', '--gamma', '1.2', '--gain', '1.1', '--scale', '2') },
    @{ name = 'flags, no ini'; ini = $null; args = @('--no-autoaim', '--fullscreen', '--offline', '--online-dns-mode', 'insigniadns', '--online-insigniadns', '10.0.0.5') },
    @{ name = 'windowed'; ini = $full; args = @('--windowed', '--window', '1280x720', '--resolution', '1440') },
    @{ name = 'resolution WxH'; ini = $null; args = @('--resolution', '2560x1440', '--window', '1280') },
    @{ name = 'resolution native'; ini = $full; args = @('--resolution', 'native') },
    @{ name = 'online paths'; ini = $null; args = @('--online-eeprom', 'D:\a b\eeprom.bin', '--online-hdd', 'D:\c\hdd.qcow2', '--online-dns', '5.6.7.8') },
    @{ name = 'online on'; ini = "online = 0"; args = @('--online') },
    @{ name = 'audio stereo'; ini = $full; args = @('--audio', 'stereo') },
    @{ name = 'audio ac3'; ini = $null; args = @('--audio', 'ac3') },
    @{ name = 'audio dts'; ini = $null; args = @('--audio', 'dts') },
    @{ name = 'audio mono'; ini = $null; args = @('--audio', 'mono') },
    @{ name = '--set'; ini = $full; args = @('--set', 'shadowsoft=1', '--set', 'move_flash=1', '--set', 'window=auto', '--set', 'kb_a=K') },
    @{ name = '--set then flag'; ini = $null; args = @('--set', 'fov=70', '--fov', '100', '--fps', '30', '--set', 'fps=60') }
)

$work = "$root\dist\_settings-$PID"
$bad = 0
try {
    foreach ($c in $cases) {
        $out = @{}
        foreach ($side in @(@('old', $Old), @('new', $New))) {
            $d = "$work\$($side[0])"
            Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
            New-Item -ItemType Directory -Force $d | Out-Null
            Copy-Item -LiteralPath "$($side[1])\Ninja Gaiden Black.exe", "$($side[1])\blackrt.dll" $d
            if ($null -ne $c.ini) { Set-Content -LiteralPath "$d\black.ini" -Value $c.ini -Encoding ascii }
            $a = @('--dump-settings', "`"$d\dump.txt`"") + ($c.args | ForEach-Object { if ($_ -match ' ') { "`"$_`"" } else { $_ } })
            $p = Start-Process -FilePath "$d\Ninja Gaiden Black.exe" -ArgumentList $a -WorkingDirectory $d -PassThru -Wait
            if ($p.ExitCode -or -not (Test-Path -LiteralPath "$d\dump.txt")) { throw "$($c.name): the $($side[0]) program did not dump (exit $($p.ExitCode))" }
            $out[$side[0]] = Get-Content -LiteralPath "$d\dump.txt"
        }
        $diff = Compare-Object $out.old $out.new -SyncWindow 0
        if ($diff) {
            $bad++
            "DIFFERENT: $($c.name)"
            $diff | ForEach-Object { "    $($_.SideIndicator) $($_.InputObject)" }
        } else { "same: $($c.name) ($($out.new.Count) lines)" }
    }
} finally { Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue }
if ($bad) { throw "$bad of $($cases.Count) cases differ" }
"all $($cases.Count) cases the same"
