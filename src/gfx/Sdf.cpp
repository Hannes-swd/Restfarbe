#include "gfx/Sdf.h"
#include <unordered_map>

static mat3 invRot(vec3 deg) {
    if (deg == vec3(0)) return mat3(1);
    vec3 r = glm::radians(deg);
    mat4 m = glm::rotate(mat4(1), r.y, vec3(0, 1, 0)) * glm::rotate(mat4(1), r.x, vec3(1, 0, 0)) * glm::rotate(mat4(1), r.z, vec3(0, 0, 1));
    return glm::transpose(mat3(m));
}

Sdf& Sdf::ball(vec3 c, vec3 radii, int mat, float blend, vec3 rot) {
    Prim p; p.type = Prim::Ellipsoid; p.a = c; p.b = radii; p.mat = mat; p.blend = blend; p.inv = invRot(rot); prims.push_back(p); return *this;
}
Sdf& Sdf::cone(vec3 a, vec3 b, float r1, float r2, int mat, float blend) {
    Prim p; p.type = Prim::Cone; p.a = a; p.b = b; p.r1 = r1; p.r2 = r2; p.mat = mat; p.blend = blend; prims.push_back(p); return *this;
}
Sdf& Sdf::box(vec3 c, vec3 half, float round, int mat, float blend, vec3 rot) {
    Prim p; p.type = Prim::Box; p.a = c; p.b = half; p.r1 = round; p.mat = mat; p.blend = blend; p.inv = invRot(rot); prims.push_back(p); return *this;
}
Sdf& Sdf::torus(vec3 c, float R, float r, int mat, float blend, vec3 rot) {
    Prim p; p.type = Prim::Torus; p.a = c; p.r1 = R; p.r2 = r; p.mat = mat; p.blend = blend; p.inv = invRot(rot); prims.push_back(p); return *this;
}
Sdf& Sdf::cut() { if (!prims.empty()) prims.back().cut = true; return *this; }

static float primDist(const Prim& pr, vec3 p) {
    switch (pr.type) {
    case Prim::Ellipsoid: {
        vec3 q = pr.inv * (p - pr.a);
        float k0 = glm::length(q / pr.b), k1 = glm::length(q / (pr.b * pr.b));
        if (k1 < 1e-6f) return -std::min({ pr.b.x, pr.b.y, pr.b.z });
        return k0 * (k0 - 1.f) / k1;
    }
    case Prim::Cone: {
        vec3 ba = pr.b - pr.a, pa = p - pr.a;
        float h = clamp01(glm::dot(pa, ba) / std::max(1e-6f, glm::dot(ba, ba)));
        return glm::length(pa - ba * h) - lerp(pr.r1, pr.r2, h);
    }
    case Prim::Box: {
        vec3 q = glm::abs(pr.inv * (p - pr.a)) - (pr.b - vec3(pr.r1));
        return glm::length(glm::max(q, vec3(0))) + std::min(std::max({ q.x, q.y, q.z }), 0.f) - pr.r1;
    }
    case Prim::Torus: {
        vec3 q = pr.inv * (p - pr.a);
        vec2 t(glm::length(vec2(q.x, q.z)) - pr.r1, q.y);
        return glm::length(t) - pr.r2;
    }
    }
    return 1e9f;
}

float Sdf::eval(vec3 p, int* mat) const {
    float d = 1e9f; int m = 0;
    for (const Prim& pr : prims) {
        float e = primDist(pr, p), k = std::max(pr.blend, 1e-4f);
        if (pr.cut) {
            float h = clamp01(0.5f - 0.5f * (d + e) / k);
            if (-e > d) m = pr.mat;
            d = lerp(d, -e, h) + k * h * (1.f - h);
        } else {
            if (e < d) m = pr.mat;
            float h = clamp01(0.5f + 0.5f * (d - e) / k);
            d = d > 1e8f ? e : lerp(d, e, h) - k * h * (1.f - h);
        }
    }
    if (mat) *mat = m;
    return d;
}

