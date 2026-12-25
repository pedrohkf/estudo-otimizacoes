#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <exception>
#include <fstream>
#include <vector>
#include <glm/gtc/type_ptr.hpp>

#include "camera.hpp"
#include "cenarios.hpp"
#include "cena.hpp"
#include "fisica.hpp"
#include "janela_atlas.hpp"
#include "jogador.hpp"
#include "medidor.hpp"
#include "painel.hpp"
#include "shader.hpp"

struct Estado {
    Camera camera;
    bool mouseCapturado = false, primeiroMouse = true, vsync = true;
    int quantidade = 1;
    Ajustes ajustes;
    JanelaAtlas atlas;
    Olhar olhar = Olhar::TERCEIRA;
    bool querPular = false;
    double mx = 0, my = 0;
};

static void capturarMouse(GLFWwindow* j, Estado& e, bool sim) {
    e.mouseCapturado = sim;
    e.primeiroMouse = true; // evita um salto da câmera ao recapturar
    // Com o mouse na câmera, o painel ignora o mouse e perde o foco do teclado.
    ImGuiIO& io = ImGui::GetIO();
    if (sim) {
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
        ImGui::SetWindowFocus(nullptr);
    } else {
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }
    glfwSetInputMode(j, GLFW_CURSOR, sim ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

static void configurarEntrada(GLFWwindow* j, Estado& e) {
    glfwSetWindowUserPointer(j, &e);
    glfwSetCursorPosCallback(j, [](GLFWwindow* w, double x, double y) {
        auto& s = *static_cast<Estado*>(glfwGetWindowUserPointer(w));
        if (!s.mouseCapturado) return;
        if (!s.primeiroMouse) s.camera.girar(static_cast<float>(x - s.mx), static_cast<float>(y - s.my));
        s.primeiroMouse = false;
        s.mx = x;
        s.my = y;
    });
    glfwSetMouseButtonCallback(j, [](GLFWwindow* w, int, int acao, int) {
        auto& s = *static_cast<Estado*>(glfwGetWindowUserPointer(w));
        if (acao == GLFW_PRESS && !s.mouseCapturado && !ImGui::GetIO().WantCaptureMouse) capturarMouse(w, s, true);
    });
    glfwSetWindowFocusCallback(j, [](GLFWwindow* w, int foco) {
        if (!foco) capturarMouse(w, *static_cast<Estado*>(glfwGetWindowUserPointer(w)), false);
    });
    glfwSetKeyCallback(j, [](GLFWwindow* w, int tecla, int, int acao, int) {
        auto& s = *static_cast<Estado*>(glfwGetWindowUserPointer(w));
        if (acao == GLFW_RELEASE || ImGui::GetIO().WantTextInput) return; // digitando no painel
        if (tecla == GLFW_KEY_UP) s.quantidade = somarPasso(s.quantidade, 1);
        if (tecla == GLFW_KEY_DOWN) s.quantidade = somarPasso(s.quantidade, -1);
        if (acao != GLFW_PRESS) return;
        if (tecla == GLFW_KEY_ESCAPE) {
            if (s.mouseCapturado) capturarMouse(w, s, false);
            else glfwSetWindowShouldClose(w, GLFW_TRUE);
        } else if (tecla == GLFW_KEY_I) {
            s.ajustes.modo = static_cast<Modo>((static_cast<int>(s.ajustes.modo) + 1) % 3);
        } else if (tecla == GLFW_KEY_C) {
            s.olhar = static_cast<Olhar>((static_cast<int>(s.olhar) + 1) % 3);
        } else if (tecla == GLFW_KEY_SPACE) {
            s.querPular = true;
        } else if (tecla == GLFW_KEY_T) {
            s.atlas.aberta = !s.atlas.aberta;
        } else if (tecla == GLFW_KEY_V) {
            s.vsync = !s.vsync;
        }
    });
}

// Voo livre: ignora o chão e o personagem.
static void moverCamera(GLFWwindow* j, Camera& c, float dt) {
    if (ImGui::GetIO().WantTextInput) return;
    const auto tecla = [&](int k) { return glfwGetKey(j, k) == GLFW_PRESS ? 1.0f : 0.0f; };
    glm::vec3 d = c.frente() * (tecla(GLFW_KEY_W) - tecla(GLFW_KEY_S))
                + c.direita() * (tecla(GLFW_KEY_D) - tecla(GLFW_KEY_A))
                + glm::vec3(0, 1, 0) * (tecla(GLFW_KEY_E) - tecla(GLFW_KEY_Q));
    if (glm::length(d) < 0.001f) return;
    const float velocidade = tecla(GLFW_KEY_LEFT_SHIFT) > 0 ? 12.0f : 3.0f; // m/s
    // Multiplicar por dt deixa a velocidade igual em qualquer FPS.
    c.posicao += glm::normalize(d) * velocidade * dt;
}

static void moverJogador(GLFWwindow* j, Estado& e, Jogador& jogador, const Terreno& terreno, float dt) {
    const bool digitando = ImGui::GetIO().WantTextInput;
    const auto tecla = [&](int k) { return !digitando && glfwGetKey(j, k) == GLFW_PRESS ? 1.0f : 0.0f; };
    jogador.atualizar(dt, tecla(GLFW_KEY_W) - tecla(GLFW_KEY_S), tecla(GLFW_KEY_D) - tecla(GLFW_KEY_A), tecla(GLFW_KEY_LEFT_SHIFT) > 0, e.querPular, e.camera, terreno);
    e.querPular = false;
}

// Dá corpo aos troncos e pedras que estão aparecendo.
class Obstaculos {
    int quantidade = -1;
    std::vector<int> formas;

public:
    void atualizar(Fisica& f, const Cena& cena, int pedida) {
        if (pedida == quantidade) return;
        if (formas.empty())
            for (const auto& e : cena.especies) formas.push_back(e->colisao == Colisao::MALHA ? f.novaForma(e->modelo.solido, e->modelo.indicesSolido) : -1);
        quantidade = pedida;
        f.limpar();
        for (size_t k = 0; k < cena.especies.size(); ++k) {
            const Especie& e = *cena.especies[k];
            if (e.colisao == Colisao::NENHUMA) continue;
            const size_t n = cena.parcela(e, pedida);
            for (size_t j = 0; j < n; ++j) {
                const Instancia& o = e.todas[j];
                if (e.colisao == Colisao::TRONCO) f.fixarTronco(o.lugar - glm::vec3(0, 0.5f, 0), std::max(e.modelo.raioTronco * o.escala, 0.08f), 5);
                else f.fixar(formas[k], o.lugar, o.giro, o.escala);
            }
        }
        f.prontos();
    }
};

struct Opcoes {
    std::string caminho = MODELO_PADRAO;
    const char* foto = nullptr;
    bool medir = false;
    ModoAtlas modoAtlas = ModoAtlas::NORMAL;
    Ajustes ajustes;
    int atlas = -1; // canal a mostrar ao abrir, ou -1 para deixar fechado
    bool etapas = false; // com --medir: quanto cada parte do quadro custa
    int gradeArvore = 16, fotoArvore = 0; // para testar outros atlas de árvore; 0 = o normal
    int quantidade = 0; // 0 = o normal do cenário
    bool plano = false; // sem relevo
    Cenario cenario = Cenario::FLORESTA;
    Olhar olhar = Olhar::TERCEIRA;
    glm::vec2 inicio{0, 3}; // onde o personagem aparece: x e z
    Camera camera;
    bool foraDaTela() const { return foto || medir; }
};

static int FOTO_L = 1280, FOTO_A = 720; // muda com --tamanho

static void usarFramebufferProprio() {
    GLuint fbo, rb[2];
    glGenFramebuffers(1, &fbo);
    glGenRenderbuffers(2, rb);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[0]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, FOTO_L, FOTO_A);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[0]);
    glBindRenderbuffer(GL_RENDERBUFFER, rb[1]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, FOTO_L, FOTO_A);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb[1]);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) throw std::runtime_error("framebuffer incompleto");
}

