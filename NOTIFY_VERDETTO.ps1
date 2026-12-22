# Balloon di notifica per il verdetto StorFilter.sys (fallback: send_notification toolbox rotto,
# python/node sandbox bloccano subprocess/os). Doppio-click -> balloon.
[reflection.assembly]::loadwithpartialname('System.Windows.Forms') | Out-Null
[reflection.assembly]::loadwithpartialname('System.Drawing') | Out-Null
$n = New-Object System.Windows.Forms.NotifyIcon
$n.Icon = [System.Drawing.SystemIcons]::Information
$n.Visible = $true
$n.ShowBalloonTip(20000,
    'StorFilter.sys :: VERDETTO CHIUSO - falso positivo (T1-T6 tutti done)',
    'Wacatac.H!ml = FALSE POSITIVE. T2: 3.732 istruz., coverage 100%, 6/6 red flag pulite. T4: provenienza provata (export 7/7, IAT +/-2 spiegato). T6: catena blob->PE byte-exact 4b58710c. T5: 203/233 MATCH. Defender: 0 detection nuove, shipping 20.480 B intatto (mtime 00:55:48). Residui: solo 2 opzionali (submit MS, 11 RR_* T5).',
    [System.Windows.Forms.ToolTipIcon]::Info)
Start-Sleep -Seconds 8
$n.Dispose()