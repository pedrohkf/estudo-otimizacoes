#version 330 core
in vec2 vUv;
out vec4 cor;

uniform sampler2D uCor;
uniform sampler2D uNormalProfundidade;
uniform sampler2D uRugMetal;
uniform int uCanal;

void main() {
    vec4 c = texture(uCor, vUv);
    vec4 np = texture(uNormalProfundidade, vUv);
    vec2 rm = texture(uRugMetal, vUv).rg;
    vec3 v = pow(c.rgb, vec3(1.0 / 2.2));
    if (uCanal == 1) v = np.rgb;
    if (uCanal == 2) v = np.aaa;
    if (uCanal == 3) v = vec3(rm, 0.0);
    // Tudo no atlas já está multiplicado pela cobertura; aqui só somamos o fundo.
    cor = vec4(v + vec3(0.10, 0.11, 0.13) * (1.0 - c.a), 1.0);
}
