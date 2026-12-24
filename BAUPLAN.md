# RESTFARBE: Bauplan

2,5D-Spiel von der Seite. Eigene Technik: C++20, OpenGL 4.3, keine Engine, keine Bilddateien, keine Fonts, keine Sounddateien. Alles entsteht im Code.
Sprache im Spiel: Deutsch mit echten Umlauten (UTF-8). Code: englische/deutsche Namen gemischt wie in den Headern, Kommentare deutsch und kurz.

## Idee
Im Viertel **Unterwerk** stand das **Farbwerk**. Seit es zu ist, ist die Farbe aus dem Viertel verschwunden: alles ist dunkler Ziegel, fast nur Skizze. Du schläfst unter dem Bahnbogen, hast einen alten Mantel, ein Stück Kohle und Kalkweiß. Du zeichnest auf Karton, bettelst, verkaufst vom Boden aus, sprichst Leute an, kaufst irgendwann Tomeks alten Wagen als fahrenden Laden. Jede Person im Viertel hat früher mit einem Farbton zu tun gehabt. **Lernst du sie kennen, wird ihr Teil der Straße Strich für Strich ausgemalt**, und in der Musik kommt ihr Instrument dazu.
Ton der Texte: ehrlich mit Humor. Echte Themen (Armut, Einsamkeit, Verliebtsein, Schulden), warme und komische Momente. Man darf auch lügen, abzocken, wegschicken; die Leute merken sich das. Kein Kämpfen.
Die Spielfigur ("Ich") hat kein festgelegtes Geschlecht: niemand sagt er/sie über sie, angeredet wird sie mit Sie oder du.

## Aussehen
Ölkreide auf dunklem Papier (Papierton 0.09,0.08,0.11). Jede Fläche besteht aus einzelnen Strichen (`Stroke`), darunter liegt ein dunkler Körper (`SolidVertex`), der nur verdeckt. Zwischen den Strichen bleibt Papier sichtbar. Licht entsteht nur durch Kreide: wo keine Lampe ist, drückt die Kreide kaum auf. Kein Weichzeichner, kein Glühen per Post-Effekt; Lichtschein wird mit Strichen rund um die Lampe GEZEICHNET.
- `Kind::Fill` Flächenstrich (fehlt teilweise, solange die Zone nur Skizze ist), `Kind::Line` Umriss (immer da), `Kind::Glow` mit rgba-Alpha 1 = leuchtet selbst, `Kind::Sky` Himmel/Ferne ohne Lampenlicht.
- Ein Ziegel = EIN Strich. Eine Dachrinne = zwei, drei lange Striche. Striche variieren in Länge, Richtung, Farbe. `Pigment(haupt, neben, mix, vary)` mischt Töne.
- Erprobte Werte: Lampen Farbe ca. (1.5,1.0,.55) Radius 7, Umgebungslicht nachts ambTop (.20,.20,.34) ambBottom (.10,.08,.14). Strichbreite auf Figuren ~0.012-0.03 m, auf Gebäuden 0.05-0.14 m.
- Zonen (`zone`): 0 = immer voll ausgemalt (Spielfigur, Lampen, Requisiten, Bilder). 1 Brzoskas Haus, 2 Wäscherei, 3 Werktor, 4 Tomeks Schrottplatz, 5 Kanal, 6 Ausfahrt, 7 Bahnbogen und ferner Hintergrund. 8..15 = die acht Personen selbst (Brzoska=8, Nilay=9, Tomek=10, Wuttke=11, Kiki=12, Adomeit=13, Sandmann=14, Juri=15); der Hund hat 13.

