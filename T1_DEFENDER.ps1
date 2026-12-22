# T1_DEFENDER.ps1 - Defender evidence dump (ASCII ONLY, PS 5.1 safe)
# Run: powershell -NoProfile -ExecutionPolicy Bypass -File C:\Users\norum\re_rob\T1_DEFENDER.ps1
# Output: C:\Users\norum\re_rob\defender_evidence.txt

$ErrorActionPreference = 'Continue'
$OutFile = 'C:\Users\norum\re_rob\defender_evidence.txt'
$Log = @()

function Add-Line { param([string]$s) $script:Log += $s }

Add-Line ("=== T1 DEFENDER EVIDENCE " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + " ===")
Add-Line ("Running as admin: " + ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator))
Add-Line ""

Add-Line "--- 1) Get-MpThreat (catalog) ---"
try {
    $threats = Get-MpThreat -ErrorAction Stop
    if (-not $threats) { Add-Line "(no threats in catalog)" }
    foreach ($t in $threats) {
        Add-Line ("threatID      : " + $t.ThreatID)
        Add-Line ("name          : " + $t.ThreatName)
        Add-Line ("severity      : " + $t.SeverityID)
        Add-Line ("category      : " + $t.CategoryID)
        Add-Line ("didExecute    : " + $t.DidThreatExecute)
        Add-Line ("remediation   : " + $t.RemediationTime)
        $tps = $t.ThreatResources
        if ($tps) { foreach ($tp in $tps) { Add-Line ("   resource    : " + $tp.Path) } }
        Add-Line "---"
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }
Add-Line ""

Add-Line "--- 2) Get-MpThreatDetection (top 5 most recent) ---"
try {
    $dets = Get-MpThreatDetection -ErrorAction Stop | Sort-Object InitialDetectionTime -Descending | Select-Object -First 5
    if (-not $dets) { Add-Line "(no detections)" }
    foreach ($d in $dets) {
        Add-Line ("detectedAt    : " + $d.InitialDetectionTime)
        Add-Line ("threatID      : " + $d.ThreatID)
        Add-Line ("actionSuccess : " + $d.ActionSuccess)
        Add-Line ("processName   : " + $d.ProcessName)
        $rs = $d.Resources
        if ($rs) { foreach ($r in $rs) { Add-Line ("   file        : " + $r) } }
        Add-Line "---"
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }
Add-Line ""

Add-Line "--- 3) Quarantine files ---"
$QDir = 'C:\ProgramData\Microsoft\Windows Defender\Quarantine'
$TargetSha = '4b58710c44f2e50f2a78aa9550738e9b3882b7bdee09e7899ed7089d64a3ee09'
try {
    $qfiles = Get-ChildItem -LiteralPath $QDir -Recurse -File -Force -ErrorAction Stop
    if (-not $qfiles) { Add-Line "(quarantine dir empty or no access)" }
    foreach ($qf in $qfiles) {
        Add-Line ("quarantine file : " + $qf.FullName + "  (" + $qf.Length + " bytes)")
        try {
            $bytes = [IO.File]::ReadAllBytes($qf.FullName)
            # quarantine format: textual header then original file bytes; find payload via MZ marker after offset 0x200
            $payloadOff = -1
            for ($i = 0x200; $i -lt $bytes.Length - 2; $i++) {
                if ($bytes[$i] -eq 0x4D -and $bytes[$i+1] -eq 0x5A) { $payloadOff = $i; break }
            }
            if ($payloadOff -ge 0) {
                $payload = New-Object byte[] ($bytes.Length - $payloadOff)
                [Array]::Copy($bytes, $payloadOff, $payload, 0, $payload.Length)
                $sha = (Get-FileHash -InputStream ([IO.MemoryStream]::new($payload)) -Algorithm SHA256).Hash.ToLower()
                Add-Line ("   payload at  : 0x" + ('{0:X}' -f $payloadOff) + "  size " + $payload.Length)
                Add-Line ("   payload sha : " + $sha)
                if ($sha -eq $TargetSha) { Add-Line ("   MATCH: equals StorFilter.sys shipping hash!") }
                else { Add-Line "   NO MATCH with StorFilter.sys hash" }
                # extract original path from header (first 0x200 bytes are text-ish)
                $hdr = [Text.Encoding]::ASCII.GetString($bytes[0..([Math]::Min(0x1FF, $bytes.Length-1))])
                $m = [Regex]::Match($hdr, 'File name:\s*(.+)')
                if ($m.Success) { Add-Line ("   orig name   : " + $m.Groups[1].Value.Trim()) }
                $m2 = [Regex]::Match($hdr, 'Original File Length:\s*(\d+)')
                if ($m2.Success) { Add-Line ("   orig length : " + $m2.Groups[1].Value) }
            } else {
                Add-Line "   (no MZ payload found; header dump)"
                $hdr = [Text.Encoding]::ASCII.GetString($bytes[0..([Math]::Min(0x3FF, $bytes.Length-1))]) -replace '[^\x20-\x7E\r\n]', '.'
                Add-Line $hdr
            }
        } catch { Add-Line ("   READ ERROR: " + $_.Exception.Message) }
        Add-Line "---"
    }
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }
Add-Line ""

Add-Line "--- 4) Real-time prefs ---"
try {
    $p = Get-MpPreference
    Add-Line ("ExclusionPath   : " + ($p.ExclusionPath -join '; '))
    Add-Line ("ExclusionProcess: " + ($p.ExclusionProcess -join '; '))
    Add-Line ("RealtimeDisabled: " + $p.DisableRealtimeMonitoring)
    Add-Line ("SigBeta         : " + $p.SignatureRefreshInterval)
} catch { Add-Line ("ERROR: " + $_.Exception.Message) }

$Log | Out-File -FilePath $OutFile -Encoding ascii
Write-Output ("DONE -> " + $OutFile)
Get-Content $OutFile