# Darkatos Kombat no Unreal

Porte do jogo do navegador para o Unreal Engine 5.9, com tudo o que o original tem. As regras da luta já são todas as do original (combos, contra-ataques, percepção, rajadas, laser, habilidades, disputa de raios, rounds e os quatro níveis do rival). Dedos, Marcão e Boris estão completos na tela: modelos, animações, golpes, poderes e vozes. A arena e todos os efeitos (energia, fogo, explosões, poeira, pedras que quebram, ondas de choque) também são os do original, assim como os três especiais e as cenas finais do Dedos (Fim do Mundo) e do Marcão (Último Pôr do Sol). As do Boris são só desta versão: o Olhar Negro e, transformado, o Tengai Shinsei, em que uma pedra que se vê do espaço cai no rival e o fogo negro o impede de segurá-la. Os menus, os modos (Lutar, 2 Jogadores com a tela dividida, Torre com o chefão e Treino), a conversa antes da luta, o placar e as músicas também são os do original, nos mesmos lugares, cores e textos.

**Estado:** compila e roda no Unreal 5.9. Para o jogo se testar sozinho, abra com `-game -DKTeste -usefixedtimestep -fps=60`: fotos em `Saved/Teste`, resultado no log em `TESTE:`. São quatro grupos (0 Dedos, 1 Marcão, 2 Boris, 3 menus, modos e torre): `-DKGrupo=1 -DKSoUm` roda um só e `-DKPasso=Combo_S+Raio` escolhe os passos. Os testes guardam as escolhas em `Saved/Teste/ajustes.ini`, sem mexer nas suas. Para abrir direto na luta com uma dupla, `-DKEu=boris -DKRival=marcao`. Para medir quadros por segundo, use `-game -DKTeste -DKSemFotos`.

## Preparar

1. Unreal Engine 5.9, pelo Epic Games Launcher.
2. No Visual Studio Installer: "Desenvolvimento para desktop com C++" e "Desenvolvimento de jogos com C++".
3. `powershell -ExecutionPolicy Bypass -File Ferramentas\montar.ps1` compila e importa a arena, os três lutadores, os sons e os materiais.
4. Para jogar, abra `Jogar.bat` (Alt+F4 fecha). Por enquanto ele abre em janela, porque em tela cheia a imagem some em PC com AMD e dois monitores; `Jogar.bat -fullscreen` abre em tela cheia, e Alt+Enter troca. Para editar, abra `Darkatos.uproject` e aperte Play.

## Comandos

| Ação | Teclado | Controle Xbox |
|---|---|---|
| Mover | W A S D | Analógico esquerdo |
| Subir / descer | Espaço / C | LB / LT |
| Passo e voo rápido | Shift | A |
| Soco / chute (segurar carrega) | J / N | X / B |
| Rajada (segurar: laser do Dedos, metralha do Marcão, bola de fogo do Boris, esfera do Raff, fênix do Mario) | K | Y |
| Defesa; na hora do golpe, contra-ataque | L | RB |
| Carregar ki ou, sem ki, concentrar | U | RT |
| Raio | I | RT + Y |
| Habilidade (Sopro Congelante, Agarrão, Passo do Trovão, Arrastão, Passo da Brasa), por 1 losango | O | RT + X |
| Especial, com a barra cheia | P | RT + B |
| Perseguição voando | U + Shift | RT + A |
| Investida (some e ataca), por 1 losango e um pouco de ki | J + Shift juntos | X + A juntos |
| Combo aéreo: depois do golpe que joga para cima, aperte outro golpe | W + J, depois J ou N | ↑ + X, depois X ou B |
| Ultimate do Boris: sem transformação, o Olhar Negro; transformado, o Tengai Shinsei | P | RT + B |
| Percepção | H | apertar o analógico esquerdo |
| Vingança, para sair de um combo | F | apertar o analógico direito |
| Transformação do Boris (Olho da Tempestade), com 3 losangos e sem estar apanhando; dura até 25 segundos | F | apertar o analógico direito |
| Boris transformado: Puxão, que traz o rival até a mão | O | RT + X |
| Boris transformado: Chamas Negras, que queimam aos poucos | I | RT + Y |
| Transformação do Dedos (Soberano), com 3 losangos e sem estar apanhando; dura até 25 segundos | F | apertar o analógico direito |
| Soberano: o mesmo raio, muito maior, e o laser que não esquenta | I, segurar K | RT + Y, segurar Y |
| Soberano: Palma Sônica, uma onda de som que joga o rival no chão, sem gastar losango | O | RT + X |
| Soberano: Volta ao Mundo, uma volta na Terra que termina num soco, por 30 de ki | K, num toque | Y, num toque |
| Soberano: Fúria de Aço, o Ultimate dele | P | RT + B |
| Pular a cena da transformação | L | RB |
| Girar a câmera; com ela livre, o mouse também gira | Q / E | Analógico direito |
| Câmera livre ou presa no rival (também em Opções) | T | Direcional para baixo |
| Ligar e desligar o voo automático (também em Opções); desligado, só fica no ar segurando subir ou correndo | G | Direcional para a esquerda |
| Pausa, com a lista de combos e as opções | Esc ou Tab | Menu ou direcional para cima |
| Recomeçar o Treino | R | View |
| Treino: os dois voltam à posição, sem recomeçar | B | Direcional para a direita |
| Testes do Treino: Ultimate, clash, transformação, o que o rival faz e câmera lenta | Esc | Menu |
| Nos menus: andar, escolher, voltar | Setas, Enter, Esc | Direcional, A, B |
| Dificuldade, na tela de escolha | Q / E | LB / RB |
| Tirar o som, fora da luta | M | – |
| Quadros por segundo / qualidade da imagem (também em Opções) | F3 / F4 | – |

No modo 2 Jogadores dá para jogar com dois controles, um controle e o teclado, ou os dois no mesmo teclado; o jogador 2 usa as setas e o teclado numérico (a lista completa está em Controles, no menu). A qualidade da imagem e a tela cheia ficam em Opções. O jogo reconhece sozinho controles de Xbox (XInput), DualSense, DualShock 4 e genéricos, por cabo ou Bluetooth (`DKControleHid.cpp`), e as telas mostram os botões da marca que está em uso; genérico usa os do Xbox.

