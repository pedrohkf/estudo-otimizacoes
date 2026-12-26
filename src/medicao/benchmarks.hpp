#pragma once
#include <glm/glm.hpp>

#include "graficos/camera.hpp"
#include "mundo/cena.hpp"
#include "renderizacao/renderizador.hpp"

// Medições que aparecem em docs/03-medicoes.md. Todas usam câmera e resolução
// fixas, desenham no framebuffer ligado e escrevem uma tabela no terminal.
struct Bancada {
    Renderizador& renderizador;
    Cena& cena;
    glm::ivec2 tamanho; // da imagem, em pixels
};

// Compara os modos e as suavizações, de 1 a 10.000 cadeiras.
void medirCadeiras(const Bancada& bancada, const Camera& camera, float alcance);
// Mede a floresta de alguns pontos do vale, em cada modo.
void medirVistas(const Bancada& bancada);
// Mostra quanto cada etapa do quadro custa na GPU, nos mesmos pontos.
void medirEtapas(const Bancada& bancada);
