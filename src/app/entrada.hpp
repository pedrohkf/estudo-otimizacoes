#pragma once
#include "graficos/camera.hpp"
#include "interface/janela_atlas.hpp"
#include "jogo/jogador.hpp"
#include "renderizacao/ajustes.hpp"

struct GLFWwindow;

// O que o teclado, o mouse e os painéis mudam.
struct Estado {
    Camera camera;
    Olhar olhar = Olhar::TERCEIRA;
    int quantidade = 1;
    Ajustes ajustes;
    bool vsync = true;
    JanelaAtlas atlas;
};

// Traduz teclado e mouse para o estado. Precisa viver enquanto a janela existir.
class Entrada {
public:
    Entrada(GLFWwindow* janela, Estado& estado);
    Entrada(const Entrada&) = delete;
    Entrada& operator=(const Entrada&) = delete;

    // Do personagem. O pulo vale uma vez por aperto.
    Controles lerControles();
    // Voo livre: ignora o chão e o personagem.
    void voar(Camera& camera, float dt) const;

private:
    GLFWwindow* janela;
    Estado& estado;
    bool mouseCapturado = false, primeiroMouse = true, querPular = false;
    double mouseX = 0, mouseY = 0;

    void capturarMouse(bool capturar);
    void aoMoverMouse(double x, double y);
    void aoApertar(int tecla);
    float apertada(int tecla) const; // 1 ou 0
    float eixo(int positiva, int negativa) const { return apertada(positiva) - apertada(negativa); }
};
