@echo off
setlocal
REM Installs Illustrator PowerToys from this folder; INSTALL.txt has the
REM details. Arguments go to install.ps1, for example: install.cmd -Version 2027

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
set "_CODE=%ERRORLEVEL%"

REM Opened with a double-click (cmd.exe /c): keep the window open to read.
setlocal EnableDelayedExpansion
set "_LINE=!CMDCMDLINE!"
if /i not "!_LINE:/c =!"=="!_LINE!" (
    echo.
    pause
)
exit /b %_CODE%
