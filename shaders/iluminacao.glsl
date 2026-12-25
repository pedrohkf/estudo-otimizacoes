const float PI = 3.14159265;

// Céu falso: faz as vezes de um mapa de reflexo do ambiente.
vec3 ambiente(vec3 d) {
    return mix(vec3(0.10, 0.10, 0.11), vec3(0.45, 0.55, 0.70), smoothstep(-0.4, 0.6, d.y));
}

// v aponta para a câmera e l para a luz. Devolve luz linear.
// sol: quanto da luz direta chega aqui. ceu: força da luz que vem de todo lado.
vec3 iluminar(vec3 cor, vec3 n, float rug, float metal, vec3 v, vec3 l, float sol, float ceu) {
    vec3 h = normalize(v + l);
    float nl = max(dot(n, l), 0.0), nv = max(dot(n, v), 0.001);
    float nh = max(dot(n, h), 0.0), vh = max(dot(v, h), 0.0);

    // Metal não tem cor difusa: a cor dele aparece no reflexo.
    vec3 difusa = cor * (1.0 - metal);
    vec3 f0 = mix(vec3(0.04), cor, metal);

    // Brilho GGX, o modelo usado na maioria das engines.
    float a2 = pow(rug, 4.0);
    float d = nh * nh * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * d * d);
    float k = (rug + 1.0) * (rug + 1.0) / 8.0;
    float V = 1.0 / (4.0 * (nl * (1.0 - k) + k) * (nv * (1.0 - k) + k));
    vec3 F = f0 + (1.0 - f0) * pow(1.0 - vh, 5.0);

    vec3 luz = (difusa / PI * (1.0 - F) + D * V * F) * nl * 3.0 * sol;
    return luz + (difusa * ambiente(n) + f0 * ambiente(reflect(-v, n)) * (1.0 - 0.5 * rug)) * ceu;
}

// Luz do sol que atravessa a folha: mais amarelada, e forte contra a luz.
vec3 atravessar(vec3 cor, vec3 n, vec3 v, vec3 l) {
    float verso = max(dot(-n, l), 0.0) * 0.5 + 0.15;
    float contraLuz = pow(max(dot(-v, l), 0.0), 4.0);
    return cor * vec3(1.15, 1.25, 0.45) * (verso + contraLuz) * 0.9;
}
