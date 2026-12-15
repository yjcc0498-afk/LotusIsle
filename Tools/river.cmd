@echo off
setlocal
cd /d "%~dp0.."
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
if not exist Saved\Logs mkdir Saved\Logs
"%UE_HOME%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\LotusIsle.uproject" -game -RiverTest -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput > Saved\Logs\River33.log 2>&1
if errorlevel 1 exit /b 1
findstr /C:"RIVER river_checks=31/31" Saved\Logs\River33.log
if errorlevel 1 exit /b 1
