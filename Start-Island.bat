@echo off
setlocal EnableExtensions DisableDelayedExpansion
cd /d "%~dp0" || exit /b 1
set "ROOT=%CD%"
set "PROJ=%ROOT%\JinaloxIsland.uproject"
set "MODE=%~1"
if not defined MODE set "MODE=play"
if /i "%MODE%"=="play" goto setup
if /i "%MODE%"=="check" goto setup
if /i "%MODE%"=="smoke" goto setup
echo Usage: Start-Island.bat [check or smoke or play]
exit /b 2

:setup
set "UE=%ProgramFiles%\Epic Games\UE_5.9"
if defined UE59_ROOT set "UE=%UE59_ROOT%"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set /p "UE=Enter the UE_5.9 folder without quotes: "
set "BUILD=%UE%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%UE%\Engine\Binaries\Win64\UnrealEditor.exe"
set "CMD_EDITOR=%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
for %%G in ("%BUILD%" "%EDITOR%" "%PROJ%" "Source\JinaloxIslandEditor.Target.cs" "Config\DefaultEngine.ini") do (
 if not exist "%%~G" (
  echo Missing file "%%~G"
  goto fail
 )
)
for %%G in (Beacon Campanile Casa00 Casa01 Casa03) do (
 if not exist "Content\HarborData\%%G.jih" (
  echo Missing Content\HarborData\%%G.jih. Extract the entire repository before launching.
  goto fail
 )
)
if /i "%MODE%"=="check" (
 echo Project, engine paths and five mesh files found. Compiler and runtime still untested.
 exit /b 0
)
echo Building JinaloxIslandEditor for Windows...
call "%BUILD%" JinaloxIslandEditor Win64 Development -Project="%PROJ%" -WaitMutex
if errorlevel 1 (
 echo Build failed. Check the first compiler error and the build log path printed above.
 goto fail
)
cd /d "%ROOT%" || exit /b 1
if /i "%MODE%"=="smoke" goto smoke
start "" "%EDITOR%" "%PROJ%" -game -windowed -ResX=1600 -ResY=900 -log
if errorlevel 1 goto fail
exit /b 0

:smoke
if not exist "%CMD_EDITOR%" (
 echo Missing "%CMD_EDITOR%"
 goto fail
)
if not exist "Saved\Logs" mkdir "Saved\Logs"
set "SMOKE_LOG=%ROOT%\Saved\Logs\IslandSmoke-%RANDOM%-%RANDOM%.log"
if exist "%SMOKE_LOG%" goto fail
echo Checking scene startup. Log at "%SMOKE_LOG%"
"%CMD_EDITOR%" "%PROJ%" -game -nullrhi -nosound -unattended -nosplash -IslandSmoke -benchmark -fps=30 -benchtime=10 -abslog="%SMOKE_LOG%"
if errorlevel 1 goto fail
findstr /L /C:"ISLAND_SMOKE_PASS" "%SMOKE_LOG%" >nul
if errorlevel 1 (
 echo Startup check did not reach a ready island. Review "%SMOKE_LOG%"
 goto fail
)
echo Island startup passed. Run Start-Island.bat to check graphics and controls.
exit /b 0

:fail
echo See Docs\Windows.md for recovery steps.
if /i "%MODE%"=="play" pause
exit /b 1
