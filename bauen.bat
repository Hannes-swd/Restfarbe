@echo off
cd /d "%~dp0"
if not exist build\spiel\CMakeCache.txt cmake -S . -B build/spiel -G "Visual Studio 17 2022" -A x64 || goto fehler
cmake --build build/spiel --config Release --target Restfarbe -- /m /v:m /nologo || goto fehler
echo Fertig. Jetzt spielen.bat starten.
pause
exit /b 0
:fehler
echo Das Bauen hat nicht geklappt, siehe oben.
pause
exit /b 1
