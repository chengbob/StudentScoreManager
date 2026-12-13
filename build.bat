@echo off
rem ===========================================================================
rem  一键编译（Windows）
rem  优先使用 Visual Studio 的 cl（对中文路径 / UTF-8 更友好），
rem  找不到再退回 MinGW 的 g++。
rem  用法：双击，或在命令行执行 build.bat
rem ===========================================================================
setlocal
chcp 65001 >nul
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

echo [错误] 没有找到 Visual Studio C++ 或 MinGW g++。
echo        请安装 CodeBlocks / Dev-C++（自带 MinGW），或 Visual Studio 的“使用 C++ 的桌面开发”。
pause
exit /b 1

:msvc
echo [1/2] 使用 Visual Studio C++ 编译...
if not exist build mkdir build
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W3 /Iinclude ^
   src\main.cpp src\student.cpp src\linkedlist.cpp src\fileio.cpp src\stats.cpp src\ui.cpp ^
   /Fe:StudentScoreManager.exe /Fo:build\
if errorlevel 1 goto failed
goto ok

:mingw
echo [1/2] 使用 MinGW g++ 编译...
g++ -std=c++17 -O2 -Wall -Wextra -finput-charset=UTF-8 -Iinclude ^
    src\main.cpp src\student.cpp src\linkedlist.cpp src\fileio.cpp src\stats.cpp src\ui.cpp ^
    -o StudentScoreManager.exe -static -static-libgcc -static-libstdc++
if errorlevel 1 goto failed
goto ok

:ok
echo [2/2] 编译成功：StudentScoreManager.exe
echo.
echo 运行方法：在项目根目录执行 StudentScoreManager.exe
pause
exit /b 0

:failed
echo.
echo [失败] 编译没有通过，请把上面的报错发到群里。
pause
exit /b 1
