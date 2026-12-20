@echo off
title ROB RUN - NIGHT MODE (YOLO)
cd /d C:\Users\norum\robrun
set LOG=C:\Users\norum\robrun\qwen_launch.log
set NODE_EXE=C:\Program Files\nodejs\node.exe
set QWEN_JS=C:\Users\norum\AppData\Roaming\npm\node_modules\@qwen-code\qwen-code\cli-entry.js
set PATH=C:\Program Files\nodejs;%APPDATA%\npm;%PATH%

echo ============================================
echo   ROB RUN - NIGHT MODE  (YOLO + git guard)
echo ============================================
echo.

REM ---- 1) Anti-sleep per la notte ----
powercfg /change standby-timeout-ac 0
powercfg /change hibernate-timeout-ac 0
echo [*] Sleep AC disabilitato (powercfg).

REM ---- 2) Server LM Studio ----
powershell -NoProfile -Command "$c = New-Object Net.Sockets.TcpClient; try { $c.Connect('localhost',1234); if ($c.Connected) { exit 0 } else { exit 1 } } catch { exit 1 }" >nul 2>&1
if errorlevel 1 (
    echo [*] LMS server spento - avvio...
    lms server start --port 1234
    timeout /t 3 /nobreak >nul
)

REM ---- 3) Guardrail git: snapshot PRE ----
if not exist ".git" git init >nul 2>&1
git add -A >nul 2>&1
git commit -m "NIGHT: snapshot pre-sessione %DATE% %TIME%" --allow-empty >nul 2>&1
echo [*] Git snapshot pre-notte OK.

REM ---- 4) YOLO ----
echo [*] Avvio Qwen Code in YOLO mode, legge NIGHT_TASKS.md...
echo     MATTINA: git log --oneline + leggi NIGHT_LOG.md + NIGHT_REPORT.md
echo.
"%NODE_EXE%" "%QWEN_JS%" --yolo
echo === NIGHT EXIT %ERRORLEVEL% %DATE% %TIME%>> "%LOG%"

REM ---- 5) Guardrail git: snapshot POST ----
git add -A >nul 2>&1
git commit -m "NIGHT: fine sessione %DATE% %TIME%" --allow-empty >nul 2>&1
echo.
echo ============================================
echo [*] FINE NIGHT. Esito:
echo     git log --oneline   ^<- cosa e' cambiato
echo     NIGHT_LOG.md        ^<- diario agente
echo     NIGHT_REPORT.md     ^<- report finale
echo ============================================
pause
