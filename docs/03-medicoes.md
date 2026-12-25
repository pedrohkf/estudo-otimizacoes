# 3. Medições

**Condições:** Intel UHD Graphics (Comet Lake GT2), 1280 x 720, câmera fixa, modelo da cadeira
(19.044 triângulos), em 24/12/2026. Os valores são a mediana de 15 quadros. Variam um pouco entre execuções.

Para repetir: `./build/impostor_demo --medir` (aceita `--distancia`).

Para 60 FPS, o quadro precisa caber em **16,7 ms**.

## 3D, impostor e automático

Tempo por quadro em ms, sem suavização e com a troca em 3,6 m.

| Objetos | 3D | 3D com descarte | Só impostor | Automático | Ganho |
|---:|---:|---:|---:|---:|---:|
| 1 | 1,46 | 1,40 | 0,64 | 1,48 | 1,0x |
| 100 | 3,50 | 2,79 | 2,81 | 2,45 | 1,4x |
| 500 | 13,82 | 8,70 | 3,56 | 3,18 | 4,3x |
| 1.000 | 29,60 | 15,55 | 3,81 | 3,44 | 8,6x |
| 2.000 | 55,36 | 28,77 | 4,01 | 3,61 | 15,3x |
| 5.000 | 140,33 | 71,12 | 4,31 | 4,01 | 35,0x |
| 10.000 | 266,30 | 144,18 | 4,72 | 4,30 | **61,9x** |

O ganho compara o automático com o 3D sem descarte.

**Leitura:** o custo do 3D cresce com os triângulos. O do impostor depende quase só dos pixels na tela.

## Distância da troca

Modo automático, sem suavização.

| Troca em | Objetos em 3D | 1.000 objetos | 10.000 objetos |
|---:|---:|---:|---:|
| 3,6 m | 11 | 3,44 ms | 4,30 ms |
| **6 m** (padrão) | 33 | 3,51 ms | 4,68 ms |
| 10 m | 91 | 4,38 ms | 9,37 ms |

## Suavização

Modo automático, troca em 3,6 m, em ms.

| Objetos | Nada | FXAA | MSAA 2x | MSAA 4x (padrão) | MSAA 4x + FXAA |
|---:|---:|---:|---:|---:|---:|
| 100 | 2,53 | 3,13 | 3,46 | 4,84 | 5,51 |
| 1.000 | 3,45 | 4,11 | 4,45 | 5,59 | 6,07 |
| 10.000 | 4,32 | 5,02 | 5,98 | 7,19 | 7,67 |
| **Saltos bruscos** | 274 | 60 | 154 | 20 | 2 |

"Saltos bruscos" são os pixels do fundo que mudaram muito de cor com a câmera andando 3 mm, com
1.000 objetos. É um único movimento, então serve só para comparar as opções entre si.

## Memória

| O que | Na GPU |
|---|---:|
| Malha | 0,7 MB |
| Texturas do 3D (5 de 2048 x 2048, sem compressão) | 111,8 MB |
| Atlas comprimido (padrão) | 16,8 MB |
| Atlas sem compressão | 55,9 MB |
| Posições de 10.000 objetos | 0,16 MB |

No SSD, são 13,3 MB do `.glb` e 16,8 MB do `.atlas`, já com as versões menores das fotos (mipmaps).

## Atlas: gerar, comprimir e ler

| | Sem compressão | Comprimido |
|---|---:|---:|
| No SSD | 41,9 MB | 16,8 MB |
| Na GPU | 55,9 MB | 16,8 MB |
| Ler do disco | 140 a 274 ms | 59 a 91 ms |
| Tirar as 256 fotos | 64 a 117 ms | igual |
| Comprimir (só na primeira vez) | – | 2,9 a 4,0 s |

**Qualidade:** a diferença para o atlas sem compressão é de 44 a 45 dB (PSNR) na imagem final. Só 0,03% dos
valores mudaram mais de 32 níveis em 255.

**Leitura:** tirar as fotos é rápido; comprimir é lento. Por isso a compressão deve ser feita uma vez só.
Abrir o 3D e as texturas em PNG ainda leva uns 2 s, e o demo ainda faz isso sempre.

A compressão não mostrou ganho claro na velocidade de desenho: as medidas oscilaram demais para concluir.

## Mata com névoa (cenário atual)

Cerca de 11 mil objetos. Na janela real, manteve 60 FPS parado no começo da trilha (resolução 100%) e no meio da
mata (resolução automática entre 60 e 100%). Isso foi antes de tirar o olmo, que custava até 10 ms perto da câmera.

