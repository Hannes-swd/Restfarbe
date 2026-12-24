// Der Stadtplan auf zwei Rohren: steht dreimal an der Strasse
#include "world/Raum_Bau.h"
void bauePlanschild(Szene& s, float X, uint32_t seed) {
    Bau q(s.geo, 0, seed); const float Z = -1.95f; const vec3 N(0, 0, 1), rohr = hex(0x5E8894), blatt = hex(0xB9C48A), tinte = hex(0x2C3428), rot = hex(0xD8452F);
    for (float d : { -.72f, .72f }) for (int i = 0; i < 3; i++) q.strich({ X + d + .03f * float(i - 1), 0, Z - .02f }, { X + d + .03f * float(i - 1), 2.30f, Z - .02f }, .05f, N, rohr * (.7f + .18f * float(i)), 1.f);
    q.viereck({ X - .84f, 1.0f, Z }, { X + .84f, 1.0f, Z }, { X + .84f, 1.98f, Z }, { X - .84f, 1.98f, Z }, N, blatt * .8f); for (int i = 0; i < 80; i++) { const float x = X + q.r.sym(.68f), y = q.r.range(1.04f, 1.94f); q.strich({ x - .15f, y, Z + .01f }, { x + .15f, y + q.r.sym(.015f), Z + .01f }, .065f, N, blatt * q.r.range(.88f, 1.08f), .95f); }
    // die Strasse in zwei Zeilen, wie auf dem Plan selbst
    for (int r = 0; r < 2; r++) { const float y = 1.52f - .38f * float(r); q.linie({ X - .74f, y, Z + .03f }, { X + .74f, y, Z + .03f }, .035f, tinte, 1.f); float x = X - .70f; while (x < X + .58f) { const float b = q.r.range(.09f, .2f), h = q.r.range(.09f, .25f); q.zug({ { x, y, Z + .03f }, { x, y + h, Z + .03f }, { x + b, y + h, Z + .03f }, { x + b, y, Z + .03f } }, .02f, tinte, .9f, N); x += b + .05f; } }
    q.linie({ X - .4f, 1.68f, Z + .04f }, { X - .36f, 1.56f, Z + .04f }, .06f, rot, 1.1f); q.linie({ X + .3f, 1.30f, Z + .04f }, { X + .34f, 1.18f, Z + .04f }, .06f, rot, 1.1f);
    q.zug({ { X - .87f, .97f, Z + .03f }, { X + .87f, .97f, Z + .03f }, { X + .87f, 2.0f, Z + .03f }, { X - .87f, 2.0f, Z + .03f } }, .05f, rohr * 1.25f, 1.f, N, true);
    q.viereck({ X - .87f, 2.02f, Z + .02f }, { X + .87f, 2.02f, Z + .02f }, { X + .87f, 2.36f, Z + .02f }, { X - .87f, 2.36f, Z + .02f }, N, rot * .7f); for (int i = 0; i < 26; i++) { const float x = X + q.r.sym(.70f), y = q.r.range(2.05f, 2.33f); q.strich({ x - .15f, y, Z + .03f }, { x + .15f, y, Z + .03f }, .06f, N, rot * q.r.range(.85f, 1.05f), 1.f); }
    schrift3d(q, "STADTPLAN", { X, 2.10f, Z + .06f }, .23f, hex(0xF6ECD0), .042f, 1.1f, Kind::Text);
}
