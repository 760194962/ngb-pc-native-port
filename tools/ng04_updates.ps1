# Which of the given hard disks hold a Ninja Gaiden (2004) title update that a disc program takes, by the loader's rule
# (loader/src/title_update.h): TDATA\<the disc's title>\$u\default.xbe of the disc's region (the certificates' game
# regions, +0xA0, meet) and newer (versions, +0xAC). The US update 1.06.04 for the US disc 1.02.04, the European 1.14.05
# for the European disc 1.10.05; none for the Japanese demo (title 54438003). Dot-sourced by tools\ngb_checks.ps1 and
# tools\exit_menu_check.ps1.
# Whether an XBE's bytes are Ninja Gaiden (2004)'s (its discs 54430003, the Japanese shop demo 54438003), not Black's
function Test-Ng04Xbe([byte[]]$b) {
    $cert = [BitConverter]::ToUInt32($b, 0x118) - [BitConverter]::ToUInt32($b, 0x104)
    [BitConverter]::ToUInt32($b, [int]$cert + 8) -in @(0x54430003, 0x54438003)
}
function Get-Ng04UpdateHdds([byte[]]$disc, [string[]]$hdds) {
    $cert = [BitConverter]::ToUInt32($disc, 0x118) - [BitConverter]::ToUInt32($disc, 0x104)
    $title = '{0:x8}' -f [BitConverter]::ToUInt32($disc, [int]$cert + 8)
    foreach ($h in $hdds) {
        $u = Join-Path $h "Partition1\TDATA\$title\`$u\default.xbe"
        if (-not (Test-Path -LiteralPath $u)) { continue }
        $b = [IO.File]::ReadAllBytes($u)
        $c = [BitConverter]::ToUInt32($b, 0x118) - [BitConverter]::ToUInt32($b, 0x104)
        if (([BitConverter]::ToUInt32($b, [int]$c + 0xA0) -band [BitConverter]::ToUInt32($disc, [int]$cert + 0xA0)) -and
            [BitConverter]::ToUInt32($b, [int]$c + 0xAC) -gt [BitConverter]::ToUInt32($disc, [int]$cert + 0xAC)) { $h }
    }
}
