@echo off
title ROB RUN - Qwen Code Launcher v3
cd /d C:\Users\norum\robrun
set LOG=C:\Users\norum\robrun\qwen_launch.log
set NODE_EXE=C:\Program Files\nodejs\node.exe
set QWEN_JS=C:\Users\norum\AppData\Roaming\npm\node_modules\@qwen-code\qwen-code\cli-entry.js
set PATH=C:\Program Files\nodejs;%APPDATA%\npm;%PATH%

echo ============================================
echo   ROB RUN PROJECT - Qwen Code Launcher v3
echo ============================================
echo.
echo === RUN %DATE% %TIME%>> "%LOG%"

if not exist "%NODE_EXE%" goto no_node
if not exist "%QWEN_JS%" goto no_qwen

echo [1/3] Node + Qwen Code presenti.
echo [*] Controllo server LM Studio, porta 1234...
powershell -NoProfile -Command "$c = New-Object Net.Sockets.TcpClient; try { $c.Connect('localhost',1234); if ($c.Connected) { exit 0 } else { exit 1 } } catch { exit 1 }" >nul 2>&1
if errorlevel 1 goto start_lms
echo [2/3] Server LM Studio gia' attivo.
goto launch

:start_lms
echo [2/3] Server spento - avvio lms...
where lms >nul 2>&1
if errorlevel 1 goto no_lms
lms server start --port 1234
timeout /t 3 /nobreak >nul
goto launch

:no_lms
echo [!!] CLI 'lms' non nel PATH - apri LM Studio, Developer, Start Server 1234.
pause
exit /b 1

:no_node
echo [!!] node.exe NON esiste in: %NODE_EXE%
pause
exit /b 1

:no_qwen
echo [!!] cli-entry.js NON esiste in: %QWEN_JS%
echo [!!] Reinstall: npm install -g @qwen-code/qwen-code
pause
exit /b 1

:launch
echo [3/3] Avvio Qwen Code...
echo.
"%NODE_EXE%" "%QWEN_JS%" %*
set RC=%ERRORLEVEL%
echo === EXIT %RC% %DATE% %TIME%>> "%LOG%"
echo.
echo ============================================
echo [*] Qwen Code uscito - exit code %RC%
echo ============================================
pause
exit /b %RC%
