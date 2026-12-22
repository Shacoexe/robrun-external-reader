@echo off
setlocal
title ROB RUN - T12 COMMIT
set LOG=C:\Users\norum\robrun\tools\out_t12_git.txt
cd /d C:\Users\norum\robrun
set GIT=C:\Program Files\Git\cmd\git.exe
echo === T12 GIT %DATE% %TIME% === > "%LOG%"
"%GIT%" add -A >> "%LOG%" 2>&1
"%GIT%" commit -m "T12: driver L2 read (MmCopyVirtualMemory via ROBRUN 0x821/0x822) + client selector ROBRUN_DRIVER + WDK 26100 install + test sign + NIGHT_REPORT4" >> "%LOG%" 2>&1
echo --- >> "%LOG%"
"%GIT%" log --oneline -5 >> "%LOG%" 2>&1
"%GIT%" rev-parse HEAD >> "%LOG%" 2>&1
echo === EXIT %ERRORLEVEL% %DATE% %TIME% >> "%LOG%"