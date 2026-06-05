@ECHO OFF
setlocal EnableDelayedExpansion

set "EXE=RelayControl_Uno.exe"

set "LOG=%~dp0relay_debug.log"
set "OUTPUT=%TEMP%\relay_output.tmp"

REM Default demo settings (used when no args are provided)
set "PORT=4"
set "PIN1=7"
set "PIN2=8"

REM Many relay boards are ACTIVE-LOW (LOW=connected/energized). Set to 1 to make "on" mean connected.
set "ACTIVE_LOW=1"

set "FLAGS="
if "%ACTIVE_LOW%"=="1" set "FLAGS=--active-low"

if not exist "%~dp0%EXE%" (
	echo Missing %EXE% in %~dp0
	goto :error
)

echo ==== %DATE% %TIME% ==== >> "%LOG%"
echo Script: %~f0 >> "%LOG%"
echo EXE: %~dp0%EXE% >> "%LOG%"

REM Args mode:
REM   Trigger_Power_Relay.bat <COM port|port number> <pin> <on|off|1|0> [pin2 state2] [--baud <baud>|baud]
if not "%~1"=="" (
	if "%~2"=="" goto :usage
	if "%~3"=="" goto :usage

	set "FINAL_ARGS=%*"
	echo !FINAL_ARGS! | findstr /I /C:"--active-low" /C:"--invert" /C:"--active-high" /C:"--no-active-low" >NUL
	if errorlevel 1 (
		if not "!FLAGS!"=="" set "FINAL_ARGS=!FINAL_ARGS! !FLAGS!"
	)

	echo Sending: !FINAL_ARGS!
	"%~dp0%EXE%" !FINAL_ARGS! > "%OUTPUT%" 2>&1
	type "%OUTPUT%"
	type "%OUTPUT%" >> "%LOG%"
	del "%OUTPUT%" 2>NUL
	if errorlevel 1 goto :error
	goto :end
)

REM Demo mode (no args): toggle both relays.
echo Demo using PORT=%PORT% (COM%PORT%), pins %PIN1% and %PIN2%

echo Switching relay on pin %PIN1% off
"%~dp0%EXE%" COM%PORT% %PIN1% off %FLAGS% > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

echo Switching relay on pin %PIN1% on
"%~dp0%EXE%" COM%PORT% %PIN1% on %FLAGS% > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

echo Switching relay on pin %PIN2% off
"%~dp0%EXE%" COM%PORT% %PIN2% off %FLAGS% > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

echo Switching relay on pin %PIN2% on
"%~dp0%EXE%" COM%PORT% %PIN2% on %FLAGS% > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

goto :end

:usage
echo.
echo Usage:
echo   %~nx0 ^<COM port^|port number^> ^<pin^> ^<on^|off^|1^|0^> [pin2 state2] [--baud ^<baud^>^|baud]
echo Examples:
echo   %~nx0 COM4 7 on
echo   %~nx0 5 8 off
echo   %~nx0 COM4 7 on 8 off
echo   %~nx0 COM4 7 on --baud 115200
echo   %~nx0 COM4 7 on --active-high
goto :end

:error
echo An error occured.
goto :end

:end
endlocal


