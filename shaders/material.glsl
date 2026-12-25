// Leitura do material do modelo. Usado ao desenhar o objeto e ao fotografá-lo.
in vec3 vMundo;
in vec3 vNormal;
in vec4 vTangente;
in vec2 vUv;

uniform sampler2D uTexCor;
uniform sampler2D uTexMetalRug; // G = rugosidade, B = metal
uniform sampler2D uTexNormal;
uniform vec4 uFatorCor;
uniform float uMetal;
uniform float uRugosidade;
uniform float uCorteAlfa;
uniform bool uFolha; // planta fina: a luz atravessa
uniform bool uSuave; // com MSAA, a borda recortada vira cobertura parcial

struct Superficie {
    vec3 cor;
    vec3 normal;
    float rugosidade;
    float metal;
    float folha;
    float cobertura;
};

vec3 normalDoPixel() {
    vec3 n = normalize(vNormal);
    // O verso de uma superfície aponta para o outro lado. Folhas usam a normal
    // da copa inteira, então não viram.
    float lado = gl_FrontFacing || uFolha ? 1.0 : -1.0;
    if (vTangente.w == 0.0) return n * lado;
    vec3 t = normalize(vTangente.xyz - n * dot(n, vTangente.xyz));
    vec3 b = cross(n, t) * vTangente.w;
    return normalize(mat3(t, b, n) * (texture(uTexNormal, vUv).xyz * 2.0 - 1.0)) * lado;
}

Superficie lerMaterial() {
    vec4 base = texture(uTexCor, vUv) * uFatorCor;
    float cobertura = 1.0;
    if (uFolha) {
        // Nas versões menores da textura as folhas afinam e a copa ficaria rala;
        // aumentar o alfa com a distância compensa.
        vec2 p = vUv * vec2(textureSize(uTexCor, 0));
        vec2 dx = dFdx(p), dy = dFdy(p);
        base.a *= 1.0 + 0.25 * max(0.5 * log2(max(dot(dx, dx), dot(dy, dy))), 0.0);
        cobertura = clamp((base.a - uCorteAlfa) / max(fwidth(base.a), 1e-4) + 0.5, 0.0, 1.0);
    }
    if (uFolha && uSuave ? cobertura < 0.05 : base.a < uCorteAlfa) discard;
    vec3 mr = texture(uTexMetalRug, vUv).rgb;
    return Superficie(base.rgb, normalDoPixel(), clamp(mr.g * uRugosidade, 0.05, 1.0), mr.b * uMetal, uFolha ? 1.0 : 0.0, cobertura);
}
