@echo off
title ROB RUN - T12 WDK INSTALL
set "WINGET=C:\Users\norum\AppData\Local\Microsoft\WindowsApps\winget.exe"
set LOG=C:\Users\norum\robrun\tools\out_t12_wdk.txt
echo === T12 WDK INSTALL %DATE% %TIME% === > "%LOG%"
echo WINGET=%WINGET% >> "%LOG%"
echo --- winget search --- >> "%LOG%"
"%WINGET%" search "Windows Driver Kit" --accept-source-agreements >> "%LOG%" 2>&1
echo. >> "%LOG%"
echo --- winget install --- >> "%LOG%"
"%WINGET%" install -e --id Microsoft.WindowsWDK.10.0.26100 --accept-package-agreements --accept-source-agreements --silent >> "%LOG%" 2>&1
echo === EXIT %ERRORLEVEL% %DATE% %TIME% >> "%LOG%"