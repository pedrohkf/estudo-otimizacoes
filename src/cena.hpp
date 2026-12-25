#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "camera.hpp"
#include "especie.hpp"
#include "malhas.hpp"
#include "shader.hpp"
#include "suavizacao.hpp"
#include "terreno.hpp"

enum class Modo { AUTOMATICO, TRES_D, IMPOSTOR };

struct Ajustes {
    Modo modo = Modo::AUTOMATICO;
    float alcance = 1;            // multiplica a distância em que cada espécie deixa de ser 3D
    bool descarte = true;         // não desenhar o que está fora da tela
    bool realce = false;          // pinta os impostores
    int msaa = 2;                 // pontos por pixel: 0, 2 ou 4
    bool fxaa = false;
    int resolucao = 100;          // % da largura e da altura; menos pixels, mais FPS
    bool resolucaoAuto = true;    // na janela, muda a resolução para manter 60 FPS
};

// Onde desenhar o personagem.
struct Figura { glm::vec3 pes{0}; float giro = 0; bool visivel = false; };

// Os 6 planos que delimitam o que a câmera vê.
struct Visao {
    std::array<glm::vec4, 6> planos;

    explicit Visao(const glm::mat4& vp) {
        const glm::mat4 t = glm::transpose(vp);
        planos = {t[3] + t[0], t[3] - t[0], t[3] + t[1], t[3] - t[1], t[3] + t[2], t[3] - t[2]};
        for (glm::vec4& p : planos) p /= glm::length(glm::vec3(p));
    }
    bool ve(glm::vec3 centro, float raio) const {
        return std::all_of(planos.begin(), planos.end(), [&](const glm::vec4& p) { return glm::dot(glm::vec3(p), centro) + p.w > -raio; });
    }
};

class Cena {
    GLuint pbr = criarPrograma("modelo.vert", "modelo.frag");
    GLuint impostor = criarPrograma("impostor.vert", "impostor.frag");
    GLuint chao = criarPrograma("chao.vert", "chao.frag");
    GLuint solo = criarPrograma("solido.vert", "terreno.frag");
    GLuint ceu = criarPrograma("ceu.vert", "ceu.frag");
    GLuint pele = criarPrograma("solido.vert", "personagem.frag");
    GLuint vaoChao = 0, ruido = 0;
    const Terreno& terreno;
    MalhaSimples relevo;
    Boneco boneco;
    Suavizacao suavizacao;

    // O que todos os shaders da cena precisam saber.
    struct Quadro { glm::mat4 vp; glm::vec3 camera, luz, fundo; float nevoa, mata; };

    static void comuns(GLuint p, const Quadro& q) {
        glUseProgram(p);
        uniforme(p, "uViewProj", q.vp);
        uniforme(p, "uCamera", q.camera);
        uniforme(p, "uDirLuz", q.luz);
        uniforme(p, "uFundo", q.fundo);
        uniforme(p, "uNevoa", q.nevoa);
        uniforme(p, "uSol", glm::normalize(q.luz));
        uniforme(p, "uMata", q.mata);
    }

public:
    std::vector<std::unique_ptr<Especie>> especies;
    bool mata = false; // névoa próxima, sol entre as copas e chão de folhas
    static constexpr float FIM_DA_NEVOA = 110; // na mata, daqui em diante não se vê nada
    int visiveis = 0;

    // Cronômetro por etapa, ligado só no --medir. Guarda um carimbo de tempo da
    // GPU no fim de cada uma.
    struct Marca { std::string nome; GLuint consulta; };
    std::vector<Marca> marcas;
    bool marcando = false;
    void marcar(const std::string& nome) {
        if (!marcando) return;
        marcas.push_back({nome, 0});
        glGenQueries(1, &marcas.back().consulta);
        glQueryCounter(marcas.back().consulta, GL_TIMESTAMP);
    }

    Cena(const std::vector<Receita>& receitas, ModoAtlas modoAtlas, const Terreno& t) : terreno(t), relevo(malhaTerreno(t)) {
        glGenVertexArrays(1, &vaoChao);
        criarRuido();
        for (const Receita& r : receitas) especies.push_back(std::make_unique<Especie>(r, modoAtlas));
    }

    template <class F> auto somar(F&& f) const {
        decltype(f(*especies[0])) s{};
        for (const auto& e : especies) s += f(*e);
        return s;
    }
    int total() const { return static_cast<int>(somar([](const Especie& e) { return e.todas.size(); })); }
    int em3d() const { return somar([](const Especie& e) { return e.perto.total() + e.meio.total(); }); }
    int impostores() const { return somar([](const Especie& e) { return e.longe.total(); }); }
    size_t triangulos() const { return somar([](const Especie& e) { return e.triangulos(); }) + (terreno.plano ? 2 : static_cast<size_t>(relevo.indices) / 3); }
    int chamadas() const { return somar([](const Especie& e) { return e.chamadas(); }) + 1; }

