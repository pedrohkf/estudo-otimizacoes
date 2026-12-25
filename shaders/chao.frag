#version 330 core
in vec3 vMundo;
out vec4 cor;

uniform vec3 uCamera;
uniform vec3 uFundo;

// 1 em cima da linha, 0 fora. fwidth mantém a linha com ~1 pixel de largura.
float grade(vec2 p) {
    vec2 d = abs(fract(p - 0.5) - 0.5) / fwidth(p);
    return 1.0 - min(min(d.x, d.y), 1.0);
}

void main() {
    vec2 p = vMundo.xz; // 1 quadrado = 1 metro
    vec3 c = mix(vec3(0.16, 0.17, 0.20), vec3(0.42, 0.45, 0.52), grade(p));
    // Some com a distância para não cintilar no horizonte.
    float nevoa = smoothstep(10.0, 60.0, distance(vMundo, uCamera));
    cor = vec4(mix(c, uFundo, nevoa), 1.0);
}
