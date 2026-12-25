#pragma once
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <imgui.h>
#include "camera.hpp"
#include "fisica.hpp"
#include "terreno.hpp"

enum class Olhar { TERCEIRA, PRIMEIRA, LIVRE };

// Junta o personagem da física com a câmera que o acompanha.
class Jogador {
    float distancia = AFASTAMENTO;

public:
    static constexpr float AFASTAMENTO = 4.0f; // câmera em terceira pessoa, em metros
    static constexpr float OLHOS = 1.62f;

    Fisica fisica;
    Olhar olhar = Olhar::TERCEIRA;
    float giro = 0; // para onde o boneco está virado; 0 = -Z

    Jogador(const Terreno& t, glm::vec2 inicio, Olhar o) : fisica(t, inicio), olhar(o) {}

    // frente e lado vão de -1 a 1 e são relativos à câmera.
    void atualizar(float dt, float frente, float lado, bool correr, bool pular, Camera& c, const Terreno& t) {
        Comando cmd;
        if (olhar != Olhar::LIVRE) {
            const float y = glm::radians(c.yaw);
            const glm::vec2 f(std::cos(y), std::sin(y)), d(-f.y, f.x);
            cmd.direcao = f * frente + d * lado;
            if (glm::length(cmd.direcao) > 1) cmd.direcao = glm::normalize(cmd.direcao); // na diagonal não corre mais
            cmd.correr = correr;
            cmd.pular = pular;
            if (glm::length(cmd.direcao) > 0.01f) virar(std::atan2(-cmd.direcao.x, -cmd.direcao.y), dt);
        }
        fisica.avancar(dt, cmd);
        posicionar(c, t, dt);
    }

private:
    void virar(float alvo, float dt) {
        const float d = std::remainder(alvo - giro, glm::two_pi<float>()); // pelo lado mais curto
        giro += d * (1 - std::exp(-14 * dt));
    }

    void posicionar(Camera& c, const Terreno& t, float dt) {
        if (olhar == Olhar::LIVRE) return;
        const glm::vec3 olhos = fisica.pes() + glm::vec3(0, OLHOS, 0);
        if (olhar == Olhar::PRIMEIRA) {
            c.posicao = olhos;
            return;
        }
        // Se houver um morro no caminho, a câmera chega mais perto na hora e
        // volta devagar, para a imagem não dar trancos.
        constexpr float folga = 0.3f;
        const float livre = std::max(fisica.distanciaLivre(olhos, -c.frente(), AFASTAMENTO + folga) - folga, 0.4f);
        distancia = std::min(livre, distancia + 5 * dt);
        c.posicao = olhos - c.frente() * distancia;
        c.posicao.y = std::max(c.posicao.y, t.altura(c.posicao.x, c.posicao.z) + 0.2f);
    }
};

inline void desenharPainelJogador(Jogador& j) {
    ImGui::SetNextWindowPos({ImGui::GetIO().DisplaySize.x - 12, 12}, ImGuiCond_FirstUseEver, {1, 0});
    ImGui::Begin("Personagem", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    int olhar = static_cast<int>(j.olhar);
    ImGui::RadioButton("3ª pessoa", &olhar, static_cast<int>(Olhar::TERCEIRA));
    ImGui::SameLine();
    ImGui::RadioButton("1ª pessoa", &olhar, static_cast<int>(Olhar::PRIMEIRA));
    ImGui::SameLine();
    ImGui::RadioButton("Livre", &olhar, static_cast<int>(Olhar::LIVRE));
    j.olhar = static_cast<Olhar>(olhar);
    const glm::vec3 p = j.fisica.pes(), v = j.fisica.velocidade();
    const Fisica::Apoio a = j.fisica.apoio();
    ImGui::Text("Posição     %.1f, %.1f, %.1f", p.x, p.y, p.z);
    ImGui::Text("Velocidade  %.1f m/s", std::hypot(v.x, v.z));
    ImGui::Text("Estado      %s", a == Fisica::Apoio::CHAO ? "no chão" : a == Fisica::Apoio::LADEIRA ? "escorregando" : "no ar");
    ImGui::TextDisabled("WASD: andar | Shift: correr\nEspaço: pular | C: câmera");
    ImGui::End();
}
