# RESTFARBE, Etappe 2. Ergänzt BAUPLAN.md (den zuerst lesen, alle Regeln dort gelten weiter)
Der Spieler hat Version 1 stundenlang gespielt und liebt sie. Kritik, die hier behoben wird: Texte zu kompliziert; man weiß oft nicht, worum es geht und was eine Antwort bewirkt; man hilft nur mit einem Klick statt etwas zu tun; Leute reden über Dinge, die man nicht sieht; Bild soll in der Küche hängen, hängt aber draußen; alles fühlt sich eingesperrt an (keine Innenräume); kein Fortschritt; keine durchgehende Geschichte. Der Zeichenstil gefällt und bleibt.

## Räume (src/world/Raum.h), x-Bereiche
| Raum | id | x0..x1 | Tür innen | Tür Straße | Zone |
|---|---|---|---|---|---|
| Brzoskas Küche | kueche | 200..210 | 200.8 | -27 | 1 |
| Waschraum | waschraum | 240..252 | 240.8 | -5 | 2 |
| Tomeks Werkstatt | werkstatt | 280..291 | 280.8 | 41.5 | 4 |
| Pförtnerhaus | pforte | 320..328 | 320.8 | 25 | 3 |
| Halle Rot im Farbwerk | halle | 360..380 | 360.8 | 20 | 3 |
| Hinterhof vom Mietshaus | hof | 400..416 | 400.8 | -17.5 | 1 |
| Halle 9 | halle9 | 440..454 | 440.8 | 70 | 5 |
| Dein Atelier (Bogen 18) | atelier | 480..492 | 480.8 | -40.8 | 7 |
Begehbar z -1.2..1.2, Rückwand bei z=-3.0, Boden y=0, Decke 3.2 m (Halle 7 m, Hof offen).

## Gegenstände (ids)
brief suppe foto brille klinke schraube horn schluessel uhr quittung spraydose mietvertrag kanne kopfhoerer fahrrad kronkorken nagel visitenkarte plakat muetze jacke mantel hut lichterkette schild palette kreide mischkreide papier pinsel radierer geld lampe staffelei regal ofen sofa bauplan kassette teller wagenrad wasserhahn hundeleine

## Neues im Dialogformat
- `* Antworttext [kurzer Hinweis]` : der Hinweis in eckigen Klammern steht klein darunter und sagt, was passiert ("kostet 2 €", "sie wird sauer", "du hilfst ihr"). Pflicht, sobald eine Wahl Geld, Zeit, Vertrauen in größerem Umfang oder die Geschichte ändert.
- `! thema Text` : steht oben im Gespräch und sagt in höchstens 6 Wörtern, worum es geht ("Der Brief vom Vermieter"). Am Anfang jedes Geschichten-Knotens.
- `! ding <id>` : die Person hat das Ding in der Hand und es wird groß gezeigt, bis `! ding weg` oder Gesprächsende. IMMER, wenn jemand von einem Ding erzählt, das er dabei hat oder dir hinhält.
- `! bekommen <id>` : du bekommst es (großer Moment auf dem Bildschirm, setzt Variable `ding_<id>`=1). `! geben <id>` : du gibst es ab (setzt 0).
- `! handgriff <art> <Text>` : du tust es selbst (kleines Mausspiel, 10 bis 20 Sekunden). ergebnis 1 geschafft, 0 abgebrochen. Arten: `schrauben` (festdrehen), `wischen` (Schmutz wegreiben), `sortieren` (Dinge nach Farbe ordnen), `naehen` (Stiche auf einer Linie), `tasten` (im Dunkeln etwas finden), `takt` (im richtigen Moment drücken: Hebel, Pumpe, Sirene). Der Text sagt, was man tut ("Schraub die Klinke fest"). IMMER, wenn man jemandem praktisch hilft.
- `! rein <raum>` : ihr geht zusammen in den Raum und redet dort weiter. `! raus` : zurück auf die Straße.
- Hinbringen statt Klicken: Hilft man, indem man etwas zu jemand anderem bringt, bekommt man das Ding (`! bekommen x`), geht selbst hin, und erst dessen Dialog (`wenn ding_x -> uebergabe`) löst es ein (`! geben x`).

