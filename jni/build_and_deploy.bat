@echo off
setlocal EnableExtensions EnableDelayedExpansion
chcp 65001 >nul
cd /d "%~dp0"
echo 开始编译项目...
goto :main

:probe_ndk_root
if defined RESOLVED_NDK_ROOT exit /b 0
if not exist "%~1\ndk-build.cmd" exit /b 1
for %%I in ("%~1") do set "RESOLVED_NDK_ROOT=%%~fI"
set "RESOLVED_NDK_BUILD=!RESOLVED_NDK_ROOT!\ndk-build.cmd"
exit /b 0

:probe_ndk_build
if defined RESOLVED_NDK_ROOT exit /b 0
if not exist "%~1" exit /b 1
for %%I in ("%~1\..") do set "RESOLVED_NDK_ROOT=%%~fI"
set "RESOLVED_NDK_BUILD=!RESOLVED_NDK_ROOT!\ndk-build.cmd"
exit /b 0

:find_ndk_from_path
for /f "delims=" %%I in ('where ndk-build.cmd 2^>nul') do if not defined RESOLVED_NDK_ROOT call :probe_ndk_build "%%I"
exit /b 0

:pick_free_drive
set "%~1="
for %%D in (T U V W X Y Z N O P Q R S) do (
    if not defined %~1 if /i not "%%D"=="%~2" if not exist "%%D:\" set "%~1=%%D"
)
exit /b 0

:cleanup_subst
if defined NDK_MAPPED subst !NDK_DRIVE!: /d >nul 2>&1
if defined PROJECT_MAPPED subst !PROJECT_DRIVE!: /d >nul 2>&1
set "NDK_MAPPED="
set "PROJECT_MAPPED="
exit /b 0

:main
set "PROJECT_ROOT=%~dp0"
cd /d "%PROJECT_ROOT%"
if errorlevel 1 (
    echo [ERROR] Cannot enter project directory.
    exit /b 3
)
for %%I in ("%CD%") do set "PROJECT_ROOT=%%~fI"
set "ADB_EXE="
for /f "delims=" %%I in ('where adb.exe 2^>nul') do if not defined ADB_EXE set "ADB_EXE=%%I"

set "RESOLVED_NDK_ROOT="
set "RESOLVED_NDK_BUILD="
if defined ANDROID_NDK_HOME call :probe_ndk_root "%ANDROID_NDK_HOME%"
if not defined RESOLVED_NDK_ROOT if defined NDK_ROOT call :probe_ndk_root "%NDK_ROOT%"
if not defined RESOLVED_NDK_ROOT call :find_ndk_from_path
if not defined RESOLVED_NDK_ROOT (
    echo [ERROR] Android NDK not found.
    echo [ERROR] Set ANDROID_NDK_HOME or NDK_ROOT, or add ndk-build.cmd to PATH.
    exit /b 2
)
if not exist "!RESOLVED_NDK_BUILD!" (
    echo [ERROR] Resolved NDK is missing ndk-build.cmd:
    echo [ERROR] !RESOLVED_NDK_BUILD!
    exit /b 2
)
if /i "!PROJECT_ROOT:~0,2!"=="\\" (
    echo [ERROR] UNC project paths cannot be mapped with subst.
    exit /b 4
)
if /i "!RESOLVED_NDK_ROOT:~0,2!"=="\\" (
    echo [ERROR] UNC NDK paths cannot be mapped with subst.
    exit /b 4
)

set "PROJECT_DRIVE="
set "NDK_DRIVE="
set "PROJECT_MAPPED="
set "NDK_MAPPED="
call :pick_free_drive PROJECT_DRIVE
call :pick_free_drive NDK_DRIVE !PROJECT_DRIVE!
if not defined PROJECT_DRIVE (
    echo [ERROR] No unused drive letter available for the project.
    exit /b 4
)
if not defined NDK_DRIVE (
    echo [ERROR] No unused drive letter available for the NDK.
    exit /b 4
)

subst !PROJECT_DRIVE!: "!PROJECT_ROOT!" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Failed to map project directory to !PROJECT_DRIVE!:.
    call :cleanup_subst
    cd /d "!PROJECT_ROOT!"
    exit /b 4
)
set "PROJECT_MAPPED=1"
subst !NDK_DRIVE!: "!RESOLVED_NDK_ROOT!" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Failed to map NDK directory to !NDK_DRIVE!:.
    call :cleanup_subst
    cd /d "!PROJECT_ROOT!"
    exit /b 4
)
set "NDK_MAPPED=1"

set "ANDROID_NDK_HOME=!NDK_DRIVE!:"
set "NDK_ROOT=!NDK_DRIVE!:"
echo [INFO] Project: !PROJECT_DRIVE!:\ 
echo [INFO] NDK: !NDK_DRIVE!:\ 
echo [INFO] ndk-build command: !NDK_DRIVE!:\ndk-build.cmd -C !PROJECT_DRIVE!:\ -j2 NDK_PROJECT_PATH=null NDK_OUT=!PROJECT_DRIVE!:\obj NDK_LIBS_OUT=!PROJECT_DRIVE!:\libs APP_BUILD_SCRIPT=!PROJECT_DRIVE!:\Android.mk NDK_APPLICATION_MK=!PROJECT_DRIVE!:\Application.mk

if /i "!TELL_DRY_RUN!"=="1" goto :dry_run_build
call "!NDK_DRIVE!:\ndk-build.cmd" -C !PROJECT_DRIVE!:\ -j2 NDK_PROJECT_PATH=null NDK_OUT=!PROJECT_DRIVE!:\obj NDK_LIBS_OUT=!PROJECT_DRIVE!:\libs APP_BUILD_SCRIPT=!PROJECT_DRIVE!:\Android.mk NDK_APPLICATION_MK=!PROJECT_DRIVE!:\Application.mk
set "BUILD_EXIT=!ERRORLEVEL!"
goto :after_build

:dry_run_build
echo [DRY-RUN] Mapping and build command validated; compilation skipped.
set "BUILD_EXIT=0"

:after_build
call :cleanup_subst
cd /d "!PROJECT_ROOT!"
if errorlevel 1 (
    echo [ERROR] Cannot restore project directory.
    exit /b 3
)
if not "!BUILD_EXIT!"=="0" (
    echo 编译失败，请检查错误信息
    pause
    exit /b !BUILD_EXIT!
)
if /i "!TELL_DRY_RUN!"=="1" goto :dry_run_done
if defined ADB_EXE goto :deploy
echo [ERROR] adb.exe not found in PATH.
pause
exit /b 5

:deploy
echo(编译成功，准备部署到设备...

"!ADB_EXE!" push libs/arm64-v8a/Tell.sh /data/local/tmp/lost_found_dir/Tell.sh
if %ERRORLEVEL% neq 0 (
    echo 文件传输失败，请检查设备连接状态
    pause
    exit /b %ERRORLEVEL%
)

echo 设置执行权限...
"!ADB_EXE!" shell chmod 777 /data/local/tmp/lost_found_dir/Tell.sh
if %ERRORLEVEL% neq 0 (
    echo 权限设置失败
    pause
    exit /b %ERRORLEVEL%
)

echo 部署完成!
echo 可以在设备上通过以下命令运行:
echo adb shell /data/local/tmp/lost_found_dir/Tell.sh
pause 

:dry_run_done
exit /b 0
