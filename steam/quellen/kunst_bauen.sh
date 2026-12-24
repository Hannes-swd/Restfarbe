#!/bin/bash
# Baut alle Steam-Bilder aus dem Spiel. Aufruf im Projektordner:  bash steam/quellen/kunst_bauen.sh [name]
# Jedes Format wird doppelt so gross aufgenommen und dann verkleinert. Braucht ffmpeg und ein gebautes Spiel.
EXE=${EXE:-build/neu/Release/Restfarbe.exe}; [ -f $EXE ] || EXE=build/spiel/Release/Restfarbe.exe
export RESTFARBE_STUMM=1 RESTFARBE_SPEICHER="$(cygpath -m "$PWD")/build/teststand/steam"; mkdir -p "$RESTFARBE_SPEICHER" vorschau
NUR=$1; S=build/steam_skript.txt; Q=steam/quellen
start() { echo "neu
tag 14
zeit ${ZEIT:-18.4}
farben
kennt alle
ui 0
warte .5
still 1
leer"; }
# format ziel breite hoehe "kamera" "maske" "titel" kreide(x y hoehe oder -) faktor ; Personen kommen von stdin
format() {
  local ziel=$1 b=$2 h=$3 kam=$4 maske=$5 titel=$6 kr=$7 f=${8:-2}; local leute; leute=$(cat); [ -n "$NUR" ] && [[ $ziel != *$NUR* ]] && return
  { start; echo "$leute"; echo "zonen 1
kam $kam
warte .1
bild s_bunt.png
zonen 0
warte .1
bild s_grau.png
grund 0
maske $maske
warte .1
bild s_maske.png
maske 0"; [ "$titel" != - ] && echo "titel $titel
warte .1
bild s_titel.png
titelweiss 1
warte .1
bild s_titelm.png"; } > $S
  "$EXE" --groesse $((b*f)) $((h*f)) --skript $S | grep -E "SCHWARZ|unbekannt|Fehler"
  local ein="-i vorschau/s_grau.png -i vorschau/s_bunt.png -i vorschau/s_maske.png" fc="[0]format=gbrp[a];[1]format=gbrp[b];[2]format=gbrp[c];[a][b][c]maskedmerge,format=rgba[x]" n=3
  if [ "$kr" != - ]; then set -- $kr; local kh=$(awk "BEGIN{print int($h*$f*$3)}") kx=$(awk "BEGIN{print int($b*$f*$1)}") ky=$(awk "BEGIN{print int($h*$f*$2)}")
    ein="$ein -i $Q/kreide.png"; fc="$fc;[$n]format=rgba,scale=-1:$kh:flags=lanczos,split[k1][k2];[k2]colorchannelmixer=rr=0:gg=0:bb=0:aa=.55,gblur=sigma=$((kh/28))[ks];[x][ks]overlay=$((kx+kh/30)):$((ky+kh/22))[x1];[x1][k1]overlay=$kx:$ky[x]"; n=$((n+1)); fi
  if [ "$titel" != - ]; then ein="$ein -i vorschau/s_titel.png -i vorschau/s_titelm.png"; fc="$fc;[$((n+1))]format=gray[tm];[$n]format=gbrp[tf];[tf][tm]alphamerge,format=rgba[t];[x][t]overlay=0:0[x]"; fi
  ffmpeg -y -loglevel error $ein -filter_complex "$fc;[x]scale=$b:$h:flags=lanczos,format=rgb24[o]" -map "[o]" -frames:v 1 "$ziel" && echo "ok $ziel"
}
REIHE="pose ich -25.2 .7 40 0 0 1 0
pose hund -24.1 1.0 -50 3 1
pose juri -23.1 .8 -30 9 1
pose nilay -22.0 .3 -20 9 1
pose brzoska -21.1 .7 -15 0 1
pose tomek -20.1 .2 -15 0 1
pose kiki -19.0 .7 -20 9 1
pose adomeit -18.1 .2 -25 0 1
pose sandmann -17.2 .5 -30 0 1"
format steam/shop/header_920x430.png 920 430 "-21.6 1.95 0 1.45" ".40 -.2 8" ".5 .47 .165" - <<< "$REIHE"
format steam/shop/klein_462x174.png 462 174 "-19.4 2.6 0 1.7" ".46 -.2 5" ".5 .69 .212" - 4 <<< ""
format steam/shop/haupt_1232x706.png 1232 706 "-21.7 1.85 0 1.5" ".42 -.3 8" ".5 .40 .165" - <<< "pose ich -24.9 .8 40 0 0 1 0
pose hund -23.8 1.1 -50 3 1
pose juri -22.7 .8 -30 9 1
pose nilay -21.8 .2 -20 9 1
pose brzoska -20.9 .8 -15 0 1
pose tomek -19.9 .2 -15 0 1
pose kiki -18.7 .8 -20 9 1"
format steam/shop/hochkant_748x896.png 748 896 "-21.5 2.1 0 1.45" ".44 -.35 9" ".5 .30 .205" - <<< "pose ich -23.1 .9 40 0 0 1 0
pose hund -22.35 1.5 -40 3 1
pose juri -21.75 .9 -20 9 1
pose brzoska -20.95 .6 -15 0 1
pose tomek -20.15 .0 -15 0 1"
format steam/bibliothek/kapsel_600x900.png 600 900 "-21.4 2.15 0 1.45" ".44 -.4 10" ".5 .27 .205" - <<< "pose ich -22.75 .8 40 0 0 1 0
pose hund -22.1 1.5 -40 3 1
pose juri -21.5 1.0 -20 9 1
pose brzoska -20.8 .5 -15 0 1
pose tomek -20.15 -.1 -15 0 1"
[[ -z $NUR || header_920x430 == *$NUR* || kopf_920 == *$NUR* ]] && cp steam/shop/header_920x430.png steam/bibliothek/kopf_920x430.png
format steam/bibliothek/held_3840x1240.png 3840 1240 "-22.2 1.0 0 1.3" ".43 -.1 9" - - 1 <<< "pose ich -23.7 .6 40 0 0 1 0
pose hund -22.9 1.0 -50 3 1
pose juri -22.2 .7 -30 9 1
pose brzoska -21.3 .5 -15 0 1
pose tomek -20.4 .2 -15 0 1
pose nilay -19.2 .5 -20 9 1
pose kiki -18.0 .7 -20 9 1
pose adomeit -16.9 .2 -25 0 1
pose sandmann -15.8 .4 -30 0 1
pose wuttke -14.6 .2 -30 0 0"
format steam/community/event_titelbild_800x450.png 800 450 "-22.2 1.45 0 1.75" ".40 -.25 8" - - <<< "pose ich -24.2 .8 40 0 0 1 0
pose hund -23.3 1.1 -50 3 1
pose juri -22.4 .8 -30 9 1
pose brzoska -21.4 .5 -15 0 1
pose tomek -20.4 .1 -15 0 1"
format steam/community/event_kopf_1920x622.png 1920 622 "-21.6 1.6 0 1.4" ".40 -.15 8" - - <<< "$REIHE"
ZEIT=20.2 format steam/shop/hintergrund_1438x810.png 1438 810 "-22.5 2.9 0 .85" ".001 0 6" - - <<< ""
# Seitenhintergrund: ruhig und dunkel, damit man den Text darauf lesen kann
[ -f steam/shop/hintergrund_1438x810.png ] && [[ -z $NUR || hintergrund == *$NUR* ]] && ffmpeg -y -loglevel error -i steam/shop/hintergrund_1438x810.png -vf "eq=saturation=.75,colorlevels=romax=.5:gomax=.5:bomax=.55,vignette=PI/5,format=rgb24" -frames:v 1 build/hg.png && cp build/hg.png steam/shop/hintergrund_1438x810.png
# Logo mit durchsichtigem Grund
if [[ -z $NUR || logo == *$NUR* ]]; then
  { start; echo "grund 0
titel .5 .55 .2
warte .1
bild s_titel.png
titelweiss 1
warte .1
bild s_titelm.png"; } > $S; "$EXE" --groesse 2880 1620 --skript $S | grep -E "SCHWARZ|unbekannt|Fehler"
  R=$(ffmpeg -hide_banner -loop 1 -i vorschau/s_titelm.png -vf "format=gray,cropdetect=24:2:0" -frames:v 5 -f null - 2>&1 | grep -o 'crop=[0-9:]*' | tail -1); ffmpeg -y -loglevel error -i vorschau/s_titel.png -i vorschau/s_titelm.png -filter_complex "[0]format=gbrp[f];[1]format=gray[m];[f][m]alphamerge,$R,scale=1264:-2:flags=lanczos,format=rgba,pad=iw+16:ih+16:8:8:color=black@0[o]" -map "[o]" -frames:v 1 steam/bibliothek/logo_1280.png && echo "ok logo $R"
fi