## Geschichte
Variable `kapitel` 1..7 (nur lesen): 1 Kohle und Kalk, 2 Neun Klingeln (Leute kennenlernen, Brzoskas Brief), 3 Vier Räder (Wagen), 4 Eigene Wände (Atelier in Bogen 18), 5 Wem gehört die Farbe (Sandmann will das Farbwerk abreißen), 6 je nach Entscheidung, 7 Der erste Abend (Ausstellung). Variable `weg`: 0 offen, 1 mit den Nachbarn das Werk behalten, 2 mit Sandmann (Galerie, Geld), 3 mit der Nachtschicht (heimlich, wild). `runde`: 0 erstes Spiel, sonst wie oft schon durchgespielt. `dreh` 1..3: Variante dieses Spiels.
Personendialoge reagieren kurz auf `weg` und `kapitel>=5` (je Person 1 bis 2 neue Knoten: was sie von der Entscheidung hält, einmalig).
Bei `dreh==2` und `dreh==3` läuft die eigene Hauptgeschichte jeder Person an EINER wichtigen Stelle anders (anderer Grund, andere Reihenfolge, anderer Ausgang), damit ein zweites Spiel neu ist.

## Sprache (wichtigster Punkt)
Einfach! Der Spieler liest nicht gern lange Texte. Kurze Hauptsätze, höchstens 12 Wörter je Satz, höchstens 2 Sätze je Zeile, höchstens 110 Zeichen. Alltagswörter. Zuerst sagen, was los ist und was die Person will, dann erst der Witz. Keine Rätselsätze, keine Anspielungen, die man nur mit Vorwissen versteht, kein Wortspiel, das die Aussage ersetzt. Jede Person bleibt trotzdem unverwechselbar (Eigenheit in einem Wort oder einer Angewohnheit, nicht in verschachtelten Sätzen). Antworten sagen klar, was man tut. Nie mehr als 4 Antworten. Keine Einsilbigkeit überall: ehrlich, warm, komisch darf es bleiben.

## Genauer: Kapitel, Ziele und wer was setzt
Das SPIEL (nicht die Dialoge) prüft die Ziele und setzt `kapitel`. Vorhandene Spielstände springen weiter, also nie voraussetzen, dass jemand einen Kapiteltext gesehen hat.
| Kap. | Name | Ziele (stehen im Spiel oben) |
|---|---|---|
| 1 | Kohle und Kalk | Ein Bild malen, ein Bild verkaufen, etwas essen |
| 2 | Neun Klingeln | Mit 4 Leuten reden, jemandem mit den Händen helfen (Handgriff), Frau Brzoska in der Küche besuchen |
| 3 | Vier Räder | Wagen von Tomek (180 €), 3 Bilder am Wagen verkaufen |
| 4 | Eigene Wände | Bogen 18 mieten (250 €, macht das Spiel am Tor des Bogens), 2 Sachen für das Atelier kaufen, eine Farbe mischen |
| 5 | Wem gehört die Farbe | Adomeit, Brzoska und Sandmann nach dem Werk fragen (Variablen `werk_adomeit`, `werk_brzoska`, `werk_sandmann` = 1, setzen die Personendialoge), dann abends ab 19 Uhr in den Hinterhof: Versammlung, Entscheidung |
| 6 | Weg 1 "Offene Tore" / Weg 2 "Ein guter Preis" / Weg 3 "Nachtfarbe" | 1: vier Leute ins Boot holen (`dabei_<person>`=1, setzen die Personendialoge), Halle Rot aufräumen (300 € und Handgriffe). 2: Sandmann 3 gute Bilder verkaufen, Samtjacke tragen. 3: in drei Nächten je eine Wand malen (Spiel), Kiki und Wuttke dabei haben |
| 7 | Der erste Abend | 6 Bilder in Halle Rot aufhängen, dann abends ab 18 Uhr die Tür öffnen: Ausstellung, Ende. Danach geht das Spiel frei weiter |
Hintergrund der Geschichte: Das Farbwerk machte Farbe für das ganze Land. Beim Zumachen vor neun Jahren wurde Unterwerk grau. Unter Halle Rot steht noch der letzte Kessel (die "Restfarbe"). Adomeit bewacht ihn, ohne dass es jemand weiß. Sandmann will die Halle abreißen und Wohnungen bauen; bei ihr steckt mehr dahinter (ihr eigener Dialog). Brzoska hat dort 31 Jahre gearbeitet. Die Hauptfigur kam mit nichts an.
`dreh` ändert, wer den Kessel zuerst verrät und was er bedeutet: 1 Adomeit gibt ihn zu; 2 Juri und Kiki haben ihn gefunden; 3 Frau Brzoska hat damals selbst den Hahn zugedreht und schämt sich.
Weitere Spielvariablen (nur lesen): `atelier` (1 gemietet), `war_<raum>` (Raum betreten), `ding_<id>`, `abend_fertig` (1 nach dem Ende).
`! blick <x>` Kamera schaut zu dieser Stelle der Straße (für Erzähler und Einleitung), `! blick zurueck`. `! weg 1|2|3` nur in geschichte.txt. `! zeit n` lässt n Stunden vergehen.