vec3 Sdf::normal(vec3 p) const {
    const float e = 0.002f;
    vec3 n(eval(p + vec3(e, 0, 0)) - eval(p - vec3(e, 0, 0)), eval(p + vec3(0, e, 0)) - eval(p - vec3(0, e, 0)), eval(p + vec3(0, 0, e)) - eval(p - vec3(0, 0, e)));
    float l = glm::length(n);
    return l > 1e-8f ? n / l : vec3(0, 1, 0);
}

void Sdf::bounds(vec3& lo, vec3& hi) const {
    lo = vec3(1e9f); hi = vec3(-1e9f);
    for (const Prim& p : prims) {
        if (p.cut) continue;
        vec3 l, h;
        if (p.type == Prim::Cone) { float r = std::max(p.r1, p.r2); l = glm::min(p.a, p.b) - r; h = glm::max(p.a, p.b) + r; }
        else {
            vec3 e = p.type == Prim::Torus ? vec3(p.r1 + p.r2) : p.b;
            if (p.inv != mat3(1)) e = vec3(glm::length(e));
            l = p.a - e; h = p.a + e;
        }
        lo = glm::min(lo, l); hi = glm::max(hi, h);
    }
}

bool Sdf::ray(vec3 o, vec3 d, float maxT, vec3& hit) const {
    float t = 0;
    for (int i = 0; i < 96 && t < maxT; i++) {
        vec3 p = o + d * t; float e = eval(p);
        if (e < 0.0015f) { hit = p; return true; }
        t += std::max(e * 0.8f, 0.001f);
    }
    return false;
}

