# smi_probe.ps1 - layout discovery NtQuerySystemInformation(12) SystemModuleInformationEx
# P/Invoke diretto, hexdump header + localizzazione empirica di nome modulo (UTF-16) e PID.
# ASCII puro: PS 5.1 legge .ps1 senza BOM come ANSI.
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public class NtSys {
    [DllImport("ntdll.dll")]
    public static extern int NtQuerySystemInformation(int cls, IntPtr buf, int len, out int ret);
}
"@

function Get-SmiBuffer([int]$cls) {
    [int]$ret = 0
    $st = [NtSys]::NtQuerySystemInformation($cls, [IntPtr]::Zero, 0, [ref]$ret)
    if ($ret -le 0) { $ret = 4MB }
    $size = [Math]::Max($ret + 0x10000, 1MB)
    $cap = [Math]::Max([int64]$size * 4, 16MB)
    for ($attempt = 0; $attempt -lt 8; $attempt++) {
        $buf = [Runtime.InteropServices.Marshal]::AllocHGlobal($size)
        try {
            [int]$ret2 = 0
            $st = [NtSys]::NtQuerySystemInformation($cls, $buf, $size, [ref]$ret2)
            if ($st -eq 0) {
                $use = [Math]::Min($size, $ret2)
                $bytes = New-Object byte[] $use
                [Runtime.InteropServices.Marshal]::Copy($buf, $bytes, 0, $use)
                return [pscustomobject]@{ Status = $st; Ret = $ret2; Bytes = $bytes }
            }
            if ($st -ne 0xC0000004) {
                return [pscustomobject]@{ Status = $st; Ret = $ret2; Bytes = $null }
            }
            Write-Output ("  [retry {0}] mismatch size=0x{1:x} ret2=0x{2:x}" -f $attempt, $size, $ret2)
            $next = [Math]::Max([int64]$ret2 + 0x10000, [int64]$size * 2)
            $size = [int][Math]::Min($next, [int64]$cap)
        } finally {
            [Runtime.InteropServices.Marshal]::FreeHGlobal($buf)
        }
    }
    return [pscustomobject]@{ Status = $st; Ret = $ret; Bytes = $null }
}

function Hex([byte[]]$b, [int]$off, [int]$len) {
    $end = [Math]::Min($off + $len, $b.Length) - 1
    if ($off -gt $end) { return '' }
    ($b[$off..$end] | ForEach-Object { $_.ToString('x2') }) -join ' '
}

function U32([byte[]]$b, [int]$off) {
    if ($off + 4 -gt $b.Length) { return [uint32]0xFFFFFFFF }
    return [BitConverter]::ToUInt32($b, $off)
}

# ---- processo target ----
$game = Get-Process | Where-Object { $_.ProcessName -match 'ROB' } | Select-Object -First 1
if ($game) {
    Write-Output ("[target] {0} PID={1}" -f $game.ProcessName, $game.Id)
} else {
    $game = $null
    Write-Output '[target] ROB RUN process not found - using name/base offsets only'
}
$targetPid = if ($game) { $game.Id } else { $PID }

# ================= CLASS 11 (reference) =================
Write-Output ''
Write-Output '================ CLASS 11 (reference) ================'
$r11 = Get-SmiBuffer 11
Write-Output ("class11: status=0x{0:X8} retLen={1} bytes={2}" -f $r11.Status, $r11.Ret, $(if($r11.Bytes){$r11.Bytes.Length}else{0}))
if ($r11.Bytes) {
    $c11 = U32 $r11.Bytes 0
    Write-Output ("class11 Count@0x0 = {0}" -f $c11)
    Write-Output ("class11 hex[0x00..0x3F]: " + (Hex $r11.Bytes 0 0x40))
}

# ================= CLASS 12 =================
Write-Output ''
Write-Output '================ CLASS 12 (SystemModuleInformationEx) ================'
$r12 = Get-SmiBuffer 12
Write-Output ("class12: status=0x{0:X8} retLen={1} bytes={2}" -f $r12.Status, $r12.Ret, $(if($r12.Bytes){$r12.Bytes.Length}else{0}))
if (-not $r12.Bytes) { Write-Output 'class12: no buffer'; exit }
$b = $r12.Bytes

