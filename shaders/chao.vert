#version 330 core
uniform mat4 uViewProj;
out vec3 vMundo;

// Um quadrado de 200 m, sem precisar de buffer.
void main() {
    vMundo = vec3(gl_VertexID & 1, 0, 1 - (gl_VertexID >> 1)) * 200.0 - vec3(100, 0, 100);
    gl_Position = uViewProj * vec4(vMundo, 1.0);
}