## Szenen (data/dialoge/szenen.txt)
`@szene knoten ort von bis bedingung wer,wer` : ort ist eine Raum-id oder ein x auf der Straße, bedingung ohne Leerzeichen ("immer" wenn keine, `&` erlaubt). Das Spiel stellt die Leute zu dieser Uhrzeit dorthin; kommt man dazu, läuft der Knoten EINMAL. Kleine beobachtete Momente, 4 bis 9 Zeilen, meist mit einer Wahl (zusehen, dazusetzen, gehen).
In geschichte.txt und szenen.txt dürfen alle Personen im selben Knoten sprechen.

## Prüfen
`./build/werkzeug/dialog_test.exe` (etwa 20 s, liest data/dialoge direkt, muss nicht gebaut werden) meldet Fehler mit Datei und Zeile. Zeigt es Fehler aus fremden Dateien: ignorieren. `--lesen <person> 5` und `--leben <person> 7` zum Mitlesen. Bestehender `@auftrag`-Lohn bleibt gleich (Test prüft ihn), ebenso alle Variablennamen, die andere Dateien lesen.
Nur die eigene Datei ändern. Nichts in C:\Users\hanne\Restfarbe anfassen. Kein Git, keine Downloads.

## Nähe
`data/dialoge/naehe.txt` und `src/game/Naehe.cpp`: Zeit miteinander ohne Auftrag und Geld. Knoten `n_<wer>_1..3`, danach `r_<wer>`; `s_<wer>` an schlechten Tagen (Variable `schwer`); `b_<wer>` ist ein Besuch am Feuer (@szene). `! erinnerung <wer>` lässt den Spieler malen: ergebnis 0 nichts, 1 gemalt, 2 genau getroffen.

## Der lange Schluss (Kapitel 8 bis 10, neun Enden)
- Texte: `data/dialoge/schluss.txt`. Regeln: `src/game/Ende.cpp`. Karten: `src/ui/AppEnde.cpp`. Nach `abend_fertig` geht es mit Kapitel 8 weiter, ab da fällt Schnee.
- 8: reden, 5x Holz (eins am Tag), Frostnacht im Atelier (`frost` 1 alle rein, 2 gegen Geld, 3 Tür zu). 9: Brief zeigen, am vierten Abend `entschluss` 1 bleiben, 2 gehen. 10: letztes Bild, drei Tage, Hinterhof ab 19 Uhr.
- `endeNummer()` entscheidet nach `freund` (Vertrauen und gemeinsame Zeit), `verletzt`, `gegangen` und `sorry_<wer>`. `verletzt` lässt sich ab Kapitel 8 mit „Dich entschuldigen“ gutmachen.
- Gesehene Enden stehen in `enden.txt` neben dem Spielstand und bleiben über Durchgänge erhalten. Gespeichert wird vor dem letzten Abend.
- Testspieler: `setze bot_art` 1 nett, 2 gemein, 3 schenkt niemandem Zeit; `setze bot_geht 1` verlässt Unterwerk. Skripte weg1 bis weg4.