## Straße (Meter, x nach rechts, y hoch, z zur Kamera)
Begehbar x -60..90, z -1.6..1.4. Boden y=0. Hausfronten bei z=-3.2 (Gehweg bis z=-1.8, dann nasses Pflaster mit alten Schienen). Dahinter Hinterhöfe/Schornsteine in Ebenen bis z=-60. Selten dunkle Dinge ganz vorne bei z=3 (Pfosten, Rohr), nie so, dass sie eine wichtige Stelle verdecken. Kamera: `spielKamera()`, sieht in Fronttiefe ca. 9 m Höhe und 16 m Breite.
| x | Ort | Punkte |
|---|---|---|
| -60..-38 | **Bahnbogen** (Backsteinviadukt, Feuertonne, Matratze) Zone 7 | Schlafplatz -55, Kunstplatz -50.5 (Kiste als Tisch), DeckeBruecke -44 |
| -36..-14 | **Mietshaus** mit Fensterkissen, Wäscheleinen, Klingelbrett. Pigment Werkrot. Zone 1 | BrzoskaTuer -27, ihr Fenster im Hochparterre x=-24, y=1.9 (Fensterbrett) |
| -14..6 | **Wäscherei Aksoy**, Bullaugen der Maschinen leuchten blau, Dampf aus dem Rohr. Zone 2 | Waescherei -5 |
| 6..34 | **Werktor** des Farbwerks: großes Tor, Uhr steht auf zehn nach vier, Rohre mit alten Farbnasen, Pförtnerhaus. Pigment Violett. Zone 3 | Automat 12 (alter Werksautomat, verkauft Farben), DeckeWerktor 17, Adomeit 23 |
| 34..58 | **Schrottplatz Tomek**: Haufen, Kran, Türklinken am Zaun. Schwefelgelb, Rost. Zone 4 | TomekHof 40, Wagen 47 (unter Plane) |
| 58..80 | **Kanal und Halle 9** (Die Nachtschicht), Geländer, Wasser, halbfertige Graffiti. Kanalgrün. Zone 5 | Kanal 66 |
| 80..90 | **Ausfahrt**: Bauzaun mit Plakaten, Straße über die Brücke, Morgenrot dahinter. Zone 6 | Ausfahrt 86 (führt in Etappe 2) |
Verstecke (Nischen, Tonnen, Container) bei x = -38, -17, 8.5, 31, 44, 61, 73, z ca. -1.5.
Tag: 7 Uhr bis 1 Uhr nachts, eine Spielstunde = 35 s. Phasen: 0 Morgen 7-11, 1 Tag 11-17, 2 Abend 17-21, 3 Nacht 21-1. Abends und nachts Streife der Nachtschicht mit Taschenlampen.

