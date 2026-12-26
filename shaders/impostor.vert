#version 330 core
layout(location = 4) in vec4 aLugar; // posição e escala
layout(location = 5) in vec2 aGiroMistura;

uniform mat4 uViewProj;
uniform vec3 uCamera;
uniform vec3 uCentro; // centro das fotos em relação à origem do objeto
uniform float uRaio;
uniform vec2 uCaixa; // meia largura e meia altura do objeto, para o recorte
uniform float uGrade;

// Tudo aqui está no espaço do objeto, com a origem no centro das fotos.
out vec3 vRaio;            // da câmera até este ponto do retângulo
flat out vec3 vCamera;
flat out mat3 vBase[3];    // direita, cima e direção de cada foto
flat out vec2 vFoto[3];    // posição de cada foto na grade
flat out vec3 vPeso;
flat out float vMistura;
flat out float vDistancia;
flat out vec2 vGiro;       // cosseno e seno

// Iguais às funções de mapa_octaedrico.hpp.
vec3 direcaoDoQuadrado(vec2 e) {
    vec2 p = vec2(e.x + e.y, e.x - e.y) * 0.5;
    return normalize(vec3(p.x, 1.0 - abs(p.x) - abs(p.y), p.y));
}
vec2 quadradoDaDirecao(vec3 d) {
    d.y = max(d.y, 0.0);
    d /= max(abs(d.x) + d.y + abs(d.z), 1e-6);
    return vec2(d.x + d.z, d.x - d.z);
}
mat3 baseDaFoto(vec2 foto) {
    vec3 d = direcaoDoQuadrado(foto / (uGrade - 1.0) * 2.0 - 1.0);
    vec3 cima = d.y > 0.999 ? vec3(0, 0, -1) : vec3(0, 1, 0);
    vec3 direita = normalize(cross(cima, d));
    return mat3(direita, cross(d, direita), d);
}

void main() {
    float c = cos(aGiroMistura.x), s = sin(aGiroMistura.x);
    mat3 giro = mat3(c, 0, -s,  0, 1, 0,  s, 0, c);
    vec3 centro = giro * uCentro * aLugar.w + aLugar.xyz;
    float raio = uRaio * aLugar.w;

    // Retângulo de frente para a câmera, do tamanho exato da esfera do objeto.
    vec3 ate = uCamera - centro;
    float dist = max(length(ate), raio * 1.05);
    vec3 frente = normalize(ate);
    vec3 direita = normalize(cross(abs(frente.y) > 0.999 ? vec3(0, 0, -1) : vec3(0, 1, 0), frente));
    vec3 cima = cross(frente, direita);
    float tamanho = raio * dist / sqrt(dist * dist - raio * raio);
    // Um pinheiro ocupa só o meio da foto. O retângulo fica justo em volta de um
    // cilindro que contém o objeto: pixel vazio também custa.
    vec2 caixa = uCaixa * aLugar.w;
    float deitado = length(frente.xz), emPe = abs(frente.y);
    float fundo = caixa.x * deitado + caixa.y * emPe; // o quanto ele avança para a câmera
    float perspectiva = dist > fundo * 1.05 ? dist / (dist - fundo) : 1e6;
    vec2 meio = min(vec2(caixa.x, caixa.y * deitado + caixa.x * emPe) * perspectiva, vec2(tamanho));
    vec2 canto = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;
    vec3 mundo = centro + direita * canto.x * meio.x + cima * canto.y * meio.y;
    gl_Position = uViewProj * vec4(mundo, 1.0);

    mat3 desgiro = transpose(giro);
    vCamera = desgiro * ate / aLugar.w;
    vRaio = desgiro * (mundo - uCamera) / aLugar.w;
    vDistancia = dist;
    vGiro = vec2(c, s);
    vMistura = aGiroMistura.y;

    // As 3 fotos em volta do ângulo atual, e quanto cada uma pesa.
    vec2 g = (quadradoDaDirecao(normalize(vCamera)) * 0.5 + 0.5) * (uGrade - 1.0);
    vec2 base = min(floor(g), uGrade - 2.0);
    vec2 f = g - base;
    vFoto[0] = base;
    vFoto[1] = base + (f.x > f.y ? vec2(1, 0) : vec2(0, 1));
    vFoto[2] = base + vec2(1, 1);
    vPeso = vec3(1.0 - max(f.x, f.y), abs(f.x - f.y), min(f.x, f.y));
    for (int k = 0; k < 3; ++k) vBase[k] = baseDaFoto(vFoto[k]);
}
