# Restfarbe

Ein 2,5D-Spiel über Zeichnen, Geld und die Leute im Viertel. C++20 und OpenGL 4.3, keine Engine. Alle Formen, Striche, Buchstaben, Geräusche und die Musik entstehen im Code.

## Bauen und starten
Visual Studio 2022 mit C++ und CMake. `bauen.bat` doppelklicken, danach `spielen.bat`.
Oder von Hand:

    cmake -S . -B build/spiel -G "Visual Studio 17 2022" -A x64
    cmake --build build/spiel --config Release --target Restfarbe
    build\spiel\Release\Restfarbe.exe

## Steuerung
| Taste | |
|---|---|
| A D / Pfeile | laufen |
| W S | nach hinten / nach vorne |
| Umschalt | rennen |
| E, Q, F | tun, was unten steht |
| Tab | Skizzenbuch: Fäden, Mappe, Zettel |
| Esc | Pause / zurück |
| 1 bis 9 | Antwort wählen, beim Malen Werkzeug wählen |
| Mausrad | beim Malen Strichbreite |
| Z oder Y | beim Malen rückgängig |
| F11 | Vollbild |

Ein Grafiktablett mit Windows Ink liefert den Stiftdruck.
Gespeichert wird beim Schlafen, beim Beenden und in der Pause, in `%USERPROFILE%\Restfarbe`.

## Wo ist was?
| Ordner | Inhalt |
|---|---|
| `src/core` | Mathe, Zufall, Dateien |
| `src/gfx` | Kreide-Renderer, Modellierer (Sdf), Schrift, Oberfläche |
| `src/art` | Leinwand mit Werkzeugen, "das Auge" (Bewertung) |
| `src/people` | die Figuren und ihre Bewegung |
| `src/world` | die Straße, Licht, Wetter |
| `src/game` | Regeln: Leute, Handel, Streife, Speichern, Dialogsystem |
| `src/audio` | Geräusche, Stimmen, Musik |
| `src/ui` | Bildschirme und Ablauf |
| `data/dialoge` | alle Gespräche als Textdateien, Format steht in `BAUPLAN.md` |
| `tests` | Prüfprogramme und Testskripte |

Gespräche kann man ändern, ohne neu zu programmieren: Textdatei bearbeiten, `bauen.bat` kopiert sie neben die exe.
