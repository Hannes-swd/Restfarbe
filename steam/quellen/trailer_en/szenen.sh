#!/bin/bash
# Nimmt die Szenen fuer den englischen Trailer im Spiel auf. Aufruf im Projektordner: bash steam/quellen/trailer_en/szenen.sh [Szene ...]
# Jede Szene wird eine eigene Datei in build/trailer (Bild und Spielgeraeusche, ohne Musik). Geschnitten wird in FilmCraft (schnitt.js).
EXE=${EXE:-build/neu/Release/Restfarbe.exe}; W=${W:-1920}; H=${H:-1080}; Z=${Z:-build/trailer}; mkdir -p $Z build/teststand/trailer
export RESTFARBE_FFMPEG="$(cygpath -m "$(which ffmpeg)")" RESTFARBE_STUMM=1 RESTFARBE_SPRACHE=en RESTFARBE_SPEICHER="$(cygpath -m "$PWD")/build/teststand/trailer"
printf 'gesamt 1\nmusik 0\ngeraeusch 1\nstimme 1\numwelt 0.55\nschritte 0.9\nzittern 1\n' > build/teststand/trailer/optionen.txt
S=build/trailer_skript.txt; : > $S; WAHL=" $* "; AN=1
z() { [ $AN = 1 ] && echo "$1" | tr ';' '\n' >> $S; }
neu() { local grau=${4:-1}; z "still 0;schrift;titel;kam;maske 0;grund -1;ui 1;neu;farben;tag $1;zeit $2;kapitel $3;geld ${5:-18650};ruf 60;wagen 2;atelier 127;palette;zonen ${4:-1};setze plan_hinweis 1"; for p in "brzoska 55" "nilay 52" "tomek 60" "wuttke 24" "kiki 48" "sandmann 30" "juri 66" "adomeit 41"; do set -- $p; z "kennt $1;setze v.$1 $2"; done; [ "$grau" = 0 ] && for p in brzoska nilay tomek wuttke kiki sandmann juri adomeit; do z "setze v.$p 6"; done; return 0; }
szene() { AN=1; if [ "$WAHL" != "  " ] && [[ "$WAHL" != *" $1 "* ]]; then AN=0; else NAMEN="$NAMEN $1"; fi; NAME=$1; }
an() { z "film $Z/$NAME;dreh 1"; }
aus() { z "dreh 0;filmende"; }

