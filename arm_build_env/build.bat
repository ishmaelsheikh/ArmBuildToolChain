@echo off
rem ============================================================================
rem  build.bat  -  build driver for the ARM GCC / Makefile environment
rem ----------------------------------------------------------------------------
rem  Usage :  build.bat [target] [config] [extra make args...]
rem
rem    target : all (default) | rebuild | clean | cleanall | elf | hex | bin
rem             size | info | help
rem    config : debug (default) | release
rem    extra  : passed straight to make, e.g.  V=1   WERROR=1
rem
rem  Examples:
rem    build.bat
rem    build.bat rebuild release
rem    build.bat all debug V=1
rem    build.bat all release DEVICE=stm32f407
rem    build.bat clean
rem ============================================================================
setlocal EnableExtensions EnableDelayedExpansion

rem ---------------------------------------------------------------------------
rem  USER CONFIGURATION - adjust to your installation
rem ---------------------------------------------------------------------------
rem  Folder containing arm-none-eabi-gcc.exe (leave empty if already on PATH)
set "GCC_ARM_BIN=C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin"

rem  Folder containing make.exe / mingw32-make.exe (leave empty if on PATH)
rem  Default: where "winget install ezwinports.make" puts it
set "MAKE_BIN=%LOCALAPPDATA%\Microsoft\WinGet\Links"

rem  Parallel jobs (default: number of CPU cores)
set "JOBS=%NUMBER_OF_PROCESSORS%"
if not defined JOBS set "JOBS=4"

rem ---------------------------------------------------------------------------
rem  Always run from the project root (folder of this script). Make cannot
rem  handle spaces in paths, so everything it sees is relative to here.
rem ---------------------------------------------------------------------------
cd /d "%~dp0"

rem ---------------------------------------------------------------------------
rem  Arguments
rem ---------------------------------------------------------------------------
set "TARGET=%~1"
if not defined TARGET set "TARGET=all"
set "CFG=%~2"
if not defined CFG set "CFG=debug"

if /i "%TARGET%"=="-h"     set "TARGET=help"
if /i "%TARGET%"=="/?"     set "TARGET=help"

set "VALID_TARGETS= all rebuild clean cleanall elf hex bin lst size info help "
if "!VALID_TARGETS: %TARGET% =!"=="!VALID_TARGETS!" (
    echo [ERROR] Unknown target "%TARGET%".
    echo         Valid:%VALID_TARGETS%
    exit /b 2
)
if /i not "%CFG%"=="debug" if /i not "%CFG%"=="release" (
    echo [ERROR] Unknown config "%CFG%". Use debug or release.
    exit /b 2
)

rem  Remaining args (3rd onwards) go to make unchanged.
rem  cmd splits %1..%9 at "=", so V=1 would arrive as two args: cut the
rem  raw %* string after the config word instead.
set "EXTRA_ARGS="
if "%~3"=="" goto args_done
set "ALL_ARGS=%*"
set "EXTRA_ARGS=!ALL_ARGS:*%~2=!"
:args_done

rem ---------------------------------------------------------------------------
rem  Toolchain set-up
rem ---------------------------------------------------------------------------
if defined GCC_ARM_BIN if exist "!GCC_ARM_BIN!\arm-none-eabi-gcc.exe" set "PATH=!GCC_ARM_BIN!;!PATH!"
if defined MAKE_BIN    if exist "!MAKE_BIN!"                         set "PATH=!MAKE_BIN!;!PATH!"

where arm-none-eabi-gcc >nul 2>&1
if errorlevel 1 (
    echo [ERROR] arm-none-eabi-gcc not found.
    echo         Install the Arm GNU Toolchain and set GCC_ARM_BIN in build.bat.
    exit /b 3
)

set "MAKE_EXE="
for %%M in (make mingw32-make) do (
    if not defined MAKE_EXE (
        where %%M >nul 2>&1 && set "MAKE_EXE=%%M"
    )
)
if not defined MAKE_EXE (
    echo [ERROR] GNU make not found ^(make.exe or mingw32-make.exe^).
    echo         Install it and set MAKE_BIN in build.bat.
    exit /b 3
)

rem ---------------------------------------------------------------------------
rem  Build
rem ---------------------------------------------------------------------------
echo ============================================================
echo  Target : %TARGET%
echo  Config : %CFG%
echo  Jobs   : %JOBS%
for /f "delims=" %%V in ('arm-none-eabi-gcc -dumpversion') do echo  GCC    : arm-none-eabi-gcc %%V
for /f "delims=" %%V in ('%MAKE_EXE% --version ^| findstr /b "GNU"') do echo  Make   : %%V
echo  Start  : %TIME%
echo ============================================================

%MAKE_EXE% -j%JOBS% --no-print-directory -f Makefile %TARGET% BUILD_CFG=%CFG% HOST_SHELL=cmd%EXTRA_ARGS%
set "RC=%ERRORLEVEL%"

echo ============================================================
if "%RC%"=="0" (
    echo  BUILD SUCCEEDED   [%TARGET% / %CFG%]   %TIME%
    if /i not "%TARGET%"=="clean" if /i not "%TARGET%"=="cleanall" if /i not "%TARGET%"=="info" if /i not "%TARGET%"=="help" (
        echo  Output : !CD!\output\^<device^>\%CFG%
    )
) else (
    echo  BUILD FAILED  ^(exit code %RC%^)   %TIME%
)
echo ============================================================

endlocal & exit /b %RC%
