#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "arquivo_atlas.hpp"
#include "compressao.hpp"
#include "modelo.hpp"
#include "shader.hpp"

// Mapa hemi-octaédrico: dobra a metade de cima da esfera em um quadrado.
// Vizinhos no quadrado são ângulos vizinhos, o que permite misturar as fotos.
// O centro é a vista de cima, e as bordas são o horizonte.
inline glm::vec3 direcaoDoQuadrado(glm::vec2 e) { // e em [-1, 1]
    const float x = (e.x + e.y) / 2, z = (e.x - e.y) / 2;
    return glm::normalize(glm::vec3(x, 1 - std::abs(x) - std::abs(z), z));
}
inline glm::vec2 quadradoDaDirecao(glm::vec3 d) {
    d.y = std::max(d.y, 0.0f); // não há fotos de baixo: usa a do horizonte
    d /= std::max(std::abs(d.x) + d.y + std::abs(d.z), 1e-6f);
    return {d.x + d.z, d.x - d.z};
}

enum class ModoAtlas { NORMAL, REFAZER, BRUTO }; // BRUTO: sem compressão, para comparar

// Todas as fotos do modelo em uma grade. Os valores ficam multiplicados pela
// cobertura (alfa premultiplicado): assim o fundo não suja as bordas nos
// mipmaps. Quem lê precisa dividir pelo alfa da cor.
class Atlas {
public:
    // Ângulos por lado e pixels por foto (potências de 2). Fotos maiores servem
    // para objeto alto, que ocupa muita tela mesmo de longe.
    const int GRADE, FOTO, LADO;
    enum { COR, NORMAL_PROFUNDIDADE, RUG_METAL, TOTAL };

    std::array<GLuint, TOTAL> texturas{};
    bool natural; // plantas e pedras: o canal do metal guarda o que é folha
    glm::vec3 centro{0};
    float raio = 0;
    glm::vec2 caixa{0}; // meia largura (em qualquer giro) e meia altura
    size_t bytes = 0;

    // Lê as fotos do disco. Se não existirem, ou se o modelo mudou, gera e salva.
    // Só pede o modelo 3D se precisar tirar as fotos.
    Atlas(const std::function<const Modelo&()>& pedirModelo, const std::string& caminhoModelo, ModoAtlas modo, bool ehNatural = false, glm::vec3 tom = glm::vec3(1), int grade = 16, int foto = 128)
        : GRADE(grade), FOTO(foto), LADO(grade * foto), natural(ehNatural), NIVEIS(std::bit_width(static_cast<unsigned>(foto)) - 2) {
        using Relogio = std::chrono::steady_clock;
        const auto msDesde = [](Relogio::time_point t) { return std::chrono::duration<double, std::milli>(Relogio::now() - t).count(); };
        const std::string arquivo = caminhoModelo + ".atlas";
        const uint64_t origem = identificar(caminhoModelo, tom);
        glFinish(); // o envio do modelo não entra na conta

        auto inicio = Relogio::now();
        if (modo == ModoAtlas::NORMAL && aceitaBc7() && carregar(arquivo, origem)) {
            glFinish();
            std::printf("Atlas: lido do disco em %.0f ms", msDesde(inicio));
        } else {
            const Modelo& modelo = pedirModelo();
            glFinish();
            inicio = Relogio::now();
            gerar(modelo);
            gerarMipmaps();
            glFinish();
            std::printf("Atlas: fotos geradas em %.0f ms", msDesde(inicio));
            if (modo == ModoAtlas::BRUTO || !aceitaBc7()) {
                // Gerar é rápido, então a versão sem compressão nem vai para o disco.
                std::printf(", sem compressao");
                for (size_t k = 0; k < TOTAL; ++k)
                    for (int n = 0; n < NIVEIS; ++n) bytes += static_cast<size_t>(LADO >> n) * static_cast<size_t>(LADO >> n) * BYTES_PIXEL[k];
            } else {
                inicio = Relogio::now();
                const std::vector<char> dados = comprimirTudo(origem);
                std::printf(", comprimidas em %.0f ms", msDesde(inicio));
                if (!gravarTudo(arquivo, dados)) std::fprintf(stderr, "aviso: nao consegui salvar %s; as fotos serao refeitas na proxima vez\n", arquivo.c_str());
                glDeleteTextures(TOTAL, texturas.data()); // troca as originais pelas comprimidas
                enviar(dados);
            }
        }
        std::printf(" | %d fotos de %dx%d | %.1f MB na GPU\n", GRADE * GRADE, FOTO, FOTO, bytes / 1e6);
        if (const GLenum erro = glGetError()) throw std::runtime_error("erro do OpenGL no atlas: " + std::to_string(erro));
    }

