$ua = 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/130.0.0.0 Safari/537.36'
$hdrs = @{ 'Accept' = 'text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8'
           'Accept-Language' = 'en-US,en;q=0.9'
           'Referer' = 'https://www.unknowncheats.me/forum/' }
$urls = @{
  1 = 'https://www.unknowncheats.me/forum/rob-run/788172-rob-run-extarnl.html'
  2 = 'https://www.unknowncheats.me/forum/rob-run/788155-rob-run-spoofer-vesper-rework-nyxoria-hwid-rotation-deep-trace-cleaner.html'
  3 = 'https://www.unknowncheats.me/forum/rob-run/788206-eac-breakdown-12-18-2026-update.html'
}
foreach ($k in $urls.Keys) {
  try {
    Invoke-WebRequest -Uri $urls[$k] -UserAgent $ua -Headers $hdrs -WebSession (New-Object Microsoft.PowerShell.Commands.WebRequestSession) -OutFile "C:\Users\norum\re_rob\thread$k.html" -ErrorAction Stop
    Write-Output "thread$k OK"
  } catch {
    Write-Output "thread$k FAIL: $($_.Exception.Message)"
  }
}
Get-ChildItem C:\Users\norum\re_rob