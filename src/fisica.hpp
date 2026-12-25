#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include <glm/glm.hpp>
#include "terreno.hpp"

// O que o jogador quer fazer neste instante.
struct Comando {
    glm::vec2 direcao{0}; // no plano do chão (x, z), de tamanho 0 a 1
    bool correr = false;
    bool pular = false;
};

// O mundo da física. A biblioteca Jolt fica escondida em fisica.cpp.
class Fisica {
    struct Interno;
    std::unique_ptr<Interno> i;

public:
    static constexpr float ALTURA = 1.8f, RAIO = 0.3f;      // do personagem, em metros
    static constexpr float ANDAR = 2.2f, CORRER = 6.0f;     // m/s
    static constexpr float PULO = 5.6f, GRAVIDADE = 14.0f;  // um pouco mais forte que a real: pulo menos lento
    static constexpr float LADEIRA = 46.0f;                 // graus; acima disso escorrega
    static constexpr float PASSO = 1.0f / 60.0f;            // segundos

    enum class Apoio { CHAO, LADEIRA, AR };

    Fisica(const Terreno& terreno, glm::vec2 inicio);
    ~Fisica();

    // Obstáculos parados. Uma forma é criada uma vez e reaproveitada por todas as cópias.
    int novaForma(const std::vector<glm::vec3>& pontos, const std::vector<uint32_t>& indices);
    void fixar(int forma, glm::vec3 lugar, float giro, float escala);
    void fixarTronco(glm::vec3 base, float raio, float altura);
    void limpar();  // tira todos os obstáculos, menos o terreno
    void prontos(); // chame depois de colocar todos

    // Avança o tempo em passos fixos: o resultado não depende do FPS.
    void avancar(float dt, const Comando& c);

    glm::vec3 pes() const; // posição do personagem, suavizada entre dois passos
    glm::vec3 velocidade() const;
    Apoio apoio() const;

    // Quantos metros dá para andar em linha reta até bater no chão, em pedra
    // ou em tronco.
    float distanciaLivre(glm::vec3 origem, glm::vec3 direcao, float maximo) const;
};

// Simula situações sem abrir janela. Devolve quantas verificações falharam.
int testarFisica();