    glm::vec3 direcao(int i, int j) const {
        return direcaoDoQuadrado(glm::vec2(i, j) / static_cast<float>(GRADE - 1) * 2.0f - 1.0f);
    }
    // A foto tirada do ângulo mais próximo da direção objeto -> câmera.
    glm::ivec2 fotoMaisProxima(glm::vec3 d) const {
        const glm::vec2 g = (quadradoDaDirecao(d) * 0.5f + 0.5f) * static_cast<float>(GRADE - 1);
        return glm::clamp(glm::ivec2(glm::round(g)), 0, GRADE - 1);
    }

private:
    static constexpr GLint INTERNO[] = {GL_SRGB8_ALPHA8, GL_RGBA8, GL_RG8};
    static constexpr GLenum FORMATO[] = {GL_RGBA, GL_RGBA, GL_RG};
    static constexpr size_t BYTES_PIXEL[] = {4, 4, 2};
    static constexpr GLenum COMPRIMIDO[] = {BC7_SRGB, BC7, BC5};
    // Para em 4 pixels por foto: abaixo disso as vizinhas se misturam.
    const int NIVEIS;

    size_t tamanhoArquivo() const {
        size_t n = 0;
        for (int i = 0; i < NIVEIS; ++i) n += tamanhoComprimido(LADO >> i);
        return sizeof(CabecalhoAtlas) + n * TOTAL;
    }

    uint64_t identificar(const std::string& caminhoModelo, glm::vec3 tom) const {
        const std::vector<char> glb = lerTudo(caminhoModelo);
        const std::string shaders = lerShader("modelo.vert") + lerShader("atlas_gravar.frag") + (natural ? "natural" : "") + std::to_string(tom.r) + std::to_string(tom.g) + std::to_string(tom.b);
        return resumir(shaders.data(), shaders.size(), resumir(glb.data(), glb.size(), 14695981039346656037ull));
    }

    bool carregar(const std::string& arquivo, uint64_t origem) {
        std::error_code erro;
        if (std::filesystem::file_size(arquivo, erro) != tamanhoArquivo() || erro) return false;
        const std::vector<char> dados = lerTudo(arquivo);
        if (dados.size() != tamanhoArquivo()) return false;
        CabecalhoAtlas c;
        const CabecalhoAtlas esperado;
        std::memcpy(&c, dados.data(), sizeof c);
        if (std::memcmp(c.marca, esperado.marca, sizeof c.marca) || c.versao != esperado.versao || c.grade != static_cast<uint32_t>(GRADE) || c.foto != static_cast<uint32_t>(FOTO) || c.origem != origem) return false;
        centro = {c.centro[0], c.centro[1], c.centro[2]};
        raio = c.raio;
        caixa = {c.caixa[0], c.caixa[1]};
        enviar(dados);
        return true;
    }

    // Manda o conteúdo do arquivo para a GPU, sem descomprimir.
    void enviar(const std::vector<char>& dados) {
        const char* p = dados.data() + sizeof(CabecalhoAtlas);
        glGenTextures(TOTAL, texturas.data());
        for (size_t k = 0; k < TOTAL; ++k) {
            glBindTexture(GL_TEXTURE_2D, texturas[k]);
            for (int n = 0; n < NIVEIS; ++n) {
                const size_t t = tamanhoComprimido(LADO >> n);
                glCompressedTexImage2D(GL_TEXTURE_2D, n, COMPRIMIDO[k], LADO >> n, LADO >> n, 0, static_cast<GLsizei>(t), p);
                p += t;
            }
            configurarFiltro(GL_LINEAR_MIPMAP_LINEAR);
        }
        bytes = dados.size() - sizeof(CabecalhoAtlas);
    }

    // Monta o conteúdo do arquivo a partir das fotos que estão na GPU.
    std::vector<char> comprimirTudo(uint64_t origem) const {
        std::vector<char> dados(tamanhoArquivo());
        CabecalhoAtlas c;
        c.grade = static_cast<uint32_t>(GRADE);
        c.foto = static_cast<uint32_t>(FOTO);
        for (int i = 0; i < 3; ++i) c.centro[i] = centro[i];
        c.raio = raio;
        c.caixa[0] = caixa.x;
        c.caixa[1] = caixa.y;
        c.origem = origem;
        std::memcpy(dados.data(), &c, sizeof c);
        char* p = dados.data() + sizeof c;
        std::vector<uint8_t> pixels(static_cast<size_t>(LADO) * static_cast<size_t>(LADO) * 4);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        for (size_t k = 0; k < TOTAL; ++k) {
            glBindTexture(GL_TEXTURE_2D, texturas[k]);
            for (int n = 0; n < NIVEIS; ++n) {
                glGetTexImage(GL_TEXTURE_2D, n, FORMATO[k], GL_UNSIGNED_BYTE, pixels.data());
                comprimir(pixels.data(), LADO >> n, static_cast<int>(BYTES_PIXEL[k]), reinterpret_cast<uint8_t*>(p));
                p += tamanhoComprimido(LADO >> n);
            }
        }
        return dados;
    }

