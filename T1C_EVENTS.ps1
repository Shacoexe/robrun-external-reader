# T1C_EVENTS.ps1 - full detection history + Defender operational events (ASCII only, PS 5.1 safe)
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File C:\Users\norum\re_rob\T1C_EVENTS.ps1
# Output: C:\Users\norum\re_rob\T1C_EVENTS.txt

$ErrorActionPreference = 'Continue'
$Out = 'C:\Users\norum\re_rob\T1C_EVENTS.txt'
$Log = @()

function Add-Line { param([string]$s) $script:Log += $s }
function Flat { param([string]$s) if ($null -eq $s) { return '' } return $s.Replace([char]13, ' ').Replace([char]10, ' ') }

Add-Line ("=== T1C DEFENDER EVENTS " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + " ===")
Add-Line ""

Add-Line "--- A) ALL MpThreatDetection records ---"
try {
    $dets = @(Get-MpThreatDetection -ErrorAction Stop)
    Add-Line ("total detections: " + $dets.Count)
    foreach ($d in ($dets | Sort-Object InitialDetectionTime)) {
        Add-Line ("detectedAt    : " + $d.InitialDetectionTime)
        Add-Line ("threatID      : " + $d.ThreatID)
        Add-Line ("actionSuccess : " + $d.ActionSuccess)
        Add-Line ("processName   : " + $d.ProcessName)
        $rs = $d.Resources
        if ($rs) { foreach ($r in $rs) { Add-Line ("   resource    : " + $r) } }
        Add-Line "---"
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }
Add-Line ""

Add-Line "--- B) Operational log (7 days), events Id 1006-1015/1116-1119/5001/5007/5008 mentioning StorFilter or Wacatac ---"
try {
    $start = (Get-Date).AddDays(-7)
    $ids = @(1006,1008,1009,1010,1011,1012,1013,1015,1116,1117,1118,1119,5001,5007,5008)
    $evs = @(Get-WinEvent -FilterHashtable @{LogName='Microsoft-Windows-Windows Defender/Operational'; StartTime=$start; Id=$ids} -ErrorAction Stop)
    Add-Line ("candidate events total: " + $evs.Count)
    $hits = @($evs | Where-Object { $m = Flat $_.Message; ($m -like '*StorFilter*') -or ($m -like '*Wacatac*') })
    Add-Line ("StorFilter/Wacatac hits: " + $hits.Count)
    foreach ($e in ($hits | Sort-Object TimeCreated)) {
        $m = Flat $e.Message
        if ($m.Length -gt 600) { $m = $m.Substring(0, 600) + '...[trunc]' }
        Add-Line ("[" + $e.TimeCreated.ToString('yyyy-MM-dd HH:mm:ss') + "] Id=" + $e.Id + "  " + $m)
        Add-Line "---"
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }
Add-Line ""

Add-Line "--- C) Operational log (7 days), ALL candidate events summary (Id + time + first 160 chars) ---"
try {
    $start = (Get-Date).AddDays(-7)
    $ids = @(1006,1008,1009,1010,1011,1012,1013,1015,1116,1117,1118,1119,5001,5007,5008)
    $evs = @(Get-WinEvent -FilterHashtable @{LogName='Microsoft-Windows-Windows Defender/Operational'; StartTime=$start; Id=$ids} -ErrorAction Stop)
    foreach ($e in ($evs | Sort-Object TimeCreated)) {
        $m = Flat $e.Message
        if ($m.Length -gt 160) { $m = $m.Substring(0, 160) }
        Add-Line ("[" + $e.TimeCreated.ToString('yyyy-MM-dd HH:mm:ss') + "] Id=" + $e.Id + "  " + $m)
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }

$Log | Out-File -FilePath $Out -Encoding ascii
Write-Output ("DONE -> " + $Out + "  lines=" + $Log.Count)