    // Quantos objetos de uma espécie aparecem, para um total pedido.
    size_t parcela(const Especie& e, int quantidade) const {
        if (e.soFoto) return e.todas.size(); // a paisagem aparece sempre
        const size_t t = static_cast<size_t>(std::max(total(), 1));
        return std::min(e.todas.size(), (e.todas.size() * static_cast<size_t>(quantidade) + t - 1) / t);
    }

    void desenhar(const Camera& c, int largura, int altura, int quantidade, const Ajustes& a, const Figura& figura = {}) {
        const Quadro q{c.projecao(static_cast<float>(largura) / static_cast<float>(altura)) * c.view(), c.posicao, mata ? glm::vec3(0.45f, 0.80f, -0.62f) : glm::vec3(0.5f, 1.0f, 0.7f), {0.53f, 0.66f, 0.80f}, terreno.plano ? 0.0f : 0.8f, mata ? 1.0f : 0.0f};
        const Visao visao(q.vp);
        visiveis = 0;
        for (const auto& e : especies) separar(*e, visao, c.posicao, parcela(*e, quantidade), a);

        marcar("");
        const glm::ivec2 tela = suavizacao.comecar(largura, altura, a.msaa, a.fxaa, a.resolucao);
        glViewport(0, 0, tela.x, tela.y);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glClearColor(q.fundo.r, q.fundo.g, q.fundo.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Os mais próximos primeiro: eles tampam os de trás e poupam pixels.
        comuns(pbr, q);
        usarTextura(pbr, "uSombra", 3, ruido);
        for (const auto& e : especies) {
            if (!e->perto.total() && !e->meio.total()) continue;
            e->perto.enviar();
            e->meio.enviar();
            uniforme(pbr, "uModelo", glm::translate(glm::mat4(1.0f), e->modelo.apoio()));
            if (e->perto.total()) e->modelo.desenhar(pbr, e->perto.total(), a.msaa > 0);
            if (e->meio.total()) e->modelo.desenhar(pbr, e->meio.total(), a.msaa > 0, true);
            marcar(e->nome);
        }
        if (figura.visivel) {
            comuns(pele, q);
            usarTextura(pele, "uSombra", 3, ruido);
            uniforme(pele, "uModelo", glm::rotate(glm::translate(glm::mat4(1.0f), figura.pes), figura.giro, {0, 1, 0}));
            uniforme(pele, "uCor", glm::vec3(0.75f, 0.22f, 0.06f));
            boneco.corpo.desenhar();
            uniforme(pele, "uCor", glm::vec3(0.02f, 0.03f, 0.05f));
            boneco.viseira.desenhar();
        }
        desenharImpostores(q, a, false);
        marcar("impostores");

        if (terreno.plano) { // chão liso das medições
            comuns(chao, q);
            glBindVertexArray(vaoChao);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        } else {
            comuns(solo, q);
            uniforme(solo, "uModelo", glm::mat4(1.0f));
            uniforme(solo, "uPes", figura.visivel ? figura.pes : glm::vec3(0, -1000, 0));
            usarTextura(solo, "uRuido", 0, ruido);
            usarTextura(solo, "uSombra", 3, ruido);
            relevo.desenhar();
        }
        marcar("chao");
        if (mata) { // só onde nada foi desenhado
            comuns(ceu, q);
            uniforme(ceu, "uTelaParaMundo", glm::inverse(q.vp));
            glDepthFunc(GL_LEQUAL);
            glBindVertexArray(vaoChao);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            glDepthFunc(GL_LESS);
            marcar("ceu");
        }
        // As montanhas vêm depois do chão: a parte atrás dos morros nem é calculada.
        Quadro fundo = q;
        fundo.nevoa *= 0.55f; // com a névoa inteira, sumiriam no céu
        desenharImpostores(fundo, a, true);
        marcar("montanhas");
        suavizacao.terminar();
        marcar("suavizacao");
    }

private:
    // Decide, para cada objeto, se ele é 3D, impostor, os dois ou nenhum.
    void separar(Especie& e, const Visao& visao, const glm::vec3& camera, size_t quantos, const Ajustes& a) {
        e.perto.itens.clear();
        e.meio.itens.clear();
        e.longe.itens.clear();
        for (size_t i = 0; i < quantos; ++i) {
            Instancia o = e.todas[i];
            const float cg = std::cos(o.giro), sg = std::sin(o.giro);
            const glm::vec3 girado(cg * e.centro.x + sg * e.centro.z, e.centro.y, cg * e.centro.z - sg * e.centro.x);
            const glm::vec3 centro = girado * o.escala + o.lugar;
            if (a.descarte && !visao.ve(centro, e.raio * o.escala)) continue;
            if (mata && !e.soFoto && glm::distance(centro, camera) - e.raio * o.escala > FIM_DA_NEVOA) continue;
            const float limite = e.distancia * a.alcance * (e.pelaEscala ? o.escala : 1.0f);
            const float faixa = limite * 0.2f; // a troca acontece aos poucos, nesta distância
            if (e.soFoto) o.mistura = 0;
            else if (a.modo == Modo::TRES_D) o.mistura = 1;
            else if (a.modo == Modo::IMPOSTOR && e.atlas) o.mistura = 0;
            else o.mistura = glm::clamp(1 - (glm::distance(centro, camera) - limite) / faixa, 0.0f, 1.0f);
            // Entre o completo e a foto: a versão com menos galhos. O descarte de
            // pixels é igual ao da foto, então as trocas não podem coincidir.
            const float dist = glm::distance(centro, camera), detalhe = std::min(e.detalhe * a.alcance, limite * 0.8f);
            const float inteiro = e.detalhe > 0 && a.modo == Modo::AUTOMATICO ? glm::clamp(1 - (dist - detalhe) / (detalhe * 0.2f), 0.0f, 1.0f) : 1.0f;
            if (inteiro < 1 && o.mistura > 0) {
                Instancia s = o;
                if (inteiro > 0) s.mistura = -inteiro; // ocupa o que a completa deixa
                e.meio.itens.push_back(s);
            }
            if (o.mistura > 0 && inteiro > 0) {
                Instancia c = o;
                c.mistura = std::min(o.mistura, inteiro);
                e.perto.itens.push_back(c);
            }
            if (o.mistura < 1 && e.atlas) e.longe.itens.push_back(o);
            visiveis += o.mistura > 0 || e.atlas;
        }
        // Do mais perto para o mais longe: o que fica escondido nem é calculado.
        const auto porDistancia = [&](const Instancia& x, const Instancia& y) {
            const glm::vec3 p = x.lugar - camera, q = y.lugar - camera;
            return glm::dot(p, p) < glm::dot(q, q);
        };
        std::sort(e.perto.itens.begin(), e.perto.itens.end(), porDistancia);
        std::sort(e.meio.itens.begin(), e.meio.itens.end(), porDistancia);
        std::sort(e.longe.itens.begin(), e.longe.itens.end(), porDistancia);
    }

    // Cada objeto vira 2 triângulos, com as fotos do atlas da espécie.
    void desenharImpostores(const Quadro& q, const Ajustes& a, bool paisagem) const {
        comuns(impostor, q);
        uniforme(impostor, "uPaisagem", paisagem ? 1 : 0);
        uniforme(impostor, "uMsaa", a.msaa > 0 ? 1 : 0);
        uniforme(impostor, "uRealce", a.realce ? 1.0f : 0.0f);
        if (a.msaa > 0) {
            glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE); // alfa 0.5 liga metade dos pontos
            glEnable(GL_SAMPLE_ALPHA_TO_ONE);      // e a cor é gravada opaca
        }
        for (const auto& e : especies) {
            if (!e->longe.total() || e->soFoto != paisagem) continue;
            e->longe.enviar();
            uniforme(impostor, "uNatural", e->atlas->natural ? 1 : 0);
            uniforme(impostor, "uCentro", e->atlas->centro);
            uniforme(impostor, "uGrade", static_cast<float>(e->atlas->GRADE));
            uniforme(impostor, "uPixelsFoto", static_cast<float>(e->atlas->FOTO));
            uniforme(impostor, "uRaio", e->atlas->raio);
            uniforme(impostor, "uCaixa", e->caixa * 1.02f);
            usarTextura(impostor, "uCor", 0, e->atlas->texturas[Atlas::COR]);
            usarTextura(impostor, "uNormalProfundidade", 1, e->atlas->texturas[Atlas::NORMAL_PROFUNDIDADE]);
            usarTextura(impostor, "uRugMetal", 2, e->atlas->texturas[Atlas::RUG_METAL]);
            glBindVertexArray(e->vaoImpostor);
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, e->longe.total());
        }
        glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        glDisable(GL_SAMPLE_ALPHA_TO_ONE);
    }

    void criarRuido() {
        std::vector<uint8_t> v(256 * 256);
        uint32_t s = 88172645;
        for (uint8_t& x : v) {
            s ^= s << 13;
            s ^= s >> 17;
            s ^= s << 5;
            x = static_cast<uint8_t>(s >> 24);
        }
        glGenTextures(1, &ruido);
        glBindTexture(GL_TEXTURE_2D, ruido);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 256, 256, 0, GL_RED, GL_UNSIGNED_BYTE, v.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    }
};
