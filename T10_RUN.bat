@echo off
title ROB RUN - T10 LIVE TEST
REM CWD = repo root: live_test4.txt si scrive qui (come live_test3.txt)
cd /d C:\Users\norum\robrun
REM PID auto-discovery su "ROB RUN.exe" (no argv). Ctrl+C per fermare il tick loop.
external_reader\x64\Release\external_reader.exe
echo === READER EXIT %ERRORLEVEL% %DATE% %TIME%
pause