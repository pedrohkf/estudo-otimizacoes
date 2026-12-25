uniform sampler2D uSombra; // valores sorteados

// Quanto sol passa entre as copas neste ponto, de 0 a 1. É uma sombra falsa:
// manchas de luz projetadas na direção do sol, sem olhar as árvores de verdade.
float solEntreCopas(vec3 p, vec3 l) {
    vec2 q = p.xz - l.xz / l.y * p.y; // onde este raio de sol cruza a altura 0
    float n = texture(uSombra, q / 256.0 * 0.22).r * 0.6 + texture(uSombra, q / 256.0 * 0.9 + 0.37).r * 0.4;
    return mix(0.10, 1.0, smoothstep(0.47, 0.58, n));
}
