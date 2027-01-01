@echo off
rem Taktiki oyununun Windows paketi. Lazimdir: Unreal Engine 5.9 (Windows) ve Visual Studio 2022 Build Tools (C++).
rem Istifade: yig.bat [UE qovlugu] [Development^|Shipping]
setlocal
set UE=%~1
if "%UE%"=="" set UE=C:\Program Files\Epic Games\UE_5.9
set N=%~2
if "%N%"=="" set N=Shipping
set D=%~dp0..
if not exist "%UE%\Engine\Build\BatchFiles\RunUAT.bat" (echo Muherrik tapilmadi: %UE% & exit /b 1)
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%D%\Taktiki\Taktiki.uproject" -noP4 -platform=Win64 -clientconfig=%N% -build -cook -stage -pak -iostore -compressed -package -prereqs -archive -archivedirectory="%D%\windows\paket" -utf8output -unattended
if errorlevel 1 exit /b 1
copy /y "%D%\windows\OXU.txt" "%D%\windows\paket\Windows\OXU.txt"
echo HAZIR: %D%\windows\paket\Windows
