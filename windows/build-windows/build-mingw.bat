@echo off
REM cimbar DLL Windows 构建脚本（MinGW32）
REM 产出：cimbar_dll.dll（32位，静态链接 OpenCV + Media Foundation）
REM 对应 Linux 端的 build-wsl.sh
REM
REM 用法：双击或在命令行执行 build-mingw.bat
REM 前置条件：
REM   1. 已安装 MSYS2 MinGW32 工具链（pacman -S mingw-w64-i686-gcc mingw-w64-i686-cmake）
REM   2. MinGW32 的 bin 目录在 PATH 中（如 C:\msys64\mingw32\bin）
REM   3. OpenCV 静态库已部署到 ..\..\opencv-dist\x64\mingw\staticlib\

setlocal enabledelayedexpansion

REM ===== 配置 =====
REM 用 %~dp0（脚本所在目录，带尾随\）推导项目根，避免 cd 后相对路径失效
set KANCHUAN_ROOT=%~dp0..\..
set SRC_DIR=%KANCHUAN_ROOT%\libcimbar-0.6.5
set OPENCV_DIR=%KANCHUAN_ROOT%\opencv-dist
set BUILD_DIR=build-mingw32
set OUT_DIR=%~dp0..\build-dll
REM 项目版本号（与 CHANGELOG.md 保持一致，用于打包命名）
set KANCHUAN_VERSION=1.2.0
set PKG_DIR=%~dp0..\dist\kanchuan-windows-v%KANCHUAN_VERSION%
set ZIP_NAME=kanchuan-windows-v%KANCHUAN_VERSION%.zip

REM ===== 检查 MinGW32 =====
where gcc >nul 2>&1
if errorlevel 1 (
    echo ERROR: MinGW32 gcc 不在 PATH 中
    echo 请先安装 MSYS2 MinGW32 并将其 bin 目录加入 PATH
    echo   pacman -S mingw-w64-i686-gcc mingw-w64-i686-cmake
    pause
    exit /b 1
)

REM 检查 OpenCV 静态库（文件名带版本号，如 libopencv_core4120.a，用通配符匹配）
dir /b "%OPENCV_DIR%\x64\mingw\staticlib\libopencv_core*.a" >nul 2>&1
if errorlevel 1 (
    echo WARNING: OpenCV 静态库未找到
    echo   期望路径: %OPENCV_DIR%\x64\mingw\staticlib\libopencv_core*.a
    echo   请确认 OpenCV 已编译并安装到 opencv-dist 目录
    pause
    exit /b 1
)

REM ===== 构建步骤 =====
echo [1/4] Configuring cmake...
if not exist %BUILD_DIR% mkdir %BUILD_DIR%
cd %BUILD_DIR%

cmake %SRC_DIR% -G "MinGW Makefiles" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DBUILD_DLL=ON ^
    -DKANCHUAN_BUILD=ON ^
    -DKANCHUAN_EXT_FILE=%KANCHUAN_ROOT%\kanchuan_ext.cmake ^
    -DOPENCV_DIR=%OPENCV_DIR% ^
    -DOPENCV_STATIC=ON

if errorlevel 1 (
    echo ERROR: cmake 配置失败
    pause
    exit /b 1
)

echo [2/4] Building...
REM 仅构建 cimbar_dll target（跳过 tests，与 Linux 端 build-wsl.sh 做法一致）
mingw32-make -j%NUMBER_OF_PROCESSORS% cimbar_dll

if errorlevel 1 (
    echo ERROR: 构建失败
    pause
    exit /b 1
)

echo [3/4] Copying artifacts...
if not exist %OUT_DIR% mkdir %OUT_DIR%
REM CMake 产物在 build/cimbar_dll/ 子目录，文件名为 libcimbar_dll.dll，复制时重命名为 cimbar_dll.dll
copy /Y build\cimbar_dll\libcimbar_dll.dll %OUT_DIR%\cimbar_dll.dll >nul
if errorlevel 1 (
    echo ERROR: 复制 DLL 失败
    pause
    exit /b 1
)

REM 复制 MinGW 运行时（libwinpthread-1.dll）
REM 首次构建或运行时缺失时需要，已存在则跳过
if not exist "%OUT_DIR%\libwinpthread-1.dll" (
    for /f "delims=" %%i in ('where libwinpthread-1.dll 2^>nul') do (
        copy /Y "%%i" %OUT_DIR%\ >nul 2>&1
        echo Copied libwinpthread-1.dll from %%i
    )
)

REM ===== 打包 zip =====
echo [4/4] Packaging...
if not exist %PKG_DIR% mkdir %PKG_DIR%
copy /Y %OUT_DIR%\cimbar_dll.dll %PKG_DIR%\ >nul
if exist "%OUT_DIR%\libwinpthread-1.dll" (
    copy /Y "%OUT_DIR%\libwinpthread-1.dll" %PKG_DIR%\ >nul
)
REM 复制 aardio 发布产物（若用户已手动发布 看穿.exe）
if exist %KANCHUAN_ROOT%\windows\dist\看穿.exe (
    copy /Y %KANCHUAN_ROOT%\windows\dist\看穿.exe %PKG_DIR%\ >nul
)
REM 复制图标
if exist %KANCHUAN_ROOT%\res\icon.ico copy /Y %KANCHUAN_ROOT%\res\icon.ico %PKG_DIR%\ >nul

REM 用 PowerShell 生成 zip（Windows 10+ 内置，无需 7z）
powershell -Command "Compress-Archive -Path '%PKG_DIR%\*' -DestinationPath '%~dp0..\dist\%ZIP_NAME%' -Force"
if errorlevel 1 (
    echo ERROR: 打包 zip 失败
    pause
    exit /b 1
)

echo.
echo ===== 构建完成 =====
echo DLL 产物: %OUT_DIR%\cimbar_dll.dll
echo 压缩包: %~dp0..\dist\%ZIP_NAME%
echo.
echo 部署: 将 build-dll\ 目录下的 DLL 复制到 aardio 项目 ..\dll\ 目录
pause
