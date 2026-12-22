@echo off
setlocal
title ROB RUN - T12 SIGN
set REPO=C:\Users\norum\robrun
set OUT=%REPO%\robrun_driver\x64\Release\robrun_driver.sys
set LOG=%REPO%\tools\out_t12_sign.txt
echo === T12 SIGN %DATE% %TIME% === > "%LOG%"

rem cert self-signed in CurrentUser\My (code signing EKU) + thumbprint su file
"C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -Command "$c = New-SelfSignedCertificate -Type Custom -Subject 'CN=ROBRUN Test Sign' -KeyUsage DigitalSignature -FriendlyName 'ROBRUN Test' -CertStoreLocation 'Cert:\CurrentUser\My' -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3'); if ($c -is [array]) { $c = $c[0] }; Write-Output $c.Thumbprint" > "%REPO%\tools\t12_cert_thumb.txt" 2>> "%LOG%"
set /p THUMB=<"%REPO%\tools\t12_cert_thumb.txt"
echo THUMB=%THUMB% >> "%LOG%"

"C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe" sign /fd SHA256 /sha1 %THUMB% /v "%OUT%" >> "%LOG%" 2>&1
echo === SIGN EXIT %ERRORLEVEL% %DATE% %TIME% >> "%LOG%"
