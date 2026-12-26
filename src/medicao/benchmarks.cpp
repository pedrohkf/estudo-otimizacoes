#include "medicao/benchmarks.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <vector>

#include "graficos/medidor_gpu.hpp"
#include "graficos/recurso_gl.hpp"
#include "mundo/cenarios.hpp"

namespace {

struct Vista {
    const char* nome;
    float x, acimaDoChao, z, yaw, pitch;

    Camera camera(const Terreno& terreno) const {
        Camera c;
        c.posicao = {x, terreno.altura(x, z) + acimaDoChao, z};
        c.yaw = yaw;
        c.pitch = pitch;
        return c;
    }
};
constexpr std::array VISTAS{
    Vista{"comeco da trilha", 0, 2.5f, 7, -90, -8},
    Vista{"dentro da mata", -30, 2.5f, -60, -60, -5},
    Vista{"beira do lago", 45, 2.5f, -5, -90, -5},
    Vista{"de cima", 0, 45, 60, -90, -25},
};

// Mediana do tempo de um quadro, em ms: GPU, ou CPU se for ela o limite.
double medirQuadro(const Bancada& b, const Camera& camera, int quantidade, const Ajustes& ajustes) {
    constexpr int AQUECIMENTO = 10, MEDIDOS = 15;
    using Relogio = std::chrono::steady_clock;
    const Consulta consulta = Consulta::criar();
    std::vector<double> ms;
    for (int i = 0; i < AQUECIMENTO + MEDIDOS; ++i) {
        const auto inicio = Relogio::now();
        glBeginQuery(GL_TIME_ELAPSED, consulta.id());
        b.renderizador.desenhar(b.cena, camera, b.tamanho, quantidade, ajustes);
        glEndQuery(GL_TIME_ELAPSED);
        const double cpu = std::chrono::duration<double, std::milli>(Relogio::now() - inicio).count();
        GLuint64 ns = 0;
        glGetQueryObjectui64v(consulta.id(), GL_QUERY_RESULT, &ns); // espera a GPU terminar
        if (i >= AQUECIMENTO) ms.push_back(std::max(cpu, static_cast<double>(ns) / 1e6));
    }
    std::sort(ms.begin(), ms.end());
    return ms[ms.size() / 2];
}

void compararModos(const Bancada& b, const Camera& camera, float alcance) {
    std::printf("\nms por quadro, automatico com troca em %.1f m\n", static_cast<double>(alcance * ALCANCE_CADEIRA));
    std::printf("%8s | %9s | %11s | %9s | %10s | %s\n", "objetos", "3D", "3D+descarte", "impostor", "automatico",
                "ganho (3D / automatico)");
    for (const int n : {1, 100, 500, 1000, 2000, 5000, 10000}) {
        const auto medir = [&](Modo modo, bool descarte) {
            return medirQuadro(b, camera, n, {.modo = modo, .alcance = alcance, .descarte = descarte, .msaa = 0});
        };
        const double tudo = medir(Modo::TRES_D, false);
        const double comDescarte = medir(Modo::TRES_D, true);
        const double impostor = medir(Modo::IMPOSTOR, true);
        const double automatico = medir(Modo::AUTOMATICO, true);
        std::printf("%8d | %9.2f | %11.2f | %9.2f | %10.2f | %.1fx  (%d em 3D)\n", n, tudo, comDescarte, impostor, automatico,
                    tudo / automatico, b.cena.em3d());
        std::fflush(stdout);
    }
}

void compararSuavizacoes(const Bancada& b, const Camera& camera, float alcance) {
    struct Opcao {
        int msaa;
        bool fxaa;
    };
    std::printf("\nms por quadro no automatico, por suavizacao\n%8s | %6s | %6s | %7s | %7s | %s\n", "objetos", "nada", "FXAA", "MSAA 2x",
                "MSAA 4x", "MSAA 4x + FXAA");
    for (const int n : {100, 1000, 10000}) {
        std::printf("%8d", n);
        for (const Opcao o : {Opcao{0, false}, {0, true}, {2, false}, {4, false}, {4, true}})
            std::printf(" | %6.2f", medirQuadro(b, camera, n, {.alcance = alcance, .msaa = o.msaa, .fxaa = o.fxaa}));
        std::printf("\n");
    }
}

// Fica com o menor tempo entre vários quadros, o menos afetado por outros programas.
void mostrarEtapas(const Bancada& b, const Camera& camera, const Ajustes& ajustes) {
    constexpr int QUADROS = 25;
    CronometroEtapas cronometro;
    std::vector<CronometroEtapas::Etapa> menores;
    for (int i = 0; i < QUADROS; ++i) {
        b.renderizador.desenhar(b.cena, camera, b.tamanho, b.cena.total(), ajustes, {}, &cronometro);
        const std::vector<CronometroEtapas::Etapa> etapas = cronometro.ler();
        if (menores.empty()) menores = etapas;
        for (size_t k = 0; k < etapas.size(); ++k) menores[k].ms = std::min(menores[k].ms, etapas[k].ms);
    }
    double soma = 0;
    for (const auto& etapa : menores) {
        soma += etapa.ms;
        std::printf(" %s %.1f |", etapa.nome.c_str(), etapa.ms);
    }
    std::printf(" soma %.1f ms\n", soma);
}

} // namespace

void medirCadeiras(const Bancada& bancada, const Camera& camera, float alcance) {
    compararModos(bancada, camera, alcance);
    compararSuavizacoes(bancada, camera, alcance);
}

void medirVistas(const Bancada& bancada) {
    const Cena& cena = bancada.cena;
    const auto milhoesDeTriangulos = [&] { return static_cast<double>(cena.triangulos()) / 1e6; };
    std::printf("\nms por quadro, %d objetos, MSAA 4x\n%-20s | %8s | %10s | %8s | %s\n", cena.total(), "vista", "so 3D", "automatico",
                "sem MSAA", "no automatico");
    for (const Vista& v : VISTAS) {
        const Camera camera = v.camera(cena.terreno);
        const auto medir = [&](Modo modo, int msaa) { return medirQuadro(bancada, camera, cena.total(), {.modo = modo, .msaa = msaa}); };
        const double so3d = medir(Modo::TRES_D, 4);
        const double triangulosSo3d = milhoesDeTriangulos();
        const double automatico = medir(Modo::AUTOMATICO, 4);
        const double semMsaa = medir(Modo::AUTOMATICO, 0);
        std::printf("%-20s | %8.1f | %10.1f | %8.1f | %d em 3D, %d impostores, %.1f milhoes de triangulos (so 3D: %.1f)\n", v.nome, so3d,
                    automatico, semMsaa, cena.em3d(), cena.impostores(), milhoesDeTriangulos(), triangulosSo3d);
        std::fflush(stdout);
    }
}

void medirEtapas(const Bancada& bancada) {
    struct Qualidade {
        int msaa, resolucao;
    };
    std::printf("\nms de GPU por etapa, %d objetos\n", bancada.cena.total());
    for (const Vista& v : VISTAS) {
        std::printf("%s\n", v.nome);
        for (const Qualidade q : {Qualidade{4, 100}, {2, 100}, {0, 100}, {4, 75}, {0, 75}}) {
            std::printf("  MSAA %dx, %3d%%:", q.msaa, q.resolucao);
            mostrarEtapas(bancada, v.camera(bancada.cena.terreno), {.msaa = q.msaa, .resolucao = q.resolucao});
            std::fflush(stdout);
        }
    }
}
