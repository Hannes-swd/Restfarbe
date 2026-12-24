@echo off
cd /d "%~dp0"
if not exist build\spiel\Release\Restfarbe.exe ( echo Erst bauen.bat ausfuehren. & pause & exit /b 1 )
start "" build\spiel\Release\Restfarbe.exe
