#version 330 core
#include "nevoa.glsl"
in vec3 vDirecao;
out vec4 cor;

void main() { cor = vec4(corDoAr(normalize(vDirecao)), 1.0); }
