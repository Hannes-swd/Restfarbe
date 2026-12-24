// Tueren: niemand erscheint oder verschwindet einfach. Tuer auf, durchgehen, Tuer zu.
#include "game/Spiel.h"

// Wo man im Tuerrahmen steht. Hof und Stadt haben keine Tuer von innen, da geht man links aus dem Bild
vec3 tuerSchwelle(Raum r, bool innen) {
    const RaumInfo& i = raumInfo(r); if (innen) return i.draussen ? vec3(i.x0 - 1.9f, 0, -.4f) : vec3(i.tuerX, 0, -2.68f);
    if (r == Raum::Stadt) return { 93.f, 0, -.6f }; const Tuerblatt t = tuerblatt(r); return { t.x, t.y, t.z + .30f };
}
Tuerblatt tuerblatt(Raum r) {      // die Tuer auf der Strasse: Mitte, Schwelle, Wand, halbe Breite, Hoehe, Farben, immer zeichnen
    switch (r) {
    case Raum::Kueche: return { -27.f, .36f, -3.46f, .66f, 2.02f, 0x4E7A6E, 0x9AC0B0, false }; case Raum::Waschraum: return { -5.05f, 0, -3.18f, .64f, 2.55f, 0x4A66B0, 0xC8D4F0, false };
    case Raum::Werkstatt: return { 41.75f, 0, -3.18f, .50f, 2.12f, 0x9A6A54, 0xC0CCD8, true }; case Raum::Pforte: return { 26.0f, 0, -2.93f, .46f, 2.08f, 0x6E5090, 0xC8A4DC, true };
    case Raum::Halle: return { 21.2f, 0, -3.0f, .52f, 2.2f, 0x9A4A44, 0xE8B8A8, true }; case Raum::Hof: return { -17.5f, 0, -3.1f, .55f, 2.05f, 0x5E7E50, 0xB8CC98, true };
    case Raum::Halle9: return { 73.62f, 0, -3.1f, .42f, 2.12f, 0x5E7E90, 0xC0DCE4, true }; case Raum::Atelier: return { -41.9f, 0, -3.1f, .48f, 2.05f, 0x5E8AA0, 0xB8DCEC, true };
    case Raum::Kaufhaus: return { 569.55f, 0, -3.02f, .42f, 2.46f, 0x7CA8C0, 0xF8F4E8, false }; case Raum::Kopierladen: return { 591.5f, 0, -3.02f, .48f, 2.26f, 0x4C7A6C, 0xF0D070, false };
    default: return { 1.36f, 0, -3.20f, .42f, 2.12f, 0x3E7A74, 0xF0D8A0, false };
    }
}
float gangOffen(float k, bool raus) { return raus ? smooth01(0.f, .22f, k) * (1 - smooth01(.70f, .98f, k)) : smooth01(0.f, .25f, k) * (1 - smooth01(.66f, .96f, k)); }
bool gangWeg(float k, bool raus) { return raus ? k < .16f : k > .88f; }      // hinter dem Tuerblatt nicht zu sehen
void gangSchritt(vec3& pos, float& yaw, float& schritt, Tun& tun, vec3 von, vec3 bis, float k, bool raus, float dt) {
    const float q = raus ? smooth01(.20f, .82f, k) : smooth01(.10f, .64f, k); const vec3 neu = glm::mix(von, bis, q), d = bis - von; const float weg = glm::length(neu - pos); schritt += weg; pos = neu; tun = weg > .002f ? Tun::Gehen : Tun::Stehen;
    float ziel = glm::degrees(std::atan2(d.x, d.z)), dy = ziel - yaw; while (dy > 180) dy -= 360; while (dy < -180) dy += 360; if (raus && k < .2f) yaw = ziel; else yaw += dy * (1 - std::exp(-11 * dt));
}

bool Spiel::zuSehen(const Person& p, float x) const { return Raum(p.raum) == raum() && std::abs(x - ich.pos.x) < 13.f; }
void Spiel::starteGang(Person& p, Raum tuer, bool innen, bool raus, int zu) {
    if (!raus) for (const Person& q : leute) if (&q != &p && q.gang >= 0 && q.gang < .8f && q.gangTuer == int(tuer) && q.gangInnen == innen) { p.tun = Tun::Stehen; return; }      // einer nach dem anderen
    const vec3 s = tuerSchwelle(tuer, innen); p.gang = 0; p.gangTuer = int(tuer); p.gangInnen = innen; p.gangRaus = raus; p.gangZu = zu; p.hoch = 0; p.da = true;
    if (raus) { p.gangVon = s; p.gangBis = { innen ? raumInfo(tuer).tuerX + .3f : raumInfo(tuer).strasseX, 0, innen ? -.9f : -1.1f };
        const int r = int(innen ? tuer : draussenVor(tuer)), nr = int(&p - leute); const float mitte = p.gangBis.x; for (int k = 0; k < 14; k++) {      // jeder tritt auf einen eigenen Platz, auch wenn eine ganze Runde herauskommt
            const float x = mitte + .9f * float((k + 1) / 2) * (k & 1 ? 1.f : -1.f); bool frei = std::abs(freierPlatz(r, x, p.gangBis.z, nr) - x) < .01f; for (const Person& q : leute) frei &= &q == &p || q.gang < 0 || !q.gangRaus || std::abs(q.gangBis.x - x) > .86f; if (frei) { p.gangBis.x = x; break; } }
        p.pos = s; } else { p.gangVon = p.pos; p.gangBis = s; }
}
bool Spiel::gangTick(Person& p, float dt) {
    if (p.gang < 0) return false; if (p.modus != Person::Plan || p.inSzene) { p.gang = -1; p.pos.y = 0; return false; }      // eine Szene braucht die Person woanders
    p.gang += dt / 1.35f; gangSchritt(p.pos, p.yaw, p.schritt, p.tun, p.gangVon, p.gangBis, std::min(1.f, p.gang), p.gangRaus, dt); if (p.gang < 1) return true;
    p.gang = -1; p.pos.y = 0; const Raum t = Raum(p.gangTuer); if (p.gangZu > 0) { p.raum = p.gangZu; const float rx = profil(Wer(&p - leute)).raumX; p.pos = { raumVonX(rx) == Raum(p.gangZu) ? rx : raumInfo(t).tuerX + .6f, 0, -.9f }; } else if (p.gangZu == 0) { p.raum = int(draussenVor(t)); p.pos = { raumInfo(t).strasseX, 0, -1.1f }; } else if (p.gangZu == -1) p.da = false;
    return true;
}
