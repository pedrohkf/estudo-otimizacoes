#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "graficos/modelo.hpp"
#include "impostor/formato_atlas.hpp"
#include "impostor/fotografo.hpp"

enum class ModoAtlas { NORMAL, REFAZER, BRUTO }; // BRUTO: sem compressão, para comparar

// Todas as fotos do modelo em uma grade. Os valores ficam multiplicados pela
// cobertura (alfa premultiplicado): assim o fundo não suja as bordas nos
// mipmaps. Quem lê precisa dividir pelo alfa da cor.
class Atlas {
public:
    // Lê as fotos do disco. Se não existirem, ou se o modelo mudou, gera e salva.
    // Só pede o modelo 3D se precisar tirar as fotos.
    using PedirModelo = std::function<const Modelo&()>;
    Atlas(const PedirModelo& pedirModelo, const std::string& caminhoModelo, const OpcoesModelo& opcoes, const MedidasAtlas& medidas,
          ModoAtlas modo);

    MedidasAtlas medidas;
    TexturasAtlas texturas;
    bool natural; // plantas e pedras: o canal do metal guarda o que é folha
    Enquadramento enquadramento;
    glm::vec2 caixa{0}; // meia largura (em qualquer giro) e meia altura
    size_t bytes = 0;

    // A foto tirada do ângulo mais próximo da direção objeto -> câmera.
    glm::ivec2 fotoMaisProxima(glm::vec3 direcao) const;

private:
    size_t tamanhoArquivo() const;
    bool carregar(const std::string& arquivo, uint64_t origem);
    void gerar(const Modelo& modelo);
    std::vector<char> comprimirTudo(uint64_t origem) const;
    void enviar(const std::vector<char>& dados);
};
