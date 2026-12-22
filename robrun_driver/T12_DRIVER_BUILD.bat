@echo off
setlocal
title ROB RUN - T12 DRIVER BUILD
set REPO=C:\Users\norum\robrun
set SRC=%REPO%\robrun_driver
set OUT=%SRC%\x64\Release
if not exist "%OUT%" mkdir "%OUT%"
set LOG=%REPO%\tools\out_t12_driver_build.txt
echo === T12 DRIVER BUILD %DATE% %TIME% === > "%LOG%"

rem --- WDK kit: solo dir 10.0.* (esclude "wdf") ---
set WVER=
for /f "delims=" %%d in ('dir /b /ad "C:\Program Files (x86)\Windows Kits\10\Include\10.0*"') do set "WVER=%%d"
set KIT=C:\Program Files (x86)\Windows Kits\10
echo WVER=%WVER% >> "%LOG%"

rem --- MSVC: vswhere + trim trailing space ---
set VSWHERE=C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe
set VSINSTALL=
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSINSTALL=%%i"
:trimloop
if defined VSINSTALL if "%VSINSTALL:~-1%"==" " (
  set "VSINSTALL=%VSINSTALL:~0,-1%"
  goto trimloop
)
set MSVCVER=
for /f "delims=" %%d in ('dir /b /ad "%VSINSTALL%\VC\Tools\MSVC"') do set "MSVCVER=%%d"
set CLX=%VSINSTALL%\VC\Tools\MSVC\%MSVCVER%\bin\Hostx64\x64
echo VSINSTALL=%VSINSTALL% >> "%LOG%"
echo MSVCVER=%MSVCVER% >> "%LOG%"
echo CLX=%CLX% >> "%LOG%"

echo --- cl /kernel --- >> "%LOG%"
"%CLX%\cl.exe" /c /kernel /D_AMD64_ /D_WIN64 /W3 /Od /Zi /Fo"%OUT%\robrun_driver.obj" "%SRC%\robrun_driver.cpp" ^
  /I"%KIT%\Include\%WVER%\km" ^
  /I"%KIT%\Include\%WVER%\km\crt" ^
  /I"%KIT%\Include\%WVER%\shared" ^
  >> "%LOG%" 2>&1
echo === CL EXIT %ERRORLEVEL% >> "%LOG%"

echo --- link /DRIVER --- >> "%LOG%"
rem CRT kernel assente nel kit (km\x64\crt) e il driver NON usa funzioni CRT
rem (copie manuali, NameIcmp manuale) → link solo ntoskrnl+hal (+ BufferOverflowK
rem per il cookie /GS). /NODEFAULTLIB dappertutto.
"%CLX%\link.exe" /SUBSYSTEM:NATIVE,6.01 /DRIVER /NODEFAULTLIB /ENTRY:DriverEntry ^
  /OUT:"%OUT%\robrun_driver.sys" "%OUT%\robrun_driver.obj" ^
  /LIBPATH:"%KIT%\Lib\%WVER%\km\x64" ^
  ntoskrnl.lib hal.lib BufferOverflowK.lib ^
  >> "%LOG%" 2>&1
echo === LINK EXIT %ERRORLEVEL% %DATE% %TIME% >> "%LOG%"