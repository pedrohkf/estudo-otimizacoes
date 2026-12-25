#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <numeric>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <cgltf.h>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h>
#include "shader.hpp"

struct VerticeModelo {
    glm::vec3 posicao{0}, normal{0, 1, 0};
    glm::vec4 tangente{0}; // w = 0 quer dizer "sem tangente": o shader ignora o normal map
    glm::vec2 uv{0};
};

// Como preparar o modelo ao abrir.
struct OpcoesModelo {
    enum class Folhas { COPA, CIMA };
    bool natural = false;          // planta ou pedra: sem metal, com folhas e apoiada pelo tronco
    Folhas folhas = Folhas::COPA;  // COPA: luz como em uma bola de folhas. CIMA: como no chão, para capim
    float recorte = 0;             // fica só com as peças até esta distância do centro; 0 = tudo
    glm::vec3 tom{1};              // multiplica a cor, para os modelos combinarem entre si
    int galhosLonge = 0;           // árvore: triângulos de madeira na versão simplificada; 0 = não criar
};

struct Material {
    GLuint cor = 0, metalRugosidade = 0, normal = 0;
    glm::vec4 fatorCor{1};
    float metal = 1, rugosidade = 1;
    float corteAlfa = 0; // 0 = opaco
    bool folha = false, doisLados = false;
};

// Pedaço do modelo desenhado com um único material (uma chamada de desenho).
struct Parte {
    GLuint vao = 0;
    GLsizei indices = 0;
    Material material;
};

class Modelo {
public:
    std::vector<Parte> partes, partesSimples;
    size_t triangulosSimples = 0;
    glm::vec3 minimo{1e30f}, maximo{-1e30f};
    float raio = 0;                  // da esfera que envolve o modelo, a partir do centro
    float raioTronco = 0;            // na altura do peito, se for árvore
    std::vector<glm::vec3> solido;   // vértices e índices para a física, já apoiados no chão
    std::vector<uint32_t> indicesSolido;
    size_t triangulos = 0, bytesMalha = 0, bytesTexturas = 0;

    Modelo() = default; // vazio
    explicit Modelo(const std::string& caminho, const OpcoesModelo& op = {}) : opcoes(op) {
        cgltf_options leitura{};
        cgltf_data* bruto = nullptr;
        if (cgltf_parse_file(&leitura, caminho.c_str(), &bruto) != cgltf_result_success)
            throw std::runtime_error("nao consegui ler o modelo " + caminho);
        const std::unique_ptr<cgltf_data, decltype(&cgltf_free)> dados(bruto, cgltf_free);
        if (cgltf_load_buffers(&leitura, bruto, caminho.c_str()) != cgltf_result_success || cgltf_validate(bruto) != cgltf_result_success)
            throw std::runtime_error("modelo invalido: " + caminho);

        branca = criarTextura(std::vector<unsigned char>{255, 255, 255, 255}.data(), 1, 1, false);
        normalPlana = criarTextura(std::vector<unsigned char>{128, 128, 255, 255}.data(), 1, 1, false);
        bytesTexturas = 0; // não conta as duas texturas de 1 pixel

        for (size_t i = 0; i < bruto->nodes_count; ++i) {
            const cgltf_node& no = bruto->nodes[i];
            if (!no.mesh) continue;
            glm::mat4 m;
            cgltf_node_transform_world(&no, glm::value_ptr(m));
            for (size_t p = 0; p < no.mesh->primitives_count; ++p) juntar(no.mesh->primitives[p], m);
        }
        if (opcoes.recorte > 0) recortar();
        medirForma();
        if (grupos.empty()) throw std::runtime_error("o modelo nao tem triangulos: " + caminho);
        ajustarFolhas();
        for (const Grupo& g : grupos) {
            triangulos += g.indices.size() / 3;
            partes.push_back(enviar(g));
        }
        separarSolido();
        if (opcoes.galhosLonge > 0) simplificar();
        grupos = {};
        std::printf("Modelo %s: %zu triangulos em %zu partes | malha %.1f MB | texturas %.1f MB na GPU | %.2f x %.2f x %.2f m\n",
                    caminho.substr(caminho.rfind('/') + 1).c_str(), triangulos, partes.size(), bytesMalha / 1e6, bytesTexturas / 1e6,
                    maximo.x - minimo.x, maximo.y - minimo.y, maximo.z - minimo.z);
    }

