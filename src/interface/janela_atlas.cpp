#include "interface/janela_atlas.hpp"

#include <algorithm>
#include <cmath>

#include <imgui.h>

namespace {

// A direção da câmera do ponto de vista de uma cópia do modelo.
glm::vec3 direcaoNoModelo(const Instancia& o, glm::vec3 centro, glm::vec3 camera) {
    const glm::vec3 d = (camera - o.lugar) / o.escala;
    const float c = std::cos(o.giro), s = std::sin(o.giro);
    return glm::vec3(c * d.x - s * d.z, d.y, s * d.x + c * d.z) - centro;
}

// Uma foto ampliada, com o ângulo de onde foi tirada.
void mostrarDica(const MedidasAtlas& medidas, ImTextureID imagem, glm::ivec2 foto) {
    const glm::vec3 direcao = medidas.direcao(foto.x, foto.y);
    const float passo = 1.0f / static_cast<float>(medidas.grade);
    const float u = static_cast<float>(foto.x) * passo, v = static_cast<float>(foto.y) * passo;
    ImGui::BeginTooltip();
    ImGui::Image(imagem, {256, 256}, {u, v + passo}, {u + passo, v});
    const float giro = glm::degrees(std::atan2(direcao.x, direcao.z)), altura = glm::degrees(std::asin(direcao.y));
    ImGui::Text("Foto %d, %d | giro %.0f° | altura %.0f°", foto.x, foto.y, static_cast<double>(giro), static_cast<double>(altura));
    ImGui::EndTooltip();
}

} // namespace

void JanelaAtlas::desenhar(const std::vector<std::unique_ptr<Especie>>& especies, glm::vec3 camera) {
    if (!aberta || especies.empty() || !especies[especie]->atlas) return;
    ImGui::SetNextWindowPos({300, 12}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({620, 690}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Atlas", &aberta)) {
        escolherEspecie(especies);
        const Especie& atual = *especies[especie]; // só depois da escolha, que pode mudar
        const Atlas& atlas = *atual.atlas;
        escolherCanal();
        converter(atlas);
        ImGui::TextDisabled("%d fotos de %d px | %.1f MB na GPU | amarelo: foto do ângulo atual da 1ª cópia",
                            atlas.medidas.grade * atlas.medidas.grade, atlas.medidas.foto, static_cast<double>(atlas.bytes) / 1e6);
        const Instancia primeira = atual.instancias.empty() ? Instancia{{0, 0, 0}, 1, 0, 1} : atual.instancias[0];
        mostrarFotos(atlas, direcaoNoModelo(primeira, atlas.enquadramento.centro, camera));
    }
    ImGui::End();
}

void JanelaAtlas::escolherEspecie(const std::vector<std::unique_ptr<Especie>>& especies) {
    if (especies.size() < 2 || !ImGui::BeginCombo("Modelo", especies[especie]->nome.c_str())) return;
    for (size_t k = 0; k < especies.size(); ++k)
        if (especies[k]->atlas && ImGui::Selectable(especies[k]->nome.c_str(), k == especie)) especie = k;
    ImGui::EndCombo();
}

void JanelaAtlas::escolherCanal() {
    constexpr const char* NOMES[] = {"Cor", "Normal", "Profundidade", "Rugosidade/metal"};
    for (int k = 0; k < 4; ++k) {
        if (k) ImGui::SameLine();
        ImGui::RadioButton(NOMES[k], &canal, k);
    }
}

void JanelaAtlas::converter(const Atlas& atlas) {
    if (canal == canalPronto && especie == especiePronta) return;
    GLint fboAnterior, viewport[4];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fboAnterior);
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (!conversor) conversor.emplace();

    const int lado = atlas.medidas.lado();
    const GLuint imagem = conversor->imagem.id();
    glBindTexture(GL_TEXTURE_2D, imagem);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, lado, lado, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindFramebuffer(GL_FRAMEBUFFER, conversor->fbo.id());
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, imagem, 0);
    glViewport(0, 0, lado, lado);
    glDisable(GL_DEPTH_TEST);
    conversor->programa.usar();
    conversor->programa.enviarTextura("uCor", 0, atlas.texturas[COR].id());
    conversor->programa.enviarTextura("uNormalProfundidade", 1, atlas.texturas[NORMAL_PROFUNDIDADE].id());
    conversor->programa.enviarTextura("uRugMetal", 2, atlas.texturas[RUGOSIDADE_METAL].id());
    conversor->programa.enviar("uCanal", canal);
    glBindVertexArray(conversor->vao.id());
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindTexture(GL_TEXTURE_2D, imagem);
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fboAnterior));
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    canalPronto = canal;
    especiePronta = especie;
}

void JanelaAtlas::mostrarFotos(const Atlas& atlas, glm::vec3 direcaoCamera) const {
    const int grade = atlas.medidas.grade;
    const ImVec2 livre = ImGui::GetContentRegionAvail(), canto = ImGui::GetCursorScreenPos();
    const float lado = std::max(std::min(livre.x, livre.y), 64.0f), celula = lado / static_cast<float>(grade);
    const ImTextureID imagem = static_cast<ImTextureID>(conversor->imagem.id());
    // O OpenGL conta as linhas de baixo para cima, por isso o V invertido.
    ImGui::Image(imagem, {lado, lado}, {0, 1}, {1, 0});
    const bool mouseEmCima = ImGui::IsItemHovered();

    const auto contornar = [&](glm::ivec2 foto, ImU32 cor) {
        const ImVec2 a{canto.x + static_cast<float>(foto.x) * celula, canto.y + static_cast<float>(grade - 1 - foto.y) * celula};
        ImGui::GetWindowDrawList()->AddRect(a, {a.x + celula, a.y + celula}, cor);
    };
    contornar(atlas.fotoMaisProxima(direcaoCamera), IM_COL32(255, 220, 60, 255));
    if (!mouseEmCima) return;
    const ImVec2 mouse = ImGui::GetMousePos();
    const glm::ivec2 apontada(static_cast<int>((mouse.x - canto.x) / celula), grade - 1 - static_cast<int>((mouse.y - canto.y) / celula));
    const glm::ivec2 foto = glm::clamp(apontada, 0, grade - 1);
    contornar(foto, IM_COL32(255, 255, 255, 255));
    mostrarDica(atlas.medidas, imagem, foto);
}
