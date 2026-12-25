#pragma once
#include <imgui.h>
#include "especie.hpp"

// Janela que mostra as fotos. A GPU converte o canal escolhido em uma imagem
// comum só quando a escolha muda.
class JanelaAtlas {
    GLuint programa = 0, vao = 0, fbo = 0, imagem = 0;
    int canalPronto = -1, especie = 0, especiePronta = -1;

    void preparar(const Atlas& atlas) {
        if (canal == canalPronto && especie == especiePronta) return;
        GLint fboAnterior, viewport[4];
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fboAnterior);
        glGetIntegerv(GL_VIEWPORT, viewport);
        if (!programa) {
            programa = criarPrograma("tela.vert", "atlas_ver.frag");
            glGenVertexArrays(1, &vao);
            glGenFramebuffers(1, &fbo);
            glGenTextures(1, &imagem);
            glBindTexture(GL_TEXTURE_2D, imagem);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        }
        glBindTexture(GL_TEXTURE_2D, imagem);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, atlas.LADO, atlas.LADO, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, imagem, 0);
        glViewport(0, 0, atlas.LADO, atlas.LADO);
        glDisable(GL_DEPTH_TEST);
        glUseProgram(programa);
        usarTextura(programa, "uCor", 0, atlas.texturas[Atlas::COR]);
        usarTextura(programa, "uNormalProfundidade", 1, atlas.texturas[Atlas::NORMAL_PROFUNDIDADE]);
        usarTextura(programa, "uRugMetal", 2, atlas.texturas[Atlas::RUG_METAL]);
        uniforme(programa, "uCanal", canal);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindTexture(GL_TEXTURE_2D, imagem);
        glGenerateMipmap(GL_TEXTURE_2D);
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fboAnterior));
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
        canalPronto = canal;
        especiePronta = especie;
    }

public:
    bool aberta = false;
    int canal = 0;

    void desenhar(const std::vector<std::unique_ptr<Especie>>& especies, glm::vec3 camera) {
        if (!aberta || especies.empty()) return;
        if (!especies[static_cast<size_t>(especie)]->atlas) return;
        const Especie& atual = *especies[static_cast<size_t>(especie)];
        const Atlas& atlas = *atual.atlas;
        // A direção da câmera do ponto de vista da primeira cópia.
        const Instancia o = atual.todas.empty() ? Instancia{{0, 0, 0}, 1, 0, 1} : atual.todas[0];
        const glm::vec3 d = (camera - o.lugar) / o.escala;
        const float cg = std::cos(o.giro), sg = std::sin(o.giro);
        const glm::vec3 olhando = glm::vec3(cg * d.x - sg * d.z, d.y, sg * d.x + cg * d.z) - atlas.centro;
        ImGui::SetNextWindowPos({300, 12}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({620, 690}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Atlas", &aberta)) {
            if (especies.size() > 1 && ImGui::BeginCombo("Modelo", atual.nome.c_str())) {
                for (size_t k = 0; k < especies.size(); ++k)
                    if (especies[k]->atlas && ImGui::Selectable(especies[k]->nome.c_str(), static_cast<int>(k) == especie)) especie = static_cast<int>(k);
                ImGui::EndCombo();
            }
            const char* nomes[] = {"Cor", "Normal", "Profundidade", "Rugosidade/metal"};
            for (int k = 0; k < 4; ++k) {
                if (k) ImGui::SameLine();
                ImGui::RadioButton(nomes[k], &canal, k);
            }
            preparar(atlas);
            ImGui::TextDisabled("%d fotos de %d px | %.1f MB na GPU | amarelo: foto do ângulo atual da 1ª cópia",
                                atlas.GRADE * atlas.GRADE, atlas.FOTO, atlas.bytes / 1e6);

            const ImVec2 livre = ImGui::GetContentRegionAvail();
            const float lado = std::max(std::min(livre.x, livre.y), 64.0f), celula = lado / static_cast<float>(atlas.GRADE);
            const ImVec2 canto = ImGui::GetCursorScreenPos();
            const ImTextureID id = static_cast<ImTextureID>(imagem);
            // O OpenGL conta as linhas de baixo para cima, por isso o V invertido.
            ImGui::Image(id, {lado, lado}, {0, 1}, {1, 0});
            const auto contorno = [&](glm::ivec2 f, ImU32 cor) {
                const ImVec2 a{canto.x + static_cast<float>(f.x) * celula, canto.y + static_cast<float>(atlas.GRADE - 1 - f.y) * celula};
                ImGui::GetWindowDrawList()->AddRect(a, {a.x + celula, a.y + celula}, cor);
            };
            const bool sobre = ImGui::IsItemHovered();
            contorno(atlas.fotoMaisProxima(olhando), IM_COL32(255, 220, 60, 255));
            if (sobre) {
                const ImVec2 m = ImGui::GetMousePos();
                const glm::ivec2 f = glm::clamp(glm::ivec2(static_cast<int>((m.x - canto.x) / celula), atlas.GRADE - 1 - static_cast<int>((m.y - canto.y) / celula)), 0, atlas.GRADE - 1);
                contorno(f, IM_COL32(255, 255, 255, 255));
                const glm::vec3 d = atlas.direcao(f.x, f.y);
                const float g = 1.0f / static_cast<float>(atlas.GRADE);
                const float x = static_cast<float>(f.x) * g, y = static_cast<float>(f.y) * g;
                ImGui::BeginTooltip();
                ImGui::Image(id, {256, 256}, {x, y + g}, {x + g, y});
                ImGui::Text("Foto %d, %d | giro %.0f° | altura %.0f°", f.x, f.y, glm::degrees(std::atan2(d.x, d.z)), glm::degrees(std::asin(d.y)));
                ImGui::EndTooltip();
            }
        }
        ImGui::End();
    }
};
