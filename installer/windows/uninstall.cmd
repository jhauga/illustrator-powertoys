@echo off
setlocal
REM Removes Illustrator PowerToys that install.cmd installed, and asks
REM whether to remove your settings and logs too. Arguments go to
REM install.ps1, for example: uninstall.cmd -KeepSettings

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Uninstall %*
set "_CODE=%ERRORLEVEL%"

REM Opened with a double-click (cmd.exe /c): keep the window open to read.
setlocal EnableDelayedExpansion
set "_LINE=!CMDCMDLINE!"
if /i not "!_LINE:/c =!"=="!_LINE!" (
    echo.
    pause
)
exit /b %_CODE%
