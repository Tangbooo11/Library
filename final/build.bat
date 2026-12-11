@echo off
rem ============================================================
rem  build.bat - build Library System with MSVC (cl.exe)
rem  Usage:  build.bat          build both targets
rem          build.bat run      build then run bin\library.exe
rem
rem  Step 1: try the official vcvars64.bat (needs vswhere / full VS install)
rem  Step 2: if that fails, assemble INCLUDE/LIB/PATH by hand
rem ============================================================
setlocal
cd /d "%~dp0"

rem ---------------- Step 1: official environment ----------------
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
)
if defined VSPATH if exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%VSPATH%\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS if exist "D:\Visual Studio\visual studio 2022\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=D:\Visual Studio\visual studio 2022\VC\Auxiliary\Build\vcvars64.bat"
if defined VCVARS call "%VCVARS%" >nul 2>&1

where cl >nul 2>&1
if not errorlevel 1 goto ready

rem ---------------- Step 2: manual environment ----------------
echo [info] vcvars64.bat not usable, setting up the toolchain manually ...

set "VSDIR="
for %%R in (
    "D:\Visual Studio\visual studio 2022"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Community"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Professional"
    "%ProgramFiles%\Microsoft Visual Studio\2022\Enterprise"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Community"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Professional"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\Enterprise"
    "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\Community"
) do (
    if not defined VSDIR if exist "%%~R\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" set "VSDIR=%%~R"
)
if not defined VSDIR goto nodevtools

set "VCTOOLS="
for /f "usebackq delims=" %%i in ("%VSDIR%\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt") do if not defined VCTOOLS set "VCTOOLS=%%i"
set "VCBIN=%VSDIR%\VC\Tools\MSVC\%VCTOOLS%\bin\Hostx64\x64"
set "VCINC=%VSDIR%\VC\Tools\MSVC\%VCTOOLS%\include"
set "VCLIB=%VSDIR%\VC\Tools\MSVC\%VCTOOLS%\lib\x64"
if not exist "%VCBIN%\cl.exe" goto nodevtools

set "SDKDIR="
for %%S in ("D:\Windows Kits\10" "%ProgramFiles(x86)%\Windows Kits\10" "%ProgramFiles%\Windows Kits\10") do (
    if not defined SDKDIR if exist "%%~S\Include" set "SDKDIR=%%~S"
)
if not defined SDKDIR goto nosdk

set "SDKVER="
for /d %%V in ("%SDKDIR%\Include\10.*") do set "SDKVER=%%~nxV"
if not defined SDKVER goto nosdk

set "PATH=%VCBIN%;%SDKDIR%\bin\%SDKVER%\x64;%PATH%"
set "INCLUDE=%VCINC%;%SDKDIR%\Include\%SDKVER%\ucrt;%SDKDIR%\Include\%SDKVER%\shared;%SDKDIR%\Include\%SDKVER%\um"
set "LIB=%VCLIB%;%SDKDIR%\Lib\%SDKVER%\ucrt\x64;%SDKDIR%\Lib\%SDKVER%\um\x64"

:ready
if not exist bin mkdir bin

set "CORE=src\Date.cpp src\Resource.cpp src\Reader.cpp src\Loan.cpp src\Library.cpp src\ConsoleUI.cpp"
set "FLAGS=/nologo /utf-8 /std:c++17 /EHsc /W3 /O2"

echo [1/2] building bin\library.exe ...
cl %FLAGS% /Fo:bin\ /Fe:bin\library.exe %CORE% src\main.cpp
if errorlevel 1 goto fail

echo [2/2] building bin\selftest.exe ...
cl %FLAGS% /Fo:bin\ /Fe:bin\selftest.exe %CORE% tests\selftest.cpp
if errorlevel 1 goto fail

echo.
echo Build OK.  bin\library.exe  /  bin\selftest.exe
if /i "%~1"=="run" (
    echo.
    echo ---- running ----
    bin\library.exe
)
exit /b 0

:nodevtools
echo [ERROR] MSVC C++ build tools (cl.exe) not found.
echo         Install "Desktop development with C++" in Visual Studio Installer.
exit /b 1

:nosdk
echo [ERROR] Windows 10/11 SDK not found.
echo         Install "Windows 10/11 SDK" in Visual Studio Installer.
exit /b 1

:fail
echo.
echo [ERROR] build failed.
exit /b 1
