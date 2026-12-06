@echo off
REM setup-all.bat
REM Runs setup-all.ps1 from the same folder as this file, then keeps the window open.
REM Usage: setup-all.bat -Viewer   (recommended)  |  -Doctor  |  -Build

setlocal

set "SCRIPT=%~dp0setup-all.ps1"

if not exist "%SCRIPT%" (
    echo [error] setup-all.ps1 not found next to this file:
    echo         %SCRIPT%
    goto :end
)

echo Running setup from: %~dp0
echo.

powershell -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT%" %*

if errorlevel 1 (
    echo.
    echo [error] setup-all.ps1 failed. Read the red text above.
) else (
    echo.
    echo Setup finished successfully.
)

:end
echo.
pause
endlocal