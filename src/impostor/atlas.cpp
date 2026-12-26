#include "impostor/atlas.hpp"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <stdexcept>

#include "impostor/arquivo_atlas.hpp"
#include "impostor/compressao.hpp"

namespace {

// Conta também o que a GPU ainda está fazendo.
class Cronometro {
public:
    Cronometro() {
        glFinish();
        inicio = Relogio::now();
    }
    double ms() const {
        glFinish();
        return std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
    }

private:
    using Relogio = std::chrono::steady_clock;
    Relogio::time_point inicio;
};

// Muda se mudar qualquer coisa que altere as fotos.
uint64_t identificar(const std::string& caminhoModelo, const OpcoesModelo& opcoes) {
    const std::string receita = codigoDasFotos() + (opcoes.natural ? "natural" : "") + std::to_string(opcoes.tom.r) +
                                std::to_string(opcoes.tom.g) + std::to_string(opcoes.tom.b);
    return resumir(receita, resumir(lerArquivo(caminhoModelo)));
}

size_t bytesSemCompressao(const MedidasAtlas& medidas) {
    size_t bytes = 0;
    for (const FormatoCanal& f : FORMATOS_ATLAS)
        for (int n = 0; n < medidas.niveis(); ++n) {
            const size_t lado = static_cast<size_t>(medidas.lado() >> n);
            bytes += lado * lado * static_cast<size_t>(f.componentes);
        }
    return bytes;
}

} // namespace

Atlas::Atlas(const PedirModelo& pedirModelo, const std::string& caminhoModelo, const OpcoesModelo& opcoes,
             const MedidasAtlas& medidasPedidas, ModoAtlas modo)
    : medidas(medidasPedidas), natural(opcoes.natural) {
    const std::string arquivo = caminhoModelo + ".atlas";
    const uint64_t origem = identificar(caminhoModelo, opcoes);
    const bool comprimido = modo != ModoAtlas::BRUTO && aceitaBc7();

    const Cronometro leitura;
    if (modo == ModoAtlas::NORMAL && comprimido && carregar(arquivo, origem)) {
        std::printf("Atlas: lido do disco em %.0f ms", leitura.ms());
    } else {
        const Modelo& modelo = pedirModelo();
        const Cronometro geracao;
        gerar(modelo);
        std::printf("Atlas: fotos geradas em %.0f ms", geracao.ms());
        if (comprimido) {
            const Cronometro compressao;
            const std::vector<char> dados = comprimirTudo(origem);
            std::printf(", comprimidas em %.0f ms", compressao.ms());
            if (!gravarArquivo(arquivo, dados))
                std::fprintf(stderr, "aviso: nao consegui salvar %s; as fotos serao refeitas na proxima vez\n", arquivo.c_str());
            enviar(dados); // troca as originais pelas comprimidas
        } else {
            std::printf(", sem compressao"); // gerar é rápido, então nem vai para o disco
        }
    }
    std::printf(" | %d fotos de %dx%d | %.1f MB na GPU\n", medidas.grade * medidas.grade, medidas.foto, medidas.foto,
                static_cast<double>(bytes) / 1e6);
    if (const GLenum erro = glGetError()) throw std::runtime_error("erro do OpenGL no atlas: " + std::to_string(erro));
}

glm::ivec2 Atlas::fotoMaisProxima(glm::vec3 direcao) const {
    const glm::vec2 posicao = (quadradoDaDirecao(direcao) * 0.5f + 0.5f) * static_cast<float>(medidas.grade - 1);
    return glm::clamp(glm::ivec2(glm::round(posicao)), 0, medidas.grade - 1);
}

size_t Atlas::tamanhoArquivo() const {
    size_t porCanal = 0;
    for (int n = 0; n < medidas.niveis(); ++n) porCanal += tamanhoComprimido(medidas.lado() >> n);
    return sizeof(CabecalhoAtlas) + porCanal * TOTAL_CANAIS;
}