## Personen (feste Rollen, niemand ist zufällig)
0 **Ich**: dünn, etwas gebeugt, zu großer brauner Mantel mit aufgenähtem Flicken, Kreide unter den Nägeln. Kleidung 0..3, Hut 0..2.
1 **Helga Brzoska** (`brzoska`, 78): war 31 Jahre in Halle Rot am Mischer. Klein, rund, Kittelschürze mit Blumen, Dauerwelle, dicke Brille, lehnt auf dem Fensterkissen. Kann sich nichts leisten, zahlt mit Suppe, Pfand, Geschichten. Sieht schlecht, gibt es nicht zu. Siezt lange. Trocken, neugierig, stolz. Geschichte: Brief der Hausverwaltung, den sie nicht lesen kann (Sandmann will das Haus räumen); Sohn Detlef ruft nicht an. Schenkt `werkrot`.
2 **Nilay Aksoy** (`nilay`, 26): macht nachts die Wäscherei ihrer Tante. Schnell, witzig, redet in halben Sätzen, Locken im Tuch, Arbeitskittel blau, große Kopfhörer um den Hals. Verkauft liegengebliebene Kleidung. Ist verknallt in Tomek und bringt kein Wort raus. Schenkt `nachtblau`.
3 **Tomek Zieliński** (`tomek`, 31): Schrotthändler, sehr groß, sehr still, Vollbart, Ohrenklappenmütze, gelbe Arbeitshandschuhe, sammelt Türklinken von abgerissenen Häusern. Schuldet Wuttke Geld. Verkauft den Wagen für 180 €. Schenkt `schwefelgelb`.
4 **Dennis Wuttke** (`wuttke`, 47): früher Schichtmeister, jetzt Chef der "Nachtschicht". Kassiert Standgebühr und schreibt dafür ordentliche Quittungen. Breit, Lederjacke über dem alten Meisterkittel, Klemmbrett, Schnauzer. Höflich, das ist das Unheimliche. Vermisst seine echte Schicht.
5 **Kiki** (`kiki`, 19): Wuttkes Nichte und Lampenträgerin, Kapuze, schlaksig, Farbkleckse an den Schuhen, die sie abstreitet. Sprüht heimlich. Frech, prüft einen. Schenkt `kanalgruen`, bringt einem später Graffiti bei (Etappe 3).
6 **Heinz Adomeit** (`adomeit`, 63): bewacht ein leeres Werk. Lange Uniform, Mütze, Thermoskanne, Hund **Sicherung** (kurzbeinig, ein Ohr oben, eins unten). Förmlich, einsam, kennt jede Halle. Schenkt `violett9`.
7 **Dr. Valerie Sandmann** (`sandmann`, 52): kauft Hallen und Häuser auf. Heller langer Mantel, kurze graue Haare, große Ohrringe, tadellos. Klug, nicht böse, nur weit weg vom Leben hier. Zahlt sehr gut. Hat Brzoskas Brief geschickt.
8 **Juri** (`juri`, 9): zu großer Schulranzen, Pudelmütze, Zahnlücke, Regenjacke. Zahlt mit Kronkorken, stellt gemeine ehrliche Fragen zu Bildern, wartet abends allein auf seine Mutter.
Verbindungen: Nilay liebt Tomek (man kann helfen, einen Rat geben, lügen, es kaputt machen). Tomek schuldet Wuttke. Kiki ist Wuttkes Nichte. Sandmann kündigt Brzoska. Adomeit und Brzoska kannten sich im Werk (er war heimlich verliebt). Juri isst bei Brzoska Suppe.

## Variablen der Gespräche
Vom Spiel gesetzt (nur lesen): `tag` (ab 1), `phase` (0..3), `stunde`, `geld` (ganze Euro), `ruf` (0..100), `bilder` (eigene unverkaufte Bilder), `pleite`, `wagen` (0/1), `kleidung`, `regen`, `verkauft` (Anzahl), `hat_<farbe>`, `ergebnis` (nach Aktionen), `auftrag_<person>` (0 keiner, 1 offen, 2 fertig, 3 abgeliefert), `gespraeche_<person>` (wie oft schon geredet), `heute_<person>` (heute schon geredet).
Von Gesprächen gesetzt: `v.<person>` Vertrauen -100..100 (Start 0; ab 60 Freund: Zone wird ganz ausgemalt), `kennt_<person>`, eigene Schalter mit Personen-Vorsilbe, z.B. `brzoska_brief`. `geld` darf mit += / -= verändert werden.
Gemeinsame Schalter (mehrere Dateien benutzen sie): `brief_gelesen` (1 Wahrheit gesagt, 2 gelogen), `haus_gerettet`, `nilay_geheimnis` (sie hat gestanden, dass sie Tomek mag), `tomek_weiss_es` (1 schön gesagt, 2 verraten/lächerlich gemacht), `paar` (1 zusammen, 2 kaputt), `tomek_schulden` (1 bekannt, 2 bezahlt, 3 erlassen), `kiki_ertappt` (man weiß, dass sie sprüht), `kiki_verraten`, `standgebuehr` (heute bezahlt), `adomeit_liebe` (man weiß von Brzoska), `sandmann_plan` (man kennt den Plan), `juri_suppe`.

