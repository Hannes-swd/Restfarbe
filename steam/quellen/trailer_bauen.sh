#!/bin/bash
# Dreht den Trailer im Spiel (1920x1080, 60 Bilder/s, Ton aus dem Spiel). Aufruf im Projektordner: bash steam/quellen/trailer_bauen.sh
EXE=${EXE:-build/neu/Release/Restfarbe.exe}; [ -f $EXE ] || EXE=build/spiel/Release/Restfarbe.exe
export RESTFARBE_FFMPEG="$(cygpath -m "$(which ffmpeg)")" RESTFARBE_STUMM=1 RESTFARBE_SPEICHER="$(cygpath -m "$PWD")/build/teststand/steam"; mkdir -p "$RESTFARBE_SPEICHER" build
S=build/steam_film.txt; echo "film build/film" > $S
z() { echo "$1" | tr ';' '\n' >> $S; }
neu() { z "dreh 0;still 0;schrift;titel;kam;maske 0;ui 1;neu;farben;tag $1;zeit $2;kapitel $3;geld 18650;ruf 60;wagen 2;atelier 127;palette;zonen ${4:-1};setze plan_hinweis 1"; for p in "brzoska 55" "nilay 52" "tomek 60" "wuttke 24" "kiki 48" "sandmann 30" "juri 66" "adomeit 41"; do set -- $p; z "kennt $1;setze v.$1 $2"; done; }
# 1 graue Strasse
z "neu;tag 2;zeit 17.6;setze plan_hinweis 1;ui 0;geh -56;warte 6;schrift .5 .9 .03 Unterwerk. Jemand hat die Farbe mitgenommen.;dreh 1;halte D 6.5"
# 2 malen
neu 9 13 3; z "geh -50.5;warte 7;taste E;warte .4;taste 1;warte .4;dreh 1;warte .4"; for k in $(seq 1 150); do z "maltakt 10 $k 150;warte .034"; done; z "warte 1.2"
# 3 verkaufen
neu 14 11 5; z "mal 11;mal 12;mal 10;geh 15;warte .3;auslegen;warte 9;dreh 1;warte 3.5"
neu 11 14 4; z "mal 10;handel tomek;warte 2;dreh 1;warte 3.5"
# 4 reden
neu 9 13 3; z "raum kueche;warte 1;gespraech brzoska suppe;warte 3.5;taste E;warte .2;dreh 1;warte 2.6;taste E;warte 2.2;taste 1;warte 2.4"
# 5 die Farbe kommt zurueck
neu 14 18.4 5 0; z "ui 0;warte .5;still 1;leer;pose ich -25.2 .7 40 0 0 1 0;pose juri -23.6 .8 -30 0 1;pose brzoska -21.4 .7 -15 0 1;pose tomek -20.1 .2 -15 0 1;kam -23.6 1.9 0 1.5 -19 2.1 0 1.15 6;schrift .5 .92 .028 Wo dir jemand vertraut, kommt die Farbe zurück.;warte .1;kam -23.6 1.9 0 1.5 -19 2.1 0 1.15 6;dreh 1;warte 1.4"; for k in $(seq 1 60); do z "zonen $(awk "BEGIN{print $k/60}");warte .05"; done; z "warte 1.8"
# 6 kurze Blicke
neu 11 14 4; z "gespraech juri;warte .3;bemalen fahrrad;warte .5;dreh 1;warte .8;maledemo;warte 2"
neu 14 15 6; z "mal 10;mal 11;mal 12;mal 0;raum 8;setze deko_an 0;schau;warte .3;klick 660 260;klick 860 260;klick 1060 260;klick 660 480;warte .2;klick 1700 1000;warte 21;dreh 1;warte 3"
neu 12 19 5; z "mal 10;raum waschraum;warte 1;auktion;warte 4;dreh 1;warte 3"
neu 18 11 6; z "kennt vogt;kennt quint;kennt pohl;raum stadt;geh 564;warte 9;dreh 1;halte D 3"
neu 17 16.5 5; z "geh -21;warte 9;still 1;leer;pose ich -21.2 .3 30 1 0 3 4;pose juri -22.4 .8 40 9 1;pose nilay -18.0 .2 -20 9 1;pose tomek -16.6 -.1 -25 0 1;pose hund -19.4 .9 30 3 1;pose adomeit -24.6 0 25 0 1;ui 0;warte .2;dreh 1;warte 2.8"
neu 16 22.6 6; z "geh -33;warte 13;ui 0;dreh 1;warte 2.8"
neu 26 17.5 8; z "geh -50;warte 9;ui 0;dreh 1;halte D 3"
# 7 Schluss
neu 14 18.4 5 0; z "ui 0;warte .5;still 1;leer;pose ich -24.9 .8 40 0 0 1 0;pose hund -23.8 1.1 -50 3 1;pose juri -22.7 .8 -30 9 1;pose nilay -21.8 .2 -20 9 1;pose brzoska -20.9 .8 -15 0 1;pose tomek -19.9 .2 -15 0 1;pose kiki -18.7 .8 -20 9 1;kam -21.7 1.85 0 1.5;warte .1;dreh 1;warte .8"; for k in $(seq 1 40); do z "zonen $(awk "BEGIN{print $k/40}");warte .05"; done; z "titel .5 .40 .165;warte 4.5;dreh 0;filmende"
time "$EXE" --groesse 1920 1080 --skript $S | grep -E "SCHWARZ|unbekannt|Fehler|Film|fehlt"
D=$(ffprobe -v error -show_entries format=duration -of csv=p=0 build/film.mp4 | tr -d '\r')
ffmpeg -y -loglevel error -i build/film.mp4 -f f32le -ar 48000 -ac 2 -i build/film.f32 -filter_complex "[0:v]fade=t=in:d=0.6,fade=t=out:st=$(awk "BEGIN{print $D-.9}"):d=0.9[v];[1:a]loudnorm=I=-16:TP=-1.5,afade=t=in:d=0.4,afade=t=out:st=$(awk "BEGIN{print $D-1.6}"):d=1.6[a]" -map "[v]" -map "[a]" -c:v libx264 -preset medium -crf 17 -maxrate 20M -bufsize 40M -pix_fmt yuv420p -r 60 -c:a aac -b:a 256k -ar 48000 -shortest -movflags +faststart steam/trailer/Restfarbe_Trailer_1080p.mp4 && echo "Trailer $D s"
