#pragma once
// As cenas: os ataques especiais (src/especial.js), as cenas finais (src/finais.js) e a matemática do dragão (src/fera.js).
// Aqui fica o que acontece e onde: danos, posições, câmera e o estado do céu. Quem desenha é o DKCena.cpp.
#include "Regras.h"

namespace dk
{
/** lugar, giro e tamanho de uma peça: três eixos e a origem */
struct Eixos
{
	V x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 }, o;
	V dir(const V& p) const { return x * p.x + y * p.y + z * p.z; }
	V ponto(const V& p) const { return dir(p) + o; }
	Eixos operator*(const Eixos& f) const { Eixos r; r.x = dir(f.x); r.y = dir(f.y); r.z = dir(f.z); r.o = ponto(f.o); return r; }
	/** lugar e giros em x, y e z, nesta ordem, como no original */
	static Eixos de(const V& lugar, double gx = 0, double gy = 0, double gz = 0);
};

/** O dragão de raios: guarda a pose e responde onde está cada peça */
struct Fera
{
	static constexpr double COMP = 13;
	static constexpr int ESPINHOS = 33, PRESOS = ESPINHOS + 5; // espinhos das costas, quatro patas e a ponta da cauda
	bool visivel = false;
	V pos; double giro = 0, inclina = 0, esc = 5;        // grupo inteiro: virar para o lado e depois embicar
	double t = 0, a = 1, nasce = 1;                      // tempo dos veios, transparência e quanto já tomou forma
	double f = 0, ruge = 0, mergulho = 0;                // fase da onda, boca aberta e corpo esticado
	void voar(double passo, double r = 0, double m = 0) { f = passo * 3.6; ruge = r; mergulho = m; }

	static double grossura(double s);
	V espinha(double s) const;
	Eixos raiz() const;
	Eixos preso(int i) const;                            // em relação à raiz
	Eixos cranio() const;
	Eixos boca() const { return Eixos::de({ 0, -0.12, 0.06 }, 0.1 + std::fmax(ruge, mergulho * 0.8) * 0.6); }  // em relação ao crânio
	Eixos fio(int lado, int i) const;                    // gomo i do bigode, em relação ao anterior (o 0, ao crânio)
	Eixos coxa(int i) const;                             // pata i, em relação ao preso dela
	Eixos canela(int i) const;                           // em relação à coxa
	V goela() const { return (raiz() * cranio()).ponto({ 0, -0.12, 0.62 }); }
	V garra(int i) const { i %= 4; return (raiz() * preso(ESPINHOS + i) * coxa(i) * canela(i)).ponto({ 0, -0.55, 0.45 }); }
	static constexpr int PONTAS = 9;
	V ponta(int i) const;                                // galhada, bigodes e cauda: de onde saem faíscas
	static Fera entre(const Fera& x, const Fera& y, double u);
};

/** o espaço das cenas finais, bem longe da arena */
enum class Espaco { nenhum, terra, lua, sol, noite };

class Cena
{
public:
	enum Qual { tempestade, aco, flash, meteoro, olhar_, tengai, purgatorio, pescoco, dragao, aviso, alvorada, sepulcro, agulha }; // alvorada: o do Mario transformado (CenaMario.cpp). sepulcro e agulha: os do Roveda, sem e com o capacete (CenaRoveda.cpp). // aco: o do Dedos transformado; pescoco: o dele sem transformação, com o rival nas últimas; aviso: o mesmo Dedos, com o rival ainda inteiro (Lutador::semEscolha escolhe). olhar_: o Ultimate do Boris sem transformação; não tem especial antes, já começa no final. tengai: o dele transformado. dragao: Oitavo Portão / Dragão Noturno do Marcão
	Cena(Partida& jogo, Lutador& a, Lutador& v);
	void passo(double dt);
	/** câmera lenta: quanto o tempo da cena anda agora, 1 = normal. Vale para tudo o que se mexe: Partida::quadro e ADKModo::Lutar multiplicam por ela */
	double ritmo() const { return acabou ? 1 : ritmoDe(qual, final, i, t); }
	static double ritmoDe(Qual q, bool f, int trecho, double hora);
	double real = 0, batidaEm = 0; // segundos de verdade desde que a cena abriu, com câmera lenta e paradas (Partida::quadro soma); e quando vem a explosão do especial, para a música
	double ritmoDaQueda() const { return final && qual == aco ? 1.6 : qual == tengai ? 1.35 : 1; } // no Fim do Mundo os prédios da praça caem mais depressa, para a cidade toda caber na cena
	bool vitimaFala = false; // só durante Cena::sofre
	/** a cena acabou e a luta volta */
	bool acabou = false;

