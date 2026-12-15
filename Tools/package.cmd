@echo off
setlocal
cd /d "%~dp0.."
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
set "RELEASE_DIR=ReleaseV35"
if "%~1"=="36" set "RELEASE_DIR=ReleaseV36"
call "%UE_HOME%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\LotusIsle.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -prereqs -archive -archivedirectory="%CD%\%RELEASE_DIR%" -utf8output -unattended -ubtargs="-MaxParallelActions=4"
