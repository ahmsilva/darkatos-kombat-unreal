# Estudo: olhos mais realistas

Feito em 02/01/2027, lendo os materiais, as malhas e os cartazes já prontos.

**Andamento:** a etapa 1 foi feita em 02/01/2027 (`olho_humano.hlsl`, `importar.py olho_real`). O André testou e aprovou o Mario (com a cor mais de fogo que ele pediu), o Roveda, o Raff e o Marcão do Mal. A etapa 2 foi feita só no Mario, em 02/01/2027, e espera ele testar: pálpebras, cílios e filete de lágrima. Ficaram de fora a carne do canto e a córnea saltada, que não acompanharia o olhar, porque quem gira a íris é o material. A etapa 3 não foi feita. O texto abaixo descreve o jogo antes disso.

![Olhos ampliados dos cartazes](estudo_olhos.jpg)

Em cima: Dedos e Mario. No meio: Roveda e Marcão do Mal. Embaixo: Raff e Boris (com os poderes acesos, então ele não entra na comparação).

**Atenção às datas.** Os cartazes são de antes da 01:41 de 02/01, quando o reflexo do Mario, do Roveda, do Raff e do Marcão foi enfraquecido. O item 1 já melhorou um pouco desde estas fotos; os outros continuam iguais.

## Por que o do Dedos convence

O material dele (`olho_vivo.hlsl`) é o mais simples de todos. Ele ganha por ser escuro e discreto, não por ter mais detalhe.

| | Dedos | Mario | Roveda | Raff | Marcão |
|---|---|---|---|---|---|
| Material | `olho_vivo` | `olho_real` | `olho_real` | `iris` | `iris` |
| Claridade da íris perto da pupila (Dedos = 1) | 1 | cerca de 6 | cerca de 13 | cerca de 3 | cerca de 2 |
| Branco do olho (0 a 1) | 0,40 | 0,39 | 0,39 | 0,50 | 0,50 |
| Reflexo desenhado à mão | só no menu, pequeno | sempre | sempre | sempre | sempre |
| Aspereza da córnea (menor = mais molhada) | 0,045 | 0,11 | 0,11 | 0,11 | 0,11 |
| Raio da íris no modelo | 5,8 mm | 6,0 mm | 6,1 mm | 5,8 mm | 7,4 mm |

A claridade compara só a cor de base; as fibras e a luz mudam o valor final.

## O que deixa os outros com cara de desenho

1. **Reflexo desenhado.** É um quadradinho branco na mesma posição nos dois olhos, com um segundo ponto embaixo. É o brilho típico de desenho. No olho real, o reflexo é o que existe em volta.
2. **Íris clara e de uma cor só.** A do Mario é laranja e a do Roveda, verde vivo. De dia, uma íris real é bem mais escura do que a gente lembra.
3. **O desenho da íris some de longe.** As fibras se apagam quando a íris ocupa poucos pontos da tela, e sobra um disco liso. Nos cartazes ela tem uns 16 pontos de largura e já está lisa.
4. **A íris do Mario acende sozinha no menu** (`Olhos` entre 0,35 e 0,70, em `DKPalco.cpp:227`). Olho com luz própria perde o volume.
5. **O branco brilha na sombra.** No menu, `Luz` soma luz branca ao olho inteiro. Do lado vermelho do rosto, o olho fica cinza-claro no meio da pele vermelha. Acontece com todos, até com o Dedos.
6. **Olho arregalado.** As pálpebras do Dedos escondem cerca de 2 mm da íris em cima e embaixo. No Mario a borda de baixo aparece quase inteira, o que dá cara de susto. A íris do Marcão tem quase 15 mm de diâmetro; a de uma pessoa tem perto de 12.
7. **Cílios viram pontinhos.** Cada fio tem de 0,2 a 0,3 mm, menos que um ponto da tela. Falta a linha escura na raiz, que dá o contorno do olho. No jogo a suavização disfarça um pouco.
8. **A lágrima e a carne do canto são só pintura.** Não há relevo entre o globo e a pálpebra, e de perto o olho parece encaixado, não molhado.

## O que eu faria

### Etapa 1: material (maior ganho, menor risco)

- Um material só para todos, com a sobriedade do Dedos e a íris detalhada do Marcão. Hoje há três contas diferentes para o mesmo olho.
- Tirar o reflexo desenhado na luta e deixar a córnea molhada refletir a cena. De longe, manter a aspereza maior, para não voltar a bolinha branca.
- Escurecer a íris sem trocar a cor. Pontos de partida, junto da pupila e na beira:
  - Mario, âmbar: `(0.085, 0.034, 0.011)` e `(0.030, 0.011, 0.005)`
  - Roveda, verde: `(0.050, 0.085, 0.034)` e `(0.014, 0.034, 0.017)`
- Manchas médias na íris, que continuam visíveis quando as fibras somem.
- Branco em torno de 0,38, com a sombra da pálpebra de cima mais comprida, como no Dedos.
- Menu: a luz extra do olho pega a cor da luz da cena e respeita a sombra. A íris do Mario fica apagada até ele usar fogo.

### Etapa 2: malha

- Pálpebra cobrindo 1 a 2 mm da íris em cima e encostando nela embaixo.
- Íris do Marcão menor, perto de 6,5 mm de raio.
- Faixa escura e macia na raiz dos cílios, e fios em tufos, mais grossos na base.
- Filete de lágrima e carne do canto como peças de verdade.
- Córnea saltada na malha, para o olho visto de lado.

Exige refazer as cabeças, conferir as 38 expressões e as versões de longe.

### Etapa 3: luz e vida

- Luz espalhando por dentro do branco do olho, como já acontece na pele.
- Pupila que reage à luz: fecha no clarão e abre no escuro. Hoje ela só muda com raiva, dor e morte.
- Os dois olhos convergindo para o rival de perto. Hoje os dois recebem a mesma direção.

## O que eu não faria

- **Trocar para o modelo de olho do Unreal agora.** Ele calcula melhor a luz dentro da íris, mas o código da versão 5.9 o marca como ultrapassado desde a 5.7, por causa do Substrate. A Epic também desaconselha montar um do zero e sugere partir do projeto Digital Humans. Além disso, os poderes nos olhos teriam de ser refeitos.
- **Foto de íris.** A íris calculada já tem detalhe suficiente. O problema é tom, luz e pálpebra.

## Ordem sugerida

Começar pela etapa 1 com o Mario de cobaia, que é o mais distante do Dedos. Aprovado, levar aos outros. Os olhos dos poderes (Sharingan, Rinnegan, portões, Lendário, visão de calor) ficam como estão.

## Fontes

- [Epic: modelos de luz do Unreal, com o de olho](https://dev.epicgames.com/documentation/en-us/unreal-engine/shading-models-in-unreal-engine)
- [SIGGRAPH 2012: curso com a palestra de Jorge Jimenez sobre olhos](https://www.advances.realtimerendering.com/s2012/index.html) (li só o resumo: reflexo, refração, oclusão, vermelhidão e lágrima)
- [CryEngine: olho em cinco peças](https://www.cryengine.com/docs/static/engines/cryengine-3/categories/1114113/pages/15728675) (globo, lágrima, canto, sombra e cílios; lido em parte)
- Código do motor: `ShadingModels.ush`, função `EyeBxDF`

As medidas do jogo vêm do código. O tamanho da íris humana e os pontos de partida das cores são conhecimento geral e estimativa minha, a acertar olhando no jogo.