Os combos estão em `Content/Dados/golpes.json`, em `estilos`.

## Mandar para os amigos

`powershell -ExecutionPolicy Bypass -File Ferramentas\empacotar.ps1` gera `Pacote\Windows`, que roda sem o Unreal. Compacte a pasta inteira em .zip e mande. Dentro dela, `Medir desempenho.bat` testa o PC em cada qualidade e escreve `resultado.txt`.

Na primeira vez o jogo mede o PC e escolhe a qualidade. O que cada nível desliga vem do Unreal; as correções da qualidade baixa ficam em `Config/DefaultScalability.ini`.

## Pacotes da Fab

O fogo que fica ardendo no chão depois das explosões de fogo e o quadro preto e branco dos momentos de grande força (o golpe que decide cada Ultimate, disputa vencida, nocaute, investida e golpe carregado até o fim, nas regras `Fx::Quadro`) vêm de dois pacotes gratuitos da Fab, da Vefects: **Free Fire** e **Easy Impact Frames**. A licença não deixa publicar os arquivos deles, então as pastas ficam só na sua máquina (estão no `.gitignore`). Para ter esses efeitos em outro computador, adicione os dois pacotes ao projeto pelo Epic Games Launcher: eles têm de cair em `Content/Vefects`. Sem eles o jogo funciona igual, só com os efeitos próprios.

## Onde mexer

| Arquivo | O que tem |
|---|---|
| `Content/Dados/*.json` | Números das regras, golpes, combos, níveis do rival, personagens e sons |
| `Source/Darkatos/Regras/` | As regras, traduzidas arquivo por arquivo de `src/`, sem nada do Unreal |
| `Content/Dados/movimentos.json` | As poses, os golpes e as sequências feitos à mão, em ângulos |
| `Content/Dados/capa.json` | Onde a capa do Dedos gruda na pele (só a linha do pescoço), onde ela descansa por cima dos ombros e o contorno do corpo em que ela bate. Sai do modelo dele: se o modelo mudar, rode `node Ferramentas/animar/capa.mjs` |
| `Content/Dados/capa_soberano.json`, `capa_soberano.malha` | O mesmo para o Soberano, e a capa modelada dele, com cada ponto preso a uma grade de pano. Saem de `gerar_soberano.sh` |
| `Source/Darkatos/DKMovimento.cpp` | O movimento: molas do voo, passadas, pés presos no chão e passagem entre poses |
| `Source/Darkatos/DKPose.cpp` | Leva a pose para os ossos do modelo |
| `Source/Darkatos/DKLutador.cpp` | O corpo na tela: escolhe o movimento de cada estado, o que cada poder pede aos efeitos, espada |
| `Source/Darkatos/DKModo.cpp` | Liga as regras à tela: comandos, atalhos, a ordem de cada quadro |
| `Source/Darkatos/DKArena.cpp` | Céu, sol, névoa volumétrica, luz da brasa, chão, mar, montanhas, pedras, capim, marcas no chão e a imagem final |
| `Source/Darkatos/DKEfeitos.cpp` | Todos os efeitos: partículas, fogo, fagulhas, relâmpagos, ondas, lascas e luzes |
| `Source/Darkatos/Regras/Cena.cpp`, `Fera.cpp` | Os especiais e os finais: tempos, câmera e golpes. O movimento do dragão de raios (`Fera.cpp`) está guardado: as cenas do Boris agora são de tempestade |
| `Source/Darkatos/DKCena.cpp` | Mostra a Terra, a lua (inteira e se partindo), o sol e as estrelas |
| `Source/Darkatos/DKRuina.cpp` | O chão que os especiais abrem: cratera, vala, placas partidas e rachaduras. Quem decide é `dk::Ruina`, em `Cena.cpp`; a forma está em `materiais/ruina.hlsl` |
| `Source/Darkatos/DKPedras.cpp` | As pedras que levaram golpe e os pedaços que caem. Quem cava, acha o que perdeu o apoio e parte é `Regras/Rocha.cpp`; o tamanho do rombo de cada poder está em `Partida::ferir` e em quem a chama. A forma de cada pedra vem de `Content/Dados/formas_pedras.json`, feito por `Ferramentas/arena/formas.py` (rode de novo se trocar as pedras). Os pedaços machucam quem está embaixo (`Partida::esmagar`; `cacoDano` e `cacoMax` no `regras.json`). Dá para pousar nelas, inteiras ou quebradas: `Partida::pisoEm`. O material é `materiais/pedra_quebrada.hlsl`, importado com `importar.py pedras` |
| `Ferramentas/cenas/` | `terra.mjs` parte a Terra em pedaços, `astros.py` faz as fotos da Terra e da lua a partir dos mapas da NASA, `sol.py` faz as do sol com fotos da sonda SDO e `exportar.mjs` tira o dragão do original. O movimento dos pedaços está em `materiais/espaco.hlsl` |
| `Source/Darkatos/DKPacotes.cpp` | Os efeitos prontos da Fab: fogo que fica no chão e quadro de impacto |
| `Source/Darkatos/DKJanela.cpp` | Fora da tela cheia, não deixa a janela ficar do tamanho do monitor, com a barra de título fora da tela |
| `Source/Darkatos/DKLote.cpp` | Desenha centenas de peças de efeito de uma vez, para uma ou mais câmeras |
| `Ferramentas/materiais/*.hlsl` | As fórmulas de cor e luz do chão, das pedras, do céu e de cada efeito; depois de mexer, rode `importar.py` com `efeitos` (e `novos`, se pôs textura ou modelo novo em `Fonte/Arena`) ou, para o espaço, com `cenas`. `raios` refaz só o que a tempestade do Boris usa: chamas negras, relâmpagos, nuvens e a lua que se parte. `galaxia` refaz só o que o especial do Raff usa: Marte (inteiro, em pedaços, o chão e o céu), os planetas e as órbitas do sistema solar, a esfera gigante (`M_Massa`), a Via Láctea, as estrelas e as cópias em verde da lua que se parte e do sol (`M_…_Raff`). `colossal` refaz só o que o Ultimate do Dedos usa: o corpo do rival se desfazendo. `capa` refaz só o pano do Dedos e do Soberano, com o tecido de `pano.hlsl`. `solar` refaz só a aura do Soberano, e `fim`, o planeta destruído com a fumaça e as gotas de lava |
| `Ferramentas/materiais/imagem.hlsl` | A lente e o filme da imagem final: curva de contraste, correção de cor, nitidez, vinheta, borda colorida e grão (`importar.py imagem`). Toma o lugar do tonemapper do motor, então os ajustes de cor do post process não têm efeito. O foco da câmera é `ADKModo::Focar` |
| `Ferramentas/materiais/velocidade.hlsl` | O fundo que borra no voo rápido (`importar.py velocidade`). A intensidade de cada nível do menu, junto com a do desfoque do motor, está em `ADKModo::Borrar`; a lente que abre, o tranco da arrancada, a inclinação na curva e a trepidação são `Pressa`, `Embalo` e `Inclina`, em `DKCamera.cpp` |
| `ADKLutador::Rasante` | A poeira do voo rasante: começa a 14 m/s e a menos de 5 m do chão, e cresce com a velocidade. Não há água porque a luta acaba a 85 m do centro (`raioArena`) e o mar começa perto de 103 m |
| `Ferramentas/materiais/acabamento.hlsl` | A última camada do corpo de todo lutador: poros, fios do pano, rugosidade, frestas e a pele que espalha a luz (`SSP_Pele`). `importar.py acabamento` refaz todos, as capas e o aço; `Ferramentas/arena/detalhe.py` faz as duas imagens de relevo miúdo |
| `Ferramentas/arena/desgaste.py`, `materiais/desgaste.hlsl` | O desgaste da luta. A lista `FERIDAS` diz, para cada lutador, onde a roupa rasga, onde a pele corta, em que sentido e com quanta vida perdida; o programa grava `T_Dano_<Quem>`. Mexeu nela, ou trocou o modelo: rode o programa e `importar.py acabamento` |
| `Ferramentas/materiais/olhos.hlsl` | Os olhos nos closes: brilho molhado, íris para dentro e sombra da pálpebra. O lugar e a cor dos olhos de cada lutador estão em `OLHOS`, em `importar.py` |
| `Config/DefaultScalability.ini` | O que cada qualidade gráfica muda: oclusão de ambiente, sombras suaves, relevo do chão e a grade da névoa. O tamanho em que o jogo desenha antes do TSR ampliar está em `DKQualidade.cpp` (`Escala`) |
| `Source/Darkatos/DKTelas.cpp`, `DKTelasDesenho.cpp` | Menus, pausa, resultado e torre: o que cada comando faz e, no segundo, o desenho |
| `Source/Darkatos/DKPincel.cpp`, `DKBotoes.cpp` | O pincel das telas (formas, letras, símbolos e botões), numa folha de 1080 de altura que acompanha a janela |
| `Source/Darkatos/DKPalco.cpp` | Os lutadores em 3D do menu e da escolha, e os retratos |
| `Source/Darkatos/DKEntrada.cpp`, `DKAjustes.cpp` | Teclado, mouse e controles; o que fica guardado de um dia para o outro |
| `Source/Darkatos/DKSom.cpp`, `DKMusica.cpp` | Sons e falas; mesa de som e qual música toca em cada momento |
| `Source/Darkatos/DKCamera.cpp`, `DKPlacar.cpp` | Câmera e placar. Na luta as pedras nunca somem: a câmera dá a volta ou chega mais perto (`Partida::livreAte` diz até onde o caminho está livre). Só nas cenas, em que ela tem lugar marcado, a pedra da frente some (`ADKArena::Atualizar`) |
| `Source/Darkatos/Regras/Torre.cpp` | As três torres e o chefão |
| `Content/Fontes/` | As letras do jogo e as licenças delas |
| `Source/Darkatos/DKAnim.cpp`, `DKCapa.cpp`, `DKRastro.cpp` | Mostra a pose à mão ou o clipe da cena, pano da capa e fita da lâmina |
| `Source/Darkatos/DKMaos.cpp` | Os dedos: poses de `Content/Dados/maos.json`, molas e ossos. Quem escolhe a mão de cada momento é `ADKLutador::Maos`, em `DKLutador.cpp` |
| `Source/Darkatos/DKArmadura.cpp` | Ombreiras e abas do saiote do Marcão, e as abas do saiote do Raff, que acompanham os braços e as coxas |
| `Source/Darkatos/DKQualidade.cpp` | Escolha da qualidade gráfica |
| `Source/Darkatos/DKTeste.cpp`, `DKTesteMenus.cpp`, `DKEnsaio.cpp`, `DKMedir.cpp` | Teste automático, ensaio dos movimentos e medidor de desempenho |
| `Fonte/` | Modelos, arena, texturas, sons, vozes e músicas originais, antes de importar |

