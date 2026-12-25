#version 330 core
layout(location = 0) in vec3 aPosicao;
layout(location = 1) in vec3 aNormal;

uniform mat4 uModelo;
uniform mat4 uViewProj;
out vec3 vMundo;
out vec3 vNormal;

void main() {
    vec4 mundo = uModelo * vec4(aPosicao, 1.0);
    vMundo = mundo.xyz;
    vNormal = mat3(uModelo) * aNormal; // vale para rotação e escala uniforme
    gl_Position = uViewProj * mundo;
}