## Malaufgaben (echte Flächen bemalen)
- `src/game/Malorte.cpp`: acht Flächen mit Ort, Maß, Kapitel und Wunsch. Texte in `data/dialoge/malen.txt` (`bitte_`, `fertig_`, `danach_`). Immer nur eine offene Bitte, höchstens eine am Tag. Sie halten kein Kapitel auf.
- Das Werk hat `status Wand` und `an = 10 + Nummer`. Pixel 255 0 255 heißen "hier liegt keine Farbe" und werden durchsichtig.
- Testskript `malorte.txt` bemalt alle acht: `malort <nr> <demo>`, `malortfertig`.

## Stil, Leben ohne dich, Ton, bemalte Sachen, Innenstadt
- `src/game/Stil.cpp`: misst aus den letzten 10 Bildern, was typisch ist (`stil_da`). Danach Kikis Nachmalerei (`kiki_kopie`) und Pohls Fälschungen (`faelschung`).
- `src/game/Leben.cpp`: fünf Paare (`bz_<nr>` 1 läuft, 2 gut, 3 schlecht; `bz_h_<nr>` Hilfe oder Störung). Immer nur eins zugleich. Tabelle `extras()` = wer wann von sich aus ein Gespräch hat, Texte in `data/dialoge/leben.txt`. `nochmal = 1` heißt: kommt morgen wieder.
- `src/world/Topf.*`, `src/game/Handwerk.cpp`, `src/ui/AppHandwerk.cpp`: Töpferscheibe (`scheibe`, in Tomeks Werkstatt), vier Wünsche (`ton_<wer>` 1 zugesagt, 2 gebrannt, 3 abgegeben), Bemalen mit `! bemalen <ding>` (`sache_<ding>` 1 bis 3).
- `src/game/Stadt.cpp`, `src/world/Raum_Stadt.cpp`: Raum `stadt`, x 560..600, Zone 6. Vogt, Quint, Pohl (`src/people/Entwurf3.cpp`) zählen nicht für die Enden.
- Testskripte `neues.txt`, `bemalen.txt`, `alltag.txt`. Befehle: `stadt`, `extra <knoten>`, `toepfern`, `topfdemo <0..4>`, `topffertig`, `bemalen <ding>`, `maledemo`, `bemalenfertig`, `kennt <id>`.

## Malplatz
- `src/ui/AppMalen.cpp`: Bildschirm zum Malen. `malfeld` macht aus der Maus eine Hand (Ruhige Hand, Druck aus Tempo), dazu Lupe, gerade Linie (Umschalt), Fläche umranden und füllen, Farbe aufnehmen (Rechtsklick).
- `Leinwand`: `Werkzeug::Feder` (Nr. 5, immer da), `gerade()`, `fuellen()` (zählt als ein Strich), `wieder()`. Ob ein Werkzeug Farbe aufträgt, sagt `maltFarbe()`.
- `Auge.cpp`: Linienzeichnungen zählen, wenn viele ruhige Striche Formen umschließen. Testskript `werkzeug.txt`; Skriptbefehle `bogen x y rx ry t`, `drueck <taste> 0/1`, `rad`, `rechts x y`.

## Kamera
- `var kamera` = 1 nach dem Kauf am Automaten (15 €). Taste K in der Welt. Dateien: `AppKamera.cpp`, `art/Foto.*` (Filter, Zuschneiden, Umrisse), `gfx/PngLesen.cpp` (eigener Leser, auch für fremde PNG).
- Fotos liegen als `foto_001.png` ... im Speicherordner unter `fotos`. Bearbeiten legt immer eine neue Datei an. Eigene PNG in diesem Ordner erscheinen im Album.
- Beim Malen ist die Vorlage nur Anzeige (`vorlageZeigen`), sie zählt nie zum Bild und nie zur Wertung.
- Skriptbefehle: `kamera`, `zoomfoto <zoom> <x> <y>`, `album`.