Para medir a 1440p em qualquer monitor, abra o pacote com `-DKMedir -DKCaso=1 -DKSoUm -windowed -resx=2560 -resy=1440 -ForceRes` (caso 1 = Alta). Medida logo depois da Épica, a Alta sai mais baixa do que é. Para gravar o som do teste dos menus, use `-DKGravar` sem `-nosound`: sai em `Saved/BouncedWavFiles/som.wav`. Na Praça Sete (`-DKArena=praca`), `-DKEstrago` explode carros e prédios sem parar: é o pior caso da arena.

## Mexeu nas regras?

`powershell -ExecutionPolicy Bypass -File Ferramentas\comparar\comparar.ps1 -Jogo <pasta do darkatos-kombat>` joga centenas de lutas iguais no jogo do navegador e no porte e aponta o primeiro quadro diferente. Os três especiais e seus finais agora são só deste jogo (destruição do cenário), então neles a diferença é esperada. O agarrão também: as posições dos dois lutadores mudaram aqui, em dezembro de 2026. Enquanto os dois jogos existirem, regra nova entra nos dois ou a comparação acusa.

Os JSON saem do jogo original com `JOGO=<pasta> node Ferramentas/animar/exportar.mjs Content/Dados`. Depois que o original for aposentado, edite direto.

## Movimentos

Na luta nada é clipe gravado. Uma pose é uma lista curta de ângulos (quanto o braço sobe, quanto o joelho dobra), escrita à mão em `Content/Dados/movimentos.json`; a primeira linha dele explica cada letra. A cada quadro `DKMovimento` mistura as poses e `DKPose` as leva aos ossos dos três lutadores.

