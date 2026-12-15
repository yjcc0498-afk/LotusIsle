@echo off
cd /d "%~dp0.."
if not exist Saved\Logs mkdir Saved\Logs
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
"%UE_HOME%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\LotusIsle.uproject" -game -WalkTest -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput > Saved\Logs\walk.log 2>&1
if errorlevel 1 exit /b 1
findstr /C:"ROUTE_END found=7 done=1" Saved\Logs\walk.log
if errorlevel 1 exit /b 1
