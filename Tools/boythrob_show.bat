@echo off
rem BOYTHROB: "Five One - If the Mountain", performed on the Venue Stage. Watch only; close the window to stop.
rem Optional: a start time in seconds, e.g. boythrob_show.bat 138 starts at the final chorus. Full screen 1080p, for recording.
set "ENGINE=D:\UE\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%ENGINE%" (
  echo Unreal Engine 5.8 not found at %ENGINE%
  pause
  exit /b 1
)
set "START=%~1"
if "%START%"=="" set "START=0"
set "PROJECT=%~dp0..\DungeonCrawlerDenver.uproject"
start "" "%ENGINE%" "%PROJECT%" "/Engine/Maps/Entry?game=/Script/DungeonCrawlerDenver.DCCBoythrobGameMode?t=%START%" -game -windowed -ResX=1920 -ResY=1080 -log=Boythrob.log
