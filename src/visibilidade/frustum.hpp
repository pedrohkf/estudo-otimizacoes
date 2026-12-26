#pragma once
#include <algorithm>
#include <array>

#include <glm/glm.hpp>

// Os 6 planos que delimitam o que a câmera vê.
class Frustum {
public:
    explicit Frustum(const glm::mat4& viewProj) {
        const glm::mat4 t = glm::transpose(viewProj);
        planos = {t[3] + t[0], t[3] - t[0], t[3] + t[1], t[3] - t[1], t[3] + t[2], t[3] - t[2]};
        for (glm::vec4& p : planos) p /= glm::length(glm::vec3(p));
    }

    bool toca(glm::vec3 centro, float raio) const {
        return std::all_of(planos.begin(), planos.end(), [&](const glm::vec4& p) { return glm::dot(glm::vec3(p), centro) + p.w > -raio; });
    }

private:
    std::array<glm::vec4, 6> planos;
};