Write-Output ''
Write-Output '--- header hex dump (first 0x80 bytes) ---'
for ($off = 0; $off -lt 0x80; $off += 16) {
    $line = Hex $b $off 16
    $u32s = @( (U32 $b $off), (U32 $b ($off+4)), (U32 $b ($off+8)), (U32 $b ($off+12)) )
    Write-Output ("{0:x4}: {1}  | {2}" -f $off, $line, (($u32s | ForEach-Object { '{0} (0x{0:X})' -f $_ }) -join ' '))
}

Write-Output ''
Write-Output '--- u32 candidates in first 0x40 bytes ---'
for ($off = 0; $off -le 0x3C; $off += 4) {
    $v = U32 $b $off
    Write-Output ("  [+0x{0:X2}] = {1} (0x{1:X})" -f $off, $v)
}

# ---- UTF-16 GameAssembly.dll locations ----
Write-Output ''
Write-Output '--- UTF-16 search: GameAssembly.dll ---'
$s = [Text.Encoding]::Unicode.GetString($b)
$needle = 'GameAssembly.dll'
$idx = 0
$found = @()
while (($idx = $s.IndexOf($needle, $idx, [StringComparison]::OrdinalIgnoreCase)) -ge 0) {
    $byteOff = $idx * 2
    $found += $byteOff
    Write-Output ("  hit @ byte 0x{0} (0x{0:X})" -f $byteOff)
    $pre = [Math]::Max(0, $byteOff - 0x38)
    Write-Output ("    pre hex[0x{0:x4}..]: {1}" -f $pre, (Hex $b $pre ($byteOff - $pre)))
    for ($o = $pre; $o + 4 -le $byteOff; $o += 4) {
        $v = U32 $b $o
        $tag = ''
        if ($game -and $v -eq $game.Id) { $tag = '  <== PID TARGET' }
        if ($v -ge 0x10000 -and $v -lt 0x80000000 -and ($v -band 0xFFFF) -eq 0 -and $v -gt 0x1000000) { $tag += '  <== base? (64K-aligned)' }
        Write-Output ("      [{0,4}] u32 = {1,-12} 0x{1:X}{2}" -f ($o - $byteOff), $v, $tag)
    }
    $idx += $needle.Length
}
if ($found.Count -eq 0) { Write-Output '  NO GameAssembly.dll hit (game in menu?)' }

# ---- stride: .dll occurrences and deltas ----
Write-Output ''
Write-Output '--- stride: first 20 .dll UTF-16 occurrences with deltas ---'
$prev = -1
$cnt = 0
$midx = 0
while (($midx = $s.IndexOf('.dll', $midx, [StringComparison]::OrdinalIgnoreCase)) -ge 0) {
    $bo = $midx * 2
    if ($prev -ge 0) {
        Write-Output ("  0x{0:x8} delta=0x{1:x}" -f $bo, ($bo - $prev))
    } else {
        Write-Output ("  0x{0:x8}" -f $bo)
    }
    $prev = $bo
    $midx += 4
    $cnt++
    if ($cnt -ge 20) { break }
}

# ---- target PID as u32 LE (4-byte aligned) ----
Write-Output ''
Write-Output ("--- target PID {0} (0x{0:X}) as u32 LE, max 20 hits ---" -f $targetPid)
$pat = [BitConverter]::GetBytes([uint32]$targetPid)
$hits = 0
for ($o = 0; $o -lt $b.Length - 4 -and $hits -lt 20; $o += 4) {
    if ($b[$o] -eq $pat[0] -and $b[$o+1] -eq $pat[1] -and $b[$o+2] -eq $pat[2] -and $b[$o+3] -eq $pat[3]) {
        Write-Output ("  hit @ 0x{0:x8}  pre-0x30: {1}" -f $o, (Hex $b ([Math]::Max(0,$o-0x30)) 0x30))
        $hits++
    }
}
if ($hits -eq 0) { Write-Output '  no aligned hit' }

Write-Output ''
Write-Output '--- end probe ---'