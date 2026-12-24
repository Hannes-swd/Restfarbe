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