## Mitmach-Spiele und Zufälle
- Neue Arten für `! handgriff`: `entwirren`, `giessen`, `fangen`, `stapeln`, `wellen`, `puzzle`, `merken` (`AppSpiele.cpp`). Prüfen: `hgspiel <art> <nr>`, `hgbot`, `hgstand`.
- `game/Zufall.cpp`: Liste `zwischenfaelle()`. Höchstens 4 am Tag, derselbe frühestens nach 5 Tagen, nur auf der Straße und nie bei Gefahr. `zf_<nr>` = letzter Tag, `zf_gut` = wie oft geholfen. Skript: `zufall <nr>`.

## Zwei Leute, eine Wand
- `malorte()` ab `MAL_EINZEL`: `gegen` und `wunsch2` sind die zweite Person. Zustand nur in Variablen: `st<k>` (1 läuft, 2 bemalt), `st<k>_a/_b` (1 angehört, 2 versprochen), `st<k>_ok_a/_ok_b`, `st<k>_gut`.
- Gespräche in `malen.txt`: `st<k>_erst`, `_zweit`, `_fertig`, `_da_a`, `_da_b`. Zu jedem Streit gibt es eine Lösung für beide. Herr Adomeits Wunsch misst den unbemalten Teil der Wand.

## Zum Merken (Merken.cpp, Gespräche in leben.txt)
- `lf_` Lieblingsfarbe, `lk_` Kleinigkeit, `gi_` Abstand zum besonderen Tag: je Durchgang fest. `laune_` entscheidet jeden Morgen, wer Lust auf eine Frage hat.
- `farbFreude()` wird bei allem gerufen, was jemand bekommt (Bild, Wand, Sache, Ton, Porträt). Das Skizzenbuch verrät die Antwort mit Absicht nicht.

## Stimmung der Welt
- `Spiel::laune` (-1 trist bis +1 lebendig) folgt `launeZiel()`: Vertrauen aller Bekannten, Kapitel, Zahl der Wütenden. `wuetend(w)` = Vertrauen unter -25 oder verletzt.
- `App::weltBlick` macht daraus zusammen mit der Uhrzeit Sättigung, Helligkeit, Rand und Farbton (`Blick`, `shaders/post.frag`).
- `src/game/Tiere.cpp`: Dachs (ab 21:20), Katze, Tauben, Reiher (7 bis 10:30), dazu jede Nacht ab 21:50 genau eine von drei Nachtgestalten. Ihre Gespräche heißen `ng_<id><1..4>` in `leben.txt`.
- `src/ui/AppLeben.cpp`: Zeichnet Tiere, Fledermäuse, Krähen, Wimpel, Blumen, Atem und Käfig. `lagenKleidung` entscheidet über Schirm, Schal, Papierblume und Leuchtstreifen.
- Prüfskripte: `tests/skripte/laune_gut.txt`, `laune_boese.txt`, `nachts.txt`; Bilder von vorn: `figuren_probe lagen`, `figuren_probe nachtvolk`; Skriptbefehl `regen <0..1>`.

## Ton (Ausbau)
- `Umgebung` kennt jetzt auch `laune`, `schnee`, `stadt`, `innen`, `uhr`, `radio`, `naeh`, `menge`, `fest`. Neue Felder: in `Ton.h` anlegen und in `felder()` (Ton.cpp) anhaengen, `NU` erhoehen.
- Musik: 8 Motive, je Lage zwei Strophen (LIED 0..4 und 5..9), fuenfte Lage = Innenstadt (`klanglage`). Wut: Nachtleiter, langsamer, hoechstens zwei Mitspieler. `fest`: alle spielen, auch wenn man sie noch nicht kennt.
- Umwelt: alles Draussen geht zuerst in `aussen` und klingt bei `innen` dumpf. Dazu Wind, Grille, Kauz, Stimmengewirr, Uhr, Radio, Naehmaschine.
- Schritte: `Boden` Stein, Nass, Schnee, Holz; auch die Leute im Bild haben Schritte. Auswahl und Tiergeraeusche in `App::geraeuscheUmDich`.
- Pruefung: `ton_probe --bilder` misst alles und schreibt WAV und Spektren nach `vorschau/`.

