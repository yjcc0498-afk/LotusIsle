@echo off
cd /d "%~dp0.."
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
call "%UE_HOME%\Engine\Build\BatchFiles\Build.bat" LotusIsleEditor Win64 Development -Project="%CD%\LotusIsle.uproject" -WaitMutex -NoHotReload -gather -MaxParallelActions=4
