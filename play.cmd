@echo off
setlocal
cd /d "%~dp0"
if not defined GODOT set "GODOT=%USERPROFILE%\Downloads\Godot_v4.8-stable_win64.exe\Godot_v4.8-stable_win64.exe"
if not exist "%GODOT%" set "GODOT=godot"
if not exist "bin\midnight.dll" (
    powershell.exe -NoProfile -File "%~dp0build.ps1"
    if errorlevel 1 goto error
)
"%GODOT%" --path "%~dp0."
if not errorlevel 1 exit /b 0
:error
echo Check Godot 4.8 and GCC paths in README.md.
pause
exit /b 1