	Partida& jogo; Lutador &a, &v; Qual qual = aco;
	int i = -1; double t = 0, relogio = 0, relogioAntes = 0, dado = 0, forcaUlt = 1; /** o que falta para a Ultimate somar ultDano, igual para todos */ double resto() const; void fere(double d); void arremata(); // relogio: segundos desde o começo do especial ou, depois da troca, do final; é o tempo das animações gravadas
	 bool final = false, matou = false;
	V dir, lado;
	struct { V pos, olha, posAntes, olhaAntes; double fov = 50, k = 8; bool corte = true; double rola = 0, rolaAntes = 0; } cam; // rola: a câmera tombada, em graus; o que está à esquerda da tela sobe

	/* só para a imagem */
	struct Feixe { bool ativo = false; V orig, dir; double comp = 0, larg = 0, t = 0; } rv, rv2, olhos; // olhos: a visão de calor, que vira dois feixes finos
	struct { bool fora = false, risca = false; double carga = 0; } espada[2];                          // pela posição (lado) do lutador
	struct Globo { bool ativo = false; V p; double r = 0; } esfera, esferaAntes;                       // a esfera do Raff: do tamanho da palma até maior que uma casa
	/** 0: a pedra do Tengai Shinsei; 1: o pedaço dela em que o Boris fica de pé no fim, plano em cima, a LAJE raios do meio; 2: na ilha, no lugar dele, o rochedo cravado no chão, com o alto a ROCHEDO raios do meio. calor: brasa das rachaduras, de 0 a 1; entrada: o ar queimando o lado que vai na frente, no rumo dela; cauda e longo: a força do rastro de fogo e o comprimento dele, em raios */
	static constexpr double LAJE = 0.22, ROCHEDO = 0.7; struct Astro { bool ativo = false; V p; double r = 1, giro = 0, calor = 1, entrada = 0, cauda = 0, longo = 7; V rumo{ 0, -1, 0 }; } meteoros[3], meteorosAntes[3];
	/** os estilhaços da batida, t segundos depois dela. No espaço saem voando para o lado n; no chão, saltam de um círculo de raio n.x em volta de p, do tamanho de n.y (1 = os da pedra de 300 m) */
	struct { bool ativo = false, noEspaco = false; V p, n; double t = 0; } cacos;
	/** a massa de energia do Raff: a esfera depois que começa a engolir planetas. forca: brilho e disco de coisas caindo nela, de 0 a 1 */
	struct Massa { bool ativo = false; V p; double r = 1, forca = 0; } massa, massaAntes;
	bool visivel[2] = { true, true };
	double nublado = 0, tNublado = 0;
	double luto = 0; V luzDe; // luto, de 0 a 1: o dia se fecha em nuvem cinza, a cor esfria e a luz vem de um lado só, de luzDe (rumo de onde ela chega; y para cima)
	/** a viagem até a beira do espaço: enquanto ativo, no lugar da arena se vê o mesmo céu da transformação do Soberano (M_Orbita). altura de 0 (debaixo das nuvens) a 1 (em órbita): é ela que anda, os dois ficam parados; sol: de que lado ele nasce */
	struct { bool ativo = false; double altura = 0, antes = 0, carga = 0, t = 0; V sol{ 0, -0.19, 0.98 }; } subida;
	double nuvens = -1; // o banco de nuvens em cima da arena: negativo, não tem; senão, o raio em km do buraco que ele abriu nelas
	V furo; // e onde esse buraco fica, em km a partir de quem luta (x, z); zero: bem no alto
	bool ceu = true, luzPropria = false; double sol = 2.6, luzCeu = 1.5;                               // luzPropria: a cena manda na luz em vez do céu
	/** luz que sobe do chão aberto: DKArena tinge com ela a névoa, o céu e a sombra. forca de 0 a 1 */
	struct { double forca = 0; V onde; std::string cor = "#ff3a0a"; } brasa;
	/** a Alvorada Escarlate, desenhada pelo DKFogo.cpp. petalas: cada corte deixa uma faixa de fogo atravessada no ar, de de até ate, dobrada para o lado de curva; flor: a força delas; solNasce: de 0 a 1, o sol de fogo em solOnde; lamina: até onde a espada cresce, em metros; fenda: o corte aberto no chão, ardendo */
	struct Petala { V de, ate, curva; double t = 0, fase = 0; }; std::vector<Petala> petalas; double flor = 0, solNasce = 0, solRaio = 6, lamina = 0, laminaAntes = 0, fenda = 0; V solOnde, solAntes, fendaDe, fendaAte;
	/** o ferro dos Ultimates do Roveda, desenhado pelo DKMetal.cpp. c: o meio do rival; pe: de onde os pedaços sobem; prende: as tiras em volta dele; sobe: as chapas saindo do chão; casca: elas se fechando na esfera de raio raio; lancas: as doze se formando; crava: quantas já entraram; aperta: a esfera amassada; abre: ela se desmanchando; agulha: a agulha tomando forma, com a ponta em ponta, comp metros e grossa de largura; quente: o ferro em brasa; flor: as pontas brotando em volta de florOnde; paira: os pedaços parados no ar em volta dele, na cena final; some: tudo voltando para a terra; boca: o poço por onde o ferro do fundo da Terra sobe; veio: até onde os veios derretidos já subiram, e seca: quanto deles já passou; esfria: a agulha endurecendo, de cima para baixo */
	static constexpr int LANCAS = 12; struct Ferro { bool ativo = false, grande = false; V c, pe, ponta, florOnde; double prende = 0, sobe = 0, casca = 0, raio = 2.3, lancas = 0, crava = 0, aperta = 0, abre = 0, giro = 0, agulha = 0, quente = 0, comp = 26, grossa = 3, flor = 0, florRaio = 10, paira = 0, some = 0, veio = 0, seca = 0, esfria = 0; V boca; } ferro, ferroAntes;
	Ruina ruina, ruinaAntes;
	Fera fera, feraAntes;
	Espaco espaco = Espaco::nenhum; V centro;
	struct { double t = 0, racha = 0, ex = 0, fogo = 0, raioF = 0, onda = 0, giro = 0.96, entra = 0, sai = 0, vaza = 0, golpe = 0, ar = 0; V eixo{ 0, 0, -1 }; } terra; // golpe: o clarão atrás da Terra ainda inteira; ar: a atmosfera se descolando; o raio do Dedos, na direção eixo. entra: o calor do ponto por onde ele entrou; sai: a força do que jorra do outro lado; vaza: a luz que escapa das rachaduras
	struct { double t = 0, brilho = 1, furo = 0, desde = 0, apaga = 0, giro = 0; V alvo{ 0, 0, 1 }; bool lua = false, clarao = false, sol = false; double racha = 0, ex = 0, fogo = 0, raioF = 0, raios = 0, verde = 0, tam = 1, bico = 0, poco = 0, suga = 0; V paraOnde{ 0, 0, -1 }; } astro; // racha, ex, fogo e raioF: a lua se partindo, como na terra; raios: clarão do último que caiu nela; suga: os pedaços da lua indo para a massa, 1 = todos; verde: a lua e o sol ardem na cor do Raff; tam: o sol encolhendo; bico: quanto ele estica para o lado da massa; poco e paraOnde: as estrelas escorrendo para aquele lado (33 = não sobrou nenhuma)
	struct Planeta { bool ativo = false, anel = false; Eixos e; double r = 70, luz = 0, giro = 0; V bola{ 0, 0, 1 }; double racha = 0, ex = 0, fogo = 0, raioF = 0, quebra = 0, suga = 0; } planeta, planetaAntes; // Marte ou, com anel, Saturno no sistema solar. e.y: o polo; bola e luz: de que lado a esfera do Raff o ilumina, e quanto; giro: quanto ele rodou; racha a raioF: ele se partindo, como na terra; quebra: o anel se desfazendo; suga: os pedaços indo para a massa, 1 = todos
	/** o sistema solar visto de longe, com as órbitas: cada planeta é puxado na sua hora. poco e puxa entortam as linhas das órbitas */
	static constexpr int MUNDOS = 6; struct Mundo { bool ativo = false; V p; double r = 1; } mundos[MUNDOS], mundosAntes[MUNDOS]; struct { bool ativo = false; double puxa = 0; V poco; } orbitas;
	/** o chão de Marte, com o meio em centro. gira: quanto o céu já rodou, em radianos; vel: a pressa dele; crava: as fendas que saem das mãos do Raff, de 0 a 1 */
	struct { bool ativo = false; double gira = 0, vel = 0, crava = 0; } marte;
	double some = 0, piso = 0;                                                                           // some: quanto quem apanha já se desintegrou, de 0 a 1; piso: a altura do chão em que os dois pisam
	enum FinalRaff { fSai, fLua, fObserva, fMarte, fChao, fGira, fConsome, fSistema, fSol, fGalaxia, fVazio };   // os trechos da Galáxia Apagada, na ordem
	static constexpr double ESTALA = 0.45; /** quando, em pQuebra, o pescoço quebra e a onda sonora nasce; e há quanto tempo foi, negativo se ainda não */ double doEstalo() const { return qual != pescoco || final || i < pQuebra || i > pEstrondo ? -1 : i == pQuebra ? t - ESTALA : duraQuebra() - ESTALA + t; } static double duraQuebra();
	enum Mata { pEmpurra, pCarga, pAvanca, pPrende, pQuebra, pEstrondo, pGrito };                       // os trechos do mata-leão; o final troca o último, pGrito, pelo mesmo grito e por ele de joelhos até a tela fechar
	enum Aviso { aSobe, aDecola, aFura, aBorda, aSolta, aDesce, aImpacto, aPaira };                      // os trechos do Último Aviso; PULA: quando ele sai do chão, em aDecola; PEGA: quando alcança o rival, em aDesce; CHEGA: quando os dois batem no chão, em aImpacto
	enum Ceus { tInvoca, tEspaco, tEntra, tCai, tSegura, tOlhos, tFogo, tBate, tContempla };            // os do Tengai Shinsei; quando ele decide a luta, o último é a cena final
	static constexpr double GUARDA_PURGATORIO = 0.45, GUARDA_ALVORADA = 0.6, GUARDA_CLIQUE = 2.1; // no último trecho do Mario: quando ele começa a guardar a katana, e quanto depois a guarda bate na boca da bainha (FDKGuarda::Solene)
	static constexpr double SACA = 0.47; /** o saque do Purgatório: segundos desde que a katana começa a sair da bainha; negativo: ele espera agachado, ou já corre, com a mão no cabo. 9 fora disso (FDKGuarda::Pronta e SaqueArmado) */ double doSaque() const { return qual != purgatorio || final || i < 4 || i > 5 ? 9 : i == 4 ? t - dura(4) - SACA : t - SACA; }
	static constexpr double PULA = 0.38, PEGA = 0.45, CHEGA = 0.42;
	enum FinalDedos { dRaio, dEntra, dAtravessa, dRacha, dExplode, dPaira };                           // e os do Fim do Mundo. De dEntra em diante é uma tomada só, sem corte: tomadaTerra
	struct { bool ativo = false; Eixos e; double t = 0, onda = 0, puxa = 0; } galaxia;                   // onda: até onde ela já se apagou, em metades do tamanho dela; puxa: quanto já escorreu para dentro da massa (2,3 = tudo)
	struct { int quem = -1; double tam = 0; } brilhoOlhos;
	int cartao = 0;                                                                                     // 1 = ULTIMATE, 2 = com o nome dele, 3 = resultado na tela
	/** onde as animações gravadas estão entre dois passos */
	double mostrador(double u) const { return relogioAntes + (relogio - relogioAntes) * u; }
	const char* nomeCena() const { return qual == aco ? "aco" : qual == flash ? "flash" : qual == meteoro ? "meteoro" : qual == olhar_ ? "olhar" : qual == tengai ? "tengai" : qual == purgatorio ? "purgatorio" : qual == pescoco ? "pescoco" : qual == dragao ? "dragao" : qual == aviso ? "aviso" : qual == alvorada ? "alvorada" : qual == sepulcro ? "sepulcro" : qual == agulha ? "agulha" : "tempestade"; }
	const char* nomeFinal() const { return qual == olhar_ ? "Olhar Negro" : qual == meteoro ? "Galáxia Apagada" : qual == aco ? "Fim do Mundo" : qual == flash ? "Último Pôr do Sol" : qual == purgatorio ? "Purgatório Carmesim" : qual == pescoco ? "Sem Escolha" : qual == dragao ? "Dragão do Oitavo Portão" : qual == alvorada ? "Alvorada Escarlate" : qual == sepulcro ? "Sepulcro de Ferro" : qual == agulha ? "Agulha do Mundo" : "Tengai Shinsei"; }
	/** alguma pedra tampa a câmera? */
	bool tampa(const Pedra& q) const;