void buildSdf(const Sdf& s, const std::vector<Pigment>& mats, float cell, const ScatterStyle& st, int bone, int zone, uint32_t seed, Geo& out, const mat4& place) {
    if (s.prims.empty()) return;
    vec3 lo, hi; s.bounds(lo, hi); lo -= cell * 2.f; hi += cell * 2.f;
    int nx = int((hi.x - lo.x) / cell) + 2, ny = int((hi.y - lo.y) / cell) + 2, nz = int((hi.z - lo.z) / cell) + 2;
    std::vector<float> g(size_t(nx) * ny * nz);
    auto id = [&](int x, int y, int z) { return size_t(x) + size_t(nx) * (size_t(y) + size_t(ny) * size_t(z)); };
    auto pos = [&](int x, int y, int z) { return lo + vec3(x, y, z) * cell; };
    for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) g[id(x, y, z)] = s.eval(pos(x, y, z));

    // Surface Nets: ein Punkt pro Zelle, durch die die Oberflaeche laeuft
    std::vector<int> cellVert(g.size(), -1);
    std::vector<vec3> verts;
    for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) {
        float v[8]; int mask = 0;
        for (int i = 0; i < 8; i++) { v[i] = g[id(x + (i & 1), y + ((i >> 1) & 1), z + ((i >> 2) & 1))]; if (v[i] < 0) mask |= 1 << i; }
        if (mask == 0 || mask == 255) continue;
        vec3 sum(0); int cnt = 0;
        static const int E[12][2] = { {0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7} };
        for (auto& e : E) {
            float a = v[e[0]], b = v[e[1]];
            if ((a < 0) == (b < 0)) continue;
            float t = a / (a - b);
            vec3 pa(e[0] & 1, (e[0] >> 1) & 1, (e[0] >> 2) & 1), pb(e[1] & 1, (e[1] >> 1) & 1, (e[1] >> 2) & 1);
            sum += glm::mix(pa, pb, t); cnt++;
        }
        cellVert[id(x, y, z)] = int(verts.size());
        verts.push_back(pos(x, y, z) + sum / float(cnt) * cell);
    }
    std::vector<vec3> nrm(verts.size()); std::vector<uint32_t> col(verts.size());
    for (size_t i = 0; i < verts.size(); i++) {
        nrm[i] = s.normal(verts[i]); int m = 0; s.eval(verts[i], &m);
        col[i] = packRgba(mats[size_t(m) % mats.size()].main * st.underpaint);
    }
    mat3 rot = mat3(place);
    struct Tri { vec3 a, b, c; float cum; };
    std::vector<Tri> tris; float area = 0;
    auto tri = [&](int a, int b, int c) {
        for (int i : { a, b, c }) {
            SolidVertex sv; sv.p = vec3(place * vec4(verts[i], 1)); sv.n = glm::normalize(rot * nrm[i]); sv.rgba = col[i];
            sv.bone = uint8_t(bone); sv.zone = uint8_t(zone); out.solids.push_back(sv);
        }
        area += 0.5f * glm::length(glm::cross(verts[b] - verts[a], verts[c] - verts[a]));
        tris.push_back({ verts[a], verts[b], verts[c], area });
    };
    auto quad = [&](int a, int b, int c, int d, bool flip) {
        if (a < 0 || b < 0 || c < 0 || d < 0) return;
        if (flip) { tri(a, c, b); tri(a, d, c); } else { tri(a, b, c); tri(a, c, d); }
    };
    for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) {
        float d0 = g[id(x, y, z)];
        auto cv = [&](int a, int b, int c) { return cellVert[id(a, b, c)]; };
        if ((d0 < 0) != (g[id(x + 1, y, z)] < 0)) quad(cv(x, y - 1, z - 1), cv(x, y, z - 1), cv(x, y, z), cv(x, y - 1, z), d0 >= 0);
        if ((d0 < 0) != (g[id(x, y + 1, z)] < 0)) quad(cv(x - 1, y, z - 1), cv(x - 1, y, z), cv(x, y, z), cv(x, y, z - 1), d0 >= 0);
        if ((d0 < 0) != (g[id(x, y, z + 1)] < 0)) quad(cv(x - 1, y - 1, z), cv(x, y - 1, z), cv(x, y, z), cv(x - 1, y, z), d0 >= 0);
    }
    if (tris.empty()) return;

    // Striche verteilen: nach Flaeche, dann der Form entlang ziehen
    Rng r(seed * 7919u + uint32_t(bone) * 131u + 17u);
    int count = int(area * st.density);
    for (int i = 0; i < count; i++) {
        float pick = r.f() * area;
        auto it = std::lower_bound(tris.begin(), tris.end(), pick, [](const Tri& t, float v) { return t.cum < v; });
        if (it == tris.end()) --it;
        float u = r.f(), v = r.f(); if (u + v > 1) { u = 1 - u; v = 1 - v; }
        vec3 p = it->a + (it->b - it->a) * u + (it->c - it->a) * v;
        p -= s.normal(p) * s.eval(p);
        vec3 n = s.normal(p);
        vec3 d = st.dir ? st.dir(p, n) : vec3(0.15f, -1.f, 0.05f);
        d += r.v3(st.curl); d -= n * glm::dot(n, d);
        float dl = glm::length(d);
        if (dl < 1e-3f) { d = glm::cross(n, vec3(0, 0, 1)); dl = glm::length(d); if (dl < 1e-3f) continue; }
        d /= dl;
        float half = st.len * r.range(0.55f, 1.35f) * 0.5f;
        auto walk = [&](vec3 q, vec3 dir) {
            for (int k = 0; k < 3; k++) { q += dir * (half / 3.f); vec3 nn = s.normal(q); q -= nn * s.eval(q); dir -= nn * glm::dot(nn, dir); float l = glm::length(dir); if (l > 1e-4f) dir /= l; }
            return q;
        };
        vec3 a = walk(p, -d), c = walk(p, d);
        int m = 0; s.eval(p - n * 0.002f, &m);
        const Pigment& pig = mats[size_t(m) % mats.size()];
        vec3 mid = p * 2.f - (a + c) * 0.5f;     // Kontrollpunkt, damit die Kurve durch p geht
        out.strokes.push_back(makeStroke(vec3(place * vec4(a, 1)), vec3(place * vec4(mid, 1)), vec3(place * vec4(c, 1)),
            st.width * r.range(0.7f, 1.3f), glm::normalize(rot * n), pig.pick(r), st.press * r.range(0.8f, 1.1f), r.f() * 100.f, Kind::Fill, zone, bone));
    }
}
