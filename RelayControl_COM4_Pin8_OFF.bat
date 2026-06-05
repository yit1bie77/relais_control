@ECHO OFF
setlocal EnableDelayedExpansion

REM Switch COM4 pin 8 OFF
set "EXE=RelayControl_Uno.exe"
set "LOG=%~dp0relay_debug.log"
set "OUTPUT=%TEMP%\relay_output.tmp"

if not exist "%~dp0%EXE%" (
	echo Missing %EXE% in %~dp0
	goto :error
)

echo ==== %DATE% %TIME% ==== >> "%LOG%"
echo Script: %~f0 >> "%LOG%"
echo Switching relay COM4 pin 8 OFF >> "%LOG%"

echo Switching relay COM4 pin 8 OFF
"%~dp0%EXE%" COM4 8 off --active-low > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

goto :end

:error
echo An error occurred.
goto :end

:end
endlocal
