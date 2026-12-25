#version 330 core
out vec3 vDirecao;
uniform mat4 uTelaParaMundo;
uniform vec3 uCamera;

// Um triângulo que cobre a tela, na maior profundidade possível.
void main() {
    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0;
    vec4 m = uTelaParaMundo * vec4(p, 0.5, 1.0);
    vDirecao = m.xyz / m.w - uCamera;
    gl_Position = vec4(p, 1.0, 1.0);
}
