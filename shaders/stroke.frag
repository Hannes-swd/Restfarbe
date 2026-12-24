#version 430 core
#include "common.glsl"
in vec2 vUV;
flat in vec3 vCol;
flat in vec4 vInfo;
layout(binding = 0) uniform sampler2D uGrain;   // R Papierkorn, G Schlieren, B Flecken
out vec4 oCol;

void main() {
    int kind = int(vInfo.w + 0.5);
    float press = vInfo.x, seed = vInfo.y, asp = vInfo.z;
    vec2 pp = (gl_FragCoord.xy + uScreen.zw) / (1024.0 * uAmbBot.w);

    if (kind == 4) {   // Schrift
        float du = (vUV.x < 0.0 ? -vUV.x : (vUV.x > 1.0 ? vUV.x - 1.0 : 0.0)) * asp * 2.0;
        float d = length(vec2(du, vUV.y));
        float g = texture(uGrain, pp).r;
        float fw = fwidth(vUV.y) + 1e-4;
        float a = 1.0 - smoothstep(1.0 - fw * 1.6, 1.0, d);
        a *= mix(1.0, smoothstep(g - 0.35, g + 0.25, press + 0.25), 0.5);
        if (a < 0.03) discard;
        oCol = vec4(vCol, a);
        return;
    }

    float grain = texture(uGrain, pp).r;
    vec4 st = texture(uGrain, vec2(vUV.x * asp * 0.012 + seed * 0.137, vUV.y * 0.045 + seed * 0.731));
    float streak = st.g;
    float rand = abs(vUV.y + (st.b - 0.5) * 0.5);
    float edge = 1.0 - smoothstep(0.62, 1.0, rand);
    float e0 = 0.07 + 0.10 * hash1(seed), e1 = 0.10 + 0.16 * hash1(seed + 5.0);
    float ends = smoothstep(0.0, e0, vUV.x + (streak - 0.5) * 0.12) * (1.0 - smoothstep(1.0 - e1, 1.0, vUV.x + (streak - 0.5) * 0.16));
    float drag = mix(1.08, 0.82, vUV.x);     // am Ende laesst der Druck nach
    float p = press * edge * ends * drag * (0.70 + 0.62 * streak);
    float a = smoothstep(grain - 0.24, grain + 0.10, p);
    if (a < 0.06) discard;
    vec3 c = vCol * (0.88 + 0.24 * streak);
    c += vCol * 0.10 * smoothstep(0.75, 1.0, p - grain);   // dick aufgetragenes Wachs glaenzt etwas
    oCol = vec4(c, a);
}