    // Devolve a memória da GPU. O modelo não pode mais ser desenhado.
    void liberar() {
        for (const auto* lista : {&partes, &partesSimples})
            for (const Parte& p : *lista) glDeleteVertexArrays(1, &p.vao);
        glDeleteBuffers(static_cast<GLsizei>(buffers.size()), buffers.data());
        glDeleteTextures(static_cast<GLsizei>(texturas.size()), texturas.data());
        *this = Modelo();
    }

    // Meia largura, em qualquer giro, e meia altura.
    glm::vec2 caixa() const {
        const glm::vec3 meia = (maximo - minimo) / 2.0f;
        return {std::min(glm::length(glm::vec2(meia.x, meia.z)), raio * 1.05f), meia.y};
    }
    glm::vec3 centro() const { return (minimo + maximo) / 2.0f; }

    // Deslocamento que põe a base no chão e o eixo do giro na origem: o tronco,
    // em plantas e pedras, ou o meio do modelo nos outros.
    glm::vec3 apoio() const { return {-eixo.x, -minimo.y, -eixo.y}; }

    // Uma chamada por material desenha todos os objetos: isso é o instancing.
    void desenhar(GLuint programa, int quantidade, bool msaa = false, bool simples = false) const {
        for (const Parte& p : simples ? partesSimples : partes) {
            const Material& m = p.material;
            usarTextura(programa, "uTexCor", 0, m.cor);
            usarTextura(programa, "uTexMetalRug", 1, m.metalRugosidade);
            usarTextura(programa, "uTexNormal", 2, m.normal);
            uniforme(programa, "uFatorCor", m.fatorCor);
            uniforme(programa, "uMetal", m.metal);
            uniforme(programa, "uRugosidade", m.rugosidade);
            uniforme(programa, "uCorteAlfa", m.corteAlfa);
            uniforme(programa, "uFolha", m.folha ? 1 : 0);
            uniforme(programa, "uSuave", msaa ? 1 : 0);
            if (m.doisLados) glDisable(GL_CULL_FACE);
            if (m.folha && msaa) {
                glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                glEnable(GL_SAMPLE_ALPHA_TO_ONE);
            }
            glBindVertexArray(p.vao);
            glDrawElementsInstanced(GL_TRIANGLES, p.indices, GL_UNSIGNED_INT, nullptr, quantidade);
            glEnable(GL_CULL_FACE);
            glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            glDisable(GL_SAMPLE_ALPHA_TO_ONE);
        }
    }

private:
    // Tudo que usa o mesmo material vira uma malha só. Uma árvore pode vir com
    // centenas de galhos separados, e cada um seria uma chamada de desenho.
    struct Grupo {
        const cgltf_material* origem;
        Material material;
        std::vector<VerticeModelo> vertices;
        std::vector<GLuint> indices;
    };
    OpcoesModelo opcoes;
    std::vector<Grupo> grupos;
    glm::vec2 eixo{0};
    GLuint branca = 0, normalPlana = 0;
    std::vector<GLuint> buffers, texturas;
    std::map<std::pair<const cgltf_image*, bool>, GLuint> cache;

