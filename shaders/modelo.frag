#version 330 core
#include "material.glsl"
#include "iluminacao.glsl"
#include "pontilhado.glsl"
#include "nevoa.glsl"
#include "copas.glsl"

uniform vec3 uCamera;
uniform vec3 uDirLuz; // aponta do objeto para a luz
flat in float vMistura;
out vec4 cor;

void main() {
    Superficie s = lerMaterial();
    // Negativo: é a versão simplificada, que ocupa os pixels que a completa deixa.
    if (vMistura < 0.0 ? pontilhado() < -vMistura : pontilhado() >= vMistura) discard;
    vec3 v = normalize(uCamera - vMundo), l = normalize(uDirLuz);
    float sol = uMata > 0.0 ? 2.0 * solEntreCopas(vMundo, uDirLuz) : 1.0;
    vec3 luz = iluminar(s.cor, s.normal, s.rugosidade, s.metal, v, l, sol, mix(1.0, 0.6, uMata));
    if (s.folha > 0.0) luz += atravessar(s.cor, s.normal, v, l) * mix(1.0, 0.5 * sol + 0.1, uMata);
    cor = vec4(aplicarNevoa(pow(luz, vec3(1.0 / 2.2)), distance(uCamera, vMundo), -v), s.cobertura);
}
