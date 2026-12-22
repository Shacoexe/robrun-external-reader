$out = @()
$out += "=== Get-MpThreatDetection (last 10) ==="
Get-MpThreatDetection -ErrorAction SilentlyContinue |
  Sort-Object InitialDetectionTime -Descending |
  Select-Object -First 10 |
  ForEach-Object {
    $out += "[$($_.InitialDetectionTime)] threat=$($_.ThreatID) action=$($_.ActionSuccess) proc=$($_.ProcessName)"
    foreach ($r in $_.Resources) { $out += "   RES: $r" }
  }
$out += "=== Get-MpThreat (catalog) ==="
Get-MpThreat -ErrorAction SilentlyContinue |
  Select-Object -First 10 |
  ForEach-Object {
    $out += "threat=$($_.ThreatID) name=$($_.ThreatName) sev=$($_.SeverityID) cat=$($_.CategoryID) exec=$($_.DidThreatExecute)"
  }
$out += "=== Quarantine files on disk ==="
$q = 'C:\ProgramData\Microsoft\Windows Defender\Quarantine'
if (Test-Path $q) {
  Get-ChildItem $q -Recurse -File -Force -ErrorAction SilentlyContinue |
    ForEach-Object { $out += "$($_.FullName)  $($_.Length) B  $($_.LastWriteTime)" }
} else { $out += "no quarantine dir / no access" }
$out += "=== Defender prefs (exclusions/threats) ==="
$p = Get-MpPreference -ErrorAction SilentlyContinue
$out += "ExclusionPath: $($p.ExclusionPath -join '; ')"
$out += "ExclusionProcess: $($p.ExclusionProcess -join '; ')"
$out += "RealTime: $($p.DisableRealtimeMonitoring)"
$out | Out-File C:\Users\norum\re_rob\defcheck_out.txt -Encoding utf8
Write-Output "DONE"