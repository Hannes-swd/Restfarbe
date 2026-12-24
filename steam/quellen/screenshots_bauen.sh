#!/bin/bash
# Nimmt die Screenshots im laufenden Spiel auf (1920x1080). Aufruf im Projektordner: bash steam/quellen/screenshots_bauen.sh
ZIEL=${ZIEL:-steam/screenshots}; mkdir -p "$ZIEL"
EXE=${EXE:-build/neu/Release/Restfarbe.exe}; [ -f $EXE ] || EXE=build/spiel/Release/Restfarbe.exe
export RESTFARBE_STUMM=1 RESTFARBE_SPEICHER="$(cygpath -m "$PWD")/build/teststand/steam"; mkdir -p "$RESTFARBE_SPEICHER" vorschau
S=build/steam_shots.txt; : > $S
neu() { echo "still 0
neu
farben
tag $1
zeit $2
kapitel $3
geld ${4:-18650}
ruf 60
wagen 2
atelier 127
palette
zonen 1
setze plan_hinweis 1" >> $S; for p in "brzoska 55" "nilay 52" "tomek 60" "wuttke 24" "kiki 48" "sandmann 30" "juri 66" "adomeit 41"; do set -- $p; echo "kennt $1
setze v.$1 $2" >> $S; done; }
zeile() { echo "$1" | tr ';' '\n' >> $S; }
neu 17 16.5 5; zeile "geh -21;warte 9;still 1;leer;pose ich -21.2 .3 30 1 0 3 4;pose juri -22.4 .8 40 9 1;pose nilay -18.0 .2 -20 9 1;pose tomek -16.6 -.1 -25 0 1;pose hund -19.4 .9 30 3 1;pose adomeit -24.6 0 25 0 1;warte .2;bild shot_01.png"
neu 9 13 3; zeile "geh -50.5;warte 3.5;taste E;warte .4;taste 1;warte .4;maldemo 10;warte .4;maus 1180 560;warte .2;bild shot_02.png"
neu 9 13 3; zeile "raum kueche;warte 1;gespraech brzoska suppe;warte 3.5;taste E;warte 3.5;taste E;warte 1.4;bild shot_03.png"
neu 11 14 4; zeile "mal 10;handel tomek;warte 2;bild shot_04.png"
neu 11 14 4; zeile "gespraech juri;warte .3;bemalen fahrrad;maledemo;warte 1;bild shot_05.png"
neu 11 14 5; zeile "toepfern;topfdemo 1;warte 1;bild shot_06.png"
neu 16 22.6 6; zeile "geh -32;warte 13;still 1;pose ich -33.2 .1 60 0 0 1 0;warte .1;bild shot_07.png"
neu 18 11 6; zeile "kennt vogt;kennt quint;kennt pohl;setze v.vogt 40;setze v.quint 40;setze v.pohl 30;raum stadt;geh 570;warte 9;bild shot_08.png"
neu 14 15 6; zeile "mal 10;mal 11;mal 12;mal 0;raum 8;setze deko_an 0;schau;warte .3;klick 660 260;klick 860 260;klick 1060 260;klick 660 480;warte .2;klick 1700 1000;warte 22;bild shot_09.png"
neu 19 13 6; zeile "schirm 11;warte .5;klick 520 330;warte 1;bild shot_10.png"
neu 26 17.5 8; zeile "geh -47;warte 9;bild shot_11.png"
neu 14 11 5; zeile "mal 11;mal 12;mal 10;geh 15;warte .3;auslegen;warte 9;bild shot_12.png"
neu 12 19 5; zeile "mal 10;raum waschraum;warte 1;auktion;warte 5;bild shot_13.png"
"$EXE" --groesse 1920 1080 --skript $S | grep -E "SCHWARZ|unbekannt|Fehler|Start"
# Reihenfolge fuer die Shopseite: die ersten vier sieht man am haeufigsten
i=1; for p in "02 malen" "01 regen" "03 suppe" "12 verkaufen" "09 ausstellung" "04 handeln" "05 fahrrad" "08 innenstadt" "11 winter" "13 versteigerung" "10 leute" "07 nacht"; do set -- $p; ffmpeg -y -loglevel error -i vorschau/shot_$1.png $ZIEL/$(printf %02d $i)_$2.png; i=$((i+1)); done
