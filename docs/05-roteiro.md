# 5. Roteiro

## Feito

- [x] Janela, câmera e chão
- [x] Leitura de `.glb` com materiais e iluminação
- [x] Instancing, de 1 a 10.000 objetos
- [x] Painel com métricas e modo de medição
- [x] Atlas com cor, normal, profundidade, rugosidade e metal
- [x] Impostores iluminados na hora
- [x] Modo automático: 3D perto, impostor longe
- [x] Descarte do que está fora da tela
- [x] MSAA e FXAA
- [x] Atlas salvo em disco e refeito só quando necessário
- [x] Atlas comprimido em BC7 e BC5
- [x] Vale com relevo, física e personagem em cápsula
- [x] Câmera em 3ª pessoa, 1ª pessoa e livre
- [x] Floresta com 8 modelos: árvores, pedras, arcos, capim, flores e gravetos
- [x] Montanhas só em foto (hoje fora da floresta: a névoa as esconderia)
- [x] Resolução automática para manter 60 FPS
- [x] Mata fechada com névoa, trilha e sol entre as copas
- [x] Colisão com troncos, pedras e arcos

## Próximos passos possíveis

A ordem é uma sugestão. Os detalhes estão em [Ideias futuras](04-ideias-futuras.md).

### Floresta (caminho atual)

- [ ] Sol, sombras e névoa entre as árvores
- [ ] Lago com reflexo
- [ ] Samambaias, arbustos e um tronco caído
- [ ] Vento nas folhas e no capim
- [ ] Personagem animado: parado, andar, correr e pular
- [ ] Objetos que dá para empurrar e derrubar
- [ ] Modelos pesados, depois de simplificar no Blender: pedra escaneada e pohutukawa

### Depois

- [ ] Carregar só o atlas, sem abrir o 3D, até o objeto chegar perto
- [ ] Comprimir também as texturas do 3D
- [ ] Apagar da memória: por área e por distância
- [ ] Mini cidade
- [ ] Multidão com VAT e, depois, impostor animado

**Material necessário:** para a cidade, 3 ou 4 `.glb`, como poste, banco, árvore e carro. Para os NPCs, um
personagem `.glb` com animação de caminhada.

## Defeitos conhecidos

- Partes finas podem falhar logo depois da troca para impostor. Aumentar a distância ajuda.
- A faixa da troca entre 3D e impostor fica um pouco pontilhada.
- O 3D e o atlas ficam carregados juntos, então hoje o impostor aumenta o uso de memória.
- Não há fotos de baixo para cima.

## O que estudar

1. [learnopengl.com](https://learnopengl.com): câmera, texturas, iluminação, normal map, instancing e antialiasing
2. LOD, mipmaps e billboards
3. Octahedral impostors
4. Vertex animation textures (VAT)
5. Nanite (Unreal), que ataca o mesmo problema com geometria
6. Gaussian splatting, que reconstrói cenas a partir de fotos

No código, uma boa ordem é `src/graficos/camera.hpp`, `shaders/iluminacao.glsl`, `src/graficos/modelo.cpp`, `src/impostor/atlas.cpp` e
`shaders/impostor.frag`.
