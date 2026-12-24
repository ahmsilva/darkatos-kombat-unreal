# Darkatos Kombat no Unreal

Porte do jogo do navegador para o Unreal Engine 5.9, em etapas. As regras da luta já são todas as do original (combos, contra-ataques, percepção, rajadas, laser, habilidades, disputa de raios, rounds e os quatro níveis do rival). Dedos, Marcão e Boris estão completos na tela: modelos, animações, golpes, poderes e vozes. A arena e todos os efeitos (energia, fogo, explosões, poeira, pedras que quebram, ondas de choque) também são os do original, assim como os três especiais e as três cenas finais (Fim do Mundo, do Dedos; Último Pôr do Sol, do Marcão; Noite sem Lua, do Boris). Ainda provisórios: menus, modos e música.

**Estado:** compila e roda no Unreal 5.9. Para o jogo se testar sozinho, abra com `-game -DKTeste -usefixedtimestep -fps=60`: fotos em `Saved/Teste`, resultado no log em `TESTE:`. São três grupos (0 Dedos, 1 Marcão, 2 Boris): `-DKGrupo=1 -DKSoUm` roda um só e `-DKPasso=Combo_S+Raio` escolhe os passos. Para abrir com uma dupla, `-DKEu=boris -DKRival=marcao`. Para medir quadros por segundo, use `-game -DKTeste -DKSemFotos`.

## Preparar

1. Unreal Engine 5.9, pelo Epic Games Launcher.
2. No Visual Studio Installer: "Desenvolvimento para desktop com C++" e "Desenvolvimento de jogos com C++".
3. `powershell -ExecutionPolicy Bypass -File Ferramentas\montar.ps1` compila e importa a arena, os três lutadores, os sons e os materiais.
4. Para jogar em tela cheia, abra `Jogar.bat` (Alt+F4 fecha). Para editar, abra `Darkatos.uproject` e aperte Play.

## Comandos

| Ação | Teclado | Controle Xbox |
|---|---|---|
| Mover | W A S D | Analógico esquerdo |
| Subir / descer | Espaço / C | LB / LT |
| Passo e voo rápido | Shift | A |
| Soco / chute (segurar carrega) | J / N | X / B |
| Rajada (segurar: laser do Dedos, metralha do Marcão, bola de fogo do Boris) | K | Y |
| Defesa; na hora do golpe, contra-ataque | L | RB |
| Carregar ki | U | RT |
| Raio | I | RT + Y |
| Habilidade (Sopro Congelante, Agarrão, Passo do Trovão) | O | RT + X |
| Especial, com o ki cheio | P | RT + B |
| Perseguição voando | U + Shift | RT + A |
| Investida (some e ataca) | J + Shift juntos | X + A juntos |
| Percepção | H | apertar o analógico esquerdo |
| Vingança, para sair de um combo | F | apertar o analógico direito |
| Olhar em volta | – | Analógico direito |
| Lutar de novo | Enter | A |
| Ajuda, dificuldade, quadros por segundo, qualidade, recomeçar | F1 a F5 | View muda a dificuldade |
| Trocar seu lutador / o rival (até a tela de escolha) | F6 / F7 | – |

Os combos estão em `Content/Dados/golpes.json`, em `estilos`.

## Mandar para os amigos

`powershell -ExecutionPolicy Bypass -File Ferramentas\empacotar.ps1` gera `Pacote\Windows`, que roda sem o Unreal. Compacte a pasta inteira em .zip e mande. Dentro dela, `Medir desempenho.bat` testa o PC em cada qualidade e escreve `resultado.txt`.

Na primeira vez o jogo mede o PC e escolhe a qualidade. O que cada nível desliga vem do Unreal; as correções da qualidade baixa ficam em `Config/DefaultScalability.ini`.

## Onde mexer

