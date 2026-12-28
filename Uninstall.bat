@echo off
title True Companions
if not exist "%~dp0Uninstall.ps1" (echo Unpack the whole ZIP file first, then run Uninstall.bat from the unpacked folder.& pause & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" %*
set TC_RESULT=%ERRORLEVEL%
echo.
pause
exit /b %TC_RESULT%
