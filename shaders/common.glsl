layout(std140, binding = 0) uniform Frame {
    mat4 uVP;
    vec4 uCam;       // xyz = Kamera, w = Zittern (0..1)
    vec4 uScreen;    // Breite, Hoehe, Papier-Verschiebung x, y (Pixel)
    vec4 uAmbTop;    // rgb, w = Zeit
    vec4 uAmbBot;    // rgb, w = Koerngroesse (Pixel pro Texel)
    vec4 uSunDir;
    vec4 uSunCol;
    vec4 uFog;       // rgb, Dichte
    vec4 uPaper;     // rgb, w = 0 Welt, 1 Oberflaeche
    vec4 uZone[16];  // x = wie weit der Ort schon ausgemalt ist
    vec4 uLPos[32];  // xyz, Radius
    vec4 uLCol[32];  // rgb, cos(Kegel) oder -2
    vec4 uLDir[32];
    ivec4 uCount;    // x = Anzahl Lampen
};

float hash1(float n) { return fract(sin(n * 91.3458) * 47453.5453); }

vec3 licht(vec3 p, vec3 n) {
    vec3 l = mix(uAmbBot.rgb, uAmbTop.rgb, n.y * 0.5 + 0.5);
    l += uSunCol.rgb * max(0.0, dot(n, uSunDir.xyz) * 0.75 + 0.25);
    for (int i = 0; i < uCount.x; i++) {
        vec3 d = uLPos[i].xyz - p;
        float r = length(d);
        float a = clamp(1.0 - r / uLPos[i].w, 0.0, 1.0);
        if (a <= 0.0) continue;
        a *= a;
        d /= max(r, 1e-3);
        float nd = max(0.0, dot(n, d) * 0.6 + 0.4);
        if (uLCol[i].w > -1.5) a *= smoothstep(uLCol[i].w, uLCol[i].w + 0.07, dot(-d, uLDir[i].xyz)) * 1.6;
        l += uLCol[i].rgb * a * nd;
    }
    return l;
}

// Ein Ort ohne Freunde ist nur Bleistift: grau-blau und duenn.
vec3 skizze(vec3 c, float fill) {
    float g = dot(c, vec3(0.30, 0.55, 0.15));
    vec3 grau = vec3(0.80, 0.84, 0.95) * (0.30 + 0.62 * g);
    return mix(grau, c, smoothstep(0.05, 0.85, fill));
}
