# Clicks every control of the launcher, one at a time, with real mouse messages on a live window, and keeps what each
# click led to: the window captured afterwards and the settings files it wrote (docs/33 stage 4). Run on two launchers
# and compare the folders (tools\same_pictures.py for the pictures; the .txt files must be the same): a change to how the
# launcher handles clicks must leave every result as it was.
#   tools\launcher_clicks.ps1 -Exe <launcher.exe> -Out <folder> [-Modules black,ng04] [-PlanOnly]
# Each state the launcher is opened in (each page, the pad tab, every confirmation, every "?" panel, every drop-down list
# on the pages that hold it) is first drawn with --snap --hits; tools\launcher_click_plan.py picks the click areas (not
# those that leave the launcher: file dialogs, the game, the browser, the network, installs). Each click then gets a
# fresh copy of the launcher in a folder of its own, opened in that state, clicked once in the middle of the area.
# Takes a while (some 1000 clicks, about 2 s each; run again on the same -Out, it carries on where it was stopped); a game window open (BlackLoaderWindow) would show on the pages, so
# none may be.
param([Parameter(Mandatory = $true)][string]$Exe, [Parameter(Mandatory = $true)][string]$Out, [string[]]$Modules = @('black', 'ng04'),
      [switch]$PlanOnly)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$Exe = (Resolve-Path -LiteralPath $Exe).Path
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path -LiteralPath $Out).Path
Add-Type -AssemblyName System.Drawing
Add-Type -Namespace NgbClicks -Name W -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool PostMessage(System.IntPtr h, uint m, System.IntPtr w, System.IntPtr l);
[DllImport("user32.dll")] public static extern bool GetClientRect(System.IntPtr h, out RECT r);
[DllImport("user32.dll")] public static extern bool PrintWindow(System.IntPtr h, System.IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[DllImport("user32.dll", CharSet = CharSet.Unicode)] public static extern System.IntPtr FindWindowW(string c, string t);
public struct RECT { public int L, T, R, B; }
'@
[NgbClicks.W]::SetProcessDPIAware() | Out-Null # real pixels: the launcher is DPI aware
if ([NgbClicks.W]::FindWindowW('BlackLoaderWindow', $null) -ne [IntPtr]::Zero) { throw 'a game window (BlackLoaderWindow) is open: the launcher would show it' }

# The states: name -> the launcher's options, the page last
$states = [ordered]@{}
foreach ($p in 0..8) { $states["p$p"] = @("$p") }
$states['p4-tab1'] = @('--tab', '1', '4')
foreach ($a in 1..14) { $states["ask-$a"] = @('--show-ask', "$a", '0') }
foreach ($h in @('image', 'installed', 'register', 'dlc') + (0..27 | ForEach-Object { "$_" })) { $states["help-$h"] = @('--show-help', $h, '0') }
foreach ($l in 'gpu', 'mode', 'aspect', 'window', 'shadow', 'aniso', 'aa', 'language', 'res', 'uninstall', 'padmap0') {
    foreach ($p in 1..4) { $states["list-$l-p$p"] = @('--tab', '1', '--show-list', $l, "$p") }
}

# the same folder for every run, so the paths the launcher shows (the game folder below it) are the same in two runs
$work = "$root\dist\_clicks_work"
foreach ($module in $Modules) {
    # 1: each state's click areas
    $hd = "$Out\hits-$module"
    New-Item -ItemType Directory -Force $hd, $work | Out-Null
    foreach ($s in $states.Keys) {
        if (Test-Path -LiteralPath "$hd\$s.txt") { continue }
        $o = $states[$s]
        $d = "$work\snap"
        Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Force $d | Out-Null
        Copy-Item -LiteralPath $Exe $d
        $e = "$d\$(Split-Path $Exe -Leaf)"
        $a = @('--module', $module, '--lang', 'zh') + @($o | Select-Object -SkipLast 1) + @('--hits', "`"$hd\$s.txt`"", '--snap', "`"$d\s.png`"", $o[-1])
        Start-Process -FilePath $e -ArgumentList $a -WorkingDirectory $d -Wait | Out-Null
    }
    # 2: the clicks
    $plan = & python -I "$root\tools\launcher_click_plan.py" $hd "$root\launcher\src\main.cpp"
    "${module}: $($plan.Count) clicks"
    if ($PlanOnly) { continue }
    $rd = "$Out\$module"
    New-Item -ItemType Directory -Force $rd | Out-Null
    foreach ($line in $plan) {
        $s, $id, $x, $y = $line.Split("`t")
        if (Test-Path -LiteralPath "$rd\$s-$id.txt") { continue } # done by an earlier run that was stopped: carried on
        $o = $states[$s]
        $d = "$work\click"
        Remove-Item -Recurse -Force -LiteralPath $d -ErrorAction SilentlyContinue
        New-Item -ItemType Directory -Force $d | Out-Null
        Copy-Item -LiteralPath $Exe $d
        $e = "$d\$(Split-Path $Exe -Leaf)"
        $a = @('--module', $module, '--lang', 'zh') + @($o | Select-Object -SkipLast 1) + @('--page', $o[-1])
        $p = Start-Process -FilePath $e -ArgumentList $a -WorkingDirectory $d -PassThru
        $h = [IntPtr]::Zero
        for ($i = 0; $i -lt 50 -and $h -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 100; $p.Refresh(); $h = $p.MainWindowHandle }
        $name = "$s-$id"
        if ($h -eq [IntPtr]::Zero) { Stop-Process -Id $p.Id -ErrorAction SilentlyContinue; "$name`: no window" | Set-Content "$rd\$name.txt"; continue }
        Start-Sleep -Milliseconds 500
        $r = New-Object NgbClicks.W+RECT
        [NgbClicks.W]::GetClientRect($h, [ref]$r) | Out-Null
        $sc = ($r.R - $r.L) / 1180.0
        $l = [IntPtr]((([int]([double]$y * $sc)) -shl 16) -bor (([int]([double]$x * $sc)) -band 0xFFFF))
        [NgbClicks.W]::PostMessage($h, 0x200, [IntPtr]0, $l) | Out-Null # WM_MOUSEMOVE
        [NgbClicks.W]::PostMessage($h, 0x201, [IntPtr]1, $l) | Out-Null # WM_LBUTTONDOWN
        [NgbClicks.W]::PostMessage($h, 0x202, [IntPtr]0, $l) | Out-Null # WM_LBUTTONUP
        Start-Sleep -Milliseconds 700
        $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $dc = $g.GetHdc(); [NgbClicks.W]::PrintWindow($h, $dc, 3) | Out-Null; $g.ReleaseHdc($dc); $g.Dispose()
        $bmp.Save("$rd\$name.png"); $bmp.Dispose()
        Stop-Process -Id $p.Id -ErrorAction SilentlyContinue
        Start-Sleep -Milliseconds 150
        # what it wrote
        $txt = @("click $s $id at $x,$y")
        foreach ($f in Get-ChildItem -LiteralPath $d -File | Where-Object { $_.Extension -in '.ini', '.txt' } | Sort-Object Name) {
            $txt += "== $($f.Name)"; $txt += Get-Content -LiteralPath $f.FullName
        }
        $txt | Set-Content -LiteralPath "$rd\$name.txt" -Encoding utf8
    }
}
Remove-Item -Recurse -Force -LiteralPath $work -ErrorAction SilentlyContinue
'done'
