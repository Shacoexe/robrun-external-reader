# smi_probe2.ps1 - class 11 full parse + class 12 entry dump (ASCII only, PS 5.1)
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public class NtSys2 {
    [DllImport("ntdll.dll")]
    public static extern int NtQuerySystemInformation(int cls, IntPtr buf, int len, out int ret);
}
"@

function Get-Smi([int]$cls) {
    [int]$ret = 0
    $st = [NtSys2]::NtQuerySystemInformation($cls, [IntPtr]::Zero, 0, [ref]$ret)
    if ($ret -le 0) { $ret = 4MB }
    $size = [Math]::Max($ret + 0x10000, 1MB)
    for ($a = 0; $a -lt 8; $a++) {
        $buf = [Runtime.InteropServices.Marshal]::AllocHGlobal($size)
        try {
            [int]$ret2 = 0
            $st = [NtSys2]::NtQuerySystemInformation($cls, $buf, $size, [ref]$ret2)
            if ($st -eq 0) {
                $use = [Math]::Min($size, $ret2)
                $bytes = New-Object byte[] $use
                [Runtime.InteropServices.Marshal]::Copy($buf, $bytes, 0, $use)
                return [pscustomobject]@{ Status = $st; Ret = $ret2; Bytes = $bytes }
            }
            if ($st -ne 0xC0000004) { return [pscustomobject]@{ Status = $st; Ret = $ret2; Bytes = $null } }
            $size = [int][Math]::Min([Math]::Max([int64]$ret2 + 0x10000, [int64]$size * 2), 32MB)
        } finally {
            [Runtime.InteropServices.Marshal]::FreeHGlobal($buf)
        }
    }
    return [pscustomobject]@{ Status = $st; Ret = $ret; Bytes = $null }
}

function U32([byte[]]$b, [int]$off) { if ($off + 4 -gt $b.Length) { return [uint32]0 } ; return [BitConverter]::ToUInt32($b, $off) }
function U64([byte[]]$b, [int]$off) { if ($off + 8 -gt $b.Length) { return [uint64]0 } ; return [BitConverter]::ToUInt64($b, $off) }
function Hex([byte[]]$b, [int]$off, [int]$len) {
    $end = [Math]::Min($off + $len, $b.Length) - 1
    if ($off -gt $end -or $off -lt 0) { return '' }
    ($b[$off..$end] | ForEach-Object { $_.ToString('x2') }) -join ' '
}
function AsciiAt([byte[]]$b, [int]$off, [int]$max) {
    $sb = New-Object Text.StringBuilder
    for ($i = $off; $i -lt $off + $max -and $i -lt $b.Length; $i++) {
        $c = $b[$i]
        if ($c -ge 0x20 -and $c -lt 0x7F) { [void]$sb.Append([char]$c) } else { break }
    }
    return $sb.ToString()
}

function Find-Ascii([byte[]]$b, [string]$needle) {
    $nb = [Text.Encoding]::ASCII.GetBytes($needle)
    $res = @()
    for ($i = 0; $i -le $b.Length - $nb.Length; $i++) {
        $ok = $true
        for ($j = 0; $j -lt $nb.Length; $j++) { if ($b[$i+$j] -ne $nb[$j]) { $ok = $false; break } }
        if ($ok) { $res += $i; if ($res.Count -ge 40) { break } }
    }
    return $res
}

$game = Get-Process | Where-Object { $_.ProcessName -match 'ROB' } | Select-Object -First 1
$targetPid = if ($game) { $game.Id } else { $PID }
Write-Output ("[target] PID={0}" -f $targetPid)

# ================= CLASS 11 =================
Write-Output ''
Write-Output '================ CLASS 11 ================'
$r = Get-Smi 11
$b = $r.Bytes
Write-Output ("class11: status=0x{0:X8} retLen={1} bytes={2}" -f $r.Status, $r.Ret, $b.Length)
$count = U32 $b 0
Write-Output ("u32@0x00 = {0}   (candidate count)" -f $count)

Write-Output '--- first 0x120 bytes ---'
for ($off = 0; $off -lt 0x120; $off += 16) {
    Write-Output ("{0:x4}: {1}" -f $off, (Hex $b $off 16))
}

Write-Output ''
Write-Output '--- ANSI hits "\SystemRoot" (first 10) with context ---'
$hits = Find-Ascii $b '\SystemRoot'
foreach ($h in ($hits | Select-Object -First 10)) {
    Write-Output ("  @ 0x{0:x6}: {1}" -f $h, (AsciiAt $b $h 80))
}
Write-Output '--- ANSI hits ".dll" count + first 15 with 0x20 preceding bytes ---'
$dh = Find-Ascii $b '.dll'
Write-Output ("  total (capped 40): {0}" -f $dh.Count)
foreach ($h in ($dh | Select-Object -First 15)) {
    $pre = [Math]::Max(0, $h - 0x28)
    Write-Output ("  @ 0x{0:x6}: ...{1} | {2}" -f $h, (AsciiAt $b $pre 0x28), (AsciiAt $b $h 40))
}