## Dialogformat (data/dialoge/<person>.txt)
```
# Kommentar
@einstieg
  wenn !kennt_brzoska -> erste
  wenn brzoska_brief==1 & tag>=3 -> brief
  sonst -> plausch

== erste
brzoska/skeptisch: Sie sitzen auf meinem Parkplatz.
brzoska: Ich hab kein Auto. Aber trotzdem.
~ kennt_brzoska = 1
* Tut mir leid, ich rücke rüber.
    ~ v.brzoska += 5
    -> rutscht
* {geld>=2} Was kostet der Platz?
    -> kostet
* (schweigen)
    -> ende

== rutscht
...
! zeigen
wenn ergebnis==1 -> verkauft_node
-> ende

%% bild_liebt
Da ist ja mein Rot drin. Mein Rot!
Noch eine Zeile (es wird zufällig eine genommen)
```
Regeln: `wer/miene: text`, wer = Person oder `ich` oder `erzaehler`. Mienen: neutral froh traurig wuetend muede staunen verlegen skeptisch. `*` Wahl, `{bedingung}` davor blendet sie sonst aus, eingerückte Zeilen gehören zur Wahl. `~ var = n`, `+=`, `-=`. `-> knoten`, `-> ende`. `wenn bedingung -> knoten` geht überall. Bedingungen: `! & |`, Vergleiche `== != >= <= > <`, Klammern. `! aktion parameter` übergibt ans Spiel.
Aktionen: `zeigen` (Bild vorlegen und handeln; ergebnis 1 verkauft, 2 verschenkt, 0 nichts, 3 beleidigt), `schenken` (ergebnis 1/0), `kleidung` (Laden), `wagen_kaufen` (ergebnis 1/0), `auftrag <person>` (nimmt den Auftrag an), `abliefern <person>` (Bild für Auftrag wählen; ergebnis 1 passt, 0 passt nicht, 2 abgebrochen), `farbe <id>` (bekommt Farbton), `essen` (satt für heute), `pause`, `zeit <stunden>` (Zeit vergeht), `bild_weg` (ein Bild wird weggenommen), `quittung` (zahlt Standgebühr 5 €; ergebnis 1/0).
Farbton-IDs: kesselruss, kalkweiss (Start), rostbraun, werkrot, orange, schwefelgelb, kanalgruen, tuerkis, nachtblau, violett9, hautrosa, betongrau.
Spruchlisten (`%% art`) pro Person: bild_liebt, bild_mag, bild_egal, bild_nichts, bild_faul (nur zwei Striche), bild_gekritzel, bild_kopie, zug_dunkel zug_hell zug_bunt zug_ruhig zug_wild zug_detail zug_leer zug_rot zug_gelb zug_gruen zug_blau zug_violett (Bemerkung, wenn das Bild davon viel hat), handel_angebot (enthält `{preis}`), handel_ja, handel_nein, handel_beleidigt, handel_billiger (man gibt es günstiger), handel_geschenk, handel_zuarm, vorbei (im Vorbeigehen, kurz), betteln (sieht einen betteln), regen.
Auftragswünsche nutzen Merkmal-Namen: dunkel hell bunt ruhig wild warm kalt detail leer flaechig rot orange gelb gruen blau violett symmetrie kontrast.

## Regeln für alle, die mitbauen
- Nur die eigenen Dateien anfassen. Die Header sind der Vertrag: öffentliche Namen und Signaturen bleiben. Private Teile dürfen ergänzt werden. Fehlt etwas im Fundament (core, Renderer, Shader, Sdf), nicht selbst ändern, sondern im Abschlussbericht nennen.
- Eigener Bauordner: `cmake -S . -B build/<name> -G "Visual Studio 17 2022" -A x64`, dann `cmake --build build/<name> --config Release --target <ziel> -- -m -v:q -nologo` (Git Bash: `-m`, nicht `/m`). Kein git, keine Downloads, kein Python (nicht installiert).
- Keine Warnungen bei /W4 im eigenen Code. Keine sichtbaren Fenster, kein Ton aus den Lautsprechern beim Testen.
- Bilder ansehen: Vorschau (`gfx/Vorschau.h`) speichert PNG nach `vorschau/`, dann mit dem Read-Werkzeug wirklich anschauen und verbessern, bis es gut aussieht.