    void gerarMipmaps() const {
        for (GLuint t : texturas) {
            glBindTexture(GL_TEXTURE_2D, t);
            configurarFiltro(GL_LINEAR_MIPMAP_LINEAR);
            glGenerateMipmap(GL_TEXTURE_2D);
        }
    }

    void configurarFiltro(GLint reducao) const {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, reducao);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, NIVEIS - 1);
    }

    void gerar(const Modelo& modelo) {
        centro = modelo.centro() + modelo.apoio();
        caixa = modelo.caixa();
        raio = modelo.raio * 1.05f; // margem para uma foto não vazar na outra
        GLint fboAnterior, viewport[4];
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fboAnterior);
        glGetIntegerv(GL_VIEWPORT, viewport);

        // Cada foto é tirada com o dobro do tamanho e reduzida: isso suaviza as bordas.
        const int GRANDE = FOTO * 2;
        std::array<GLuint, TOTAL> rascunho{};
        GLuint fbo[2], profundidade;
        glGenFramebuffers(2, fbo);
        glGenRenderbuffers(1, &profundidade);
        glBindRenderbuffer(GL_RENDERBUFFER, profundidade);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, GRANDE, GRANDE);
        criarAlvos(fbo[0], rascunho, GRANDE);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, profundidade);
        conferir();
        criarAlvos(fbo[1], texturas, LADO);
        conferir();

        const GLuint programa = criarPrograma("modelo.vert", "atlas_gravar.frag");
        glUseProgram(programa);
        uniforme(programa, "uNatural", natural ? 1 : 0);
        uniforme(programa, "uModelo", glm::translate(glm::mat4(1.0f), modelo.apoio()));
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glEnable(GL_FRAMEBUFFER_SRGB); // grava a cor em sRGB e reduz em luz linear
        glClearColor(0, 0, 0, 0);
        const GLenum todos[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
        for (int j = 0; j < GRADE; ++j)
            for (int i = 0; i < GRADE; ++i) {
                glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
                glDrawBuffers(TOTAL, todos);
                glViewport(0, 0, GRANDE, GRANDE);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                uniforme(programa, "uViewProj", camera(direcao(i, j)));
                modelo.desenhar(programa, 1);

                glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo[1]);
                for (GLenum t : todos) {
                    glReadBuffer(t);
                    glDrawBuffers(1 + static_cast<GLsizei>(t - GL_COLOR_ATTACHMENT0), soEste(t).data());
                    glBlitFramebuffer(0, 0, GRANDE, GRANDE, i * FOTO, j * FOTO, (i + 1) * FOTO, (j + 1) * FOTO, GL_COLOR_BUFFER_BIT, GL_LINEAR);
                }
            }
        glDisable(GL_FRAMEBUFFER_SRGB);

        glDeleteTextures(TOTAL, rascunho.data());
        glDeleteRenderbuffers(1, &profundidade);
        glDeleteFramebuffers(2, fbo);
        glDeleteProgram(programa);
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fboAnterior));
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
    }

    // Câmera sem perspectiva, olhando para o centro a partir da direção d.
    glm::mat4 camera(glm::vec3 d) const {
        const glm::vec3 cima = d.y > 0.999f ? glm::vec3(0, 0, -1) : glm::vec3(0, 1, 0);
        return glm::ortho(-raio, raio, -raio, raio, 0.0f, 2 * raio) * glm::lookAt(centro + d * raio, centro, cima);
    }
    static std::array<GLenum, TOTAL> soEste(GLenum alvo) {
        std::array<GLenum, TOTAL> r{GL_NONE, GL_NONE, GL_NONE};
        r[alvo - GL_COLOR_ATTACHMENT0] = alvo;
        return r;
    }
    void criarAlvos(GLuint fbo, std::array<GLuint, TOTAL>& t, int lado) const {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glGenTextures(TOTAL, t.data());
        for (size_t k = 0; k < TOTAL; ++k) {
            glBindTexture(GL_TEXTURE_2D, t[k]);
            glTexImage2D(GL_TEXTURE_2D, 0, INTERNO[k], lado, lado, 0, FORMATO[k], GL_UNSIGNED_BYTE, nullptr);
            configurarFiltro(GL_LINEAR);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + static_cast<GLenum>(k), GL_TEXTURE_2D, t[k], 0);
        }
    }
    static void conferir() {
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("framebuffer do atlas incompleto");
    }
};
