@echo off
setlocal
cd /d "%~dp0"
set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if defined UE59_ROOT set "UE=%UE59_ROOT%"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set /p "UE=Enter full UE_5.9 folder path without quotes: "
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" goto fail
set "PROJ=%CD%\JinaloxIsland.uproject"
call "%UE%\Engine\Build\BatchFiles\Build.bat" JinaloxIslandEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 goto fail
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%" -game -windowed -ResX=1600 -ResY=900 -log
exit /b 0
:fail
echo Could not build. Check UE 5.9, MSVC and Windows SDK. Review the first error above.
pause
exit /b 1
