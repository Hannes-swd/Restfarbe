// Zufaellige kleine Zwischenfaelle auf der Strasse: jemand ruft um Hilfe, du packst kurz mit an. Wer vorbeigeht, verpasst nur eine Gelegenheit.
#include "game/Spiel.h"

static std::string euro(int c) { char t[32]; std::snprintf(t, sizeof t, "%d,%02d €", c / 100, c % 100); return t; }

const std::vector<Zwischenfall>& zwischenfaelle() {
    static const std::vector<Zwischenfall> Z = {      // wer Ich ist, liegt einfach am Weg
        { Wer::Nilay, "fangen", "Der Wind! Meine ganze Wäsche fliegt weg!", "Wäsche fangen", "Fang die Wäsche, bevor sie im Dreck landet", "Alles da. Sogar die einzelne Socke!", "Na gut. Dann wasche ich eben noch mal.", 250, 0, 9, 17 },
        { Wer::Adomeit, "entwirren", "Der Hund ist dreimal um mich herumgelaufen. Ich komme nicht mehr weg.", "Hundeleine entwirren", "Herr Adomeit steckt in der Leine fest", "Danke. Er hat dabei die ganze Zeit gewedelt.", "Dann stehe ich eben noch ein bisschen.", 100, 0, 7.5f, 20 },
        { Wer::Brzoska, "giessen", "Die Suppe muss in die Teller, und meine Hand zittert heute so.", "Suppe einschenken", "Schenk die Suppe bis zum Strich ein", "Kein Tropfen daneben. Einer davon ist für dich.", "Dann warten wir, bis die Hand wieder ruhig ist.", 0, 1, 11, 20 },
        { Wer::Tomek, "stapeln", "Fünf Kisten, ein Stapel. Allein fällt mir der immer um.", "Kisten stapeln", "Tomeks Kisten sollen aufeinander", "Steht. Jetzt bloß nicht niesen.", "Dann bleiben sie nebeneinander. Auch gut.", 300, 0, 8, 19 },
        { Wer::Wuttke, "wellen", "Mein Funkgerät rauscht. Ich höre nur noch einen Schlagersender.", "Funkgerät einstellen", "Such den richtigen Sender", "Ich höre wieder alles! Leider auch die Kollegen.", "Dann eben Schlager. Die ganze Schicht.", 350, 0, 9, 20.5f },
        { Wer::Kiki, "merken", "Ich habe ein Geheimzeichen erfunden! Kannst du dir das merken?", "Geheimzeichen lernen", "Merk dir, welche Lampe wann leuchtet", "Jetzt sind wir zu zweit. Nicht verraten!", "Es ist auch sehr geheim.", 0, 0, 9, 20 },
        { Wer::Juri, "schrauben", "Mein Lenker dreht sich, aber das Rad fährt geradeaus!", "Lenker festschrauben", "Juris Lenker ist locker", "Jetzt fährt es dahin, wo ich will. Meistens.", "Dann fahre ich heute nur geradeaus.", 50, 0, 9, 19 },
        { Wer::Sandmann, "puzzle", "Der Wind hat mir einen Plan zerrissen. Es gibt nur diesen einen.", "Plan zusammensetzen", "Setz den Plan wieder zusammen", "Sie haben ruhige Hände. Hier, für die Mühe.", "Dann zeichne ich ihn heute Nacht neu.", 600, 0, 9, 18 },
        { Wer::Nilay, "sortieren", "Die Knopfdose ist mir runtergefallen. Alle Farben durcheinander!", "Knöpfe sortieren", "Nilays Knöpfe nach Farbe ordnen", "Rot bei Rot. Ich könnte weinen vor Glück.", "Dann nähe ich heute eben bunt.", 200, 0, 9, 19 },
        { Wer::Adomeit, "naehen", "Mir ist der Mantel aufgerissen. Am Rücken, wo ich nicht hinkomme.", "Mantel nähen", "Herrn Adomeits Mantel flicken", "Hält besser als der Rest vom Mantel.", "Dann lüfte ich eben.", 100, 0, 8, 20 },
        { Wer::Tomek, "wellen", "Ich habe ein altes Radio gefunden. Es spricht, aber nur Rauschen.", "Radio einstellen", "Bring Tomeks Radio zum Spielen", "Musik! Aus dem Müll! Hörst du das?", "Dann bleibt es ein sehr schwerer Briefbeschwerer.", 200, 0, 9, 20 },
        { Wer::Brzoska, "entwirren", "Meine Wolle! Die Katze war schneller als ich.", "Wolle entwirren", "Frau Brzoskas Wolle ist ein einziger Knoten", "Daraus wird ein Schal. Für wen, sage ich nicht.", "Dann wird es ein sehr knotiger Schal.", 150, 0, 9, 19 },
        { Wer::Juri, "merken", "Ich kann ein Lied auf vier Flaschen spielen. Mach mal nach!", "Lied nachspielen", "Spiel Juris Flaschenlied nach", "Du kannst es! Jetzt sind wir eine Band.", "Ist auch echt schwer. Ich habe eine Woche geübt.", 0, 0, 10, 20 },
        { Wer::Kiki, "stapeln", "Ich baue einen Turm bis zum Dach! Mir fehlen nur noch fünf Kisten.", "Turm bauen", "Kikis Turm soll bis zum Dach", "So hoch! Ich kann fast das Dach sehen!", "Dann wird es ein Haus. Ein flaches.", 0, 0, 9, 19 },
        { Wer::Ich, "puzzle", "Hier liegt etwas Zerrissenes.", "Papierfetzen aufheben", "Was war das mal? Setz es zusammen", "Unter dem letzten Fetzen klebte Geld.", "", 180, 0, 7.5f, 21 },
        { Wer::Ich, "tasten", "Im Gully glitzert etwas.", "In den Gully greifen", "Da unten blinkt etwas. Greif danach", "Drei Münzen und eine kalte Hand.", "", 240, 0, 7.5f, 21 },
    };
    return Z;
}

