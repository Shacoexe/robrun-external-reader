@echo off
title ROB RUN - DIAGNOSTICA
set LOG=C:\Users\norum\robrun\diag.log
echo === DIAG %DATE% %TIME%> "%LOG%"
echo -- where node -->> "%LOG%"
where node>> "%LOG%" 2>&1
echo -- node.exe check -->> "%LOG%"
dir "C:\Program Files\nodejs\node.exe">> "%LOG%" 2>&1
echo -- node --version -->> "%LOG%"
"C:\Program Files\nodejs\node.exe" --version>> "%LOG%" 2>&1
echo -- qwen --version via node diretto -->> "%LOG%"
"C:\Program Files\nodejs\node.exe" "%APPDATA%\npm\node_modules\@qwen-code\qwen-code\cli-entry.js" --version>> "%LOG%" 2>&1
echo -- fine -->> "%LOG%"
type "%LOG%"
pause
