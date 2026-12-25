#version 330 core
#include "iluminacao.glsl"
#include "pontilhado.glsl"
#include "nevoa.glsl"

in vec3 vRaio;
flat in vec3 vCamera;
flat in mat3 vBase[3];
flat in vec2 vFoto[3];
flat in vec3 vPeso;
flat in vec2 vGiro;
flat in float vMistura;
flat in float vDistancia;
out vec4 cor;

uniform sampler2D uCor;
uniform sampler2D uNormalProfundidade;
uniform sampler2D uRugMetal;
uniform vec3 uDirLuz;
uniform float uRaio;
uniform float uGrade;
uniform float uPixelsFoto;
uniform float uRealce;
uniform bool uMsaa;
uniform bool uPaisagem; // montanha ao fundo: sempre longe, dispensa a busca
uniform bool uNatural; // plantas e pedras: o canal do metal guarda o que é folha

// Onde o raio da câmera cruza o plano da foto k, erguido à altura h.
vec2 cruzar(int k, float h) {
    vec3 d = vBase[k][2];
    float t = (h - dot(vCamera, d)) / dot(vRaio, d);
    vec3 p = vCamera + vRaio * t;
    return vec2(dot(p, vBase[k][0]), dot(p, vBase[k][1])) / uRaio * 0.5 + 0.5;
}

// Altura da superfície na foto k, de -1 (fundo) a 1 (frente). -2 = quase vazio,
// -3 = nada em volta.
float altura(int k, vec2 uv, float nivel) {
    float borda = 0.5 * exp2(nivel) / uPixelsFoto;
    uv = (vFoto[k] + clamp(uv, borda, 1.0 - borda)) / uGrade;
    float cobertura = textureLod(uCor, uv, nivel).a;
    if (cobertura == 0.0) return -3.0;
    return cobertura > 0.1 ? textureLod(uNormalProfundidade, uv, nivel).a / cobertura * 2.0 - 1.0 : -2.0;
}

// Desce pelo raio da câmera, da frente para o fundo da foto, até a superfície.
float encontrar(int k, float nivel) {
    const int PASSOS = 8;
    float antes = 1.0, folga = 1.0;
    for (int i = 0; i <= PASSOS; ++i) {
        float h = 0.9 - 1.8 * float(i) / float(PASSOS);
        vec2 uv = cruzar(k, h * uRaio);
        bool fora = any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)));
        float s = fora ? -2.0 : altura(k, uv, nivel);
        if (s >= h) { // entrou: o ponto certo está entre este passo e o anterior
            float dentro = s - h;
            return mix(antes, h, clamp(folga / max(folga + dentro, 1e-4), 0.0, 1.0)) * uRaio;
        }
        antes = h;
        folga = s > -1.0 ? h - s : 1.8 / float(PASSOS);
    }
    return 0.0;
}

void main() {
    float ruido = pontilhado();
    vec2 uv0 = cruzar(0, 0.0);
    // O mipmap certo para o tamanho na tela: longe usa fotos menores.
    vec2 dx = dFdx(uv0), dy = dFdy(uv0);
    float nivel = clamp(0.5 * log2(max(dot(dx, dx), dot(dy, dy))) + log2(uPixelsFoto), 0.0, log2(uPixelsFoto) - 2.0);
    float borda = 0.5 * exp2(nivel) / uPixelsFoto; // não lê a foto vizinha

    // Em copas, cada folha tem uma profundidade, e segui-las uma a uma deixa a
    // imagem ondulada. Uma versão menor da foto dá a forma geral da copa.
    float nivelProf = uNatural ? min(max(nivel, log2(uPixelsFoto) - 4.0), log2(uPixelsFoto) - 2.0) : nivel;
    // Perto, a câmera vê o objeto de baixo ou de lado em relação à foto, e um
    // palpite só não basta: segue o raio até ele entrar no objeto. É caro, e no
    // modo automático não acontece: a essa distância o objeto ainda é 3D.
    bool procurar = uNatural && !uPaisagem && length(vCamera) < 2.2 * uRaio;

    vec4 c = vec4(0.0), np = vec4(0.0);
    vec2 rm = vec2(0.0);
    // Dentro da névoa, basta a foto do ângulo mais próximo: a troca não se nota, e
    // são 3 vezes menos leituras.
    vec3 peso = vPeso;
    if (uMata > 0.0 && vDistancia > 48.0) peso = vPeso.x >= max(vPeso.y, vPeso.z) ? vec3(1, 0, 0) : vPeso.y >= vPeso.z ? vec3(0, 1, 0) : vec3(0, 0, 1);
    for (int k = 0; k < 3; ++k) {
        if (peso[k] == 0.0) continue;
        vec2 uv = k == 0 ? uv0 : cruzar(k, 0.0);
        if (procurar) uv = cruzar(k, encontrar(k, nivelProf));
        else {
            float h = altura(k, uv, nivelProf);
            if (h < -2.5) continue; // só ar: poupa as leituras seguintes
            if (h > -1.0) uv = cruzar(k, h * uRaio); // corrige pela profundidade gravada
        }
        if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) continue;
        uv = (vFoto[k] + clamp(uv, borda, 1.0 - borda)) / uGrade;
        c += textureLod(uCor, uv, nivel) * peso[k];
        np += textureLod(uNormalProfundidade, uv, nivel) * peso[k];
        rm += textureLod(uRugMetal, uv, nivel).rg * peso[k];
    }

    // De perto, corte seco. De longe, um pontilhado: um cano mais fino que um
    // pixel cobre, por exemplo, 30% dele e sumiria com o corte seco.
    float corte = mix(0.5, clamp(ruido, 0.05, 0.95), clamp(nivel, 0.0, 1.0));
    float longe = clamp(nivel, 0.0, 1.0);
    // Com MSAA, o alfa diz quantos pontos do pixel ficam cobertos. De perto a
    // borda da foto está esticada, então ela é estreitada para 1 pixel.
    float cobertura = mix(clamp((c.a - 0.5) / max(fwidth(c.a), 1e-4) + 0.5, 0.0, 1.0), c.a, longe);
    if (ruido < vMistura) discard; // este pixel é do 3D
    if (uMsaa ? cobertura < 0.05 : c.a < corte) discard;

    c.rgb /= c.a;
    rm /= c.a;
    vec3 n = normalize(np.xyz / c.a * 2.0 - 1.0);
    mat3 giro = mat3(vGiro.x, 0, -vGiro.y,  0, 1, 0,  vGiro.y, 0, vGiro.x);
    n = giro * n;
    vec3 v = normalize(giro * -vRaio), l = normalize(uDirLuz);
    vec3 luz = iluminar(c.rgb, n, max(rm.x, 0.05), uNatural ? 0.0 : rm.y, v, l, mix(1.0, 0.75, uMata), mix(1.0, 0.6, uMata));
    if (uNatural) luz += atravessar(c.rgb, n, v, l) * rm.y * mix(1.0, 0.4, uMata);
    luz = mix(luz, vec3(0.05, 0.6, 1.0) * (0.15 + luz), 0.75 * uRealce);
    cor = vec4(aplicarNevoa(pow(luz, vec3(1.0 / 2.2)), vDistancia, -v), uMsaa ? cobertura : 1.0);
}
