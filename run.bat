@echo off
setlocal
cd /d "%~dp0"
set "BUILD=build\Release"

if not exist "%BUILD%\CMakeCache.txt" goto env
findstr /i /c:"CMAKE_HOME_DIRECTORY:INTERNAL=%CD:\=/%" "%BUILD%\CMakeCache.txt" >nul || rmdir /s /q build

:env
if exist build\vsenv.bat call build\vsenv.bat
if defined VCToolsInstallDir if exist "%VCToolsInstallDir%" goto build

set "VS="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (
	echo Needs Visual Studio 2022 with "Desktop development with C++".
	goto fail
)
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || goto fail
set "PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
if not exist build mkdir build
(for /f "delims=" %%v in ('set') do @echo set "%%v") > build\vsenv.bat

:build
if not exist "%BUILD%\build.ninja" cmake -S . -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release || goto fail
taskkill /f /im tracing_world.exe >nul 2>&1
ninja -C "%BUILD%" || goto fail
if "%~1"=="build" exit /b 0
"%BUILD%\tracing_world.exe" %*
exit /b 0

:fail
if not "%~1"=="build" pause
exit /b 1
