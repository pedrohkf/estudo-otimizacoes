#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <imgui.h>
#include "cena.hpp"

constexpr int PASSO = 100;

inline int limitar(int n) { return std::max(n, 1); } // a cena limita ao que tem

// De 1 vai para 100, 200, 300... e volta, sempre em múltiplos de 100.
inline int somarPasso(int n, int sentido) {
    return limitar(sentido > 0 ? (n / PASSO + 1) * PASSO : (n - 1) / PASSO * PASSO);
}

struct Metricas {
    double fps = 0, msQuadro = 0, msGpu = 0, msCpu = 0;
    int largura = 0, altura = 0;
    std::array<float, 120> historico{}; // ms dos últimos quadros
    int posicao = 0;

    void registrar(float ms) {
        historico[static_cast<size_t>(posicao)] = ms;
        posicao = (posicao + 1) % static_cast<int>(historico.size());
    }
};

inline void desenharPainel(int& quantidade, Ajustes& a, bool& vsync, bool& verAtlas, const Metricas& m, const Cena& cena) {
    ImGui::SetNextWindowPos({12, 12}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Cena", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    ImGui::TextUnformatted("Quantidade de objetos");
    if (ImGui::Button("-100")) quantidade = somarPasso(quantidade, -1);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(90);
    int digitado = quantidade;
    if (ImGui::InputInt("##quantidade", &digitado, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue)) quantidade = limitar(digitado);
    ImGui::SetItemTooltip("Digite e aperte Enter (1 a %d)", cena.total());
    ImGui::SameLine();
    if (ImGui::Button("+100")) quantidade = somarPasso(quantidade, 1);
    quantidade = std::min(quantidade, cena.total());
    int modo = static_cast<int>(a.modo);
    ImGui::RadioButton("Automático", &modo, static_cast<int>(Modo::AUTOMATICO));
    ImGui::SameLine();
    ImGui::RadioButton("3D", &modo, static_cast<int>(Modo::TRES_D));
    ImGui::SameLine();
    ImGui::RadioButton("Impostor", &modo, static_cast<int>(Modo::IMPOSTOR));
    a.modo = static_cast<Modo>(modo);
    ImGui::BeginDisabled(a.modo != Modo::AUTOMATICO);
    ImGui::SetNextItemWidth(150);
    ImGui::SliderFloat("Alcance do 3D", &a.alcance, 0.2f, 4.0f, "%.2f x", ImGuiSliderFlags_AlwaysClamp);
    if (ImGui::BeginItemTooltip()) {
        for (const auto& e : cena.especies) ImGui::Text("%s: %s até %.0f m", e->nome.c_str(), e->atlas ? "3D" : "aparece", e->distancia * a.alcance * (e->pelaEscala && !e->todas.empty() ? e->todas[0].escala : 1.0f));
        ImGui::EndTooltip();
    }
    ImGui::EndDisabled();
    ImGui::TextUnformatted("MSAA");
    for (const int n : {0, 2, 4}) {
        ImGui::SameLine();
        ImGui::RadioButton(n == 0 ? "Não" : n == 2 ? "2x" : "4x", &a.msaa, n);
    }
    ImGui::SameLine();
    ImGui::Checkbox("FXAA", &a.fxaa);
    ImGui::Checkbox("Resolução automática (60 FPS)", &a.resolucaoAuto);
    ImGui::BeginDisabled(a.resolucaoAuto);
    ImGui::SliderInt("Resolução##escala", &a.resolucao, 50, 100, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("Desenha a cena menor e estica. O painel continua nítido.");
    ImGui::EndDisabled();
    ImGui::Checkbox("Pintar impostores", &a.realce);
    ImGui::Checkbox("Descartar fora da tela", &a.descarte);
    ImGui::Checkbox("Vsync (V)", &vsync);
    ImGui::SameLine();
    ImGui::Checkbox("Atlas (T)", &verAtlas);

    ImGui::SeparatorText("Desempenho");
    const ImVec4 cor = m.fps >= 55 ? ImVec4(0.4f, 0.9f, 0.5f, 1) : m.fps >= 28 ? ImVec4(1, 0.8f, 0.3f, 1) : ImVec4(1, 0.4f, 0.4f, 1);
    ImGui::TextColored(cor, "%.1f FPS", m.fps);
    if (ImGui::BeginTable("metricas", 2)) {
        const auto linha = [](const char* nome, const char* formato, auto... v) {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(nome);
            ImGui::TableNextColumn();
            ImGui::Text(formato, v...);
        };
        const double milhoes = static_cast<double>(cena.triangulos()) / 1e6;
        linha("Quadro", "%.2f ms", m.msQuadro);
        linha("GPU (cena)", "%.2f ms", m.msGpu);
        linha("CPU (envio)", "%.2f ms", m.msCpu);
        linha("Em 3D", "%d", cena.em3d());
        linha("Impostores", "%d", cena.impostores());
        linha("Não aparecem", "%d", quantidade - cena.visiveis);
        linha("Triângulos", "%.3f milhões", milhoes);
        linha("Chamadas", "%d", cena.chamadas()); // + chão
        linha("Malha", "%.1f MB", cena.somar([](const Especie& e) { return e.modelo.bytesMalha; }) / 1e6);
        linha("Texturas", "%.1f MB", cena.somar([](const Especie& e) { return e.modelo.bytesTexturas; }) / 1e6);
        linha("Atlas", "%.1f MB", cena.somar([](const Especie& e) { return e.atlas ? e.atlas->bytes : 0; }) / 1e6);
        linha("Resolução", "%d x %d", m.largura, m.altura);
        ImGui::EndTable();
    }
    const float pico = *std::max_element(m.historico.begin(), m.historico.end());
    char legenda[32];
    std::snprintf(legenda, sizeof legenda, "pico %.1f ms", pico);
    ImGui::PlotLines("##historico", m.historico.data(), static_cast<int>(m.historico.size()), m.posicao, legenda, 0, std::max(pico * 1.2f, 20.0f), {240, 50});
    ImGui::TextDisabled("Clique na cena: controlar | Esc: soltar\nSetas cima/baixo: +/-100 | I: modo");
    ImGui::End();
}
