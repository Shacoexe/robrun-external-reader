@echo off
title ROB RUN - T10 BUILD
set LOG=C:\Users\norum\robrun\tools\out_t10_msbuild.txt
echo === T10 BUILD %DATE% %TIME% ===
"C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\MSBuild\Current\Bin\MSBuild.exe" "C:\Users\norum\robrun\external_reader\external_reader.sln" /p:Configuration=Release /p:Platform=x64 /t:Rebuild /v:m > "%LOG%" 2>&1
echo === EXIT %ERRORLEVEL% %DATE% %TIME% >> "%LOG%"
echo.
echo Build terminato. Esito in %LOG%
echo (EXIT=%ERRORLEVEL%)
pause