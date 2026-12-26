#include "app/entrada.hpp"

#include <utility>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>

#include "interface/painel.hpp"

namespace {

Entrada& daJanela(GLFWwindow* janela) {
    return *static_cast<Entrada*>(glfwGetWindowUserPointer(janela));
}

template <class Enum>
Enum proximo(Enum atual, int total) {
    return static_cast<Enum>((static_cast<int>(atual) + 1) % total);
}

} // namespace

Entrada::Entrada(GLFWwindow* alvo, Estado& estadoInicial) : janela(alvo), estado(estadoInicial) {
    glfwSetWindowUserPointer(janela, this);
    glfwSetCursorPosCallback(janela, [](GLFWwindow* j, double x, double y) { daJanela(j).aoMoverMouse(x, y); });
    glfwSetMouseButtonCallback(janela, [](GLFWwindow* j, int, int acao, int) {
        Entrada& e = daJanela(j);
        if (acao == GLFW_PRESS && !e.mouseCapturado && !ImGui::GetIO().WantCaptureMouse) e.capturarMouse(true);
    });
    glfwSetWindowFocusCallback(janela, [](GLFWwindow* j, int comFoco) {
        if (!comFoco) daJanela(j).capturarMouse(false);
    });
    glfwSetKeyCallback(janela, [](GLFWwindow* j, int tecla, int, int acao, int) {
        Entrada& e = daJanela(j);
        if (acao == GLFW_RELEASE || ImGui::GetIO().WantTextInput) return; // digitando no painel
        // Só as setas repetem ao segurar.
        if (tecla == GLFW_KEY_UP) e.estado.quantidade = somarPasso(e.estado.quantidade, 1);
        else if (tecla == GLFW_KEY_DOWN) e.estado.quantidade = somarPasso(e.estado.quantidade, -1);
        else if (acao == GLFW_PRESS) e.aoApertar(tecla);
    });
}

void Entrada::aoMoverMouse(double x, double y) {
    if (!mouseCapturado) return;
    if (!primeiroMouse) estado.camera.girar(static_cast<float>(x - mouseX), static_cast<float>(y - mouseY));
    primeiroMouse = false;
    mouseX = x;
    mouseY = y;
}

void Entrada::aoApertar(int tecla) {
    switch (tecla) {
        case GLFW_KEY_ESCAPE:
            if (mouseCapturado) capturarMouse(false);
            else glfwSetWindowShouldClose(janela, GLFW_TRUE);
            break;
        case GLFW_KEY_I: estado.ajustes.modo = proximo(estado.ajustes.modo, 3); break;
        case GLFW_KEY_C: estado.olhar = proximo(estado.olhar, 3); break;
        case GLFW_KEY_SPACE: querPular = true; break;
        case GLFW_KEY_T: estado.atlas.aberta = !estado.atlas.aberta; break;
        case GLFW_KEY_V: estado.vsync = !estado.vsync; break;
        default: break;
    }
}

void Entrada::capturarMouse(bool capturar) {
    mouseCapturado = capturar;
    primeiroMouse = true; // evita um salto da câmera ao recapturar
    // Com o mouse na câmera, o painel ignora o mouse e perde o foco do teclado.
    ImGuiIO& io = ImGui::GetIO();
    if (capturar) {
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
        ImGui::SetWindowFocus(nullptr);
    } else {
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }
    glfwSetInputMode(janela, GLFW_CURSOR, capturar ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

float Entrada::apertada(int tecla) const {
    if (ImGui::GetIO().WantTextInput) return 0; // digitando no painel
    return glfwGetKey(janela, tecla) == GLFW_PRESS ? 1.0f : 0.0f;
}

Controles Entrada::lerControles() {
    return {.frente = eixo(GLFW_KEY_W, GLFW_KEY_S),
            .lado = eixo(GLFW_KEY_D, GLFW_KEY_A),
            .correr = apertada(GLFW_KEY_LEFT_SHIFT) > 0,
            .pular = std::exchange(querPular, false)};
}

void Entrada::voar(Camera& camera, float dt) const {
    constexpr float NORMAL = 3, RAPIDO = 12; // m/s
    const glm::vec3 direcao = camera.frente() * eixo(GLFW_KEY_W, GLFW_KEY_S) + camera.direita() * eixo(GLFW_KEY_D, GLFW_KEY_A) +
                              glm::vec3(0, 1, 0) * eixo(GLFW_KEY_E, GLFW_KEY_Q);
    if (glm::length(direcao) < 0.001f) return;
    // Multiplicar por dt deixa a velocidade igual em qualquer FPS.
    camera.posicao += glm::normalize(direcao) * (apertada(GLFW_KEY_LEFT_SHIFT) > 0 ? RAPIDO : NORMAL) * dt;
}
