@echo off
setlocal
cd /d "%~dp0.."
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
if not exist Saved\Logs mkdir Saved\Logs
set "CASE=%~1"
if "%CASE%"=="" set "CASE=Trail"
if /i "%CASE%"=="Trail" goto run
if /i "%CASE%"=="Loop" goto run
if /i "%CASE%"=="Portrait" goto run
if /i "%CASE%"=="LifeStory" goto run
if /i "%CASE%"=="Shore" goto run
if /i "%CASE%"=="Pose" goto run
echo Pass Trail, Loop, Portrait, Shore, Pose or LifeStory.
exit /b 2
:run
"%UE_HOME%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\LotusIsle.uproject" -game -%CASE%Test %~2 -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput > Saved\Logs\%CASE%34.log 2>&1
if errorlevel 1 exit /b 1
findstr /C:"_checks=" Saved\Logs\%CASE%34.log
if errorlevel 1 exit /b 1
findstr /C:" FAIL " Saved\Logs\%CASE%34.log >nul
if not errorlevel 1 exit /b 1
exit /b 0
