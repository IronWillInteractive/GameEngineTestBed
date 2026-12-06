@echo off
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\setup-engine.ps1" %*
if errorlevel 1 ( echo Setup failed. & pause & exit /b 1 )
echo.
pause
endlocal