- **Voo:** a pose sai da velocidade, da aceleração e da curva, com uma mola por ângulo: o quadril responde primeiro, braços e pernas chegam depois. Há pairar, seis direções, arrancada (encolhe e estica), cruzeiro, turbo, freada e procura do chão. No voo rápido a cabeça vai na frente e o corpo se inclina para dentro da curva. De lado e de ré ninguém vira as costas: valem as poses `veloz_lado_<nome>` e `veloz_tras_<nome>`, e o corpo continua encarando o rival.
- **Chão:** as passadas (andar, trotar e correr, oito direções) vêm de `Content/Dados/passadas.json`, tirado das animações que acompanham o Unreal por `Ferramentas/animar/capturas.py` e `capturas.mjs`. Parado, cada pé fica preso no lugar e só muda dando um passo.
- **Reações e pouso:** ao apanhar, a pose `dor_…` é só o instante do impacto; quem leva o corpo dali até a guarda é uma captura de `Content/Dados/reacoes.json`, sorteada entre as que servem para aquele lugar do corpo (`costas` para quem leva por trás). O pouso comum também é captura (`Aterrissa`). São diferenças somadas à guarda de cada lutador, então o Boris reage com a mão na bainha. Exagero demais ou de menos: mude o `ganho` da captura no JSON, sem compilar. Quem vinha correndo e solta o direcional trava com uma passada (`Freia_…`, uma para cada lado); quem é arremessado voa com braços e pernas moles (`Voa_Mole`); e, com 65% da vida ou menos, quem caiu se levanta apoiado no joelho (`Levanta`) em vez de saltar de pé. Essas três são do Game Animation Sample, da Epic. O arquivo sai de `capturas.py` (rodado também com `gasp`) e `reacoes.mjs`; a conta das juntas, comum às passadas, está em `juntas.mjs`.
- **Golpes:** em `golpes`, o tempo 1 é o impacto e 2 é o fim, com os números de `golpes.json`; mudou lá, o movimento acompanha. O quanto passa do ponto e a volta à guarda saem sozinhos.
- **Trocas:** todo movimento novo herda a posição e a velocidade do anterior.

Para mudar um movimento basta editar o JSON e abrir o jogo, sem compilar nem importar. Para julgar, `-game -DKEnsaio=Cruzeiro+Socos -DKEu=dedos -usefixedtimestep -fps=60` (ou `Tudo`) joga trechos curtos, fotografa em `Saved/Ensaio` e escreve no log o maior pulo de um osso e o quanto o pé desliza. Os nomes estão em `DKEnsaio.cpp`.

Os especiais e os finais continuam gravados, em `Fonte/Modelos/SK_*.glb`, a 60 quadros por segundo, por `Ferramentas/animar/assar.mjs` (os outros clipes de lá são os do jogo do navegador e não são mais usados na luta). O Boris tem dois ossos a mais, `EspadaMao` e `Bainha`, que dizem onde a espada fica; a espada sai de `espada.mjs` e as texturas de `texturas.py`.

O corpo do Boris é outro desde dezembro de 2026: veio de um modelo pronto de 181 MB (fora do repositório) e foi reduzido, com o relevo assado na textura, por `Ferramentas/animar/corpo/gerar.sh`, que também põe o esqueleto e leva as animações antigas para ele. Os ossos são os mesmos de antes e mais três por dedo (`LeftHandThumb1` a `LeftHandPinky3` e os da direita).

O do Dedos passou pelo mesmo caminho, com `Ferramentas/animar/corpo/gerar_dedos.sh`: esqueleto até os dedos e um osso em cada olho (`LeftEye` e `RightEye`), de onde saem os raios. O pedaço de capa que vem no modelo é tirado; ela continua sendo a do jogo, com o mesmo pano, e só as medidas de `capa.json` são refeitas no corpo novo.

**Soberano**, a transformação do Dedos, é outro modelo com os mesmos ossos e as mesmas animações (`Ferramentas/animar/corpo/gerar_soberano.sh`; importar com `importar.py soberano`). Quem tem `"soberano": true` nos poderes, em `personagens.json`, troca de corpo no clarão da cena: `Lutador::ascender` conta o tempo, `ADKLutador::Trocar` muda o modelo e `Majestade` faz o ar e o chão em volta. Ele não solta fumaça nem faísca: o que tem em volta é uma aura solar (`Ferramentas/materiais/aura_solar.hlsl`), de fios ralos que sobem, somem e voltam, e correm para trás quando ele se move. Ela só nasce no espaço, depois que ele recebe a energia do sol, e some 2 s depois do pouso (`TSol`); só outra transformação a acende de novo. `ADKLutador::AuraDoSol` diz o quanto, em cada momento. As poses dos poderes são `soberano_fogo` (no ar) e `soberano_grito` (no chão), em `movimentos.json`, e todos os números começam com `sober` no `regras.json`. Nos dois corpos, `Ferramentas/animar/corpo/dedos/12_ombros.py` faz o peito e o escudo andarem com a coluna e não com os ombros. A cabeça é a do Dedos, com os lados do cabelo e o bigode grisalhos: `Ferramentas/animar/corpo/dedos/11_cabeca.py` a troca e pinta `Fonte/Arena/T_Rosto_Soberano.png`; no Unreal ela é uma peça à parte do modelo, com o material `M_Rosto_Soberano`, que é onde a visão de calor aparece. A capa é a do próprio modelo: a grade de pano é que se mexe e a malha, com as dobras, vai junto; `UDKCapa::Engrandecer` diz o quanto ela cresce, para onde o vento a leva e o quanto ela se abre em volta do corpo (`ADKLutador::SoprarCapa` escolhe por estado). Só a linha do pescoço é presa; o manto todo, desde os ombros, é pano. O feixe, que o raio do Ultimate também usa, é `ADKLutador::FeixeSoberano`; é uma coluna cheia (bandeira 8 de `materiais/raio.hlsl`), da mesma grossura do começo ao fim: `Grosso` é o raio dela em metros. Se importa com `importar.py feixe`; a largura a cada distância, `DKAberto`, está lá e em `DKLote.h`: mudou numa, mude na outra.

