@echo off
setlocal enabledelayedexpansion

rem ============================================================================================================================
rem Variables

set "BRAHMA_HEADER=%~dp0Brahma.h"
set INTERMEDIATE_DIR=
set SELF_DEBUG=0

rem ============================================================================================================================
rem Parse Args (everything else is for the build tool, which gets all the args)

:SECTION_ParseArgs

if "%~1"=="" goto SECTION_DoneParsing

rem everything after this is forwarded to the program run with -run
if "%~1"=="--" goto SECTION_DoneParsing

if "%~1"=="-debug_build_tool" (
    set SELF_DEBUG=1
    shift
    goto SECTION_ParseArgs
)

if "%~1"=="-intermediate_output" (
    set "INTERMEDIATE_DIR=%~f2"
    shift
    shift
    goto SECTION_ParseArgs
)

rem -quick: next to the sources, as brahma.h decides
if "%~1"=="-quick" (
    if exist "%~f2\*" (set "INTERMEDIATE_DIR=%~f2\Intermediate\__Brahma") else (set "INTERMEDIATE_DIR=%~dp2Intermediate\__Brahma")
    shift
    shift
    goto SECTION_ParseArgs
)

shift
goto SECTION_ParseArgs

rem ============================================================================================================================
rem Process Parsed Args

:SECTION_DoneParsing

if "%INTERMEDIATE_DIR%"=="" (
    echo ERROR: No intermediate output directory specified with -intermediate_output. Use as: *.bat -intermediate_output ^<dir^>. Press any key to exit...
    pause >nul
    exit /b 1
)

if not exist "%INTERMEDIATE_DIR%" mkdir "%INTERMEDIATE_DIR%"

set "OUTPUT=%INTERMEDIATE_DIR%\brahma"
set "BUILT_HEADER=%INTERMEDIATE_DIR%\brahma_built.h"
set "BUILT_CFG=%INTERMEDIATE_DIR%\brahma_built.cfg"
set "CFG=debug_build_tool=%SELF_DEBUG%"

rem ============================================================================================================================
rem Build (only when Brahma.h or the build settings differ from the last successful build)

if not exist "%OUTPUT%.exe" goto SECTION_Build
if not exist "%BUILT_HEADER%" goto SECTION_Build
if not exist "%BUILT_CFG%" goto SECTION_Build

fc /b "%BRAHMA_HEADER%" "%BUILT_HEADER%" >nul 2>&1
if errorlevel 1 goto SECTION_Build

set BUILT_CFG_VALUE=
set /p BUILT_CFG_VALUE=<"%BUILT_CFG%"
if not "!BUILT_CFG_VALUE!"=="%CFG%" goto SECTION_Build

echo Brahma is up to date `%OUTPUT%.exe`.
goto SECTION_Run

:SECTION_Build

rem a failed build leaves no copy, so the next run builds again
del /q "%BUILT_HEADER%" "%BUILT_CFG%" >nul 2>&1

rem only compiling the build tool needs the vcvars environment; the build tool finds the toolchain and passes every path itself
where /Q cl.exe >nul 2>&1
if errorlevel 1 (
    set __VSCMD_ARG_NO_LOGO=1
    for /f "tokens=*" %%i in ('"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set VS=%%i
    if "!VS!" neq "" (
        call "!VS!\Common7\Tools\vsdevcmd.bat" -arch=x64 -host_arch=x64
    )
)

if %SELF_DEBUG% equ 1 (
    set CL_FLAGS=/D_DEBUG /Zi /Od /MTd "/Fd%OUTPUT%.pdb"
) else (
    set CL_FLAGS=/DNDEBUG /O2 /MT
)

rem the executable exports what the lib/pkg dll calls, which makes the linker write the import lib `brahma.lib` next to it
rem an absolute path to Brahma.h, since the build tool includes it (as __FILE__) in the lib/pkg dll's unit
cl /nologo /Wall /WX /diagnostics:caret /Zc:preprocessor /std:c17 !CL_FLAGS! /fp:fast /DBRAHMA_EXEC "/Tc%BRAHMA_HEADER%" "/Fe:%OUTPUT%.exe" "/Fo:%OUTPUT%.obj"
if %ERRORLEVEL% neq 0 (
    echo Brahma failed to compile. Press any key to exit...
    pause >nul
    exit /b 1
)

copy /y "%BRAHMA_HEADER%" "%BUILT_HEADER%" >nul
> "%BUILT_CFG%" echo %CFG%

echo Brahma compiled to `%OUTPUT%.exe`.

rem ============================================================================================================================
rem Run

:SECTION_Run

if %SELF_DEBUG% equ 1 (
    echo Brahma built in self-debug mode, please run the generated executable '%OUTPUT%.exe' in a debugger.
    exit /b 0
)

rem with -run, the exit code is the program's own (once the build succeeds), so pass it through untouched
rem no delayed expansion here, otherwise any '!' in the forwarded args gets eaten
setlocal disabledelayedexpansion
"%OUTPUT%.exe" %*
set EXIT_CODE=%ERRORLEVEL%
if %EXIT_CODE% neq 0 (
    echo Brahma build-process failed ^(exit code %EXIT_CODE%^). Press any key to exit...
    pause >nul
)
exit /b %EXIT_CODE%
