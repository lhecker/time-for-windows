@REM Written originally by Mārtiņš Možeiko: https://github.com/mmozeiko/time/blob/main/build.cmd

@echo off
setlocal enabledelayedexpansion

if "%PROCESSOR_ARCHITECTURE%" equ "AMD64" (
  set HOST_ARCH=x64
) else if "%PROCESSOR_ARCHITECTURE%" equ "ARM64" (
  set HOST_ARCH=arm64
)

set ARGS=%*
if "%ARGS%" equ "" set ARGS=%HOST_ARCH%

if "%ARGS:x64=%" neq "!ARGS!" (
  set TARGET_ARCH=x64
) else if "%ARGS:arm64=%" neq "!ARGS!" (
  set TARGET_ARCH=arm64
) else (
  set TARGET_ARCH=%HOST_ARCH%
)

where /Q cl.exe || (
  set __VSCMD_ARG_NO_LOGO=1
  for /f "tokens=*" %%i in ('"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.VisualStudio.Workload.NativeDesktop -property installationPath') do set VS=%%i
  if "!VS!" equ "" (
    echo ERROR: Visual Studio installation not found
    exit /b 1
  )
  call "!VS!\Common7\Tools\VsDevCmd.bat" -arch=%TARGET_ARCH% -host_arch=%HOST_ARCH% -startdir=none -no_logo || exit /b 1
)

if "%ARGS:debug=%" neq "%ARGS%" (
  set CL=/MTd /Od /Z7 /D_DEBUG /RTC1
  set LINK=/DEBUG OneCore.lib ucrtd.lib vcruntimed.lib
) else (
  set CL=/GL /O2 /Oi /DNDEBUG /GS-
  set LINK=/NOCOFFGRPINFO /EMITTOOLVERSIONINFO:NO /LTCG /OPT:REF /OPT:ICF OneCore.lib ucrt.lib
)

if "%TARGET_ARCH%" equ "arm64" set CL=%CL% /arch:armv8.1
if "%TARGET_ARCH%" equ "x64" set LINK=%LINK% /FIXED /merge:_RDATA=.rdata

cl.exe /nologo /std:c11 /W3 /WX time.c /Fetime-%TARGET_ARCH%.exe /link /INCREMENTAL:NO /MANIFEST:EMBED /SUBSYSTEM:CONSOLE || exit /b 1
del *.obj *.res >nul

goto :eof