## Bemalen (neu) und gemeinsame Zeit ohne Knopf
- `Malgeo` (world/Topf.h, Malgeo.cpp): eine bemalbare Sache mit benannten Teilen. `Modell::teil("Name", glanz)` setzt beim Bauen die Grenzen; ohne Namen laesst sich etwas nicht bemalen (Dampf, Suppe). `Topf::roh()` hat Außen, Rand, Innen.
- `tupfe` zerschneidet Striche an der Pinselkante. `Tupfer.teil` = nur dieses Teil (-1: alle), `r <= 0` = ganzes Teil, `f.x < 0` = abwischen. Gespeichert als achte Zahl in `tupf`; alte Staende ohne sie gelten als -1.
- AppHandwerk: freie Drehung `hwRot_` (daneben ziehen, rechts ziehen, WASD), Rad = Lupe, Treffer per Strahl, Z = zurueck. Die Note kommt aus `Malgeo::anteil` (bemalte Flaeche), nicht aus der Zahl der Tupfer.
- Zeit miteinander hat keinen Knopf. `warm_<id>` steigt mit Gespraechen und erledigten Sachen, faellt bei Streit auf 0. Ab 5 bleibt die Person nach dem Reden von selbst (`Spiel::gemeinsam`, `App::bleibNoch`). An schlechten Tagen fuehrt Reden direkt dorthin.

## Skizzenbuch "Leute" und Atelier schmuecken
- `seiteFaeden`: vier Gruppen nach Orten, Beziehungen nur bei der Person, die man anschaut.
- `Deko` (game/Deko.cpp, ui/AppDeko.cpp): Bild, Topf oder Foto im Atelier, frei platziert. `var deko_an` = 1 schaltet das automatische Aufhaengen ab. Toepfe stehen auf Boden, Regal oder eigenem Wandbrett. Stehende Toepfe zaehlen nicht zum Verkauf. Fotos werden nur mit Dateinamen gespeichert.

## Tueren (game/Tueren.cpp, ui/AppTueren.cpp)
- `starteGang`/`gangTick`: Person geht sichtbar durch eine Tuer, aber nur wenn der Spieler sie sehen kann (`zuSehen`), sonst sofort. `gangZu`: Raum, 0 Strasse, -1 weg, -2 bleibt.
- Spieler: `App::starteGang(Raum)` ersetzt den direkten Aufruf von `geheIn`; beim Testspieler (`bot_`) ohne Szene.
- `tuerblatt` = Tueren auf der Strasse. Neue Raeume brauchen dort einen Eintrag.
- Wer das Viertel verlaesst, laeuft bis x 95 aus dem Bild.

## Stadtplan (game/Plan.cpp, ui/AppPlan.cpp, world/Planschild.cpp)
- Drei Schilder bei `PLAN_X`. `planZiele()` sagt zu jedem offenen Ziel, wo es auf der Strasse liegt. Neue Kapitelziele brauchen dort einen Fall.

## Ruhe (game/Ruhe.cpp)
- `dranMorgen()` lost morgens 2 bis 3 Leute aus. Nur sie haben etwas, und nur eine Sache (`lust()`): Geschichte, Bitte oder gemeinsame Zeit. Danach `erlebt()`.
- Neues, womit jemand auf dich zukommt, muss durch `lust()`; was von selbst startet, durch `verschnaufen()`. Bestelltes abgeben und Kapitelziele gehen immer.
- Gespraeche: `ruhig_<name>==1` fuehrt im @einstieg zu plausch.

