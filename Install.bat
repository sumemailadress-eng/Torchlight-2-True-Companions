@echo off
title True Companions
if not exist "%~dp0Install.ps1" (echo Unpack the whole ZIP file first, then run Install.bat from the unpacked folder.& pause & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" %*
set TC_RESULT=%ERRORLEVEL%
echo.
pause
exit /b %TC_RESULT%
