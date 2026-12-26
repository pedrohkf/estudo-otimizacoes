#include "graficos/leitor_glb.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>

#include <cgltf.h>
#include <glm/gtc/type_ptr.hpp>

namespace {

Material lerMaterial(const cgltf_material* origem, const OpcoesModelo& opcoes, TexturasModelo& texturas) {
    Material r;
    r.cor = r.metalRugosidade = texturas.branca();
    r.normal = texturas.normalPlana();
    if (!origem) return r;
    if (origem->has_pbr_metallic_roughness) {
        const auto& pbr = origem->pbr_metallic_roughness;
        r.cor = texturas.ler(pbr.base_color_texture, true, texturas.branca());
        r.metalRugosidade = texturas.ler(pbr.metallic_roughness_texture, false, texturas.branca());
        r.fatorCor = glm::make_vec4(pbr.base_color_factor);
        r.metal = pbr.metallic_factor;
        r.rugosidade = pbr.roughness_factor;
    }
    if (origem->has_pbr_specular_glossiness) { // formato antigo: aproveita a cor
        r.cor = texturas.ler(origem->pbr_specular_glossiness.diffuse_texture, true, texturas.branca());
        r.fatorCor = glm::make_vec4(origem->pbr_specular_glossiness.diffuse_factor);
        r.rugosidade = 0.9f;
    }
    r.normal = texturas.ler(origem->normal_texture, false, texturas.normalPlana());
    if (origem->alpha_mode == cgltf_alpha_mode_mask) r.corteAlfa = origem->alpha_cutoff;
    // Transparência misturada exigiria ordenar tudo; em folhas, o recorte basta.
    if (origem->alpha_mode == cgltf_alpha_mode_blend) r.corteAlfa = 0.4f;
    if (opcoes.natural) {
        r.metal = 0;
        r.fatorCor *= glm::vec4(opcoes.tom, 1);
        r.folha = r.corteAlfa > 0;
        r.doisLados = origem->double_sided;
    }
    return r;
}

// Acrescenta a malha ao grupo, com a transformação já aplicada.
void juntar(Grupo& grupo, const cgltf_primitive& malha, const cgltf_accessor& posicoes, const glm::mat4& transformacao) {
    const cgltf_accessor* normais = cgltf_find_accessor(&malha, cgltf_attribute_type_normal, 0);
    const cgltf_accessor* tangentes = cgltf_find_accessor(&malha, cgltf_attribute_type_tangent, 0);
    const cgltf_accessor* uvs = cgltf_find_accessor(&malha, cgltf_attribute_type_texcoord, 0);

    const size_t inicio = grupo.vertices.size();
    const glm::mat3 semPosicao(transformacao), paraNormais = glm::transpose(glm::inverse(semPosicao));
    for (size_t i = 0; i < posicoes.count; ++i) {
        VerticeModelo v;
        cgltf_accessor_read_float(&posicoes, i, &v.posicao.x, 3);
        v.posicao = glm::vec3(transformacao * glm::vec4(v.posicao, 1));
        if (normais) cgltf_accessor_read_float(normais, i, &v.normal.x, 3);
        v.normal = glm::normalize(paraNormais * v.normal);
        if (tangentes) {
            cgltf_accessor_read_float(tangentes, i, &v.tangente.x, 4);
            v.tangente = glm::vec4(semPosicao * glm::vec3(v.tangente), v.tangente.w);
        }
        if (uvs) cgltf_accessor_read_float(uvs, i, &v.uv.x, 2);
        grupo.vertices.push_back(v);
    }

    const size_t total = (malha.indices ? malha.indices->count : posicoes.count) / 3 * 3;
    const bool espelhado = glm::determinant(semPosicao) < 0; // inverte o lado da frente
    for (size_t i = 0; i < total; ++i) {
        const size_t canto = i % 3;
        const size_t k = espelhado && canto ? i - canto + (3 - canto) : i; // troca o 2º canto com o 3º
        grupo.indices.push_back(static_cast<GLuint>(inicio + (malha.indices ? cgltf_accessor_read_index(malha.indices, k) : k)));
    }
}

} // namespace

std::vector<Grupo> lerGlb(const std::string& caminho, const OpcoesModelo& opcoes, TexturasModelo& texturas) {
    cgltf_options leitura{};
    cgltf_data* bruto = nullptr;
    if (cgltf_parse_file(&leitura, caminho.c_str(), &bruto) != cgltf_result_success)
        throw std::runtime_error("nao consegui ler o modelo " + caminho);
    const std::unique_ptr<cgltf_data, decltype(&cgltf_free)> dados(bruto, cgltf_free);
    if (cgltf_load_buffers(&leitura, bruto, caminho.c_str()) != cgltf_result_success || cgltf_validate(bruto) != cgltf_result_success)
        throw std::runtime_error("modelo invalido: " + caminho);

    std::vector<Grupo> grupos;
    std::vector<const cgltf_material*> materiais; // o de cada grupo, na mesma ordem
    for (size_t i = 0; i < dados->nodes_count; ++i) {
        const cgltf_node& no = dados->nodes[i];
        if (!no.mesh) continue;
        glm::mat4 transformacao;
        cgltf_node_transform_world(&no, glm::value_ptr(transformacao));
        for (size_t p = 0; p < no.mesh->primitives_count; ++p) {
            const cgltf_primitive& malha = no.mesh->primitives[p];
            const cgltf_accessor* posicoes = cgltf_find_accessor(&malha, cgltf_attribute_type_position, 0);
            if (malha.type != cgltf_primitive_type_triangles || !posicoes) continue;
            const auto achado = std::find(materiais.begin(), materiais.end(), malha.material);
            const size_t k = static_cast<size_t>(achado - materiais.begin());
            if (achado == materiais.end()) {
                materiais.push_back(malha.material);
                grupos.push_back({lerMaterial(malha.material, opcoes, texturas), {}, {}});
            }
            juntar(grupos[k], malha, *posicoes, transformacao);
        }
    }
    return grupos;
}
