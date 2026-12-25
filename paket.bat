@echo off
rem Packt das Spiel zum Verteilen: download\Restfarbe-Windows.zip
cd /d "%~dp0"
cmake -S . -B build/paket -G "Visual Studio 17 2022" -A x64 -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DUSE_MSVC_RUNTIME_LIBRARY_DLL=OFF -DRF_QUELLE=. || goto fehler
cmake --build build/paket --config Release --target Restfarbe -- /m:4 /v:m /nologo || goto fehler
powershell -NoProfile -ExecutionPolicy Bypass -File steam\quellen\paket.ps1 || goto fehler
echo Fertig: download\Restfarbe-Windows.zip
if not "%1"=="leise" pause
exit /b 0
:fehler
echo Das Packen hat nicht geklappt, siehe oben.
if not "%1"=="leise" pause
exit /b 1
