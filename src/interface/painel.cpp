#include "interface/painel.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <utility>

#include <imgui.h>

namespace {

constexpr int PASSO = 100;

// Uma escolha entre os valores de um enum, na mesma linha.
template <class Enum>
void escolher(Enum& atual, std::initializer_list<std::pair<const char*, Enum>> opcoes) {
    bool primeira = true;
    for (const auto& [nome, valor] : opcoes) {
        if (!std::exchange(primeira, false)) ImGui::SameLine();
        if (ImGui::RadioButton(nome, atual == valor)) atual = valor;
    }
}

void escolherQuantidade(int& quantidade, int total) {
    ImGui::TextUnformatted("Quantidade de objetos");
    if (ImGui::Button("-100")) quantidade = somarPasso(quantidade, -1);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(90);
    int digitado = quantidade;
    if (ImGui::InputInt("##quantidade", &digitado, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue)) quantidade = std::max(digitado, 1);
    ImGui::SetItemTooltip("Digite e aperte Enter (1 a %d)", total);
    ImGui::SameLine();
    if (ImGui::Button("+100")) quantidade = somarPasso(quantidade, 1);
    quantidade = std::min(quantidade, total);
}

void escolherTecnica(Ajustes& ajustes, const Cena& cena) {
    escolher(ajustes.modo, {{"Automático", Modo::AUTOMATICO}, {"3D", Modo::TRES_D}, {"Impostor", Modo::IMPOSTOR}});
    ImGui::BeginDisabled(ajustes.modo != Modo::AUTOMATICO);
    ImGui::SetNextItemWidth(150);
    ImGui::SliderFloat("Alcance do 3D", &ajustes.alcance, 0.2f, 4.0f, "%.2f x", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::BeginItemTooltip()) {
        for (const auto& e : cena.especies) {
            const float escala = e->instancias.empty() ? 1.0f : e->instancias[0].escala;
            ImGui::Text("%s: %s até %.0f m", e->nome.c_str(), e->atlas ? "3D" : "aparece", e->regra.limite3d(escala, ajustes.alcance));
        }
        ImGui::EndTooltip();
    }
    ImGui::EndDisabled();
}

void escolherImagem(Ajustes& ajustes) {
    ImGui::TextUnformatted("MSAA");
    ImGui::SameLine();
    escolher(ajustes.msaa, {{"Não", 0}, {"2x", 2}, {"4x", 4}});
    ImGui::SameLine();
    ImGui::Checkbox("FXAA", &ajustes.fxaa);
    ImGui::Checkbox("Resolução automática (60 FPS)", &ajustes.resolucaoAuto);
    ImGui::BeginDisabled(ajustes.resolucaoAuto);
    ImGui::SliderInt("Resolução##escala", &ajustes.resolucao, RESOLUCAO_MINIMA, RESOLUCAO_MAXIMA, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Desenha a cena menor e estica. O painel continua nítido.");
    ImGui::EndDisabled();
}

ImVec4 corDoFps(double fps) {
    if (fps >= 55) return {0.4f, 0.9f, 0.5f, 1};
    if (fps >= 28) return {1, 0.8f, 0.3f, 1};
    return {1, 0.4f, 0.4f, 1};
}

template <class... Valores>
void linha(const char* nome, const char* formato, Valores... valores) {
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(nome);
    ImGui::TableNextColumn();
    ImGui::Text(formato, valores...);
}

double megabytes(size_t bytes) {
    return static_cast<double>(bytes) / 1e6;
}

void mostrarDesempenho(const Metricas& m, const Cena& cena, int quantidade) {
    ImGui::SeparatorText("Desempenho");
    ImGui::TextColored(corDoFps(m.fps), "%.1f FPS", m.fps);
    if (ImGui::BeginTable("metricas", 2)) {
        linha("Quadro", "%.2f ms", m.msQuadro);
        linha("GPU (cena)", "%.2f ms", m.msGpu);
        linha("CPU (envio)", "%.2f ms", m.msCpu);
        linha("Em 3D", "%d", cena.em3d());
        linha("Impostores", "%d", cena.impostores());
        linha("Não aparecem", "%d", quantidade - cena.visiveis());
        linha("Triângulos", "%.3f milhões", static_cast<double>(cena.triangulos()) / 1e6);
        linha("Chamadas", "%d", cena.chamadas());
        linha("Malha", "%.1f MB", megabytes(cena.somar([](const Especie& e) { return e.modelo.bytesMalha; })));
        linha("Texturas", "%.1f MB", megabytes(cena.somar([](const Especie& e) { return e.modelo.bytesTexturas(); })));
        linha("Atlas", "%.1f MB", megabytes(cena.somar([](const Especie& e) { return e.atlas ? e.atlas->bytes : 0; })));
        linha("Resolução", "%d x %d", m.tamanho.x, m.tamanho.y);
        ImGui::EndTable();
    }
    const float pico = *std::max_element(m.historico.begin(), m.historico.end());
    char legenda[32];
    std::snprintf(legenda, sizeof legenda, "pico %.1f ms", static_cast<double>(pico));
    ImGui::PlotLines("##historico", m.historico.data(), static_cast<int>(m.historico.size()), static_cast<int>(m.posicao), legenda, 0,
                     std::max(pico * 1.2f, 20.0f), {240, 50});
}

const char* descrever(Fisica::Apoio apoio) {
    switch (apoio) {
        case Fisica::Apoio::CHAO: return "no chão";
        case Fisica::Apoio::LADEIRA: return "escorregando";
        case Fisica::Apoio::AR: return "no ar";
    }
    return "";
}

} // namespace

int somarPasso(int quantidade, int sentido) {
    const int nova = sentido > 0 ? (quantidade / PASSO + 1) * PASSO : (quantidade - 1) / PASSO * PASSO;
    return std::max(nova, 1); // a cena limita ao que tem
}

void desenharPainelCena(const ControlesPainel& controles, const Metricas& metricas, const Cena& cena) {
    ImGui::SetNextWindowPos({12, 12}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Cena", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    escolherQuantidade(controles.quantidade, cena.total());
    escolherTecnica(controles.ajustes, cena);
    escolherImagem(controles.ajustes);
    ImGui::Checkbox("Pintar impostores", &controles.ajustes.realce);
    ImGui::Checkbox("Descartar fora da tela", &controles.ajustes.descarte);
    ImGui::Checkbox("Vsync (V)", &controles.vsync);
    ImGui::SameLine();
    ImGui::Checkbox("Atlas (T)", &controles.verAtlas);
    mostrarDesempenho(metricas, cena, controles.quantidade);
    ImGui::TextDisabled("Clique na cena: controlar | Esc: soltar\nSetas cima/baixo: +/-100 | I: modo");
    ImGui::End();
}

void desenharPainelJogador(Jogador& jogador) {
    ImGui::SetNextWindowPos({ImGui::GetIO().DisplaySize.x - 12, 12}, ImGuiCond_FirstUseEver, {1, 0});
    ImGui::Begin("Personagem", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    escolher(jogador.olhar, {{"3ª pessoa", Olhar::TERCEIRA}, {"1ª pessoa", Olhar::PRIMEIRA}, {"Livre", Olhar::LIVRE}});
    const glm::vec3 pes = jogador.fisica.pes(), velocidade = jogador.fisica.velocidade();
    ImGui::Text("Posição     %.1f, %.1f, %.1f", static_cast<double>(pes.x), static_cast<double>(pes.y), static_cast<double>(pes.z));
    ImGui::Text("Velocidade  %.1f m/s", static_cast<double>(std::hypot(velocidade.x, velocidade.z)));
    ImGui::Text("Estado      %s", descrever(jogador.fisica.apoio()));
    ImGui::TextDisabled("WASD: andar | Shift: correr\nEspaço: pular | C: câmera");
    ImGui::End();
}
