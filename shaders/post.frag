#version 430 core
#include "common.glsl"
in vec2 vUV;
layout(binding = 1) uniform sampler2D uScene;
uniform float uDim;
uniform vec4 uBlick;      // satt, hell, rand, licht
uniform vec3 uTon;
out vec4 oCol;
void main() {
    vec3 c = texture(uScene, vUV).rgb;
    float l = dot(c, vec3(0.30, 0.59, 0.11)), m = max(c.r, max(c.g, c.b));
    float leucht = smoothstep(0.42, 0.80, m) * uBlick.w;              // Lampen und Feuer behalten nachts ihre Farbe
    float satt = uBlick.x < 1.0 ? mix(uBlick.x, 1.0, leucht) : uBlick.x;
    vec3 g = max(vec3(0.0), mix(l * uTon, c, satt)) * mix(uBlick.y, 1.0, leucht);
    vec2 q = vUV * 2.0 - 1.0; g *= 1.0 - uBlick.z * smoothstep(0.35, 1.9, dot(q, q));
    oCol = vec4(g * uDim, 1.0);
}