O do Marcão também, com `Ferramentas/animar/corpo/gerar_marcao.sh`: esqueleto até os dedos e um osso em cada peça solta da armadura, as ombreiras (`LeftOmbreira`, `RightOmbreira`) e as abas do saiote (`AbaFrente`, `AbaTras`, `LeftAba`, `RightAba`). A ombreira sobe com o braço e as abas abrem com a coxa. Na luta quem gira essas peças é `DKArmadura.cpp`; nos clipes gravados, `Ferramentas/animar/armadura.py`. As duas contas são a mesma: mudou numa, mude na outra.

**Dano dos poderes.** Ki, ki segurado, RT + X, RT + Y e Ultimate tiram o mesmo com qualquer lutador, transformado ou não: `Pancada::poder` ignora força, energia, fúria e transformação, que só valem para soco e chute. Os números estão no `regras.json`; como cada poder acerta de um jeito, `laserDano`, `metralhaDano` (por tiro) e `bolaDano` somam 90 com o botão segurado até o fim, `negrasGolpe` + `negrasDano` somam o mesmo que o raio inteiro, e `ultDano` é a cena toda (`Cena::arremata` completa a conta). A exceção é o Soberano, que existe para ser mais forte: raio, laser, Volta ao Mundo e Ultimate dele tiram mais, pelos números `sober` do `regras.json`; a Palma Sônica tira o mesmo que as outras habilidades.

**Combo, forma e pedra.** Os três primeiros golpes de um combo tiram o dano inteiro; dali em diante cada um tira 7% menos, até 40% (`comboLivre`, `comboCai` e `comboMin` no `regras.json`; `Lutador::abate`). A cena do Ultimate não entra na conta. A transformação dura `transDura` segundos, com o tempo que falta numa barra embaixo dos losangos; transformado ele não junta losangos, a não ser o Marcão no 6º Portão. Arremessado contra uma pedra, o rival fica cravado nela por `pedraPreso` segundos (`Lutador::cravar`), uma vez por combo; na segunda, ou mais rápido que `pedraVara`, ele a atravessa.

**Corpos sem vida.** As poses de quem perde vêm do pacote Dead Bodies Poses, do nikoff (Fab), convertidas para `Content/Dados/mortos.json` por `Ferramentas/animar/capturas.py` (com `mortos`) e `mortos.mjs`; o pacote só é preciso para refazer. O jogo sorteia entre de costas, de lado e de bruços; quem morre batendo numa pedra fica sentado nela, e a do pescoço quebrado é `pescoco_morto`, em `movimentos.json`.

**O planeta destruído.** Só o Tengai Shinsei do Boris deixa o mundo destruído, e só quando o rival sobrevive (`Cena::fim`); os outros especiais devolvem a arena inteira. Quem troca o cenário é `ADKArena::Fim`: céu sem atmosfera, com a galáxia e um pedaço do planeta de núcleo aberto (`ceu_fim.hlsl`), chão e mar rachados com plasma no fundo das fendas (`chao_fim`, `mar_fim`), rochas que boiam e giram (`M_Pedaco_Fim`), colunas de fumaça na névoa volumétrica (`nevoa.hlsl`, número `Fim`) e mais clarão na imagem. Mudou, importe com `importar.py fim`.

**Fim do Mundo**, o final do Ultimate do Soberano (Fúria de Aço, a cena `aco`): depois do raio visto do chão há um corte só. Dali até ele pairando nos destroços é uma tomada única, `Cena::tomadaTerra`, e os trechos `dEntra` a `dExplode` só mudam o que acontece na frente dela. O raio cruza a tela no mesmo sentido do chão, do alto à esquerda para baixo à direita: quem garante isso é `cam.rola`, a câmera tombada, e `terra.giro`, que põe a ilha do lado esquerdo. O Dedos está no chão, então o raio nasce para dentro da Terra: do lado da ilha só aparece um ponto em brasa, nunca um raio vindo de fora, e a força toda sai do outro lado. Esse ponto, o que jorra da saída, a luz das rachaduras e a explosão estão em `materiais/explosao_terra.hlsl`; a Terra, em `terra.hlsl`. Mudou um deles, importe com `importar.py terra`.

**A cena da transformação do Soberano** passa por três lugares, com o tempo parado para o rival até `soberRaio`. Os tempos, em segundos, estão no `regras.json`: raiva até `soberPunho`, salto, a subida em `soberEspaco` (nuvens, azul, estrelas e o sol nascendo, numa tomada só; `Lutador::altura` diz quanto falta), parado em órbita em `soberOrbita`, braços que se abrem em `soberAbre`, carga solar em `soberCarga`, olhos que brilham, sem disparar, em `soberOlhar`, um segundo e meio de braços abertos com a câmera recuando em `soberPleno`, clarão e corpo novo em `soberTroca`, mergulho em `soberDesce`, meteoro na ilha em `soberCai`, batida no chão em `soberRaio` e controle de volta em `soberPrep`. `Lutador::ascender` diz onde ele está, os sons e as pancadas; `FDKCamera`, as oito tomadas; `ADKLutador::Pose`, o corpo (`solar_agacha`, `solar_abre`, `cruzeiro_dedos`, `pouso_heroi`); `Ascensao`, a energia e o fogo; `SoprarCapa`, a capa; `ADKArena::Luz`, a luz do sol, que na órbita vira para vir do sol da cena e faz as sombras. O espaço inteiro (Terra, ar, sol e estrelas) é o material `M_Orbita` (`Ferramentas/materiais/orbita.hlsl`) numa bola que anda com a câmera; mudou, importe com `importar.py orbita`. As falas são três: `transforma_ira` na raiva, `transforma_sol`, calma, enquanto os braços se abrem (dali até a queda ele fica de boca fechada e nada treme) e `transforma_pouso` logo depois da batida; em `sons.json`, `de` e `quais` dizem que gravações cada uma usa, e a do sol tem a própria. A música é `transformacao_dedos`, que entra junto com a cena; a virada dela, em 9,4 s, cai nos olhos acendendo (`soberOlhar`): mudou um tempo antes disso, os dois se separam. Sem esse arquivo, toca a do especial, com a virada na batida.

