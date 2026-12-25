#version 330 core
#include "material.glsl"

// Grava os dados da superfície, sem luz nenhuma: a luz é calculada no jogo.
layout(location = 0) out vec4 oCor;               // rgb = cor, a = cobertura
layout(location = 1) out vec4 oNormalProfundidade; // a = 1 na frente, 0 no fundo
layout(location = 2) out vec2 oRugMetal;          // em plantas, o metal dá lugar à folha
uniform bool uNatural;

void main() {
    Superficie s = lerMaterial();
    oCor = vec4(s.cor, 1.0);
    oNormalProfundidade = vec4(s.normal * 0.5 + 0.5, 1.0 - gl_FragCoord.z);
    oRugMetal = vec2(s.rugosidade, uNatural ? s.folha : s.metal);
}
