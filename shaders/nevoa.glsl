uniform vec3 uFundo;
uniform float uNevoa; // 0 desliga
uniform vec3 uSol;    // direção do sol
uniform float uMata;  // 1 = clima de mata fechada

// O ar da mata, já na cor do monitor: escuro e esverdeado embaixo, claro no alto
// e dourado na direção do sol. O céu usa a mesma conta, e por isso o que some na
// névoa emenda com ele sem deixar contorno.
vec3 corDoAr(vec3 d) {
    float sol = max(dot(d, uSol), 0.0);
    vec3 c = mix(vec3(0.36, 0.44, 0.42), vec3(0.60, 0.70, 0.72), smoothstep(-0.05, 0.55, d.y));
    return c + vec3(0.46, 0.41, 0.25) * pow(sol, 4.0) + vec3(0.25, 0.22, 0.15) * pow(sol, 40.0);
}

// O ar esconde aos poucos o que está longe. A cor já vem pronta para o monitor.
// d = da câmera para o ponto.
vec3 aplicarNevoa(vec3 cor, float dist, vec3 d) {
    if (uMata == 0.0) return mix(cor, uFundo, smoothstep(70.0, 330.0, dist) * uNevoa);
    float f = 1.0 - exp(-pow(dist / 52.0, 1.5));
    return mix(cor, corDoAr(d), mix(f, 1.0, smoothstep(75.0, 110.0, dist))); // em 110 m, tudo sumiu
}