void Spiel::zufallStart(int i) {
    const Zwischenfall& z = zwischenfaelle()[size_t(i)]; zufall = i; zufallUhr = 75; var.add("zf_heute", 1); var.set("zf_" + std::to_string(i), tag);
    if (z.wer == Wer::Ich) { zufallX = ich.pos.x + (ich.yaw >= 0 ? 6.5f : -6.5f); if (zufallX < Viertel::minX() + 3 || zufallX > Viertel::maxX() - 3) zufallX = ich.pos.x * 2 - zufallX; ereignisse.push_back({ Ereignis::Hinweis, z.ruf, 0, 0 }); return; }
    Person& p = leute[int(z.wer)]; zufallX = p.pos.x; p.blase = z.ruf; p.blaseZeit = 9; ereignisse.push_back({ Ereignis::Hinweis, std::string(profil(z.wer).name) + " braucht kurz Hilfe.", int(z.wer), 0 });
}

void Spiel::zufallTick(float dt) {
    if (zufallTag_ != tag) { zufallTag_ = tag; zufall = -1; zufallPause_ = 60 + 240 * rng_.f(); if (var.get("zf_tag") != tag) { var.set("zf_tag", tag); var.set("zf_heute", 0); } }
    if (zufall >= 0) {
        const Zwischenfall& z = zwischenfaelle()[size_t(zufall)]; bool weg = (zufallUhr -= dt) < 0 || raum() != Raum::Strasse || std::abs(ich.pos.x - zufallX) > 26 || stunde > z.bis + .8f;
        if (z.wer != Wer::Ich) { Person& p = leute[int(z.wer)]; weg |= !p.da || p.raum || p.modus != Person::Plan || p.inSzene; zufallX = p.pos.x; if (!weg && p.blase.empty() && std::abs(ich.pos.x - zufallX) < 9 && int(zufallUhr) % 16 == 0) { p.blase = z.ruf; p.blaseZeit = 7; } }
        if (weg) { zufall = -1; zufallPause_ = 140 + 160 * rng_.f(); } return;
    }
    if (raum() != Raum::Strasse || ich.versteckt || bettelt || spannung() > .05f || var.get("zf_heute") >= int(hashU(seed_ * 17u + uint32_t(tag) * 211u) % 3u) || verschnaufen() || (zufallPause_ -= dt) > 0) return;
    std::vector<int> k; const auto& Z = zwischenfaelle(); for (int i = 0; i < int(Z.size()); i++) {
        const Zwischenfall& z = Z[size_t(i)]; const int vor = var.get("zf_" + std::to_string(i)); if (stunde < z.von || stunde > z.bis || (vor && tag - vor < 5)) continue; if (z.wer == Wer::Ich) { k.push_back(i); continue; }
        const Person& p = leute[int(z.wer)]; const float d = std::abs(p.pos.x - ich.pos.x); if (!kennt(z.wer) || gegangen(z.wer) || !p.da || p.raum || p.modus != Person::Plan || p.inSzene || p.hoch > 0 || !p.blase.empty() || d < 1.5f || d > 11 || vertrauen(z.wer) < -15 || schwererTag(z.wer) || lust(z.wer) != Lust::Nichts || regen > .5f) continue; k.push_back(i); k.push_back(i); k.push_back(i);      // Leute sind schoener als Fundsachen
    }
    if (k.empty()) { zufallPause_ = 4; return; } zufallStart(k[size_t(rng_.i(int(k.size())))]);
}

void Spiel::zufallFertig(bool gut) {
    if (zufall < 0) return; const Zwischenfall& z = zwischenfaelle()[size_t(zufall)]; zufall = -1; zufallPause_ = 150 + 200 * rng_.f(); erlebt(Wer::Ich); stunde = std::min(24.4f, stunde + .25f);
    if (z.wer != Wer::Ich) { Person& p = leute[int(z.wer)]; p.blase = gut ? z.dank : z.pech; p.blaseZeit = 6; if (gut) { p.miene = Miene::Froh; vertrauenPlus(z.wer, 2); } }
    if (!gut) return; var.add("zf_gut", 1); if (z.wer == Wer::Ich) ereignisse.push_back({ Ereignis::Hinweis, z.dank, 0, 0 });
    if (z.lohn) { gib(z.lohn); ereignisse.push_back({ Ereignis::Hinweis, "Du bekommst " + euro(z.lohn) + ".", int(z.wer), 0 }); } if (z.suppe && !satt) { satt = true; hunger = 0; var.set("gegessen", 1); ereignisse.push_back({ Ereignis::Hinweis, "Du bist satt.", int(z.wer), 0 }); }
    setzeVars();
}
