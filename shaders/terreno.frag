#version 330 core
#include "iluminacao.glsl"
#include "nevoa.glsl"
#include "copas.glsl"
in vec3 vMundo;
in vec3 vNormal;
out vec4 cor;
uniform vec3 uCamera;
uniform vec3 uDirLuz;
uniform vec3 uPes; // do personagem, para a sombra dele

uniform sampler2D uRuido; // 256 x 256 valores sorteados

// Uma leitura de textura no lugar de sortear os 4 cantos a cada pixel.
float ruido(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    return texture(uRuido, (i + f * f * (3.0 - 2.0 * f) + 0.5) / 256.0).r;
}

void main() {
    vec3 n = normalize(vNormal);
    float dist = distance(vMundo, uCamera);
    // O detalhe miúdo some ao longe, para não cintilar.
    float miudo = mix(ruido(vMundo.xz * 6.0), 0.5, smoothstep(8.0, 35.0, dist));
    float manchas = ruido(vMundo.xz * 0.35) * 0.6 + ruido(vMundo.xz * 0.09) * 0.4;

    vec3 grama = mix(vec3(0.045, 0.085, 0.020), vec3(0.120, 0.135, 0.040), manchas) * (0.7 + 0.6 * miudo);
    vec3 terra = vec3(0.110, 0.075, 0.045) * (0.7 + 0.6 * miudo);
    vec3 pedra = vec3(0.150, 0.145, 0.140) * (0.6 + 0.5 * manchas + 0.3 * miudo);
    // Quanto mais inclinado, menos grama: primeiro terra, depois pedra.
    float inclinacao = 1.0 - n.y + (manchas - 0.5) * 0.08;
    vec3 c = mix(grama, terra, smoothstep(0.10, 0.20, inclinacao));
    c = mix(c, pedra, smoothstep(0.24, 0.34, inclinacao));

    float sol = 1.0;
    if (uMata > 0.0) {
        // Chão de mata: folhas secas e terra, com musgo e grama em manchas.
        float media = ruido(vMundo.xz * 1.3);
        // De perto, um grão bem mais fino: folhas e pedrinhas.
        float grao = mix(ruido(vMundo.xz * 38.0) * 0.6 + ruido(vMundo.zx * 17.0) * 0.4, 0.5, smoothstep(4.0, 16.0, dist));
        vec3 seco = mix(vec3(0.050, 0.034, 0.018), vec3(0.105, 0.066, 0.030), miudo) * (0.7 + 0.6 * media);
        vec3 musgo = mix(vec3(0.028, 0.050, 0.012), vec3(0.070, 0.100, 0.026), media) * (0.7 + 0.6 * miudo);
        vec3 mata = mix(seco, musgo, smoothstep(0.38, 0.62, manchas * 0.7 + media * 0.3));
        // A trilha: terra batida, com a beirada irregular. Mesma curva de cenarios.cpp.
        float z = vMundo.z;
        float ate = z > 12.0 ? length(vMundo.xz - vec2(0.0, 12.0)) : abs(vMundo.x - 7.0 * sin((z - 3.0) * 0.055) * min(1.0, (3.0 - z) / 25.0));
        vec3 batida = vec3(0.115, 0.080, 0.048) * (0.65 + 0.7 * miudo);
        mata = mix(batida, mata, smoothstep(0.5, 1.7, ate + (media - 0.5) * 1.6));
        c = mix(mata, c, smoothstep(0.16, 0.30, inclinacao));
        c *= 0.55 + 0.9 * grao;
        sol = 2.0 * solEntreCopas(vMundo, uDirLuz);
    }
    vec3 luz = iluminar(c, n, 0.95, 0.0, normalize(uCamera - vMundo), normalize(uDirLuz), sol, mix(1.0, 0.6, uMata));

    // Sombra simples embaixo do personagem: mostra onde ele vai cair no pulo.
    float altura = uPes.y - vMundo.y;
    float sombra = smoothstep(0.45, 0.15, distance(vMundo.xz, uPes.xz)) * smoothstep(3.0, 0.0, altura) * step(-0.5, altura);
    luz *= 1.0 - 0.6 * sombra;

    cor = vec4(aplicarNevoa(pow(luz, vec3(1.0 / 2.2)), dist, normalize(vMundo - uCamera)), 1.0);
}
