@echo off
rem ---------------------------------------------------------------------------
rem Збирання проєкту та запуск тестів (Windows, MSVC + Ninja).
rem Якщо компілятор cl.exe недоступний у PATH, скрипт сам знаходить
rem Visual Studio / Build Tools через vswhere і викликає vcvars64.bat.
rem Використання:  scripts\build.bat [Release|Debug]
rem ---------------------------------------------------------------------------
setlocal
chcp 65001 >nul
set "ROOT=%~dp0.."
set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=Release"

where cl >nul 2>nul
if not errorlevel 1 goto :configure

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :novs
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
if not defined VSPATH goto :novs
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto :novs

:configure
cmake -S "%ROOT%" -B "%ROOT%\build" -G Ninja -DCMAKE_BUILD_TYPE=%CONFIG%
if errorlevel 1 exit /b 1
cmake --build "%ROOT%\build"
if errorlevel 1 exit /b 1
ctest --test-dir "%ROOT%\build" --output-on-failure
if errorlevel 1 exit /b 1
echo.
echo Збирання та тести завершено успішно. Застосунок: build\app\event_manager.exe
exit /b 0

:novs
echo Не знайдено Visual Studio з компонентом C++ (MSVC). Запустіть скрипт з "Developer Command Prompt".
exit /b 1