bool Atlas::carregar(const std::string& arquivo, uint64_t origem) {
    std::error_code erro;
    if (std::filesystem::file_size(arquivo, erro) != tamanhoArquivo() || erro) return false;
    const std::vector<char> dados = lerArquivo(arquivo);
    if (dados.size() != tamanhoArquivo()) return false;
    CabecalhoAtlas c;
    const CabecalhoAtlas esperado;
    std::memcpy(&c, dados.data(), sizeof c);
    const bool mesmoFormato = std::memcmp(c.marca, esperado.marca, sizeof c.marca) == 0 && c.versao == esperado.versao;
    const bool mesmasMedidas = c.grade == static_cast<uint32_t>(medidas.grade) && c.foto == static_cast<uint32_t>(medidas.foto);
    if (!mesmoFormato || !mesmasMedidas || c.origem != origem) return false;
    enquadramento = {{c.centro[0], c.centro[1], c.centro[2]}, c.raio};
    caixa = {c.caixa[0], c.caixa[1]};
    enviar(dados);
    return true;
}

void Atlas::gerar(const Modelo& modelo) {
    constexpr float MARGEM = 1.05f; // para uma foto não vazar na outra
    enquadramento = {modelo.forma.centro() + modelo.forma.apoio(), modelo.forma.raio * MARGEM};
    caixa = modelo.caixa();
    texturas = fotografar(modelo, medidas, enquadramento, natural);
    bytes = bytesSemCompressao(medidas);
}

// Monta o conteúdo do arquivo a partir das fotos que estão na GPU.
std::vector<char> Atlas::comprimirTudo(uint64_t origem) const {
    CabecalhoAtlas c;
    c.grade = static_cast<uint32_t>(medidas.grade);
    c.foto = static_cast<uint32_t>(medidas.foto);
    for (int i = 0; i < 3; ++i) c.centro[i] = enquadramento.centro[i];
    c.raio = enquadramento.raio;
    c.caixa[0] = caixa.x;
    c.caixa[1] = caixa.y;
    c.origem = origem;

    std::vector<char> dados(tamanhoArquivo());
    std::memcpy(dados.data(), &c, sizeof c);
    char* destino = dados.data() + sizeof c;
    std::vector<uint8_t> pixels(static_cast<size_t>(medidas.lado()) * static_cast<size_t>(medidas.lado()) * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    for (size_t k = 0; k < TOTAL_CANAIS; ++k) {
        glBindTexture(GL_TEXTURE_2D, texturas[k].id());
        for (int n = 0; n < medidas.niveis(); ++n) {
            const int lado = medidas.lado() >> n;
            glGetTexImage(GL_TEXTURE_2D, n, FORMATOS_ATLAS[k].formato, GL_UNSIGNED_BYTE, pixels.data());
            comprimir(pixels.data(), lado, FORMATOS_ATLAS[k].componentes, reinterpret_cast<uint8_t*>(destino));
            destino += tamanhoComprimido(lado);
        }
    }
    return dados;
}

// Manda o conteúdo do arquivo para a GPU, sem descomprimir.
void Atlas::enviar(const std::vector<char>& dados) {
    const char* origem = dados.data() + sizeof(CabecalhoAtlas);
    for (size_t k = 0; k < TOTAL_CANAIS; ++k) {
        texturas[k] = Textura::criar();
        glBindTexture(GL_TEXTURE_2D, texturas[k].id());
        for (int n = 0; n < medidas.niveis(); ++n) {
            const int lado = medidas.lado() >> n;
            const size_t tamanho = tamanhoComprimido(lado);
            glCompressedTexImage2D(GL_TEXTURE_2D, n, FORMATOS_ATLAS[k].comprimido, lado, lado, 0, static_cast<GLsizei>(tamanho), origem);
            origem += tamanho;
        }
        configurarFiltroAtlas(GL_LINEAR_MIPMAP_LINEAR, medidas.niveis());
    }
    bytes = dados.size() - sizeof(CabecalhoAtlas);
}
