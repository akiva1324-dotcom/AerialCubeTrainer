@echo off
REM Build AerialCubeTrainer.dll
REM Run this from the "x64 Native Tools Command Prompt for VS" (Visual Studio).
REM The BakkesMod SDK is normally installed with BakkesMod at:
REM   %APPDATA%\bakkesmod\bakkesmod\bakkesmodsdk
REM If yours is elsewhere, set BAKKESMOD_SDK before running, e.g.:
REM   set BAKKESMOD_SDK=C:\path\to\bakkesmodsdk

if "%BAKKESMOD_SDK%"=="" set BAKKESMOD_SDK=%APPDATA%\bakkesmod\bakkesmod\bakkesmodsdk

if not exist "%BAKKESMOD_SDK%\include\bakkesmod\plugin\bakkesmodplugin.h" (
  echo Could not find the BakkesMod SDK at "%BAKKESMOD_SDK%"
  echo Install BakkesMod first, or set BAKKESMOD_SDK to your bakkesmodsdk folder.
  exit /b 1
)

cl /LD /EHsc /std:c++17 /O2 ^
  -I "%BAKKESMOD_SDK%\include" ^
  AerialCubeTrainer.cpp ^
  "%BAKKESMOD_SDK%\lib\pluginsdk.lib" ^
  /Fe:AerialCubeTrainer.dll

if errorlevel 1 (
  echo Build failed.
  exit /b 1
)

echo.
echo Built AerialCubeTrainer.dll
echo Copy it to:  %APPDATA%\bakkesmod\bakkesmod\plugins\
echo Copy AerialCubeTrainer.set to:  %APPDATA%\bakkesmod\bakkesmod\plugins\settings\
echo Then in Rocket League (EAC off, Free Play) open the BakkesMod console (F6) and run:
echo   plugin load AerialCubeTrainer
echo   aerialcube_start
