# Alles für die Steam-Seite

| Datei | Feld in Steamworks | Größe | Pflicht |
|---|---|---|---|
| `shop/header_920x430.png` | Header Capsule | 920 × 430 | ja |
| `shop/klein_462x174.png` | Small Capsule | 462 × 174 | ja |
| `shop/haupt_1232x706.png` | Main Capsule | 1232 × 706 | ja |
| `shop/hochkant_748x896.png` | Vertical Capsule | 748 × 896 | ja |
| `shop/hintergrund_1438x810.png` | Page Background | 1438 × 810 | nein |
| `bibliothek/kapsel_600x900.png` | Library Capsule | 600 × 900 | ja |
| `bibliothek/kopf_920x430.png` | Library Header | 920 × 430 | ja |
| `bibliothek/held_3840x1240.png` | Library Hero (ohne Text) | 3840 × 1240 | ja |
| `bibliothek/logo_1280.png` | Library Logo, am besten „links unten“ | 1280 breit | ja |
| `community/app_icon_184.jpg` | App Icon | 184 × 184 | ja |
| `community/verknuepfung_256.png` oder `.ico` | Shortcut Icon | 256 × 256 | ja |
| `community/event_titelbild_800x450.png` | Event Cover | 800 × 450 | erst bei Neuigkeiten |
| `community/event_kopf_1920x622.png` | Event Header | 1920 × 622 | nein |
| `screenshots/01` bis `12` | Screenshots, in dieser Reihenfolge | 1920 × 1080 | mindestens 5 |
| `screenshots_englisch/01` bis `12` | Dieselben Screenshots für die englische Shopseite | 1920 × 1080 | freiwillig |
| `trailer/Restfarbe_Trailer_1080p.mp4` | Trailer, 61 Sekunden | 1920 × 1080, 60 Bilder/s | ja |
| `trailer/vorschaubild_1920x1080.png` | Trailer-Vorschaubild | 1920 × 1080 | nein |
| `texte/` | Kurztext, langer Text, Angaben | | ja |

Stand der Größen: Steamworks-Seiten vom 24.12.2026.
Markiere mindestens vier Screenshots als „für alle Altersgruppen geeignet“, sonst zeigt Steam das Spiel an manchen Stellen nicht.

## Neu bauen
Nach Änderungen am Spiel, im Projektordner in der Git Bash (braucht ffmpeg):

    bash steam/quellen/kunst_bauen.sh
    bash steam/quellen/screenshots_bauen.sh
    ZIEL=steam/screenshots_englisch RESTFARBE_SPRACHE=en bash steam/quellen/screenshots_bauen.sh
    bash steam/quellen/trailer_bauen.sh