szene strasse; z "still 0;schrift;titel;kam;ui 1;neu;tag 2;zeit 17.6;setze plan_hinweis 1;ui 0;geh -57;warte 6"; an; z "halte D 7"; aus
szene malen; neu 9 13 3; z "geh -50.5;warte 7;taste E;warte .4;taste 1;warte .4;maus 1900 540"; an; z "warte .3"; for k in $(seq 1 360); do z "maltakt 10 $k 360;warte .0167"; done; z "warte .8"; aus
szene sw; z "still 0;schrift;titel;kam;ui 1;neu;tag 1;zeit 9;setze plan_hinweis 1;geh -50.5;warte 7;ruhig;taste E;warte .4;taste 1;warte .4;maus 1900 540"; an; for k in $(seq 1 170); do z "maltakt 14 $k 170;warte .0167"; done; z "warte 1"; aus
szene decke; neu 14 11 5 0; z "mal 11;mal 12;mal 10;geh 15;warte .3;auslegen;warte 9"; an; z "warte 4"; aus
szene handeln; neu 11 14 4 0; z "mal 10;handel tomek;warte 2"; an; z "warte .5;klick 1050 802;warte .25;klick 1050 802;warte .25;klick 1050 802;warte .4;klick 500 880;warte 3"; aus
szene suppe; neu 9 13 3 0; z "raum kueche;warte 1;gespraech brzoska suppe;warte 3.5;taste E;warte .1"; an; z "warte 3;taste E;warte 2;maus 500 870;warte .3;taste 1;warte 2.5"; aus
szene rad_bitte; neu 8 12 4; z "setze juri_rad 1;geh -30;person juri -31.4;warte 8;ruhig;person juri -31.4;gespraech leben sache_rad_juri;warte 3.5;taste E;warte .1"; an; z "warte 5"; aus
szene rad_malen; neu 8 12 4; z "bemalen fahrrad;warte .6"; an; z "warte .3"
teil() { z "klick $1 $2;klick $3 $4;warte .12"; }
teil 1627 230 1500 579; teil 1812 168 1500 477; teil 1690 168 1500 613; z "ziehe 510 540 800 540 .8"; teil 1690 230 1690 442; teil 1750 168 1690 511; teil 1812 168 1500 442; teil 1812 168 1500 545; z ""; teil 1690 168 1500 647; teil 1750 230 1690 408; z "warte 1"; aus
szene rad_juri; neu 8 12 4; z "bemalen fahrrad;maledemo;bemalenfertig;schirm 1;setze juri_rad 1;geh -30;warte 8;ruhig;setze ergebnis 2;person juri -31.4;gespraech leben rad_bunt;warte .1"; an; z "warte 6"; aus
hg() { szene $1; neu 6 12 5; z "ruhig;hgspiel $1 1 $2;hgbot;warte $3"; an; z "warte 5"; aus; }
hg stapeln "Tomeks Kisten sollen aufeinander" 3; hg fangen "Fang die Wäsche, bevor sie im Dreck landet" 2; hg giessen "Schenk die Suppe bis zum Strich ein" .5
szene nacht; neu 6 22.4 4; z "mal 10;setze v.wuttke 5;setze v.kiki 5;geh -33;warte 9;leer;ruhig;person wuttke -26;person kiki -24.6;warte .1"; an; z "warte 6"; aus
szene farbe; neu 14 18.4 5 0; z "ui 0;warte .5;still 1;leer;pose ich -25.2 .7 40 0 0 1 0;pose juri -23.6 .8 -30 0 1;pose brzoska -21.4 .7 -15 0 1;pose tomek -20.1 .2 -15 0 1;kam -23.6 1.9 0 1.5 -19 2.1 0 1.15 6;warte .1;kam -23.6 1.9 0 1.5 -19 2.1 0 1.15 6"; an; z "warte 1"; for k in $(seq 1 90); do z "zonen $(awk "BEGIN{print $k/90}");warte .0167"; done; z "warte 3.5"; aus
szene drache_bitte; neu 9 12 4 0; z "geh 83;warte 8;ruhig;person juri 84.4;person sandmann 82;gespraech malen st0_erst;warte 3;taste E;warte 3;taste E;warte .1"; an; z "warte 4.5"; aus
szene drache_nein; neu 9 12 4 0; z "geh 83;warte 8;ruhig;person sandmann 84.4;gespraech malen st0_zweit;warte 5;taste E;warte .1"; an; z "warte 5.5;taste E;warte 4"; aus
szene drache_malen; neu 9 12 4 0; z "malort 8 -1;warte .5;maus 1900 540"; an; for k in $(seq 1 240); do z "maltakt 13 $k 240;warte .0167"; done; z "warte .5"; aus
szene drache_wand; neu 9 12 4 0; z "geh 83;warte 8;ruhig;malort 8 13;warte .5;malortfertig;ruhig;warte .1"; an; z "warte 4"; aus
szene toepfern; neu 11 14 5; z "toepfern;topfdemo 1;warte 1"; an; z "warte .4;ziehe 1150 620 1050 600 .9;ziehe 1150 420 1230 400 .9;ziehe 1130 560 1040 540 .9;warte .6"; aus
szene auktion; neu 12 19 5; z "mal 10;raum waschraum;warte 8;ruhig;auktion;warte 3"; an; z "warte 1;klick 1745 920;warte 4"; aus
szene ausstellung; neu 14 15 6; z "mal 10;mal 11;mal 12;mal 0;raum 8;setze deko_an 0;schau;warte .3;klick 660 260;klick 860 260;klick 1060 260;klick 660 480;warte .2;klick 1700 1000;warte 21"; an; z "warte 4"; aus
szene stadt; neu 18 11 6; z "kennt vogt;kennt quint;kennt pohl;raum stadt;geh 564;warte 9;ui 0"; an; z "halte D 4"; aus
szene regen; neu 17 16.5 5; z "geh -21;warte 9;still 1;leer;pose ich -21.2 .3 30 1 0 3 4;pose juri -22.4 .8 40 9 1;pose nilay -18.0 .2 -20 9 1;pose tomek -16.6 -.1 -25 0 1;pose hund -19.4 .9 30 3 1;pose adomeit -24.6 0 25 0 1;ui 0;warte .2"; an; z "warte 3.5"; aus
szene dachs; neu 16 22.6 6; z "geh -33;warte 13;ui 0"; an; z "warte 4"; aus
szene spruehen; neu 14 23 5; z "setze spray 1;geh -22;warte 1;spruehen;warte .5;maus 1900 540"; an; for k in $(seq 1 200); do z "maltakt 12 $k 200;warte .0167"; done; z "warte .5"; aus
szene kamera; neu 14 13 5; z "geh -44;warte 3;kamera;warte .6"; an; z "warte .4;rad 2;warte .5;ziehe 960 540 900 520 .5;warte .3;klick 1720 520;warte 2"; aus
szene schluss; neu 14 18.4 5 1; z "ui 0;warte .5;still 1;leer;pose ich -24.9 .8 40 0 0 1 0;pose hund -23.8 1.1 -50 3 1;pose juri -22.7 .8 -30 9 1;pose nilay -21.8 .2 -20 9 1;pose brzoska -20.9 .8 -15 0 1;pose tomek -19.9 .2 -15 0 1;pose kiki -18.7 .8 -20 9 1;kam -21.7 1.85 0 1.35 -21.7 1.85 0 1.6 9;titel .5 .40 .165;schrift .5 .94 .024 Play in English or German;warte .1;kam -21.7 1.85 0 1.35 -21.7 1.85 0 1.6 9"; an; z "warte 8.5"; aus
# Schrift: weiss auf Schwarz, in FilmCraft mit "Negativ multiplizieren" ueber das Bild gelegt
tafel() { szene $1; z "still 0;titel;kam;maske 0;neu;ui 0;grund 0;schrift $2;warte .1"; an; z "warte $3"; aus; }
tafel t1 ".5 .87 .040 Somebody took the colour away." 4
tafel t2 ".5 .52 .042 You have black, white and 40 cents." 4
tafel t3 ".5 .52 .042 Nine endings. We're not showing them." 4
[ -n "$NUR_SKRIPT" ] && exit
time nice -n 10 "$EXE" --groesse $W $H --skript $S | grep -E "SCHWARZ|unbekannt|Fehler|fehlt|Film" | grep -v "^Film" 
for n in $NAMEN; do ffmpeg -y -loglevel error -f f32le -ar 48000 -ac 2 -i $Z/$n.f32 -c:a pcm_s16le $Z/$n.wav && rm $Z/$n.f32; done; ls $Z | wc -l
