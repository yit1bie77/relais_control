@ECHO OFF
setlocal EnableDelayedExpansion

REM Switch COM4 pin 7 OFF then ON
set "EXE=RelayControl_Uno.exe"
set "LOG=%~dp0relay_debug.log"
set "OUTPUT=%TEMP%\relay_output.tmp"

if not exist "%~dp0%EXE%" (
	echo Missing %EXE% in %~dp0
	goto :error
)

echo ==== %DATE% %TIME% ==== >> "%LOG%"
echo Script: %~f0 >> "%LOG%"
echo Switching relay COM4 pin 7 OFF then ON >> "%LOG%"

echo Switching relay COM4 pin 7 OFF
"%~dp0%EXE%" COM4 7 off --active-low > "%OUTPUT%" 2>&1
type "%OUTPUT%"
type "%OUTPUT%" >> "%LOG%"
del "%OUTPUT%" 2>NUL
if errorlevel 1 goto :error

echo Switching relay COM4 pin 7 ON
"%~dp0%EXE%" COM4 7 on --active-low > "%OUTPUT%" 2>&1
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