	static constexpr double NUCLEO = 0.56; // o núcleo que fica aceso depois da explosão, em raios da Terra: tem de passar dos ombros do Dedos na tela
	static constexpr double RT = 60, RL = 8.5, RS = 55, GALAXIA = 110; // raios da Terra, da lua, do sol e metade da chapa da galáxia
	static constexpr double RLUA = 45, RMARTE = 70, SOLTA_GIRO = 1.3; // a lua e Marte do Raff, em tamanho de astro perto dele; e a hora em que ele larga o rival depois de girar
	static V longe() { return { 0, 3000, 0 }; }
	/** a Volta ao Mundo do Soberano, vista do espaço: por onde ele passa, k de 0 (sai da ilha) a 1 (chega nela), e o quanto a Terra está girada nesse instante */
	static V voltaNaTerra(double k); static constexpr double GIRO_VOLTA = 0.96;
private:
	/* ferramentas dos roteiros, com os nomes do original */
	double ale(double x, double y);
	bool sorte(double p);
	V solto(double r = 1) { return V{ ale(-r, r), ale(-r, r), ale(-r, r) }; }
	void prox();
	void fim();
	void ini();
	void quadro(double k, double dt);
	void olhar(Lutador& q, const V& d) { q.dir.set(d.x, 0, d.z); q.dir.normaliza(); }
	void viraLado() { lado = dir.cruz({ 0, 1, 0 }); }
	void acharEspaco(double d);
	void encara(double longe);
	void filma(const V& alvo, double frente, double l, double alto, double oy, double fov, double k, bool corte);
	void corta(bool sim = true) { if (sim) cam.corte = true; }
	void dano(double n);
	void bate(const V& p, double f, double gelo);
	struct Alvo { Pedra* q; double d; };
	std::vector<Alvo> pedrasNoCaminho(const V& p0, std::initializer_list<double> dist);
	/** na Praça Sete, a Fúria de Aço vara prédios no lugar das pedras, em três tomadas: ele entra no primeiro; sai de um, cruza a rua e entra em outro; e sai do último para dentro da praça.
	 *  p: de onde s metros são contados na direção dir. Na primeira é onde ele está; nas outras, a parede por onde sai. l: o lado da rua em que a câmera cabe */
	struct Varada { int entra = -1, sai = -1; V p, dir; double s = 0, l = 1; }; std::vector<Varada> varadas; int varou = 0;
	void escolherPredios(); void vararPredios();
	/** o raio do Fim do Mundo na praça: a frente da destruição, em metros a partir dele, e a cidade que ela alcança */
	double frente() const; void levarCidade(double alcance); V rua, doAlto; int torre = -1; V daTorre; /** o prédio que o meteoro derruba bem em cima da câmera, e de onde se vê; só cai quando o roteiro manda */ void escolherTorre();
	double dura(int trecho) const;
	void quebrarPerto(double raio);
	void limparPerto(const V& p, double raio);
	void maos(V& o, double frente);
	double raioOlhos(double comp, double larg);
	void apaga() { rv.ativo = rv2.ativo = olhos.ativo = esfera.ativo = false; a.pararRaio(); }
	void mostrar(Feixe& f, const V& o, const V& d, double comp, double larg, double tempo) { f = { true, o, d, comp, larg, tempo }; }
	void ceuFecha(double k, double tempo) { nublado = k; tNublado = tempo; }
	void corteEspada(bool risca, double carga) { auto& e = espada[a.lado]; e.fora = true; e.risca = risca; e.carga = carga; }
	/* efeitos */
	void tocar(const char* n) { jogo.saida.tocar(n); }
	void fala(const char* ev) { jogo.saida.fala(a.lado, ev); }
	/** a única hora em que quem apanha tem voz: fora daqui, Partida::mudo o cala a cena inteira */
	void sofre(const char* ev) { vitimaFala = true; jogo.saida.fala(v.lado, ev); vitimaFala = false; }
	void clarao(double k) { jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", k, 0); }
	/** o golpe que decide cada Ultimate, um só por cena */
	void quadroForte(const V& p) { jogo.saida.efeito(Fx::Quadro, p, {}, "#ffffff", 1, 0); }
	void tremor(double k) { jogo.tremor = std::fmax(jogo.tremor, k); }
	void impacto(const V& p, const std::string& cor, double f) { jogo.saida.efeito(Fx::Impacto, p, {}, cor, f, 0); tremor(0.08 + f * 0.2); }
	void onda(const V& p, const std::string& cor, double r, double dura) { jogo.saida.efeito(Fx::Onda, p, {}, cor, r, dura); }
	void explosao(const V& p, const std::string& cor, double r) { jogo.saida.efeito(Fx::Explosao, p, {}, cor, r, 0); tremor(std::fmin(1.0, r * 0.14)); }
	void po(const V& p, double f) { jogo.saida.efeito(Fx::Po, p, {}, "#b0906b", f, 0); }
	void sumico(const V& p, const std::string& cor) { jogo.saida.efeito(Fx::Sumico, p, {}, cor, 1, 0); }
	void pedra(const V& p, int n, double esp, double forca) { jogo.saida.lascas(p, n, esp, forca); }
	void marcar(const V& p, double r, const char* cor = "#6e4a2c") { jogo.saida.marcar(p, r, cor); }
	void corte(const V& p, const std::string& cor, double ang, double tam, double dura) { jogo.saida.corte(p, cor, ang, tam, dura); }
	void relampago(const V& p, const V& ate, const std::string& cor, double larg, double dura, double torto) { jogo.saida.relampago(p, ate, cor, larg, dura, torto); }
	void faiscas(const V& p, const std::string& cor, double raio, int n, double larg);
	void brilho(const V& p, const V& vel, const std::string& cor, double tam, double vida) { jogo.saida.brilho(p, vel, cor, tam, vida); }
	void poeira(const V& p, const V& vel, const char* cor, double tam, double vida, double cresce, double alfa) { jogo.saida.poeira(p, vel, cor, tam, vida, cresce, alfa); }
	/** raio de tempestade: o mesmo traçado estoura e pisca, com galhos; queima o chão onde bate e acende as nuvens */
	void raiao(const V& p, const V& ate_, double larg, double dura, const char* cor = nullptr) { jogo.saida.efeito(Fx::Raiao, p, ate_, cor ? cor : a.cfg.corRaio, larg, dura); }
	/** do alto das nuvens, um pouco de lado, até o ponto p */
	void caiRaio(const V& p, double larg, double dura, double torto = 11) { raiao({ p.x + ale(-torto, torto), 66, p.z + ale(-torto, torto) }, p, larg, dura); }
	/* chão aberto. Pedidos repetidos no mesmo lugar prolongam o efeito, mas estouram de novo: nunca a cada passo */
	void abre(const V& p, const V& q, const char* cor, double regiao);
	void guarda() { if (ruina.viva) { jogo.cicatrizar(ruina); ruina.viva = false; } } // o buraco passa a ser do cenário
	void assenta(double x) { ruina.fecha = x; ruina.calor = std::fmin(ruina.calor, 1 - x); ruina.acende = std::fmin(ruina.acende, 1 - x * 0.85); brasa.forca = std::fmin(brasa.forca, 1 - x); }
	V epicentro() const { V p = ruina.viva && qual != flash ? ruina.b : v.pos; p.y = 0; return p; }
	/** quem estava no buraco sai voando de de até ate, puxado para o ponto topo no meio do caminho; u de 0 a 1 */
	void voa(double u, const V& topo);
	void geiser(const V& p, double alt, double boca, const std::string& cor) { jogo.saida.efeito(Fx::Geiser, p, {}, cor, alt, boca); }
	void detritos(const V& p, const V& ate_, const std::string& cor, double tam, int quantos) { jogo.saida.efeito(Fx::Detritos, p, ate_, cor, tam, quantos); }
	void brasas(const V& p, const std::string& cor, double raio, int quantas) { jogo.saida.efeito(Fx::Brasas, p, {}, cor, raio, quantas); }
	void fumaceira(const V& p, double raio, double dura, const char* cor = "#4a3a30") { jogo.saida.efeito(Fx::Fumaceira, p, {}, cor, raio, dura); }
	void poRasteiro(const V& p, double raio, double dura, const char* cor = "#b0906b") { jogo.saida.efeito(Fx::PoRasteiro, p, {}, cor, raio, dura); }
	/* roteiros: ini_ e passo_ de cada cena */
	void iniTempestade(); void passoTempestade(double k, double dt);
	void iniAco(); void passoAco(double k, double dt);
	void iniFlash(); void passoFlash(double k, double dt);
	void iniMeteoro(); void passoMeteoro(double k, double dt); void orbita(bool sim);
	/** o próximo golpe decide a luta: o último trecho dá lugar à cena final */
	bool vaiAcabar() const;
	void iniTengai(); void passoTengai(double k, double dt);
	void iniPurgatorio(); void passoPurgatorio(double k, double dt);
	void iniAlvorada(); void passoAlvorada(double k, double dt);
	void iniSepulcro(); void passoSepulcro(double k, double dt);
	void iniAgulha(); void passoAgulha(double k, double dt); void fimDaAgulha(double T);
	void iniPescoco(); void passoPescoco(double k, double dt);
	void iniAviso(); void passoAviso(double k, double dt);
	void iniDragao(); void passoDragao(double k, double dt);
	bool pulouTrans = false;
	/** n línguas de fogo de tam metros em volta de p */
	void fogo(const V& p, double tam, int n_) { jogo.saida.efeito(Fx::FogoGolpe, p, {}, "#ff9a3c", std::fmin(2.0, tam), n_); }
	/** o chão em chamas em volta de c, entre dentro e fora metros; quantas fogueiras neste passo */
	void incendio(const V& c, double dentro, double fora, int quantas, double tam);
	/** o fogo que escorre do corpo do dragão */
	void ardeFera(int quantas, double tam);
	/** a sombra dos meteoros apaga o dia; s de 0 (tempestade da transformação) a 1 */
	void escurece(double s) { luzPropria = true; sol = 1.75 - 1.15 * s; luzCeu = 1.15 - 0.5 * s; ceuFecha(0.5 + 0.5 * s, relogio); }
	V doCentro(double frente, double l, double y) const { V p = p0; p.soma(dir, frente).soma(lado, l); p.y = y; return p; }
	/** mostra o planeta de longe, sem os lutadores, ou volta para o chão */
	void deLonge(bool sim);
	/** para que lado da Terra, vista do espaço, as pedras caem: o mesmo ponto de onde ela racha (Ferramentas/materiais/espaco.hlsl) */
	V ondeCai() const { const double c = std::cos(terra.giro), s = std::sin(terra.giro); return { -0.735913 * c + 0.662619 * s, -0.139173, 0.662619 * c + 0.735913 * s }; }
	void pedraEm(const V& p); void carrega(double cede, double treme); void naLaje(); V mirante() const; void chegaFim(); void contempla(double dt); /** a beira da onda de destruição, em metros a partir da queda */ void frenteDoMeteoro(double alcance, double dt); double tCidade = 0; int abreMuro = 0;
	/** a esfera depois que cresce: uma bola de plasma de raio r, em metros, maior do que a ilha. forca: o brilho e o disco de coisas caindo nela */
	void bolona(const V& p, double r, double forca) { massa = { true, p, r * (1 + 0.012 * std::sin(t * 11)), forca }; }
	/** a bolona em cima da mão dele, sem encostar no chão. Os raios vão da palma até ela, e o dia escurece debaixo dela */
	void segura(double r, double dt);
	/** a esfera de raio r flutuando em cima da mão direita */
	void naPalma(double r) { esfera = { true, a.corpo->mao(true) + V(0, 0.1 + r, 0), r }; }
	/* cenas finais */
	void iniFinal(); void passoFinal(double k, double dt);
	void estouro(double r1, double r2, double r3, const char* cor2, const char* marca);
	void aoEspaco(Espaco qualE);
	void mostrarAstro(Espaco qualE, const V& onde);
	void passoTerra(double dt, double racha, double ex);
	void fixa(double z, double x = 0);
	/** a câmera do Fim do Mundo no espaço, T segundos depois do corte: uma tomada só, da ilha em brasa até a Terra em pedaços */
	void tomadaTerra(double T);
	/** o que a massa arrancou cai nela em espiral; e poeira de Marte em volta de p */
	void espiral(double de_, double ate_, const char* cor2, int quantas); void poMarte(const V& p, double raio, int quantas, double sobe);
	void encerramento(double t1);

	/* o que um trecho deixa para o outro */
	double vozEm = -1; bool temVoz = true;
	V p0, alto, casa, chao, de, ate, d3, va, a1, alvoRaio, rOrig, rDir;
	int n = -1, ang = -99, ang2 = -99, longeE = -1, passoF = 0;
	double tick = 0, tickR = 0, y0 = 0, luz = 0; int vez = 0;
	bool som = false, berrou = false, bateu = false, foi = false, caiu = false, vira = false, forte = false, guardou = false, apagou = false;
	std::vector<Alvo> pedras;
};
}
