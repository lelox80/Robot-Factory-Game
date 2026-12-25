@echo off
setlocal
set "editor=%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%editor%" set "editor=UnrealEditor.exe"
start "Factory Builder" "%editor%" "%~dp0ProductionContinues\ProductionContinues.uproject" /Game/FactoryBlockout -FactoryBuilder -dx11 -nosplash
