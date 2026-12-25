#version 330 core
out vec2 vUv;

// Um triângulo que cobre a tela inteira, sem precisar de buffer.
void main() {
    vUv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(vUv * 2.0 - 1.0, 0.0, 1.0);
}
