@echo off
setlocal
cd /d "%~dp0.."
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
"%UE_HOME%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\LotusIsle.uproject" -run=pythonscript -script="%CD%\Tools\import_trails.py" -unattended -nosplash -nullrhi -stdout -FullStdOutLogOutput