## Floresta aberta (versão anterior)

As tabelas abaixo são do cenário antigo, com olmos, arcos e montanhas, e não se repetem com o código atual.

4.274 objetos de 8 modelos, no vale com relevo, em 1280 x 720. Tempo por quadro em ms.
Para repetir: `./build/impostor_demo --medir --cena floresta`.

| Vista | Só 3D, MSAA 4x | Automático, MSAA 4x | Automático, sem MSAA |
|---|---:|---:|---:|
| Começo da trilha | 62,7 | 15,4 | 9,6 |
| Dentro da mata | 45,5 | 20,1 | 11,0 |
| Beira do lago | 48,1 | 12,6 | 8,6 |
| De cima | 84,1 | 12,8 | 9,3 |

Dentro da mata, com MSAA 4x, passa dos 16,7 ms dos 60 FPS. Folhas são o caso mais caro para o MSAA.

### Onde o tempo vai, e o que foi otimizado

Medido com `--etapas`, em ms de GPU, MSAA 4x. É o menor tempo entre 25 quadros, com outros programas abertos;
não compare com as tabelas que usam mediana.

| Vista | Antes | Depois | Impostores, antes → depois |
|---|---:|---:|---:|
| Começo da trilha | 16,8 | 13,2 | 7,2 → 3,9 |
| Dentro da mata | 21,2 | 18,8 | 4,9 → 2,8 |
| Beira do lago | 14,4 | 9,9 | 9,4 → 5,0 |
| De cima | 14,9 | 9,5 | 11,7 → 6,4 |

- **Funcionou:** recorte justo dos impostores, sair cedo nos pixels vazios e olmo com menos galhos.
- **Não funcionou:** desenhar as folhas em duas etapas (profundidade, depois luz). Com MSAA, o olmo foi de 7,2
  para 10,3 ms na mata. Foi retirado.

### Full HD: por que caía para 30 FPS

As tabelas acima são em 1280 x 720. Em 1920 x 1080 (`--etapas --tamanho 1920 1080`), em ms de GPU:

| Vista | MSAA 4x | MSAA 2x | MSAA 2x, resolução automática |
|---|---:|---:|---:|
| Começo da trilha | 24,9 | 18,9 | 12,8 (80%) |
| Dentro da mata | 36,1 | 25,7 | 12,2 (75%) |

Com vsync em 60 Hz, um quadro acima de 16,7 ms espera a próxima atualização da tela e o FPS cai para 30.
Por isso o padrão passou a ser MSAA 2x com resolução automática. A última coluna foi medida na janela real, de
1878 x 973, com o personagem parado no começo da trilha e na mata; as vistas não são exatamente as mesmas.

### Montanhas só em foto

Uma montanha tem 991 mil triângulos; as 8 somam 7,9 milhões em 3D e 16 triângulos em foto. Em Full HD,
MSAA 2x, custam de 0,8 a 1,9 ms. Memória: 67 MB de atlas, no lugar de 77 MB de malha e textura.
Tirar e comprimir as fotos leva uns 10 s, uma vez só.

### Dá para usar foto a partir de 9 m?

> Ideia: 3D só até uns 3 m, fotos de alta qualidade até 9 m e as normais depois.

Testado com fotos de 512 px no pinheiro (a partir de ~9 m) e 256 px no olmo (a partir de ~18 m), MSAA 4x:

| Vista | 3D perto, foto longe | Foto já de perto |
|---|---:|---:|
| Começo da trilha | 15,4 ms | 48,8 ms |
| Dentro da mata | 20,1 ms | 48,4 ms |
| Beira do lago | 12,6 ms | 22,8 ms |
| De cima | 12,8 ms | 19,6 ms |

A imagem do pinheiro a 9 m ficou boa, mas a foto custa por pixel, e de perto ela enche a tela. O pinheiro tem
só 4.660 triângulos: ali o 3D é mais barato. A 5 m, a copa se deforma. Ficou: 3D perto e foto de 256 px longe.

A coluna do meio é de antes das fotos de 256 px. A comparação do custo delas ficou inconclusiva, porque havia
outros programas usando a máquina; falta repetir com ela livre.

Memória na GPU: 115 MB de texturas, 84 MB de atlas (5 modelos) e 7,5 MB de malhas.

## Ainda não medido

- tempo de abertura carregando só o atlas, sem o 3D;
- resultado em outras placas e em resoluções maiores.
