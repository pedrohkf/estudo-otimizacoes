#pragma once
#include <glm/glm.hpp>

#include "graficos/camera.hpp"
#include "jogo/fisica.hpp"
#include "mundo/terreno.hpp"

enum class Olhar { TERCEIRA, PRIMEIRA, LIVRE };

// O que está sendo apertado. frente e lado vão de -1 a 1 e são relativos à câmera.
struct Controles {
    float frente = 0, lado = 0;
    bool correr = false, pular = false;
};

// Junta o personagem da física com a câmera que o acompanha.
class Jogador {
public:
    Jogador(const Terreno& terreno, glm::vec2 inicio, Olhar olhar);

    Fisica fisica;
    Olhar olhar;

    void atualizar(float dt, const Controles& controles, Camera& camera);
    float giro() const { return giroAtual; } // para onde o boneco está virado; 0 = -Z

private:
    static constexpr float AFASTAMENTO = 4.0f; // da câmera em terceira pessoa, em metros

    const Terreno& terreno;
    float giroAtual = 0;
    float distanciaCamera = AFASTAMENTO;

    Comando interpretar(const Controles& controles, const Camera& camera) const;
    void virar(glm::vec2 direcao, float dt);
    void posicionar(Camera& camera, float dt);
};
