@ECHO OFF
setlocal

set "EXE=RelayControl_Uno.exe"

REM Default demo settings (used when no args are provided)
set "PORT=5"
set "PIN1=7"
set "PIN2=8"

if not exist "%~dp0%EXE%" (
	echo Missing %EXE% in %~dp0
	goto :error
)

REM Args mode:
REM   Trigger_Power_Relay.bat <COM port|port number> <pin> <on|off|1|0> [baud]
if not "%~1"=="" (
	if "%~2"=="" goto :usage
	if "%~3"=="" goto :usage

	echo Sending: %~1 %~2 %~3
	"%~dp0%EXE%" %~1 %~2 %~3 %~4
	if errorlevel 1 goto :error
	goto :end
)

REM Demo mode (no args): toggle both relays.
echo Demo using PORT=%PORT% (COM%PORT%), pins %PIN1% and %PIN2%

echo Switching relay on pin %PIN1% off
"%~dp0%EXE%" COM%PORT% %PIN1% off
if errorlevel 1 goto :error

echo Switching relay on pin %PIN1% on
"%~dp0%EXE%" COM%PORT% %PIN1% on
if errorlevel 1 goto :error

::echo Switching relay on pin %PIN2% off
::"%~dp0%EXE%" COM%PORT% %PIN2% off
::if errorlevel 1 goto :error

::echo Switching relay on pin %PIN2% on
::"%~dp0%EXE%" COM%PORT% %PIN2% on
::if errorlevel 1 goto :error

goto :end

:usage
echo.
echo Usage:
echo   %~nx0 ^<COM port^|port number^> ^<pin^> ^<on^|off^|1^|0^> [baud]
echo Examples:
echo   %~nx0 COM5 7 on
echo   %~nx0 5 8 off
goto :end

:error
echo An error occured.
goto :end

:end
PAUSE
endlocal


