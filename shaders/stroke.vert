#version 430 core
#include "common.glsl"
layout(location = 0) in vec4 aA;    // Punkt, Breite
layout(location = 1) in vec4 aB;    // Punkt, Zufall
layout(location = 2) in vec4 aC;    // Punkt, Druck
layout(location = 3) in vec3 aN;
layout(location = 4) in vec4 aCol;  // rgb, Leuchten
layout(location = 5) in uvec4 aMeta; // Knochen, Zone, Art, Schalter
layout(std140, binding = 1) uniform Bones { mat4 uBones[48]; };

out vec2 vUV;
flat out vec3 vCol;
flat out vec4 vInfo;   // Druck, Zufall, Laenge/Breite, Art

const int SEG = 7;

void main() {
    uint kind = aMeta.z;
    mat4 M = uBones[aMeta.x];
    float seed = aB.w, h = hash1(seed + 3.7);
    bool ui = uPaper.w > 0.5;
    float fill = ui ? 1.0 : uZone[min(aMeta.y, 15u)].x;

    // Freundschaft malt die Welt Strich fuer Strich aus
    bool weg = kind == 0u && h > mix(0.30, 1.0, fill);
    if (weg) { gl_Position = vec4(2, 2, 2, 1); vUV = vec2(0); vCol = vec3(0); vInfo = vec4(0); return; }

    vec3 a = (M * vec4(aA.xyz, 1)).xyz, b = (M * vec4(aB.xyz, 1)).xyz, c = (M * vec4(aC.xyz, 1)).xyz;
    vec3 n = normalize(mat3(M) * aN);
    float width = aA.w * length(M[0].xyz);

    int s = gl_VertexID / 2;
    float side = (gl_VertexID % 2 == 0) ? -1.0 : 1.0;
    float t = float(s) / float(SEG);
    float cap = (kind == 4u) ? 0.5 * width / max(0.0001, length(c - a)) : 0.0;
    float tt = mix(-cap, 1.0 + cap, t);

    vec3 p = mix(mix(a, b, clamp(tt, 0.0, 1.0)), mix(b, c, clamp(tt, 0.0, 1.0)), clamp(tt, 0.0, 1.0));
    vec3 tang = mix(b - a, c - b, clamp(tt, 0.0, 1.0));
    if (dot(tang, tang) < 1e-12) tang = c - a;
    if (dot(tang, tang) < 1e-12) tang = vec3(1, 0, 0);
    tang = normalize(tang);
    if (tt < 0.0) p += tang * tt * length(c - a);
    if (tt > 1.0) p += tang * (tt - 1.0) * length(c - a);

    // Jeder Strich wird ein paar Mal pro Sekunde neu gezogen
    float takt = floor(uAmbTop.w * (kind == 2u ? 7.0 : 3.2) + h * 5.0);
    float w = uCam.w * width * (kind == 4u ? 0.05 : 0.22);
    vec3 zit = vec3(hash1(seed + takt * 1.31 + tt * 0.7), hash1(seed * 1.7 + takt * 2.17 + tt), hash1(seed * 2.3 + takt * 0.77)) - 0.5;

    vec3 view = ui ? vec3(0, 0, 1) : normalize(uCam.xyz - p);
    vec3 sFlat = cross(n, tang), sCam = cross(view, tang);
    vec3 sv = ui ? sCam : (kind == 0u ? normalize(sFlat) * 0.62 + normalize(sCam + 1e-5) * 0.38 : sCam);
    if (!ui && dot(sFlat, sCam) < 0.0 && kind == 0u) sv = normalize(sFlat) * -0.62 + normalize(sCam + 1e-5) * 0.38;
    sv = normalize(sv + vec3(1e-6));

    p += zit * w;
    p += sv * side * width * 0.5;
    if (!ui) p += n * (0.004 + 0.012 * hash1(seed + 11.0)) + view * (kind == 1u ? 0.02 : 0.004);

    vec3 mitte = (a + 2.0 * b + c) * 0.25;
    vec3 col = aCol.rgb;
    float press = aC.w;
    if (!ui) {
        vec3 l = (kind == 3u) ? vec3(1.0) : licht(mitte, n);
        float lum = dot(l, vec3(0.32, 0.5, 0.18));
        vec3 pig = skizze(col, fill);
        // Oelkreide im Schatten: kuehler Ton, wenig Druck. Im Licht: satter Ton, viel Druck.
        vec3 lit = pig * (l * 1.05 + 0.04);
        lit = mix(lit, lit * vec3(0.78, 0.86, 1.22), 1.0 - smoothstep(0.0, 0.45, lum));
        lit = lit / (1.0 + 0.22 * max(lit.r, max(lit.g, lit.b)));
        float glow = aCol.a;
        col = mix(lit, mix(pig, col, 0.6), glow);
        if (kind != 3u) press *= mix(mix(0.52, 1.06, smoothstep(0.02, 0.62, lum)), 1.0, glow);
        float fog = 1.0 - exp(-max(0.0, distance(uCam.xyz, mitte) - 15.0) * uFog.w);
        if (kind == 3u) fog = 0.0;
        col = mix(col, uFog.rgb, fog * (1.0 - glow * 0.6));
        press *= 1.0 - fog * 0.25;
    }
    vUV = vec2(tt, side);
    vCol = col;
    vInfo = vec4(press, seed, length(c - a) / max(width, 1e-4), float(kind));
    gl_Position = uVP * vec4(p, 1);
}
