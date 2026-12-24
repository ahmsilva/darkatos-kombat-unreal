# Darkatos Kombat no Unreal

Porte do jogo do navegador para o Unreal Engine 5.9, em etapas. Hoje tem o Dedos contra um rival.

**Estado:** compila e roda no Unreal 5.9. Para o jogo se testar sozinho, abra com `-game -DKTeste -usefixedtimestep -fps=60`: fotos em `Saved/Teste`, resultado no log em `TESTE:`. Para medir quadros por segundo, use `-game -DKTeste -DKSemFotos`.

## Preparar

1. Unreal Engine 5.9, pelo Epic Games Launcher.
2. No Visual Studio Installer: "Desenvolvimento para desktop com C++" e "Desenvolvimento de jogos com C++".
3. `powershell -ExecutionPolicy Bypass -File Ferramentas\montar.ps1` compila e importa o Dedos.
4. Para jogar em tela cheia, abra `Jogar.bat` (Alt+F4 fecha). Para editar, abra `Darkatos.uproject` e aperte Play.

## Comandos

| Ação | Teclado | Controle Xbox |
|---|---|---|
| Mover | W A S D | Analógico esquerdo |
| Subir / descer | Espaço / C | LB / LT |
| Voo rápido | Shift | A |
| Soco / chute | J / N | X / B |
| Defesa | L | RB |
| Carregar ki | U | RT |
| Raio (3 barras) | I | Y |
| Rival: parado, defende, luta | T | direcional para cima |
| Recomeçar | R | View |
| Trocar a qualidade gráfica | G | – |
| Mostrar quadros por segundo | F | – |

Do 3º golpe em diante, W + ataque joga para cima e S + ataque joga para baixo.

## Mandar para os amigos

`powershell -ExecutionPolicy Bypass -File Ferramentas\empacotar.ps1` gera `Pacote\Windows`, que roda sem o Unreal. Compacte a pasta inteira em .zip e mande. Dentro dela, `Medir desempenho.bat` testa o PC em cada qualidade e escreve `resultado.txt`.

Na primeira vez o jogo mede o PC e escolhe a qualidade. O que cada nível desliga vem do Unreal; as correções da qualidade baixa ficam em `Config/DefaultScalability.ini`.

## Onde mexer

| Arquivo | O que tem |
|---|---|
| `Content/Dados/dedos.json` | Dano, tempo e efeito dos golpes, combos, vida, ki e velocidades |
| `Source/Darkatos/DKLutador.cpp` | Regras da luta, voo, reações, raio e câmera |
| `Source/Darkatos/DKAnim.cpp` | Toca as animações com passagem suave |
| `Source/Darkatos/DKCapa.cpp` | Pano da capa |
| `Source/Darkatos/DKModo.cpp` | Arena, recomeço e placar |
| `Source/Darkatos/DKQualidade.cpp` | Escolha da qualidade gráfica |
| `Source/Darkatos/DKTeste.cpp`, `DKMedir.cpp` | Teste automático das regras e medidor de desempenho |
| `Fonte/` | Modelo, texturas, sons e vozes originais, antes de importar |

## Animações

As 58 animações de `Fonte/Modelos/SK_Dedos.glb` são as do jogo do navegador, gravadas a 60 quadros por segundo por `Ferramentas/animar/assar.mjs`. Servem de ponto de partida: trocar uma por captura de movimento é importar outra com o mesmo nome em `/Game/Dedos/Anim`.

Os direitos dos sons estão em `Fonte/Sons/CREDITOS.md`.

## Trabalho em grupo

`.uasset`, `.umap` e `.glb` não se misturam no Git. Antes de editar um, trave: `git lfs lock <arquivo>`. Código e JSON seguem o fluxo normal de branches.
