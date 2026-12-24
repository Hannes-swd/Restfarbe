#version 430 core
#include "common.glsl"
layout(location = 0) in vec3 aP;
layout(location = 1) in vec2 aUV;
out vec2 vUV; out vec3 vW;
void main() { vUV = aUV; vW = aP; gl_Position = uVP * vec4(aP, 1); }
