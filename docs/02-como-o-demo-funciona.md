# 2. Como o demo funciona

## Ao abrir

1. Carrega o `.glb`: malha, materiais e texturas.
2. Procura o atlas salvo ao lado do modelo (`modelo.glb.atlas`). Se servir, lê do disco.
3. Se não servir, fotografa o modelo de 256 ângulos (16 x 16), com 128 pixels por foto, monta o atlas de
   2048 x 2048, comprime e salva. Isso leva uns 3 a 4 segundos, só na primeira vez.

O atlas fica comprimido também na memória, porque a GPU lê esses formatos direto: BC7 para cor, normal e
profundidade, e BC5 para rugosidade e metal. Em placas sem BC7, ele é gerado sem compressão a cada abertura.

O atlas é refeito sozinho quando o `.glb` ou os shaders das fotos mudam, ou quando o arquivo está cortado.
Ao mudar a geração em `atlas.hpp` ou a compressão, aumente `versao` em `arquivo_atlas.hpp`. Para forçar, use `--refazer-atlas`.

## A cada quadro

1. Para cada objeto, verifica se está na tela. Os de fora não são desenhados, mas nada é apagado da memória.
2. Pela distância, decide: 3D, impostor ou os dois, durante a troca.
3. Desenha os 3D, depois os impostores e por fim o chão.
4. Aplica a suavização e desenha o painel.

## Como um impostor é desenhado

1. Um retângulo de 2 triângulos fica sempre virado para a câmera.
2. O ângulo da câmera em relação ao objeto escolhe as 3 fotos mais próximas.
3. A profundidade de cada foto corrige a posição dos pixels, para as fotos combinarem.
4. As 3 fotos são misturadas e a luz é calculada.

O mapa hemi-octaédrico coloca ângulos vizinhos em fotos vizinhas. O centro do atlas é a vista de cima,
e as bordas são a vista na altura do horizonte.

## Vale, física e personagem

- O relevo é uma grade de 256 x 256 alturas, a 1 metro uma da outra. O desenho e a física usam **os mesmos
  dados e os mesmos triângulos**, então o personagem pisa exatamente no que se vê.
- As montanhas em volta são íngremes demais para subir e fecham o vale. A baixada em x = 45, z = -35 é o futuro lago.
- A física anda em passos fixos de 1/60 s, para o jogo se comportar igual em qualquer FPS. O desenho
  suaviza a posição entre dois passos.
- O personagem é uma cápsula provisória. Acima de 46 graus de inclinação, ele escorrega.
- A câmera em 3ª pessoa se aproxima quando há um morro no caminho.
- Troncos são cilindros e pedras usam a malha do modelo na colisão. As cadeiras **não têm colisão**.

## Floresta

Estilo atual, a partir das referências de mata fechada com névoa:

- **Névoa próxima** (`shaders/nevoa.glsl`): esconde a troca de 3D para foto e apaga tudo em 110 m. O que está além
  nem é desenhado. O céu usa a mesma conta de cor, dourada na direção do sol.
- **Uma foto só:** depois de 48 m, o impostor lê apenas a foto mais próxima, em vez de misturar três.
- **Sol entre as copas** (`shaders/copas.glsl`): manchas de luz falsas, projetadas na direção do sol. Não são a
  sombra das árvores de verdade.
- **Chão:** folhas secas, musgo e a trilha de terra, tudo calculado em `shaders/terreno.frag`.
- **Fora deste cenário:** olmo, arco e montanhas. Continuam na `--cena vitrine`.

- `src/cenarios.hpp` diz quais modelos entram, com que cor, tamanho e distância, e onde cada um fica. A
  distribuição é sorteada, mas sempre igual.
- **Longe:** árvores, pedras e arcos viram impostor. Capim, flores e gravetos somem aos poucos, porque são pequenos.
- **Peças juntas:** o olmo veio em 552 pedaços e virou 3 chamadas de desenho, uma por material.
- **Folhas:** usam a direção da copa inteira na luz, para não ficarem manchadas, e deixam o sol atravessar.
- **Fundo das texturas de folha:** recebe a cor da folha mais próxima; sem isso, as copas ficavam brancas ao longe.
- **Fotos das árvores:** 64 ângulos de 256 px, em vez de 256 ângulos de 128 px. Mesma memória, dobro da nitidez.
- **Recorte justo:** o retângulo do impostor abraça o objeto. Um pinheiro ocupa só o meio da foto quadrada, e
  pixel vazio também custa.
- **Olmo simplificado:** a partir de 14 m, usa todas as folhas e só os galhos maiores. Dos 38 mil triângulos, 34
  mil eram galhinhos escondidos na copa.
- **Montanhas só em foto:** 8 cópias de um modelo de 991 mil triângulos, que nunca chegam perto. O 3D só é
  aberto para tirar as fotos e sai da memória em seguida; nas próximas vezes, o jogo lê apenas o atlas.
  O modelo é um escaneamento só da frente, por isso ela fica sempre virada para o vale.
- **Profundidade suavizada:** em plantas, a correção usa a forma geral da copa. Seguir cada folha deixava a
  imagem ondulada.
- **Névoa:** igual em tudo, para o impostor não se destacar do chão.

## Arquivos

| Arquivo | Função |
|---|---|
| `src/main.cpp` | janela, teclado, mouse, medição e laço principal |
| `src/cena.hpp` | posições, descarte, escolha entre 3D e impostor, desenho |
| `src/modelo.hpp` | leitura do `.glb` e envio para a GPU |
| `src/atlas.hpp` | geração das fotos, leitura e gravação do atlas |
| `src/arquivo_atlas.hpp` | formato do arquivo `.atlas` |
| `src/compressao.hpp` | compressão BC7 e BC5 |
| `src/suavizacao.hpp` | MSAA e FXAA |
| `src/cenarios.hpp` | o que existe em cada cenário e onde fica |
| `src/especie.hpp` | um modelo, as suas fotos e todas as cópias |
| `src/terreno.hpp` | relevo do vale |
| `src/fisica.hpp`, `.cpp` | mundo da física, personagem e testes |
| `src/jogador.hpp` | controle do personagem e câmera que o segue |
| `src/malhas.hpp` | malhas do terreno e do boneco |
| `src/camera.hpp` | matemática da câmera (bom ponto de partida para estudar) |
| `src/painel.hpp`, `src/janela_atlas.hpp` | interface |
| `src/medidor.hpp` | tempo de GPU |
| `shaders/iluminacao.glsl` | luz, compartilhada pelo 3D e pelo impostor |
| `shaders/impostor.vert`, `.frag` | o impostor |
| `shaders/atlas_gravar.frag` | o que cada foto grava |

## Decisões

| Decisão | Motivo |
|---|---|
| C++ com OpenGL 3.3 | roda em vídeo integrado antigo e tem muito material de estudo |
| 3D até 6 m (5 cadeiras) | começou em 3,6 m, mas os pés de metal falhavam; 6 m custa quase o mesmo |
| Troca gradual, com pontilhado | evita que o objeto "pule" de uma técnica para a outra |
| MSAA 4x ligado | reduz bem o cintilar do fundo |
| FXAA desligado, mas no menu | preferência visual; serve para testar e para PC muito fraco |
| Jolt para a física | gratuita, em C++, e já traz controle de personagem com rampa e degrau |
| Jolt sem AVX | roda também em processador antigo |
| Medições no chão liso | os números continuam comparáveis com os antigos |
| Alfa premultiplicado no atlas | o fundo não suja as bordas nas versões menores das fotos |
