#pragma once
// Regras da luta, traduzidas do jogo do navegador (src/lutador.js, golpes.js, ia.js, entrada.js e main.js).
// Aqui não entra nada do Unreal: metros, segundos, Y para cima, passos fixos de 1/60 s. Assim dá para
// rodar este código sozinho ao lado do original e comparar os dois número a número (Ferramentas/comparar).
#include "Remates.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace dk
{
#ifdef DK_COMPARAR // contas feitas só com + * / e raiz, iguais bit a bit às do comparar.mjs: aí sobra só a lógica para comparar
inline double expo(double x) { const double y = x / 1024; double r = 1; for (int i = 10; i > 0; i--) r = 1 + r * y / i; for (int i = 0; i < 10; i++) r *= r; return r; }
inline double hipo(double x, double y) { return std::sqrt(x * x + y * y); }
inline double arco(double x) { double t = std::sqrt((1 - x) / (1 + x + 1e-300)); for (int i = 0; i < 4; i++) t = t / (1 + std::sqrt(1 + t * t)); double r = 0; for (int k = 15; k >= 0; k--) r = 1.0 / (2 * k + 1) - r * t * t; return r * t * 32; }
#else
inline double expo(double x) { return std::exp(x); }
inline double hipo(double x, double y) { return std::hypot(x, y); }
inline double arco(double x) { return std::acos(x); }
#endif

struct V
{
	double x = 0, y = 0, z = 0;
	V() = default;
	V(double X, double Y, double Z) : x(X), y(Y), z(Z) {}
	V& set(double X, double Y, double Z) { x = X; y = Y; z = Z; return *this; }
	V operator+(const V& o) const { return { x + o.x, y + o.y, z + o.z }; }
	V operator-(const V& o) const { return { x - o.x, y - o.y, z - o.z }; }
	V operator-() const { return { -x, -y, -z }; }
	V operator*(double k) const { return { x * k, y * k, z * k }; }
	V& operator+=(const V& o) { x += o.x; y += o.y; z += o.z; return *this; }
	V& operator-=(const V& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
	V& operator*=(double k) { x *= k; y *= k; z *= k; return *this; }
	V& soma(const V& o, double k) { x += o.x * k; y += o.y * k; z += o.z * k; return *this; }
	V& rumo(const V& o, double k) { x += (o.x - x) * k; y += (o.y - y) * k; z += (o.z - z) * k; return *this; }
	double ponto(const V& o) const { return x * o.x + y * o.y + z * o.z; }
	V cruz(const V& o) const { return { y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x }; }
	double tam2() const { return x * x + y * y + z * z; }
	double tam() const { return std::sqrt(tam2()); }
	V& normaliza() { const double l = tam(); return *this *= 1 / (l ? l : 1); }
	double angulo(const V& o) const;
};

/* ---------- números, lidos de Content/Dados ---------- */
#define DK_REGRAS(R) \
	R(vida) R(ki) R(kiInicial) R(kiCarga) R(barra) R(kiNatural) R(andar) R(passeio) R(voarVertical) R(dash) R(dashKi) \
	R(rajadaDano) R(rajadaKi) R(rajadaVel) R(raioKi) R(raioCarga) R(raioDur) R(raioDano) R(raioVel) \
	R(desvioKi) R(desvioJanela) R(superJanela) R(perseguirKi) R(perseguirPasso) R(habMax) R(habInicial) R(habTempo) R(habCusto) R(sumirHab) R(sumirKi) R(comboNovo) R(vingaCusto) \
	R(passoDur) R(dragaoKi) R(dragaoDur) R(dragaoVel) R(percepKi) R(percepGolpe) R(defesaPassa) R(lavaDano) R(bolaKi) R(bolaVel) R(bolaDano) R(ondaRaio) R(ondaDano) \
	R(metralhaKi) R(metralhaDano) R(metralhaRitmo) R(metralhaDur) R(laserDur) R(laserDescanso) R(laserDano) R(laserKi) R(laserMin) R(laserGiro) R(laserAndar) \
	R(chidoriVel) R(chidoriAlcance) R(chidoriDano) R(chidoriGira) R(trovaoPrep) R(trovaoVel) R(trovaoAlcance) R(trovaoDano) R(trovaoLargura) R(agarraVel) R(agarraDur) R(agarraSoco) R(agarraDano) R(agarraFuga) \
	R(soproAlcance) R(soproAngulo) R(soproDano) R(geloDur) R(geloDescanso) R(custoKiCombo) R(raioArena) R(teto) \
	R(transPrep) R(transRaio) R(transCusto) R(transDura) R(transVel) R(transDano) R(transCaca) R(transSome) R(transKi) R(transHab) R(transHabDescanso) R(transPoder) R(transPoderKi) R(transPoderDescanso) R(transEspecial) R(transChoque) R(habPorDano) R(correnteGolpes) R(correnteDano) \
	R(transOlhoD) R(transOlhoE) R(transDois) R(puxaPrep) R(puxaAlcance) R(puxaVel) R(puxaDur) R(puxaDano) R(ultDano) R(escolhaVida) R(cacoDano) R(cacoMax) R(comboLivre) R(comboCai) R(comboMin) R(pedraDano) R(pedraPreso) R(pedraVara) R(puxaTonto) \
	R(negrasPrep) R(negrasAlcance) R(negrasGolpe) R(negrasDur) \
	R(esferaDur) R(esferaVel) R(esferaAndar) R(couracaDano) R(couracaVolta) R(furiaVida) R(furiaDano) R(furiaKi) R(arrastaErgue) R(arrastaVel) R(arrastaDur) R(arrastaSoco) R(arrastaDano) \
	R(soberPunho) R(soberEspaco) R(soberOrbita) R(soberAbre) R(soberCarga) R(soberOlhar) R(soberPleno) R(soberTroca) R(soberDesce) R(soberCai) R(soberRaio) R(soberPrep) R(soberFeixeDur) R(soberFeixeLarg) R(soberFeixeGiro) R(soberFeixeAcerto) \
	R(soberLaserKi) R(soberLaserDano) R(soberLaserLarg) R(soberPalmaPrep) R(soberPalmaAlcance) R(soberPalmaAngulo) R(soberPalmaVel) R(soberVoltaKi) R(soberVoltaPlaneta) R(soberVoltaDano) R(soberVoltaLanca) R(soberVoltaDescanso) R(soberCouraca) \
	R(lendaCai) R(lendaVaza) R(lendaGrito) R(lendaPilar) R(lendaRosto) R(lendaInunda) R(lendaLado) R(lendaColuna) R(lendaTroca) R(lendaEstouro) R(lendaPrep) R(lendaCouraca) R(lendaFeixeDur) R(lendaFeixeLarg) R(lendaFeixeGiro) R(lendaFeixeAcerto) R(lendaMarteloSoco) \
	R(gravidade) R(salto) R(saltoAr) R(saltoForte) R(chaoDash) R(quedaVel) R(quedaMin) R(quedaKi) R(quedaDano) R(quedaRaio) R(abateDur) R(abateFolga) R(escapaKi) R(escapaFolga) R(escapaAperta) \
	R(rodaKi) R(rodaGasta) R(rodaDur) R(rodaDano) R(rodaRaio) R(rodaPuxa) R(mareKi) R(mareVel) R(mareAlcance) R(mareDano) R(mareAltura) R(tigreVel) R(tigreDur) R(tigreDano) R(solPulsa) R(solOlhos) R(solErgue) R(solAcende) R(solPrep) \
	R(enxameCada) R(laminaVel) R(lancaKi) R(lancaVel) R(lancaDano) R(blocoVel) R(algemaVel) R(algemaDano) R(ferroErgue) R(ferroJunta) R(ferroFecha) R(ferroOlhos) R(ferroAbre) R(ferroPrep)
struct Regras
{
#define R(n) double n = 0;
	DK_REGRAS(R)
#undef R
};

struct Golpe
{
	std::string id;               // também é o nome da animação
	uint64_t obj = 0;             // cada golpe "solto" (carregado, perseguição) ganha um número novo: o rival reage uma vez a cada um
	double bate = 0, dur = 0, dano = 0;
	double bateAnim = 0, durAnim = 0; // os tempos do movimento gravado: os golpes que arremessam demoram mais na luta, e a tela estica o movimento
	double lanca = 0;             // arremessa
	int altura = 0;               // 1 joga para cima, -1 para baixo
	double gira = 0, alcance = 0, carga = 0, risco = 0, fio = 50;
	std::string efeito;
	bool esp = false, inteiro = false, sobe = false;
	int vezes = 1;                // quantos toques o golpe dá; o dano se divide entre eles e só o último arremessa
	double passo = 0;             // de um toque ao outro, em parte da volta do golpe (0,3 = 30% do que vai da batida ao fim)
	bool some = false;            // no meio do combo: some e bate pelas costas do rival
	bool agarra = false;          // não bate: pega o rival, passando pela defesa, e o joga contra a estrutura mais perto (Lutador::atualizarArremesso)
	std::string zona = "corpo", membro; // onde pega no rival e com que parte do corpo
	int lado = 1;
	bool varre = false;
	bool quadro = false;          // de grande força (investida, golpe carregado até o fim): se acertar, pede Fx::Quadro
};

/** um lugar da árvore de combos */
struct No { const Golpe* golpe = nullptr; std::string nome; std::map<char, No> f; };
struct Combo { std::string nome, cmd; std::vector<std::string> golpes; };
struct Estilo
{
	std::vector<Combo> combos, ar;
	No chao, voo;
	std::map<char, std::vector<const Golpe*>> solto;
	std::map<char, const Golpe*> fecha, fim;
	std::map<char, std::string> nomes;
	std::map<int, const Golpe*> forte, forteC;
};

/** a caçada: a sequência que cada um faz atrás do rival que acabou de arremessar, no ar e do jeito dele. Uma etapa sai a cada botão; os passos dela vêm sozinhos.
	As direções são do ponto de vista do voo do rival: x para onde ele vai, y para o lado de quem filma, z para cima */
struct Passo
{
	const Golpe* golpe = nullptr;
	double tempo = 0.3, fica = 0.12; // tempo: quanto leva para chegar nele; fica: quanto espera depois de bater, antes do próximo passo
	V onde, manda, arco;             // onde: de que lado do rival ele chega, já em metros; manda: para onde o rival vai; arco: quanto o caminho se curva
	double forca = 30, dano = 12;    // forca: a que velocidade o rival sai
	bool segura = false;             // não arremessa: os dois seguem juntos, à velocidade forca
	double gira = 0;                 // graus que a direção da sequência vira antes deste passo: sem isso ela iria e voltaria sempre na mesma linha
	double cruza = 0;                // depois de bater atravessa o rival e para tantos metros adiante
	double trava = 0.07;             // quanto a imagem segura no impacto
	bool quadro = false;
	std::string jeito;               // como ele vai: sonico, vento, folha (some e aparece), raio, bruto, fogo; cortes: todos os cortes se abrem de uma vez
	std::string gesto;               // só o Roveda: ele não vai atrás, fica onde está e o ferro traz e leva o rival (Lutador::darGesto). prende: o rival volta e duas barras se dobram nele; barra: mais uma; parede, chao: jogado contra; prensa: duas paredes se fecham; aperta: a mão fecha; repele, martela: soltam. onde é, então, o lugar do rival visto por ele, em metros
};
struct Cacada { std::string nome; std::vector<std::vector<Passo>> etapas; double soma = 1; }; // soma: o dano da sequência inteira, já com o desconto de combo longo (Lutador::abate)
struct Cacadas { Cacada soco, chute, some; }; // some: a investida pelas costas, um passo só

/** a personalidade de quem o computador controla: multiplica a chance de cada escolha; 1 é o comum. longe: a distância que gosta de manter */
struct Jeito { double ataca = 1, atira = 1, foge = 1, habil = 1, some = 1, defende = 1, desvia = 1, longe = 1; };
struct Ficha // um personagem
{
	std::string id, nome, raio, golpes, cor, corRaio, corUI, especial, cena, postura, repouso, especialAlto; // especialAlto: o nome do Ultimate enquanto o rival ainda tem muita vida; só o Dedos tem
	uint64_t obj = 0;
	double altura = 1.8, forca = 1, velocidade = 1, energia = 1;
	double forma = 1;                 // o lugar de forca enquanto está transformado: iguala o dano de soco e chute de todos, já contando o ritmo e o tamanho dos combos de cada um
	double vida = 1500;               // sem ela em personagens.json, vale a das regras
	double ritmo = 1;                 // velocidade dos golpes: 1,1 é 10% mais rápido, na batida e na volta
	double avanco = 13;               // de quantos metros o primeiro golpe ainda corre até o rival
	double emenda = 1;                // no combo, quanto da volta do golpe ele espera para emendar o próximo: 1 espera o corpo voltar inteiro, 0,5 sai na metade
	double errou = 0;                 // segundos a mais, exposto, quando o golpe não pega
	bool usaKi = false;               // só quem vem de anime, ou quem o criador quiser: os outros enchem a mesma barra concentrando
	bool chakra = false;              // a energia dele se chama Chakra, como em Naruto: o Marcão e o Boris
	bool olhos = false, heroi = false, investida = false, metralha = false, duasMaos = false, fogo = false, espada = false, capa = false, chidori = false;
	bool esfera = false;              // ki segurado: uma esfera de energia que cresce na palma da mão, enquanto ele continua andando
	bool peito = false;               // o raio sai do peito, com os braços abertos
	bool chamas = false;              // luta com a espada em brasa, sempre na mão: o ki sai da lâmina como arcos de fogo, a habilidade é uma arrancada em chamas e, com pouca vida, o coração dele incendeia
	bool metal = false;               // manda no ferro: os tiros são lascas, o resto sai do chão aos pedaços e se monta no ar, e a transformação é o capacete se fechando na cabeça dele (Roveda.cpp, DKMetal.cpp)
	bool explode = false;             // carrega o ki de uma vez: encolhe, abre o corpo e a força estoura em volta
	bool arrasta = false;             // o agarrão mergulha e esfrega o rival no chão
	bool pesado = false;              // cai com estrondo de qualquer altura
	bool voa = true;                  // quem não voa pula: chuta o ar e as paredes, salta em cima do rival, cai com força e derruba quem está voando
	int pulos = 1, passos = 1;        // sem voo: quantos pulos e quantos passos rápidos ainda dá no ar antes de pisar, ou acertar, de novo
	double salto = 1, queda = 1;      // sem voo: a força do pulo e a da queda com força
	int couraca = 0;                  // quantos golpes leves ele aguenta sem parar o que está fazendo
	double resistencia = 0;
	std::string sopro, agarrao, trovao;
	std::string transforma;           // nome da transformação, que gasta transCusto losangos e fica até o fim do round; vazio = não tem
	bool soberano = false;            // a transformação troca o corpo, amplia o raio e o laser e põe a Palma Sônica e a Fúria de Aço no lugar do resto: a do Dedos
	bool lendario = false;            // a transformação troca o corpo e o estilo de luta (o "lendario" de golpes.json), solta três bolas de ki por vez, amplia o raio do peito e põe o Martelo no lugar do agarrão: a do Raff
	bool portoes = false;             // Oito Portões Internos (Rock Lee): 1ª transformação = 6º Portão, 2ª = 8º Portão
	std::string estilo;               // a linha embaixo do nome, na tela de escolha
	std::string corTema;              // a cor da energia em volta do rosto dele no placar; sem ela, corUI
	std::string corMenu;              // corUI ou, sem ela, corRaio: o tom da tela de escolha
	std::string modelo;               // de quem são o corpo e as animações: só o chefão difere de id
	Jeito jeito;                      // como luta quando é o computador
	std::string sombra, frase;        // só o chefão: a cor da brasa e o que diz na entrada
};
/** o chefão é a sombra de quem está subindo a torre: mesmos golpes, maior, com brilho de brasa */
Ficha chefao(const Ficha& p);
/** o vilão no topo da torre é sempre o Raff, maior e mais forte; só quando é ele quem sobe o topo fica com a sombra dele */
Ficha vilaoDaTorre(const struct Dados& D, const std::string& eu);

struct Nivel { std::string id, nome; bool parado = false, mole = false; double reacao = 0, defende = 0, desvia = 0, combo = 0, ritmo = 1, choque = 0, forca = 1; };
class Rocha; struct FormaPedra; struct CacoPedra;
/** forma: a de fábrica; rocha: o volume, que só existe depois do primeiro golpe */
struct Pedra { double x = 0, z = 0, r = 0, h = 0; bool viva = true; const FormaPedra* forma = nullptr; std::shared_ptr<Rocha> rocha; };

/** o tronco de uma árvore da praça: x, z = o pé; r e h = o raio e até que altura ele segura quem luta. e, giro e tom só servem ao desenho (ADKArvores): a escala, o giro em radianos e a cor da copa */
struct Tronco { double x = 0, z = 0, r = 0.4, h = 9, e = 0.65, giro = 0, tom = 0.5; };

/** um prédio da praça que pode desabar, visto de cima. Lugares em metros */
struct Predio
{
	static constexpr double BEIRA = 2.5; // quanto o entulho passa da parede
	double x = 0, z = 0, alto = 10, raio = 1; std::vector<V> p; // o meio, a altura, até onde vai e o contorno
	double fora(double px, double pz) const; // metros até a parede; negativo: dentro
	double aguenta() const; double dura() const; // quanto dano na base e quantos segundos leva para cair
	double monte(double px, double pz, double sorte) const; // a altura do entulho que sobra; sorte: PredioVivo::sorte, cada desabamento faz o seu
};

/** um dos oito prédios que quebram de verdade, peça por peça (Content/Dados/predios.bin). Metros contados do pé do prédio */
struct Estrutura
{
	enum Tipo : uint8_t { fachada, laje, pilar, parede, movel, telhado }; static constexpr uint16_t NADA = 0xFFFF; static constexpr double LAJE = 0.28, LIMITE = 9, PALMO = 0.25; // LIMITE: até quantos metros em balanço uma peça aguenta, o mesmo de predios.mjs
	struct Peca { uint8_t tipo = 0, nivel = 0, preso = 0; bool vazia = false, cega = false; uint16_t bloco = 0, quantas = 0; uint32_t de = 0; float x = 0, y = 0, z = 0, mx = 0, my = 0, mz = 0, giro = 0, co = 1, se = 0; }; // preso: 1 nasce do chão, 2 só cai com o prédio; cega: encosta no vizinho; bloco: o pedaço grande de que faz parte; mx, my, mz: metade da caixa dela, já girada
	struct Fio { uint16_t para = 0; float custo = 0; }; // a peça segura `para`
	struct Andar { int plano = 0; std::vector<uint16_t> peca; }; struct Chao { double x0 = 0, z0 = 0; int nx = 0, nz = 0; std::vector<uint16_t> semente; };
	int predio = 0, fs = 0, fh = 0; double volta = 1, fundo = 0.6, sinal = 1; std::vector<double> niveis, soma; std::vector<V> contorno; std::vector<Peca> pecas; std::vector<Fio> fios; std::vector<Andar> andares; Chao chao[2]; std::vector<uint16_t> mapa; std::vector<std::vector<uint16_t>> porNivel; // niveis: o piso de cada laje; fundo: a grossura da fachada
	struct Perto { double f = 0, s = 0; V n; }; Perto perto(double x, double z) const; // f: metros até a parede, negativo dentro; s: em que ponto da volta; n: para onde ela olha
	uint16_t naFachada(double s, double y) const; uint16_t naLaje(size_t andar, double x, double z) const; size_t nivelDe(double y) const; // nível 0 é o térreo; n, em cima da laje n - 1
};

struct Dados
{
	Regras R;
	std::map<std::string, Golpe> golpes;
	std::map<std::string, Estilo> estilos; std::map<std::string, Cacadas> cacadas; // cacadas: por estilo, mais a do soberano
	std::vector<Ficha> fichas;
	std::vector<Nivel> niveis;
	std::vector<Pedra> pedras; std::vector<FormaPedra> formas;
	/** a Praça Sete: as mesmas regras na praça, nas avenidas e nos quarteirões fechados, com o Pirulito (a pedra 0) no lugar das pedras. Sem o arquivo, só existe a ilha */
	/** os prédios da praça vistos de cima: quantos metros cada ponto do chão está para fora deles; negativo, dentro. Vem da planta oficial (Ferramentas/arena/praca_planta.json) */
	struct Muro { double x0 = 0, z0 = 0, passo = 1; int n = 0; std::vector<float> d; double em(double x, double z) const; V sai(double x, double z) const; double ate(const V& de, const V& dir, double max, double folga) const; };
	Muro muro; std::vector<Predio> predios; std::vector<Estrutura> estruturas; std::vector<int> qualEstrutura; bool lerEstruturas(const uint8_t* bytes, size_t quantos); // depois de lerPraca
	std::vector<Tronco> troncos; // todas as árvores da praça. Quem quiser mais, acrescenta aqui antes de a luta nascer: as contas (Troncos.cpp) e o desenho não supõem tamanho de arena
	/** o entorno: os quarteirões além dos predios, com telhado, e o tamanho da luta na praça (Content/Dados/entorno.bin, Entorno.cpp). Sem o arquivo, vale a praça pequena, com a parede sem fim */
	struct Entorno
	{
		static constexpr double CAIXA = 12, LONGE = 4; struct Solido : Predio { int dono = 0; double x0 = 0, x1 = 0, z0 = 0, z1 = 0; }; struct Quarteirao { double x = 0, z = 0, raio = 0, alto = 0; }; // dono: o prédio da praça ou, dali em diante, predios.size() + o quarteirão
		double raio = 0, teto = 0, baixo = 4.5, origem = 0; int lado = 0; std::vector<Quarteirao> quarteiroes; std::vector<Solido> solidos; std::vector<std::vector<int>> caixas; const std::vector<int>& perto(double x, double z) const; // baixo: até esta altura vale a grade do muro
	};
	Entorno entorno; bool lerEntorno(const uint8_t* bytes, size_t quantos); // depois de lerEstruturas
	Regras RPraca; std::vector<Pedra> pedrasPraca; std::vector<FormaPedra> formasPraca; bool temPraca = false;
	bool lerPraca(const std::string& texto); // depois de ler()
	bool naPraca(const std::string& arena) const { return temPraca && arena == "praca"; }
	Dados(); ~Dados();
	/** a forma de cada pedra; sem ela, a pedra quebra inteira, como antes */
	bool lerFormas(const std::string& texto);
	Golpe investida;
	/** textos JSON; devolve o erro, ou vazio */
	std::string ler(const std::string& regras, const std::string& golpesJson, const std::string& personagens);
	const Ficha* ficha(const std::string& id) const { for (const Ficha& f : fichas) if (f.id == id) return &f; return nullptr; }
	const Nivel* nivel(const std::string& id) const { for (const Nivel& n : niveis) if (n.id == id) return &n; return nullptr; }
};
uint64_t novoObj();

/* ---------- comandos ---------- */
struct Comandos
{
	double x = 0, z = 0, zs = 0, forca = 0;
	bool temZs = false; // direção no instante do aperto, mesmo que já tenha soltado
	bool subir = false, descer = false, carregar = false, andar = false; // andar: no passo, sem correr
	bool soco = false, chute = false, ki = false, defesa = false, dash = false, raio = false, esp2 = false, percep = false, vinga = false, dragao = false, sumir = false, ult = false;
	bool socoP = false, chuteP = false, kiP = false, defesaP = false, dashP = false, raioP = false, esp2P = false, percepP = false, vingaP = false, dragaoP = false, sumirP = false, ultP = false, burstP = false, revezaP = false, subirP = false; // revezaP: na luta de duplas, chama o parceiro
	double dirAtaque() const { return temZs ? zs : z; }
	/** soma os apertos que as regras ainda não leram: com mais de 60 quadros por segundo há quadro sem passo */
	void juntaApertos(const Comandos& v) { socoP |= v.socoP; chuteP |= v.chuteP; kiP |= v.kiP; defesaP |= v.defesaP; dashP |= v.dashP; raioP |= v.raioP; esp2P |= v.esp2P; percepP |= v.percepP; vingaP |= v.vingaP; dragaoP |= v.dragaoP; sumirP |= v.sumirP; ultP |= v.ultP; burstP |= v.burstP; revezaP |= v.revezaP; subirP |= v.subirP; }
	void soltaApertos() { socoP = chuteP = kiP = defesaP = dashP = raioP = esp2P = percepP = vingaP = dragaoP = sumirP = ultP = burstP = revezaP = subirP = false; }
};

struct Controle { bool ligado = false; bool b[16] = {}; double eixo[4] = {}; };
/** teclado e controle viram o mesmo pacote de comandos */
class Entrada
{
public:
	std::map<std::string, std::string> teclas; // tecla -> ação
	bool classico = false, usandoControle = false;
	Controle pad;
	double camX = 0, camY = 0;
	Entrada();
	enum class Mapa { inteiro, j1, j2, nenhum }; // j1 e j2: os dois no mesmo teclado
	void usarMapa(Mapa qual);
	void tecla(const std::string& qual, bool desce);
	Comandos ler();
	void vigiar(); // a cada quadro da tela, mesmo com a luta parada no impacto: guarda o botão do controle apertado nesse instante
	void limpar() { pend.clear(); k.clear(); comRT = false; }
	void prender() { for (int i = 0; i < 16; i++) presos[i] = pad.b[i]; }
private:
	std::map<std::string, std::string> k;
	std::map<std::string, bool> pend, antes, cru, desvio;
	bool presos[16] = {}, vistos[16] = {}, comRT = false; // comRT: o botão guardado foi apertado com o carregar segurado
	double zSoco = 0;
	int n = 0, qSoco = -99, qDash = -50, qMod = -99;
};

/* ---------- o que a luta pede para a tela e o som ---------- */
enum class Fx { Raiao /* raio de tempestade de `onde` a `ate`; tamanho = largura, outro = segundos */, Impacto, Onda, Explosao, Po, Pedra, Sumico, Corte, Faiscas, Relampago, Quebrar, Marca, Clarao, Congela, GeloQuebra, Romper, OlhosGolpe, FogoGolpe, Emana,
	/* destruição do cenário, só nas cenas; tamanhos em metros, `tamanho` e `outro` são os dois últimos números de Saida::efeito */
	Lava,        // fonte de lava: só rocha derretida, sem terra; tamanho = altura, outro = raio da boca
	Geiser,      // coluna que jorra do chão; tamanho = altura, outro = raio da boca
	Detritos,    // blocos grandes arrancados do chão; tamanho = lado médio do bloco, outro = quantos; `ate` = para onde voam (igual a `onde`: para todo lado)
	Brasas,      // brasas e cinza subindo devagar; tamanho = raio da área, outro = quantas
	Fumaceira,   // coluna de fumaça que fica no ar; tamanho = raio, outro = segundos
	PoRasteiro,  // anel de poeira que corre pelo chão; tamanho = raio final, outro = segundos
	/* quem não usa ki mexe com o ar */
	Suga,        // o ar em volta é puxado para dentro; tamanho = de que distância
	Quadro,      // a tela vira tinta preta e branca por um instante, saindo de `onde`: só para os momentos de grande força; tamanho = 1 nos que decidem a luta, 0 nos golpes
	Barreira,    // quebra da barreira do som: disco de vapor atravessado no caminho; `ate` = um ponto adiante, tamanho = raio
	Vidros,      // o estrondo de quem passa voando estoura as janelas; `onde` = na parede, `ate` = um ponto para fora dela, tamanho = até onde
	Desaba,      // um prédio perdeu a base; `onde` = o pé dele, `ate` = para que lado tomba, tamanho = qual deles, outro = altura
	Fachada,     // um prédio da Praça Sete levou pancada: abre um rombo e chovem pedaços; `onde` = na parede, `ate` = um ponto para fora dela, tamanho = raio do rombo, outro = quanto ficou em brasa, de 0 a 1
	ExplodeCarro, // o tanque de um carro estoura; tamanho = 1 num carro, 1,6 no ônibus
	Voz          // uma frente da onda sonora de um grito; `onde` = a boca, `ate` = para onde ele grita, tamanho = raio final, outro = segundos
};
struct Saida
{
	virtual ~Saida() = default;
	virtual void tocar(const char*) {}
	/** o som de um estrago, com lugar e força de 0 a 1: entulho, bloco, laje, parede, vidraca, lata, batida, estouro ou desmorona. Pode ser pedido à vontade: quem segura a quantidade é DKSom */
	virtual void quebra(const char* /*que*/, double /*forca*/, const V& /*onde*/) {}
	virtual void fala(int /*quem*/, const char* /*evento*/) {}
	virtual void narrador(const std::string&) {}
	virtual double duracaoNarrador(const std::string&) { return 1.5; }
	virtual void aviso(int /*quem*/, const std::string&) {}
	virtual void letreiro(const std::string&, double /*segundos*/) {}
	virtual void efeito(Fx, const V& /*onde*/, const V& /*ate*/, const std::string& /*cor*/, double /*tamanho*/, double /*outro*/) {}
	/* só as cenas usam */
	virtual double duracaoFala(int /*quem*/, const char* /*evento*/) { return 1.5; }
	virtual double restaFala(int /*quem*/) { return 0; }
	/* a conversa de entrada: o evento já vem com o nome do rival e só vale essa gravação */
	virtual double duracaoExata(int /*quem*/, const char* /*evento*/) { return 0; }
	virtual void falaExata(int /*quem*/, const char* /*evento*/) {}
	virtual void calar() {}
	virtual void calarUm(int /*quem*/) {} // só este para de falar, sem estalo
	virtual void abafar(double /*segundos*/) {}
	virtual void brilho(const V& /*onde*/, const V& /*vel*/, const std::string& /*cor*/, double /*tam*/, double /*vida*/) {}
	virtual void poeira(const V& /*onde*/, const V& /*vel*/, const char* /*cor*/, double /*tam*/, double /*vida*/, double /*cresce*/, double /*alfa*/) {}
	virtual void relampago(const V& /*de*/, const V& /*ate*/, const std::string& /*cor*/, double /*larg*/, double /*dura*/, double /*torto*/) {}
	virtual void corte(const V& /*onde*/, const std::string& /*cor*/, double /*angulo*/, double /*tam*/, double /*dura*/) {}
	virtual void marcar(const V& /*onde*/, double /*raio*/, const char* /*cor*/) {}
	virtual void lascas(const V& /*onde*/, int /*n*/, double /*espalha*/, double /*forca*/) {}
	virtual void lascasSomem(double /*vida que resta*/) {}
};
/** de onde saem os tiros: vem do esqueleto desenhado */
struct Corpo
{
	virtual ~Corpo() = default;
	virtual V mao(bool direita) = 0;
	virtual V rosto(int lado) = 0;
	virtual V ponta() = 0;
	virtual V cabo() { return ponta(); } // o cabo da espada
	virtual V frente() { return V(); } // para onde o rosto aponta
	virtual bool espadaFora() { return false; } // já está na mão: o golpe só corta o ar, sem o som de sacar
	enum Junta { QUADRIL, PESCOCO, BRACO_D, COTOVELO_D, MAO_D, BRACO_E, COTOVELO_E, MAO_E, COXA_D, JOELHO_D, PE_D, COXA_E, JOELHO_E, PE_E, JUNTAS };
	virtual bool juntas(V* /*JUNTAS pontos*/) { return false; } // onde está cada junta na tela: o ferro do Roveda se dobra em volta do corpo de verdade
};

/* ---------- luta ---------- */
enum class Est { livre, ataque, segurando, especial, cine, percepcao, bola, trovao, metralha, agarrar, agarrando, preso, onda, defesa, ki, raio, laser, atingido, arremessado, caido, sopro, congelado, vitoria, espera, transformando, puxar, negras, chidori, palma, volta, roda, mare, tigre, enxame, lanca, algema }; // roda, mare e tigre: os poderes do Mario (Mario.cpp); enxame, lanca e algema: os do Roveda (Roveda.cpp)
const char* nome(Est);
enum class Tipo { leve, forte, raio, rajada, corte };
enum class Deu { nada, acertou, defendeu, desviou, refletiu }; // refletiu: a percepção jogou o poder para o lado

struct FeixeE { uint64_t obj = 0; bool fogo = false, choque = false, solo = false, negro = false, travou = false; /* negro: o jato das Chamas Negras, que só existe para a disputa; travou: já disputou */ V dir, orig; double comp = 0, tick = 0, dur = 0, t = 0, som = 0, cava = 0, larg = 1; int n = 0; bool refletiu = false, rochaR = false; V origR, dirR; double compR = 0; }; // origR, dirR e compR: o pedaço que a percepção jogou para o lado; rochaR: ele termina numa pedra // cava: quando tira mais um pouco das pedras; larg: quantas vezes mais grosso que o comum
struct SoproE { uint64_t obj = 0; bool pegou = false, som = false; V dir; double alcance = 15, angulo = 0, gelo = 0; };
struct TrovaoE { uint64_t obj = 0; int fase = 0; bool choque = false; /* o Chidori travado contra um raio ou outro Chidori */ V dir, de, ult; double anda = 0, t = 0; bool pegou = false, passou = false; };

struct PalmaE { uint64_t obj = 0; V orig, dir; double frente = 0; bool solta = false, pegou = false; int po = 0; }; // a onda da Palma Sônica: sai de orig para dir e frente é até onde ela já chegou, em metros. Depois de solta anda sozinha

/** o fogo do Mario que já saiu da mão dele e anda sozinho: a Maré de Brasa, o Tigre de Brasa e as colunas da Erupção (Mario.cpp). morre: apagando, negativo enquanto vive; alto: quanto o tigre está acima do chão; curva: para que lado ele abre antes de fechar no rival; ultima: é este que arremessa */
struct BrasaE
{
	static constexpr double AVISA = 0.42, SOME = 0.3; // a coluna: quanto o chão avisa antes de ela subir; e quanto qualquer um leva para se apagar
	enum Que { onda, tigre, coluna } que = onda; uint64_t obj = 0; V pos, antes, dir{ 0, 0, 1 }; double t = 0, dura = 1, larg = 1, forca = 0, alto = 0, curva = 0, tFx = 0, morre = -1; bool pegou = false, grande = false, ultima = true, solta = false, subiu = false;
};

/** o ferro do Roveda: as lâminas do enxame, a lança, o bloco, os espinhos e as algemas (Roveda.cpp). solta: já saiu do domínio da mão dele; de: o ponto do chão de onde os pedaços sobem; vaga: o lugar da lâmina no anel; alto: até onde o espinho sobe; cravada: bateu e ficou presa; morre: se desmanchando, negativo enquanto vive; ultima: é este que arremessa */
struct FerroE
{
	static constexpr double JUNTA = 0.34, AVISA = 0.4, SOME = 0.6; // quanto leva para se montar; quanto o chão avisa antes do espinho; e quanto os pedaços levam para cair e sumir
	enum Que { lamina, lanca, bloco, espinho, algema, barra, parede } que = lamina; /* barra: dura = a hora em que encosta no rival e se dobra, vaga = em que altura do corpo; parede: dura = a hora da batida, forca = quanto ainda fica de pé, alto = de quantos metros ela vem */ uint64_t obj = 0; V pos, antes, dir{ 0, 0, 1 }, de; double t = 0, dura = 1, larg = 1, forca = 0, alto = 0, vaga = 0, giro = 0, giroAntes = 0, tFx = 0, morre = -1; bool pegou = false, grande = false, ultima = false, solta = false, subiu = false, cravada = false;
};

class Partida;
class Lutador;
struct Pancada { double dano = 0; V dir; Tipo tipo = Tipo::leve; double lanca = 0; bool quebra = false; int altura = 0; bool golpe = false; Lutador* de = nullptr; bool temN = false; int n = 0; bool fim = false, conta = true, poder = false; }; // poder: ki, raio e habilidade tiram o mesmo de todos: nem ficha, nem fúria, nem transformação mudam

class Lutador
{
public:
	Lutador(const Ficha& c, Corpo* corpo, Partida& jogo, int lado);
	void reset(const V& p);
	void atualizar(double dt, const Comandos& it);
	Deu receber(Pancada h);
	void muda(Est e) { estado = e; t = 0; voo = V(); caca.ativo = false; }
	void pararRaio() { raio.reset(); laser.reset(); }
	bool correndoChidori() const { return estado == Est::chidori && golpeT && golpeT->fase == 1; }
	bool emChoque() const { return (raio && raio->choque) || (estado == Est::chidori && golpeT && golpeT->choque); }
	/** um jato de lava do mapa destruído pegou: pouco dano, sem interromper nada e sem nunca nocautear. Devolve se queimou */
	bool escaldar(double dano, const V& de);
	V meio() const { return { pos.x, pos.y + cfg.altura * 0.6, pos.z }; }
	V bocaKi();
	double chao() const { return estado == Est::cine ? 0 : piso; } // a altura do que está debaixo dos pés: a terra ou o alto de uma pedra
	bool noAr() const { return pos.y > chao() + 0.06; }
	bool derrotado() const { return vida <= 0; }
	bool temEspecial() const; bool semEscolha(double falta = 0) const;
	/** o som contínuo de juntar energia: ki, o campo no chão ou o ar suprimido */
	const char* somEnergia() const { return cfg.metal ? "metal_campo" : cfg.chamas ? "brasa_aura" : cfg.usaKi ? "ki" : noAr() ? "ar" : "campo"; }
	const Estilo& estilo() const;
	bool transformado() const { return tTrans > 0; }
	bool soberano() const { return transformado() && cfg.soberano; }
	bool lendario() const { return transformado() && cfg.lendario; }
	/** o Martelo Lendário, em segundos desde que pegou: ergue pelo rosto, bate o rival no chão de um lado e do outro, três vezes, ergue de novo na frente e estoura a energia na cara dele */
	static constexpr double MART_ERGUE = 0.36, MART_BATE = 0.74, MART_CADA = 0.46, MART_SOBE = 2.06, MART_FIM = 2.5;
	/** onde o rival está no Martelo: alto de 0 (no chão) a 1 (por cima da cabeça), lat de -1 (à esquerda) a 1 (à direita) */
	static void martelo(double q, double& alto, double& lat);
	/** a cena da transformação: até quando o tempo fica parado para todo mundo e quando ele volta a obedecer */
	double transHora() const;
	double transFim() const;
	/** a transformação do Soberano se passa em três lugares: na arena, em órbita, de frente para o sol, e de novo na arena, onde ele cai como um meteoro */
	static constexpr double ORBITA = 3000; // a que altura fica o espaço da cena, em metros
	bool naOrbita() const;
	/** a subida, de 0 (furando as nuvens) a 1 (parado em órbita): o céu escurece, a Terra se curva e o sol nasce atrás dela */
	double altura() const;
	/** quanto da força do sol já entrou nele, de 0 a 1 */
	double cargaSolar() const;
	/** de onde vem o sol da cena: bem na frente dele, logo acima do horizonte da Terra, que lá do alto fica 14,5 graus para baixo */
	V solDaCena() const { return V(rumoSol.x * 0.982, -0.19, rumoSol.z * 0.982); }
	/** trocou de lugar de uma vez, sem caminho entre um passo e o outro */
	void fimDoMapa(); // Entorno.cpp
	bool pulou() const { return (pos - posAntes).tam() >= (estado == Est::transformando && cfg.soberano ? 12.0 : 1.8); }
	/** quem este lutador obedece é uma pessoa (e não o computador) */
	bool gente() const;
	/** está no meio de um combo do rival, de onde dá para sair com o passo; podeEscapar: na hora, pagando ki */
	bool emCombo() const; bool podeEscapar() const;
	bool olhoLivre() const; bool cai() const;
	/** não voa: por ser assim ou porque quem não voa o derrubou há pouco. Só sai do chão pulando */
	bool semAsas() const { return !cfg.voa || abatido > 0; }
	double olho = 0; // para onde a câmera deste jogador aponta, em radianos: com ela livre, frente é a frente da câmera (FDKCamera)
	V frente() const { return olhoLivre() ? V(std::sin(olho), 0, std::cos(olho)) : dir; }
	/** na Volta ao Mundo ele some da arena: para as regras continua parado onde estava, sem poder ser tocado, e voo diz quão longe dali a imagem o mostra. noPlaneta: o trecho em que se vê a Terra, com o tempo parado para o rival */
	bool ausente() const { return estado == Est::volta && golpeT && golpeT->fase >= 1 && golpeT->fase <= 3; }
	bool noPlaneta() const { return estado == Est::volta && golpeT && golpeT->fase == 2; }
	int couraca() const;
	/** quanto do dano ainda entra neste combo: os primeiros golpes inteiros, depois cada vez menos, até comboMin */
	double abate() const;
	/** quanto o soco e o chute dele pesam agora: forca ou, transformado, forma */
	double braco() const { return transformado() ? cfg.forma : cfg.forca; }
	/** quanto ki o RT + Y custa agora */
	double custoPoder() const;
	bool podeTransformar() const;
	/** a habilidade sai: há estoque ou, transformado, o Puxão já descansou (não gasta nada) */
	bool temHabilidade() const;
	void sumirAtras(const char* txt = "Z COUNTER!");
	/** entrou no meio do combo do parceiro: aparece nas costas do rival e emenda o primeiro golpe */
	void entrarBatendo(const char* txt);
	void soltarRaio() { mirar(1); iniciarRaio(); } // para os testes
	/** no choque de socos: mais um golpe rápido, que não tira vida */
	void trocar(int k);
	/** para onde vai o que a percepção joga para o lado; vinha: a direção em que chegava */
	V paraOLado(const V& vinha) const;
	/** quem venceu o choque de socos solta o golpe final */
	void rematar();
	void guardar() { posAntes = pos; dirAntes = dir; tAntes = t; estadoAntes = estado; vooAntes = voo; }

	const Ficha& cfg; Corpo* corpo; Partida& jogo; int lado; Lutador* alvo = nullptr;
	V pos, vel, dir{ 0, 0, 1 }, d3, mexe, posAntes, dirAntes, voo, vooAntes;
	double vida = 1000, vidaFantasma = 1000, ki = 40, hab = 1, t = 0, tAntes = 0, dist = 0; bool temDist = false;
	Est estado = Est::livre, estadoAntes = Est::livre;
	double janelaS = 0, cdS = 0, passo = 0, cdPasso = 0, dragao = 0, tSeg = 0, zPreso = 0, segura = 0, cdKi = 0, janela = 0, cdJanela = 0, invul = 0, tRajada = 9, brilhoHit = 0, tCombo = 0, tKi = 0, cargaL = 1, negou = 0, cdGelo = 0, aprox = 0, atordoado = 0, tVoo = 0, cdDecola = 0, aura = 0, multDano = 1;
	double tSolta = 9, concentrou = 0; bool concentra = false; // sem ki: há quanto tempo largou a concentração no chão, quanto ela durou e se ainda dura
	V ondeBate; // onde o rival estava quando o último golpe chegou: é ali que o ferro do Roveda atravessa
	double ergueu = 0, tGelo = 0; V decolou, rumoSol{ 0, 0, 1 }; // de que altura e de onde ele saiu na transformação do Soberano, e para onde olhava; e quanto dura o gelo em que está preso
	double tTrans = 0, cdPuxa = 0, cdNegras = 0; int nCorrente = 0, portao = 0; // transformação: quantos segundos a forma ainda dura, e acima de zero está transformado; quando o Puxão e as Chamas Negras voltam (no Soberano, a Palma Sônica) e golpes seguidos que acertaram; portao: 0=base, 1=6º Portão, 2=8º Portão
	double carvao = 0; /* quanto do corpo o Amaterasu já carbonizou, de 0 a 1: fica até o round acabar (Cena::tFogo; carvao.hlsl mostra) */ double fogoNegro = 0, tFogo = 0; bool puxando = false; // chamas negras no corpo: quanto ainda queimam; puxando: o rival está vindo
	double cdCasca = 0, arrasto = 0; int casca = 0; bool furioso = false; // couraça: golpes que ainda aguenta e quando ela volta; arrasto: há quanto tempo esfrega o rival no chão
	double castigo = 0; // quanto este combo já bateu nele: cada golpe pesa 1, e rajada e raio, que acertam muitas vezes, bem menos. Ver abate
	double cravo = 0; bool cravou = false, naPedra = false, oitavo = false; // cravo: preso na pedra em que bateu, acima de zero; cravou: já foi uma vez neste combo, a próxima ele vara; naPedra: morreu nela e escorregou até sentar; oitavo: já ganhou neste round o especial do 8º Portão
	struct { bool ativo = false; V de, dir; double feito = 0, total = 0, vel = 0; } vara; double tVidro = -9; // vara: está atravessando um prédio, em linha reta; tVidro: quando estourou janelas pela última vez
	/** o arremesso que fecha um combo, em segundos desde que pegou: ergue, vira o corpo para o alvo, torce para armar e solta. ativo: o agarrão de agora, ou o último, foi este; que: contra o que joga (0 nada, 1 prédio, 2 pedra, 3 carro, 4 o telhado ou o chão lá embaixo); alvo: onde o corpo deve bater */
	static constexpr double JOGA_VIRA = 0.2, JOGA_ARMA = 0.48, JOGA_SOLTA = 0.86, JOGA_LONGE = 30; static constexpr int JOGA_FUGA = 8; // JOGA_FUGA: quantos apertos escapam; é menos que nos outros porque dura menos
	struct { bool ativo = false; int que = 0; V de, para, alvo; double vel = 0; } joga; double tJogado = -9; // de, para: o rumo antes e depois de virar; tJogado: quando este corpo foi arremessado assim
	/** a caçada de agora. fase: 0 indo, 1 já bateu; u: há quanto tempo está nela; total: desde o começo; olho: o lado em que a câmera fica, e camera: de onde ela filma, vista do meio dos dois; pediu: já apertou o botão da próxima etapa; corre: a velocidade dos dois enquanto ele segura o rival */
	struct { bool ativo = false, some = false, pediu = false, pediuPe = false; const Cacada* que = nullptr; const Passo* p = nullptr; int etapa = 0, passo = 0, fase = 0; double u = 0, tempo = 0, total = 0, espera = 0, tFx = 0; double vira = 1; V de, para, manda, arco, frente, olho, corre, vai; bool preso = false; V ancora, sai, lugar, tranco; } caca; /* nos gestos do Roveda — preso: o ferro está segurando o rival; ancora: onde ele fica; sai, lugar: de onde e para onde o rival é levado neste passo; tranco: para que lado a última pancada o empurrou */ // vira: 1 ou -1, para que lado esta sequência faz as curvas dela
	double cdEscapa = 0; int nEscapa = 0; // a saída do combo: quanto falta para poder pagar por outra, e quantas vezes já apertou neste combo
	/** quem não voa. pulos, passosAr e botes: quantos já gastou no ar, e voltam ao pisar ou ao acertar um golpe; nPulo: conta os pulos dados no ar (para a imagem); tPulo: apertou e ainda não saiu; tForca: acabou de juntar ki, e o próximo pulo é enorme; mergulha: está caindo com força, desde altoQueda; tQueda: há quanto tempo bateu no chão assim; trava: o instante em que fica plantado depois disso; correuAr: saiu do chão correndo; emBote: está no salto até o rival */
	int pulos = 0, passosAr = 0, botes = 0, nPulo = 0; double tPulo = 0, tPulou = 9, tForca = 0, altoQueda = 0, tQueda = 9, cdQueda = 0, trava = 0; bool mergulha = false, correuAr = false, emBote = false;
	double abatido = 0, cdAbate = 0; // derrubado do ar por quem não voa: quanto falta para voltar a voar, e quando isso pode acontecer de novo
	double embalo = 0; // com que velocidade ele chegou para agarrar: os dois ainda deslizam um pouco
	int altGuarda = 0, n = 0, perseg = 0, comboTomado = 0, chute = 0, fuga = 0, nBate = 0, tarde = 0, toque = 0; // toque: quantos dos vários toques do golpe já saíram
	bool maoAlt = false, dashing = false, recarga = false, usouEsp = false, avisouVida = false, acertou = false, conectou = false, vazio = false, pe = false, soltou = false, quicou = false, grande = false, rompeu = false, golpeNovo = false, congelouAgora = false, passeia = false; // passeia: anda no passo, sem correr; se soltar logo, é a Volta ao Mundo
	const Golpe* golpe = nullptr; Golpe forteG; bool temForte = false; // golpe aponta para um da lista ou para forteG
	const No* no = nullptr; No noSolto; std::string cmd; char buffer = 0;
	bool subiu = false; std::string ultimoCombo; // subiu: já seguiu o rival no ar neste combo; ultimoCombo: repetir o mesmo não rende losango
	std::shared_ptr<FeixeE> raio, laser; std::shared_ptr<SoproE> sopro; std::shared_ptr<TrovaoE> golpeT; std::shared_ptr<PalmaE> palma;
	std::vector<BrasaE> brasas; double giroRoda = 0, tRoda = 0; int nRoda = 0; double raioRoda() const; // giroRoda: quanto a espada já girou na Roda de Fogo; tRoda e nRoda: quando ela corta de novo e quantas vezes já cortou
	static constexpr double PREPARA_MARE = 0.36, PREPARA_TIGRE = 0.38; // a hora em que a espada crava no chão e a hora em que o corte solta o tigre
	/** o Mario está com o Sol Carmesim aceso */
	bool solar() const { return transformado() && cfg.chamas; }
	std::vector<FerroE> ferros; double giroEnxame = 0, tEnxame = 0, tAlgema = 0; int nEnxame = 0, fica = 0; bool puxaFerro = false; int maxEnxame() const; V vagaNoEnxame(double k) const; V lugarDaLanca(double u) const; // giroEnxame: quanto o anel de lâminas já girou; fica: quantas havia ao soltar; tAlgema: há quanto tempo o rival está preso; puxaFerro: ele vem até a mão em vez de ir para o chão
	static constexpr double PREPARA_LANCA = 0.62, PREPARA_BLOCO = 0.95, PREPARA_ALGEMA = 0.3, ERGUE_ALGEMA = 0.5; // a hora em que a lança e o bloco saem, a hora em que as algemas partem e quanto o rival fica erguido
	void darGesto(); void reger(double dt, bool vale); void levarPreso(double dt, double s, double tranco = 0); void baterGesto();
	bool regendo() const { return estado == Est::ataque && caca.ativo && caca.p && !caca.p->gesto.empty(); }
	bool noFerro() const; // as barras do Roveda estão dobradas neste corpo
	void levarFerros(double dt); // o ferro que já está no ar; no choque de socos quem chama é a Partida
	/** o Roveda está de capacete, com o ferro da terra nas mãos */
	bool magnetico() const { return transformado() && cfg.metal; }
	Lutador* agressor = nullptr;
	struct { int golpes = 0; double dano = 0; int maiorCombo = 0; } stats;
	// só para a imagem: onde e de que lado o último golpe pegou
	std::string zona = "corpo"; int torce = 1; bool varre = false; double piso = 0, tVarou = -9, tEsmagado = -9; int nReacao = 0, nGuarda = 0; double forcaReacao = 1;
	double tDesvio = 9; int ladoDesvio = 1; // percepção: há quanto tempo jogou um poder para o lado e para qual

private:
	void mirar(double dt, double rapidez = 14);
	/** gira o corpo para r (na horizontal, tamanho 1), sem travar quando está de costas; k: de 0 a 1, quanto do que falta */
	void virar(const V& r, double k);
	/** quem não voa não tem nada que o segure no ar; vy: a velocidade para cima que ele trazia */
	void despencar(double dt, double vy) { if (cai() && noAr()) vel.y = std::fmax(-26.0, vy - 30 * dt); }
	double mover(double dt, const Comandos& it);
	/** o pulo de quem não voa: do chão, da parede ou, enquanto houver, do próprio ar */
	bool pular(const Comandos& it, bool solo);
	bool paredeAoLado(V& n);
	/** a velocidade para cima neste passo; vy: a que ele trazia */
	double gravidade(double dt, double vy, const Comandos& it) const;
	/** o rastro de quem corta o ar sem voar: raio ou fogo */
	void rastroNoAr();
	/** a queda com força acabou: no rival, se ele estava no caminho, ou no chão */
	void acabarQueda(bool nele);
	/** a forma acabou: volta ao corpo de sempre */
	void destransformar();
	/** losangos novos; transformado ele não junta, senão emendaria uma forma na outra. No 6º Portão junta, que é o caminho para o 8º */
	void ganharHab(double q);
	void baterNoPredio(const V& n); void entrarNoPredio(const V& n, double v); void seguirNoPredio(); void limitesNoTronco();
	/** bateu de costas na pedra: abre uma cratera e fica cravado nela. Devolve false se a pedra não aguentou */
	bool cravar(Pedra& q, const V& d);
	void emanar(double f);
	void concentrar();
	void largarConcentracao();
	void romper(bool anel = true);
	void atacar(int n, const Golpe* g, const Comandos* it = nullptr);
	const Golpe* prepara(const Golpe& base, std::function<void(Golpe&)> muda);
	void lerCombo(const Comandos& it);
	bool seguirCombo();
	void efeitoGolpe(const Golpe& g, bool parou, bool fecha); void porTras();
	bool podePerseguir() const;
	void perseguir(bool pe);
	const Cacadas& cacadas() const; void cacar(const Cacada& c, int etapa, bool some); void darPasso(); void levarNaCaca(); void atualizarCacada(double dt, const Comandos& it); void baterNaCaca(); void rastroDaCaca(double dt);
	bool tecnica(const Comandos& it);
	bool sumirAtacar();
	bool subirAtras();
	void estourar(double raio, double dano);
	void vingar();
	bool escapar(const Comandos& it); void largarCombo(const Comandos& it); V paraOnde(const Comandos& it) const;
	void transformar();
	void raioDoCeu();
	void ascender(double dt, const Comandos& it);
	void virarSoberano();
	void despertar(double dt, const Comandos& it);
	void virarLendario();
	void atualizarMartelo(double dt);
	void soprar(const char* aviso);
	bool soltarRaioOuChamas(); void soltarChidori(); bool vemDisputa(bool bJa) const;
	void atualizarPuxao(double dt);
	void atualizarChamas(double dt);
	bool pegavel(Lutador* de, bool voando);
	bool serPuxado(Lutador* de);
	void queimar(double dt);
	void rajada(bool rapida = false);
	void atualizarTrovao(double dt), atualizarChidori(double dt);
	bool podeCortar() const;
	void iniciarRaio();
	void atualizarRaio(double dt);
	bool tracarRaio(FeixeE& r, double dt, V& pt);
	void iniciarLaser();
	void atualizarLaser(double dt, const Comandos& it);
	void atualizarSopro(double dt);
	bool soproPega(const SoproE& s, const Lutador& o) const;
	void baterPalma();
	void atualizarPalma(double dt);
	void levarPalma(double dt);
	void girarRoda(); void atualizarRoda(double dt, const Comandos& it); bool chamarMare(); void atualizarMare(double dt); void soltarTigre(); void atualizarTigre(double dt); void levarBrasas(double dt); void acenderSol(double dt, const Comandos& it); // Mario.cpp
	void abrirEnxame(); void atualizarEnxame(double dt, const Comandos& it); bool erguerLanca(); void atualizarLanca(double dt); void lancarAlgemas(); void atualizarAlgema(double dt, const Comandos& it); void vestirCapacete(double dt, const Comandos& it); // Roveda.cpp
	void atualizarVolta(double dt);
	void congelar(Lutador* de, const V& dir, double dura);
	void quebrarGelo();
	bool serAgarrado(Lutador* de);
	void atualizarAgarrao(double dt);
	void pegar(double dt, double frente, double sobe);
	void explodirKi(double dt);
	void atualizarArrasto(double dt);
	/** o combo chegou ao golpe que agarra. Devolve se pegou */
	bool agarrarNoCombo();
	/** para onde jogar: a parede, a pedra ou o carro que estiver mais perto do rumo que o jogador aponta */
	void mirarArremesso(const Comandos& it);
	void atualizarArremesso(double dt, const Comandos& it);
	void enfurecer();
	bool aguentar(const Pancada& h, double dano, const V& p);
	void sentir(const Pancada& h);
	/** a percepção tira um poder do caminho: gasta ki, mostra e devolve a direção nova. Cada vez vai para um lado */
	V desviar(const V& vinha, double custa, bool leve = false);
	/** o raio deste lutador bateu na percepção do rival? Então dobra para o lado em vez de acertar */
	bool dobrarFeixe(FeixeE& r, double dt, bool bateu, V& pt);
	void cavarDobra(const FeixeE& r, double raio, double forca);
	void voarLonge(double dt, const Comandos& it);
	void limites(); bool limitesNoPredio(); double tBarrado = 0;
	void fx(Fx f, const V& p, double tam = 1, double outro = 0, const char* cor = nullptr, const V& ate = V());
	void tremor(double k);
};

struct Projetil { Lutador* de; V pos, vel, antes; double bola = 0, t = 0, dano = -1, larg = 1; bool fogo = false, laser = false, esfera = false, negro = false, desviado = false; uint64_t obj = 0; }; // desviado: a percepção já o jogou para o lado e ele não acerta mais ninguém. // negro: o fogo de quem está transformado

/** rival controlado pelo computador: devolve os mesmos comandos que um jogador daria */
class Rival
{
public:
	Rival(const Nivel& nivel, const Jeito& jeito, Partida& jogo) : n(nivel), j(jeito), jogo(jogo) { n.defende = std::min(0.95, n.defende * j.defende); n.desvia = std::min(0.95, n.desvia * j.desvia); }
	Comandos pensar(double dt, Lutador& eu);
private:
	void novo(const char* p, double tempo) { cacou = false; plano = p; t = tempo; }
	void escolher(Lutador& eu, Lutador& o, double d);
	/** quem não voa: quando pular, saltar até o rival, escalar uma parede ou cair com força */
	void saltar(double dt, Lutador& eu, Lutador& o, double d, Comandos& it); double tPula = 0, tBote = 0;
	double ale(double a, double b);
	Nivel n; Jeito j; Partida& jogo;
	std::string plano = "cercar", cmd;
	/** com que parte da vida ele resolve se transformar: sorteada uma vez por round; o 8º Portão fica para o aperto */
	bool querMudar(const Lutador& eu);
	double muda = -1; bool junta = false; // junta: guarda os losangos para isso, em vez de gastar com habilidade
	double t = 0.8, apertar = 0, guarda = 0, solta = 0, alto = 0, atraso = 0, zGuarda = 0, zSolta = 0, lado = 1;
	uint64_t viu = 0;
	bool usaPercep = false, superC = false, desvio = false, pe = false, cacou = false, viuL = false, querUlt = false;
	std::map<std::string, bool> antes;
};

enum class Fase { intro, luta, ko, fim };
const char* nome(Fase);
/** o que o menu do Treino põe para acontecer na hora; volta: só recomeça sem a entrada */
enum class Prova { nada, volta, especial, ultimate, ultimateTrans, transformar, transformado, choque, chamas, puxao, socos, especialTrans };
enum class RivalTreino { parado, defende, raio, luta };
struct Opcoes { std::string p1 = "dedos", p2 = "dedos", nivel = "normal", arena = "ilha"; /* ou "praca" */ int rounds = 3; double tempo = 99; bool dois = false, demo = false;
	double bate = -1, couro = 1; // torre: força do chefão (menor que zero: a do nível) e quanto do seu dano ele sente
	bool kiInfinito = false;     // no Treino, a barra de ki ou de concentração volta sozinha, como no original
	RivalTreino rival = RivalTreino::parado; double forcaChoque = 6.3, vel = 1; // Treino: o que o rival faz, quantas vezes por segundo ele aperta na disputa de raios e a velocidade do jogo
	bool camLivre = false; // escolha de quem joga: a câmera não segue o rival e o andar vale para onde ela aponta
	bool chefe = false;          // o segundo lutador é o vilão da torre: o Raff
	bool troca = false;          // golpes ao mesmo tempo viram choque de socos; a comparação com o original não tem
	bool conversa = false;       // as falas de entrada; a comparação com o original não tem
	std::string p1b, p2b;        // luta de duplas: o parceiro de cada um; vazios, a luta é de um contra um
	bool dupla() const { return !p1b.empty() && !p2b.empty(); }
};
/** uma fala da conversa antes da luta */
struct Conversa { std::string evento, texto; };
/** a cena com que cada um entra na luta, em segundos: voz é quando ele começa a falar; dura é o mínimo, mesmo sem gravação. O corpo está em ADKLutador::Pose, a câmera em FDKCamera e o lugar em Partida::encenar */
struct CenaDeEntrada { double voz, dura; }; CenaDeEntrada cenaDeEntrada(const Ficha& quem);
/** o que quem diz a rival na entrada; evento vazio: nada */
Conversa entradaDe(const Ficha& quem, const Ficha& rival, double sorte = 0); // sorte, de 0 a 1: qual das versões; cada uma tem a sua gravação e a sua legenda
/** quem fala primeiro nesta dupla; as que não têm regra começam pelo primeiro */
std::string quemComeca(const std::string& a, const std::string& b);
/** letras de um texto, como o navegador conta */
int letras(const std::string& s);
/** maiúsculas com acento, em UTF-8 */
std::string maiusculas(std::string s);

class Cena; // Cena.h

/** um carro da Praça Sete (Carros.cpp). Andando, segue a avenida; solto, é um corpo que voa, bate e capota. q: o giro (x, y, z, w); via: 0 e 1 vão, 2 e 3 voltam; s: metros andados, contados do Pirulito */
struct Carro
{
	struct Tipo { V meia; double leve; }; static const Tipo TIPOS[6]; // 0 Punto, 1 Logan, 2 Duster, 3 ônibus, 4 Uno, 5 Kombi. meia: metade do comprimento, da altura e da largura; leve: quanto o golpe empurra
	const V& meia() const { return TIPOS[tipo].meia; } static constexpr double ESCALA = 1.3; // quanto o carro é maior do que o de verdade: a cidade é 1,25 vez a real e os lutadores passam de 2 m, e ao lado deles um carro do tamanho certo parece de brinquedo. meia já vem com ela
	int tipo = 0, cor = 0, via = 0, pista = 0; unsigned vez = 0; /* de quantos já entraram por esta via e pista: muda quando é outro carro */ V pos, vel, gira; double q[4] = { 0, 0, 0, 1 }, s = 0, v = 0, dano = 0, queimado = 0, parado = 0, presa = 0, descanso = 0, tSolto = 0, tFumo = 0, tSom = -9, tPedra = -9, tDe = -9, vidro = 0, fogo = 0, roda = 0, tChama = 0; bool solto = false, dorme = false, freia = false; class Lutador* de = nullptr; // de: quem o jogou. vidro: 0 inteiro, 1 sem nenhum; fogo: segundos até o tanque estourar; roda: o quanto as rodas já giraram
	struct Mossa { V p; double f = 0; } mossa[8]; // onde a lataria afundou, contado do meio do carro, e quanto, de 0 a 1
	double esmaga[5] = {}; // quanto o carro encolheu inteiro por um lado, de 0 a 1: frente, traseira, teto, lado +z e lado -z. As mossas são as covas; isto é a estrutura que cedeu
	enum Peca : unsigned { CAPO = 1, TAMPA = 2, PORTA = 4 /* as quatro: 4, 8, 16, 32 */, FRENTE = 64, TRASEIRA = 128, RODA = 256 /* as quatro: 256 a 2048 */ }; unsigned falta = 0; // o que já se soltou
};

/** O chão que um especial abre: cratera quando a e b estão juntos, vala quando estão separados. Metros. A Cena decide; DKRuina.cpp mostra */
struct Ruina
{
	bool viva = false; V a, b, tomba; std::string cor = "#ff3a0a";              // tomba: quanto o fundo sai de baixo da boca (poço inclinado)
	double semente = 0, corte = 0, piso = 1, fundo = 0, raso = 1, regiao = 0;   // raio da boca, raio do fundo, fundura, quanto a vala já tem na ponta a, raio do chão partido em placas
	double calor = 0, racha = 0, acende = 0, arranca = 0, ergue = 0;            // brasa de 0 a 1, alcance das rachaduras, luz delas, placas da beira levantadas, altura das que flutuam
	double queima = 0, queimado = 0, fecha = 0, vidro = 0, eletrico = 0;        // raio e força da queimada, 0 aberto e 1 assentado, rocha virando vidro, raios nas fendas
	int numero = 0; bool tapada = false;                                        // conta das que ficaram na arena; tapada: só rachou, ou é antiga demais e o entulho a encheu
	/** assentar não fecha o buraco: as paredes desabam um pouco, o fundo sobe até dar para descer andando e as placas da beira se acomodam. Estas dizem como ele está agora, em metros */
	double boca() const, fundura() const, area() const, levanta() const; V torto() const;
	/** a boca não é redonda: o raio muda para cada lado (fx, fz) neste ponto do corte (x, z), conforme o sorteio. forma: quantas vezes o raio de boca(), até MAIOR; raioEm: em metros, u de 0 a 1 no corte; ladeira: o jeito da parede dali. As mesmas contas de ruina.hlsl */
	static constexpr double MAIOR = 1.25; double forma(double x, double z, double fx, double fz) const, raioEm(double x, double z, double fx, double fz, double u) const, ladeira(double x, double z, double fx, double fz) const;
	/** altura do chão neste ponto: a mesma forma de ruina.hlsl. Negativa dentro do buraco, um pouco acima de zero na beira levantada */
	double terra(double x, double z) const;
	static Ruina entre(const Ruina& x, const Ruina& y, double u);
};

class Partida
{
public:
	/** ja: começa na hora; senão espera alguém chamar comecar() */
	Partida(const Dados& D, const Opcoes& op, Corpo* c1, Corpo* c2, Saida& saida, bool ja = true);
	~Partida();
	/** avança o tempo real; anda em passos fixos e deixa em `entre` quanto falta para o próximo */
	void quadro(double real);
	void iniciarRound();
	void comecar();
	static constexpr double PASSO = 1.0 / 60;

	const Dados& D; const Regras& R; Opcoes op; Saida& saida;
	const bool praca; const std::vector<Pedra>& deFabrica() const { return praca ? D.pedrasPraca : D.pedras; } // as pedras desta arena, inteiras e no lugar
	Ficha ficha[2]; // na luta de duplas, quem está em campo de cada lado: a e b apontam para cá, e a troca muda o que está escrito
	Ficha sombra; // o chefão, quando op.chefe; antes de a e b, que apontam para ela
	Lutador a, b; Lutador* l[2];
	std::unique_ptr<Rival> ia[2];
	Entrada entradas[2];
	bool travaEntrada = false; Comandos travado; // comandos prontos, para os testes
	std::function<double()> ale, aleIA; // sorteios de 0 a 1; o do rival é separado para dar para repetir nas comparações
	std::vector<Pedra> pedras; std::vector<Projetil> projeteis;
	Fase fase = Fase::intro; double t = 0, tFase = 0, gelo = 0, lento = 1, tempo = 0, introFim = 0, anuncio = 0, fimNarra = 0, tremor = 0, sobra = 0, entre = 0;
	bool semLimite = false, treino = false, acabou = false, empate = false, falouEmpate = false, faltaFalaFim = false, anunciou = false;
	int vit[2] = { 0, 0 }, vitAlvo = 2, round = 1;
	/** disputa de raios: pos vai de 0 (b ganha) a 1 (a ganha), mas acaba nos limites ou no fim do tempo, com quem estiver na frente. apertos: quantas vezes cada um já apertou, para o placar mostrar */
	static constexpr double CHOQUE_LIMITE = 0.12, CHOQUE_TEMPO = 6;
	struct { bool ativo = false; double pos = 0.5, t = 0, junta[2] = { 0, 0 }; int apertos[2] = { 0, 0 }; V p; double longe = 0; } choque; // p: onde as duas forças se encontram; longe: a distância entre os dois quando começou
	/** o raio de q encostou no Chidori do rival: os dois travam */
	bool segurarNaMao(Lutador& q);
	void iniciarChoque();
	/** choque de socos: os dois atacaram juntos e se lançam um contra o outro. São LANCES lances: em cada um aparece um botão, o mesmo para os dois, e vale apertar esse botão na hora em que o anel fecha.
	    Quem aperta melhor encaixa o golpe e o outro leva; iguais, os golpes se chocam. Botão errado ou cedo demais queima o lance: apertar sem parar só perde.
	    etapa: 0 arrancada e os rostos, 1 os lances, 2 os rostos de quem venceu e de quem perdeu, 3 o golpe final de quem venceu. pos vai de 0 (b ganha) a 1 (a ganha). vence: 0 ou 1; -1 empate */
	static constexpr int LANCES = 6, GOLPES_TROCA = 10;
	static constexpr double TROCA_ARRANCA = 0.5, TROCA_ROSTOS = 1.95, TROCA_TEMPO = 6.5, TROCA_FINAL = 1.25, TROCA_REMATE = 1.85, TROCA_FORCA = 0.08;
	static constexpr double LANCE_HORA[LANCES] = { 1.0, 1.85, 3.05, 3.85, 4.6, 5.75 }; // a hora certa de cada aperto; o último vale por dois
	static constexpr double LANCE_AVISO = 0.7, LANCE_CEDO = 0.5, LANCE_BOM = 0.15, LANCE_OTIMO = 0.065, LANCE_BATE = 0.22; // aparece tanto antes; a partir de quando apertar cedo queima; folga do bom e do perfeito; quanto depois o golpe chega
	static constexpr double REMATE_CORPO = 0.34, REMATE_SOBE = 0.74, REMATE_SOME = 1.0, REMATE_DESCE = 1.36, REMATE_CHAO = 1.54;
	struct Lance { int botao = 0, golpe[2] = { 0, 0 }, nota[2] = { -1, -1 }, vence = -2; double foi[2] = { 0, 0 }; }; // botao: 0 soco, 1 chute, 2 ki, 3 dash; nota: -1 ainda não, 0 errou, 1 bom, 2 perfeito; vence: -2 ainda não, -1 iguais; foi: quando apertou
	struct { bool ativo = false; int etapa = 0, vence = -1; double t = 0, pos = 0.5, base = 0, longe = 0; V centro, eixo, joga; /* para onde o golpe final manda o rival; zero: para a frente de quem bateu */ Lance lances[LANCES]; } troca;
	/** cada golpe do choque: a que distância do meio ele chega, em que altura e se pega no corpo. Os corpos estão em DKLutador.cpp, na mesma ordem */
	struct GolpeTroca { double longe, alto; bool corpo; }; static const GolpeTroca GOLPE_TROCA[GOLPES_TROCA];
	/** os socos rápidos entre um lance e outro, punho contra punho; devolve quantos */
	static int murros(int lance, double (&quando)[6]);
	std::unique_ptr<Cena> cena; Lutador* vencedor = nullptr;
	V camera{ 0, 3, 20 };
	int quemFala = -1; std::string legenda; // a conversa antes da luta: de quem é a vez (0 ou 1) e o que diz
	static constexpr double DEDOS_POUSA = 1.5, RAFF_CAI = 0.3, RAFF_BATE = 0.85, MARCAO_SALTA = 0.15, MARCAO_POUSA = 1.0, BORIS_PARA = 1.9, MARIO_SACA = 1.55, ROVEDA_DESCE = 0.6, ROVEDA_POUSA = 3.1, ROVEDA_LARGA = 3.65; // as horas de cada entrada; as chaves de entra_... em movimentos.json contam com elas
	/** há quantos segundos a entrada dele começou; -1: não está em cena nenhuma; -2: ainda não entrou, e ninguém o vê. imagem: a conta do meio do caminho entre dois passos, para quem desenha */
	double naEntrada(int lado, bool imagem = false) const;
	V marca[2]; // o lugar de cada um no começo do round, onde a entrada termina

	/** o mapa destruído pelo especial de quem está transformado: chão rachado em lava até o fim da luta, com jatos que machucam pouco. Atravessa os rounds; só comecar() devolve o mapa inteiro */
	struct Jorro { V p; double t = 0, alt = 6, raio = 0.8; bool saiu = false, pegou[2] = { false, false }; }; // borbulha, jorra e só então queima
	static constexpr double JORRO_AVISO = 0.9, JORRO_DURA = 0.7;
	struct { bool ativo = false; V centro; double semente = 0, prox = 2.5, fundo = 0.3; int vez = 0; std::vector<Jorro> jorros; bool soChao = false; } lava; // soChao: a queda do meteoro na ilha. O chão racha e jorra, mas o mar, o céu e as montanhas continuam os de sempre
	void devastar(const V& centro);
	/** a pedra do Tengai Shinsei caiu na cidade: a frente da destruição sai do centro e anda até alcance metros. O que ela alcança vira entulho até o fim da luta; o planeta não sente nada */
	struct { bool ativo = false; V centro; double alcance = 0, prox = 0.4; } arraso;
	void cair(const V& centro); void assentarCidade(); void passoArraso(double dt); bool semArvores() const { return lava.ativo || arraso.ativo; }
	/** a altura do que sobra de um prédio do entorno; a mesma conta de ruina_cidade.hlsl */
	static double escombro(double alto) { return 0.07 * alto + 2.2 * (1 - std::exp(-alto / 4)); } double altoDe(const Dados::Entorno::Solido& s) const { return arraso.ativo && s.dono >= static_cast<int>(predios.size()) ? escombro(s.alto) : s.alto; }
	/** o que os especiais abriram fica até o fim da luta, de round em round; só comecar() devolve o chão. Quem guarda é Cena::guarda. No máximo ABERTAS buracos: o mais antigo se enche de entulho */
	static constexpr int ABERTAS = 6; std::vector<Ruina> crateras; int nCratera = 0; bool nova = true; // nova: este round é o começo de uma luta, com o cenário inteiro
	void cicatrizar(const Ruina& r); double terraEm(double x, double z) const;
	/** leva p para o chão firme mais perto, longe da boca de qualquer cratera */
	void chaoFirme(V& p, double folga) const;
	void congelar(double s) { gelo = std::fmax(gelo, s); }
	void nocaute(Lutador* quem, Lutador* de);
	/** luta de duplas. O lado continua sendo um Lutador só; a troca muda quem ele é e guarda o outro no banco, onde ele recupera um pouco da vida (até teto) e da energia */
	struct Reserva { const Ficha* quem = nullptr; double vida = 0, teto = 0, ki = 0, hab = 0; bool usouEsp = false, oitavo = false; } reserva[2];
	static constexpr double REVEZA_ESPERA = 5, REVEZA_CAIU = 1.7, REVEZA_CURA = 6, REVEZA_VOLTA = 0.08; // segundos entre as trocas; quanto o corpo fica no chão antes de o parceiro entrar; vida por segundo no banco e até quanto da vida inteira ele recupera de cada vez
	double cdReveza[2] = { 0, 0 }, caiu[2] = { 0, 0 }; int trocas[2] = { 0, 0 }; // caiu: acima de zero, este lado perdeu um há tantos segundos e o parceiro está vindo; trocas: muda quando muda quem está em campo, e aí a imagem veste o corpo novo
	bool temParceiro(int i) const { return op.dupla() && reserva[i].vida > 0; }
	bool podeRevezar(int i) const;
	/** no especial, no Ultimate e na transformação só quem os faz fala: o outro fica mudo até a cena mandar */
	bool mudo(int q) const;
	/** empurra para a rua, mesmo de dentro de um prédio aberto */
	void paraRua(V& p, double r = 0) const;
	void iniciarCena(Lutador* a, Lutador* v); void decidirLogo(bool sim) { provaFinal = sim; } // decidirLogo: no treino, o Ultimate termina a luta (DKEnsaio)
	void projetil(Lutador* de, const V& pos, const V& vel, double bola = 0, double dano = -1);
	Pedra* pedraEm(const V& p, double folga = 0.4);
	/** quantos metros p está para dentro da pedra; negativo: fora */
	double fundoNaPedra(const Pedra& q, const V& p) const;
	/** de 0 a 1: quanto do caminho reto até `ate` fica livre de pedra, passando a pelo menos `folga` metros dela. arvores: conta também os troncos */
	double livreAte(const V& de, const V& ate, double folga, bool arvores = true) const;
	/** as árvores (Troncos.cpp); fora da praça não há nenhuma. troncoEm: o tronco em que p encosta. troncoPerto: o mais perto de p, a menos de `longe` metros da casca, e quanto falta até ela. ateTronco: quantos metros até o primeiro tronco no caminho, ou max; dir tem tamanho 1 */
	const Tronco* troncoEm(const V& p, double folga = 0.4) const; const Tronco* troncoPerto(const V& p, double longe, double* falta = nullptr) const;
	double ateTronco(const V& de, const V& dir, double max, double folga, const Tronco** qual = nullptr) const; void lascarTronco(const V& onde, const V& dir, double forca);
	/** onde alguém em p pisaria: 0 é a terra. Sobe degraus de até 70 cm; parede não conta */
	double pisoEm(const V& p) const;
	/** a pedra que um tiro acertou de verdade, contando os buracos que ela já tem */
	Pedra* pedraNoTiro(const V& p);
	/** o golpe tira pedra de a até b; forca de 0 (ki comum) a 1 (raio): quanto a pedra aguenta em pé depois. impulso: para onde vai o que cair */
	void ferir(Pedra& q, const V& a, const V& b, double raio, double calor, double forca, const V& impulso, const std::string& cor);
	/** alguém atravessa a pedra com o corpo */
	void varar(Pedra& q, const V& p, const V& dir, double raio, double vel);
	void quebrar(Pedra& p);
	/** os prédios da praça: o que cada um já apanhou e, depois que perde a base, há quanto tempo cai. Só uma luta nova os devolve inteiros */
	struct PredioVivo { double dano = 0, tCai = -1; bool caiu = false; V lado; std::vector<uint8_t> foi; std::vector<float> dor, limite; bool sujo = false; double tConfere = 0, sorte = 0; }; std::vector<PredioVivo> predios; // foi: as peças que já se soltaram, vazio enquanto ele está inteiro; dor: quanto cada uma já apanhou; limite: quantos metros em balanço cada uma aguenta nesta luta; sorte: o que muda de uma luta para outra no jeito de este prédio quebrar; sujo: falta refazer a conta do apoio
	/** peças que acabaram de se soltar; quem desenha leva embora. caiu: perdeu o apoio, ninguém bateu nela */
	struct Solta { int predio; uint16_t peca; V vel; bool caiu; }; std::vector<Solta> soltas;
	const Estrutura* estrutura(int i) const; int predioAberto(const V& p, double folga) const; bool emPe(int i, uint16_t k) const; // predioAberto: o prédio já furado em que p está; -1: nenhum
	/** a peça em pé em que p encosta; -1: ar. detalhe: 0 fachada e laje, 1 também pilar e divisória, 2 também móvel */
	int pecaEm(int i, const V& p, double folga, int detalhe) const;
	/** quantos metros até a primeira parede, contando os buracos */
	double parede(const V& de, const V& dir, double max, double folga, int detalhe = 1) const;
	bool tiroNaParede(const V& p) const; V costasDaParede(const V& p, const V& dir) const; double pisoDoPredio(const V& p) const; bool socarParede(Lutador& q, bool forte);
	void tirarPeca(int i, int k, const V& vel, bool caiu); int romper(int i, const V& onde, double raio, const V& empurra); void firmar(int i);
	Dados::Muro muro; int muroVersao = 0; // as paredes de agora: as de fábrica sem as dos prédios que caíram
	/** as paredes com altura (Entorno.cpp): como muro.em, muro.sai e muro.ate, mas por cima do telhado se passa. sobra: quanto o prédio tem de subir além de p para barrar */
	bool temEntorno() const; double solidoEm(const V& p, double sobra, int desde = 0, int* dono = nullptr) const; double muroNo(const V& p, double sobra = 0.7) const; V muroSai(const V& p, double sobra = 0.7) const; double muroAte(const V& de, const V& dir, double max, double folga) const; double telhadoEm(const V& p) const; bool noTelhado(const V& p) const;
	void restaurarPredios(); void passoPredios(double dt); void derrubarPredio(int i); void abrirMuro(int i); void semParedes();
	int predioEm(const V& p, double folga) const; bool acimaDosPredios(const V& p) const;
	/** pancada na parede: abre o rombo e conta para a queda */
	void baterPredio(const V& onde, const V& paraFora, double raio, double calor);
	void soprarVidros(const V& onde, double raio);
	/** a força que sai de alguém passa por um anel, de `de` a `ate` metros de c, e arrebenta o que houver nele: lasca as pedras e abre rombos nas fachadas. k: de 0 a 1, quanta força */
	void arrasar(const V& c, double de, double ate, double k, const std::string& cor);
	/** o prédio inteiro mais perto de p, sem ninguém encostado nele; -1: nenhum */
	int predioPerto(const V& p, double longe) const;
	double monteEm(double x, double z) const; double subiuMonte(int i) const; // o entulho dos que caíram
	/** quantos metros de prédio há de um lado ao outro; ajeita dir para a saída mais perto; 0: não dá para sair */
	double atravessa(const V& de, V& dir) const;
	/** um pedaço de pedra caindo pega alguém; onde: o meio do pedaço, volume em metros cúbicos. Devolve se bateu */
	bool esmagar(Lutador& o, const V& onde, const V& vel, double volume);
	/** pedaços que acabaram de se soltar; quem desenha leva embora */
	struct Queda { std::shared_ptr<CacoPedra> caco; std::shared_ptr<Rocha> de; V pe, vel, tomba; std::string cor; }; // tomba: a torre cai inteira para esse lado e só se parte no chão
	std::vector<Queda> quedas;
	/** os carros da praça; na ilha e no mapa destruído, nenhum. Nas cenas ficam parados e fora da imagem */
	static constexpr int CARROS = 20; std::vector<Carro> carros; double tSinal = 0;
	/** a fila de quem entra na praça: por CARRO_LONGE metros do Pirulito o carro passa do trânsito da cidade (DKTransito.cpp) para as regras, e volta. fila é o sorteio desta luta; entrou, quantos já vieram por cada via e pista (via * 2 + pista). O que vem na vez n sai sempre igual, para a cidade já trazer o carro certo de longe */
	static constexpr double CARRO_LONGE = 270; unsigned fila = 0, entrou[8] = {}; static void daFila(unsigned fila, int porta, unsigned vez, int& tipo, int& cor);
	void amassar(Carro& c, const V& onde, double f); void porCarros(); void porCarro(Carro& c, double s); void passoCarros(double dt);
	Carro* carroEm(const V& p, double folga);
	/** o golpe joga o carro. estrago: quanto amassa; passando de 2, ele explode ao cair */
	void jogarCarro(Carro& c, const V& empurra, const V& onde, Lutador* de, double estrago);
	void soprarCarros(const V& onde, double raio, double forca, Lutador* de);
	void explodirCarro(Carro& c); void cairCarro(Carro& c, double dt); bool atropelar(Lutador& o, Carro& c, double dano, double lanca, bool mata);
	void dentro(V& p, double r = 0) const; // r = 0: o tamanho da arena
	void combo(Lutador* quem, const std::string& nome);
	/** no Treino: logo depois de comecar(), pula a entrada e faz a prova; lado: quem ataca */
	/** no Treino: os dois voltam para onde a luta começa, sem mexer no cenário, no ki nem na transformação. Falso: no meio de uma cena, não dá */
	bool voltarAoLugar();
	void provar(Prova p, int lado) { prova = p; ladoProva = lado; }
	void mudarRival(RivalTreino r);
	/** o round que decide a luta (1 a 1 na melhor de 3, 2 a 2 na de 5) ou a luta de um round só */
	bool roundFinal() const { return vitAlvo <= 1 || (vit[0] >= vitAlvo - 1 && vit[1] >= vitAlvo - 1); }
	bool decide(const Lutador* q) const { return ultimoPonto(q) && !temParceiro(1 - q->lado); }
	bool ultimoPonto(const Lutador* q) const { return (!treino || provaFinal) && vit[q->lado] + 1 >= vitAlvo; } // no fim do tempo a luta acaba mesmo com parceiro no banco
	/** a cena final acabou de contar o resultado; ela continua no fundo da tela de fim */
	void encerrarFinal(Lutador* q) { ganhou(q); fase = Fase::fim; }
private:
	struct Fala { double quando; int quem; Conversa c; double voz = 0; bool disse = false; };
	std::vector<Fala> roteiro; size_t vez = 0;
	void encenar(double dt);
	void fecharEntradas();
	Prova prova = Prova::nada; int ladoProva = 0; double tProva = 99, tRaioRival = 0; bool provaFinal = false; // provaFinal: o especial desta prova termina no Ultimate
	void derrubar(Pedra& q, std::vector<CacoPedra>&& cacos, const V& impulso, const V& onde);
	void iniciarProva();
	void comandosDoTreino(Comandos* cmd, double dt);
	void simular(double dt);
	void passoLava(double dt);
	void conversar();
	double descansoTroca = 0; bool jaTrocou = false; // para o choque de socos não virar rotina: espera um pouco e só sai uma vez por round
	bool podeTrocar() const;
	void iniciarTroca();
public:
	/** só o ensaio: pula os lances e vai direto ao golpe final de quem é do lado v */
	void rematarJa(int v) { if (!troca.ativo) iniciarTroca(); troca.etapa = 3; troca.t = 0; troca.vence = v; troca.base += 4.4; troca.centro.y = troca.base; }
private:
	void passoTroca(double dt, const Comandos* cmd);
	void porNaTroca(double longe);
	void passoLances(double dt, const Comandos* cmd);
	void passoRemate(double antes); void passoRemateProprio(double antes, const Remate& r);
	void fimDaTroca(int vence);
	void pularConversa();
	void disputa(double dt, const Comandos& ca, const Comandos& cb);
	/** quem está no banco entra. emenda: no meio do combo, aparece nas costas do rival já batendo */
	void revezar(int i, bool emenda); void passoDupla(double dt, Comandos* cmd); bool iaReveza(int i); double tPensa[2] = { 0, 0 };
	void ganhou(Lutador* q) { vencedor = q; acabou = ultimoPonto(q); vit[q->lado]++; }
	void esgotou();
};
}
