#version 330 core
#include "iluminacao.glsl"
#include "nevoa.glsl"
#include "copas.glsl"
in vec3 vMundo;
in vec3 vNormal;
out vec4 cor;
uniform vec3 uCamera;
uniform vec3 uDirLuz;
uniform vec3 uCor;

void main() {
    vec3 luz = iluminar(uCor, normalize(vNormal), 0.6, 0.0, normalize(uCamera - vMundo), normalize(uDirLuz),
        uMata > 0.0 ? 2.0 * solEntreCopas(vMundo, uDirLuz) : 1.0, mix(1.0, 0.6, uMata));
    cor = vec4(aplicarNevoa(pow(luz, vec3(1.0 / 2.2)), distance(uCamera, vMundo), normalize(vMundo - uCamera)), 1.0);
}