| Arquivo | O que tem |
|---|---|
| `Content/Dados/*.json` | Números das regras, golpes, combos, níveis do rival, personagens e sons |
| `Source/Darkatos/Regras/` | As regras, traduzidas arquivo por arquivo de `src/`, sem nada do Unreal |
| `Source/Darkatos/DKLutador.cpp` | O corpo na tela: escolhe a animação de cada estado, o que cada poder pede aos efeitos, espada |
| `Source/Darkatos/DKModo.cpp` | Liga as regras à tela: comandos, atalhos, a ordem de cada quadro |
| `Source/Darkatos/DKArena.cpp` | Céu, sol, neblina, chão, mar, montanhas, pedras, capim, marcas no chão e a imagem final |
| `Source/Darkatos/DKEfeitos.cpp` | Todos os efeitos: partículas, fogo, fagulhas, relâmpagos, ondas, lascas e luzes |
| `Source/Darkatos/Regras/Cena.cpp`, `Fera.cpp` | Os especiais e os finais: tempos, câmera, golpes e o movimento do dragão |
| `Source/Darkatos/DKCena.cpp` | Mostra o dragão, a Terra, a lua, o sol e as estrelas |
| `Source/Darkatos/DKLote.cpp` | Desenha centenas de peças de efeito de uma vez, para uma ou mais câmeras |
| `Ferramentas/materiais/*.hlsl` | As fórmulas de cor e luz do chão, das pedras, do céu e de cada efeito; depois de mexer, rode `importar.py` com `efeitos` ou, para o dragão e o espaço, com `cenas` |
| `Source/Darkatos/DKCamera.cpp`, `DKPlacar.cpp`, `DKSom.cpp` | Câmera, placar, sons e falas |
| `Source/Darkatos/DKAnim.cpp`, `DKCapa.cpp`, `DKRastro.cpp` | Passagem entre animações, pano da capa e fita da lâmina |
| `Source/Darkatos/DKQualidade.cpp` | Escolha da qualidade gráfica |
| `Source/Darkatos/DKTeste.cpp`, `DKMedir.cpp` | Teste automático e medidor de desempenho |
| `Fonte/` | Modelos, arena, texturas, sons e vozes originais, antes de importar |

## Mexeu nas regras?

`powershell -ExecutionPolicy Bypass -File Ferramentas\comparar\comparar.ps1 -Jogo <pasta do darkatos-kombat>` joga centenas de lutas iguais no jogo do navegador e no porte e aponta o primeiro quadro diferente. Enquanto os dois jogos existirem, regra nova entra nos dois ou a comparação acusa.

Os JSON saem do jogo original com `JOGO=<pasta> node Ferramentas/animar/exportar.mjs Content/Dados`. Depois que o original for aposentado, edite direto.

## Animações

As animações de `Fonte/Modelos/SK_*.glb` (110 do Dedos, 108 do Marcão, 115 do Boris) são as do jogo do navegador, gravadas a 60 quadros por segundo por `Ferramentas/animar/assar.mjs`. O Boris tem dois ossos a mais, `EspadaMao` e `Bainha`, que dizem onde a espada fica em cada quadro; a espada sai de `espada.mjs` e as texturas de `texturas.py`. Servem de ponto de partida: trocar uma por captura de movimento é importar outra com o mesmo nome em `/Game/<Lutador>/Anim`.

Cada especial e cada final é uma animação só por pessoa: `Cena_<cena>` e `Cena_<cena>_Final` para quem ataca, `Cena_Vitima_<cena>` e `Cena_Vitima_<cena>_Final` para quem apanha. O tempo delas é o da cena: se mudar a duração de uma parte em `Cena.cpp`, grave de novo.

## Arena

`JOGO=<pasta do original> node Ferramentas/arena/exportar.mjs <pasta deste projeto>` tira do jogo do navegador o chão, as montanhas, as 24 pedras, o capim e as texturas, nos mesmos lugares e tamanhos, e grava em `Fonte/Arena`. `Ferramentas/importar.py` leva para o Unreal.

`JOGO=<pasta do original> node Ferramentas/cenas/exportar.mjs <pasta deste projeto>` faz o mesmo com o que só aparece nas cenas: o dragão (`Content/Dados/fera.bin`), a Terra em pedaços, a lua e o sol.

Os direitos dos sons estão em `Fonte/Sons/CREDITOS.md` e os das texturas em `Fonte/Arena/CREDITOS.md`.

## Trabalho em grupo

`.uasset`, `.umap` e `.glb` não se misturam no Git. Antes de editar um, trave: `git lfs lock <arquivo>`. Código e JSON seguem o fluxo normal de branches.