**Rosto do Dedos.** É o teste do rosto realista; o Soberano usa a mesma cabeça. `Ferramentas/animar/corpo/dedos/13_rosto.py` abre os olhos e a boca na malha e cria pálpebras, cílios, globo, dentes, língua, bigode e sobrancelhas de fios, mais oito formas: Abre, Dentes, Franze, Ergue, Pisca, Aperta, Sorri e Bico (deltas abaixo de 0,05 mm são zerados). `14_pele.py` faz a pele em 2K (`T_Rosto_Dedos` e `_D` com poros e aspereza) e as rugas dinâmicas em 1K (`_R`). Os materiais são `rosto_*.hlsl`, `olho_vivo.hlsl`, `boca.hlsl` e `pelo.hlsl`; quem escolhe a cara de cada momento é `ADKLutador::Expressao`, em `DKLutador.cpp`, desligando os morph targets fora da distância visível (`DKQualidade::AlcanceRosto`). Os dois scripts rodam dentro de `gerar_dedos.sh` e `gerar_soberano.sh`; depois, `importar.py dedos soberano` importa com 4 LODs (retirando `M_Pelo`, `M_Boca` e `M_Cabelo` progressivamente à distância e desligando sombras VSM nas peças finas).

**Cabelo do Dedos.** `cabelo.py`, chamado por `13_rosto.py`, alisa o cabelo esculpido, que vira só o fundo escuro, e planta por cima cerca de 3,5 mil fitas (~40 mil triângulos no LOD0): raspado dos lados, cachos fechados no topo, uns poucos caindo na testa e fios soltos. Corte, comprimento e penteado mudam lá (`rumo`, `faz`). Os fios de cada fita, a cor e o brilho são de `Ferramentas/materiais/cabelo.hlsl` (`MSM_HAIR` em PCs fortes) e `cabelo_leve.hlsl` (`MSM_DEFAULT_LIT`, sem dither temporal, na qualidade Baixa e em placas integradas via `DKQualidade::CabeloLeve`). Gelo e sombra do chefão não podem cobrir as fitas com outro material, senão aparece o retângulo delas: `ADKLutador::Cobrir` e `ADKBoneco::Ensombrar` põem `M_Nada` (mascarado em zero) ali e mudam a cor no próprio cabelo.

**Rosto e cabelo do Boris.** Segue o mesmo padrão do Dedos (`Ferramentas/animar/corpo/boris/14_pele.py`, `13_rosto.py` e `cabelo.py`, rodando dentro de `gerar.sh`): pele 2K (`T_Rosto_Boris`, `_D` com poros, aspereza e relevo) e rugas dinâmicas em 1K (`_R`), preservando a gola alta branca; olhos 3D (`M_Olho_Boris`, em `olho_boris.hlsl`) que são castanho-escuros vivos normalmente e viram Sharingan no direito e Rinnegan no esquerdo quando `Poder` sobe, com lágrimas de sangue molhadas na pele (`olho_tempestade.hlsl` com `ROSTO_NOVO`); boca interna com dentes e língua (`M_Boca`); cílios, sobrancelhas, bigode, mosca e barba curta do queixo em fios 3D (`M_Pelo_Boris`); cabelo de cachos abertos em fitas (`M_Cabelo_Boris` e `M_Cabelo_Boris_Leve`) por cima do cabelo esculpido do modelo, que fica e dá a silhueta, as têmporas e a nuca; a altura da testa é a `LINHA` de `cabelo.py`, repetida em `14_pele.py` (mudou numa, mude na outra), e o tamanho dos cachos são os raios nas chamadas de `cachos`; e dez formas faciais (as oito do Dedos mais `PiscaD` e `PiscaE` para fechar e abrir cada pálpebra 3D separado na transformação). Depois de gerar, `importar.py boris` importa com 4 LODs e sem sombras VSM nas peças finas.

**Visão de calor.** A pele do Dedos é o material `M_Dedos` (`Ferramentas/materiais/calor_olhos.hlsl`): igual à textura dele, mais o rosto que esquenta em volta dos olhos, com as veias avançando das pálpebras. O número `Calor` vai de 0 (nada aparece) a 1 (carregado) e 1,2 (soltando), e quem mexe nele é `ADKLutador::CalorDosOlhos`. O desenho das veias é `Fonte/Arena/T_Olhos.png`, feito por `Ferramentas/animar/corpo/dedos/10_olhos.py`; mudou o desenho, a cor ou a força, importe com `importar.py pele`. No rosto novo a luz nasce dentro do olho (`olho_vivo.hlsl`: íris, vasos, globo inteiro), atravessa a pálpebra, que é fina, e só depois as veias, escuras contra ela, começam a queimar e saltam da pele; a cor no rosto é sempre rubi, preparando e disparando; laranja, só o raio. As pálpebras e a testa reagem em `ADKLutador::Expressao`.

**Golpes do Soberano.** Transformado, o Dedos fica com o raio e o laser e troca o resto. A Palma Sônica (`baterPalma` e `levarPalma`, em `Lutador.cpp`) é uma onda que anda sozinha depois da batida; quem a desenha, entortando a imagem, é `ADKLutador::OndaDaPalma`. Na Volta ao Mundo (`darAVolta` e `atualizarVolta`) ele continua, para as regras, parado onde estava: só a imagem viaja, com `Lutador::voo`, e enquanto se vê a Terra (`noPlaneta`) o tempo para para o rival. O toque e o segurar do mesmo botão se separam quando ele é solto. O Ultimate é a Fúria de Aço (a cena `aco`), que acaba no Fim do Mundo quando o golpe fecha a luta: quem troca é o construtor de `Cena`, já que a ficha dele é a mesma do Dedos.

**Sem Escolha**, o Ultimate do Dedos sem transformação (a cena `pescoco`; `iniPescoco` e `passoPescoco`, em `Cena.cpp`): um soco abre distância, ele junta força com o punho no chão, avança, surge nas costas do rival, prende o pescoço num mata-leão e o torce até quebrar; do estalo (`Cena::ESTALA`) nasce uma onda sonora que varre o mapa sem destruir nada (`ADKLutador::OndaDoEstalo`), e ele cai de joelhos e grita. O chão só racha e acende com o grito. Se fecha a luta, o último trecho vira o `_final`: o mesmo grito e ele de joelhos até a tela fechar. As sequências são `cena_pescoco` e `cena_vitima_pescoco`, com as poses `pescoco_...`, em `movimentos.json`; os tempos delas são os de `duracoes`: mudou um, mude o outro. `ADKLutador::MataLeao` encosta um corpo no outro e leva os braços dos dois ao lugar, qualquer que seja a altura do rival. Os sons são `pescoco`, `estrondo` e a voz `dedos_angustia`; a música é `especial_dedos_pescoco` (`especial_quem_cena` vale antes de `especial_quem`). O narrador não diz o nome, porque a gravação do Dedos é a do Fim do Mundo.

