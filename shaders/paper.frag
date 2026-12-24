#version 430 core
#include "common.glsl"
in vec2 vUV;
layout(binding = 0) uniform sampler2D uGrain;
out vec4 oCol;
void main() {   // blankes Papier: Korn, Fasern, ein paar Druckstellen
    vec2 pp = (gl_FragCoord.xy + uScreen.zw) / (1024.0 * uAmbBot.w);
    vec4 g = texture(uGrain, pp), f = texture(uGrain, pp * 0.21), k = texture(uGrain, pp * vec2(0.6, 0.08));
    vec3 c = uPaper.rgb * (0.84 + 0.22 * g.r + 0.24 * (f.b - 0.5));
    c += vec3(0.05, 0.045, 0.05) * smoothstep(0.90, 0.99, k.g) * 0.4;
    oCol = vec4(c, 1.0);
}
