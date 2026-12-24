#version 430 core
#include "common.glsl"
in vec2 vUV; in vec3 vW;
layout(binding = 2) uniform sampler2D uTex;
uniform vec3 uNormal;
uniform float uAlpha;
out vec4 oCol;
void main() {
    vec4 t = texture(uTex, vUV);
    vec3 c = t.rgb;
    if (uPaper.w < 0.5) { vec3 l = licht(vW, uNormal); c *= clamp(l * 1.0 + 0.10, 0.0, 1.25); }
    float rund = uAlpha > 1.5 ? 1.0 - smoothstep(0.462, 0.476, length(vUV - 0.5)) : 1.0;   // Alpha 2 heisst: rund ausgeschnitten
    oCol = vec4(c, t.a * min(uAlpha, 1.0) * rund);
    if (oCol.a < 0.02) discard;
}
