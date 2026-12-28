@echo off
setlocal
set "editor=%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%editor%" set "editor=UnrealEditor.exe"
start "THALOS One - First Shift" "%editor%" "%~dp0ProductionContinues\ProductionContinues.uproject" /Game/FactoryOpening -game -dx11 -windowed -ResX=1440 -ResY=900 -nosplash -NoScreenMessages
