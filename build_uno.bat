@ECHO OFF
setlocal EnableExtensions

REM Build script for RelayControl_Uno.cpp -> RelayControl_Uno.exe
REM Usage:
REM   build_uno.bat           (build)
REM   build_uno.bat clean     (remove build outputs)

set "ROOT=%~dp0"
set "SRC=%ROOT%RelayControl_Uno.cpp"
set "OUT=%ROOT%RelayControl_Uno.exe"
set "OBJ=%ROOT%RelayControl_Uno.obj"

if /I "%~1"=="clean" goto :clean

if not exist "%SRC%" (
  echo Source not found: %SRC%
  exit /b 2
)

REM Prefer MSVC if available AND usable, otherwise fall back to g++.
call :try_msvc
if %errorlevel%==0 goto :done

call :try_gpp
if %errorlevel%==0 goto :done

echo.
echo ERROR: No suitable C++ compiler found on PATH.
echo Install one of:
echo  - Visual Studio Build Tools (cl.exe) and run from a Developer Command Prompt
echo  - MinGW-w64 g++ and ensure g++.exe is on PATH
echo.
exit /b 1

:try_msvc
where.exe cl >NUL 2>&1
if errorlevel 1 exit /b 1

echo Building with MSVC (cl.exe)...
pushd "%ROOT%" >NUL
cl /nologo /EHsc /std:c++17 /O2 /W4 "%SRC%" /Fo:"%OBJ%" /Fe:"%OUT%" >NUL
set "CL_RC=%errorlevel%"
popd >NUL

if not "%CL_RC%"=="0" (
  echo MSVC build failed. (Tip: run this from a "Developer Command Prompt for VS")
  exit /b 1
)
exit /b 0

:try_gpp
set "GPP="
for /f "delims=" %%I in ('where.exe g++ 2^>NUL') do (
  if not defined GPP set "GPP=%%I"
)

if not defined GPP (
  if exist "C:\StPerl532_x64\c\bin\g++.exe" set "GPP=C:\StPerl532_x64\c\bin\g++.exe"
)

if not defined GPP exit /b 1

echo Building with g++: %GPP%
"%GPP%" -std=c++17 -O2 -Wall -Wextra "%SRC%" -o "%OUT%"
if errorlevel 1 exit /b 1
exit /b 0

:clean
del /q "%OUT%" 2>NUL
del /q "%OBJ%" 2>NUL
del /q "%ROOT%RelayControl_Uno.ilk" 2>NUL
del /q "%ROOT%RelayControl_Uno.pdb" 2>NUL
del /q "%ROOT%RelayControl_Uno.exp" 2>NUL
del /q "%ROOT%RelayControl_Uno.lib" 2>NUL
echo Cleaned.
exit /b 0

:done
echo Built: %OUT%
exit /b 0
