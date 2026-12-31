# Estudo: a Terra explodindo

Como deixar a explosão do planeta mais impactante e fazer o público reconhecer a Terra. Vale para o Fim do Mundo (Dedos), o Tengai Shinsei (Boris) e a Galáxia Apagada (Raff). O som novo, o sol e as propostas 1 e 2 (no Fim do Mundo) já foram feitos, em 31/12/2026, sem teste no jogo; da 3 em diante, e os outros especiais, ainda é proposta. A tabela abaixo mostra como era antes.

## O problema principal: ela explode rápido demais

O tamanho de uma coisa na tela é lido pela velocidade dela. Um prédio cai devagar, uma caixa de sapato cai num piscar.

A conta: a Terra tem 6.371 km de raio, e para escapar da gravidade dela um pedaço precisa de 11,2 km/s. A essa velocidade ele leva **mais de 9 minutos** para andar um raio do planeta. Como estava no jogo:

| O que | Antes | O que o olho entende |
|---|---|---|
| A explosão chega ao outro lado do planeta | 0,3 s (`hora`, em `espaco.hlsl`) | Estoura tudo junto, como uma bola de vidro |
| A bola de fogo cresce | quase todo o tamanho em 1 s (`raioF`, em `Cena::passoTerra`) | Uma granada |
| O brilho mais forte | acaba em cerca de 1 s | Fogo de gasolina |

Não dá para esperar 9 minutos, mas dá para sugerir: começo violento e curto, depois movimento lento e pesado.

## O que as referências ensinam

1. **O silêncio antes.** Em *Ataque dos Clones*, Ben Burtt pôs um instante de silêncio total antes das cargas sísmicas, e o estouro parece maior por causa dele. Ele também evitou o som de bola de fogo terrestre, porque no espaço não há ar. O jogo já tinha o silêncio; o som novo segue essa ideia. ([SlashFilm](https://slashfilm.com/1579295/star-wars-attack-of-the-clones-jango-fett-seismic-charge-sound))
2. **Pedaços de tamanhos muito diferentes.** Em *Loki*, a Digital Domain quebrou o planeta Lamentis em milhares de rochas: seções enormes arremessadas, muitas outras moídas pela gravidade, e um anel de destroços que fica em órbita. Tudo partiu da física e só depois foi exagerado. ([CGW](https://www.cgw.com/Press-Center/In-Focus/2021/How-Digital-Domain-Destroyed-a-Planet.aspx))
3. **O planeta escorre.** Nas simulações da NASA e da Universidade de Durham do choque que formou a Lua, o material sai em jorros compridos e vai para a órbita, e tudo acontece em horas. Planeta batido nessa escala se comporta mais como líquido do que como vidro. ([NASA](https://www.nasa.gov/centers-and-facilities/ames/collision-may-have-formed-the-moon-in-mere-hours-simulations-reveal/))
4. **A crosta rompe, e só então explode.** É a ordem elogiada no fim de Krypton, em *Superman* (1978), segundo na [lista de planetas destruídos do WatchMojo](https://www.watchmojo.com/suggest/Top+10+Planet+Destruction+Scenes+in+Film). O primeiro é Alderaan, de *Star Wars*.

Para assistir: Alderaan (*Star Wars*, 1977), Krypton (*Superman*, 1978, e *O Homem de Aço*, 2013), a abertura de *Melancolia* (2011) e a [Terra explodindo feita no Houdini](https://www.sidefx.com/gallery/earth-explosion-simulation-houdini/). Eu li as páginas ligadas acima, não assisti aos vídeos.

## Propostas, da que mais rende para a que menos rende

### 1. Três tempos em vez de um estouro só
- **0 a 0,9 s, o golpe:** a luz branca nasce no ponto do raio e apaga as estrelas (a exposição fecha). A Terra ainda está inteira, em silhueta contra a própria luz.
- **0,9 a 2,5 s, a crosta se solta:** a destruição dá a volta no planeta à vista do público. O som novo tem o segundo tranco, o maior, exatamente em 0,95 s.
- **2,5 s em diante, a deriva:** placas do tamanho de continentes se afastam devagar, girando pouco, com o núcleo aceso no meio.

Onde: `passoTerra` (`raioF`, `fogo`), `E.hora` e `E.anda` em `espaco.hlsl`. A câmera lenta que esse trecho tinha saiu, para a imagem correr junto com o som.

### 2. Dar para reconhecer a Terra até o fim
- Dois ou três pedaços grandes com o desenho dos continentes ainda legível (África e sul da Europa), virados para a câmera. A América do Sul ficou de fora: nesta tomada ela está na beira do planeta, e é por ela que o raio entra.
- Luzes das cidades apagando em ondas no lado da noite, meio segundo antes do estouro.
- Oceano virando vapor branco na frente da rachadura. Azul e branco são as cores que dizem "Terra"; hoje o laranja toma tudo cedo demais.
- A atmosfera arrancada como uma casca azul fina, antes do fogo.

### 3. Régua de tamanho
- A Lua ao fundo, pequena, que a luz alcança depois. É o objeto que todos sabem que é enorme.
- Poeira e cascalho muito finos junto dos pedaços grandes. Só pedaço médio lê como maquete.
- Câmera quase parada no golpe. Tremor forte e na hora diz "perto e pequeno"; o tremor deve chegar com a onda, no segundo tranco.

### 4. Fogo menos gasolina, mais planeta
- Menos rolos de fogo laranja, que são coisa de ar. Mais jorros de rocha derretida em arco e poeira escura iluminada por dentro.
- Do branco para o amarelo, para o vermelho e para o escuro ao longo de 4 a 5 s, e não em 1 s.

### 5. O depois
Quando o Dedos aparece pairando: núcleo exposto pulsando, anel de destroços se formando em volta e alguns pedaços caindo de volta no meio.

## Por especial

| Especial | O que muda |
|---|---|
| Fim do Mundo (Dedos) | Todas as propostas. É o único em que a Terra acaba |
| Tengai Shinsei (Boris) | A onda de choque correndo pela superfície e empurrando as nuvens, e a crosta levantando em volta da batida como uma coroa lenta. A Terra não explode, então nada de casca azul arrancada |
| Galáxia Apagada (Raff) | A lua: placas grandes e lentas antes da sucção, poeira cinza e nada de fogo. O sol: um clarão que apaga a tela, e depois o escuro |

## Ordem sugerida

Fazer primeiro a 1 e a 2, só no Fim do Mundo. São as que respondem ao "tem que dar para ver que é a Terra", e mexem em poucos lugares (`Cena.cpp`, `espaco.hlsl`, `terra.hlsl`, `explosao_terra.hlsl`). Aprovadas, levar o ritmo para os outros dois.
