#version 330 core
layout(location = 0) in vec3 aPosicao;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec4 aTangente;
layout(location = 3) in vec2 aUv;
// Um valor por objeto, não por vértice. Ao tirar as fotos nada é enviado, e o
// OpenGL usa (0, 0, 0, 1): na origem, em tamanho natural e sem giro.
layout(location = 4) in vec4 aLugar; // posição e escala
layout(location = 5) in vec2 aGiroMistura;

uniform mat4 uModelo;
uniform mat4 uViewProj;

out vec3 vMundo;
out vec3 vNormal;
out vec4 vTangente;
out vec2 vUv;
flat out float vMistura;

void main() {
    float c = cos(aGiroMistura.x), s = sin(aGiroMistura.x);
    mat3 giro = mat3(c, 0, -s,  0, 1, 0,  s, 0, c); // em torno do eixo Y
    vec4 mundo = vec4(giro * (uModelo * vec4(aPosicao, 1.0)).xyz * aLugar.w + aLugar.xyz, 1.0);
    vMundo = mundo.xyz;
    vNormal = giro * mat3(uModelo) * aNormal; // vale para rotação e escala uniforme
    vTangente = vec4(giro * mat3(uModelo) * aTangente.xyz, aTangente.w);
    vUv = aUv;
    vMistura = aGiroMistura.y;
    gl_Position = uViewProj * mundo;
}
