#version 430 core
#include "common.glsl"
in vec2 vUV;
layout(binding = 1) uniform sampler2D uScene;
uniform float uDim;
out vec4 oCol;
void main() {
    vec3 c = texture(uScene, vUV).rgb;
    oCol = vec4(c * uDim, 1.0);
}