# stride detection from .dll hits
if ($dh.Count -ge 2) {
    Write-Output '--- deltas between .dll hits (first 15) ---'
    for ($i = 1; $i -lt [Math]::Min(15, $dh.Count); $i++) {
        Write-Output ("  0x{0:x6} - 0x{1:x6} = 0x{2:x} ({3})" -f $dh[$i], $dh[$i-1], ($dh[$i] - $dh[$i-1]), ($dh[$i] - $dh[$i-1]))
    }
}

# GameAssembly in class 11?
$ga = Find-Ascii $b 'GameAssembly'
Write-Output '--- ANSI "GameAssembly" in class 11 ---'
if ($ga.Count -eq 0) { Write-Output '  none' }
foreach ($h in $ga) {
    Write-Output ("  @ 0x{0:x6}: {1}" -f $h, (AsciiAt $b $h 80))
    $pre = [Math]::Max(0, $h - 0x30)
    Write-Output ("    pre-0x30 hex: {0}" -f (Hex $b $pre 0x30))
}

# candidate parse: count@0, entries start 0x8? stride S from deltas. Try S=0x108 (RTL_PROCESS_MODULE_INFORMATION x64)
foreach ($S in @(0x108, 0x30, 0x120)) {
    Write-Output ''
    Write-Output ("--- candidate stride 0x{0:X}: entries@0x08, name inline @entry+0x28 ---" -f $S)
    $n = [Math]::Min($count, 6)
    for ($i = 0; $i -lt $n; $i++) {
        $e = 8 + $i * $S
        $name = AsciiAt $b ($e + 0x28) 60
        $ib = U64 $b ($e + 0x10)
        $isz = U32 $b ($e + 0x18)
        Write-Output ("  [{0}] e@0x{1:x} base=0x{2:x16} size=0x{3:x} name={4}" -f $i, $e, $ib, $isz, $name)
    }
}

# ================= CLASS 12 =================
Write-Output ''
Write-Output '================ CLASS 12 ================'
$r2 = Get-Smi 12
$b2 = $r2.Bytes
Write-Output ("class12: status=0x{0:X8} retLen={1} bytes={2}" -f $r2.Status, $r2.Ret, $b2.Length)
if ($b2) {
    $c12 = U32 $b2 0
    Write-Output ("u32@0x00 = {0}   u64@0x00 = {1}" -f $c12, (U64 $b2 0))
    $n12 = ($b2.Length - 8) / 48
    Write-Output ("(len-8)/48 = {0}" -f $n12)
    Write-Output '--- first 12 entries, stride 0x30 @ +0x08 ---'
    for ($i = 0; $i -lt 12; $i++) {
        $e = 8 + $i * 0x30
        $p0 = U64 $b2 $e
        $p1 = U32 $b2 ($e + 8)
        $p2 = U32 $b2 ($e + 0xC)
        $p3 = U32 $b2 ($e + 0x10)
        $p4 = U64 $b2 ($e + 0x18)
        $p5 = U32 $b2 ($e + 0x20)
        $p6 = U32 $b2 ($e + 0x24)
        $p7 = U64 $b2 ($e + 0x28)
        Write-Output ("  [{0:00}] +0x00=0x{1:x16} +0x08={2,-6} +0x0C={3,-6} +0x10={4,-6} +0x18=0x{5:x16} +0x20={6,-6} +0x24={7,-6} +0x28=0x{8:x16}" -f $i, $p0, $p1, $p2, $p3, $p4, $p5, $p6, $p7)
    }
    Write-Output '--- ANSI strings probe in class 12 ---'
    foreach ($nd in @('GameAssembly', 'ntoskrnl', '.dll', '.sys', '\Registry', '\SystemRoot', '\Device')) {
        $fh = Find-Ascii $b2 $nd
        Write-Output ("  {0,-14} hits={1}{2}" -f $nd, $fh.Count, $(if ($fh.Count -gt 0) { ' first=0x' + ('{0:x6}' -f $fh[0]) } else { '' }))
    }
    # u64 in plausible user-mode range (module bases)
    $ub = 0
    for ($i = 0; $i -lt [Math]::Floor(($b2.Length - 8) / 8); $i++) {
        $v = U64 $b2 ($i * 8)
        if ($v -ge 0x10000 -and $v -lt 0x7FFFFFFFFFFF -and ($v -band 0xFFFF) -eq 0) { $ub++ }
    }
    Write-Output ("  u64 64K-aligned plausible user VAs: {0}" -f $ub)
}
Write-Output ''
Write-Output '--- end probe2 ---'