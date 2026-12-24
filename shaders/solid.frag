#version 430 core
#include "common.glsl"
in vec3 vCol;
in vec2 vP;
layout(binding = 0) uniform sampler2D uGrain;
out vec4 oCol;
void main() {
    vec2 pp = (gl_FragCoord.xy + uScreen.zw) / (1024.0 * uAmbBot.w);
    vec4 g = texture(uGrain, pp);
    vec4 gross = texture(uGrain, pp * 0.23);
    oCol = vec4(vCol * (0.86 + 0.20 * g.r + 0.14 * (gross.b - 0.5)), 1.0);
}