**Sopro Congelante.** O jato (vapor, agulhas de gelo, cacos e chão congelado) está em `Sopro`, `Congelar`, `Frio`, `QuebrarGelo` e `AndaGeada`, de `DKEfeitos.cpp`. No corpo de quem congela, `ADKLutador::Gelar` cresce a geada (`M_Geada`, por cima da pele e da espada, e `M_Capa_Geada`) e ergue o bloco (`M_Bloco_Gelo`). As contas estão em `materiais/gelo.hlsl`, `geada.hlsl`, `geada_chao.hlsl` e `caco.hlsl`; as texturas `T_Geada` e `T_Gelo` e o modelo `SM_Bloco_Gelo` saem de `Ferramentas/arena/gelo.py`. Mudou qualquer um deles, importe com `importar.py gelo`.

### Ki ou concentração

**Agarrão.** As regras (`pegar`, `atualizarAgarrao` e `atualizarArrasto`, em `Lutador.cpp`) só dizem onde os dois ficam. Quem prende um corpo no outro é `ADKLutador::Pegar`: acha a palma de quem segura, põe ali o pescoço do rival (ou o rosto, no Raff), faz o corpo pender com peso, dobra as pernas para não entrarem no chão e leva os braços dos dois ao lugar. As poses estão em `movimentos.json`, nas sequências `bote_agarra`, `pegada`, `preso_pegada` e `pegada_solta`, e nas que têm `_rosto` no nome. As horas dos socos e da pancada são as mesmas nas regras, nas sequências, em `SocoPreso` e em `Pegar`: mudou uma, mude as outras.

**Raff** não existe no jogo do navegador: foi feito aqui, em dezembro de 2026, com base no Broly de Dragon Ball Z. O corpo vem de um modelo pronto (fora do repositório) e é refeito por `Ferramentas/animar/corpo/gerar_raff.sh`; a tira da frente do saiote não tem osso, vai de uma perna à outra e estica como cortina. O que ele tem de próprio são chaves em `poderes`, no `personagens.json`, e qualquer personagem pode usar: `esfera` (rajada segurada: a esfera cresce na palma e ele continua andando), `peito` (o raio sai do peito), `couraca` (quantos golpes leves aguenta sem parar o ataque), `furia` (com pouca vida fica mais forte até o fim do round), `arrasta` (o agarrão esfrega o rival no chão) e `pesado` (pousa com estrondo). Quem tem `furia` também carrega o Ki de outro jeito: `explodirKi`, nas regras, e as poses `ki_raff…`. Os números ficam em `regras.json`: `esfera…`, `couraca…`, `furia…` e `arrasta…`. O especial, Meteoro Colossal, e o final, Galáxia Apagada, não usam clipes gravados: são as sequências `cena_meteoro`, `cena_vitima_meteoro` e as `_final` delas, em `movimentos.json`, com os tempos de `duracoes` em `Cena.cpp`. Mudou um, mude o outro. A história é uma só: ele gira com o rival preso pelos pulsos (`ADKLutador::Girar`) e o joga no espaço, a esfera cresce em cima da mão dele até ficar maior do que a ilha (`Cena::segura`; `GIGANTE` é o raio dela), sai dali e o acerta em órbita, e ele volta como meteoro. Se o golpe fecha a luta (`Cena::vaiAcabar`), a mesma esfera segue, nos trechos de `Cena::FinalRaff`: ele sai da Terra atrás dela e a empurra, com o rival preso na frente (`fSai`), contra a lua, que estoura e é engolida (`fLua`); olha ela seguir para Marte e a ultrapassa (`fObserva`); entra no planeta (`fMarte`), pousa, crava as mãos no chão e puxa (`fChao`), gira Marte e o arremessa nela (`fGira`), que o parte e puxa os pedaços para dentro (`fConsome`); depois vão os planetas do sistema solar (`fSistema`), o sol (`fSol`) e a Via Láctea (`fGalaxia`), até só restar ele no vazio (`fVazio`). `RLUA` e `RMARTE`, em `Cena.h`, são o tamanho da lua e de Marte; mudou um, mude o `ASTRO` em `importar.py`.

**Câmera lenta das cenas.** Os trechos lentos dos especiais e dos finais de todos ficam na tabela `LENTAS`, no começo de `Cena.cpp`: personagem, se é o final, o trecho, de que hora a que hora e a que velocidade. A cena inteira desacelera junto (corpo, câmera, efeitos), então os tempos de `duracoes` e de `movimentos.json` não mudam por causa dela.

**Mario Boros** também só existe aqui: espadachim das chamas, inspirado no Rengoku de Kimetsu no Yaiba. O corpo vem de um modelo pronto (fora do repositório) e é refeito, sem os óculos e com a capa separada, por `Ferramentas/animar/corpo/gerar_mario.sh`; a espada e a bainha são modeladas e pintadas ali mesmo (`mario/espada.py` e `mario/espada_textura.py`). A capa tem mangas, então não usa a grade da capa do Dedos: é uma malha solta de pano (`Content/Dados/capa_mario.malha` e `capa_mario.json`), que `DKManto.cpp` simula com vento, colisão e gola presa. O uniforme se mexe no material (`roupa_mario.hlsl`). O que ele tem de próprio é a chave `chamas`, em `poderes`: a espada passa a luta inteira na mão, os golpes com `"efeito": "chama"` soltam fogo, a rajada é um corte que voa (segurada, uma fênix), a habilidade atravessa o rival numa linha de fogo e, com pouca vida, o coração incendeia (os números são os de `furia…`). O fogo do corpo é de `ADKLutador::Chamas`. Nas poses, `duas` diz quanto a mão esquerda segura o cabo junto com a direita. O especial, Purgatório Carmesim (`iniPurgatorio` e `passoPurgatorio`, em `Cena.cpp`), usa as sequências `cena_purgatorio` e `cena_vitima_purgatorio`; se o golpe fecha a luta, vêm as `_final`, com o dragão de `Fera.cpp`. Os tempos delas são os de `duracoes`: mudou um, mude o outro. Sem vozes nem música por enquanto: os arquivos seriam `Fonte/Vozes/mario_*.wav`, `narrador_mario`, `narrador_ult_mario` e `narrador_vence_mario`.

