#pragma once
#include <optional>
#include <span>
#include <string>

#include <glm/glm.hpp>

#include "graficos/camera.hpp"
#include "impostor/atlas.hpp"
#include "jogo/jogador.hpp"
#include "mundo/cenarios.hpp"
#include "renderizacao/ajustes.hpp"

// O que foi pedido na linha de comando.
struct Opcoes {
    enum class Medir { NADA, QUADROS, ETAPAS };

    Cenario cenario = Cenario::FLORESTA;
    std::string modelo;            // para o cenário das cadeiras
    std::optional<int> quantidade; // vazio = o normal do cenário
    bool plano = false;            // sem relevo
    Ajustes ajustes;

    Olhar olhar = Olhar::TERCEIRA;
    glm::vec2 inicio{0, 3}; // onde o personagem aparece: x e z
    Camera camera;

    ModoAtlas modoAtlas = ModoAtlas::NORMAL;
    std::optional<MedidasAtlas> atlasArvores; // para testar outros atlas de árvore
    std::optional<int> canalAtlas;            // abre a janela do atlas neste canal

    std::string foto; // vazio = não salva
    Medir medir = Medir::NADA;
    glm::ivec2 tamanho{1280, 720}; // da foto e das medições

    bool ajuda = false;

    bool foraDaTela() const { return !foto.empty() || medir != Medir::NADA; }
};

// Lança std::invalid_argument se houver uma opção desconhecida ou incompleta.
Opcoes lerOpcoes(std::span<const char* const> argumentos);

void mostrarAjuda();
