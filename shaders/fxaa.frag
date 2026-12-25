#version 330 core
in vec2 vUv;
out vec4 cor;
uniform sampler2D uImagem;

float brilho(vec2 uv) {
    return dot(textureLod(uImagem, uv, 0.0).rgb, vec3(0.299, 0.587, 0.114));
}

void main() {
    vec2 px = 1.0 / vec2(textureSize(uImagem, 0));
    float m = brilho(vUv);
    float n = brilho(vUv + vec2(0, px.y)), s = brilho(vUv - vec2(0, px.y));
    float l = brilho(vUv + vec2(px.x, 0)), o = brilho(vUv - vec2(px.x, 0));
    float maior = max(m, max(max(n, s), max(l, o))), menor = min(m, min(min(n, s), min(l, o)));
    float contraste = maior - menor;
    // 1. Sem contraste não há borda: a maior parte da tela sai por aqui.
    if (contraste < max(0.0312, 0.125 * maior)) {
        cor = vec4(textureLod(uImagem, vUv, 0.0).rgb, 1.0);
        return;
    }

    float ne = brilho(vUv + px), so = brilho(vUv - px);
    float no = brilho(vUv + vec2(-px.x, px.y)), se = brilho(vUv + vec2(px.x, -px.y));

    // 2. Quanto este pixel destoa dos vizinhos (pontos e linhas finas).
    float media = (2.0 * (n + s + l + o) + ne + no + se + so) / 12.0;
    float ponto = smoothstep(0.0, 1.0, clamp(abs(media - m) / contraste, 0.0, 1.0));
    ponto = ponto * ponto * 0.75;

    // 3. A borda é horizontal ou vertical? E de que lado ela está?
    float h = 2.0 * abs(n + s - 2.0 * m) + abs(ne + se - 2.0 * l) + abs(no + so - 2.0 * o);
    float v = 2.0 * abs(l + o - 2.0 * m) + abs(ne + no - 2.0 * n) + abs(se + so - 2.0 * s);
    bool horizontal = h >= v;
    float a = horizontal ? n : l, b = horizontal ? s : o;
    float ga = abs(a - m), gb = abs(b - m);
    vec2 atravessa = horizontal ? vec2(0, px.y) : vec2(px.x, 0);
    if (gb > ga) atravessa = -atravessa;
    float borda = 0.5 * (m + (gb > ga ? b : a));
    float limite = 0.25 * max(ga, gb);

    // 4. Anda pela borda, para os dois lados, até ela acabar.
    vec2 passo = horizontal ? vec2(px.x, 0) : vec2(0, px.y);
    vec2 inicio = vUv + 0.5 * atravessa;
    const float PASSOS[8] = float[](1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 4.0, 8.0);
    float dp = 0.0, dn = 0.0, fp = 0.0, fn = 0.0;
    bool pp = false, pn = false;
    for (int i = 0; i < 8 && !(pp && pn); ++i) {
        if (!pp) { dp += PASSOS[i]; fp = brilho(inicio + passo * dp) - borda; pp = abs(fp) >= limite; }
        if (!pn) { dn += PASSOS[i]; fn = brilho(inicio - passo * dn) - borda; pn = abs(fn) >= limite; }
    }

    // 5. Perto da ponta do degrau mistura mais; no meio, menos.
    float ponta = dp < dn ? fp : fn;
    float degrau = (ponta >= 0.0) == (m - borda >= 0.0) ? 0.0 : 0.5 - min(dp, dn) / (dp + dn);
    cor = vec4(textureLod(uImagem, vUv + atravessa * max(ponto, degrau), 0.0).rgb, 1.0);
}
