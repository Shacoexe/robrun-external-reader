Set-Location 'C:\Users\norum\re_rob'
# NO redirect: defcheck.ps1 scrive internamente defcheck_out.txt (riga 27, utf8)
& .\defcheck.ps1
$f = '.\extract\vesper\spuf\build\StorFilter.sys'
$sha = (Get-FileHash $f -Algorithm SHA256).Hash
$len = (Get-Item $f).Length
$mtime = (Get-Item $f).LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss')
"SHA256: $sha"
"SIZE:   $len"
"MTIME:  $mtime"