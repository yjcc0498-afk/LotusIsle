@echo off
cd /d "%~dp0.."
if not exist Saved\Logs mkdir Saved\Logs
if not defined UE_HOME set "UE_HOME=D:\Epic Games\UE_5.8"
"%UE_HOME%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\LotusIsle.uproject" -game -EgretTest -EgretFilm -UseFixedTimeStep -FPS=30 -windowed -RenderOffScreen -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -nosplash -nosound -unattended -stdout -FullStdOutLogOutput > Saved\Logs\film34.log 2>&1
if errorlevel 1 exit /b 1
if not exist "Saved\EgretFilm32\Fly0305.png" exit /b 2
if not exist PreviewV34 mkdir PreviewV34
if not exist "Saved\EgretFilm32\Boat0149.png" exit /b 3
if not exist "Saved\EgretFilm32\Mist0119.png" exit /b 4
ffmpeg -loglevel error -y -framerate 30 -start_number 0 -i "Saved\EgretFilm32\Fly%%04d.png" -i "Tools\EgretTheme.wav" -c:v libx264 -threads 4 -crf 17 -preset fast -pix_fmt yuv420p -af "afade=t=out:st=9.7:d=0.5" -c:a aac -b:a 160k -t 10.2 -movflags +faststart "PreviewV34\Egret.mp4"
if errorlevel 1 exit /b 5
ffmpeg -loglevel error -y -framerate 30 -start_number 0 -i "Saved\EgretFilm32\Boat%%04d.png" -framerate 30 -start_number 0 -i "Saved\EgretFilm32\Mist%%04d.png" -framerate 30 -start_number 0 -i "Saved\EgretFilm32\Fly%%04d.png" -i Tools\Lake.wav -i Tools\EgretTheme.wav -filter_complex "[0:v]trim=end_frame=150,setpts=PTS-STARTPTS[v0];[1:v]trim=end_frame=120,setpts=PTS-STARTPTS[v1];[2:v]trim=end_frame=306,setpts=PTS-STARTPTS[v2];[v0][v1][v2]concat=n=3:v=1:a=0[v];[3:a]atrim=duration=9,afade=t=out:st=8:d=1[a1];[4:a]atrim=duration=10.2,afade=t=out:st=9.6:d=0.6[a2];[a1][a2]concat=n=2:v=0:a=1[a]" -map "[v]" -map "[a]" -c:v libx264 -threads 4 -crf 16 -preset fast -pix_fmt yuv420p -c:a aac -b:a 160k -movflags +faststart "PreviewV34\Waterside.mp4"
