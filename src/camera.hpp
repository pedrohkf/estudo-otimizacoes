#pragma once
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Câmera livre: posição + dois ângulos.
struct Camera {
    glm::vec3 posicao{0.0f, 1.0f, 1.8f};
    float yaw = -90.0f;   // esquerda/direita, em graus (-90 olha para -Z)
    float pitch = -18.0f; // cima/baixo, em graus
    float fov = 60.0f;

    glm::vec3 frente() const {
        const float y = glm::radians(yaw), p = glm::radians(pitch);
        return {std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)};
    }
    glm::vec3 direita() const {
        return glm::normalize(glm::cross(frente(), glm::vec3(0, 1, 0)));
    }
    glm::mat4 view() const {
        return glm::lookAt(posicao, posicao + frente(), glm::vec3(0, 1, 0));
    }
    glm::mat4 projecao(float aspecto) const {
        return glm::perspective(glm::radians(fov), aspecto, 0.05f, 1000.0f);
    }
    void girar(float dx, float dy) {
        constexpr float sensibilidade = 0.1f;
        yaw += dx * sensibilidade;
        // Em 90 graus exatos, "frente" fica paralelo a "cima" e a câmera quebra.
        pitch = std::clamp(pitch - dy * sensibilidade, -89.0f, 89.0f);
    }
};
