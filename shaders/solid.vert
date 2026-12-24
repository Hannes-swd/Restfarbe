#version 430 core
#include "common.glsl"
layout(location = 0) in vec3 aP;
layout(location = 1) in vec3 aN;
layout(location = 2) in vec4 aCol;
layout(location = 3) in uvec4 aMeta;
layout(std140, binding = 1) uniform Bones { mat4 uBones[48]; };
out vec3 vCol;
out vec2 vP;
void main() {
    bool ui = uPaper.w > 0.5;
    if (ui) { vCol = aCol.rgb; vP = aP.xy; gl_Position = uVP * vec4(aP, 1); return; }
    mat4 M = uBones[aMeta.x];
    vec3 p = (M * vec4(aP, 1)).xyz, n = normalize(mat3(M) * aN);
    float fill = uZone[min(aMeta.y, 15u)].x;
    vec3 l = licht(p, n);
    // Untermalung: die Farbe ist mit dem Finger ins Papier gerieben. So blitzt zwischen den Strichen kein Schwarz durch.
    vec3 u = skizze(aCol.rgb, fill) * (l * 1.05 + 0.04);
    u = mix(u, u * vec3(0.78, 0.86, 1.22), 1.0 - smoothstep(0.0, 0.45, dot(l, vec3(0.32, 0.5, 0.18))));
    u = u / (1.0 + 0.22 * max(u.r, max(u.g, u.b)));
    vec3 c = uPaper.rgb * 0.62 + u * mix(0.30, 0.60, fill);
    c = mix(c, aCol.rgb, aCol.a);
    float fog = 1.0 - exp(-max(0.0, distance(uCam.xyz, p) - 15.0) * uFog.w);
    vCol = mix(c, uFog.rgb * 0.7 + uPaper.rgb * 0.3, fog);
    vP = p.xy;
    gl_Position = uVP * vec4(p, 1);
}
