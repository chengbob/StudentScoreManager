@echo off
rem ===========================================================================
rem  Build script for StudentScoreManager (ASCII only - avoids cmd code-page bugs)
rem  Double-click this file, or run build.bat in cmd from this folder.
rem ===========================================================================
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" set "VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSPATH="
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -property installationPath`) do set "VSPATH=%%i"
)

if defined VSPATH if exist "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" goto msvc

where g++ >nul 2>&1
if %errorlevel%==0 goto mingw

echo [ERROR] No Visual Studio C++ or MinGW g++ found.
echo         Install CodeBlocks / Dev-C++ or the Visual Studio C++ workload.
pause
exit /b 1

:msvc
echo [1/2] Compiling with Visual Studio C++ ...
if not exist build mkdir build
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W3 /Iinclude ^
   src\main.cpp src\student.cpp src\linkedlist.cpp src\fileio.cpp src\stats.cpp src\ui.cpp ^
   /Fe:StudentScoreManager.exe /Fo:build\
if errorlevel 1 goto failed
goto ok

:mingw
echo [1/2] Compiling with MinGW g++ ...
g++ -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -Iinclude ^
    src\main.cpp src\student.cpp src\linkedlist.cpp src\fileio.cpp src\stats.cpp src\ui.cpp ^
    -o StudentScoreManager.exe -static -static-libgcc -static-libstdc++
if errorlevel 1 goto failed
goto ok

:ok
echo [2/2] BUILD OK: StudentScoreManager.exe
echo.
echo Run: StudentScoreManager.exe (in this folder)
pause
exit /b 0

:failed
echo.
echo [2/2] BUILD FAILED. Copy the error lines above and send them to the group.
pause
exit /b 1
