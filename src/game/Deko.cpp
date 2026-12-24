// Das eigene Atelier: Bilder, Toepfe und Fotos stehen genau da, wo man sie hinhaengt
#include "game/Spiel.h"
#include "world/Raum_Bau.h"

bool Spiel::steht(const Topf& t) const { for (auto& d : deko) if (d.art == Deko::TOPF && d.id == t.id) return true; return false; }
bool Spiel::haengt(int werk) const { for (auto& d : deko) if (d.art == Deko::BILD && d.id == werk) return true; return false; }
void Spiel::dekoAufraeumen() {      // was verkauft oder verschenkt ist, haengt auch nicht mehr da
    std::erase_if(deko, [&](const Deko& d) {
        if (d.art == Deko::BILD) { for (auto& w : werke) if (w.id == d.id) return w.status != WerkStatus::Eigen && w.status != WerkStatus::Ausgelegt && w.status != WerkStatus::Verliehen; return true; }
        if (d.art == Deko::TOPF) { for (auto& t : toepfe) if (t.id == d.id) return t.status != 0 || t.fuer != 0; return true; }
        return d.datei.empty(); });
    setzeVars();
}
void Spiel::dekoStart() {           // beim ersten Mal haengt schon, was bisher von selbst dort hing
    if (!var.get("deko_an")) {
        var.set("deko_an", 1); int n = 0; const float x0 = raumInfo(Raum::Atelier).x0;
        for (auto it = werke.rbegin(); it != werke.rend() && n < Raeume::wandZahl(Raum::Atelier); ++it) if (it->status == WerkStatus::Eigen) { const Rahmen r = Raeume::wand(Raum::Atelier, n++, it->seiten()); const vec3 m = (r.ecke[0] + r.ecke[2]) * .5f; Deko d; d.id = it->id; d.p = { m.x - x0, m.y, 0 }; d.gross = std::max(r.ecke[1].x - r.ecke[0].x, r.ecke[0].y - r.ecke[3].y); deko.push_back(d); }
    }
    dekoAufraeumen();
}
vec2 dekoMass(const Deko& d, float sv) { sv = std::clamp(sv, .2f, 5.f); return sv >= 1 ? vec2(d.gross, d.gross / sv) : vec2(d.gross * sv, d.gross); }
Rahmen dekoRahmen(const Deko& d, float sv, int lage) {
    const vec2 h = dekoMass(d, sv) * .5f; const float w = glm::radians(d.dreh), c = std::cos(w), s = std::sin(w); const vec3 m(raumInfo(Raum::Atelier).x0 + d.p.x, d.p.y, -2.905f + .0025f * float(lage)); auto e = [&](float x, float y) { return m + vec3(x * c - y * s, x * s + y * c, 0); };
    Rahmen r{}; r.normale = { 0, 0, 1 }; r.ecke[0] = e(-h.x, h.y); r.ecke[1] = e(h.x, h.y); r.ecke[2] = e(h.x, -h.y); r.ecke[3] = e(-h.x, -h.y); return r;
}
static float dach(float a, float b) { return std::min(raum::gewoelbe(a), raum::gewoelbe(b)); }
void dekoAnWand(Deko& d, float sv, vec2 ort) {      // bleibt unter dem Bogen und zwischen den Waenden, auch wenn es schief haengt
    const vec2 h = dekoMass(d, sv) * .5f; const float w = glm::radians(d.dreh), c = std::abs(std::cos(w)), s = std::abs(std::sin(w)), bx = h.x * c + h.y * s, by = h.x * s + h.y * c;
    d.p.x = std::clamp(ort.x, bx - .2f, 12.2f - bx); d.p.y = std::max(by + .03f, std::min(ort.y, dach(d.p.x - bx, d.p.x + bx) - by - .10f)); d.p.z = 0; d.platz = 0;
}
void dekoTopf(Deko& d, const Topf& t, vec3 auge, vec3 d0, int atelier) {      // Boden, Regal unter dem Fenster oder ein eigenes Wandbrett
    const float hb = std::max(.08f, t.breit() * d.gross * .5f), hh = t.hoch * d.gross; auto grenze = [&](float x) { return std::clamp(x, hb - .15f, 12.15f - hb); }; const vec3 wand = auge + d0 * ((-2.80f - auge.z) / std::min(-1e-4f, d0.z));
    if (wand.y < .10f && d0.y < -1e-4f) { const vec3 b = auge + d0 * (-auge.y / d0.y); d.p = { grenze(b.x), 0, std::clamp(b.z, -2.90f + hb, .6f) }; d.platz = 1; return; }
    if ((atelier & 4) && wand.x > 4.50f && wand.x < 7.50f && wand.y > .10f && wand.y < 1.30f) { d.p = { std::clamp(wand.x, 4.55f + std::min(hb, 1.4f), 7.45f - std::min(hb, 1.4f)), .885f, -2.62f }; d.platz = 2; return; }
    d.p.x = grenze(wand.x); d.p.y = std::clamp(wand.y - hh * .5f, .25f, std::max(.3f, dach(d.p.x - hb, d.p.x + hb) - hh - .12f)); d.p.z = -2.97f + std::max(.12f, hb); d.platz = 3;
}
