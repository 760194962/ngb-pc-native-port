# What the launcher makes of disc images before installing anything (docs/34): each image given is read by
# --identify-image (install::identify_image: the game and its build checked inside the image, the Hurricane Packs
# installer, another Xbox image, or no Xbox image) and the line is printed beside the image's name; nothing is written.
# Compare the output with the one of the release before (the images are the player's own, never in the repository).
#   tools\launcher_images.ps1 -Bin <folder of the launcher> -Images <image>[,<image>...] [-Out <file>]
# kind: 0 not an Xbox image, 1 a game, 2 the Hurricane Packs installer, 3 another Xbox image;
# edition: install.h Edition; fault: install.h Fault (0 a good copy)
param([Parameter(Mandatory = $true)][string]$Bin, [Parameter(Mandatory = $true)][string[]]$Images, [string]$Out)
$ErrorActionPreference = 'Stop'
$launcher = Join-Path (Resolve-Path $Bin).Path 'Ninja Gaiden Black&2004 PC Launcher.exe'
$tmp = Join-Path $env:TEMP "ngb_images_$PID.txt"
$lines = foreach ($img in $Images) {
    Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
    $p = Start-Process -FilePath $launcher -ArgumentList @('--identify-image', "`"$img`"", "`"$tmp`"") -PassThru -Wait
    $r = if (Test-Path -LiteralPath $tmp) { (Get-Content -LiteralPath $tmp -Encoding UTF8 -Raw).Trim() } else { "no output (exit $($p.ExitCode))" }
    "{0}`t{1}" -f (Split-Path -Leaf $img), $r
}
Remove-Item -LiteralPath $tmp -ErrorAction SilentlyContinue
if ($Out) { $lines | Set-Content -LiteralPath $Out -Encoding UTF8 }
$lines
