#include "graficos/medidor_gpu.hpp"

namespace {

// Espera a GPU se o resultado ainda não chegou.
GLuint64 nanossegundos(const Consulta& consulta) {
    GLuint64 ns = 0;
    glGetQueryObjectui64v(consulta.id(), GL_QUERY_RESULT, &ns);
    return ns;
}

} // namespace

void MedidorGpu::comecar() {
    const Medida& medida = medidas[atual];
    if (medida.pendente) {
        GLint pronto = 0;
        glGetQueryObjectiv(medida.consulta.id(), GL_QUERY_RESULT_AVAILABLE, &pronto);
        if (!pronto) return; // GPU atrasada: pula a medida deste quadro
        ultimoMs = static_cast<double>(nanossegundos(medida.consulta)) / 1e6;
    }
    glBeginQuery(GL_TIME_ELAPSED, medida.consulta.id());
    medindo = true;
}

void MedidorGpu::terminar() {
    if (!medindo) return;
    glEndQuery(GL_TIME_ELAPSED);
    medidas[atual].pendente = true;
    atual = (atual + 1) % medidas.size();
    medindo = false;
}

void CronometroEtapas::comecar() {
    marcas.clear();
    marcar("inicio");
}

void CronometroEtapas::marcar(const std::string& nome) {
    marcas.push_back({nome, Consulta::criar()});
    glQueryCounter(marcas.back().consulta.id(), GL_TIMESTAMP);
}

std::vector<CronometroEtapas::Etapa> CronometroEtapas::ler() {
    std::vector<Etapa> etapas;
    GLuint64 anterior = marcas.empty() ? 0 : nanossegundos(marcas.front().consulta);
    for (size_t k = 1; k < marcas.size(); ++k) {
        const GLuint64 fim = nanossegundos(marcas[k].consulta);
        etapas.push_back({marcas[k].nome, static_cast<double>(fim - anterior) / 1e6});
        anterior = fim;
    }
    marcas.clear();
    return etapas;
}