    GLuint criarTextura(const unsigned char* rgba, int l, int a, bool srgb) {
        GLuint t;
        glGenTextures(1, &t);
        texturas.push_back(t);
        glBindTexture(GL_TEXTURE_2D, t);
        // Cor é salva em sRGB. A GPU converte para luz linear ao ler a textura.
        glTexImage2D(GL_TEXTURE_2D, 0, srgb ? GL_SRGB8_ALPHA8 : GL_RGBA8, l, a, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        bytesTexturas += static_cast<size_t>(l) * static_cast<size_t>(a) * 4 * 4 / 3; // os mipmaps somam 1/3
        return t;
    }

    // O fundo transparente de uma folha costuma ser branco ou preto, e vaza para
    // a borda quando a textura diminui. Aqui ele recebe a cor da folha mais perto:
    // reduz a imagem contando só o que é opaco e usa o resultado no que é fundo.
    static void preencherFundo(unsigned char* px, int l, int a) {
        struct Nivel { int l, a; std::vector<glm::vec4> cor; };
        std::vector<Nivel> n{{l, a, std::vector<glm::vec4>(static_cast<size_t>(l) * static_cast<size_t>(a))}};
        for (size_t i = 0; i < n[0].cor.size(); ++i)
            if (px[i * 4 + 3] >= 128) n[0].cor[i] = {px[i * 4], px[i * 4 + 1], px[i * 4 + 2], 1};
        while (n.back().l > 1 || n.back().a > 1) {
            const Nivel& m = n.back();
            Nivel r{std::max(m.l / 2, 1), std::max(m.a / 2, 1), {}};
            r.cor.resize(static_cast<size_t>(r.l) * static_cast<size_t>(r.a));
            for (int y = 0; y < r.a; ++y)
                for (int x = 0; x < r.l; ++x) {
                    glm::vec4 s(0);
                    for (int k = 0; k < 4; ++k) s += m.cor[static_cast<size_t>(std::min(y * 2 + k / 2, m.a - 1)) * static_cast<size_t>(m.l) + static_cast<size_t>(std::min(x * 2 + k % 2, m.l - 1))];
                    r.cor[static_cast<size_t>(y) * static_cast<size_t>(r.l) + static_cast<size_t>(x)] = s.a > 0 ? s / s.a : s;
                }
            n.push_back(std::move(r));
        }
        for (int y = 0; y < a; ++y)
            for (int x = 0; x < l; ++x) {
                unsigned char* p = px + (static_cast<size_t>(y) * static_cast<size_t>(l) + static_cast<size_t>(x)) * 4;
                if (p[3] >= 128) continue;
                for (size_t k = 1; k < n.size(); ++k) {
                    const glm::vec4 c = n[k].cor[static_cast<size_t>(std::min(y >> k, n[k].a - 1)) * static_cast<size_t>(n[k].l) + static_cast<size_t>(std::min(x >> k, n[k].l - 1))];
                    if (c.a <= 0) continue;
                    for (int i = 0; i < 3; ++i) p[i] = static_cast<unsigned char>(c[i]);
                    break;
                }
            }
    }

    GLuint textura(const cgltf_texture_view& tv, bool srgb, GLuint padrao) {
        if (!tv.texture || !tv.texture->image) return padrao;
        const cgltf_image* img = tv.texture->image;
        const auto chave = std::make_pair(img, srgb);
        if (const auto it = cache.find(chave); it != cache.end()) return it->second;
        if (!img->buffer_view) throw std::runtime_error("textura fora do arquivo: exporte o modelo como .glb");
        int l, a, canais;
        const std::unique_ptr<unsigned char, decltype(&stbi_image_free)> px(
            stbi_load_from_memory(cgltf_buffer_view_data(img->buffer_view), static_cast<int>(img->buffer_view->size), &l, &a, &canais, 4),
            stbi_image_free);
        if (!px) throw std::runtime_error(std::string("textura invalida: ") + stbi_failure_reason());
        if (canais == 4 && srgb) preencherFundo(px.get(), l, a);
        return cache[chave] = criarTextura(px.get(), l, a, srgb);
    }

    Material material(const cgltf_material* m) {
        Material r;
        r.cor = r.metalRugosidade = branca;
        r.normal = normalPlana;
        if (!m) return r;
        if (m->has_pbr_metallic_roughness) {
            const auto& pbr = m->pbr_metallic_roughness;
            r.cor = textura(pbr.base_color_texture, true, branca);
            r.metalRugosidade = textura(pbr.metallic_roughness_texture, false, branca);
            r.fatorCor = glm::make_vec4(pbr.base_color_factor);
            r.metal = pbr.metallic_factor;
            r.rugosidade = pbr.roughness_factor;
        }
        if (m->has_pbr_specular_glossiness) { // formato antigo: aproveita a cor
            r.cor = textura(m->pbr_specular_glossiness.diffuse_texture, true, branca);
            r.fatorCor = glm::make_vec4(m->pbr_specular_glossiness.diffuse_factor);
            r.rugosidade = 0.9f;
        }
        r.normal = textura(m->normal_texture, false, normalPlana);
        if (m->alpha_mode == cgltf_alpha_mode_mask) r.corteAlfa = m->alpha_cutoff;
        // Transparência misturada exigiria ordenar tudo; em folhas, o recorte basta.
        if (m->alpha_mode == cgltf_alpha_mode_blend) r.corteAlfa = 0.4f;
        if (opcoes.natural) {
            r.metal = 0;
            r.fatorCor *= glm::vec4(opcoes.tom, 1);
            r.folha = r.corteAlfa > 0;
            r.doisLados = m->double_sided;
        }
        return r;
    }

    void juntar(const cgltf_primitive& p, const glm::mat4& m) {
        if (p.type != cgltf_primitive_type_triangles) return;
        const cgltf_accessor* pos = cgltf_find_accessor(&p, cgltf_attribute_type_position, 0);
        if (!pos) return;
        const cgltf_accessor* nor = cgltf_find_accessor(&p, cgltf_attribute_type_normal, 0);
        const cgltf_accessor* tan = cgltf_find_accessor(&p, cgltf_attribute_type_tangent, 0);
        const cgltf_accessor* uv = cgltf_find_accessor(&p, cgltf_attribute_type_texcoord, 0);

        auto g = std::find_if(grupos.begin(), grupos.end(), [&](const Grupo& x) { return x.origem == p.material; });
        if (g == grupos.end()) g = grupos.insert(grupos.end(), Grupo{p.material, material(p.material), {}, {}});
        const size_t inicio = g->vertices.size();

        const glm::mat3 m3(m), mNormal = glm::transpose(glm::inverse(m3));
        for (size_t i = 0; i < pos->count; ++i) {
            VerticeModelo v;
            cgltf_accessor_read_float(pos, i, &v.posicao.x, 3);
            v.posicao = glm::vec3(m * glm::vec4(v.posicao, 1));
            if (nor) cgltf_accessor_read_float(nor, i, &v.normal.x, 3);
            v.normal = glm::normalize(mNormal * v.normal);
            if (tan) {
                cgltf_accessor_read_float(tan, i, &v.tangente.x, 4);
                v.tangente = glm::vec4(m3 * glm::vec3(v.tangente), v.tangente.w);
            }
            if (uv) cgltf_accessor_read_float(uv, i, &v.uv.x, 2);
            g->vertices.push_back(v);
        }
        const size_t n = (p.indices ? p.indices->count : pos->count) / 3 * 3;
        const bool espelhado = glm::determinant(m3) < 0; // inverte o lado da frente
        for (size_t i = 0; i < n; ++i) {
            const size_t k = espelhado && i % 3 ? i - i % 3 + (3 - i % 3) : i;
            g->indices.push_back(static_cast<GLuint>(inicio + (p.indices ? cgltf_accessor_read_index(p.indices, k) : k)));
        }
    }

    // Para cada vértice, um número que identifica a peça solta de que ele faz parte.
    static std::vector<GLuint> pecas(const Grupo& g) {
        std::vector<GLuint> pai(g.vertices.size());
        std::iota(pai.begin(), pai.end(), 0u);
        const auto raiz = [&](GLuint i) {
            while (pai[i] != i) i = pai[i] = pai[pai[i]];
            return i;
        };
        for (size_t i = 0; i < g.indices.size(); i += 3)
            for (size_t k = 1; k < 3; ++k) pai[raiz(g.indices[i + k])] = raiz(g.indices[i]);
        for (GLuint i = 0; i < pai.size(); ++i) pai[i] = raiz(i);
        return pai;
    }

    // Versão mais leve da árvore: todas as folhas e só os galhos maiores. Os
    // galhinhos gastam a maior parte dos triângulos e ficam escondidos na copa.
    void simplificar() {
        for (Grupo& g : grupos) {
            if (!g.material.folha) {
                const std::vector<GLuint> peca = pecas(g);
                struct Galho { float area = 0; int triangulos = 0; };
                std::map<GLuint, Galho> galhos;
                for (size_t i = 0; i < g.indices.size(); i += 3) {
                    const glm::vec3 a = g.vertices[g.indices[i]].posicao, b = g.vertices[g.indices[i + 1]].posicao, c = g.vertices[g.indices[i + 2]].posicao;
                    Galho& x = galhos[peca[g.indices[i]]];
                    x.area += glm::length(glm::cross(b - a, c - a));
                    ++x.triangulos;
                }
                std::vector<std::pair<float, GLuint>> ordem;
                for (const auto& [id, x] : galhos) ordem.emplace_back(x.area, id);
                std::sort(ordem.rbegin(), ordem.rend());
                int usados = 0;
                std::set<GLuint> ficam;
                for (const auto& [area, id] : ordem)
                    if ((usados += galhos[id].triangulos) <= opcoes.galhosLonge) ficam.insert(id);
                    else break;
                std::vector<GLuint> novos;
                for (size_t i = 0; i < g.indices.size(); i += 3)
                    if (ficam.count(peca[g.indices[i]])) novos.insert(novos.end(), {g.indices[i], g.indices[i + 1], g.indices[i + 2]});
                g.indices = std::move(novos);
            }
            if (g.indices.empty()) continue;
            triangulosSimples += g.indices.size() / 3;
            partesSimples.push_back(enviar(g));
        }
    }

    // Separa as peças soltas (cada tufo de capim) e joga fora as distantes.
    void recortar() {
        glm::vec3 a(1e30f), b(-1e30f);
        for (const Grupo& g : grupos)
            for (const VerticeModelo& v : g.vertices) a = glm::min(a, v.posicao), b = glm::max(b, v.posicao);
        const glm::vec3 meio = (a + b) / 2.0f;
        for (Grupo& g : grupos) {
            const std::vector<GLuint> peca = pecas(g);
            std::vector<glm::vec3> soma(peca.size(), glm::vec3(0));
            for (GLuint i = 0; i < peca.size(); ++i) soma[peca[i]] += glm::vec3(g.vertices[i].posicao.x, g.vertices[i].posicao.z, 1);
            std::vector<GLuint> ficam;
            for (size_t i = 0; i < g.indices.size(); i += 3) {
                const glm::vec3 s = soma[peca[g.indices[i]]];
                if (glm::distance(glm::vec2(s) / s.z, glm::vec2(meio.x, meio.z)) > opcoes.recorte) continue;
                ficam.insert(ficam.end(), g.indices.begin() + static_cast<long>(i), g.indices.begin() + static_cast<long>(i) + 3);
            }
            g.indices = std::move(ficam);
        }
    }

    void medirForma() {
        // Tira os vértices que nenhum triângulo usa e os grupos que ficaram vazios.
        for (Grupo& g : grupos) {
            std::vector<GLuint> novo(g.vertices.size(), ~0u);
            std::vector<VerticeModelo> v;
            for (GLuint& i : g.indices) {
                if (novo[i] == ~0u) {
                    novo[i] = static_cast<GLuint>(v.size());
                    v.push_back(g.vertices[i]);
                }
                i = novo[i];
            }
            g.vertices = std::move(v);
        }
        std::erase_if(grupos, [](const Grupo& g) { return g.indices.empty(); });
        const auto todos = [&](auto&& f) {
            for (const Grupo& g : grupos)
                for (const VerticeModelo& v : g.vertices) f(v.posicao, g.material.folha);
        };
        todos([&](glm::vec3 p, bool) { minimo = glm::min(minimo, p), maximo = glm::max(maximo, p); });
        todos([&](glm::vec3 p, bool) { raio = std::max(raio, glm::length(p - centro())); });
        eixo = {centro().x, centro().z};
        const bool arvore = opcoes.natural && std::any_of(grupos.begin(), grupos.end(), [](const Grupo& g) { return g.material.folha; })
                            && std::any_of(grupos.begin(), grupos.end(), [](const Grupo& g) { return !g.material.folha; });
        if (!arvore) return;
        // O tronco: vértices da madeira entre 3% e 8% da altura.
        const float h = maximo.y - minimo.y;
        glm::vec2 soma(0);
        float n = 0;
        const auto tronco = [&](auto&& f) { todos([&](glm::vec3 p, bool folha) { if (!folha && p.y > minimo.y + 0.03f * h && p.y < minimo.y + 0.08f * h) f(glm::vec2(p.x, p.z)); }); };
        tronco([&](glm::vec2 p) { soma += p, ++n; });
        if (n < 3) return;
        eixo = soma / n;
        tronco([&](glm::vec2 p) { raioTronco += glm::distance(p, eixo) / n; });
    }

    // Folhas são cartões soltos: com a normal de cada um, a copa ficaria toda
    // manchada. Apontando para fora da copa, a luz cai macia sobre o conjunto.
    void ajustarFolhas() {
        glm::vec3 meio(0);
        float n = 0;
        for (const Grupo& g : grupos)
            if (g.material.folha)
                for (const VerticeModelo& v : g.vertices) meio += v.posicao, ++n;
        if (n > 0) meio /= n;
        for (Grupo& g : grupos) {
            if (!g.material.folha) continue;
            for (VerticeModelo& v : g.vertices) {
                glm::vec3 fora = opcoes.folhas == OpcoesModelo::Folhas::CIMA ? glm::vec3(0, 1, 0) : glm::normalize(v.posicao - meio + glm::vec3(0, 1e-3f, 0));
                if (glm::dot(v.normal, fora) < 0) v.normal = -v.normal;
                v.normal = glm::normalize(glm::mix(v.normal, fora, 0.75f));
                v.tangente.w = 0; // sem normal map: a normal já foi trocada
            }
        }
    }

    void separarSolido() {
        for (const Grupo& g : grupos) {
            if (!opcoes.natural || g.material.folha) continue;
            const uint32_t inicio = static_cast<uint32_t>(solido.size());
            for (const VerticeModelo& v : g.vertices) solido.push_back(v.posicao + apoio());
            for (GLuint i : g.indices) indicesSolido.push_back(inicio + i);
        }
    }

    Parte enviar(const Grupo& g) {
        const auto& v = g.vertices;
        const auto& idx = g.indices;
        Parte parte;
        parte.indices = static_cast<GLsizei>(idx.size());
        parte.material = g.material;
        GLuint b[2];
        glGenVertexArrays(1, &parte.vao);
        glGenBuffers(2, b);
        buffers.insert(buffers.end(), {b[0], b[1]});
        glBindVertexArray(parte.vao);
        glBindBuffer(GL_ARRAY_BUFFER, b[0]);
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * sizeof v[0]), v.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(idx.size() * sizeof idx[0]), idx.data(), GL_STATIC_DRAW);
        const auto atributo = [](GLuint n, GLint componentes, size_t inicio) {
            glVertexAttribPointer(n, componentes, GL_FLOAT, GL_FALSE, sizeof(VerticeModelo), reinterpret_cast<void*>(inicio));
            glEnableVertexAttribArray(n);
        };
        atributo(0, 3, offsetof(VerticeModelo, posicao));
        atributo(1, 3, offsetof(VerticeModelo, normal));
        atributo(2, 4, offsetof(VerticeModelo, tangente));
        atributo(3, 2, offsetof(VerticeModelo, uv));
        glBindVertexArray(0);

        bytesMalha += v.size() * sizeof v[0] + idx.size() * sizeof idx[0];
        return parte;
    }
};
