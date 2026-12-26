#pragma once
#include <string>

#include <glm/glm.hpp>

#include "graficos/camera.hpp"
#include "graficos/malha_simples.hpp"
#include "graficos/medidor_gpu.hpp"
#include "graficos/programa.hpp"
#include "graficos/suavizacao.hpp"
#include "mundo/cena.hpp"
#include "renderizacao/ajustes.hpp"

// Onde desenhar o personagem.
struct Figura {
    glm::vec3 pes{0};
    float giro = 0;
    bool visivel = false;
};

// Desenha um quadro da cena no framebuffer que estiver ligado.
class Renderizador {
public:
    explicit Renderizador(const Terreno& terreno);

    // Com cronometro, marca o fim de cada etapa.
    void desenhar(Cena& cena, const Camera& camera, glm::ivec2 tamanho, int quantidade, const Ajustes& ajustes, const Figura& figura = {},
                  CronometroEtapas* cronometro = nullptr);

private:
    // O que todos os shaders da cena precisam saber.
    struct Quadro {
        glm::mat4 viewProj;
        glm::vec3 camera, luz, fundo;
        float nevoa, mata;
    };
    enum class Impostores { OBJETOS, PAISAGEM };

    Programa programa3d{"modelo.vert", "modelo.frag"};
    Programa programaImpostor{"impostor.vert", "impostor.frag"};
    Programa programaChaoLiso{"chao.vert", "chao.frag"};
    Programa programaTerreno{"solido.vert", "terreno.frag"};
    Programa programaCeu{"ceu.vert", "ceu.frag"};
    Programa programaPersonagem{"solido.vert", "personagem.frag"};
    ArranjoVertices semVertices = ArranjoVertices::criar(); // o shader calcula os cantos
    Textura ruido;
    MalhaSimples relevo;
    // Boneco provisório: uma cápsula do tamanho exato da física e uma viseira,
    // que mostra para onde ele olha. A frente é -Z e a origem fica nos pés.
    MalhaSimples corpo, viseira;
    Suavizacao suavizacao;

    static Quadro montarQuadro(const Cena& cena, const Camera& camera, glm::ivec2 tamanho);
    static void usar(const Programa& programa, const Quadro& quadro);

    void desenharPersonagem(const Quadro& quadro, const Figura& figura) const;
    void desenharImpostores(const Quadro& quadro, const Cena& cena, const Ajustes& ajustes, Impostores quais) const;
    void desenharChao(const Quadro& quadro, const Terreno& terreno, const Figura& figura) const;
    void desenharCeu(const Quadro& quadro) const;
};