**Masterização das vozes.** As gravações como vieram do microfone ficam em `Fonte/Vozes/gravadas`; `Ferramentas/sons/vozes.py` lê de lá, equaliza, comprime, acerta o volume pelo tipo de fala (`VOLUME`), põe o eco do grito do Sem Escolha (`ECO`) e escreve as prontas em `Fonte/Vozes`. Por enquanto só as do Dedos passam por ele. Depois, apague de `Content/Sons` as que mudaram e rode `importar.py sons`.

**As vozes do Raff.** Ele ainda não tem vozes nem música: os arquivos seriam `Fonte/Vozes/raff_*.wav`, `narrador_raff`, `narrador_ult_raff` e `narrador_vence_raff`, e as falas já estão em `sons.json`.

Só tem ki quem vem de anime, ou quem o criador quiser: é a linha `"usaKi": true` do personagem em `Content/Dados/personagens.json`. Sem ela, ou com `false`, o personagem enche a mesma barra, com os mesmos números, concentrando: no chão põe a mão na terra, um campo entorta o ar em volta e as pedrinhas levitam; no ar, tudo em volta é sugado para ele. A capa, concentrando, sobe e fica flutuando: é o campo gravitacional, `Campo` em `UDKCapa::Passo`, mais forte quanto mais cheia a barra. Também troca a aura de chamas, o estrondo da barreira do som (disco de vapor), o som do voo rápido e o nome da barra. Decolar logo depois de concentrar no chão varre a poeira em círculo. Hoje Marcão, Boris e Raff têm ki e o Dedos não.

O que se vê está em `ADKLutador::Campo` e em `Levitar`, `Vibra` (o ar tremendo, em `ar*.hlsl`), `Entorta`, `Sugar` e `Barreira` de `DKEfeitos.cpp`; as poses são `concentra_chao` e `concentra_ar`; os sons (`campo`, `ar_*`, `sonico`, `voo_som`) são montados por `Ferramentas/sons/concentracao.py`.

### Mãos

As poses de mão ficam em `Content/Dados/maos.json`: punho, relaxa, pronta, aberta, palma, garra, faca, espada e bainha. Mudar ali não pede compilar. No golpe, no ki e na raiva a mão aperta e treme; no voo ela afina com a velocidade, fecha na arrancada e no turbo, abre na freada e, na curva, a de dentro abre e a de fora fecha, cada dedo com um atraso. No raio e no especial do Marcão e nas rajadas dele e do Boris as mãos se abrem com as palmas para o rival (poses `ki_frente`, `tiro` e `lanca`). Para ver de perto, junte `-DKPerto=RightHand` ao ensaio (`-DKLonge=60` em centímetros, `-DKGira=40` em graus).

**Braços cruzados do Marcão.** A pose é a `repouso_marcao`, do `movimentos.json`; `FDKMovimento::Descanso` faz o braço esquerdo entrar primeiro e o direito fechar por cima. O menu, a escolha e os retratos usam o clipe `Repouso` do modelo. Se mudar a pose, leve os braços para ele: `uv run --no-project --with numpy python Ferramentas/animar/bracos.py Marcao Repouso repouso_marcao` e depois `importar.py clipe=Marcao/Repouso`. O fim da cena final usa os mesmos braços: `bracos.py Marcao Cena_flash_Final repouso_marcao 5.6` e `importar.py clipe=Marcao/Cena_flash_Final`.

O mapa de relevo dos lutadores já vem no sentido que o Unreal usa, e o importador o inverte por engano. A parte `relevo` do `importar.py` desfaz isso e roda sozinha quando um lutador é importado; sem ela o rosto fica com emendas duras na luz.

Cada especial e cada final é uma animação só por pessoa: `Cena_<cena>` e `Cena_<cena>_Final` para quem ataca, `Cena_Vitima_<cena>` e `Cena_Vitima_<cena>_Final` para quem apanha. O tempo delas é o da cena: se mudar a duração de uma parte em `Cena.cpp`, grave de novo.

## Arena

`JOGO=<pasta do original> node Ferramentas/arena/exportar.mjs <pasta deste projeto>` tira do jogo do navegador o chão, as montanhas, as 24 pedras, o capim e as texturas, nos mesmos lugares e tamanhos, e grava em `Fonte/Arena`. `Ferramentas/importar.py` leva para o Unreal.

`JOGO=<pasta do original> node Ferramentas/cenas/exportar.mjs <pasta deste projeto>` faz o mesmo com o dragão das cenas (`Content/Dados/fera.bin`). A Terra em pedaços e as pedras dela: `node Ferramentas/cenas/terra.mjs Fonte/Arena`. Depois, `importar.py cenas`. O sol do Marcão usa o mesmo modelo em pedaços; para refazer só ele, `importar.py sol`. Saturno e a Via Láctea do Raff são fotos preparadas por `Ferramentas/cenas/galaxia.py`; para refazer só o que ele usa, `importar.py galaxia`.

**Sol, céu, chão e mar.** A altura do sol é um número só, `AlturaSol`, em `DKArena.cpp`; a cor da luz sai dele. Mudou, mude também `RUMO_SOL` no `importar.py`, que é o valor de fábrica dos materiais. O azul do céu é calculado (`materiais/ceu.hlsl`) e as nuvens vêm do HDR original (`Ferramentas/arena/ceu.py`). O volume do chão vem de `T_Chao_Altura` (`Ferramentas/arena/altura.py`) e é só para os olhos: os lutadores continuam pisando no plano. As poças (`materiais/poca.hlsl`) enchem com `ADKArena::Molhar`, na tempestade do Boris.

Os direitos dos sons estão em `Fonte/Sons/CREDITOS.md`, os das músicas em `Fonte/Musicas/CREDITOS.md` e os das texturas em `Fonte/Arena/CREDITOS.md`.

## Trabalho em grupo

`.uasset`, `.umap` e `.glb` não se misturam no Git. Antes de editar um, trave: `git lfs lock <arquivo>`. Código e JSON seguem o fluxo normal de branches.