## Basteln, Graffiti, Tagebuch, Atelierleben
- `Collage` (art/Collage.*, ui/AppCollage.cpp): Teile ausschneiden, legen, mit `colKleben` fest auf die Leinwand. Braucht `schere`. Graffiti: game/Graffiti.cpp, Werk.an = 1000 + (x + 60) * 10, braucht `spray`.
- `erlebnis(was, zahl, text)` merkt sich den Tag, `Tagebuch.cpp` macht abends hoechstens drei Saetze daraus.
- Besuch, Ausstellung, Lehren: game/Atelierleben.cpp, Texte in neues.txt.

## Innenstadt mit Raeumen (game/Stadt.cpp, world/Raum_Stadtinnen.cpp)
- Raum::Kaufhaus und Raum::Kopierladen haengen an der Stadt. `draussenVor(raum)` sagt, wohin die Tuer fuehrt; `inStadt(raum)` = Stadt oder einer der beiden Raeume.
- `stadtLeute`: jede Person hat ein Ziel (Raum, x, da). Wechsel immer durch eine Tuer, wenn man zusieht.
- Geschichte `kh`: 1 erzaehlt, 2 Plan, 3 bereit, 5 gerettet, 6 zu. Schalter der Geschichte heissen `kf_...`, denn `kh_<person>` ist der taegliche Einkaufszaehler.

## Rivalin und Projekte (game/Rivale.cpp, world/Projekte.cpp)
- `mara`: 1 Konkurrenz, 2 zusammen, 3 Streit. Ab Kapitel 4 mit Wagen, etwa jeden dritten Tag (`maraTag`). `zuMara` lenkt Kundschaft um.
- `projekte()`: vier Sachen fuers Viertel, `pj_<id>` = Tag des Baus. Gezeichnet in Projekte.cpp, auch das Licht.
- Mitmach-Spiele: `hg_<art>` zaehlt, alle drei Mal eine Stufe schwerer (hoechstens 3), je Stufe 50 Cent mehr.

## Icon
- Gemalt in PhotoCraft: `icon/Restfarbe-Icon.psd`, exportiert als PNG. `icon/icon_bauen.ps1` macht daraus alle Groessen und `Restfarbe.ico`. Die Ressource heisst GLFW_ICON, dann nimmt GLFW sie auch fuer das Fenster.

## Steam-Bilder und Filmkamera
`steam/quellen/*.sh` nehmen Banner, Screenshots und Trailer mit dem Spiel selbst auf. Dafür gibt es nur in Testskripten die Befehle `ui`, `still`, `kam`, `pose`, `leer`, `maske`, `titel`, `titelweiss`, `grund`, `schrift`, `maltakt` (App::befehl, Zustand in `film_`) und `film`, `dreh`, `filmende` (main.cpp, Bild und Ton gehen an ffmpeg, Pfad in `RESTFARBE_FFMPEG`). Im normalen Spiel ist `film_` immer aus.

## Sprachen (core/Sprache.*, data/sprache/englisch.txt)
- Im Code und in den Dialogen steht nur Deutsch. `Ui::text`, `knopf` und die Dialoge übersetzen erst beim Anzeigen mit `tr()`. Spielstände sind deshalb in jeder Sprache gleich.
- Neuer Text: Zeile `D Deutsch` und darunter `E Englisch` in `data/sprache/englisch.txt`. `{}` steht für eingesetzte Wörter, `{n}` für eine Zahl, `{1} {2}` im Englischen für eine andere Reihenfolge. Geld wird von selbst umgestellt.
- `dialog_test` meldet jeden Text, jeden Titel (`! thema`) und jeden Handgriff ohne englische Zeile.
- `RESTFARBE_SPRACHE=en` erzwingt die Sprache, `RESTFARBE_TRLOG=datei` schreibt alles auf, was beim Spielen noch deutsch war.
- Schilder in der Welt werden beim Start gebaut (`trFest`), sie wechseln erst nach einem Neustart.
