@echo off
rem Compiles the Windows resource files and builds the native Suite applications.
setlocal
cd /d "%~dp0" || exit /b 1
if not defined MSYS2_UCRT64_BIN set "MSYS2_UCRT64_BIN=C:\msys64\ucrt64\bin"
set "TOOLCHAIN_BIN=%MSYS2_UCRT64_BIN%"
set "APP_BUILD_DIR=build"
set "SETUP_DEFINE="
set "TARGET_PREFIX=x86_64"
set "SETUP_ARCH=x64"
if not defined MINGW_X86_BIN set "MINGW_X86_BIN=C:\msys64\mingw32\bin"
if /i "%~1"=="x86" (
    set "TOOLCHAIN_BIN=%MINGW_X86_BIN%"
    set "SETUP_DEFINE=/DX86Setup"
    set "APP_BUILD_DIR=build\x86"
    set "TARGET_PREFIX=i686"
    set "SETUP_ARCH=x86"
)
set "PATH=%TOOLCHAIN_BIN%;%PATH%"
if not exist "%TOOLCHAIN_BIN%\g++.exe" goto missing_msys2
if not exist "%TOOLCHAIN_BIN%\windres.exe" goto missing_msys2
if not defined ISCC if exist "%LocalAppData%\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%LocalAppData%\Programs\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "%ProgramFiles%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles%\Inno Setup 6\ISCC.exe"
if not defined ISCC set "ISCC=ISCC.exe"
if not exist "%ISCC%" (
    "%SystemRoot%\System32\where.exe" "%ISCC%" >nul 2>&1 || goto missing_inno
)
"%TOOLCHAIN_BIN%\g++.exe" -dumpmachine | findstr /b /c:"%TARGET_PREFIX%-" >nul || (
    echo Wrong compiler architecture. Expected %TARGET_PREFIX%.
    exit /b 1
)
if not exist "%APP_BUILD_DIR%" mkdir "%APP_BUILD_DIR%" || exit /b 1
set "FLAGS=-std=c++17 -O2 -s -DUNICODE -D_UNICODE -mwindows -static -static-libgcc -static-libstdc++"
set "LIBS=-lcomdlg32 -lgdi32 -lcomctl32 -luser32"
call :build Merger "-lshell32" || exit /b 1
call :build Viewer "-lshell32" || exit /b 1
call :build Plotter "-lsetupapi -lshell32" || exit /b 1
"%ISCC%" %SETUP_DEFINE% RalvioliSuite_installer.iss || exit /b 1
echo Built build\Ralvioli-Suite-%SETUP_ARCH%-Setup.exe
exit /b 0

:build
echo Building Ralvioli %~1
"%TOOLCHAIN_BIN%\windres.exe" "Ralvioli%~1.rc" -O coff -o "%APP_BUILD_DIR%\Ralvioli%~1_res.o" || exit /b 1
"%TOOLCHAIN_BIN%\g++.exe" %FLAGS% -o "%APP_BUILD_DIR%\Ralvioli %~1.exe" "Ralvioli%~1.cpp" "%APP_BUILD_DIR%\Ralvioli%~1_res.o" %LIBS% %~2 || exit /b 1
exit /b 0

:missing_msys2
echo MinGW-w64 tools were not found in "%TOOLCHAIN_BIN%".
echo Set MSYS2_UCRT64_BIN for x64 or MINGW_X86_BIN for x86.
exit /b 1

:missing_inno
echo Inno Setup 6 was not found. Install it or set ISCC to the path of ISCC.exe.
exit /b 1
