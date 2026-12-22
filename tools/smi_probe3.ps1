# smi_probe3.ps1 - class 12 PID-filtered entry dump + class 11 tail (ASCII only, PS 5.1)
$ErrorActionPreference = 'Stop'

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
public class NtSys3 {
    [DllImport("ntdll.dll")]
    public static extern int NtQuerySystemInformation(int cls, IntPtr buf, int len, out int ret);
    [DllImport("kernel32.dll")]
    public static extern int VirtualQueryEx(IntPtr h, IntPtr addr, out MEMORY_BASIC_INFORMATION mbi, int len);
}
public struct MEMORY_BASIC_INFORMATION {
    public IntPtr BaseAddress;
    public IntPtr AllocationBase;
    public uint AllocationProtect;
    public IntPtr RegionSize;
    public uint State;
    public uint Protect;
    public uint Type;
}
"@

function Get-Smi([int]$cls) {
    [int]$ret = 0
    $st = [NtSys3]::NtQuerySystemInformation($cls, [IntPtr]::Zero, 0, [ref]$ret)
    if ($ret -le 0) { $ret = 4MB }
    $size = [Math]::Max($ret + 0x10000, 1MB)
    for ($a = 0; $a -lt 8; $a++) {
        $buf = [Runtime.InteropServices.Marshal]::AllocHGlobal($size)
        try {
            [int]$ret2 = 0
            $st = [NtSys3]::NtQuerySystemInformation($cls, $buf, $size, [ref]$ret2)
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
        if ($ok) { $res += $i; if ($res.Count -ge 10) { break } }
    }
    return $res
}

$game = Get-Process | Where-Object { $_.ProcessName -match 'ROB' } | Select-Object -First 1
$targetPid = if ($game) { $game.Id } else { $PID }
$gamePid = if ($game) { $game.Id } else { 0 }
Write-Output ("[target] gamePid={0} probePid={1}" -f $targetPid, $PID)

# ================= CLASS 12: PID-filtered =================
Write-Output ''
Write-Output '================ CLASS 12: PID filter ================'
$r2 = Get-Smi 12
$b2 = $r2.Bytes
if (-not $b2) { Write-Output 'no buffer'; exit }
$count = [int](U64 $b2 0)
Write-Output ("count={0} entries stride=0x30" -f $count)

# candidate pid offsets: scan entries, collect u32 at +0x08/+0x0C/+0x14/+0x1C/+0x20/+0x24,
# count how many match target pid at each offset
foreach ($off in @(0x08, 0x0C, 0x14, 0x18, 0x1C, 0x20, 0x24)) {
    $m = 0
    for ($i = 0; $i -lt $count; $i++) {
        if ((U32 $b2 (8 + $i * 0x30 + $off)) -eq $targetPid) { $m++ }
    }
    Write-Output ("  offset +0x{0:x2}: entries with pid match = {1}" -f $off, $m)
}

# assume pid @ +0x1C (validated above); dump all entries of game pid
Write-Output ''
Write-Output ("--- all entries pid={0} (u32@+0x1C), fields ---" -f $targetPid)
$mine = @()
for ($i = 0; $i -lt $count; $i++) {
    $e = 8 + $i * 0x30
    if ((U32 $b2 ($e + 0x1C)) -eq $targetPid) {
        $o = [pscustomobject]@{
            Idx = $i
            F00 = U64 $b2 ($e + 0x00)
            F08 = U32 $b2 ($e + 0x08)
            F0C = U32 $b2 ($e + 0x0C)
            F10 = U32 $b2 ($e + 0x10)
            F14 = U32 $b2 ($e + 0x14)
            F18 = U32 $b2 ($e + 0x18)
            F20 = U32 $b2 ($e + 0x20)
            F24 = U32 $b2 ($e + 0x24)
            F28 = U64 $b2 ($e + 0x28)
        }
        $mine += $o
    }
}
Write-Output ("  total entries for pid: {0}" -f $mine.Count)
foreach ($o in $mine) {
    Write-Output ("  [{0:00}] +00=0x{1:x12} +08={2,-8} +0C={3,-10} +10={4,-10} +14={5,-10} +18={6,-10} +20={7,-12} +24={8,-12} +28=0x{9:x16}" -f `
        $o.Idx, $o.F00, $o.F08, $o.F0C, $o.F10, $o.F14, $o.F18, $o.F20, $o.F24, $o.F28)
}

# biggest candidates by plausible size fields: sort by F20 desc, F24 desc, F10+F14 combos
Write-Output ''
Write-Output '--- top-10 by +0x20 (desc) ---'
foreach ($o in ($mine | Sort-Object F20 -Descending | Select-Object -First 10)) {
    Write-Output ("  [{0:00}] +20={1,-12} +24={2,-12} +10={3,-10} +14={4,-10} +28=0x{5:x16}" -f $o.Idx, $o.F20, $o.F24, $o.F10, $o.F14, $o.F28)
}

# u64 plausible bases among game entries: try +0x28 and (+0x10..+0x17 as u64)
Write-Output ''
Write-Output '--- game entries: u64@+0x28 in user range (64K aligned) ---'
foreach ($o in $mine) {
    if ($o.F28 -ge 0x10000 -and $o.F28 -lt 0x7FFFFFFFFFFF -and ($o.F28 -band 0xFFFF) -eq 0) {
        Write-Output ("  [{0:00}] F28=0x{1:x16} F20={2} F24={3}" -f $o.Idx, $o.F28, $o.F20, $o.F24)
    }
}
# u64 assembled from F10/F14 (low/high)
Write-Output '--- game entries: u64 = F14:F10 (user range) ---'
foreach ($o in $mine) {
    $v = ([uint64]$o.F14 -shl 32) -bor $o.F10
    if ($v -ge 0x10000 -and $v -lt 0x7FFFFFFFFFFF -and ($v -band 0xFFFF) -eq 0) {
        Write-Output ("  [{0:00}] base?=0x{1:x16} F20={2} F24={3}" -f $o.Idx, $v, $o.F20, $o.F24)
    }
}

# VirtualQueryEx cross-check on top candidates via game handle
Write-Output ''
Write-Output '--- VirtualQueryEx cross-check on F28 user-range candidates (max 10) ---'
$gh = [Runtime.InteropServices.Marshal]::SafeHandle
$proc = Get-Process -Id $targetPid -ErrorAction SilentlyContinue
$ok = $false
$hnd = [IntPtr]::Zero
if ($proc) {
    Add-Type -MemberDefinition @'
[DllImport("kernel32.dll")] public static extern IntPtr OpenProcess(uint acc, bool inherit, int pid);
[DllImport("kernel32.dll")] public static extern bool CloseHandle(IntPtr h);
'@ -Name K32 -Namespace N32
    $hnd = [N32.K32]::OpenProcess(0x1000 -bor 0x0410, $false, $targetPid) # QUERY_LIMITED|VM_READ
    if ($hnd -ne [IntPtr]::Zero) { $ok = $true }
}
if ($ok) {
    $cands = $mine | Where-Object { $_.F28 -ge 0x10000 -and $_.F28 -lt 0x7FFFFFFFFFFF -and ($_.F28 -band 0xFFFF) -eq 0 } | Select-Object -First 10
    foreach ($o in $cands) {
        [MEMORY_BASIC_INFORMATION]$mbi = New-Object MEMORY_BASIC_INFORMATION
        $rq = [NtSys3]::VirtualQueryEx($hnd, [IntPtr][long]$o.F28, [ref]$mbi, [Runtime.InteropServices.Marshal]::SizeOf($mbi))
        if ($rq -gt 0) {
            Write-Output ("  [{0:00}] 0x{1:x16}: state={2} prot=0x{3:x} regionSize=0x{4:x} allocBase=0x{5:x}" -f $o.Idx, $o.F28, $mbi.State, $mbi.Protect, [uint64]$mbi.RegionSize, [uint64][long]$mbi.AllocationBase)
        } else {
            Write-Output ("  [{0:00}] 0x{1:x16}: VQ-FAIL" -f $o.Idx, $o.F28)
        }
    }
    [void][N32.K32]::CloseHandle($hnd)
} else {
    Write-Output '  no game handle'
}

# ================= CLASS 11: tail + searches =================
Write-Output ''
Write-Output '================ CLASS 11: tail + searches ================'
$r = Get-Smi 11
$b = $r.Bytes
$c11 = U32 $b 0
Write-Output ("class11 count={0}" -f $c11)
foreach ($nd in @('GameAssembly', 'SteamLibrary', 'Rob', 'unity', 'ntdll')) {
    $fh = Find-Ascii $b $nd
    Write-Output ("  '{0}': {1} hit(s){2}" -f $nd, $fh.Count, $(if ($fh.Count -gt 0) { ' first=0x' + ('{0:x6}' -f $fh[0]) } else { '' }))
}
Write-Output '--- last 8 entries (stride 0x128, name@e+0x28, base@e+0x10) ---'
for ($k = 8; $k -ge 1; $k--) {
    $i = $c11 - $k
    if ($i -lt 0) { continue }
    $e = 8 + $i * 0x128
    $nm = AsciiAt $b ($e + 0x28) 70
    $ib = U64 $b ($e + 0x10)
    $isz = U32 $b ($e + 0x18)
    Write-Output ("  [{0:00}] base=0x{1:x16} size=0x{2:x8} name={3}" -f $i, $ib, $isz, $nm)
}
Write-Output ''
Write-Output '--- end probe3 ---'