static void salvarFoto(const char* caminho) {
    std::vector<char> px(static_cast<size_t>(FOTO_L) * static_cast<size_t>(FOTO_A) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, FOTO_L, FOTO_A, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    if (const GLenum erro = glGetError()) throw std::runtime_error("erro do OpenGL: " + std::to_string(erro));
    std::ofstream f(caminho, std::ios::binary);
    f << "P6\n" << FOTO_L << ' ' << FOTO_A << "\n255\n";
    for (int y = FOTO_A - 1; y >= 0; --y) f.write(&px[static_cast<size_t>(y) * FOTO_L * 3], FOTO_L * 3); // o OpenGL começa por baixo
    if (!f) throw std::runtime_error("nao consegui salvar a foto");
}

// Mediana do tempo de um quadro, em ms: GPU, ou CPU se for ela o limite.
static double medirQuadro(Cena& cena, const Camera& camera, int quantidade, const Ajustes& a, GLuint consulta) {
    std::vector<double> ms;
    for (int i = 0; i < 25; ++i) {
        const double inicio = glfwGetTime();
        glBeginQuery(GL_TIME_ELAPSED, consulta);
        cena.desenhar(camera, FOTO_L, FOTO_A, quantidade, a);
        glEndQuery(GL_TIME_ELAPSED);
        const double cpu = 1000 * (glfwGetTime() - inicio);
        GLuint64 ns = 0;
        glGetQueryObjectui64v(consulta, GL_QUERY_RESULT, &ns); // espera a GPU terminar
        if (i >= 10) ms.push_back(std::max(cpu, static_cast<double>(ns) / 1e6)); // os primeiros são aquecimento
    }
    std::sort(ms.begin(), ms.end());
    return ms[ms.size() / 2];
}

// Compara os modos, com câmera e resolução fixas.
static void medir(Cena& cena, const Camera& camera, float distancia) {
    GLuint q;
    glGenQueries(1, &q);
    const float alcance = distancia / (5 * ESPACO);
    std::printf("\nms por quadro, automatico com troca em %.1f m\n%8s | %9s | %11s | %9s | %10s | %s\n", distancia, "objetos", "3D", "3D+descarte", "impostor", "automatico", "ganho (3D / automatico)");
    for (const int n : {1, 100, 500, 1000, 2000, 5000, 10000}) {
        const double a = medirQuadro(cena, camera, n, {Modo::TRES_D, alcance, false, false, 0, false}, q);
        const double b = medirQuadro(cena, camera, n, {Modo::TRES_D, alcance, true, false, 0, false}, q);
        const double c = medirQuadro(cena, camera, n, {Modo::IMPOSTOR, alcance, true, false, 0, false}, q);
        const double d = medirQuadro(cena, camera, n, {Modo::AUTOMATICO, alcance, true, false, 0, false}, q);
        std::printf("%8d | %9.2f | %11.2f | %9.2f | %10.2f | %.1fx  (%d em 3D)\n", n, a, b, c, d, a / d, cena.em3d());
        std::fflush(stdout);
    }
    std::printf("\nms por quadro no automatico, por suavizacao\n%8s | %6s | %6s | %7s | %7s | %s\n", "objetos", "nada", "FXAA", "MSAA 2x", "MSAA 4x", "MSAA 4x + FXAA");
    for (const int n : {100, 1000, 10000}) {
        Ajustes a;
        a.alcance = alcance;
        std::printf("%8d", n);
        for (const auto& [msaa, fxaa] : {std::pair{0, false}, {0, true}, {2, false}, {4, false}, {4, true}}) {
            a.msaa = msaa;
            a.fxaa = fxaa;
            std::printf(" | %6.2f", medirQuadro(cena, camera, n, a, q));
        }
        std::printf("\n");
    }
}

// Quanto cada etapa do quadro custa na GPU: o menor tempo entre vários quadros,
// que é o menos afetado por outros programas.
static void medirEtapas(Cena& cena, const Camera& camera, const Ajustes& a) {
    std::vector<std::pair<std::string, double>> menor;
    for (int i = 0; i < 25; ++i) {
        cena.marcando = true;
        cena.desenhar(camera, FOTO_L, FOTO_A, cena.total(), a);
        cena.marcando = false;
        GLuint64 antes = 0;
        for (size_t k = 0; k < cena.marcas.size(); ++k) {
            GLuint64 t = 0;
            glGetQueryObjectui64v(cena.marcas[k].consulta, GL_QUERY_RESULT, &t);
            glDeleteQueries(1, &cena.marcas[k].consulta);
            const double ms = static_cast<double>(t - antes) / 1e6;
            if (i == 0) menor.emplace_back(cena.marcas[k].nome, ms);
            else if (k) menor[k].second = std::min(menor[k].second, ms);
            antes = t;
        }
        cena.marcas.clear();
    }
    double soma = 0;
    for (size_t k = 1; k < menor.size(); ++k) {
        soma += menor[k].second;
        std::printf(" %s %.1f |", menor[k].first.c_str(), menor[k].second);
    }
    std::printf(" soma %.1f ms\n", soma);
}

// Mede a floresta de alguns pontos do vale, em cada modo.
static void medirVistas(Cena& cena, const Terreno& t, bool etapas) {
    GLuint q;
    glGenQueries(1, &q);
    struct Vista { const char* nome; float x, acima, z, yaw, pitch; };
    std::printf("\nms por quadro, %d objetos, MSAA 4x\n%-20s | %8s | %10s | %8s | %s\n", cena.total(), "vista", "so 3D", "automatico", "sem MSAA", "no automatico");
    for (const Vista& v : {Vista{"comeco da trilha", 0, 2.5f, 7, -90, -8}, {"dentro da mata", -30, 2.5f, -60, -60, -5}, {"beira do lago", 45, 2.5f, -5, -90, -5}, {"de cima", 0, 45, 60, -90, -25}}) {
        Camera c;
        c.posicao = {v.x, t.altura(v.x, v.z) + v.acima, v.z};
        c.yaw = v.yaw;
        c.pitch = v.pitch;
        Ajustes a;
        a.msaa = 4;
        a.modo = Modo::TRES_D;
        const double tudo = etapas ? 0 : medirQuadro(cena, c, cena.total(), a, q);
        const double tris = static_cast<double>(cena.triangulos()) / 1e6;
        a.modo = Modo::AUTOMATICO;
        const double normal = etapas ? 0 : medirQuadro(cena, c, cena.total(), a, q);
        if (etapas) {
            std::printf("%s\n", v.nome);
            for (const auto& [msaa, resolucao] : {std::pair{4, 100}, {2, 100}, {0, 100}, {4, 75}, {0, 75}}) {
                a.msaa = msaa;
                a.resolucao = resolucao;
                std::printf("  MSAA %dx, %3d%%:", msaa, resolucao);
                medirEtapas(cena, c, a);
            }
            continue;
        }
        a.msaa = 0;
        const double seco = medirQuadro(cena, c, cena.total(), a, q);
        std::printf("%-20s | %8.1f | %10.1f | %8.1f | %d em 3D, %d impostores, %.1f milhoes de triangulos (so 3D: %.1f)\n", v.nome, tudo, normal, seco, cena.em3d(), cena.impostores(), static_cast<double>(cena.triangulos()) / 1e6, tris);
        std::fflush(stdout);
    }
}

// Baixa a resolução quando a GPU não alcança 60 FPS e sobe quando há folga. Entre
// os dois limites não mexe, para a imagem não ficar mudando à toa.
static void ajustarResolucao(Ajustes& a, double fps, double gpuMs) {
    if (!a.resolucaoAuto || gpuMs <= 0) return;
    // O custo acompanha a área, que é o quadrado da escala.
    const int ideal = static_cast<int>(a.resolucao * std::sqrt(13.5 / gpuMs)) / 5 * 5;
    if (gpuMs > 15.0 && fps < 58) a.resolucao = std::clamp(ideal, 50, a.resolucao);
    else if (gpuMs < 11.0) a.resolucao = std::min(a.resolucao + 5, 100);
}

static void rodar(GLFWwindow* janela, const Opcoes& op) {
    glfwMakeContextCurrent(janela);
    if (!gladLoadGL(glfwGetProcAddress)) throw std::runtime_error("nao carregou o OpenGL");
    std::printf("GPU: %s\nOpenGL: %s\n", reinterpret_cast<const char*>(glGetString(GL_RENDERER)), reinterpret_cast<const char*>(glGetString(GL_VERSION)));

    const Terreno terreno(op.plano || op.cenario == Cenario::VITRINE || (op.medir && op.cenario == Cenario::CADEIRAS));
    std::vector<Receita> receitas = op.cenario == Cenario::FLORESTA ? Plantador(terreno).floresta() : op.cenario == Cenario::VITRINE ? Plantador(terreno).vitrine() : cadeiras(terreno, op.caminho);
    if (op.fotoArvore)
        for (Receita& r : receitas)
            if (r.colisao == Colisao::TRONCO) r.grade = op.gradeArvore, r.foto = op.fotoArvore;
    // Alguns modelos não vão no repositório, por causa da licença: segue sem eles.
    std::erase_if(receitas, [](const Receita& r) {
        const bool falta = !std::filesystem::exists(r.arquivo);
        if (falta) std::fprintf(stderr, "aviso: falta %s (veja modelos/CREDITOS.md)\n", r.arquivo.c_str());
        return falta;
    });
    if (receitas.empty()) throw std::runtime_error("nenhum modelo encontrado; veja modelos/CREDITOS.md");
    Cena cena(receitas, op.modoAtlas, terreno);
    cena.mata = op.cenario == Cenario::FLORESTA;
    Estado estado;
    estado.camera = op.camera;
    estado.quantidade = op.quantidade ? op.quantidade : op.cenario == Cenario::CADEIRAS ? 300 : cena.total();
    estado.ajustes = op.ajustes;
    estado.atlas.aberta = op.atlas >= 0;
    estado.atlas.canal = std::clamp(op.atlas, 0, 3);
    if (op.foraDaTela()) usarFramebufferProprio();
    if (op.medir) return op.cenario == Cenario::CADEIRAS ? medir(cena, estado.camera, op.ajustes.alcance * 5 * ESPACO) : medirVistas(cena, terreno, op.etapas);

    Jogador jogador(terreno, op.inicio, op.olhar);
    estado.olhar = op.olhar;

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; // não espalha arquivo de configuração
    configurarEntrada(janela, estado);
    // Depois dos nossos callbacks: a ImGui guarda os antigos e chama os dois.
    ImGui_ImplGlfw_InitForOpenGL(janela, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    Obstaculos obstaculos;
    MedidorGpu gpu;
    Metricas m;
    bool vsyncAtual = !estado.vsync; // força aplicar no primeiro quadro
    double anterior = glfwGetTime(), inicioMedida = anterior, somaCpu = 0;
    int quadros = 0, total = 0;
    while (!glfwWindowShouldClose(janela)) {
        const double agora = glfwGetTime();
        const double decorrido = agora - anterior;
        anterior = agora;
        if (total > 0) m.registrar(static_cast<float>(decorrido * 1000));

        glfwPollEvents();
        if (vsyncAtual != estado.vsync) {
            vsyncAtual = estado.vsync;
            glfwSwapInterval(vsyncAtual ? 1 : 0);
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        const float dt = static_cast<float>(std::min(decorrido, 0.1));
        obstaculos.atualizar(jogador.fisica, cena, estado.quantidade);
        jogador.olhar = estado.olhar;
        if (estado.olhar == Olhar::LIVRE) moverCamera(janela, estado.camera, dt);
        moverJogador(janela, estado, jogador, terreno, dt);
        desenharPainelJogador(jogador);
        estado.olhar = jogador.olhar; // o painel também troca a câmera
        desenharPainel(estado.quantidade, estado.ajustes, estado.vsync, estado.atlas.aberta, m, cena);
        estado.atlas.desenhar(cena.especies, estado.camera.posicao);
        ImGui::Render();

        if (op.foto) { m.largura = FOTO_L; m.altura = FOTO_A; }
        else glfwGetFramebufferSize(janela, &m.largura, &m.altura);
        if (m.largura > 0 && m.altura > 0) {
            const double antes = glfwGetTime();
            gpu.comecar();
            cena.desenhar(estado.camera, m.largura, m.altura, estado.quantidade, estado.ajustes, {jogador.fisica.pes(), jogador.giro, estado.olhar != Olhar::PRIMEIRA});
            gpu.terminar();
            somaCpu += glfwGetTime() - antes;
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }
        ++total;
        if (op.foto) {
            glFinish();
            if (total == 30) { salvarFoto(op.foto); break; }
        } else {
            glfwSwapBuffers(janela);
        }

        ++quadros;
        if (const double t = glfwGetTime() - inicioMedida; t >= 0.25) {
            m.fps = quadros / t;
            ajustarResolucao(estado.ajustes, m.fps, gpu.ms);
            m.msQuadro = 1000.0 * t / quadros;
            m.msCpu = 1000.0 * somaCpu / quadros;
            m.msGpu = gpu.ms;
            quadros = 0;
            somaCpu = 0;
            inicioMedida = glfwGetTime();
        }
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    // Os objetos da GPU são liberados junto com o contexto.
}

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--testar-fisica")) return testarFisica() ? 1 : 0;
    // Uso: impostor_demo [modelo.glb] [--quantidade n] [--camera x y z yaw pitch]
    //                    [--foto saida.ppm] [--medir] [--atlas canal] [--modo auto|3d|impostor]
    //                    [--distancia metros] [--realce] [--msaa 0|2|4] [--fxaa] [--refazer-atlas] [--atlas-bruto]
    //                    [--plano] [--visao 3|1] [--inicio x z] [--cena floresta|cadeiras|vitrine] [--alcance x]
    //      impostor_demo --testar-fisica
    Opcoes op;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--medir")) op.medir = true;
        else if (!std::strcmp(argv[i], "--plano")) op.plano = true;
        else if (!std::strcmp(argv[i], "--visao") && i + 1 < argc) op.olhar = std::atoi(argv[++i]) == 1 ? Olhar::PRIMEIRA : Olhar::TERCEIRA;
        else if (!std::strcmp(argv[i], "--inicio") && i + 2 < argc) {
            op.inicio.x = std::strtof(argv[++i], nullptr);
            op.inicio.y = std::strtof(argv[++i], nullptr);
        }
        else if (!std::strcmp(argv[i], "--refazer-atlas")) op.modoAtlas = ModoAtlas::REFAZER;
        else if (!std::strcmp(argv[i], "--atlas-bruto")) op.modoAtlas = ModoAtlas::BRUTO;
        else if (!std::strcmp(argv[i], "--fxaa")) op.ajustes.fxaa = true;
        else if (!std::strcmp(argv[i], "--msaa") && i + 1 < argc) {
            const int n = std::atoi(argv[++i]);
            op.ajustes.msaa = n >= 4 ? 4 : n >= 2 ? 2 : 0;
        }
        else if (!std::strcmp(argv[i], "--realce")) op.ajustes.realce = true;
        else if (!std::strcmp(argv[i], "--distancia") && i + 1 < argc) op.ajustes.alcance = std::clamp(std::strtof(argv[++i], nullptr) / (5 * ESPACO), 0.2f, 5.0f);
        else if (!std::strcmp(argv[i], "--resolucao") && i + 1 < argc) {
            op.ajustes.resolucao = std::clamp(std::atoi(argv[++i]), 50, 100);
            op.ajustes.resolucaoAuto = false;
        }
        else if (!std::strcmp(argv[i], "--tamanho") && i + 2 < argc) { // da foto e das medições
            FOTO_L = std::clamp(std::atoi(argv[++i]), 64, 7680);
            FOTO_A = std::clamp(std::atoi(argv[++i]), 64, 4320);
        }
        else if (!std::strcmp(argv[i], "--etapas")) op.medir = op.etapas = true;
        else if (!std::strcmp(argv[i], "--fotos") && i + 2 < argc) { // ângulos por lado e pixels
            const auto potencia = [](const char* t, int a, int b) { return std::clamp(static_cast<int>(std::bit_ceil(static_cast<unsigned>(std::max(std::atoi(t), 1)))), a, b); };
            op.gradeArvore = potencia(argv[++i], 4, 16);
            op.fotoArvore = potencia(argv[++i], 64, 1024);
        }
        else if (!std::strcmp(argv[i], "--alcance") && i + 1 < argc) op.ajustes.alcance = std::clamp(std::strtof(argv[++i], nullptr), 0.2f, 4.0f);
        else if (!std::strcmp(argv[i], "--cena") && i + 1 < argc) {
            const std::string c = argv[++i];
            op.cenario = c == "cadeiras" ? Cenario::CADEIRAS : c == "vitrine" ? Cenario::VITRINE : Cenario::FLORESTA;
        }
        else if (!std::strcmp(argv[i], "--modo") && i + 1 < argc) {
            const std::string m = argv[++i];
            op.ajustes.modo = m == "3d" ? Modo::TRES_D : m == "impostor" ? Modo::IMPOSTOR : Modo::AUTOMATICO;
        }
        else if (!std::strcmp(argv[i], "--foto") && i + 1 < argc) op.foto = argv[++i];
        else if (!std::strcmp(argv[i], "--atlas") && i + 1 < argc) op.atlas = std::atoi(argv[++i]);
        else if (!std::strcmp(argv[i], "--quantidade") && i + 1 < argc) op.quantidade = limitar(std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "--camera") && i + 5 < argc) {
            Camera& c = op.camera;
            op.olhar = Olhar::LIVRE;
            for (float* d : {&c.posicao.x, &c.posicao.y, &c.posicao.z, &c.yaw, &c.pitch}) *d = std::strtof(argv[++i], nullptr);
        } else {
            op.caminho = argv[i];
            op.cenario = Cenario::CADEIRAS;
        }
    }
    glfwSetErrorCallback([](int codigo, const char* msg) { std::fprintf(stderr, "GLFW %d: %s\n", codigo, msg); });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, op.foraDaTela() ? GLFW_FALSE : GLFW_TRUE);
    int saida = 1;
    if (GLFWwindow* janela = glfwCreateWindow(1280, 720, "Impostor demo", nullptr, nullptr)) {
        try {
            rodar(janela, op);
            saida = 0;
        } catch (const std::exception& e) {
            std::fprintf(stderr, "%s\n", e.what());
        }
    }
    glfwTerminate();
    return saida;
}
