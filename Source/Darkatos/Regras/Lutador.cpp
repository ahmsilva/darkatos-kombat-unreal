// Tradução de src/lutador.js: movimento, golpes, energia e defesa. As contas seguem a ordem do original de propósito.
#include "Cena.h"
#include "Rocha.h"
#include <algorithm>

namespace dk
{
namespace
{
V a, b; // vetores de rascunho, os mesmos do original
const V UP(0, 1, 0);
char letra(double z, bool pe) { return (pe ? "bcu" : "tsf")[static_cast<int>(z) + 1]; } // comando do combo: baixo, parado ou cima + soco ou chute
double amort(double k, double dt) { return 1 - expo(-k * dt); }
double nivelZ(double z) { return z > 0.5 ? 1 : z < -0.5 ? -1 : 0; }
bool e(Est x, std::initializer_list<Est> L) { for (Est y : L) if (x == y) return true; return false; }

struct Proximo { No no; const No* lugar = nullptr; char c = 0; }; // lugar: na árvore; sem ele, vale `no`
/** próximo golpe; no = onde o combo está (nulo = começo), n = golpes já dados - 1 */
bool proximoGolpe(const Estilo& E, const No* no, char c, bool noAr, int n, Proximo& p)
{
	const No* r = no ? no : noAr ? &E.voo : &E.chao; const char base = c == 's' || c == 'f' || c == 't' ? 's' : c == 'c' || c == 'u' || c == 'b' ? 'c' : 0;
	auto i = r->f.find(c); if (i != r->f.end()) { p.lugar = &i->second; p.c = c; return true; }
	if (no && no->golpe && no->golpe->lanca) return false;
	if (no && (c == 'k' || n >= 1)) { auto f = E.fim.find(c); if (f != E.fim.end()) { p.no.golpe = f->second; auto nm = E.nomes.find(c); p.no.nome = nm != E.nomes.end() ? nm->second : ""; p.c = c; return true; } }
	if (!base) return false;
	i = r->f.find(base); if (i != r->f.end()) { p.lugar = &i->second; p.c = base; return true; }
	if (!no) return false;
	p.no.golpe = n >= 3 ? E.fecha.at(base) : E.solto.at(base)[n % 3]; p.c = base; return true;
}
}

const char* nome(Est x)
{
	static const char* N[] = { "livre", "ataque", "segurando", "especial", "cine", "percepcao", "bola", "trovao", "metralha", "agarrar", "agarrando", "preso", "onda", "defesa", "ki", "raio", "laser", "atingido", "arremessado", "caido", "sopro", "congelado", "vitoria", "espera", "transformando", "puxar", "negras", "chidori", "palma", "volta", "roda", "mare", "tigre", "enxame", "lanca", "algema" };
	return N[static_cast<int>(x)];
}

Lutador::Lutador(const Ficha& c, Corpo* corpo_, Partida& jogo_, int lado_) : cfg(c), corpo(corpo_), jogo(jogo_), lado(lado_) { reset(V()); }
const Estilo& Lutador::estilo() const { if (lendario()) if (const auto i = jogo.D.estilos.find("lendario"); i != jogo.D.estilos.end()) return i->second; return jogo.D.estilos.at(cfg.golpes); }
/** o ataque especial só sai uma vez por round (no Treino, à vontade) */
/** o Dedos sem transformação só quebra o pescoço de quem já está nas últimas, ou de quem o golpe mataria de qualquer jeito; fora disso o Ultimate dele é o Último Aviso. falta: o dano que ainda vem antes de a cena abrir */
bool Lutador::semEscolha(double falta) const { return alvo->vida - falta <= std::fmax(jogo.R.escolhaVida * alvo->cfg.vida, jogo.R.ultDano * multDano + 1); }
bool Lutador::temEspecial() const { return !cfg.especial.empty() && (jogo.treino || !usouEsp); }
void Lutador::fx(Fx f, const V& p, double tam, double outro, const char* cor, const V& ate) { jogo.saida.efeito(f, p, ate, cor ? cor : cfg.cor, tam, outro); }
void Lutador::tremor(double k) { jogo.tremor = std::fmax(jogo.tremor, k); }

void Lutador::reset(const V& p)
{
	const Regras& R = jogo.R;
	pos = p; piso = 0; tVarou = tEsmagado = tVidro = -9; vara = {}; vel = V(); vida = vidaFantasma = cfg.vida; ki = R.kiInicial; hab = R.habInicial;
	janelaS = cdS = passo = cdPasso = dragao = tSeg = 0; altGuarda = 0;
	estado = Est::livre; t = 0; golpe = nullptr; n = 0; buffer = 0; no = nullptr; cmd.clear(); zPreso = 0; segura = 0;
	cdKi = janela = cdJanela = invul = 0; perseg = 0; maoAlt = dashing = false; tRajada = 9; brilhoHit = 0;
	comboTomado = 0; tCombo = tKi = 0; pararRaio(); cargaL = 1; recarga = false; negou = 0; sopro.reset(); palma.reset(); brasas.clear(); ferros.clear(); voo = V(); cdGelo = 0; congelouAgora = false; quicou = false; chute = 0; mexe = V();
	cdCasca = arrasto = ergueu = tGelo = 0; joga = {}; caca = {}; cdEscapa = 0; nEscapa = 0; tJogado = -9; furioso = false;
	subiu = false; ultimoCombo.clear(); pulos = passosAr = botes = 0; tPulo = tForca = altoQueda = cdQueda = trava = abatido = cdAbate = 0; tPulou = tQueda = 9; mergulha = correuAr = emBote = false;
	tSolta = 9; concentrou = 0; concentra = false; usouEsp = avisouVida = false; fuga = nBate = 0; tTrans = cdPuxa = cdNegras = fogoNegro = tFogo = carvao = 0; nCorrente = 0; portao = 0; casca = couraca(); puxando = false; castigo = cravo = 0; cravou = naPedra = oitavo = false; stats = {}; guardar();
}

bool Lutador::gente() const { return !jogo.op.demo && (lado == 0 || jogo.op.dois); }
bool Lutador::olhoLivre() const { return jogo.op.camLivre && gente(); }
bool Lutador::cai() const { return semAsas(); }
void Lutador::virar(const V& r, double k)
{
	const double era = std::atan2(dir.x, dir.z), falta = std::atan2(r.x, r.z) - era, g = era + std::atan2(std::sin(falta), std::cos(falta)) * k; dir.set(std::sin(g), 0, std::cos(g));
}
void Lutador::mirar(double dt, double rapidez)
{
	d3 = alvo->pos - pos; dist = d3.tam(); if (dist == 0) dist = 0.001; temDist = true;
	a.set(d3.x, 0, d3.z); const double h = a.tam();
	if (h > 0.7 && olhoLivre()) virar(a * (1 / h), amort(std::fmax(rapidez, 24.0), dt)); // com a câmera livre ele pode estar de costas
	else if (h > 0.7) { a *= 1 / h; dir.rumo(a, amort(rapidez, dt)); if (dir.tam2() < 0.01) dir = a; dir.normaliza(); }
	d3 *= 1 / dist;
}

void Lutador::atualizar(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; t += estado == Est::ataque ? dt * cfg.ritmo : dt; Lutador& o = *alvo; // cada um bate no seu ritmo: o relógio do golpe é que anda mais depressa ou mais devagar
	cdKi -= dt; janela -= dt; cdJanela -= dt; invul -= dt; tRajada += dt; tDesvio += dt; brilhoHit -= dt; tCombo -= dt;
	if (tCombo <= 0) comboTomado = 0;
	if (comboTomado == 0) { castigo = 0; cravou = false; nEscapa = 0; } cdEscapa -= dt;
	if (estado != Est::atingido) cravo = 0;
	if (o.comboTomado == 0) subiu = false;
	vidaFantasma += (vida - vidaFantasma) * amort(tCombo > 0 ? 0 : 4, dt);
	if (!derrotado()) ki = std::fmin(R.ki, ki + R.kiNatural * dt);
	if (transformado()) { cdPuxa -= dt; cdNegras -= dt; if (derrotado() && !cfg.soberano && !cfg.lendario) { tTrans = 0; portao = 0; } } // o Soberano e o Lendário caem com o corpo que está
	if (transformado() && !derrotado() && jogo.fase == Fase::luta && !e(estado, { Est::transformando, Est::cine, Est::volta })) // o tempo só corre na luta, e a forma nunca some no meio de um golpe
	{
		tTrans = std::fmax(1e-3, tTrans - dt); if (tTrans <= 1e-3 && e(estado, { Est::livre, Est::defesa, Est::ki, Est::percepcao })) destransformar();
	}
	if (fogoNegro > 0) queimar(dt);
	if (!derrotado() && !e(estado, { Est::espera, Est::transformando })) ganharHab(dt / R.habTempo);
	if (!laser && cargaL < 1) { cargaL = std::fmin(1.0, cargaL + dt / R.laserDescanso); if (cargaL >= 1) { recarga = false; if (jogo.fase == Fase::luta) jogo.saida.tocar("pronto"); } }
	negou -= dt; janelaS -= dt; cdS -= dt; passo -= dt; cdPasso -= dt; dragao -= dt; if (estado != Est::livre) passo = dragao = 0;
	const bool vinhaDash = dashing && passo <= 0; dashing = passeia = false; aura = 0; cdGelo -= dt;
	if (congelouAgora && estado != Est::congelado) quebrarGelo();
	if (palma && palma->solta) levarPalma(dt);
	if (!brasas.empty()) levarBrasas(dt);
	if (!ferros.empty()) levarFerros(dt);
	tPulou += dt; tQueda += dt; cdQueda -= dt; trava -= dt; cdAbate -= dt; tPulo = it.subirP ? 0.16 : tPulo - dt; tForca = estado == Est::ki ? (t > 0.6 ? 0.7 : 0) : tForca - dt;
	if (!noAr()) pulos = passosAr = botes = 0;
	if (estado != Est::livre) mergulha = emBote = false;
	if (abatido > 0 && e(estado, { Est::livre, Est::ataque, Est::defesa, Est::ki, Est::segurando, Est::percepcao, Est::bola, Est::raio, Est::laser }) && (abatido -= dt) <= 0) { jogo.saida.tocar("pronto"); fx(Fx::Onda, meio(), 2.4, 0.3, "#ffffff"); } // só conta com ele no controle do corpo
	const double vyAntes = vel.y;
	tSolta += dt; if (concentra && estado != Est::ki) largarConcentracao();
	if (casca < couraca() && (cdCasca -= dt) <= 0) casca = couraca();
	if (cfg.chamas && !furioso && !transformado() && vida < cfg.vida * R.furiaVida && !derrotado() && jogo.fase == Fase::luta && e(estado, { Est::livre, Est::defesa })) enfurecer();
	else if (furioso && vida > cfg.vida * 0.7) furioso = false; // no Treino a vida volta a encher
	const bool solto = e(estado, { Est::livre, Est::ataque, Est::defesa, Est::ki, Est::segurando, Est::raio, Est::percepcao, Est::bola, Est::especial, Est::metralha, Est::agarrar, Est::transformando, Est::puxar, Est::negras, Est::chidori, Est::palma, Est::volta, Est::roda, Est::mare, Est::tigre, Est::enxame, Est::lanca, Est::algema });
	if (solto && estado != Est::raio && !(olhoLivre() && estado == Est::livre)) mirar(dt); else { d3 = o.pos - pos; dist = d3.tam(); if (dist == 0) dist = 0.001; temDist = true; d3 *= 1 / dist; }
	if (it.defesaP && cdJanela <= 0) { janela = R.desvioJanela; cdJanela = 0.55; }
	const bool ataca = it.socoP || it.chuteP;

	switch (estado)
	{
	case Est::livre:
		if (olhoLivre() && (ataca || it.kiP || it.raioP || it.esp2P || it.ultP || it.sumirP)) mirar(1, 99); // a câmera é livre, mas o golpe continua indo no rival
		if (tecnica(it)) break;
		if (ataca)
		{
			if (podePerseguir()) perseguir(!it.socoP);
			else if (it.socoP && cfg.investida && vinhaDash && dist > 3.5) { atacar(0, prepara(jogo.D.investida, [](Golpe& f) { f.quadro = true; })); romper(); } // soco voador
			else atacar(0, nullptr, &it);
			break;
		}
		if (it.defesa) { muda(Est::defesa); break; }
		if (it.percep && ki > 6) { muda(Est::percepcao); break; }
		if (it.carregar && ki < R.ki && dragao <= 0) { muda(Est::ki); break; }
		if (it.kiP && cdKi <= 0 && ki >= R.rajadaKi) rajada();
		tSeg = it.ki ? tSeg + dt : 0;
		if (cfg.metralha) { if (tSeg > 0.2 && ki >= R.metralhaKi * 3) { tSeg = 0; muda(Est::metralha); jogo.saida.fala(lado, "rajadas"); break; } }
		else if (cfg.olhos) { if (tSeg > 0.2 && tSeg - dt <= 0.2) { if (!recarga && ki >= R.laserMin) { tSeg = 0; iniciarLaser(); break; } negou = 0.4; jogo.saida.tocar("falhou"); } }
		else if (cfg.chamas) { if (tSeg > 0.24 && ki >= R.rodaKi) { tSeg = 0; girarRoda(); break; } }
		else if (cfg.metal) { if (tSeg > 0.22 && ki >= R.bolaKi / maxEnxame()) { tSeg = 0; abrirEnxame(); break; } }
		else if (tSeg > 0.28 && ki >= R.bolaKi) { tSeg = 0; muda(Est::bola); jogo.saida.tocar("ki"); break; }
		aura = mover(dt, it); break;
	case Est::ataque:
	{
		const Golpe g = *golpe; const bool eraForte = golpe == &forteG;
		if (it.sumirP && sumirAtacar()) break;
		if (gente() && (it.defesaP || it.dashP) && (caca.ativo ? !caca.some : acertou && conectou)) { largarCombo(it); break; } // quem bate também pode parar no meio
		if (caca.ativo) { atualizarCacada(dt, it); break; }
		lerCombo(it);
		segura = it.soco || it.chute ? segura + dt : 0;
		bool indo = false; const double perto = !g.esp && !g.membro.empty() && g.membro.rfind("foot", 0) != 0 && g.efeito.empty() ? 1.12 : g.efeito == "metal" ? 3.9 : 1.3; // punho, cotovelo, joelho e testa são mais curtos do que a perna e a espada: ele entra mais. Com o ferro, o Roveda bate de longe
		if (!acertou && t < g.bate && dist > perto + 0.25 && dist < (g.alcance ? 30 : subiu ? 13 : cfg.avanco) && aprox < (g.alcance ? g.alcance : 0.32))
		{
			indo = true; aprox += dt; t = std::fmin(t, 0.03); vel = d3; vel *= std::fmin(58.0, (dist - perto) / dt); aura = 0.4;
		}
		else if (t < g.bate) vel *= 1 - amort(18, dt);
		else vel *= 1 - amort(9, dt);
		if (semAsas() && noAr() && !indo && !conectou && o.comboTomado == 0 && vyAntes < 1) vel.y = std::fmax(-24.0, std::fmin(vel.y, vyAntes - 16 * dt)); // bater no vento não segura ninguém no ar
		if (g.agarra && !acertou && t >= g.bate) // não é pancada: fecha a mão no pescoço dele. Se ele escapou, este fica exposto até o fim do golpe
		{
			if (agarrarNoCombo() || estado != Est::ataque) break;
			acertou = vazio = true; conectou = false; nCorrente = 0; jogo.saida.tocar("vento");
		}
		if (!acertou && t >= g.bate + toque * g.passo * (g.dur - g.bate))
		{
			const bool fecha = ++toque >= g.vezes; if (fecha) acertou = true; // os toques do meio só batem; quem arremessa é o último
			if (dist < (g.efeito == "metal" ? 5.2 : 2.5))
			{
				ondeBate = o.meio(); Pancada h; h.dano = g.dano * braco() / g.vezes; h.dir = d3; h.tipo = g.lanca && fecha ? Tipo::forte : Tipo::leve; h.lanca = fecha ? g.lanca : 0; h.quebra = g.carga > 0.75; h.altura = fecha ? g.altura : 0; h.golpe = true; h.de = this; h.temN = true; h.n = n;
				const Deu r = o.receber(h); conectou = r == Deu::acertou || r == Deu::defendeu;
				if (!g.efeito.empty() && conectou) efeitoGolpe(g, r == Deu::defendeu, fecha);
				if (r != Deu::acertou) nCorrente = 0; // golpes físicos normais nunca disparam raios/fogo do céu
				if (r == Deu::acertou && semAsas()) pulos = passosAr = botes = 0; // acertou: ganha o ar de volta
				if (r == Deu::acertou && !h.lanca) vel.soma(d3, fecha ? 5 : 8); // o corpo entra junto com o golpe
				if (r == Deu::acertou && no && !no->nome.empty() && h.lanca)
				{
					jogo.combo(this, no->nome); if (no->nome != ultimoCombo) ganharHab(R.comboNovo); // variar os combos rende losango
					ultimoCombo = no->nome;
				}
			}
			else { conectou = false; nCorrente = 0; if (!fecha || !jogo.socarParede(*this, g.lanca > 0)) jogo.saida.tocar("vento"); }
			vazio = !conectou;
		}
		// pegou e o próximo botão já veio: emenda antes de o braço voltar. O 'tarde' espera a direção que vem logo depois do botão
		if (acertou && conectou && buffer && !eraForte && !g.lanca && t < g.dur && t >= g.bate + (g.dur - g.bate) * std::fmax(cfg.emenda, (g.vezes - 1) * g.passo + 0.12) && (tarde <= 0 || (buffer != 's' && buffer != 'c')))
		{
			if (seguirCombo()) break; buffer = 0;
		}
		if (t >= g.dur + (vazio ? cfg.errou : 0))
		{
			if (conectou && !g.lanca && segura > 0.22) { muda(Est::segurando); jogo.saida.tocar(somEnergia()); }
			else if (!conectou && segura > 0.3) { muda(Est::segurando); jogo.saida.tocar(somEnergia()); }
			else if (buffer && !eraForte && seguirCombo()) break;
			else if (buffer && conectou && !eraForte && g.altura > 0 && subirAtras()) break;
			else if (buffer && std::string("sftcub").find(buffer) != std::string::npos && podePerseguir()) perseguir(pe);
			else muda(Est::livre);
		}
		break;
	}
	case Est::segurando:
		aura = 0.5 + t * 0.5; vel *= 1 - amort(8, dt);
		if (!(it.soco || it.chute) || t > 1)
		{
			const double c = std::fmin(1.0, t / 0.8); const int alt = static_cast<int>(nivelZ(it.z)); // cima = golpe alto, baixo = golpe baixo
			const Golpe* g = (pe ? estilo().forteC : estilo().forte).at(alt);
			atacar(0, prepara(*g, [&](Golpe& f) { f.bate = 0.16; f.dur = 0.62; f.sobe = alt >= 0; f.altura = alt; f.carga = c; f.dano = 45 + 55 * c; f.lanca = 40 * (0.7 + 0.5 * c); f.quadro = c > 0.95; }));
		}
		break;
	case Est::especial: // carrega, avança e, se acertar, começa a cena
		aura = 1;
		if (t < 0.8) { emanar(1); vel *= 1 - amort(10, dt); tremor(t * 0.3); break; }
		if (!soltou) { soltou = true; jogo.saida.tocar("barreira_forte"); fx(Fx::Onda, meio(), 6, 0.4, "#ffffff"); fx(Fx::Po, pos, 4); }
		dashing = true; invul = std::fmax(invul, 0.05); b = d3; b *= 82; vel.rumo(b, amort(20, dt)); mexe.set(0, 0, 40);
		if (dist < 2.4)
		{
			vel *= 0.1; Pancada h; h.poder = true; h.dano = 15; h.dir = d3; h.golpe = true; h.de = this; const Deu r = o.receber(h); muda(Est::livre);
			if (r == Deu::acertou && !o.derrotado()) jogo.iniciarCena(this, &o);
			else if (r == Deu::defendeu) // a cena não acontece, mas a força do Ultimate ainda passa pela guarda
			{
				const double d = std::fmax(0.0, R.ultDano * (transformado() ? R.transEspecial : 1) - 15) * R.defesaPassa * multDano; o.vida = std::fmax(1.0, o.vida - d); stats.dano += d; fx(Fx::Explosao, o.meio(), 2.4, 0, cfg.corRaio.c_str()); jogo.saida.tocar("explosao"); tremor(0.8); jogo.congelar(0.1); jogo.saida.aviso(o.lado, "BLOQUEOU!"); o.vel = d3; o.vel *= 26; vel = d3; vel *= -8; }
			break;
		}
		if (t > 1.75) muda(Est::livre);
		break;
	case Est::cine: return;
	case Est::percepcao: // desvia sozinho de socos e rajadas enquanto houver ki
		aura = 0.25; { const double vy = vel.y; vel *= 1 - amort(10, dt); despencar(dt, vy); } ki = std::fmax(0.0, ki - R.percepKi * dt);
		if (it.defesaP) muda(Est::defesa);
		else if (!it.percep || ki <= 0) { muda(Est::livre); if (ataca) atacar(0, nullptr, &it); }
		else if (ataca) atacar(0, nullptr, &it);
		break;
	case Est::bola: // rajada segurada (bola de ki carregada)
	{
		const V de = bocaKi(); const double c = std::fmin(1.0, t / (cfg.esfera ? 1.25 : 0.7)), rapida = cfg.esfera ? R.esferaVel : R.bolaVel; aura = cfg.esfera ? 0.5 + 0.4 * c : 0.5; if ((cfg.fogo || cfg.chamas || cfg.esfera) && c > 0.95) tremor(0.1);
		if (cfg.esfera) // continua vindo para cima do rival, sem pressa, enquanto a esfera cresce
		{
			const V f = frente(); b = f.cruz(UP); b *= it.x; b.soma(f, it.z); if (b.tam() > 1) b.normaliza();
			b *= R.esferaAndar; b.y = ((it.subir ? 1 : 0) - (it.descer ? 1 : 0)) * R.esferaAndar; vel.rumo(b, amort(8, dt)); if ((tKi -= dt) <= 0) { tKi = 0.3; jogo.saida.tocar("ki"); }
		}
		else vel *= 1 - amort(8, dt);
		if (it.defesaP) muda(Est::defesa);
		else if (!it.ki || t > (cfg.esfera ? R.esferaDur : cfg.fogo || cfg.chamas ? 1.6 : 1.1))
		{
			ki -= R.bolaKi; tRajada = 0; jogo.saida.tocar(cfg.chamas ? "brasa_tiro_forte" : cfg.fogo ? "fogao" : "raio"); grande = true; jogo.saida.fala(lado, "rajadas");
			a = o.meio(); a.soma(o.vel, dist / rapida * 0.5); a -= de; a.normaliza(); jogo.projetil(this, de, a * rapida, 0.5 + c * (lendario() ? 1.9 : cfg.esfera ? 1.1 : 1)); cdKi = 0.35; muda(Est::livre);
		}
		break;
	}
	case Est::trovao: atualizarTrovao(dt); aura = 0.8; break;
	case Est::chidori: atualizarChidori(dt); aura = 0; break; // toda a energia está na mão
	case Est::metralha: // ki segurado: uma rajada atrás da outra
		aura = 0.55; vel *= 1 - amort(5, dt); if (it.defesaP) { muda(Est::defesa); break; }
		if (cdKi <= 0 && ki >= R.metralhaKi) rajada(true);
		if (!it.ki || ki < R.metralhaKi || t > R.metralhaDur) { cdKi = 0.3; tSeg = -0.4; muda(Est::livre); }
		break;
	case Est::agarrar: // avança para pegar o rival; passa pela defesa
		aura = 0.6; if (t < 0.13) { vel *= 1 - amort(14, dt); break; }
		dashing = true; b = d3; b *= dist < 1.6 ? 4 : R.agarraVel; vel.rumo(b, amort(18, dt));
		if (dist < 1.75)
		{
			embalo = std::fmin(9.0, std::fmax(0.0, vel.ponto(dir))); vel = V();
			if (o.serAgarrado(this)) { muda(Est::agarrando); nBate = 0; arrasto = 0; joga.ativo = false; if (lendario()) ergueu = pos.y; jogo.saida.tocar("punho_forte"); fx(Fx::Impacto, V(o.pos.x, o.pos.y + o.cfg.altura * 0.84, o.pos.z), 0.5); if (!o.noAr()) fx(Fx::Po, o.pos, 1.2); tremor(0.35); jogo.congelar(0.08); jogo.saida.fala(lado, "habilidade_acerto"); }
			else if (estado == Est::agarrar) muda(Est::livre);
			break;
		}
		if (t > R.agarraDur) { vel *= 0.3; muda(Est::livre); }
		break;
	case Est::agarrando: if (joga.ativo) { atualizarArremesso(dt, it); aura = 0.4; } else if (lendario()) { atualizarMartelo(dt); aura = 1; } else if (cfg.arrasta) { atualizarArrasto(dt); aura = 0.8; } else { atualizarAgarrao(dt); aura = 0.4; } break;
	case Est::preso:
		vel = V(); tCombo = std::fmax(tCombo, 0.5); if (o.estado != Est::agarrando) { muda(Est::livre); break; }
		if (it.vingaP && hab >= R.vingaCusto) { o.invul = 0; vingar(); break; }
		if (ataca || it.dashP || it.defesaP) fuga++; // apertar botões depressa escapa
		if (fuga >= (o.joga.ativo ? JOGA_FUGA : R.agarraFuga) && o.t < 0.95)
		{
			invul = 0.4; muda(Est::livre); o.invul = 0; o.atordoado = 0.45; o.vel = o.dir; o.vel *= -9; o.muda(Est::atingido); o.nReacao++;
			jogo.saida.aviso(lado, "ESCAPOU!"); fx(Fx::Onda, meio(), 2.5, 0.3, "#ffffff"); jogo.saida.tocar("contra");
		}
		break;
	case Est::onda:
		aura = 1; vel *= 1 - amort(12, dt); if (t > 0.28 && !soltou) { soltou = true; estourar(R.ondaRaio, R.ondaDano); }
		if (t > 0.7) muda(Est::livre);
		break;
	case Est::defesa:
		{ const double vy = vel.y; vel *= 1 - amort(9, dt); despencar(dt, vy); } altGuarda = static_cast<int>(nivelZ(it.z));
		if (it.raioP && soltarRaioOuChamas()) break; if (!it.defesa && t > 0.12) muda(Est::livre);
		break;
	case Est::ki:
		aura = 1; { const double vy = vel.y; vel *= 1 - amort(8, dt); despencar(dt, vy); } ki = std::fmin(R.ki, ki + R.kiCarga * cfg.energia * dt); emanar(0.35 + ki / R.ki * 0.65);
		if (cfg.metal) tremor(0.02 + 0.04 * ki / R.ki); /* o campo dele é próprio: o ferro miúdo sobe do chão (DKMetal) */ else if (!cfg.usaKi) concentrar(); else if (cfg.explode) explodirKi(dt);
		if ((tKi -= dt) <= 0) { tKi = 0.26; jogo.saida.tocar(somEnergia()); if (t > 0.3) jogo.saida.fala(lado, "ki"); }
		if (tecnica(it)) break;
		if (it.defesaP) muda(Est::defesa); else if (ataca) atacar(0, nullptr, &it); else if (!it.carregar || ki >= R.ki) muda(Est::livre);
		break;
	case Est::raio: aura = raio && raio->fogo ? 0.45 : 0.9; atualizarRaio(dt); break;
	case Est::laser: aura = 0.35; atualizarLaser(dt, it); break;
	case Est::atingido:
		vel *= 1 - amort(6, dt); if (it.vingaP && hab >= R.vingaCusto) { vingar(); break; }
		if (escapar(it)) break;
		if (it.socoP && it.z > 0.5 && cdS <= 0) { janelaS = R.superJanela; cdS = 0.5; }
		if (cravo > 0) vel = V(); // a pedra o segura
		if (t > atordoado) { if (cravo > 0) { cravo = 0; o.perseg = 0; invul = std::fmax(invul, 0.15); } muda(Est::livre); }
		break;
	case Est::arremessado:
		if (escapar(it)) break;
		voarLonge(dt, it);
		if (estado == Est::arremessado && t > 0.2 && hipo(vel.x, vel.z) > 2) { a.set(-vel.x, 0, -vel.z).normaliza(); dir.rumo(a, amort(20, dt)).normaliza(); }
		break;
	case Est::caido: vel *= 1 - amort(9, dt); pos.y = std::fmax(piso, pos.y - (naPedra ? 6 : 12) * dt); if (!derrotado() && t > 0.95) { invul = 0.6; muda(Est::livre); } break;
	case Est::sopro: atualizarSopro(dt); break;
	case Est::palma: atualizarPalma(dt); break;
	case Est::volta: atualizarVolta(dt); break;
	case Est::roda: atualizarRoda(dt, it); break;
	case Est::mare: atualizarMare(dt); break;
	case Est::tigre: atualizarTigre(dt); break;
	case Est::enxame: atualizarEnxame(dt, it); break;
	case Est::lanca: atualizarLanca(dt); break;
	case Est::algema: atualizarAlgema(dt, it); break;
	case Est::transformando: if (cfg.soberano) { ascender(dt, it); break; } if (cfg.lendario) { despertar(dt, it); break; } if (cfg.chamas) { acenderSol(dt, it); break; } if (cfg.metal) { vestirCapacete(dt, it); break; } // olhos fechados, sangue, um olho de cada vez e a explosão; não dá para interromper. O rival fica parado no tempo até transRaio
	if (cfg.portoes)
	{
		vel = V(); invul = std::fmax(invul, 0.05); aura = 1; emanar(1);
		if (t < 1.05) { tremor(0.06 + 0.14 * t); break; }
		if (!soltou)
		{
			soltou = true; portao = std::min(2, portao + 1); tTrans = R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0;
			if (portao >= 2 && !oitavo) { oitavo = true; usouEsp = false; } // uma vez por round: ao abrir o 8º Portão, libera o Especial Supremo Gai Noturno!
			const V p = meio(); const char* cr = portao >= 2 ? "#ff2414" : cfg.corRaio.c_str();
			jogo.saida.efeito(Fx::Clarao, {}, {}, portao >= 2 ? "#ff6644" : "#66c8ff", 0.85, 0);
			fx(Fx::Onda, p, 7.5, 0.45, cr);
			if (!noAr()) { fx(Fx::Po, pos, 4.5); fx(Fx::Pedra, pos, 0.9, 14); fx(Fx::Marca, pos, 2.8); }
			jogo.saida.tocar("barreira_forte"); jogo.saida.tocar("explosao");
			jogo.saida.aviso(lado, portao >= 2 ? "8º PORTÃO: PORTÃO DA MORTE!" : "6º PORTÃO: PORTÃO DA VISÃO!"); jogo.saida.fala(lado, portao >= 2 ? "portao8" : "portao6");
			tremor(1); estourar(R.ondaRaio * 1.15, R.ondaDano * 0.45);
		}
		if (t > 1.75) { invul = 0.35; muda(Est::livre); }
		break;
	}
	{
		const auto passou = [&](double q) { return t >= q && t - dt < q; }; vel = V(); invul = std::fmax(invul, 0.05);
		if (it.defesaP && t > 0.4 && t < R.transRaio - 0.1) t = R.transRaio; // a defesa pula a cena
		if (t < R.transRaio)
		{
			if (passou(R.transOlhoD)) { jogo.saida.tocar("sharingan"); jogo.saida.tocar("tremor"); tremor(0.10); }
			if (passou(R.transOlhoE)) { jogo.saida.tocar("rinnegan"); jogo.saida.tocar("tremor"); tremor(0.10); }
			if (passou(R.transDois)) { jogo.saida.tocar("eletrico"); }
			if (t > R.transDois) tremor(0.02 + 0.08 * (t - R.transDois) / (R.transRaio - R.transDois));
			break;
		}
		aura = 1; emanar(1);
		if (!soltou)
		{
			soltou = true; tTrans = R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0; const V p = meio(); const char* cr = cfg.corRaio.c_str();
			for (int i = 0; i < 3; i++) fx(Fx::Raiao, V(p.x + (i - 1) * 9, p.y + 55, p.z + (i % 2 ? 7 : -5)), i ? 0.16 : 0.45, 0.5, i == 1 ? "#ffffff" : cr, i == 1 ? p : V(p.x, pos.y, p.z));
			jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.9, 0); if (!noAr()) { fx(Fx::Po, pos, 4); fx(Fx::Pedra, pos, 0.9, 14); fx(Fx::Marca, pos, 2.6); }
			jogo.saida.tocar("relampago_forte"); jogo.saida.tocar("barreira_forte"); jogo.saida.aviso(lado, maiusculas(cfg.transforma) + "!"); jogo.saida.fala(lado, "transforma"); tremor(1); estourar(R.ondaRaio, R.ondaDano * 0.4);
		}
		if (t > R.transPrep) { invul = 0.3; muda(Est::livre); }
		break;
	}
	case Est::puxar: atualizarPuxao(dt); aura = 0.8; break;
	case Est::negras: atualizarChamas(dt); aura = raio ? 0 : 0.8; break; // na disputa a aura some, para se ver o corpo
	case Est::congelado: // no ar também: fica parado onde congelou, sem cair
		vel = V(); if (ataca || it.defesaP || it.dashP) t += 0.09; // apertar botões ajuda a sair do gelo
		if (t > tGelo) { invul = 0.3; muda(Est::livre); }
		break;
	case Est::vitoria: vel = V(); if (soberano()) pos.y += (piso + 0.9 - pos.y) * amort(2.2, dt); else if (cfg.heroi && !semAsas() && t > 1.5) { vel.y = 0.02; pos.y += (piso + 1.05 - pos.y) * amort(1.5, dt); } /* de punhos na cintura, sai do chão devagar */ else pos.y = std::fmax(piso, pos.y - (semAsas() ? 6 + 22 * std::fmin(1.0, t) : 6) * dt); break; // o Soberano não pousa nem para vencer
	case Est::espera: vel = V(); mirar(dt); break;
	}
	if (transformado() && !derrotado()) aura = std::fmax(aura, 0.5);
	if (furioso && !derrotado()) aura = std::fmax(aura, 0.45); // enfurecido, a energia não para de sair
	if (semAsas() && noAr() && !emChoque() && e(estado, { Est::segurando, Est::bola, Est::metralha, Est::raio, Est::sopro, Est::onda })) vel.y = std::fmax(-5.0, std::fmin(vel.y, vyAntes - 14 * dt)); // soltando um poder ele desce devagar
	pos.soma(vel, dt); limites();
	if (mergulha && estado == Est::livre && !noAr()) acabarQueda(false);
}

/** o Soberano: a raiva, o salto até o espaço, os braços abertos de frente para o sol, a carga solar, os olhos acesos, o clarão em que o corpo muda e a volta para a ilha como um meteoro.
	O tempo fica parado para os dois até soberRaio, a hora em que ele bate no chão; a defesa pula a cena. O que se vê a cada quadro está em ADKLutador::Ascensao, a câmera em FDKCamera e o espaço em DKCena (M_Orbita) */
void Lutador::ascender(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; const auto passou = [&](double q) { return t >= q && t - dt < q; }; const char* cr = cfg.corRaio.c_str(); const char* const ouro = "#ffb45a"; const V solo(decolou.x, piso, decolou.z);
	if (it.defesaP && t > 0.4 && t < R.soberRaio - 0.1) t = R.soberRaio;
	vel = V(); dir = rumoSol; invul = std::fmax(invul, 0.05); aura = naOrbita() ? 0 : 0.6; // no espaço, só o sol acende o contorno dele
	const double solta = R.soberPunho + 0.28; // agacha antes de sair
	if (t < R.soberPunho) // a raiva
	{
		if (passou(0.1)) jogo.saida.fala(lado, "transforma_ira"); // acaba antes de ele sair do chão
		if (passou(0.3)) { jogo.saida.tocar("ar_suga"); jogo.saida.tocar("tremor"); } if (passou(0.95)) { jogo.saida.tocar("carga"); jogo.saida.tocar("olhos_abre"); }
		tremor(0.03 + 0.16 * t / R.soberPunho); return;
	}
	if (t < R.soberEspaco) // o salto
	{
		if (passou(R.soberPunho)) jogo.saida.tocar("campo_mao");
		if (passou(solta)) { jogo.saida.tocar("decola_forte"); jogo.saida.tocar("sonico"); tremor(1); fx(Fx::Onda, meio(), 9, 0.5, "#ffffff"); if (ergueu < piso + 0.06) { fx(Fx::PoRasteiro, solo, 11, 1.4, "#a98663"); fx(Fx::Po, solo, 3); fx(Fx::Pedra, solo, 1.1, 20); fx(Fx::Marca, solo, 3.2); } }
		const double k = std::fmax(0.0, (t - solta) / (R.soberEspaco - solta)); pos.y = ergueu + 220 * std::pow(k, 1.7); // sobe até sumir: a imagem só anda lisa até 12 m por passo (Lutador::pulou)
		if (passou(solta + 0.24)) { jogo.saida.tocar("barreira"); fx(Fx::Barreira, pos, 3.4, 0, "#ffffff", pos + UP); } // rompe a barreira do som subindo
		if (t < solta) tremor(0.22); return;
	}
	if (t < R.soberOrbita) // a subida, numa tomada só: fura as nuvens, sai do azul e vai freando até parar de frente para o sol
	{
		const double q = t - R.soberEspaco, falta = 1 - q / (R.soberOrbita - R.soberEspaco); pos.set(decolou.x, ORBITA + 3 - 150 * falta * falta * falta, decolou.z);
		if (passou(R.soberEspaco)) jogo.saida.tocar("campo_mao");
		if (passou(R.soberEspaco + 0.55)) { jogo.saida.tocar("barreira_forte"); jogo.saida.tocar("sonico"); tremor(0.6); fx(Fx::Barreira, pos, 3.6, 0, "#ffffff", pos + UP); } // estoura por cima das nuvens
		if (passou(R.soberEspaco + 1.45)) jogo.saida.tocar("ar_some"); // o ar acaba, e o barulho com ele
		if (passou(R.soberEspaco + 1.75)) jogo.saida.tocar("ar_suga"); // o sol nasce
		tremor(0.26 * falta * falta); return;
	}
	if (t < R.soberDesce) // em órbita
	{
		pos.set(decolou.x, ORBITA + 3, decolou.z);
		if (passou(R.soberAbre)) jogo.saida.tocar("ar_solta");
		if (passou(R.soberAbre + 0.65)) jogo.saida.fala(lado, "transforma_sol"); // contemplando o sol, em voz calma e quase em silêncio; daqui até a queda ele não abre mais a boca
		if (passou(R.soberOlhar - 0.45)) { jogo.saida.tocar("carga"); jogo.saida.tocar("campo_mao"); } // a força só se ouve depois da fala
		if (passou(R.soberOlhar)) jogo.saida.tocar("olhos_abre");
		if (passou(R.soberOlhar + 0.62)) jogo.saida.tocar("olhos_maxabre"); // os olhos brilham no máximo, sem disparar
		if (passou(R.soberPleno)) jogo.saida.tocar("ar_suga"); // de braços abertos, cheio de sol, até o clarão
		if (t >= R.soberTroca && !transformado()) virarSoberano();
		if (passou(R.soberTroca + 0.5)) jogo.saida.tocar("ar_solta"); // a capa enche de vento
		return; // nada treme aqui: a energia do sol entra em silêncio
	}
	if (t < R.soberCai) // mergulha na direção da Terra
	{
		if (passou(R.soberDesce)) { jogo.saida.tocar("decola_forte"); jogo.saida.tocar("sonico"); tremor(0.5); fx(Fx::Barreira, meio(), 3, 0, "#ffffff", meio() + rumoSol + V(0, -2, 0)); }
		const double k = (t - R.soberDesce) / (R.soberCai - R.soberDesce), q = k * k; pos.set(decolou.x + rumoSol.x * 60 * q, ORBITA + 3 - 130 * q, decolou.z + rumoSol.z * 60 * q); if (passou(R.soberDesce + 0.2)) jogo.saida.tocar("fogao"); return;
	}
	if (t < R.soberRaio) // e entra no céu da ilha em brasa, vindo de trás de onde saiu
	{
		if (passou(R.soberCai)) { jogo.saida.tocar("barreira_forte"); jogo.saida.tocar("fogo"); }
		const double q = 1 - (t - R.soberCai) / (R.soberRaio - R.soberCai); pos.set(decolou.x - rumoSol.x * 45 * q, piso + 95 * q, decolou.z - rumoSol.z * 45 * q); tremor(0.1 + 0.45 * (1 - q)); return;
	}
	if (!soltou)
	{
		soltou = true; pos = solo; if (!transformado()) virarSoberano(); // pulou a cena: muda aqui mesmo
		const V p(solo.x, solo.y + 0.7, solo.z); jogo.saida.aviso(lado, maiusculas(cfg.transforma) + "!"); for (const char* s : { "explosao", "pouso_forte", "sonico", "barreira_forte" }) jogo.saida.tocar(s); tremor(1);
		fx(Fx::Explosao, p, 3.4, 0, ouro); fx(Fx::Onda, p, 16, 0.7, "#ffffff"); fx(Fx::Onda, p, 11, 0.5, cr); fx(Fx::PoRasteiro, solo, 17, 1.7, "#a98663"); fx(Fx::Po, solo, 5); fx(Fx::Pedra, solo, 1.5, 28); fx(Fx::Marca, solo, 5); fx(Fx::Marca, solo, 2.4); fx(Fx::Brasas, solo, 3.5, 46, "#ff7a2a");
		estourar(R.ondaRaio * 1.4, R.ondaDano * 0.6);
	}
	if (passou(R.soberRaio + 0.45)) jogo.saida.fala(lado, "transforma_pouso"); // depois do estrondo, que a cobriria
	if (t > R.soberPrep) { invul = 0.3; muda(Est::livre); }
}
bool Lutador::naOrbita() const { return estado == Est::transformando && cfg.soberano && t >= jogo.R.soberEspaco && t < jogo.R.soberCai; }
double Lutador::altura() const
{
	const Regras& R = jogo.R; if (!naOrbita() || t >= R.soberOrbita) return 1; const double q = std::pow(std::fmax(0.0, (t - R.soberEspaco) / (R.soberOrbita - R.soberEspaco)), 1.3); return q * q * (3 - 2 * q);
}
double Lutador::cargaSolar() const
{
	if (!naOrbita()) return 0; const Regras& R = jogo.R; const auto suave = [this](double a, double b) { const double q = std::fmin(1.0, std::fmax(0.0, (t - a) / (b - a))); return q * q * (3 - 2 * q); };
	return suave(R.soberCarga, R.soberOlhar + 0.6) * (1 - 0.55 * suave(R.soberTroca + 0.3, R.soberDesce));
}
/** o instante da troca: daqui em diante a tela mostra o outro corpo, com a outra capa */
void Lutador::virarSoberano()
{
	tTrans = jogo.R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0; cargaL = 1; recarga = false; casca = couraca(); const V p = meio(), solo(pos.x, piso, pos.z); const char* cr = cfg.corRaio.c_str();
	jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 1, 0); fx(Fx::Onda, p, 9, 0.5, "#ffffff"); fx(Fx::Onda, p, 6, 0.4, cr);
	if (pos.y - piso < 4) { fx(Fx::Explosao, p, 3.2, 0, cr); fx(Fx::PoRasteiro, solo, 11, 1.3, "#a98663"); fx(Fx::Po, solo, 4); fx(Fx::Pedra, solo, 1, 16); fx(Fx::Marca, solo, 3); }
	jogo.saida.tocar("barreira_forte"); jogo.saida.tocar("explosao"); jogo.saida.tocar("decola_forte"); tremor(1);
}
/** o Raff Lendário: cai de cabeça nas mãos, a energia vaza em raios, ele grita e a luz sai pela boca (de frente até lendaLado, de lado daí em diante) enquanto a força arrebenta o chão em anéis cada vez maiores, uma coluna de luz sobe até o céu, o corpo muda no clarão,
	a poeira baixa em volta dos olhos brancos e o rugido joga o rival longe. O tempo fica parado para o rival até lendaEstouro; a defesa pula a cena. O que se vê a cada quadro está em ADKLutador::Furor e a câmera em FDKCamera */
void Lutador::despertar(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const char* cr = cfg.corRaio.c_str(); const char* const terra = "#a98663";
	const auto passou = [&](double q) { return t >= q && t - dt < q; }; const auto cada = [&](double de, double ate, double c) { return t >= de && t < ate && std::floor((t - de) / c) != std::floor((t - dt - de) / c); };
	const auto entre = [&](double x, double y) { return x + (y - x) * jogo.ale(); }; const auto volta = [&](double r) { const double g = jogo.ale() * 6.2831853; V p(pos.x + std::cos(g) * r, 0, pos.z + std::sin(g) * r); jogo.dentro(p); p.y = jogo.pisoEm(p); return p; }; // um ponto do chão em volta dele
	if (it.defesaP && t > 0.4 && t < R.lendaEstouro - 0.1) t = R.lendaEstouro;
	vel = V(); dir = rumoSol; invul = std::fmax(invul, 0.05); o.invul = std::fmax(o.invul, 0.06); // o que desaba durante a cena não pega ninguém
	if (t < R.lendaCai && ergueu > piso + 0.1) { const double q = t / R.lendaCai; pos.y = piso + (ergueu - piso) * (1 - q * q); } else pos.y = std::fmax(piso, pos.y - 14 * dt); // estava no ar: despenca. E se a pedra em que pisa se desfaz, desce com ela
	const V solo(pos.x, piso, pos.z), p = meio();
	if (t < R.lendaVaza) // a dor: de cabeça nas mãos, o chão treme e as pedrinhas sobem
	{
		const double k = t / R.lendaVaza; aura = 0.2 + 0.4 * k;
		if (passou(0.12)) jogo.saida.fala(lado, "transforma_ira"); // o som da cena inteira, até lendaEstouro, é a trilha lenda_cena, que UDKSom::Reger acompanha pelo relógio dela: aqui só soa o que é do cenário
		if (passou(R.lendaCai)) { const bool queda = ergueu > piso + 1; tremor(queda ? 1 : 0.5); jogo.saida.tocar(queda ? "pouso_forte" : "punho_forte"); fx(Fx::Marca, solo, queda ? 3 : 2.3); fx(Fx::Pedra, solo, 0.9, queda ? 20 : 10); fx(Fx::PoRasteiro, solo, queda ? 5 : 3, 0.8, terra); } // os joelhos cravam no chão
		if (cada(0.5, R.lendaVaza, 0.42)) fx(Fx::Pedra, volta(entre(1, 3.5)), 0.6, 3);
		tremor(0.05 + 0.3 * k * k); return;
	}
	if (t < R.lendaGrito) // a energia vaza: raios verdes saltam dele, e o chão estoura onde encostam
	{
		const double k = (t - R.lendaVaza) / (R.lendaGrito - R.lendaVaza); aura = 1; emanar(1);
		if (passou(R.lendaVaza)) { jogo.saida.efeito(Fx::Clarao, {}, {}, cr, 0.35, 0); fx(Fx::Onda, p, 7, 0.4, cr); }
		if (cada(R.lendaVaza, R.lendaGrito, 0.52 - 0.14 * k)) { const V q = volta(entre(2.5, 5 + 5 * k)); fx(Fx::Raiao, p, 0.05 + 0.05 * k, 0.24, cr, q); fx(Fx::Pedra, q, 0.9, 6); fx(Fx::Marca, q, jogo.ale() < 0.35 ? 2.2 : 1.5); }
		if (cada(R.lendaVaza + 0.3, R.lendaGrito, 0.6)) { const V q = volta(entre(5, 10)); fx(Fx::Detritos, q, 0.5, 5, terra, q); }
		tremor(0.3 + 0.35 * k); return;
	}
	if (t < R.lendaTroca) // o grito: os braços se abrem e a força sai em anéis. Depois, a coluna de luz
	{
		aura = 0; if (t > R.lendaColuna) emanar(1); const double q = (t - R.lendaGrito) / (R.lendaColuna - R.lendaGrito); const auto alcance = [&](double x) { const double u = std::fmin(1.35, std::fmax(0.0, (x - R.lendaGrito) / (R.lendaColuna - R.lendaGrito))); return 3 + 23 * std::pow(u, 1.25); }; const double longe = alcance(t), antes = alcance(t - 0.26);
		if (passou(R.lendaGrito))
		{
			jogo.saida.fala(lado, "transforma"); jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.5, 0);
			fx(Fx::Marca, solo, 4); jogo.arrasar(solo, 0, 3, 0.4, cfg.corRaio); jogo.soprarCarros(p, 16, 20, this);
			o.sopro.reset(); if (!o.derrotado() && e(o.estado, { Est::livre, Est::ataque, Est::segurando, Est::ki, Est::bola, Est::metralha, Est::agarrar, Est::percepcao, Est::onda, Est::sopro, Est::trovao, Est::palma })) { o.palma.reset(); o.muda(Est::defesa); o.altGuarda = 0; } // o rival só consegue cobrir o rosto
		}
		if (V f(o.pos.x - pos.x, 0, o.pos.z - pos.z); !o.derrotado() && f.tam() < 13.5) // e a força o empurra para trás, de pé
		{
			const double l = f.tam(); if (l < 0.05) f = dir; f.normaliza(); const V novo = o.pos + f * (dt * (4 + 12 * (1 - l / 13.5))); if (l > 1.2) o.dir = -f; const bool chao_ = !o.noAr();
			if (!jogo.pedraEm(novo, 0.6) && jogo.muroNo(novo) > 0.7 && hipo(novo.x, novo.z) < R.raioArena - 2) { o.pos = novo; o.piso = jogo.pisoEm(o.pos); if (chao_) o.pos.y = o.piso; if (chao_ && cada(R.lendaGrito, R.lendaTroca, 0.22)) fx(Fx::Po, o.pos, 0.5); }
		}
		if (cada(R.lendaColuna, R.lendaTroca, 0.26)) // cada anel arranca o chão, lasca as pedras e abre as fachadas por onde passa
		{
			jogo.arrasar(solo, antes, longe, 0.35 + 0.4 * std::fmin(1.0, q), cfg.corRaio); for (int i = 0; i < 3; i++) { const V x = volta(longe + entre(-1, 1)); fx(Fx::Detritos, x, 0.6 + 0.5 * std::fmin(1.0, q), 5, terra, x); if (i == 0) fx(Fx::Marca, x, entre(2.2, 3.4)); }
			if (jogo.ale() < 0.4) fx(Fx::PoRasteiro, solo, longe + 4, 0.8, terra);
		}
		if (cada(R.lendaColuna, R.lendaTroca, 0.5)) { const V x = volta(entre(3, longe)); fx(Fx::Raiao, p + V(0, 0.4, 0), 0.05, 0.2, jogo.ale() < 0.3 ? "#ffffff" : cr, x); }
		if (cada(R.lendaGrito + 0.55, R.lendaTroca, 0.9)) fx(Fx::Onda, p, 7 + longe * 0.5, 0.5, "#ffffff");
		if (passou(R.lendaGrito + 0.7) || passou(R.lendaColuna + 0.1)) jogo.soprarVidros(p, 34); if (passou(R.lendaGrito + 1.5)) jogo.soprarCarros(p, 30, 24, this);
		if (passou(R.lendaColuna)) // a coluna
		{
			jogo.saida.efeito(Fx::Clarao, {}, {}, cr, 0.6, 0); fx(Fx::Onda, p, 18, 0.7, "#ffffff"); fx(Fx::Detritos, solo, 1.2, 12, terra, solo); fx(Fx::PoRasteiro, solo, 14, 1.2, terra);
			if (const int i = jogo.predioPerto(pos, 70); i >= 0) { const Predio& c = jogo.D.predios[i]; jogo.predios[i].lado = V(pos.x - c.x, 0, pos.z - c.z); jogo.derrubarPredio(i); } // o prédio mais perto não aguenta e tomba para o lado dele
		}
		if (cada(R.lendaColuna + 0.1, R.lendaTroca, 0.45)) { const V x = volta(entre(9, 24)); fx(Fx::Raiao, x + V(entre(-9, 9), 55, entre(-9, 9)), 0.24, 0.3, cr, x); fx(Fx::Marca, x, 2.4); fx(Fx::Pedra, x, 1.2, 10); } // a tempestade responde: raios verdes caem em volta
		tremor(t < R.lendaColuna ? 0.5 + 0.25 * q : 0.95); return;
	}
	if (t < R.lendaEstouro) // a poeira baixa e ele aparece: só os olhos acesos, depois o corpo, e o rugido que vem
	{
		if (!transformado()) virarLendario(); aura = 1; emanar(1);
		if (passou(R.lendaTroca + 0.3)) jogo.saida.fala(lado, "transforma_olhos");
		if (passou(R.lendaEstouro - 0.55)) fx(Fx::Suga, p, 6); if (t > R.lendaEstouro - 0.55) { aura = 1; emanar(1); }
		tremor(t > R.lendaEstouro - 0.55 ? 0.3 : 0.05); return;
	}
	if (!soltou)
	{
		soltou = true; const bool pulou_ = !transformado(); if (pulou_) virarLendario(); // pulou a cena: muda aqui mesmo, e o cenário sofre do mesmo jeito
		jogo.saida.aviso(lado, maiusculas(cfg.transforma) + "!"); jogo.saida.fala(lado, "transforma_rugido"); jogo.saida.tocar("lenda_estouro"); jogo.saida.efeito(Fx::Clarao, {}, {}, cr, 0.45, 0); fx(Fx::Quadro, p, 0); tremor(1); jogo.congelar(0.08);
		fx(Fx::Onda, p, 18, 0.65, "#ffffff"); fx(Fx::Marca, solo, 5.5); fx(Fx::Detritos, solo, 1.1, 12, terra, solo); fx(Fx::Pedra, solo, 1.6, 18); fx(Fx::PoRasteiro, solo, 14, 1.2, terra);
		for (int i = 0; i < 4; i++) { const V x = volta(entre(5, 14)); fx(Fx::Detritos, x, 0.6, 4, terra, x); fx(Fx::Marca, x, entre(2.2, 3)); }
		jogo.arrasar(solo, 0, pulou_ ? 32 : 20, 0.7, cfg.corRaio); jogo.soprarVidros(p, 40); jogo.soprarCarros(p, 26, 26, this); if (pulou_) if (const int i = jogo.predioPerto(pos, 70); i >= 0) jogo.derrubarPredio(i);
		o.invul = 0; if (dist < 17) { Pancada h; h.poder = h.quebra = true; h.dano = R.ondaDano * 0.6; h.dir = V(d3.x, 0.15, d3.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 42; h.de = this; o.receber(h); }
	}
	aura = 1; if (t > R.lendaPrep) { invul = 0.3; muda(Est::livre); }
}
/** o clarão em que o corpo muda: daqui em diante a tela mostra o outro, sem os óculos, que voam em cacos */
void Lutador::virarLendario()
{
	tTrans = jogo.R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0; casca = couraca(); ki = std::fmin(jogo.R.ki, ki + 50); const V p = meio(), solo(pos.x, piso, pos.z); const char* cr = cfg.corRaio.c_str();
	jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 1, 0); fx(Fx::Onda, p, 14, 0.6, "#ffffff"); fx(Fx::PoRasteiro, solo, 11, 1.3, "#a98663"); fx(Fx::Pedra, solo, 1.4, 16); fx(Fx::Marca, solo, 4.4); tremor(1);
}
void Lutador::destransformar()
{
	const V p = meio(); const char* cr = cfg.corRaio.c_str(); tTrans = 0; portao = 0; cdPuxa = cdNegras = 0; nCorrente = 0; casca = std::min(casca, couraca()); tSeg = 0;
	jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.35, 0); fx(Fx::Onda, p, 5, 0.45, "#ffffff"); if (!noAr()) fx(Fx::Po, pos, 2); jogo.saida.tocar("ar_solta"); jogo.saida.tocar("barreira"); jogo.saida.aviso(lado, "A FORMA SE DESFEZ"); // o clarão cobre a troca de corpo
}
void Lutador::ganharHab(double q) { if (!transformado() || (cfg.portoes && portao < 2)) hab = std::fmin(jogo.R.habMax, hab + q); }
double Lutador::abate() const { const Regras& R = jogo.R; return std::fmax(R.comboMin, 1 - R.comboCai * std::fmax(0.0, castigo - R.comboLivre)); }
double Lutador::transHora() const { return cfg.soberano ? jogo.R.soberRaio : cfg.lendario ? jogo.R.lendaEstouro : cfg.chamas ? jogo.R.solAcende : cfg.metal ? jogo.R.ferroAbre : jogo.R.transRaio; }
double Lutador::transFim() const { return cfg.soberano ? jogo.R.soberPrep : cfg.lendario ? jogo.R.lendaPrep : cfg.chamas ? jogo.R.solPrep : cfg.metal ? jogo.R.ferroPrep : jogo.R.transPrep; }
double Lutador::custoPoder() const { return transformado() ? jogo.R.transPoderKi : cfg.chamas ? jogo.R.mareKi : cfg.metal ? jogo.R.lancaKi : jogo.R.raioKi; }
int Lutador::couraca() const { return cfg.couraca + (soberano() ? static_cast<int>(jogo.R.soberCouraca) : lendario() ? static_cast<int>(jogo.R.lendaCouraca) : 0); }

double Lutador::mover(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; const double v = cfg.velocidade * (transformado() ? R.transVel : 1); double brilho = 0;
	const bool solta = olhoLivre(); const V f = frente(); a = f.cruz(UP); // direita
	b = f; b *= it.z; b.soma(a, it.x); const double anda = b.tam(); if (anda > 1) b *= 1 / anda;
	double sobe = (it.subir ? 1 : 0) - (it.descer ? 1 : 0), rap = R.andar * v;
	const bool asas = !semAsas(), solo = !noAr() || (!asas && pos.y - piso < 0.7 && vel.y < 0.01 && tPulou > 0.3); // solo: num degrau ou numa lombada ele ainda conta como no chão
	if (it.dashP && cdPasso <= 0 && (asas || solo || passosAr < cfg.passos + (transformado() ? 1 : 0))) // passo: curto e de graça; sem voo, só alguns antes de pisar de novo
	{
		passo = R.passoDur * (!asas && !solo && cfg.chidori ? 1.5 : 1); cdPasso = 0.42; invul = std::fmax(invul, 0.13); dragao = 0; mergulha = emBote = false; if (!asas && !solo) { passosAr++; jogo.saida.tocar(cfg.chidori ? "eletrico" : cfg.chamas ? "brasa_sopro" : "vento"); }
	}
	if (dragao > 0 && (dist < 2.4 || ki <= 1 || it.defesa)) dragao = 0;
	if (!asas)
	{
		sobe = 0; if (trava > 0) b *= 0.1; if (emBote && dragao <= 0) { emBote = false; if (!solo || dist < 4) vel *= 0.35; vel.y = std::fmin(vel.y, 9.0); } // chegou: o salto acaba ali, ele não passa direto
		if (solo) correuAr = it.dash && ki > 1; pular(it, solo); if (!solo && correuAr && it.dash) rap = R.dash * v * 0.8;
	}
	const bool caca = dragao > 0, curto = passo > 0;
	passeia = it.andar && !noAr() && !caca && !curto && !it.dash; if (passeia) rap = std::fmin(rap, R.passeio * v); // no passo: anda em vez de correr, só no chão
	if (caca || curto || (it.dash && ki > 1 && (asas || (solo && trava <= 0))))
	{
		dashing = true; if (!curto) ki -= R.dashKi * dt * (cfg.voa || caca ? 1 : R.chaoDash); // quem não voa corre mais barato
		rap = (caca ? R.dragaoVel : R.dash) * v; brilho = 0.8;
		if (caca) { b = d3; sobe = 0; if (!asas) { emBote = true; b.y = abatido > 0 ? std::fmin(b.y, 0.0) : b.y + std::fmin(0.32, std::fmax(0.0, hipo(d3.x, d3.z) * dist - 10) / 70); b.normaliza(); } } // sem voo é um salto: sobe em arco e cai em cima dele
		if (it.dashP || it.dragaoP) { jogo.saida.tocar(it.dragaoP ? "decola" : "dash"); if (!noAr()) fx(Fx::Po, pos, 1); fx(Fx::Onda, meio(), 1.6, 0.25); }
		if (anda < 0.1 && !sobe) b = solta && !caca ? dir : d3; else if (!caca && !solta && it.z > 0.3) { b = d3; b *= it.z; b.soma(a, it.x).normaliza(); }
		if (curto && !asas && !solo) { if (it.subir) { b.y = std::fmax(b.y, 0.8); b.normaliza(); } }
		else if (!caca && cai() && b.y != 0) { b.y = 0; if (b.tam2() < 0.01) b = dir; else b.normaliza(); } // corre pelo chão, sem subir atrás de quem está no ar
		if (dist < 2.2 && b.ponto(d3) > 0.5) b *= 0.15;
	}
	// voo rápido sustentado: rompe a barreira do som uma vez e segue roncando (o passo curto não conta)
	if (dashing && !curto && vel.tam() > 30)
	{
		if (!cfg.usaKi && tVoo <= 0 && !rompeu && !caca) { jogo.saida.tocar("ar_some"); fx(Fx::Suga, meio(), 2.6); } // o ar some um instante antes do estrondo
		tVoo = std::fmax(0.0, tVoo) + dt; if (tVoo > (caca ? 0.05 : 0.3) && !rompeu) { rompeu = true; romper(); } if (rompeu) jogo.saida.tocar(cfg.usaKi ? "voo" : "voo_som");
	}
	else if ((tVoo = std::fmin(0.0, tVoo) - dt) < -0.5) rompeu = false;
	cdDecola -= dt; if (sobe > 0 && !noAr() && cdDecola <= 0) // sai do chão voando
	{
		cdDecola = 1.5; const bool forte = tSolta < 0.7 && concentrou > 0.6; jogo.saida.tocar(forte ? "decola_forte" : "decola"); fx(Fx::Po, pos, forte ? 4 : 1.5);
		if (forte) { tSolta = 9; tremor(0.8); fx(Fx::Onda, meio(), 6, 0.4, "#ffffff"); fx(Fx::PoRasteiro, pos, 9, 1.2, "#a98663"); fx(Fx::Pedra, pos, 1.1, 14); fx(Fx::Marca, pos, 2.6); } // logo depois de concentrar: o disparo varre o chão
	}
	if (solta) // quem anda olha para onde vai; quem atira ou caça olha para o rival
	{
		V r(b.x, 0, b.z); if (caca || it.ki || tRajada < 0.5) mirar(dt); else if (r.tam2() > 0.01) virar(r.normaliza(), amort(14, dt));
	}
	const double vy = vel.y; b *= rap; if (sobe) b.y += sobe * R.voarVertical * v * (dashing ? 1.6 : 1); if (dashing && !curto && tVoo > 0.8 && jogo.temEntorno() && !jogo.cena && (dist > 40 || caca)) { const double q = std::fmin(1.0, (tVoo - 0.8) / 1.5) * (caca ? std::fmin(1.0, std::fmax(0.0, dist - 25) / 25) : std::fmin(1.0, (dist - 40) / 20)); b *= 1 + 0.6 * q; ki = std::fmin(R.ki, ki + R.dashKi * dt * 0.375 * q); } /* no mapa grande o voo comprido, longe do rival, embala até 1,6 vez, e gasta o mesmo por metro */
	if (!asas)
	{
		if (!cfg.voa && it.descer && !solo && !mergulha && !caca && !curto && cdQueda <= 0 && ki >= R.quedaKi && pos.y - piso > R.quedaMin) { mergulha = true; altoQueda = pos.y; ki -= R.quedaKi; jogo.saida.tocar("dash"); jogo.saida.tocar(cfg.chamas ? "brasa_sopro" : cfg.chidori ? "eletrico" : "vento"); fx(Fx::Onda, meio(), 2, 0.25, "#ffffff"); }
		if (mergulha) // cai procurando o rival, se ele está lá embaixo e perto
		{
			const double h = hipo(d3.x, d3.z) * dist, q = pos.y - alvo->pos.y; const bool mira = h > 0.05 && h < 14 && q > -1; const double corre = mira ? std::fmin(18.0, h * R.quedaVel / std::fmax(2.0, q)) * dist / h : 0;
			vel.set(d3.x * corre, -R.quedaVel, d3.z * corre); rastroNoAr(); if (dist < 2.2 && alvo->noAr() && !alvo->derrotado()) acabarQueda(true);
		}
		else
		{
			vel.rumo(b, amort(dashing ? 9 : noAr() ? 4.5 : 11, dt));
			if (!caca && (solo || !curto)) vel.y = gravidade(dt, vy, it); else if (curto && passo <= dt) vel *= 0.45;
			if ((caca || curto) && !solo) rastroNoAr();
		}
	}
	else { vel.rumo(b, amort(dashing ? 9 : 11, dt)); if (sobe <= 0 && !dashing) { const double desce = vel.y; despencar(dt, vy); if (sobe < 0) vel.y = std::fmin(vel.y, desce); } } // correndo no ar ele se mantém na altura
	a = dir.cruz(UP); mexe.set(vel.ponto(a), vel.y, vel.ponto(dir));
	return brilho;
}
double Lutador::gravidade(double dt, double vy, const Comandos& it) const
{
	if (!noAr()) return std::fmax(0.0, vy); // no chão, ou saindo dele agora
	return std::fmax(-30.0, vy - jogo.R.gravidade * (vy > 0 && !it.subir && tPulou < 0.5 ? 1.9 : 1) * dt); // soltou cedo: o pulo é mais baixo
}
bool Lutador::paredeAoLado(V& n)
{
	if (jogo.praca) if (const double f = jogo.muroNo(pos); f > -0.3 && f < 1.3) { n = jogo.muroSai(pos); n.y = 0; if (n.tam2() > 0.01) { n.normaliza(); return true; } }
	if (const Pedra* q = jogo.pedraEm(pos, 1.1)) { n = V(pos.x - q->x, 0, pos.z - q->z); if (n.tam2() > 0.01) { n.normaliza(); return true; } }
	return false;
}
bool Lutador::pular(const Comandos& it, bool solo)
{
	if (tPulo <= 0 || trava > 0) return false;
	const Regras& R = jogo.R; const char* cr = cfg.corRaio.c_str(); V n; const bool parede = !solo && paredeAoLado(n);
	if (!solo && !parede && pulos >= (cfg.voa ? 0 : cfg.pulos + (cfg.portoes ? portao : transformado() ? 1 : 0))) return false; // o aperto ainda vale por um instante: se pisar, pula
	const V pe_(pos.x, pos.y + 0.1, pos.z); tPulo = 0; tPulou = 0; dragao = 0; mergulha = emBote = false; jogo.saida.tocar("vento");
	if (solo)
	{
		const bool forte = tForca > 0; tForca = 0; vel.y = R.salto * cfg.salto * (forte ? R.saltoForte : 1); fx(Fx::Po, pos, forte ? 3 : 0.8);
		if (forte) { jogo.saida.tocar("decola_forte"); tremor(0.7); fx(Fx::Onda, meio(), 5, 0.4, "#ffffff"); fx(Fx::PoRasteiro, pos, 7, 0.9, "#a98663"); fx(Fx::Pedra, pos, 1, 12); fx(Fx::Marca, pos, 2.4); } // juntou ki antes: o chão racha
		return true;
	}
	if (parede) { vel = n * (R.andar * 1.1); vel.y = R.salto * cfg.salto * 0.95; passosAr = 0; fx(Fx::Onda, pe_ - n * 0.5, 1.5, 0.2, "#ffffff"); fx(Fx::Po, pe_ - n * 0.5, 0.6); jogo.saida.tocar("chute"); nPulo++; return true; } // chuta a parede e não gasta nada
	pulos++; nPulo++; vel.y = R.saltoAr * cfg.salto; if (b.tam2() > 0.05) { vel.x = b.x * R.andar * 1.35; vel.z = b.z * R.andar * 1.35; } // o do ar já vira para onde ele quer ir
	fx(Fx::Onda, pe_, 1.9, 0.22, "#ffffff");
	if (cfg.chamas) { fx(Fx::FogoGolpe, pe_, 0.8, 0, "#ff9a3c"); jogo.saida.tocar("brasa_sopro"); }
	else if (cfg.chidori) { for (int i = 0; i < 3; i++) fx(Fx::Relampago, pe_, 0.06, 0.4, i ? cr : "#ffffff", pe_ + V(jogo.ale() - 0.5, -0.5 * jogo.ale() - 0.2, jogo.ale() - 0.5) * 2.6); jogo.saida.tocar("eletrico"); }
	else if (cfg.portoes) { fx(Fx::Onda, pe_ - UP * 0.4, 2.8, 0.28, cr); jogo.saida.tocar("chute"); } // o chute é tão forte que o ar segura
	return true;
}
void Lutador::rastroNoAr()
{
	const V m = meio(); if (cfg.voa) return;
	if (cfg.chidori) fx(Fx::Relampago, m - vel * 0.03, 0.07, 0.35, cfg.corRaio.c_str(), m);
	else if (cfg.chamas && std::fmod(jogo.t, 0.05) < Partida::PASSO) fx(Fx::FogoGolpe, m - vel * 0.012, 0.4, 5, "#ff9a3c");
}
void Lutador::acabarQueda(bool nele)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const double k = std::fmin(1.0, std::fmax(0.0, altoQueda - pos.y) / 16), raio_ = R.quedaRaio * (0.7 + 0.5 * k) * cfg.queda; const V q(pos.x, piso, pos.z); const char* cr = cfg.corRaio.c_str(); const char* const terra = "#a98663";
	mergulha = false; cdQueda = 1.1; Pancada h; h.dano = R.quedaDano * cfg.queda * braco() * (0.6 + 0.6 * k); h.tipo = Tipo::forte; h.golpe = true; h.de = this;
	if (nele) // pegou o rival no ar: ele é que vai para o chão, e este ganha outro pulo
	{
		h.dir = V(d3.x * 0.4, -1, d3.z * 0.4).normaliza(); h.lanca = 34; h.altura = -1; vel = V(-d3.x * 4, 11, -d3.z * 4); pulos = passosAr = botes = 0; tPulou = 9; o.receber(h); return;
	}
	tQueda = 0; trava = 0.24; vel = V(); tremor(0.4 + 0.5 * k); jogo.saida.tocar("pouso_forte");
	fx(Fx::Marca, q, 1.8 + 1.8 * k); fx(Fx::Pedra, q, 0.9, 7 + 8 * k); fx(Fx::PoRasteiro, q, raio_, 0.7, terra); fx(Fx::Onda, q + UP * 0.4, raio_ * 1.2, 0.32, "#ffffff"); jogo.soprarCarros(q, raio_ * 1.5, 14, this); if (k > 0.4) jogo.arrasar(q, 0, raio_ * 0.6, 0.2 + 0.2 * k, cfg.corRaio);
	if (cfg.chamas) { fx(Fx::FogoGolpe, q + UP * 0.6, 1.5 + 0.9 * k, 0, "#ff9a3c"); fx(Fx::Onda, q + UP * 0.4, raio_ * 0.9, 0.3, cr); jogo.saida.tocar("brasa_explosao"); }
	else if (cfg.chidori) { fx(Fx::Raiao, q + UP * 45, 0.16, 0.3, cr, q); jogo.saida.tocar("relampago"); }
	else { fx(Fx::Detritos, q, 0.45, 4 + 3 * k, terra, q); jogo.saida.tocar("tremor"); }
	V f(o.pos.x - q.x, 0, o.pos.z - q.z); if (f.tam() > raio_ || std::fabs(o.pos.y - q.y) > 2.4) return;
	if (f.tam2() < 0.01) f = dir; f.normaliza(); h.dir = V(f.x, 0.25, f.z).normaliza(); h.lanca = 26; o.receber(h);
}

/** partículas do ki em volta do corpo; f = 0 a 1 */
void Lutador::emanar(double f) { if (!noAr()) jogo.ale(); if (cfg.usaKi) fx(Fx::Emana, pos, f); }
/** sem ki: a mão no chão e um campo que ergue as pedras ou, no ar, o próprio ar suprimido. O que se vê a cada quadro está em ADKLutador::Campo */
void Lutador::concentrar()
{
	const double dt = Partida::PASSO, cheio = ki / jogo.R.ki; auto passou = [&](double q) { return t >= q && t - dt < q; };
	if (!concentra) { concentra = true; if (noAr()) { jogo.saida.tocar("ar_suga"); fx(Fx::Suga, meio(), 4); } }
	concentrou = t; if (noAr()) { tremor(0.02 + 0.04 * cheio); return; }
	if (passou(0.17)) { jogo.saida.tocar("campo_mao"); fx(Fx::Marca, pos, 1.2); tremor(0.3); } // a palma encosta
	if (t > 0.17) tremor(0.05 + 0.1 * cheio);
}
/** o Raff junta energia encolhido e estoura uma vez só; daí até soltar o botão ele fica firme e o ki corre para dentro dele. O corpo está em ki_raff_abre; o ki, os raios e as pedras, em ADKLutador::Energia */
void Lutador::explodirKi(double dt)
{
	constexpr double ABRE = 0.26; const double cheio = ki / jogo.R.ki; const char* cr = cfg.corRaio.c_str(); const bool chao = !noAr();
	if (t < ABRE) { aura = 0.3; tremor(0.12 * t / ABRE); return; } // prende a energia: a aura só abre no estouro
	tremor(0.04 + 0.08 * cheio); if (t - dt >= ABRE) return;
	jogo.saida.tocar("barreira_forte"); tremor(0.8); fx(Fx::Onda, meio(), 5.5, 0.4, cr); fx(Fx::Onda, meio(), 3.2, 0.28, "#ffffff");
	if (chao) { fx(Fx::Pedra, pos, 0.8, 14); fx(Fx::Marca, pos, 2.2); }
}
void Lutador::largarConcentracao()
{
	concentra = false; if (concentrou < 0.35 || e(estado, { Est::atingido, Est::arremessado, Est::caido, Est::congelado, Est::preso })) return; // apanhou: o campo só se desfaz
	if (noAr()) { jogo.saida.tocar("ar_solta"); fx(Fx::Onda, meio(), 4.2, 0.4, "#ffffff"); }
	else tSolta = 0;
}
void Lutador::romper(bool anel)
{
	jogo.soprarVidros(meio(), 15); // o estrondo leva as janelas dos dois lados da rua
	if (!cfg.usaKi) // sem aura para mostrar: quem aparece é o ar
	{
		V d = vel; if (d.tam() < 5) d = d3; d.normaliza(); jogo.saida.tocar("sonico"); tremor(0.5); fx(Fx::Barreira, meio(), 3.4, 0, "#ffffff", meio() + d); if (pos.y < 3) { fx(Fx::PoRasteiro, V(pos.x, 0, pos.z), 6, 0.9, "#a98663"); fx(Fx::Po, pos, 2); }
		return;
	}
	jogo.saida.tocar("barreira"); if (anel) { fx(Fx::Onda, meio(), 4.5, 0.35, "#ffffff"); if (pos.y < 2) fx(Fx::Po, pos, 2); }
}

/** golpe com números trocados na hora: carregado, perseguição, investida */
const Golpe* Lutador::prepara(const Golpe& base, std::function<void(Golpe&)> troca) { Golpe g = base; g.vezes = 1; g.obj = &base == &jogo.D.investida ? base.obj : novoObj(); troca(g); forteG = g; temForte = true; return &forteG; }

void Lutador::atacar(int qual, const Golpe* g, const Comandos* it)
{
	if (g) { no = nullptr; cmd.clear(); }
	else if (qual == 0)
	{
		const double nz = nivelZ(it ? it->dirAtaque() : 0); pe = it && it->chuteP && !it->socoP; temForte = false; zPreso = nz;
		Proximo p; if (!proximoGolpe(estilo(), nullptr, letra(nz, pe), noAr(), 0, p)) return;
		no = p.lugar; if (!no) { noSolto = p.no; no = &noSolto; }
		cmd = std::string(1, p.c);
	}
	n = g ? 4 : qual; golpe = g ? g : no->golpe; toque = 0;
	muda(Est::ataque); golpeNovo = true; acertou = conectou = vazio = false; buffer = 0; aprox = 0; segura = 0;
	if (golpe->esp) { const bool fora = corpo && corpo->espadaFora(); jogo.saida.tocar(cfg.chamas ? (fora ? "brasa_vento" : "brasa_saca") : fora ? "esp_vento" : "esp_saca"); } else if (qual == 0) jogo.saida.tocar("vento");
	jogo.saida.fala(lado, golpe->lanca ? "forte" : "ataque");
}
void Lutador::trocar(int k)
{
	const auto& L = estilo().solto.at(k % 3 == 2 ? 'c' : 's'); const Golpe* g = L[k % L.size()]; for (const Golpe* q : L) if (g->esp) g = q; // de mãos vazias, se houver
	no = nullptr; cmd.clear(); pe = k % 3 == 2; n = 0; golpe = prepara(*g, [](Golpe& f) { f.bate = 0.075; f.dur = 0.24; f.lanca = 0; f.altura = 0; });
	muda(Est::ataque); golpeNovo = acertou = conectou = true; vazio = false; buffer = 0; aprox = segura = 0;
}
void Lutador::rematar()
{
	atacar(0, prepara(*estilo().forte.at(0), [](Golpe& f) { f.bate = 0.04; f.dur = 0.55; f.altura = 0; f.carga = 0.4; })); acertou = true; perseg = 0; invul = 0.3;
}
// guarda o último botão apertado durante o golpe; direção segurada desde o começo do combo não conta
void Lutador::lerCombo(const Comandos& it)
{
	const double z = nivelZ(it.dirAtaque()); const bool novo = z != 0 && z != zPreso; if (z != zPreso) zPreso = 0;
	// a direção vale se vier junto do ataque ou até 5 quadros depois
	if (it.socoP || it.chuteP) { pe = !it.socoP; buffer = letra(novo || !zPreso ? z : 0, pe); tarde = 5; return; }
	if (tarde-- > 0 && (buffer == 's' || buffer == 'c') && z != 0 && !zPreso) buffer = letra(z, pe);
	if (it.kiP) buffer = 'k'; else if (it.esp2P) buffer = 'h';
}
// o golpe acertou e há um botão guardado: segue pelo caminho dele. Devolve false se o combo acabou
bool Lutador::seguirCombo()
{
	const char c = buffer; if (!no || golpe->lanca) return false;
	if (c == 'h')
	{
		if (!temHabilidade()) { jogo.saida.tocar("falhou"); return false; }
		cmd += c; for (const Combo& x : estilo().combos) if (x.cmd == cmd) { jogo.combo(this, x.nome); break; }
		Comandos so; so.esp2P = true; return tecnica(so);
	}
	if (c == 'k' && ki < jogo.R.custoKiCombo) { jogo.saida.tocar("falhou"); return false; }
	Proximo p; if (!proximoGolpe(estilo(), no, c, noAr(), n, p)) return false;
	if (c == 'k') ki -= jogo.R.custoKiCombo;
	cmd += p.c; no = p.lugar; if (!no) { noSolto = p.no; no = &noSolto; }
	atacar(n + 1, nullptr); if (golpe->some) porTras(); return true;
}
/** no meio do combo: some e surge do outro lado do rival, já no golpe */
void Lutador::porTras()
{
	Lutador& o = *alvo; if (dist > 4.5 || o.estado == Est::defesa || o.derrotado()) return; // contra quem defende, bate de frente
	V d(d3.x, 0, d3.z); if (d.tam2() < 0.01) return; d.normaliza();
	fx(Fx::Sumico, pos); jogo.saida.tocar("sumir"); pos = o.pos; pos.soma(d, 1.45); vel = V(); limites(); mirar(1, 99); fx(Fx::Sumico, pos);
}
void Lutador::efeitoGolpe(const Golpe& g, bool parou, bool fecha)
{
	const V p = alvo->meio(); const char* cr = cfg.corRaio.c_str(); const bool lanca = g.lanca && fecha;
	// os poderes do meio do combo: o mesmo elemento de cada um, em tamanho de soco
	if (g.efeito == "laser") { fx(Fx::OlhosGolpe, corpo->rosto(0), 1, 0, cr, p); fx(Fx::Onda, p, 1.6, 0.2, cr); jogo.saida.tocar("olhos_tiro"); return; }
	if (g.efeito == "geada") { fx(Fx::Congela, p, 1, 0, "#d8f7ff", p + d3); jogo.saida.tocar("gelo"); return; }
	if (g.efeito == "raio") // o Chidori na mão: os raios saem dela e atravessam o rival
	{
		const V m = corpo->mao(false); for (int i = 0; i < (lanca ? 5 : 3); i++) fx(Fx::Relampago, m, 0.09, 0.7, i % 2 ? "#ffffff" : cr, p + V(jogo.ale() - 0.5, jogo.ale() - 0.5, jogo.ale() - 0.5) * (lanca ? 3.2 : 2));
		if (lanca) { fx(Fx::Onda, p, 4.5, 0.3, cr); fx(Fx::Explosao, p, 2, 0, cr); jogo.saida.tocar("trovao"); } jogo.saida.tocar("eletrico"); return;
	}
	if (g.efeito == "lendario" || g.efeito == "cratera") // a energia verde estoura junto com o golpe e o chão paga: "cratera" é a pancada que vem de cima
	{
		const bool racha = g.efeito == "cratera"; const V chao_(alvo->pos.x, alvo->piso, alvo->pos.z); const bool baixo = alvo->pos.y - alvo->piso < 2.6;
		fx(Fx::Impacto, p, lanca ? 0.9 : 0.35, 0, cr); fx(Fx::Onda, p, lanca ? 5 : 2.4, 0.26, "#ffffff"); if (lanca) fx(Fx::Barreira, p + d3 * 1.2, 1.7, 0, "#ffffff", p + d3 * 2.2);
		if (baixo && (racha || lanca)) { fx(Fx::Marca, chao_, racha ? (lanca ? 3.6 : 2.3) : 2.6); fx(Fx::Detritos, chao_, racha ? 0.6 : 0.4, lanca ? 6 : 3, "#a98663", chao_); fx(Fx::Pedra, chao_, 1, lanca ? 12 : 5); fx(Fx::PoRasteiro, chao_, lanca ? 6 : 3.5, 0.8, "#a98663"); jogo.saida.tocar("tremor"); }
		jogo.arrasar(alvo->pos, 0, lanca ? 7 : 3, lanca ? 0.55 : 0.2, cfg.corRaio); if (lanca) { jogo.soprarCarros(p, 9, 20, this); jogo.soprarVidros(p, 13); } tremor(lanca ? 0.95 : 0.45); jogo.saida.tocar("blast_forte"); if (lanca) jogo.saida.tocar("explosao"); return;
	}
	if (g.efeito == "metal") // o ferro que o DKMetal desenha acabou de chegar
	{
		const V chao_(alvo->pos.x, alvo->piso, alvo->pos.z); const bool baixo = alvo->pos.y - alvo->piso < 2.6; fx(Fx::Onda, p, lanca ? 4.6 : 2, 0.24, "#d9ccec"); if (!parou) jogo.saida.tocar(lanca ? "metal_crava" : "metal_fura");
		if (lanca) { jogo.saida.tocar(g.altura > 0 ? "metal_espinho" : g.altura < 0 ? "metal_desaba" : "metal_lanca_forte"); tremor(transformado() ? 0.9 : 0.55); if (baixo) { fx(Fx::Pedra, chao_, 0.9, 8); fx(Fx::PoRasteiro, chao_, 4, 0.7, "#a98663"); if (g.altura) fx(Fx::Marca, chao_, 2); } }
		return;
	}
	if (g.efeito == "vento") { fx(Fx::Onda, p, 3.4, 0.28, "#ffffff"); fx(Fx::Onda, p, 2.2, 0.22, cr); if (!noAr()) fx(Fx::PoRasteiro, pos, 5, 0.7, "#a98663"); jogo.saida.tocar("ar_solta"); return; }
	if (g.efeito == "bomba") { fx(Fx::Explosao, p, 1.5, 0, cr); fx(Fx::Onda, p, 2.6, 0.25, cr); jogo.saida.tocar("blast_forte"); return; }
	if (g.efeito == "chao") { fx(Fx::Onda, p, 2.4, 0.22, "#ffffff"); tremor(0.55); if (!noAr()) { fx(Fx::PoRasteiro, pos, 6, 0.9, "#a98663"); fx(Fx::Pedra, pos, 0.8, 9); fx(Fx::Marca, pos, 1.8); } jogo.saida.tocar("tremor"); return; }
	if (g.efeito == "corte") { fx(Fx::Corte, p, g.lanca ? 3.4 : 2, g.risco, cr); if (!parou) jogo.saida.tocar(g.lanca ? "esp_forte" : "esp_corte"); if (g.lanca) jogo.saida.tocar("eletrico"); }
	else if (g.efeito == "chama") // o corte da espada em brasa: a lâmina abre e o fogo entra atrás dela
	{
		fx(Fx::Corte, p, g.lanca ? 3.6 : 2.1, g.risco, cr); fx(Fx::FogoGolpe, p, g.lanca ? 2.2 : 0.55, 0, "#ff9a3c"); if (g.lanca) fx(Fx::Onda, p, 4.5, 0.3, "#ffc23d");
		if (!parou) jogo.saida.tocar(g.lanca ? "brasa_forte" : "brasa_corte"); // o fogo já vem na gravação; na guarda quem soa é o aço (brasa_aparada, em receber)
	}
	else if (g.efeito == "olhos") { fx(Fx::OlhosGolpe, corpo->rosto(0), 1, 0, cr, p); fx(Fx::Explosao, p, 2.4, 0, cr); jogo.saida.tocar("olhos_abre"); jogo.saida.tocar("explosao"); }
	else if (g.efeito == "fogo") { fx(Fx::FogoGolpe, p, lanca ? 2.4 : 1.2, 0, "#ff9a3c"); jogo.saida.tocar("explosao"); }
	else if (g.efeito == "ki") { fx(Fx::Explosao, p, 2.6, 0, cr); jogo.saida.tocar("explosao"); }
	else if (g.efeito == "palmada") { fx(Fx::Onda, p, 5, 0.35, "#ffffff"); fx(Fx::Onda, p, 3.4, 0.3); fx(Fx::Po, pos, 3); tremor(0.6); jogo.saida.tocar("explosao"); }
	else fx(Fx::Onda, p, 2.4, 0.22, "#ffffff");
}
// jogou o rival para cima e já apertou outro golpe: sobe junto e continua o combo no ar, de graça, uma vez por combo
bool Lutador::subirAtras()
{
	Lutador& o = *alvo; const char c = buffer;
	if (subiu || o.estado != Est::arremessado || o.derrotado() || o.agressor != this || dist > 12.5 || std::string("sftcub").find(c) == std::string::npos) return false;
	Comandos so; so.chuteP = c == 'c' || c == 'u' || c == 'b'; so.socoP = !so.chuteP; so.z = c == 'f' || c == 'u' ? 1 : c == 't' || c == 'b' ? -1 : 0;
	subiu = true; if (!noAr()) { fx(Fx::PoRasteiro, pos, 4, 0.7, "#a98663"); fx(Fx::Pedra, pos, 0.7, 6); pos.y = piso + 0.1; }
	o.vel *= 0.1; o.t = std::fmin(o.t, 0.15); jogo.saida.tocar("decola"); atacar(0, nullptr, &so); return true;
}
bool Lutador::podePerseguir() const { const Lutador& o = *alvo; return (o.estado == Est::arremessado || (o.cravo > 0 && dist > 12)) && !o.derrotado() && o.agressor == this && o.t > 0.12 && o.t < 1.1 && ki >= (perseg ? jogo.R.perseguirPasso : jogo.R.perseguirKi) && perseg < static_cast<int>(std::max(cacadas().soco.etapas.size(), cacadas().chute.etapas.size())); }
const Cacadas& Lutador::cacadas() const
{
	const auto& L = jogo.D.cacadas; const auto i = L.find(soberano() ? "soberano" : lendario() ? "lendario" : cfg.golpes.c_str()); return i != L.end() ? i->second : L.at(cfg.golpes);
}
// vai atrás do rival arremessado com a sequência dele. Se parou no meio e o rival ainda voa, continua da etapa em que estava
void Lutador::perseguir(bool comPe)
{
	const Cacada& c = comPe ? cacadas().chute : cacadas().soco; ki -= perseg ? jogo.R.perseguirPasso : jogo.R.perseguirKi;
	cacar(c, std::min(perseg, static_cast<int>(c.etapas.size()) - 1), false);
}
/** começa a sequência c pela etapa dada */
void Lutador::cacar(const Cacada& c, int etapa, bool some)
{
	Lutador& o = *alvo; caca = {}; caca.que = &c; caca.etapa = etapa; caca.some = some; caca.vira = jogo.ale() < 0.5 ? -1 : 1;
	V f(d3.x, 0, d3.z); if (f.tam2() < 0.01) f = V(dir.x, 0, dir.z); caca.frente = f.normaliza();
	if (V v(o.vel.x, 0, o.vel.z); !some && v.tam2() > 9) f = v.normaliza();
	// olho: o lado mais livre ou, se tanto faz, o mais perto de onde a câmera já está. As voltas do caminho dele são para lá
	const V l = f.cruz(UP), m = (meio() + o.meio()) * 0.5; const double e1 = jogo.livreAte(m, m + l * 9 + UP * 2, 0.4), e2 = jogo.livreAte(m, m - l * 9 + UP * 2, 0.4);
	caca.olho = l * (std::fabs(e1 - e2) > 0.15 ? (e1 > e2 ? 1.0 : -1.0) : l.ponto(jogo.camera - m) >= 0 ? 1.0 : -1.0);
	darPasso();
}
/** prepara o passo atual: de onde sai, onde chega e para onde manda o rival */
void Lutador::darPasso()
{
	if (!caca.que->etapas[caca.etapa][caca.passo].gesto.empty()) { darGesto(); return; }
	Lutador& o = *alvo; auto k = caca; k.p = &k.que->etapas[k.etapa][k.passo]; const Passo& p = *k.p; // atacar limpa a caçada: ela é montada aqui e volta no fim
	V f = k.some ? V(o.dir.x, 0, o.dir.z) : V(o.vel.x, 0, o.vel.z); const bool preso_ = !k.some && o.cravo > 0; if (preso_) f = V(-o.dir.x, 0, -o.dir.z); else if (!k.some && f.tam2() < 9) f = k.frente;
	if (f.tam2() < 0.01) f = V(0, 0, 1); f.normaliza();
	if (p.gira != 0 && !preso_) { const double g = p.gira * k.vira, c = std::cos(g), s = std::sin(g); f = V(f.x * c - f.z * s, 0, f.x * s + f.z * c); }
	if (!k.some && !preso_ && std::fabs(p.manda.x) > 0.3) // iria parar no fim do mapa: chega pelo outro lado e manda de volta
	{
		const V vai = f * (p.manda.x > 0 ? 1.0 : -1.0), fim = o.pos + vai * (p.forca * 0.6); if (hipo(fim.x, fim.z) > jogo.R.raioArena * 0.85 && vai.x * o.pos.x + vai.z * o.pos.z > 0) f = -f;
	}
	k.frente = f; V l = f.cruz(UP); if (l.ponto(k.olho) < 0) l = -l;
	auto mundo = [&](const V& v) { return f * v.x + l * v.y + UP * v.z; }; V onde = p.onde, manda = p.manda;
	if (preso_) { const double r = hipo(onde.x, onde.y); onde = V(-std::fmax(0.8, r), 0, onde.z); } // cravado na pedra: só dá para chegar pelo lado de fora
	if (manda.z > 0.3 && o.pos.y > jogo.R.teto - 9) { manda.z *= -0.3; manda.normaliza(); } // já está no alto do céu
	k.para = mundo(onde); k.manda = mundo(manda); k.arco = mundo(p.arco); k.fase = 0; k.u = k.espera = 0; k.tFx = 0; k.pediu = k.passo > 0 && k.pediu;
	V falta = o.pos + k.para - pos; double d = falta.tam(); const bool folha = p.jeito == "folha";
	if (folha || d > 26) { const double fica = folha ? 1.4 : 18; if (d > fica) { fx(Fx::Sumico, pos); jogo.saida.tocar("sumir"); pos = o.pos + k.para - falta * (fica / d); pos.y = std::fmax(jogo.terraEm(pos.x, pos.z), pos.y); d = fica; fx(Fx::Sumico, pos); } }
	k.de = pos; k.tempo = std::fmin(0.7, std::fmax(p.tempo, d / 48));
	const V m = meio(), vai = d > 0.1 ? (o.pos + k.para - pos) * (1 / std::fmax(0.1, (o.pos + k.para - pos).tam())) : k.manda; const bool chao_ = !noAr();
	if (p.jeito == "sonico") { fx(Fx::Barreira, m, soberano() ? 3.6 : 2.6, 0, "#ffffff", m + vai); jogo.saida.tocar("sonico"); jogo.soprarVidros(m, 12); tremor(0.35); if (chao_) fx(Fx::PoRasteiro, pos, 5, 0.7, "#a98663"); }
	else if (p.jeito == "vento") { fx(Fx::Onda, m, 2.2, 0.2, "#ffffff"); jogo.saida.tocar("dash"); if (chao_) fx(Fx::PoRasteiro, pos, 4, 0.6, "#a98663"); }
	else if (p.jeito == "ferro") { if (k.tempo > 0.2) jogo.saida.tocar("metal_lanca"); }
	else if (p.jeito == "raio") jogo.saida.tocar("eletrico");
	else if (p.jeito == "bruto") { jogo.saida.tocar("decola_forte"); tremor(0.45); if (chao_ || pos.y - piso < 1.5) { const V q(pos.x, piso, pos.z); fx(Fx::Marca, q, 1.8); fx(Fx::Pedra, q, 0.9, 9); fx(Fx::PoRasteiro, q, 5.5, 0.8, "#a98663"); } else fx(Fx::Barreira, m, 2.2, 0, "#ffffff", m + vai); }
	else if (p.jeito == "fogo") jogo.saida.tocar(cfg.chamas ? "brasa_sopro" : "fogo");
	if (chao_ && k.tempo > 0.15) pos.y = piso + 0.1;
	const Golpe& base = *p.golpe; const int alt = p.segura ? 0 : k.manda.y > 0.55 ? 1 : k.manda.y < -0.5 ? -1 : 0;
	atacar(1, prepara(base, [&](Golpe& f_) { f_.bate = std::fmax(0.07, std::fmin(0.17, k.tempo * 0.75)); f_.dur = f_.bate + std::fmax(0.34, p.fica + 0.24); f_.altura = alt; f_.sobe = false; f_.carga = 0.4; f_.dano = p.dano; f_.lanca = p.segura ? 0 : p.forca; f_.quadro = p.quadro; }));
	vel = k.corre; pe = base.membro.rfind("foot", 0) == 0; k.ativo = true; caca = k; if (!k.some) perseg = std::max(perseg, k.etapa + 1); invul = std::fmax(invul, k.some ? 0.2 : 0.0);
}
/** o rastro de quem vai: raio, fogo ou o pó de quem é esfregado no chão */
void Lutador::rastroDaCaca(double dt)
{
	const Passo& p = *caca.p; Lutador& o = *alvo; caca.tFx -= dt; if (caca.tFx > 0) return; const bool anda = caca.fase == 0 ? caca.tempo > 0.1 : p.cruza > 0; const V m = meio();
	if (caca.fase == 1 && caca.corre.tam2() > 0 && p.forca > 15 && o.pos.y - o.piso < 0.7) { const V q(o.pos.x, o.piso, o.pos.z); fx(Fx::Po, q, 1.2); fx(Fx::Pedra, q, 0.7, 4); tremor(0.3); caca.tFx = 0.06; return; }
	if (!anda || (p.jeito != "raio" && p.jeito != "fogo" && p.jeito != "cortes")) return;
	if (p.jeito == "fogo") { fx(Fx::FogoGolpe, m - vel * 0.012, 0.4, 5, "#ff9a3c"); caca.tFx = 0.045; }
	else { fx(Fx::Relampago, m - vel * 0.035, 0.07, 0.35, cfg.corRaio.c_str(), m); caca.tFx = 0.03; }
}
/** o corpo do rival, enquanto está seguro na sequência: corre junto e não se solta */
void Lutador::levarNaCaca()
{
	Lutador& o = *alvo; o.vel = caca.corre; o.atordoado = std::fmax(o.atordoado, o.t + 0.25);
}
void Lutador::atualizarCacada(double dt, const Comandos& it)
{
	Lutador& o = *alvo; const Passo& p = *caca.p; caca.u += dt; caca.total += dt; aura = 0.4; segura = 0; buffer = 0;
	if (it.socoP || it.chuteP) { caca.pediu = true; caca.pediuPe = !it.socoP; }
	const bool vale = !o.derrotado() && !o.ausente() && (caca.some ? !e(o.estado, { Est::caido, Est::vitoria, Est::cine, Est::preso }) : e(o.estado, { Est::arremessado, Est::atingido })), junto = caca.corre.tam2() > 0 && o.estado == Est::atingido;
	if (vale && junto) levarNaCaca(); if (!caca.some && o.estado == Est::livre) perseg = 0; // ele se soltou: a próxima começa do começo
	if (!p.gesto.empty()) { if (const int era = caca.fase; reger(dt, vale), era == 0) return; }
	V la = o.pos + caca.para; if (lado == 0) la.soma(o.vel, junto ? dt * 0.9 : dt); // o primeiro anda antes do segundo: conta o passo que o rival ainda vai dar
	if (p.gesto.empty() && caca.fase == 0)
	{
		if (!vale) { muda(Est::livre); return; } // escapou, ou caiu antes de ele chegar
		if (!caca.some)
		{
			if (o.estado == Est::arremessado) { o.t = std::fmin(o.t, 0.7); if (o.pos.y < o.piso + 1 && o.vel.y < 0 && (o.quicou || o.vel.y > -10)) o.vel.y = 2; } // quase no chão, passa raspando: a sequência não morre ali. O que foi martelado para baixo bate de verdade
			if ((o.vara.ativo || o.invul > 0) && caca.u > caca.tempo - dt) { caca.u = caca.tempo - dt; if ((caca.espera += dt) > 1) { muda(Est::livre); return; } } // está atravessando um prédio: vai atrás e bate quando ele sair
		}
		const double q = std::fmin(1.0, caca.u / caca.tempo), s = std::pow(q, 1.5), resta = caca.tempo - caca.u; const bool longe = caca.tempo > 0.2;
		const V sai = junto ? caca.de + caca.corre * (caca.u + dt) : caca.de; // com o rival seguro, os dois já vêm voando: o caminho anda junto com eles
		V quer = sai + (la - sai) * s + caca.arco * std::sin(q * 3.14159265); quer.y = std::fmax(quer.y, jogo.terraEm(quer.x, quer.z));
		vel = (quer - pos) * (1 / dt); dashing = longe; aprox = longe ? 0.06 + caca.u : 0; t = std::fmax(0.01, golpe->bate - resta); // longe, a tela mostra o voo; a poucos quadros do rival, o golpe
		if (V h(vel.x, 0, vel.z); longe && resta > 0.12 && h.tam2() > 36) virar(h.normaliza(), amort(45, dt)); else mirar(1, 99);
		rastroDaCaca(dt); if (caca.u >= caca.tempo - 1e-6) baterNaCaca();
		return;
	}
	if (!p.gesto.empty()) {} // quem o segura no lugar é reger
	else if (p.cruza > 0 && caca.u <= p.fica) { vel = caca.vai * (p.cruza / p.fica * (1.5 - caca.u / p.fica)); if (V h(caca.vai.x, 0, caca.vai.z); h.tam2() > 0.05) virar(h.normaliza(), 1); }
	else if (vale && junto && p.cruza <= 0) { vel = (la - pos) * (1 / dt); dashing = caca.corre.tam2() > 225; }
	else vel *= 1 - amort(10, dt);
	rastroDaCaca(dt); if (caca.u < p.fica) return;
	if (vale && caca.passo + 1 < static_cast<int>(caca.que->etapas[caca.etapa].size())) { caca.passo++; darPasso(); return; }
	if (vale && !caca.some && caca.pediu && ki >= jogo.R.perseguirPasso && caca.etapa + 1 < static_cast<int>(caca.que->etapas.size()))
	{
		const Cacada& c = caca.pediuPe ? cacadas().chute : cacadas().soco; // dá para trocar de soco para chute no meio
		ki -= jogo.R.perseguirPasso; caca.que = &c; caca.etapa = std::min(caca.etapa + 1, static_cast<int>(c.etapas.size()) - 1); caca.passo = 0; darPasso(); return;
	}
	if (t >= golpe->dur) muda(Est::livre);
}
void Lutador::baterNaCaca()
{
	Lutador& o = *alvo; const Passo& p = *caca.p; const Golpe g = *golpe; const char* cr = cfg.corRaio.c_str(); ondeBate = o.meio(); acertou = true; caca.fase = 1; caca.u = 0; caca.tFx = 0; t = std::fmax(t, g.bate); mirar(1, 99);
	Pancada h; h.dano = p.dano * (transformado() ? (caca.some ? jogo.R.transSome : jogo.R.transCaca) / caca.que->soma : cfg.forca); h.dir = caca.manda; h.tipo = p.segura ? Tipo::leve : Tipo::forte; h.lanca = g.lanca; h.altura = g.altura; h.golpe = true; h.de = this; h.temN = true; h.n = n;
	const Deu r = o.receber(h); if (estado != Est::ataque || !caca.ativo) return; // a percepção ou o contra-ataque o pararam
	conectou = r == Deu::acertou || r == Deu::defendeu; vazio = !conectou; if (conectou && !g.efeito.empty()) efeitoGolpe(g, r == Deu::defendeu, !p.segura);
	if (r != Deu::acertou || o.derrotado() || !e(o.estado, { Est::arremessado, Est::atingido })) { if (r == Deu::desviou) perseg = 0; if (!conectou) jogo.saida.tocar("vento"); caca.ativo = false; vel *= 0.15; return; }
	o.quicou = false; o.vel = caca.manda * p.forca; caca.corre = p.segura ? o.vel : V(); if (p.segura) { levarNaCaca(); if (V f(pos.x - o.pos.x, 0, pos.z - o.pos.z); f.tam2() > 0.05) o.dir = f.normaliza(); }
	caca.vai = -caca.para; caca.vai.normaliza(); vel = o.vel * 0.3; if (!p.gesto.empty()) { vel = V(); baterGesto(); }
	const V m = o.meio(); const bool ultimo = !caca.some && caca.etapa + 1 == static_cast<int>(caca.que->etapas.size()) && caca.passo + 1 == static_cast<int>(caca.que->etapas[caca.etapa].size());
	if (!p.segura && (p.jeito == "sonico" || p.jeito == "vento" || p.jeito == "bruto" || p.jeito == "ferro")) { fx(Fx::Barreira, m + caca.manda * 1.1, ultimo ? 3.2 : 1.7, 0, "#ffffff", m + caca.manda * 2.1); if (ultimo) { jogo.saida.tocar("estrondo"); jogo.soprarVidros(m, 16); } }
	if (p.jeito == "raio" || p.jeito == "cortes") for (int i = 0; i < 2; i++) fx(Fx::Relampago, m, 0.07, 0.4, i ? "#ffffff" : cr, m + V(jogo.ale() - 0.5, jogo.ale() - 0.5, jogo.ale() - 0.5) * 3.4);
	if (p.jeito == "cortes") { for (int i = 0; i < 6; i++) fx(Fx::Corte, m + V(jogo.ale() - 0.5, jogo.ale() - 0.5, jogo.ale() - 0.5) * 0.9, 2.6 + jogo.ale() * 1.6, (jogo.ale() - 0.5) * 3, i % 2 ? "#ffffff" : cr); jogo.saida.tocar("relampago"); }
	if (!ultimo) return;
	perseg = 99; jogo.combo(this, caca.que->nome); if (caca.que->nome != ultimoCombo) ganharHab(jogo.R.comboNovo); ultimoCombo = caca.que->nome;
}
// técnicas que saem parado, andando ou carregando ki
bool Lutador::tecnica(const Comandos& it)
{
	const Regras& R = jogo.R; const bool tem = !cfg.especial.empty();
	if (it.ultP && tem && !temEspecial()) { jogo.saida.aviso(lado, "ESPECIAL JÁ USADO NESTE ROUND"); jogo.saida.tocar("falhou"); }
	else if (it.ultP && tem && ki >= R.ki - 0.5) { ki = 0; usouEsp = true; invul = 0.85; soltou = false; muda(Est::especial); jogo.saida.tocar(cfg.chamas ? "brasa_carga" : cfg.metal ? "metal_chama" : "carga"); jogo.saida.tocar(somEnergia()); jogo.saida.aviso(lado, (cfg.portoes ? std::string("DRAGÃO DO OITAVO PORTÃO") : cfg.cena == "tempestade" && transformado() ? std::string("TENGAI SHINSEI") : soberano() ? std::string("FÚRIA DE AÇO") : lendario() ? std::string("METEORO LENDÁRIO") : solar() ? std::string("ALVORADA ESCARLATE") : magnetico() ? std::string("AGULHA DO MUNDO") : maiusculas(cfg.cena == "pescoco" && !semEscolha(15) ? cfg.especialAlto : cfg.especial)) + "!"); jogo.saida.calarUm(alvo->lado); if (cfg.cena != "pescoco" || soberano() || !semEscolha(15)) jogo.saida.fala(lado, "especial_inicio"); /* no Sem Escolha a fala é uma só, dentro da cena */ return true; }
	if (it.sumirP && sumirAtacar()) return true;
	if (it.raioP && soltarRaioOuChamas()) return true;
	if (it.vingaP && podeTransformar()) { transformar(); return true; }
	if (it.esp2P && temHabilidade())
	{
		if (soberano()) { baterPalma(); return true; }
		if (cfg.chamas) { if (transformado()) cdPuxa = R.transHabDescanso; else hab -= R.habCusto; soltarTigre(); jogo.saida.fala(lado, "habilidade"); return true; }
		if (cfg.metal) { if (transformado()) cdPuxa = R.transHabDescanso; else hab -= R.habCusto; lancarAlgemas(); jogo.saida.fala(lado, "habilidade"); return true; }
		if (transformado() && !cfg.portoes && !cfg.lendario) { cdPuxa = R.transHabDescanso; soltou = puxando = false; muda(Est::puxar); jogo.saida.tocar("rinnegan"); jogo.saida.tocar("ar_suga"); return true; } // no lugar da habilidade de sempre
		if (transformado()) cdPuxa = R.transHabDescanso; else hab -= R.habCusto;
		if (!cfg.sopro.empty()) { soprar((cfg.sopro + "!").c_str()); return true; }
		else if (!cfg.agarrao.empty()) { muda(Est::agarrar); jogo.saida.tocar("dash"); jogo.saida.aviso(lado, lendario() ? std::string("Martelo Lendário!") : cfg.agarrao + "!"); }
		else if (!cfg.trovao.empty()) { muda(Est::trovao); golpeT = std::make_shared<TrovaoE>(); golpeT->obj = novoObj(); golpeT->dir = d3; jogo.saida.tocar(cfg.chamas ? "fogo" : "eletrico"); jogo.saida.tocar("ki"); jogo.saida.aviso(lado, cfg.trovao + "!"); }
		else { muda(Est::onda); soltou = false; jogo.saida.tocar(somEnergia()); jogo.saida.aviso(lado, "Onda Explosiva!"); }
		jogo.saida.fala(lado, "habilidade"); return true;
	}
	if (it.burstP && ki >= R.barra) { ki -= R.barra; sumirAtras("Z BURST DASH!"); return true; }
	if (it.dragaoP && ki >= R.dragaoKi + 2 && semAsas() && noAr() && botes >= 1) { negou = 0.4; jogo.saida.tocar("falhou"); } // sem voo, no ar só há um salto destes
	else if (it.dragaoP && ki >= R.dragaoKi + 2) { ki -= R.dragaoKi; dragao = R.dragaoDur; if (semAsas()) { botes++; mergulha = false; } if (estado != Est::livre) muda(Est::livre); }
	return false;
}
bool Lutador::sumirAtacar()
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const double custa = transformado() ? 0 : R.sumirHab; // transformado, nenhum poder gasta losango
	if (ki < R.sumirKi || hab < custa || e(o.estado, { Est::caido, Est::vitoria }) || o.derrotado()) return false;
	ki -= R.sumirKi; hab -= custa; const Cacada& c = cacadas().some; jogo.saida.aviso(lado, maiusculas(c.nome) + "!"); mirar(1); cacar(c, 0, true); return true; // cada um chega do seu jeito
}
// empurra o rival para longe se ele estiver perto
void Lutador::estourar(double r, double dano)
{
	const V p = meio(); fx(Fx::Onda, p, r * 1.3, 0.4); fx(Fx::Explosao, p, r * 0.35); tremor(0.5); jogo.saida.tocar("explosao"); jogo.soprarCarros(p, r * 1.5, 22, this);
	if (dist < r) { Pancada h; h.dano = dano; h.dir = d3; h.tipo = Tipo::forte; h.lanca = 34; h.de = this; alvo->receber(h); }
}
bool Lutador::temHabilidade() const { return transformado() ? cdPuxa <= 0 : hab >= jogo.R.habCusto; }
bool Lutador::podeTransformar() const { return !cfg.transforma.empty() && (cfg.portoes ? portao < 2 : !transformado()) && hab >= jogo.R.transCusto - 1e-6; }
void Lutador::transformar()
{
	hab -= jogo.R.transCusto; soltou = false; dragao = 0; ergueu = pos.y; decolou = pos; muda(Est::transformando); mirar(1); rumoSol = V(dir.x, 0, dir.z); if (rumoSol.tam2() < 0.01) rumoSol = V(0, 0, 1); rumoSol.normaliza();
	Lutador& o = *alvo; const bool mirava = e(o.estado, { Est::raio, Est::laser }); o.pararRaio(); o.palma.reset(); brasas.clear(); o.brasas.clear(); ferros.clear(); o.ferros.clear(); if (mirava) o.muda(Est::livre); // nenhum raio nem fogo solto fica no ar durante a cena
}
void Lutador::soltarChidori()
{
	muda(Est::chidori); golpeT = std::make_shared<TrovaoE>(); golpeT->obj = novoObj(); golpeT->dir = d3; jogo.saida.tocar("chidori"); jogo.saida.aviso(lado, cfg.raio + "!"); jogo.saida.fala(lado, "chidori");
}
/** transformado, ele responde ao golpe do rival parado, com um jato contínuo das Chamas Negras saindo dos olhos: é ele que disputa força. bJa: o do rival já está saindo, e não só carregando */
bool Lutador::vemDisputa(bool bJa) const
{
	const Lutador& o = *alvo; if (!cfg.chidori || !transformado() || jogo.choque.ativo || jogo.fase != Fase::luta || dist < 3 || dist > jogo.R.raioArena * 2) return false;
	if (o.raio) return !bJa || o.raio->fogo;
	if (o.estado == Est::chidori && o.golpeT && o.golpeT->fase == 0) return !bJa || o.t >= 0.35;
	return o.estado == Est::negras && !o.soltou && (!bJa || (o.t >= 0.35 && t >= 0.35)); // dois Boris transformados
}
/** RT + Y: o raio de sempre, que no Soberano é muito maior, ou, transformado, as Chamas Negras */
bool Lutador::soltarRaioOuChamas()
{
	const Regras& R = jogo.R; if (cfg.chamas) return chamarMare(); if (cfg.metal) return erguerLanca();
	if (cfg.portoes)
	{
		// Rock Lee / Guy: Taijutsu puro (pressão do ar + arrancada supersônica, SEM raio de ki!)
		if (ki < custoPoder()) return false;
		if (transformado()) { if (cdNegras > 0) { jogo.saida.tocar("falhou"); return false; } cdNegras = R.transPoderDescanso; }
		ki -= custoPoder(); muda(Est::trovao); golpeT = std::make_shared<TrovaoE>(); golpeT->obj = novoObj(); golpeT->dir = d3;
		jogo.saida.tocar("decola"); jogo.saida.tocar("vento");
		jogo.saida.aviso(lado, portao >= 2 ? "Elefante Noturno!" : portao >= 1 ? "Pavão da Manhã!" : "Furacão da Folha!"); jogo.saida.fala(lado, portao >= 2 ? "elefante" : portao >= 1 ? "pavao" : "furacao");
		return true;
	}
	if (!transformado() || cfg.soberano || cfg.lendario) { if (ki < custoPoder()) return false; if (!cfg.chidori) { iniciarRaio(); return true; }
		ki -= R.raioKi; soltarChidori(); return true;
	}
	if ((cdNegras > 0 && !vemDisputa(false)) || ki < custoPoder()) { jogo.saida.tocar("falhou"); return false; } // para disputar força não precisa esperar o descanso
	ki -= custoPoder(); cdNegras = R.transPoderDescanso; soltou = false; muda(Est::negras); jogo.saida.tocar("sharingan"); jogo.saida.aviso(lado, "Chamas Negras!"); jogo.saida.fala(lado, "negras"); return true;
}
/** RT + X transformado: uma força invisível traz o rival até a mão, mesmo de guarda alta ou voando longe */
void Lutador::atualizarPuxao(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const char* cr = cfg.corRaio.c_str(); vel *= 1 - amort(12, dt); if (t < R.puxaPrep) return;
	if (!soltou)
	{
		soltou = true; jogo.saida.aviso(lado, "Puxão!"); jogo.saida.fala(lado, "puxao"); jogo.saida.tocar("puxao_rinnegan"); tremor(0.35); fx(Fx::Onda, corpo->mao(true), 2.2, 0.3, cr);
		puxando = dist < R.puxaAlcance && o.serPuxado(this); if (puxando) { fx(Fx::Suga, o.meio(), 3); fx(Fx::Onda, o.meio(), 2.6, 0.35, cr); jogo.saida.tocar("dash"); }
	}
	if (puxando && o.estado != Est::atingido) puxando = false; // escapou no caminho
	if (puxando)
	{
		o.vel = d3; o.vel *= -R.puxaVel; if (Pedra* p = jogo.pedraEm(o.pos, 0.55)) { jogo.varar(*p, o.pos, -d3, 1.35, R.puxaVel); if (jogo.t - o.tVarou > 0.5) jogo.saida.tocar("explosao"); o.tVarou = jogo.t; }
		if (dist < 1.8)
		{
			puxando = false; o.vel = V(); Pancada h; h.poder = true; h.dano = R.puxaDano; h.dir = d3; h.de = this; o.receber(h);
			if (o.estado == Est::atingido) { o.vel = V(); o.atordoado = R.puxaTonto; } // chega tonto: dá para emendar um combo
			jogo.congelar(0.08); jogo.saida.tocar("punho_forte"); jogo.saida.fala(lado, "habilidade_acerto"); muda(Est::livre); return;
		}
	}
	if (t > R.puxaPrep + (puxando ? R.puxaDur : 0.35)) { if (puxando) { puxando = false; o.vel *= 0.2; o.atordoado = o.t + 0.2; } muda(Est::livre); }
}
/** RT + Y transformado: o fogo negro nasce onde ele olha, sem viajar. Guarda corta o tempo pela metade; desvio na hora certa escapa */
void Lutador::atualizarChamas(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo;
	if (raio) { atualizarRaio(dt); return; } // o jato da disputa
	vel *= 1 - amort(12, dt);
	if (!soltou && vemDisputa(true))
	{
		soltou = true; t = std::fmax(t, R.negrasPrep + 0.01); raio = std::make_shared<FeixeE>(); raio->obj = novoObj(); raio->negro = raio->fogo = true; raio->orig = bocaKi(); raio->dir = (o.meio() - raio->orig).normaliza(); raio->dur = R.raioDur;
		jogo.saida.tocar("amaterasu"); jogo.saida.tocar("fogao"); tremor(0.4); return;
	}
	if (!soltou && vemDisputa(false)) { t = std::fmin(t, R.negrasPrep - 0.01); return; } // o do rival ainda está carregando: ele segura o olhar e solta junto
	if (t > R.negrasPrep && !soltou)
	{
		soltou = true; jogo.saida.tocar("amaterasu"); jogo.saida.tocar("fogao"); tremor(0.4);
		if (dist < R.negrasAlcance)
		{
			Pancada h; h.poder = true; h.dano = R.negrasGolpe; h.dir = d3; h.de = this; const Deu r = o.receber(h);
			if (r == Deu::refletiu) { const V d = o.paraOLado(d3); jogo.projetil(this, o.meio() + d * 0.9, d * 34, 0.7); jogo.projeteis.back().desviado = true; } // o fogo não pega: sai voando e estoura longe
			if (r == Deu::acertou || r == Deu::defendeu) { o.fogoNegro = R.negrasDur * (r == Deu::acertou ? 1 : 0.5); o.tFogo = 0; }
		}
	}
	if (t > R.negrasPrep + 0.35) muda(Est::livre);
}
/** as chamas negras no corpo: tiram vida aos poucos, não interrompem ninguém e nunca derrubam sozinhas */
void Lutador::queimar(double dt)
{
	if (derrotado() || jogo.fase != Fase::luta) { fogoNegro = 0; return; }
	if (estado == Est::cine) return; // na cena o fogo espera
	const Regras& R = jogo.R; fogoNegro -= dt; if ((tFogo -= dt) > 0) return;
	tFogo += 0.25; const double d = std::fmin((R.transPoder - R.negrasGolpe) * 0.25 / R.negrasDur * alvo->multDano, std::fmax(0.0, vida - 1)); vida -= d; alvo->stats.dano += d;
}
/** transformado, a cada tantos golpes seguidos um raio cai no rival; machuca, mas nunca derruba sozinho */
void Lutador::raioDoCeu()
{
	Lutador& o = *alvo; if (o.derrotado()) return;
	const V p = o.meio(); const char* cr = portao >= 2 ? "#ff2414" : cfg.corRaio.c_str(); const double d = std::fmin(jogo.R.correnteDano * cfg.energia * multDano, std::fmax(0.0, o.vida - 1));
	if (cfg.portoes) { o.vida -= d; o.brilhoHit = 0.08; stats.dano += d; fx(Fx::Onda, p, 3.6, 0.28, "#ffffff"); fx(Fx::Onda, p, 2.8, 0.24, cr); jogo.saida.tocar("punho_forte"); tremor(0.38); return; }
	if (cfg.soberano) { o.vida -= d; o.brilhoHit = 0.08; stats.dano += d; fx(Fx::OlhosGolpe, corpo->rosto(0), 1.8, 0, cr, p); fx(Fx::Explosao, p, 2.8, 0, cr); jogo.saida.tocar("olhos_tiro"); jogo.saida.tocar("explosao"); tremor(0.4); return; } // a queima-roupa, dos olhos
	o.vida -= d; o.brilhoHit = 0.08; stats.dano += d; fx(Fx::Raiao, V(p.x + d3.z * 9, p.y + 45, p.z - d3.x * 9), 0.2, 0.3, cr, p); jogo.saida.tocar("relampago"); tremor(0.35);
}
void Lutador::vingar() { hab -= jogo.R.vingaCusto; invul = 0.5; comboTomado = 0; vel = V(); muda(Est::livre); jogo.saida.aviso(lado, "VINGANÇA!"); jogo.saida.fala(lado, "vinganca"); jogo.congelar(0.1); estourar(4.5, 40); }

/** para onde o direcional aponta, no chão; parado, para longe do rival */
V Lutador::paraOnde(const Comandos& it) const
{
	const V f = frente(), l = f.cruz(UP); V r = f * it.z + l * it.x; r.y = 0; if (r.tam2() < 0.04) r = V(-d3.x, 0, -d3.z); if (r.tam2() < 0.01) r = -dir; r.y = 0; return r.normaliza();
}
bool Lutador::emCombo() const
{
	if (derrotado() || jogo.fase != Fase::luta || vara.ativo) return false; const Lutador& o = *alvo;
	return (estado == Est::atingido && comboTomado >= 2) || (estado == Est::arremessado && o.caca.ativo && !o.caca.some);
}
bool Lutador::podeEscapar() const { return ki >= jogo.R.escapaKi && cdEscapa <= 0; }
/** o passo no meio do combo do rival: com ki, sai na hora; sem ki, ou logo depois de outra saída, só apertando muitas vezes */
bool Lutador::escapar(const Comandos& it)
{
	if (!it.dashP || !emCombo()) return false; const Regras& R = jogo.R; Lutador& o = *alvo; nEscapa++;
	if (podeEscapar()) ki -= R.escapaKi; else if (nEscapa < R.escapaAperta) { fx(Fx::Onda, meio(), 0.9, 0.15, "#ffffff"); return false; }
	const V r = paraOnde(it); const bool ar = noAr(); cdEscapa = R.escapaFolga; nEscapa = comboTomado = 0; cravo = 0; invul = 0.5; cdPasso = 0.3; muda(Est::livre); vel = r * 27; if (ar) vel.y = 4;
	o.perseg = 0; o.vel = V(d3.x, 0, d3.z) * -7; fx(Fx::Sumico, pos); fx(Fx::Onda, meio(), 2.8, 0.28, "#ffffff"); if (!ar) fx(Fx::Po, pos, 1.6);
	jogo.saida.aviso(lado, "ESCAPOU!"); jogo.saida.tocar("contra"); jogo.saida.tocar("dash"); jogo.saida.fala(lado, "esquiva"); jogo.congelar(0.07); tremor(0.3); return true;
}
/** quem está batendo para no meio da sequência: com a defesa, já se protege; com o passo, sai para o lado que quiser */
void Lutador::largarCombo(const Comandos& it)
{
	const V r = paraOnde(it); const bool guarda = it.defesaP; caca.ativo = false; perseg = 0; buffer = 0; segura = 0; dashing = false; vel *= 0.15; muda(guarda ? Est::defesa : Est::livre); if (guarda) return;
	cdPasso = 0.3; invul = std::fmax(invul, 0.13); vel = r * 26; jogo.saida.tocar("dash"); if (!noAr()) fx(Fx::Po, pos, 1);
}

V Lutador::bocaKi()
{
	if (cfg.fogo && estado == Est::bola) { const double r = 0.3 + (0.5 + std::fmin(1.0, t / 0.7)) * 0.5; return corpo->rosto(0) - UP * 0.09 + d3 * (0.28 + r * 0.65); } // Jutsu Bola de Fogo: sai direto da boca!
	if (cfg.chamas && estado == Est::bola) return meio() + d3 * 1.15; // a fênix nasce do corte, à frente do peito
	if (!cfg.fogo && !cfg.esfera && estado == Est::bola) { const double r = 0.3 + (0.5 + std::fmin(1.0, t / 0.7)) * 0.45; return corpo->mao(true) + UP * (0.22 + r * 0.65); } // Marcão: bola de chi em cima da mão erguida!
	if (cfg.esfera && estado == Est::bola) return corpo->mao(true) + UP * (0.1 + 0.42 * (0.5 + (lendario() ? 1.9 : 1.1) * std::fmin(1.0, t / 1.25))); // flutua em cima da palma
	if (cfg.peito && estado == Est::raio) return { pos.x + dir.x * 0.42, pos.y + cfg.altura * 0.735, pos.z + dir.z * 0.42 };
	if (cfg.espada && estado == Est::raio) return corpo->ponta();
	if (cfg.olhos || estado == Est::negras) return (corpo->rosto(1) + corpo->rosto(-1)) * 0.5;
	if (cfg.duasMaos) return (corpo->mao(true) + corpo->mao(false)) * 0.5;
	return corpo->mao(true);
}
void Lutador::sumirAtras(const char* txt)
{
	Lutador& o = *alvo; fx(Fx::Sumico, pos); jogo.saida.tocar("sumir");
	pos = o.pos; pos.soma(o.dir, -1.9); vel = V(); limites(); dir = o.dir; invul = 0.35; muda(Est::livre); fx(Fx::Sumico, pos); jogo.saida.aviso(lado, txt);
}
void Lutador::entrarBatendo(const char* txt)
{
	Lutador& o = *alvo; if (o.cravo > 0) o.cravo = 0; o.muda(Est::atingido); o.atordoado = 0.85; o.vel = V(); o.tCombo = std::fmax(o.tCombo, 1.0); o.agressor = this;
	sumirAtras(txt); mirar(1, 99); Comandos so; so.socoP = true; atacar(0, nullptr, &so);
}
void Lutador::rajada(bool rapida)
{
	const Regras& R = jogo.R;
	const double abre = rapida ? 2.2 : 1; ki -= rapida ? R.metralhaKi : R.rajadaKi; cdKi = rapida ? R.metralhaRitmo : 0.17; maoAlt = !maoAlt; tRajada = 0; grande = false; jogo.saida.fala(lado, "tiro");
	jogo.saida.tocar(cfg.metal ? "metal_tiro" : cfg.chamas ? "brasa_tiro" : cfg.fogo ? "fogo" : cfg.olhos ? "olhos_tiro" : rapida ? "blast_rapido" : "blast");
	const V o = cfg.olhos ? bocaKi() : cfg.fogo ? (corpo->rosto(0) - UP * 0.09 + d3 * 0.26) : cfg.chamas ? meio() + d3 * 0.9 : corpo->mao(maoAlt); a = alvo->meio(); const double tempo = (a - o).tam() / R.rajadaVel;
	a.soma(alvo->vel, tempo * 0.45); a -= o; a.normaliza(); a.x += (jogo.ale() - 0.5) * 0.05 * abre; a.y += (jogo.ale() - 0.5) * 0.04 * abre;
	a.normaliza(); if (lendario()) // três bolas de uma vez, abertas em leque: de perto pegam todas, de longe fecham as saídas
	{
		tRajada = 0; const V d = a, l = d.cruz(UP).normaliza(); jogo.saida.tocar("blast_forte"); fx(Fx::Onda, o + d * 0.4, 1.5, 0.2, cfg.corRaio.c_str());
		for (int i = -1; i <= 1; i++) { V v = d + l * (i * 0.13); v.y += i ? 0.02 : 0; v.normaliza(); jogo.projetil(this, o + l * (i * 0.25), v * R.rajadaVel, 0, R.rajadaDano * R.transKi * (i ? 1.0 / 6 : 2.0 / 3)); } /* as três juntas valem uma rajada dos outros, e a do meio leva a maior parte */ return;
	}
	a *= R.rajadaVel; jogo.projetil(this, o, a, 0, rapida ? R.metralhaDano * (transformado() ? R.transKi : 1) : -1);
}
// arrancada elétrica: trava a direção, atravessa o rival e o corte só estoura depois que ele já passou
void Lutador::atualizarTrovao(double dt)
{
	const Regras& R = jogo.R; const std::shared_ptr<TrovaoE> g = golpeT; Lutador& o = *alvo; const V p = meio(); const char* cr = (cfg.portoes && portao >= 2) ? "#ff2414" : cfg.corRaio.c_str();
	if (g->fase == 0)
	{
		vel *= 1 - amort(14, dt); mirar(dt); g->dir = d3; 
		if (t > R.trovaoPrep)
		{
			g->fase = 1; g->de = p; g->ult = p; if (!noAr() && g->dir.y < 0) { g->dir.y = 0; g->dir.normaliza(); }
			if (cfg.portoes) { jogo.saida.tocar("decola_forte"); jogo.saida.tocar("vento"); if (!noAr()) { fx(Fx::Po, pos, 3.0); fx(Fx::Pedra, pos, 0.8, 10); } }
			else { if (!cfg.chamas) { jogo.saida.tocar("trovao"); jogo.saida.tocar("katana"); } else { jogo.saida.tocar("brasa_avanca"); fx(Fx::FogoGolpe, p, 1.6, 0, "#ff9a3c"); if (!noAr()) fx(Fx::Marca, pos, 2.4); } }
			romper(false); fx(Fx::Sumico, pos, 1, 0, cr); fx(Fx::Onda, p, 3.4, 0.3, cr); tremor(0.35);
		}
		return;
	}
	if (g->fase == 1)
	{
		a = o.meio(); a -= p; const double falta = a.ponto(g->dir), longe = a.soma(g->dir, -falta).tam(); dashing = true; dir.set(g->dir.x, 0, g->dir.z); if (dir.tam2() < 0.01) dir.set(0, 0, 1);
		dir.normaliza(); vel = g->dir; vel *= R.trovaoVel * (cfg.portoes ? (portao >= 2 ? 1.35 : portao >= 1 ? 1.18 : 1.05) : 1.0); g->anda += R.trovaoVel * dt;
		if (cfg.portoes) { if ((p - g->ult).tam() > 1.8) { fx(Fx::Onda, p, 2.2, 0.2, "#ffffff"); g->ult = p; } }
		else if (!cfg.chamas) { fx(Fx::Relampago, g->ult, 0.11, 0.3, cr, p); g->ult = p; }
		else if ((p - g->ult).tam() > 1.3) { fx(Fx::FogoGolpe, (p + g->ult) * 0.5, 0.8, 0, "#ff9a3c"); g->ult = p; } // o rastro é de fogo
		if (!g->passou && falta < 1.2 && falta > -2.5 && longe < R.trovaoLargura) { g->passou = true; g->anda = R.trovaoAlcance - 4.2; if (o.podeCortar()) { g->pegou = true; o.vel *= 0.1; } }
		if (g->anda >= R.trovaoAlcance) { g->fase = 2; g->t = 0; vel *= 0.04; if (!noAr()) fx(Fx::Po, pos, 2); }
		return;
	}
	g->t += dt; vel *= 1 - amort(14, dt);
	if (g->pegou && g->t > 0.1)
	{
		g->pegou = false; const V m = o.meio(); Pancada h; h.poder = true;
		h.dano = cfg.portoes && transformado() ? R.transPoder : R.trovaoDano;
		h.dir = V(g->dir.x, 0.16, g->dir.z).normaliza(); h.tipo = cfg.portoes ? Tipo::forte : Tipo::corte; h.lanca = cfg.portoes && portao >= 2 ? 38 : 26; h.golpe = true; h.de = this; const Deu r = o.receber(h);
		if (r == Deu::acertou || r == Deu::defendeu)
		{
			if (cfg.portoes) { fx(Fx::Onda, m, 5.2, 0.35, "#ffffff"); fx(Fx::Onda, m, 3.8, 0.3, cr); jogo.saida.tocar(r == Deu::defendeu ? "defesa" : "punho_forte"); }
			else { fx(Fx::Corte, m, 4.2, 0.5, cr); fx(Fx::Corte, m, 3.6, -0.6, cr); jogo.saida.tocar(r == Deu::defendeu ? (cfg.chamas ? "brasa_aparada" : "esp_aco") : cfg.chamas ? "brasa_forte" : "esp_forte"); }
		}
		if (r == Deu::acertou) { fx(Fx::Explosao, m, cfg.chamas ? 3 : 2.4, 0, cr); if (cfg.chamas) { fx(Fx::FogoGolpe, m, 1.6, 0, "#ff9a3c"); jogo.saida.tocar("brasa_explosao"); } else if (cfg.portoes) jogo.saida.tocar("explosao"); jogo.congelar(0.12); jogo.saida.fala(lado, "habilidade_acerto"); }
	}
	if (g->t > 0.5 && estado == Est::trovao) muda(Est::livre);
}
/** Chidori: junta o raio na mão esquerda, corre rasgando o chão e atravessa o rival com a mão. A guarda e o passo para o lado na hora certa resolvem */
void Lutador::atualizarChidori(double dt)
{
	const Regras& R = jogo.R; const std::shared_ptr<TrovaoE> g = golpeT; Lutador& o = *alvo; const char* cr = "#4aa0ff"; const V m = corpo->mao(false); if (!g) { muda(Est::livre); return; }
	if (g->fase == 0)
	{
		vel *= 1 - amort(12, dt); mirar(dt); g->dir = d3; tremor(0.05 + 0.12 * std::fmin(1.0, t / R.raioCarga));
		if (!noAr() && jogo.ale() < dt * 9) { fx(Fx::Pedra, { m.x, pos.y, m.z }, 0.6, 2); fx(Fx::Po, { m.x, pos.y, m.z }, 0.8); } // as descargas arrancam lascas do chão
		if (t > R.raioCarga)
		{
			g->fase = 1; g->ult = m; if (!noAr() && g->dir.y < 0.12) { g->dir.y = 0; g->dir.normaliza(); }
			jogo.saida.tocar("dash"); romper(false); fx(Fx::Onda, meio(), 3.4, 0.3, cr); tremor(0.4); if (!noAr()) { fx(Fx::Po, pos, 3); fx(Fx::Pedra, pos, 1.2, 8); }
		}
		return;
	}
	if (g->choque) // a mão contra o raio: avança ganhando, recua perdendo. A distância é de quem está na frente na disputa
	{
		mirar(dt); g->dir = d3; tremor(0.25); const double s = lado ? 1 - jogo.choque.pos : jogo.choque.pos, d0 = jogo.choque.longe; V v;
		if (o.raio) v = d3 * std::clamp((dist - (s > 0.5 ? d0 + (2.6 - d0) * (s - 0.5) / 0.38 : d0 + std::fmin(d0, 14.0) * (0.5 - s) / 0.38)) * 6, -26.0, 26.0);
		else v = d3 * std::clamp((dist - 2.3) * 3, -12.0, 12.0) + d3 * ((s - 0.5) * 12); // Chidori contra Chidori: os dois escorregam para o lado de quem perde
		vel.rumo(v, amort(14, dt)); g->ult = m;
		if (!noAr()) { if (jogo.ale() < dt * 14) fx(Fx::Pedra, pos, 1, 3); if (jogo.ale() < dt * 10) fx(Fx::Po, pos, 1.4); }
		return;
	}
	if (g->fase == 1)
	{
		const V p = meio(); a = o.meio(); a -= p; const double falta = a.tam(); a.normaliza(); if (!noAr() && a.y < 0.12) { a.y = 0; a.normaliza(); }
		const double ang = g->dir.angulo(a); if (ang > 0.001 && ang < 1.4) g->dir.rumo(a, std::fmin(1.0, R.chidoriGira * dt / ang)).normaliza(); // corrige devagar: quem sai de lado na hora escapa
		dashing = true; dir.set(g->dir.x, 0, g->dir.z); if (dir.tam2() < 0.01) dir.set(0, 0, 1);
		dir.normaliza(); vel = g->dir; vel *= R.chidoriVel; g->anda += R.chidoriVel * dt; tremor(0.14);
		if (!noAr()) // a mão vai rasgando o chão
		{
			fx(Fx::Relampago, { g->ult.x, pos.y + 0.06, g->ult.z }, 0.05, 0.3, cr, { m.x, pos.y + 0.06, m.z }); if (jogo.ale() < dt * 22) fx(Fx::Pedra, { m.x, pos.y, m.z }, 0.7, 3); if (jogo.ale() < dt * 16) fx(Fx::Po, { m.x, pos.y, m.z }, 1.1);
		}
		g->ult = m; if (Pedra* q = jogo.pedraEm(pos + dir * 1.1, 0.5)) { jogo.varar(*q, pos, dir, 1.5, R.chidoriVel); if (jogo.t - tVarou > 0.4) jogo.saida.tocar("explosao"); tVarou = jogo.t; }
		if (falta < 1.75) { g->fase = 2; g->t = 0; vel *= 0.06; if (o.podeCortar()) { g->pegou = true; o.vel *= 0.05; } return; }
		if (g->anda >= R.chidoriAlcance || ang > 1.4) { g->fase = 2; g->t = 0; vel *= 0.2; if (!noAr()) fx(Fx::Po, pos, 2); }
		return;
	}
	g->t += dt; vel *= 1 - amort(14, dt);
	if (g->pegou && g->t > 0.09)
	{
		g->pegou = false; const V p = o.meio(); Pancada h; h.poder = true; h.dano = R.chidoriDano; h.dir = V(g->dir.x, 0.1, g->dir.z).normaliza(); h.tipo = Tipo::corte; h.lanca = 30; h.golpe = true; h.de = this; const Deu r = o.receber(h);
		if (r == Deu::acertou || r == Deu::defendeu)
		{
			jogo.saida.tocar("eletrico"); fx(Fx::Onda, p, r == Deu::acertou ? 5 : 3, 0.3, "#dff0ff");
			for (int i = 0; i < (r == Deu::acertou ? 9 : 3); i++) fx(Fx::Relampago, p, 0.07, 0.28, cr, p + g->dir * (1 + 3 * jogo.ale()) + V(jogo.ale() - 0.5, jogo.ale() - 0.4, jogo.ale() - 0.5) * 4.5); // sai pelas costas dele
		}
		if (r == Deu::acertou) { fx(Fx::Explosao, p, 2.4, 0, cr); jogo.saida.tocar("relampago_forte"); jogo.congelar(0.2); tremor(0.9); jogo.saida.fala(lado, "habilidade_acerto"); }
	}
	if (g->t > 0.55 && estado == Est::chidori) muda(Est::livre);
}
bool Lutador::podeCortar() const { return !derrotado() && invul <= 0 && !e(estado, { Est::caido, Est::vitoria, Est::cine, Est::preso }); }

void Lutador::iniciarRaio()
{
	const Regras& R = jogo.R; const bool s = soberano(), z = lendario(); ki = std::fmax(0.0, ki - (transformado() ? R.transPoderKi : R.raioKi)); muda(Est::raio); raio = std::make_shared<FeixeE>(); raio->obj = novoObj(); raio->dir = d3; raio->dur = s ? R.soberFeixeDur : z ? R.lendaFeixeDur : R.raioDur; raio->larg = s ? R.soberFeixeLarg : z ? R.lendaFeixeLarg : 1;
	jogo.saida.tocar(cfg.chamas ? "brasa_carga" : cfg.metal ? "metal_chama" : "carga"); jogo.saida.aviso(lado, cfg.chamas ? std::string("Dragão Carmesim!") : cfg.metal ? std::string("Feixe Magnético!") : cfg.raio + (s ? " Ilimitada!" : z ? " Lendário!" : "!")); jogo.saida.fala(lado, "raio_carga");
}
void Lutador::atualizarRaio(double dt)
{
	const Regras& R = jogo.R; const std::shared_ptr<FeixeE> r = raio; Lutador& o = *alvo; vel *= 1 - amort(10, dt); if (!r) return;
	const char* cr = cfg.corRaio.c_str(); r->orig = bocaKi(); a = o.meio(); a -= r->orig; a.normaliza(); const bool s = r->larg > 1, z = cfg.lendario; // s: o feixe do Soberano ou, com z, o do Raff Lendário
	if (!r->fogo)
	{
		r->dir = a; mirar(dt);
		if (t > R.raioCarga) { r->fogo = true; r->t = 0; r->som = 0; jogo.saida.tocar(cfg.metal ? "metal_feixe" : cfg.chamas ? "brasa_dragao" : cfg.olhos ? "olhos_abre" : "raio"); jogo.saida.fala(lado, "raio_fogo"); jogo.tremor = 0.5; if (!noAr()) fx(Fx::Po, pos, 3);
			if (s) { jogo.tremor = 1; jogo.saida.tocar(z ? "blast_forte" : "olhos_maxabre"); jogo.saida.tocar("sonico"); if (z) { jogo.arrasar(pos, 0, 6, 0.35, cfg.corRaio); if (!noAr()) { fx(Fx::Marca, pos, 3); fx(Fx::Detritos, pos, 0.6, 7, "#a98663", pos); } } vel.soma(r->dir, -16); fx(Fx::Barreira, r->orig + r->dir * 2.2, 4.5, 0, "#ffffff", r->orig + r->dir * 3.2); fx(Fx::Onda, r->orig + r->dir * 1.2, 6, 0.35, cr); if (pos.y - piso < 3.5) fx(Fx::PoRasteiro, V(pos.x, piso, pos.z), 10, 1.1, "#a98663"); } } // a força empurra até ele para trás
		return;
	}
	r->t += dt; if (cfg.chamas) jogo.saida.tocar("brasa_corre"); if (cfg.olhos && (r->som -= dt) <= 0) { r->som = 0.1; jogo.saida.tocar(s ? "olhos_max" : "olhos_raio"); } // segue enquanto o raio durar, inclusive na disputa
	if (r->choque) { r->dir = a; r->travou = true; tremor(0.2); return; }
	if (r->negro && r->travou) // ganhou a disputa: o fogo negro toma o rival inteiro. Tira o mesmo que as Chamas Negras de sempre
	{
		const V p = o.meio(); Pancada h; h.poder = true; h.dano = R.negrasGolpe; h.dir = a; h.tipo = Tipo::forte; h.lanca = 34; h.de = this; h.fim = true; pararRaio(); muda(Est::livre); const Deu d = o.receber(h);
		if (d == Deu::acertou || d == Deu::defendeu) { o.fogoNegro = R.negrasDur * (d == Deu::acertou ? 1 : 0.5); o.tFogo = 0; }
		fx(Fx::Onda, p, 6, 0.35, "#ff3a1a"); jogo.saida.tocar("amaterasu"); jogo.saida.tocar("explosao"); tremor(0.7); return;
	}
	// o raio acompanha devagar: dá para escapar de lado
	const double ang = r->dir.angulo(a); if (ang > 0.001) r->dir.rumo(a, std::fmin(1.0, (s ? (z ? R.lendaFeixeGiro : R.soberFeixeGiro) : 0.3) * dt / ang)).normaliza();
	dir.set(r->dir.x, 0, r->dir.z); if (dir.tam2() < 0.01) dir.set(0, 0, 1);
	dir.normaliza(); V pt; bool bateu = tracarRaio(*r, dt, pt); const bool dobra = dobrarFeixe(*r, dt, bateu, pt); if (dobra) bateu = false; r->tick -= dt;
	if (bateu && jogo.segurarNaMao(*this)) return;
	if (r->tick <= 0)
	{
		r->tick += 0.08;
		if (dobra) { o.ki = std::fmax(0.0, o.ki - 1); fx(Fx::Impacto, pt, 0.45, 0, "#ffffff"); cavarDobra(*r, 1.15 * cfg.energia, 1); }
		else if (bateu) { Pancada h; h.poder = true; h.dano = (transformado() ? R.transPoder - (s ? 40 : 20) : R.raioDano) * 0.08 / r->dur; h.dir = r->dir; h.tipo = Tipo::raio; h.de = this; h.conta = (r->n = r->n + 1) % 4 == 1; o.receber(h); fx(Fx::Impacto, pt, s ? 1.1 : 0.5, 0, cr); if (s && r->n % 3 == 1) { fx(Fx::Onda, pt, 4.5, 0.25, cr); } }
		else if (r->solo) { r->n++; fx(Fx::Impacto, pt, s ? 1.2 : 0.6, 0, cr); fx(Fx::Po, pt, s ? 3 : 1.6); fx(Fx::Pedra, pt, s ? 1.6 : 1, s ? 6 : 3); if (s && r->n % 3 == 1) { fx(Fx::Marca, pt, 2.6); fx(Fx::Explosao, pt, 2.6, 0, cr); fx(Fx::PoRasteiro, pt, 7, 0.8, "#a98663"); } }
	}
	if (raio != r) return; // o golpe nocauteou o rival e já encerrou o raio
	tremor(s ? 0.38 : 0.16);
	if (r->t >= r->dur)
	{
		if (dobra && r->rochaR) { fx(Fx::Explosao, r->origR + r->dirR * r->compR, 5, 0, cr); jogo.saida.tocar("explosao"); }
		if (bateu || r->solo) { fx(Fx::Explosao, pt, s ? 9 : 5, 0, cr); jogo.saida.tocar("explosao"); if (s) { fx(Fx::Onda, pt, 14, 0.55, "#ffffff"); fx(Fx::PoRasteiro, V(pt.x, std::fmax(0.0, pt.y - 1.2), pt.z), 13, 1.3, "#a98663"); jogo.saida.tocar("barreira_forte"); tremor(1); } }
		if (bateu) { Pancada h; h.poder = true; h.dano = s ? 40 : 20; h.dir = r->dir; h.tipo = Tipo::forte; h.lanca = s ? 46 : 34; h.de = this; h.fim = true; o.receber(h); }
		pararRaio(); muda(Est::livre);
	}
}
// até onde o raio chega neste quadro: rival, chão ou longe; quebra as pedras do caminho
bool Lutador::tracarRaio(FeixeE& r, double dt, V& pt)
{
	double max = std::fmin(160.0, r.comp + jogo.R.raioVel * dt); bool bateu = false; const double chao = r.dir.y < -0.001 ? (0.1 - r.orig.y) / r.dir.y : 999;
	a = alvo->meio(); a -= r.orig; const double proj = a.ponto(r.dir), longe = a.soma(r.dir, -proj).tam();
	if (proj > 0 && longe < (&r == raio.get() && r.larg > 1 ? (cfg.lendario ? jogo.R.lendaFeixeAcerto : jogo.R.soberFeixeAcerto) : 1.35) && proj < max && alvo->estado != Est::caido) { max = proj; bateu = true; }
	if (chao < max) { max = chao; bateu = false; r.solo = true; } else r.solo = false;
	if (jogo.praca) if (const double s = jogo.parede(r.orig, r.dir, max, 0); s < max && !jogo.acimaDosPredios(r.orig + r.dir * s)) { max = s; bateu = false; r.solo = false; if (r.cava - dt <= 0) { const V m = r.orig + r.dir * (s - 0.3); jogo.baterPredio(m + r.dir * (jogo.predioAberto(m, 0.5) >= 0 ? 0.4 : 0.0), jogo.costasDaParede(m, r.dir), 0.55 + 0.4 * std::fmin(3.0, r.larg), &r == raio.get() ? 1 : 0.7); if (jogo.pedras.empty()) r.cava = 0.09; } } // o prédio segura o raio
	if (const Tronco* arv = nullptr; jogo.praca) if (const double s = jogo.ateTronco(r.orig, r.dir, max, 0.05, &arv); arv) { max = s; bateu = false; r.solo = false; if (r.cava - dt <= 0) { const V m = r.orig + r.dir * std::fmax(0.0, s - 0.1); jogo.lascarTronco(m, r.dir, &r == raio.get() ? 0.5 : 0.25); fx(Fx::Impacto, m, 0.3 * r.larg, 0, cfg.corRaio.c_str()); if (jogo.pedras.empty()) r.cava = 0.09; } } // a árvore também segura o raio: dá para se esconder atrás dela
	r.comp = std::fmax(0.5, max);
	if ((r.cava -= dt) <= 0) for (Pedra& p : jogo.pedras)
	{
		r.cava = 0.09; if (!p.viva) continue;
		double h = hipo(r.dir.x, r.dir.z); if (h == 0) h = 1;
		const double s = ((p.x - r.orig.x) * r.dir.x + (p.z - r.orig.z) * r.dir.z) / (h * h);
		if (s > 0 && s < r.comp && hipo(r.orig.x + r.dir.x * s - p.x, r.orig.z + r.dir.z * s - p.z) < (p.forma ? p.forma->rmax : p.r) + 0.5 + r.larg && r.orig.y + r.dir.y * s < p.h + 2) // a largura aqui é folgada; quem decide o que sai é o volume da pedra
		{
			const bool fino = &r == laser.get(); const double meia = (p.forma ? p.forma->rmax : p.r) / std::fmax(0.25, h) + 1, rasgo = fino ? 0.36 * r.larg : (0.4 + 0.6 * r.larg) * (1.15 + 0.75 * std::fmin(1.0, r.t / std::fmax(0.1, r.dur))) * cfg.energia; // segurar o raio alarga o rasgo
			V de = r.orig, ate = r.orig; de.soma(r.dir, std::fmax(0.0, s - meia)); ate.soma(r.dir, std::fmin(r.comp, s + meia)); const bool nova = !p.rocha; jogo.ferir(p, de, ate, rasgo, 1, fino ? 0.2 : 1, r.dir * (fino ? 2 : 9), cfg.corRaio); if (nova && p.rocha) jogo.saida.tocar(fino ? "punho_forte" : "explosao");
		}
	}
	for (Carro& c : jogo.carros) if (c.descanso <= 0) if (const double s = (c.pos - r.orig).ponto(r.dir); s > 0 && s < r.comp + 2 && (r.orig + r.dir * s - c.pos).tam() < c.meia().z + 0.6 + r.larg * 0.6) { const bool fino = &r == laser.get(); jogo.jogarCarro(c, r.dir * (fino ? 10.0 : 26.0) + V(0, fino ? 4 : 10, 0), c.pos - r.dir * c.meia().z, this, fino ? 0.4 : 1.2); } // o raio leva os carros do caminho
	pt = r.orig; pt.soma(r.dir, r.comp); return bateu;
}
// laser segurado do Dedos: sai dos olhos enquanto o botão estiver apertado e houver carga
void Lutador::iniciarLaser() { muda(Est::laser); laser = std::make_shared<FeixeE>(); laser->obj = novoObj(); laser->dir = d3; laser->orig = bocaKi(); laser->fogo = true; recarga = !soberano(); if (soberano()) { cargaL = 1; laser->larg = jogo.R.soberLaserLarg; } /* o do Soberano não esquenta: só o ki acaba */ jogo.saida.tocar("olhos_tiro"); jogo.saida.fala(lado, "tiro"); }
void Lutador::atualizarLaser(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; const std::shared_ptr<FeixeE> r = laser; Lutador& o = *alvo; const bool s = soberano(); const char* cr = cfg.corRaio.c_str(); if (!r) { muda(Est::livre); return; }
	// anda e voa devagar enquanto atira
	const V f = frente(); b = f.cruz(UP); b *= it.x; b.soma(f, it.z); if (b.tam() > 1) b.normaliza();
	b *= R.laserAndar; b.y = ((it.subir ? 1 : 0) - (it.descer ? 1 : 0)) * R.laserAndar; vel.rumo(b, amort(8, dt));
	r->t += dt; r->orig = bocaKi(); a = o.meio(); a -= r->orig; a.normaliza(); const double ang = r->dir.angulo(a); if (ang > 0.001) r->dir.rumo(a, std::fmin(1.0, (r->t < 0.12 ? 9 : R.laserGiro * (s ? 1.6 : 1)) * dt / ang)).normaliza();
	dir.set(r->dir.x, 0, r->dir.z); if (dir.tam2() < 0.01) dir.set(0, 0, 1);
	dir.normaliza(); if (r->t < 0.12) return; // os olhos acendem antes
	if (!s) cargaL = std::fmax(0.0, cargaL - dt / R.laserDur);
	ki = std::fmax(0.0, ki - (s ? R.soberLaserKi : R.laserKi) * dt);
	if ((r->som -= dt) <= 0) { r->som = 0.14; jogo.saida.tocar("olhos_laser"); }
	V pt; bool bateu = tracarRaio(*r, dt, pt); const bool dobra = dobrarFeixe(*r, dt, bateu, pt); if (dobra) bateu = false; r->tick -= dt;
	if (r->tick <= 0)
	{
		r->tick += 0.1;
		if (dobra) { o.ki = std::fmax(0.0, o.ki - 0.5); fx(Fx::Impacto, pt, 0.25, 0, "#ffffff"); cavarDobra(*r, 0.36, 0.2); }
		else if (bateu) { Pancada h; h.poder = true; h.dano = 0.1 * (s ? R.soberLaserDano : R.laserDano / R.laserDur); h.dir = r->dir; h.tipo = Tipo::raio; h.de = this; h.conta = r->n++ % 4 == 0; o.receber(h); fx(Fx::Impacto, pt, 0.28 * r->larg, 0, cr); }
		else if (r->solo) { fx(Fx::Impacto, pt, 0.25 * r->larg, 0, cr); fx(Fx::Po, pt, 0.5 * r->larg); }
	}
	if (laser != r) return; // nocauteou o rival
	tremor(s ? 0.14 : 0.06);
	if (it.defesaP || cargaL <= 0 || ki <= 0 || (!it.ki && r->t > 0.3)) { if (cargaL <= 0) jogo.saida.tocar("falhou"); pararRaio(); cdKi = 0.25; muda(it.defesaP ? Est::defesa : Est::livre); }
}
/** o Sopro Congelante */
void Lutador::soprar(const char* aviso)
{
	const Regras& R = jogo.R; muda(Est::sopro); sopro = std::make_shared<SoproE>(); sopro->obj = novoObj(); sopro->alcance = R.soproAlcance; sopro->angulo = R.soproAngulo; sopro->gelo = R.geloDur;
	jogo.saida.tocar("vento"); jogo.saida.aviso(lado, aviso); jogo.saida.fala(lado, "habilidade");
}
/** O cone vale contra o corpo inteiro do rival, dos pés à cabeça e com a largura dele: mirar só na barriga fazia o sopro passar por cima de quem estava colado. Ele nasce no eixo do corpo de quem sopra, na altura da boca, porque o rosto, inclinado para a frente, pode passar do rival */
bool Lutador::soproPega(const SoproE& s, const Lutador& o) const
{
	const double GROSSO = 0.5; const V de(pos.x, corpo->rosto(0).y, pos.z); const int N = 6;
	for (int i = 0; i <= N; i++)
	{
		const V p = V(o.pos.x, o.pos.y + o.cfg.altura * i / N, o.pos.z) - de; const double d = p.tam();
		if (d > s.alcance || (t <= 0.4 && d > (t - 0.32) * 36 + GROSSO)) continue; // no começo o jato ainda está saindo: colado pega na hora, de longe espera chegar
		if (d <= GROSSO) return true;
		const V reto = s.dir * p.ponto(s.dir), desvia = p - reto; const double l = desvia.tam(); // o ponto do corpo mais perto do meio do jato
		if (s.dir.angulo(reto + desvia * (l > GROSSO ? 1 - GROSSO / l : 0)) < s.angulo) return true;
	}
	return false;
}
void Lutador::atualizarSopro(double dt)
{
	const std::shared_ptr<SoproE> s = sopro; Lutador& o = *alvo; vel *= 1 - amort(9, dt); if (!s) { muda(Est::livre); return; }
	if (t < 0.32) { mirar(dt); s->dir = d3; return; }
	if (!s->som) { s->som = true; jogo.saida.tocar("sopro"); }
	s->dir.rumo(d3, amort(1.5, dt)).normaliza();
	if (!s->pegou && soproPega(*s, o)) { s->pegou = true; o.congelar(this, s->dir, s->gelo); }
	if (t > 1.05) { sopro.reset(); muda(Est::livre); }
}
/** O (RT + X), só o Soberano: abre os braços e bate uma palma. O som sai dela numa onda que entorta o espaço na frente dele, varre o chão e joga o rival na terra, de onde quer que ele esteja. O que se vê está em ADKLutador::OndaDaPalma */
void Lutador::baterPalma()
{
	cdPuxa = jogo.R.transHabDescanso; soltou = false; muda(Est::palma); palma = std::make_shared<PalmaE>(); palma->obj = novoObj(); palma->dir = d3;
	jogo.saida.tocar("vento"); jogo.saida.tocar("ar_suga"); jogo.saida.aviso(lado, "Palma Sônica!"); jogo.saida.fala(lado, "palma");
}
void Lutador::atualizarPalma(double dt)
{
	vel *= 1 - amort(9, dt); if (t < jogo.R.soberPalmaPrep) return;
	if (!soltou)
	{
		soltou = true; if (!palma) { muda(Est::livre); return; }
		const V m = (corpo->mao(true) + corpo->mao(false)) * 0.5; palma->solta = true; palma->orig = m; palma->dir = d3; vel.soma(d3, -8); jogo.congelar(0.05); tremor(1);
		for (const char* s : { "punho_forte", "sonico", "barreira_forte", "ar_solta" }) jogo.saida.tocar(s);
		fx(Fx::Barreira, m, 3.2, 0, "#ffffff", m + d3); fx(Fx::Onda, m, 5, 0.3, "#ffffff"); if (!noAr()) { fx(Fx::PoRasteiro, pos, 7, 0.9, "#a98663"); fx(Fx::Po, pos, 2.5); fx(Fx::Marca, pos, 1.8); }
	}
	if (t > jogo.R.soberPalmaPrep + 0.5) muda(Est::livre);
}
/** a frente da onda anda sozinha: vale mesmo que ele já esteja fazendo outra coisa */
void Lutador::levarPalma(double dt)
{
	const Regras& R = jogo.R; const std::shared_ptr<PalmaE> p = palma; Lutador& o = *alvo; p->frente += R.soberPalmaVel * dt;
	const V onde = p->orig + p->dir * p->frente; V l(p->dir.z, 0, -p->dir.x); if (l.tam2() < 0.01) l = V(1, 0, 0); l.normaliza();
	if (const int n_ = static_cast<int>(p->frente / 3.2); n_ != p->po && onde.y - p->frente * 0.4 < 1.2) // a onda se abre: quando a beirada de baixo encosta na terra, o chão levanta atrás dela
	{
		p->po = n_; for (const double q : { -0.42, 0.0, 0.42 }) { V c = onde + l * (q * p->frente); if (hipo(c.x, c.z) > R.raioArena + 6 || (jogo.praca && jogo.muro.em(c.x, c.z) < 0)) { if (jogo.praca && p->frente < 60) if (const V a = c - p->dir * 3.2; jogo.muro.em(a.x, a.z) >= 0) { const V n = jogo.muro.sai(a.x, a.z), m = V(a.x, std::fmax(1.8, onde.y), a.z) - n * jogo.muro.em(a.x, a.z); jogo.baterPredio(m, n, 2.4, 0); } continue; } /* a onda chega num prédio */ c.y = 0; fx(Fx::Po, c, 1.4 + p->frente * 0.05); fx(Fx::Pedra, c, 0.55, 3); }
	}
	V vai = o.meio() - p->orig; const double d = vai.tam();
	if (!p->pegou && d < R.soberPalmaAlcance && d <= p->frente + 0.7 && d > p->frente - 5 && (d < 1.5 || p->dir.angulo(vai) < R.soberPalmaAngulo * (d < 5 ? 1.5 : 1)))
	{
		p->pegou = true; vai.normaliza(); const bool voava = o.noAr(); Pancada h; h.poder = true; h.dano = R.transHab; h.dir = vai; h.tipo = Tipo::forte; h.lanca = 22; h.altura = -1; h.de = this;
		if (const Deu r = o.receber(h); r == Deu::acertou && o.estado == Est::arremessado) // no ar, despenca; no chão, é varrido e cai de costas
		{
			V c(vai.x, 0, vai.z); if (c.tam2() < 0.01) c = dir; c.normaliza(); o.vel = c * (voava ? 9 : 12); o.vel.y = voava ? -40 : 1.4;
			fx(Fx::Onda, o.meio(), 4.5, 0.35, "#ffffff"); jogo.saida.tocar("explosao"); tremor(0.8); if (!voava) { fx(Fx::PoRasteiro, o.pos, 6, 0.9, "#a98663"); fx(Fx::Pedra, o.pos, 0.8, 10); }
		}
	}
	if (p->frente >= R.soberPalmaAlcance) palma.reset();
}
void Lutador::atualizarVolta(double dt)
{
	const Regras& R = jogo.R; const std::shared_ptr<TrovaoE> g = golpeT; Lutador& o = *alvo; if (!g) { muda(Est::livre); return; }
	constexpr double AGACHA = 0.24, SAI = 0.4, VEM = 0.46, LONGE = 170; // segundos de cada trecho e quantos metros ele se afasta antes de sumir
	const auto passa = [&](int fase) { g->fase = fase; g->t = 0; }; const V estava = pos + voo + UP * 0.95; // onde a imagem dele estava, para o risco que ele deixa no ar
	const auto risca = [&] { const V p = pos + voo + UP * 0.95; jogo.saida.relampago(estava, p, "#ffffff", 0.3, 0.3, 0.002); jogo.saida.relampago(estava, p, cfg.corRaio, 0.8, 0.45, 0.004); }; g->t += dt; vel *= 1 - amort(g->fase == 4 ? 5 : 16, dt);
	if (g->fase == 0) // agacha
	{
		g->dir = dir; tremor(0.1 + g->t); if (g->t < AGACHA) return;
		passa(1); for (const char* s : { "decola_forte", "sonico", "barreira_forte" }) jogo.saida.tocar(s);
		tremor(1); fx(Fx::Barreira, meio(), 3.6, 0, "#ffffff", meio() + dir + UP * 0.2); fx(Fx::Onda, meio(), 7, 0.4, "#ffffff"); if (!noAr()) { fx(Fx::PoRasteiro, pos, 10, 1.2, "#a98663"); fx(Fx::Po, pos, 3); fx(Fx::Pedra, pos, 1.1, 16); fx(Fx::Marca, pos, 2.8); }
	}
	if (g->fase == 1) // passa por cima do rival e some no horizonte
	{
		invul = std::fmax(invul, 0.05); vel = V(); const double k = std::fmin(1.0, g->t / SAI), anda = LONGE * std::pow(k, 1.7); voo = g->dir * anda + UP * (3.6 * std::fmin(1.0, k * 9) + 24 * k * k); risca();
		if (!g->passou && anda > dist) { g->passou = true; tremor(0.6); fx(Fx::Po, V(o.pos.x, o.piso, o.pos.z), 2.4); jogo.saida.tocar("esp_vento"); } // o vento da passagem
		if (k < 1) return;
		passa(2); voo = V(); jogo.saida.tocar("ar_some"); return;
	}
	if (g->fase == 2) // a Terra vista do espaço, com o tempo parado para o rival (Partida::simular): um risco de luz dá a volta nela
	{
		invul = std::fmax(invul, 0.05); vel = V(); const double k = std::fmin(1.0, g->t / R.soberVoltaPlaneta), antes = std::fmax(0.0, (g->t - dt) / R.soberVoltaPlaneta); if (g->t - dt < 1e-6) { jogo.saida.tocar("esp_vento"); jogo.saida.tocar("vento"); }
		const V p = Cena::voltaNaTerra(k), q = Cena::voltaNaTerra(antes); jogo.saida.relampago(q, p, "#ffffff", 0.75, 0.5, 0.002); jogo.saida.relampago(q, p, cfg.corRaio, 1.9, 0.38, 0.002); jogo.saida.brilho(p, V(), "#fff1e0", 6.5, 0.07); jogo.saida.brilho(p, V(), cfg.corRaio, 11, 0.07);
		if (k < 1) return;
		passa(3); g->pegou = false; g->ult = o.pos; jogo.saida.tocar("sonico"); jogo.saida.tocar("barreira_forte");
	}
	if (g->fase == 3) // volta por trás de onde saiu, cada vez mais baixo, sempre na direção do rival; no finzinho a mira trava, e quem sai do lugar escapa
	{
		const bool nasce = g->t <= 0; const double k = std::fmin(1.0, g->t / VEM); if (k < 0.62) g->ult = o.pos;
		V r(g->ult.x - pos.x, 0, g->ult.z - pos.z); if (r.tam() < 0.6) r = g->dir; r.normaliza(); g->dir = r; const V chega = g->ult - r * 1.2;
		if (k < 1)
		{
			invul = std::fmax(invul, 0.05); vel = V(); voo = chega - r * (LONGE * (1 - k)) + UP * (18 * std::pow(1 - k, 1.4)) - pos; if (nasce) { vooAntes = voo; const V p = pos + voo; fx(Fx::Barreira, p, 6, 0, "#ffffff", p + r); } else risca();
			tremor(0.15 + 0.7 * k * k); return;
		}
		passa(4); pos = chega; pos.y = std::fmax(jogo.terraEm(pos.x, pos.z), pos.y); voo = V(); dir = r; invul = 0; const V p = o.meio(); jogo.saida.tocar("sonico");
		if ((o.pos - g->ult).tam() > 2.1) { vel = r * 26; jogo.saida.tocar("vento"); if (!noAr()) { fx(Fx::PoRasteiro, pos, 7, 1, "#a98663"); fx(Fx::Po, pos, 3); } return; } // o soco pega só o ar
		Pancada h; h.poder = h.golpe = true; h.dano = R.soberVoltaDano; h.dir = V(r.x, 0.05, r.z).normaliza(); h.tipo = Tipo::forte; h.lanca = R.soberVoltaLanca; h.de = this; const Deu d = o.receber(h); if (estado != Est::volta) return; // a percepção do rival devolveu
		vel = r * 5; if (d == Deu::nada || d == Deu::desviou) return;
		g->pegou = d == Deu::acertou; for (const char* s : { "explosao", "barreira_forte", "punho_forte" }) jogo.saida.tocar(s);
		fx(Fx::Barreira, p, g->pegou ? 6 : 3.4, 0, "#ffffff", p + r); fx(Fx::Onda, p, g->pegou ? 13 : 6, 0.5, "#ffffff"); if (pos.y < 3) { const V solo(p.x, 0, p.z); fx(Fx::PoRasteiro, solo, 13, 1.5, "#a98663"); fx(Fx::Po, solo, 4); fx(Fx::Pedra, solo, 1.3, 24); fx(Fx::Marca, solo, 3.4); }
		if (!g->pegou) { o.vel.soma(r, 20); vel = r * -7; tremor(0.8); jogo.congelar(0.1); return; }
		fx(Fx::Explosao, p, 2.6, 0, cfg.corRaio.c_str()); if (!o.derrotado()) fx(Fx::Quadro, p, 0); jogo.congelar(0.24); tremor(1.3); return;
	}
	if (g->t > (g->pegou ? 0.5 : 0.62)) muda(Est::livre);
}
void Lutador::congelar(Lutador* de, const V& para, double dura)
{
	if (derrotado() || invul > 0 || (emChoque()) || e(estado, { Est::caido, Est::arremessado, Est::congelado })) return;
	if (estado == Est::percepcao) { const V d = desviar(para, 8); fx(Fx::Congela, meio() + d * 1.2, 1, 0, "#d8f7ff", meio() + d * 2.2); return; } // o sopro também vai para o lado
	if (estado == Est::defesa || cdGelo > 0) { vida = std::fmax(1.0, vida - (estado == Est::defesa ? jogo.R.soproDano * jogo.R.defesaPassa * de->multDano : 12)); tCombo = 1.1; vel.soma(para, 10); jogo.saida.tocar("defesa"); return; }
	const Regras& R = jogo.R; pararRaio(); sopro.reset(); const double frio = R.soproDano * de->multDano * abate(); castigo++; vida = std::fmax(1.0, vida - frio); tCombo = 1.1; agressor = de; de->stats.dano += frio; vel = V();
	muda(Est::congelado); tGelo = dura; cdGelo = dura + R.geloDescanso; congelouAgora = true; fx(Fx::Congela, meio(), 1, 0, "#d8f7ff", meio().soma(para, 1)); jogo.saida.tocar("gelo");
}
void Lutador::quebrarGelo() { congelouAgora = false; if (!derrotado()) jogo.saida.fala(lado, "gelo"); fx(Fx::GeloQuebra, meio(), 1, 0, "#d8f7ff"); jogo.saida.tocar("gelo"); }

/* ---- agarrão ---- */
bool Lutador::pegavel(Lutador* de, bool voando)
{
	const Regras& R = jogo.R; if (derrotado() || invul > 0 || (emChoque()) || e(estado, { Est::caido, Est::vitoria, Est::cine, Est::preso }) || (estado == Est::arremessado && !voando)) return false;
	if (estado == Est::percepcao) { const V d = desviar(de->d3, R.percepGolpe); invul = 0.3; de->atordoado = 0.6; de->muda(Est::atingido); de->vel = d * 11; de->nReacao++; muda(Est::livre); return false; } // quem veio pegar é jogado para o lado
	if (janela > 0 && ki >= R.desvioKi) { ki -= R.desvioKi; janela = 0; sumirAtras(); return false; }
	return true;
}
bool Lutador::serPuxado(Lutador* de)
{
	if (!pegavel(de, true)) return false;
	pararRaio(); sopro.reset(); agressor = de; vel = V(); torce = 1; varre = false; zona = "corpo"; atordoado = 3; tCombo = std::fmax(tCombo, 1.1); nReacao++; muda(Est::atingido); return true;
}
bool Lutador::serAgarrado(Lutador* de)
{
	if (!pegavel(de, false)) return false;
	pararRaio(); sopro.reset(); fuga = 0; agressor = de; vel = V(); muda(Est::preso); jogo.saida.fala(lado, "dano"); return true;
}
/** chega junto do rival e o leva: frente e sobe dizem onde ele fica. Quem prende o corpo na mão é ADKLutador::Pegar; aqui é só o lugar dos dois */
void Lutador::pegar(double dt, double frente, double sobe)
{
	Lutador& o = *alvo;
	if (t < 0.12) { V p = o.pos; p.soma(dir, -frente); p.y = std::fmax(jogo.terraEm(p.x, p.z), o.pos.y - sobe); pos.rumo(p, amort(32, dt)); } // quem se mexe é ele: o rival não pula para a mão
	if (embalo > 0.3 && !jogo.pedraEm(o.pos, 0.7) && hipo(o.pos.x, o.pos.z) < jogo.R.raioArena - 2) { pos.soma(dir, embalo * dt); o.pos.soma(dir, embalo * dt); embalo *= std::exp(-7 * dt); } // o peso da chegada arrasta os dois
	if (t >= 0.12) { o.pos = pos; o.pos.soma(dir, frente); o.pos.y = std::fmax(jogo.terraEm(o.pos.x, o.pos.z), pos.y + sobe); }
	o.dir = -dir;
}

/** agarra pelo pescoço, tira do chão com um braço só, bate três vezes e crava o rival de costas no chão. As poses estão em pegada e preso_pegada */
void Lutador::atualizarAgarrao(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; vel = V(); if (o.estado != Est::preso) { muda(Est::livre); return; }
	auto s = [](double x) { return x * x * (3 - 2 * x); }; auto lim = [](double x) { return std::fmin(1.0, std::fmax(0.0, x)); };
	auto passou = [&](double q) { return t >= q && t - dt < q; };
	if (cfg.portoes && portao >= 1)
	{
		// 6º / 8º Portão — LÓTUS COM BANDAGENS: prende o rival, gira subindo no ar em espiral azul e despenca quebrando o chão todo!
		invul = std::fmax(invul, 0.05); aura = 1.0;
		const double angGiro = 17.5 * dt;
		const double cs = std::cos(angGiro), sn = std::sin(angGiro);
		dir.set(dir.x * cs - dir.z * sn, 0, dir.x * sn + dir.z * cs); dir.normaliza();
		if (t < 0.72)
		{
			pos.y += 14.5 * dt;
			if (passou(0.15) || passou(0.38) || passou(0.60))
			{
				fx(Fx::Onda, meio(), 3.2, 0.25, "#e6f5ff"); jogo.saida.tocar("vento");
			}
			pegar(dt, 0.72, 0.28);
			return;
		}
		// Mergulha girando de cabeça para baixo direto no chão!
		pos.y = std::fmax(piso, pos.y - 36.0 * dt);
		pegar(dt, 0.68, 0.12);
		if (passou(0.75)) { jogo.saida.tocar("decola_forte"); fx(Fx::Onda, meio(), 4.5, 0.3, "#38b6ff"); }
		if (pos.y <= piso + 0.12 || t > 1.38)
		{
			pos.y = piso; o.pos.y = piso; muda(Est::livre); cdKi = 0.25; o.invul = 0; o.muda(Est::atingido); const V p = o.pos;
			Pancada h; h.poder = true; h.dano = R.transHab; h.dir = V(dir.x, -0.7, dir.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 34; h.altura = -1; h.de = this; h.fim = true; o.receber(h); fx(Fx::Quadro, p, 0);
			fx(Fx::Explosao, p, 4.2, 0, "#38b6ff"); fx(Fx::Onda, p, 9.0, 0.45, "#ffffff"); fx(Fx::Onda, p, 6.2, 0.38, "#1e90ff");
			fx(Fx::Pedra, p, 1.2, 28); fx(Fx::Po, p, 6.5); fx(Fx::Marca, p, 4.6); fx(Fx::PoRasteiro, p, 10.5, 1.2, "#a98663");
			tremor(1.25); jogo.congelar(0.14); jogo.saida.tocar("explosao"); jogo.saida.tocar("barreira_forte");
			jogo.saida.aviso(lado, portao >= 2 ? "LÓTUS OCULTA!" : "LÓTUS PRIMÁRIA!");
		}
		return;
	}
	const double cai = lim((t - 1.17) / 0.11); invul = std::fmax(invul, 0.05);
	pegar(dt, 1.15 - 0.6 * s(lim((t - 0.08) / 0.24)) + 0.35 * cai * cai, (0.12 * s(lim((t - 0.18) / 0.14)) + 0.2 * s(lim((t - 0.92) / 0.14))) * (1 - cai));
	if (passou(0.2)) { jogo.saida.tocar("vento"); if (!noAr()) { fx(Fx::Po, o.pos, 1.4); fx(Fx::Pedra, o.pos, 0.35, 5); } } // os pés saem do chão
	if (passou(0.94)) { jogo.saida.tocar("vento"); if (!noAr()) fx(Fx::Po, pos, 0.8); }
	if (nBate < 3 && t > 0.44 + nBate * 0.19) // três socos com a mão livre
	{
		nBate++; const double d = R.agarraSoco * multDano * o.abate(); o.castigo++; o.vida = std::fmax(1.0, o.vida - d); o.brilhoHit = 0.08; o.comboTomado++; stats.golpes++; stats.dano += d; stats.maiorCombo = std::max(stats.maiorCombo, o.comboTomado);
		fx(Fx::Impacto, o.meio(), 0.5); tremor(0.25); jogo.congelar(0.06); jogo.saida.tocar("punho"); if (nBate == 1) jogo.saida.fala(lado, "ataque");
	}
	if (t > 1.29) // e esmaga no chão
	{
		muda(Est::livre); cdKi = 0.3; o.invul = 0; o.muda(Est::atingido); const V p = o.pos;
		Pancada h; h.poder = true; h.dano = R.agarraDano; h.dir = V(dir.x, -0.5, dir.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 26; h.altura = -1; h.de = this; h.fim = true; o.receber(h);
		if (!noAr()) { fx(Fx::Explosao, p, 2.2); fx(Fx::Pedra, p, 0.9, 16); fx(Fx::Po, p, 4); fx(Fx::Marca, p, 2.2); fx(Fx::PoRasteiro, p, 6, 0.9, "#a98663"); tremor(0.9); jogo.congelar(0.1); jogo.saida.tocar("explosao"); }
	}
}

/** agarrão do Raff: segura pelo rosto, ergue, crava no chão (no ar, mergulha com ele), corre esfregando o rival de costas no chão e estoura uma esfera à queima-roupa */
void Lutador::atualizarArrasto(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; if (o.estado != Est::preso) { vel = V(); muda(Est::livre); return; }
	const char* cr = cfg.corRaio.c_str(); invul = std::fmax(invul, 0.05); double frente = 0.67; bool fim = t > 3.6;
	auto lim = [](double x) { return std::fmin(1.0, std::fmax(0.0, x)); }; auto s = [](double x) { return x * x * (3 - 2 * x); };
	if (arrasto <= 0 && (t < R.arrastaErgue || pos.y > piso + 0.05)) // ergue pelo rosto e desce com ele
	{
		constexpr double BAIXA = 0.38; const double cai = lim((t - BAIXA) / (R.arrastaErgue - BAIXA)); vel = V();
		if (t - dt < 0.14 && t >= 0.14) { jogo.saida.tocar("vento"); if (!noAr()) { fx(Fx::Po, o.pos, 1.4); fx(Fx::Pedra, o.pos, 0.35, 5); } }
		if (t > BAIXA && pos.y > piso) // de muito alto, mergulha; perto do chão, chega junto com a pancada
		{
			if (pos.y - piso > 1.4) { vel = dir * 20; vel.y = -36; } else vel.y = (piso - pos.y) / std::fmax(dt, R.arrastaErgue - t);
			const double r = hipo(pos.x + vel.x * dt, pos.z + vel.z * dt); if (r > R.raioArena - 2) vel.x = vel.z = 0;
		}
		pegar(dt, 1.1 - 0.5 * s(lim((t - 0.08) / 0.18)) + 0.25 * cai, 0.3 * s(lim((t - 0.12) / 0.2)) * (1 - cai)); o.pos.soma(vel, dt); o.pos.y = std::fmax(piso, o.pos.y); return;
	}
	{
		if (arrasto <= 0) { pos.y = piso; tremor(0.9); jogo.congelar(0.07); jogo.saida.tocar("explosao"); jogo.saida.tocar("decola_forte"); fx(Fx::Onda, o.pos, 4, 0.3, "#ffffff"); fx(Fx::Pedra, o.pos, 0.9, 14); fx(Fx::Po, o.pos, 3); fx(Fx::Marca, o.pos, 1.8); }
		const double antes = arrasto; arrasto += dt; auto passou = [&](double cada) { return std::floor(arrasto / cada) != std::floor(antes / cada); };
		vel = dir * (R.arrastaVel * std::fmin(1.0, 0.5 + arrasto * 3)); tremor(0.3);
		const V rosto = o.pos + dir * 0.7;
		if (passou(0.05)) { fx(Fx::Po, rosto, 1.3); fx(Fx::Pedra, rosto, 0.7, 3); }
		if (passou(0.1)) { fx(Fx::Marca, rosto, 1.3); jogo.saida.tocar("voo"); }
		if (Pedra* q = jogo.pedraEm(o.pos + dir * 1.1, 0.6)) { jogo.varar(*q, o.pos, dir, 1.7, 26); if (jogo.t - o.tVarou > 0.5) { jogo.saida.tocar("explosao"); jogo.congelar(0.05); o.vida = std::fmax(1.0, o.vida - 20 * multDano); } o.tVarou = jogo.t; }
		if (nBate < 3 && arrasto > 0.1 + nBate * 0.2)
		{
			nBate++; const double d = R.arrastaSoco * multDano * o.abate(); o.castigo++; o.vida = std::fmax(1.0, o.vida - d); o.brilhoHit = 0.08; o.comboTomado++; stats.golpes++; stats.dano += d; stats.maiorCombo = std::max(stats.maiorCombo, o.comboTomado);
			fx(Fx::Impacto, rosto, 0.4); jogo.saida.tocar("punho"); if (nBate == 1) jogo.saida.fala(lado, "ataque");
		}
		fim = fim || arrasto > R.arrastaDur || hipo(pos.x + vel.x * dt, pos.z + vel.z * dt) > R.raioArena - 2;
	}
	V eu = pos + vel * dt; eu.y = std::fmax(jogo.terraEm(eu.x, eu.z), eu.y); o.pos = eu + dir * frente; o.pos.y = eu.y; o.dir = -dir;
	if (!fim) return;
	// a esfera estoura entre a mão e o rosto, e o rival sai voando
	const V p = o.pos + dir * 0.7; vel = dir * -7; muda(Est::livre); cdKi = 0.3; o.invul = 0; o.muda(Est::atingido);
	Pancada h; h.poder = true; h.dano = R.arrastaDano; h.dir = V(dir.x, 0.28, dir.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 30; h.de = this; h.fim = true; o.receber(h);
	fx(Fx::Explosao, p, 3.6, 0, cr); fx(Fx::Onda, p, 6, 0.35, cr); fx(Fx::Onda, p, 3.6, 0.3, "#ffffff"); tremor(0.9); jogo.congelar(0.1); jogo.saida.tocar("explosao"); jogo.saida.tocar("blast_forte");
	if (!noAr()) { fx(Fx::Pedra, p, 1.1, 20); fx(Fx::Po, p, 4); fx(Fx::PoRasteiro, p, 8, 1, "#a98663"); fx(Fx::Marca, p, 2.8); }
}

/* ---- o arremesso no fim do combo ---- */
bool Lutador::agarrarNoCombo()
{
	Lutador& o = *alvo; if (dist > 2.1 || !o.serAgarrado(this)) return false; // o desvio e a percepção dele valem aqui como em qualquer agarrão (pegavel)
	embalo = std::fmin(5.0, std::fmax(0.0, vel.ponto(dir))); vel = V(); acertou = conectou = true; vazio = false; buffer = 0; nBate = 0; arrasto = 0; joga = {}; joga.ativo = true; muda(Est::agarrando);
	jogo.saida.tocar("punho_forte"); if (!o.noAr()) fx(Fx::Po, o.pos, 1); tremor(0.3); jogo.congelar(0.07); return true;
}
void Lutador::mirarArremesso(const Comandos& it)
{
	const V olha = V(dir.x, 0, dir.z).normaliza(), f = frente(); V quer = f.cruz(UP) * it.x + f * it.z; quer.y = 0; const double z = nivelZ(it.z);
	const bool aponta = quer.tam() > 0.3 && !(z != 0 && z == zPreso && std::fabs(it.x) < 0.3); if (aponta) quer.normaliza(); else quer = olha; // a direção segurada desde o começo do combo era do golpe, não da mira
	joga.que = 0; joga.de = olha; joga.para = quer; double melhor = 1e9; const double y = pos.y; const V peito = pos + V(0, 0.9, 0);
	/* custo: metros até lá e o quanto sai do rumo pedido. Sem direção, vale quase só a distância */
	auto disputa = [&](int que, const V& d, double s, const V& onde, double chega, double extra)
	{
		const double ang = std::acos(std::fmax(-1.0, std::fmin(1.0, d.ponto(quer)))); if (s > JOGA_LONGE || (aponta && ang > 1.05)) return; const double custo = s + ang * (aponta ? 16 : 3.5) + extra + (s < 4 ? (4 - s) * 2 : 0); if (custo >= melhor) return;
		melhor = custo; joga.que = que; joga.para = d; joga.alvo = onde; joga.vel = std::fmin(66.0, chega + 0.75 * s); // 0,75: o que o ar tira por metro, em voarLonge
	};
	if (jogo.praca)
	{
		const int embaixo = jogo.predioEm(pos, 0); if (embaixo >= 0 && jogo.acimaDosPredios(pos) && y - jogo.D.predios[embaixo].alto < JOGA_LONGE) { const double h = std::fmax(3.0, (y - jogo.D.predios[embaixo].alto) * 0.9); disputa(4, quer, h, V(pos.x, jogo.D.predios[embaixo].alto, pos.z) + quer * h, 40, 5); } // em cima de um prédio: contra o telhado
		for (int i = 0; i < 40; i++)
		{
			const double g = i * 0.15707963; const V d(std::sin(g), 0, std::cos(g)); const double s = jogo.parede(peito, d, JOGA_LONGE, 0.6); if (s >= JOGA_LONGE || s < 0.6) continue;
			const V m = peito + d * s, n = jogo.costasDaParede(m, d); const double reto = -d.ponto(n); if (reto < 0.55 || hipo(m.x, m.z) > jogo.R.raioArena - 0.5) continue; // de raspão ele só escorrega na fachada
			V onde(m.x, y, m.z); if (const int k = jogo.predioEm(m, 3); k >= 0) { const double alto = jogo.D.predios[k].alto; if (y > alto - 2.5) { onde.y = std::fmax(1.0, alto - 3.5); if (y - onde.y > s * 1.4 + 3) continue; } } // voa mais alto do que o prédio: joga para baixo, contra a última fileira de janelas
			disputa(1, d, s, onde, 32 / reto, (1 - reto) * 14);
		}
	}
	const double livre_ = 0.5; for (const Pedra& q : jogo.pedras)
	{
		if (!q.viva || q.h < 1.6) continue; V d(q.x - pos.x, 0, q.z - pos.z); const double l = d.tam(), rmax = q.forma ? q.forma->rmax : q.r, onde = std::fmin(std::fmax(y, 0.2), std::fmax(0.2, q.h - 2)); if (l < 1 || l - rmax > JOGA_LONGE) continue; d *= 1 / l;
		double s = std::fmax(0.0, l - rmax - 0.3); while (s < l && jogo.fundoNaPedra(q, V(pos.x + d.x * s, onde + 0.9, pos.z + d.z * s)) < -0.2) s += 0.2; if (s >= l || s < 0.6 || y - onde > s * 0.8 + 2) continue; // a forma de verdade dela, nessa altura
		if (jogo.praca && jogo.muroAte(peito, d, s, livre_) < s - 0.3) continue; // há um prédio no caminho
		disputa(2, d, s, V(pos.x + d.x * s, onde, pos.z + d.z * s), 36, 0); // chega a menos de pedraVara: fica cravado nela em vez de atravessar
	}
	for (const Carro& c : jogo.carros)
	{
		if (c.descanso > 0 || c.pos.y < 0 || y - c.pos.y > 14) continue; V d = c.pos + c.vel * 0.7 - pos; d.y = 0; const double l = d.tam(); if (l < 2.5 || l > 20) continue; d *= 1 / l; if (jogo.praca && jogo.muroAte(peito, d, l, livre_) < l - 0.3) continue;
		disputa(3, d, l - 1, V(c.pos.x + c.vel.x * 0.7, std::fmax(0.1, c.pos.y - 0.6), c.pos.z + c.vel.z * 0.7) - d, 30, 7);
	}
	if (!joga.que) { joga.vel = 48; joga.alvo = V(); } // nada por perto: longe, no rumo dele
}
/** agarra pelo pescoço, tira do chão, vira para a estrutura, torce o corpo inteiro para trás e arremessa. As poses estão em jogada e preso_jogada; a mão que segura, em ADKLutador::Pegar */
void Lutador::atualizarArremesso(double dt, const Comandos& it)
{
	Lutador& o = *alvo; vel = V(); if (o.estado != Est::preso) { muda(Est::livre); return; }
	auto lim = [](double x) { return std::fmin(1.0, std::fmax(0.0, x)); }; auto s = [&](double x) { x = lim(x); return x * x * (3 - 2 * x); }; auto passou = [&](double q) { return t >= q && t - dt < q; }; invul = std::fmax(invul, 0.05);
	if (passou(0.16)) { jogo.saida.tocar("vento"); if (!o.noAr()) { fx(Fx::Po, o.pos, 1.2); fx(Fx::Pedra, o.pos, 0.35, 4); } } // os pés saem do chão
	if (passou(JOGA_VIRA)) mirarArremesso(it);
	if (t >= JOGA_VIRA) { const double era = std::atan2(joga.de.x, joga.de.z), vai = std::atan2(joga.para.x, joga.para.z) - era, g = era + std::atan2(std::sin(vai), std::cos(vai)) * s((t - JOGA_VIRA) / (JOGA_ARMA - JOGA_VIRA)); dir.set(std::sin(g), 0, std::cos(g)); }
	const double arma = s((t - JOGA_ARMA + 0.06) / 0.24), solta = lim((t - JOGA_SOLTA + 0.15) / 0.15), volta = 1.15 * arma * (1 - solta * solta), alto = 0.28 * s((t - 0.14) / 0.2) + 0.12 * arma; // volta: o rival vai para o lado direito dele enquanto o corpo torce e volta de uma vez
	pegar(dt, 1.1 - 0.5 * s((t - 0.05) / 0.18), alto);
	if (t >= 0.12) { const V l = dir.cruz(UP), fora = dir * std::cos(volta) + l * std::sin(volta); o.pos = pos + fora * (0.62 + 0.2 * solta); o.pos.y = std::fmax(jogo.terraEm(o.pos.x, o.pos.z), pos.y + alto); o.dir = -fora; }
	if (passou(JOGA_SOLTA - 0.15)) { jogo.saida.tocar("vento"); jogo.saida.fala(lado, "forte"); }
	if (t < JOGA_SOLTA) return;
	// larga
	const Golpe& g = golpe && golpe->agarra ? *golpe : jogo.D.investida; if (no && !no->nome.empty()) { jogo.combo(this, no->nome); if (no->nome != ultimoCombo) ganharHab(jogo.R.comboNovo); ultimoCombo = no->nome; }
	const V d = joga.para; muda(Est::livre); cdKi = 0.3; vel = d * 3; o.invul = o.janelaS = 0; o.muda(Est::atingido); Pancada h; h.dano = g.dano * braco(); h.dir = d; h.tipo = Tipo::forte; h.lanca = joga.vel; h.golpe = true; h.de = this; h.fim = true;
	const V de = o.pos; if (o.receber(h) == Deu::acertou && o.estado == Est::arremessado) // o voo é calculado para o corpo chegar ao alvo, e não só para sair com força
	{
		jogo.gelo = std::fmin(jogo.gelo, 0.07); o.quicou = false; o.tVarou = -9; o.tJogado = jogo.t; const double v = joga.vel; o.vel = d * v; o.vel.y = std::fmin(9.0, 3 + v * 0.1);
		if (joga.que) { V falta = joga.alvo - de; const double sobe = falta.y; falta.y = 0; const double s_ = std::fmax(0.5, falta.ponto(d)), k = 0.75, gasta = std::fmin(0.92, s_ * k / v), T = -std::log(1 - gasta) / k; o.vel = d * v; o.vel.y = std::fmax(-45.0, std::fmin(22.0, (sobe + 9 * T / k) * k / gasta - 9 / k)); }
	}
	if (!noAr()) { fx(Fx::PoRasteiro, pos, 4, 0.6, "#a98663"); fx(Fx::Po, pos, 1.4); } jogo.saida.tocar("dash");
}

void Lutador::martelo(double q, double& alto, double& lat)
{
	const auto s = [](double x) { x = std::fmin(1.0, std::fmax(0.0, x)); return x * x * (3 - 2 * x); }; constexpr double ULTIMA = MART_BATE + 2 * MART_CADA;
	if (q < MART_ERGUE) { alto = 0.5 * s(q / MART_ERGUE); lat = 0; return; } // pendurado pelo rosto, na frente
	if (q < MART_BATE) { const double u = (q - MART_ERGUE) / (MART_BATE - MART_ERGUE), c = std::fmax(0.0, (u - 0.5) / 0.5); alto = u < 0.5 ? 0.5 + 0.5 * s(u / 0.5) : 1 - c * c; lat = -s(u); return; }
	if (q < ULTIMA) // de um lado para o outro, por cima da cabeça: fica um instante cravado no chão, sobe e desce cada vez mais depressa
	{
		const int k = q < MART_BATE + MART_CADA ? 0 : 1; const double u = std::fmax(0.0, (q - MART_BATE - k * MART_CADA) / MART_CADA - 0.18) / 0.82, g = 3.14159265358979 * std::pow(u, 1.5); alto = std::sin(g); lat = (k ? 1 : -1) * std::cos(g); return;
	}
	const double u = s((q - ULTIMA - 0.1) / (MART_SOBE - ULTIMA - 0.1)); alto = 0.5 * u; lat = -(1 - u); // tira do buraco e põe na frente do rosto
}
/** o agarrão do Raff Lendário: usa o rival de martelo no chão, para um lado e para o outro, e estoura a energia na cara dele */
void Lutador::atualizarMartelo(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; vel = V(); if (o.estado != Est::preso) { muda(Est::livre); return; }
	const char* cr = cfg.corRaio.c_str(); const char* const terra = "#a98663"; invul = std::fmax(invul, 0.05); double alto, lat; martelo(t, alto, lat); auto passou = [&](double q) { return t >= q && t - dt < q; };
	if (ergueu > piso + 0.1 && t < MART_BATE) { const double q = std::fmin(1.0, std::fmax(0.0, (t - 0.16) / (MART_BATE - 0.16))); pos.y = piso + (ergueu - piso) * (1 - q * q); } else if (t >= MART_BATE) pos.y = piso; // pegou no ar: desce com ele, e a primeira pancada é a da queda
	if (t < MART_ERGUE) { const double q = std::fmin(1.0, t / 0.26); pegar(dt, 1.15 - 0.5 * q * q * (3 - 2 * q), alto * 0.7); if (passou(0.14)) jogo.saida.tocar("vento"); return; }
	const V lado_ = dir.cruz(UP); V fora = dir * 0.6 + lado_ * (lat * 1.15); o.pos = pos + fora; o.pos.y = std::fmax(jogo.terraEm(o.pos.x, o.pos.z), pos.y + alto * 1.6); fora.normaliza(); o.dir = -fora;
	if (passou(MART_BATE - 0.24) || passou(MART_BATE + MART_CADA * 0.45) || passou(MART_BATE + MART_CADA * 1.45)) jogo.saida.tocar("vento");
	if (nBate < 3 && t >= MART_BATE + nBate * MART_CADA)
	{
		nBate++; const double d = R.lendaMarteloSoco * multDano * o.abate(); o.castigo++; o.vida = std::fmax(1.0, o.vida - d); o.brilhoHit = 0.08; o.comboTomado++; stats.golpes++; stats.dano += d; stats.maiorCombo = std::max(stats.maiorCombo, o.comboTomado);
		const V p(o.pos.x, piso, o.pos.z); fx(Fx::Onda, p, 4 + 1.5 * nBate, 0.32, "#ffffff"); fx(Fx::Marca, p, 2.5 + 0.6 * nBate); fx(Fx::Detritos, p, 0.55 + 0.2 * nBate, 5 + nBate, terra, p); fx(Fx::Pedra, p, 1.1, 12); fx(Fx::Po, p, 2); fx(Fx::PoRasteiro, p, 4 + 1.5 * nBate, 0.8, terra);
		jogo.arrasar(p, 0, 4 + nBate, 0.3 + 0.15 * nBate, cfg.corRaio); jogo.soprarCarros(p, 6 + nBate, 14, this); if (nBate == 3) jogo.soprarVidros(p, 16);
		jogo.saida.tocar("explosao"); jogo.saida.tocar("punho_forte"); if (nBate == 3) jogo.saida.tocar("estrondo"); if (nBate == 1) jogo.saida.fala(lado, "ataque"); tremor(0.7 + 0.15 * nBate); jogo.congelar(0.05 + 0.02 * nBate);
	}
	if (passou(MART_SOBE - 0.08)) { jogo.saida.tocar("carga"); jogo.saida.tocar("ki"); fx(Fx::Suga, o.meio(), 3); }
	if (t < MART_FIM) return;
	// à queima-roupa
	const V p = o.meio() + V(0, 0.4, 0); vel = dir * -6; muda(Est::livre); cdKi = 0.3; o.invul = 0; o.muda(Est::atingido); Pancada h; h.poder = true; h.dano = std::fmax(0.0, R.transHab - 3 * R.lendaMarteloSoco); h.dir = V(dir.x, 0.22, dir.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 46; h.de = this; h.fim = true; o.receber(h); fx(Fx::Quadro, p, 0);
	fx(Fx::Explosao, p, 3.4, 0, cr); fx(Fx::Onda, p, 8, 0.4, "#ffffff"); fx(Fx::Barreira, p + dir * 2, 2.6, 0, "#ffffff", p + dir * 3);
	fx(Fx::Marca, V(p.x, piso, p.z), 3.4); fx(Fx::Pedra, pos, 1.3, 22); fx(Fx::PoRasteiro, V(pos.x, piso, pos.z), 8, 0.9, terra); jogo.arrasar(o.pos, 0, 9, 0.6, cfg.corRaio); jogo.soprarCarros(p, 12, 22, this); jogo.soprarVidros(p, 20); tremor(1); jogo.congelar(0.12); for (const char* s : { "explosao", "blast_forte", "barreira_forte" }) jogo.saida.tocar(s);
}

/** o coração em chamas do Mario: com pouca vida ele bate mais forte até o fim do round */
void Lutador::enfurecer()
{
	furioso = true; ki = std::fmin(jogo.R.ki, ki + jogo.R.furiaKi); casca = cfg.couraca; invul = std::fmax(invul, 0.35); const char* cr = cfg.corRaio.c_str();
	jogo.saida.aviso(lado, "CORAÇÃO EM CHAMAS!"); jogo.saida.tocar("brasa_pulso"); fx(Fx::FogoGolpe, meio(), 1.8, 0, "#ff9a3c"); jogo.saida.fala(lado, "furia"); jogo.saida.tocar("brasa_explosao"); jogo.congelar(0.08); tremor(1);
	fx(Fx::Onda, meio(), 9, 0.5, cr); fx(Fx::Onda, meio(), 5, 0.35, "#ffffff"); fx(Fx::Explosao, meio(), 2.6, 0, cr); if (!noAr()) { fx(Fx::PoRasteiro, pos, 9, 1.2, "#a98663"); fx(Fx::Pedra, pos, 1.2, 16); fx(Fx::Marca, pos, 2.4); }
}
/** couraça: golpe leve não interrompe a pancada pesada nem o poder que ele está carregando; dói um pouco menos e gasta uma camada */
bool Lutador::aguentar(const Pancada& h, double dano, const V& p)
{
	if (casca <= 0 || !h.golpe || h.lanca || h.quebra || h.fim || h.tipo == Tipo::raio || h.tipo == Tipo::rajada || !e(estado, { Est::ataque, Est::segurando, Est::bola, Est::agarrar, Est::raio, Est::ki, Est::laser, Est::sopro, Est::palma, Est::mare, Est::tigre, Est::lanca, Est::algema })) return false;
	if (estado == Est::ataque && (!golpe || !golpe->lanca)) return false; // só segura quem já vem com a pancada pesada ou carregando um poder: soco leve troca de igual para igual
	dano *= jogo.R.couracaDano; if (vida <= dano) return false;
	casca--; cdCasca = jogo.R.couracaVolta; vida -= dano; brilhoHit = 0.08; tCombo = 1.1; agressor = h.de; h.de->stats.dano += dano; vel.soma(h.dir, 1.5);
	if (h.conta) { comboTomado++; h.de->stats.golpes++; h.de->stats.maiorCombo = std::max(h.de->stats.maiorCombo, comboTomado); }
	if (h.poder || !h.golpe) { fx(Fx::Impacto, p, 0.3, 0, cfg.corRaio.c_str()); fx(Fx::Onda, p, casca ? 1.5 : 2.6, 0.2, cfg.corRaio.c_str()); }
	jogo.saida.tocar("defesa"); jogo.saida.tocar("punho"); jogo.congelar(0.05); return true;
}

/** o corpo reage ao lugar e ao lado em que o golpe pegou; só visual */
void Lutador::sentir(const Pancada& h)
{
	const Golpe* g = h.golpe && h.de->golpe && !h.de->golpe->membro.empty() ? h.de->golpe : nullptr; const bool costas = h.dir.x * dir.x + h.dir.z * dir.z > 0.3, raj = h.tipo == Tipo::rajada || h.tipo == Tipo::raio;
	zona = h.altura ? "cabeca" : g ? g->zona : "corpo"; torce = (g ? -g->lado : chute ? 1 : -1) * (costas ? -1 : 1); varre = (g && g->varre) || (h.golpe && h.de->golpe && h.de->golpe->gira != 0);
	nReacao++; forcaReacao = raj ? 0.45 : h.lanca ? 1.7 : 1;
}
V Lutador::paraOLado(const V& vinha) const
{
	V d(vinha.x, 0, vinha.z); if (d.tam2() < 0.01) d = -dir; d.y = 0; d.normaliza(); V r = d.cruz(UP) * (0.93 * ladoDesvio) + d * 0.3; r.y = 0.17; return r.normaliza(); // um pouco para cima: não morre no chão
}
V Lutador::desviar(const V& vinha, double custa, bool leve)
{
	const bool novo = tDesvio > 0.7; ladoDesvio = -ladoDesvio; tDesvio = 0; ki = std::fmax(0.0, ki - custa); const V d = paraOLado(vinha), p = meio() + d * 0.45;
	fx(Fx::Impacto, p, leve ? 0.2 : 0.5, 0, "#ffffff"); jogo.saida.tocar(leve ? "defesa" : "contra"); if (novo) jogo.saida.aviso(lado, "PERCEPÇÃO!"); jogo.saida.fala(lado, "esquiva");
	if (!leve) { fx(Fx::Onda, p, 2.4, 0.25, "#ffffff"); jogo.congelar(0.05); tremor(0.25); }
	return d;
}
bool Lutador::dobrarFeixe(FeixeE& r, double dt, bool bateu, V& pt)
{
	Lutador& o = *alvo; if (!bateu || o.estado != Est::percepcao || o.derrotado()) { r.refletiu = false; return false; }
	if (!r.refletiu) { r.refletiu = true; r.compR = 0; o.desviar(r.dir, 4); }
	o.tDesvio = std::fmin(o.tDesvio, 0.05); // o braço fica no lugar enquanto o raio durar
	r.comp = std::fmax(0.5, r.comp - 0.55); pt = r.orig + r.dir * r.comp; r.origR = pt; r.dirR = o.paraOLado(r.dir); r.rochaR = false; double max = std::fmin(90.0, r.compR + jogo.R.raioVel * dt);
	for (double s = 0.6; s < max; s += 0.4) if (jogo.pedraNoTiro(pt + r.dirR * s)) { max = s; r.rochaR = true; break; }
	r.compR = std::fmax(0.5, max); return true;
}
void Lutador::cavarDobra(const FeixeE& r, double raio, double forca)
{
	if (!r.rochaR) return; const V p = r.origR + r.dirR * r.compR; fx(Fx::Impacto, p, 0.5, 0, cfg.corRaio.c_str());
	if (Pedra* q = jogo.pedraNoTiro(p)) jogo.ferir(*q, p, p + r.dirR * 1.2, raio, 1, forca, r.dirR * (forca > 0.5 ? 9 : 2), cfg.corRaio);
}
/** devolve o que aconteceu com a pancada */
bool Lutador::escaldar(double dano, const V& de)
{
	if (derrotado() || invul > 0 || e(estado, { Est::caido, Est::vitoria, Est::espera, Est::cine, Est::preso, Est::especial, Est::transformando, Est::percepcao })) return false; // a percepção sente o jato vindo
	const double d = std::fmin(estado == Est::defesa ? dano * jogo.R.defesaPassa : dano, std::fmax(0.0, vida - 1)); vida -= d; brilhoHit = 0.08; if (jogo.treino) tCombo = std::fmax(tCombo, 1.1); // no Treino a vida não volta na hora
	if (estado == Est::livre || estado == Est::defesa) { V fora(pos.x - de.x, 0, pos.z - de.z); if (fora.tam2() < 0.01) fora = -dir; fora.normaliza(); vel.soma(fora, 6); }
	fx(Fx::Impacto, meio(), 0.3, 0, "#ff7a1a"); jogo.saida.tocar("fogo"); return true;
}
Deu Lutador::receber(Pancada h)
{
	const Regras& R = jogo.R; const V p = meio().soma(h.dir, -0.35); const bool leveRajada = h.tipo == Tipo::rajada;
	if (derrotado() || invul > 0 || e(estado, { Est::caido, Est::vitoria, Est::cine, Est::preso })) return Deu::nada;
	if (h.golpe && janelaS > 0 && estado == Est::atingido) // Super Contra-ataque
	{
		janelaS = 0; invul = 0.4; comboTomado = 0; vel = V(); jogo.saida.aviso(lado, "SUPER CONTRA-ATAQUE!"); jogo.saida.tocar("contra"); jogo.congelar(0.12); jogo.saida.fala(lado, "contra");
		atacar(0, prepara(*estilo().forte.at(0), [](Golpe& f) { f.bate = 0.001; f.altura = 0; f.carga = 0.4; })); acertou = true;
		Pancada q; q.dano = 40; q.dir = -h.dir; q.tipo = Tipo::forte; q.lanca = 30; q.de = this; h.de->receber(q); return Deu::desviou;
	}
	if (estado == Est::percepcao && h.tipo != Tipo::raio && !h.fim && !h.quebra && h.de->estado != Est::especial) // o Ultimate passa pela percepção
	{
		if (h.poder && !h.golpe) { desviar(h.dir, leveRajada ? 1.5 : 8, leveRajada); return Deu::refletiu; }
		if (!h.golpe) { ki -= leveRajada ? 1.5 : 8; fx(Fx::Impacto, p, 0.15, 0, "#ffffff"); jogo.saida.tocar("defesa"); return Deu::defendeu; }
		ki -= R.percepGolpe; invul = 0.25; jogo.saida.tocar("contra"); fx(Fx::Impacto, p, 0.4, 0, "#ffffff"); jogo.saida.aviso(lado, "PERCEPÇÃO!"); jogo.saida.fala(lado, "esquiva"); jogo.congelar(0.06);
		Lutador& q = *h.de; q.atordoado = 0.6; q.vel = h.dir; q.vel *= 3; if (h.poder) q.vel = desviar(h.dir, 0) * 14; // o Passo do Trovão sai pela lateral
		 q.tCombo = 0.6; q.muda(Est::atingido); q.nReacao++; muda(Est::livre); return Deu::desviou;
	}
	if (h.tipo != Tipo::raio && !h.fim && janela > 0 && ki >= R.desvioKi && (e(estado, { Est::livre, Est::defesa, Est::atingido }) || (estado == Est::arremessado && h.de->caca.ativo && h.de->caca.etapa > 0))) // caçado no ar, dá para escapar da segunda etapa em diante
	{
		ki -= R.desvioKi; janela = 0; cdJanela = 0; if (leveRajada) { fx(Fx::Sumico, pos); jogo.saida.tocar("sumir"); invul = 0.3; } else { sumirAtras(); jogo.saida.fala(lado, "esquiva"); }
		return Deu::desviou;
	}
	// combo longo demais sempre termina em arremesso: ninguém fica preso
	if (h.tipo == Tipo::leve && comboTomado >= 11 && estado != Est::defesa && !h.de->caca.ativo) h.lanca = 26;
	double dano = h.dano * h.de->multDano * (h.de->transformado() && !h.poder ? R.transDano : 1); if (estado == Est::congelado) dano *= 1.15;
	if (h.de->furioso && !h.poder) dano *= R.furiaDano;
	if (leveRajada && cfg.resistencia && estado != Est::defesa) { if (vida > dano) { vida -= dano; h.de->stats.dano += dano; tCombo = 0.6; fx(Fx::Impacto, p, 0.1, 0, "#ffffff"); jogo.saida.tocar("defesa"); return Deu::acertou; } }
	// golpe alto ou baixo carregado só para na guarda do mesmo lado
	if (estado == Est::defesa && (!h.quebra || (h.altura && h.altura == altGuarda)))
	{
		dano *= R.defesaPassa; vida = std::fmax(1.0, vida - dano); brilhoHit = 0.05; tCombo = 1.1; comboTomado = 0; h.de->stats.dano += dano; // a guarda corta boa parte do dano, nunca tudo; sozinha ela não deixa ninguém ser nocauteado
		 vel.soma(h.dir, h.lanca ? 14 : h.tipo == Tipo::raio ? 1.5 : 4);
		if (h.poder || !h.golpe || h.tipo == Tipo::corte) fx(Fx::Impacto, p, 0.1, 0, "#cfe6ff");
		chute ^= 1; nGuarda++; if (h.tipo != Tipo::corte) jogo.saida.tocar(h.golpe && h.de->estado == Est::ataque && h.de->golpe && h.de->golpe->esp ? (h.de->cfg.chamas ? "brasa_aparada" : "esp_aco") : "defesa"); jogo.saida.fala(lado, "defesa");
		return Deu::defendeu;
	}
	if (emChoque()) return Deu::nada;
	if (h.conta || h.tipo == Tipo::raio) { dano *= abate(); castigo += h.tipo == Tipo::raio && !h.golpe ? 0.12 : leveRajada ? 0.2 : 1; } // combo longo rende cada vez menos; pedaço de pedra que cai não entra na conta
	if (aguentar(h, dano, p)) return Deu::acertou;
	sentir(h); cravo = 0;
	vida = std::fmax(jogo.treino ? 1.0 : 0.0, vida - dano); brilhoHit = 0.08; tCombo = 1.1; agressor = h.de; h.de->stats.dano += dano;
	for (Lutador* q : { this, h.de }) if (!q->cfg.transforma.empty()) q->ganharHab(dano * jogo.R.habPorDano); // quem se transforma junta losangos batendo e apanhando
	if (h.conta) { comboTomado++; h.de->stats.golpes++; h.de->stats.maiorCombo = std::max(h.de->stats.maiorCombo, comboTomado); }
	pararRaio(); sopro.reset(); if (palma && !palma->solta) palma.reset();
	const bool forte = h.lanca || vida <= 0;
	if (vida > 0) { const bool baixa = vida < 300 && !avisouVida; if (baixa) avisouVida = true; const char* ev = baixa ? "vida_baixa" : forte ? "dano_forte" : h.tipo == Tipo::raio ? "dano_raio" : leveRajada ? "" : "dano"; if (*ev) jogo.saida.fala(lado, ev); }
	if (h.tipo != Tipo::raio)
	{
		const bool atacando = h.de->estado == Est::ataque && h.de->golpe;
		const bool fisico = h.golpe && !h.poder && h.tipo != Tipo::corte && !(atacando && (h.de->golpe->esp || !h.de->golpe->efeito.empty()));
		if (!fisico) fx(Fx::Impacto, p, forte ? 1.1 : leveRajada ? 0.15 : 0.35, 0, h.de->cfg.cor.c_str());
		if (!h.golpe) { if (leveRajada) jogo.saida.tocar(h.de->cfg.metal ? "metal_acerto" : h.de->cfg.chamas ? "brasa_sopro" : "blast_rapido"); }
		else if (h.tipo != Tipo::corte && !(atacando && (h.de->golpe->efeito == "corte" || h.de->golpe->efeito == "chama"))) jogo.saida.tocar(forte ? "punho_forte" : h.de->pe ? "chute" : "punho");
		// o peso: quanto mais forte o golpe, mais a imagem segura no impacto e mais a câmera sacode
		const bool fecha = forte && atacando && h.de->no && !h.de->no->nome.empty() && h.de->n >= 2; const double peso = h.de->cfg.pesado ? 1.15 : 1; // fecha: o último golpe de um combo com nome
		if (!h.golpe) jogo.congelar(forte ? 0.11 : leveRajada ? 0 : 0.05);
		else if (h.de->caca.ativo) { const double trava = h.de->caca.p->trava; jogo.congelar(trava * peso); tremor((trava > 0.12 ? 1 : forte ? 0.5 : 0.22) * peso); } // na caçada um golpe puxa o outro: só o último segura a imagem
		else { jogo.congelar((fecha ? 0.2 : forte ? 0.15 : 0.045 + 0.0016 * std::fmin(h.dano, 30.0)) * peso); tremor((fecha ? 1 : forte ? 0.75 : 0.22) * peso); }
		if (fecha) { if (!fisico) fx(Fx::Onda, p, 4.2, 0.3, "#ffffff"); if (h.de->pos.y < 0.5) fx(Fx::Po, h.de->pos, 1.5); }
	}
	if (forte)
	{
		if (h.golpe && h.lanca && cfg.voa && !h.de->cfg.voa && vida > 0 && cdAbate <= 0 && noAr()) // quem não voa o derrubou: por alguns segundos a luta é no chão
		{
			abatido = R.abateDur * (transformado() ? 0.6 : 1); cdAbate = abatido + R.abateFolga; jogo.saida.aviso(lado, "SEM VOO!"); jogo.saida.tocar("ar_some");
		}
		const double l = h.lanca ? h.lanca : 26; vel = h.dir; vel *= l; vel.y = std::fmax(vel.y, 0.0) + l * 0.22; if (!h.temN || (h.de->temForte && h.de->forteG.sobe)) vel.y += l * 0.14;
		if (h.altura > 0) vel.y += l * 0.35; else if (h.altura < 0) vel.y = noAr() ? -l * 0.6 : h.golpe ? 0 : l * 0.12; // martelado no chão: bate nele na hora e quica (voarLonge)
		quicou = false; if (h.de->estado != Est::ataque || !h.de->perseg) h.de->perseg = 0;
		muda(Est::arremessado);
	}
	else if (estado != Est::arremessado || (h.golpe && (h.de->subiu || h.de->caca.ativo))) // quem subiu atrás segura o rival no ar
	{
		vel = h.dir; vel *= h.tipo == Tipo::raio ? 9 : leveRajada ? 3 : 7.5; atordoado = h.quebra ? 0.8 : leveRajada ? 0.2 : h.tipo == Tipo::raio ? 0.3 : std::fmax(0.5, 0.58 - comboTomado * 0.01); if (h.golpe && h.de->cfg.ritmo < 1) atordoado /= h.de->cfg.ritmo; chute ^= 1; /* quem bate devagar não perde o combo no meio */ muda(Est::atingido);
	}
	if (vida <= 0) { if (jogo.fase == Fase::luta) fx(Fx::Quadro, p, 1); jogo.nocaute(this, h.de); }
	else if (forte && h.golpe && h.de->estado == Est::ataque && h.de->golpe && h.de->golpe->quadro) fx(Fx::Quadro, p, 0);
	return Deu::acertou;
}

void Lutador::voarLonge(double dt, const Comandos& it)
{
	vel.y -= 9 * dt; vel *= expo(-dt * 0.75); const double v = vel.tam();
	Pedra* p = jogo.pedraEm(pos, 0.5);
	if (p && v > 12) // a primeira pedra do combo o segura; a segunda, ou um arremesso forte demais, ele vara e sai do outro lado; machuca uma vez por pedra
	{
		V d = vel; d.normaliza(); if (!cravou && v < jogo.R.pedraVara && jogo.t - tVarou > 0.5 && cravar(*p, d)) return;
		jogo.varar(*p, pos, d, 1.4, v); if (jogo.t - tVarou > 0.5) { jogo.saida.tocar("explosao"); if (!derrotado()) { vida = std::fmax(1.0, vida - 35); tCombo = 1.1; } vel *= 0.55; jogo.congelar(0.05); }
		tVarou = jogo.t;
	}
	if (pos.y <= piso + 0.02 && vel.y < 0 && t > 0.05)
	{
		if (!quicou && v > 30 && alvo->perseg >= 99) // o fim da caçada: ele chega ao chão como um meteoro
		{
			const V q(pos.x, piso, pos.z); jogo.arrasar(q, 0, 6, 0.4, "#ffffff"); jogo.soprarVidros(q, 16); jogo.soprarCarros(q, 9, 16, alvo); fx(Fx::Marca, q, 3.8); fx(Fx::Detritos, q, 0.6, 7, "#a98663", q); fx(Fx::Onda, q, 6.5, 0.35, "#ffffff"); jogo.saida.tocar("pouso_forte"); jogo.saida.tocar("estrondo"); jogo.congelar(0.09);
		}
		if (!quicou && v > 13) { quicou = true; vel.y = std::fmin(9.0, -vel.y * 0.5 + 2.5); vel.x *= 0.7; vel.z *= 0.7; fx(Fx::Po, pos, 3); fx(Fx::Pedra, pos, 0.8, 10); tremor(0.5); jogo.saida.tocar("explosao"); if (v > 17) { fx(Fx::Marca, pos, 2.6); fx(Fx::PoRasteiro, pos, 7, 1, "#a98663"); fx(Fx::Pedra, pos, 1.2, 14); tremor(1); jogo.congelar(0.07); } }
		else { pos.y = piso; vel.y = 0; fx(Fx::Po, pos, 1); muda(Est::caido); alvo->perseg = 0; if (!derrotado()) jogo.saida.fala(alvo->lado, "provocacao"); return; }
	}
	if (derrotado()) return;
	if ((t > 0.75 && (it.dashP || it.subir || it.defesaP || it.dash)) || t > 1.5) { vel *= 0.2; invul = 0.3; muda(Est::livre); alvo->perseg = 0; fx(Fx::Onda, meio(), 2, 0.3); jogo.saida.tocar("dash"); }
}
/** encostou na fachada; n aponta para fora dela. Conforme a força: escorrega, estoura vidros, abre um rombo e volta, ou atravessa o prédio */
void Lutador::baterNoPredio(const V& n)
{
	const double contra = -vel.ponto(n); if (contra <= 0) return; const double v = hipo(vel.x, vel.z); const bool parede = jogo.muroNo(pos) < 1, jogado = estado == Est::arremessado, voando = dashing && passo <= 0 && !jogado;
	if (parede && !jogo.cena && jogo.fase == Fase::luta && ((voando && rompeu && contra > 20) || (jogado && contra > 27)) && jogo.t - tVarou > 0.35) { entrarNoPredio(n, v); if (vara.ativo) return; }
	const bool forte = parede && ((jogado && contra > 12) || (voando && contra > 15)); vel.soma(n, contra * (forte ? 1.3 : 1));
	if (forte && jogo.t - tVarou > 0.5)
	{
		tVarou = jogo.t; const V m = meio() - n * 0.6; jogo.baterPredio(m, n, std::fmin(2.4, 0.9 + contra * 0.035), 0); jogo.saida.efeito(Fx::Onda, m, {}, "#cfc8ba", 3, 0.3); jogo.saida.tocar("explosao"); tremor(0.4); jogo.congelar(0.05);
		if (jogado && jogo.fase == Fase::luta && !derrotado()) { vida = std::fmax(1.0, vida - 25); tCombo = 1.1; }
	}
	else if (parede && voando && v > 24 && jogo.t - tVidro > 0.3) { tVidro = jogo.t; const V m = meio() - n * 0.6; if (!jogo.acimaDosPredios(m)) { jogo.saida.efeito(Fx::Vidros, m, m + n, {}, 2.5 + v * 0.04, 0); jogo.saida.tocar("gelo"); } } // raspou na fachada
}
/** entra pela parede: dali até a rua do outro lado ele vai em linha reta e ninguém o segura */
void Lutador::entrarNoPredio(const V& n, double v)
{
	V d(vel.x, 0, vel.z); d.normaliza(); const V m = meio() - n * 0.6; const double total = jogo.atravessa(pos, d); const bool passa = total > 0; tVarou = jogo.t;
	if (!jogo.acimaDosPredios(m)) { jogo.baterPredio(m, n, passa ? 3 : 3.3, 0); jogo.saida.efeito(Fx::Onda, m, {}, "#cfc8ba", 6, 0.35); if (m.y < 9) jogo.saida.efeito(Fx::PoRasteiro, V(m.x, 0, m.z), {}, "#8f8c86", 7, 1.2); for (const char* s : { "explosao", "punho_forte", "gelo" }) jogo.saida.tocar(s); tremor(0.9); jogo.congelar(0.07); }
	if (estado == Est::arremessado && !derrotado()) { vida = std::fmax(1.0, vida - 35); tCombo = 1.1; }
	if (!passa) { vel.soma(n, -vel.ponto(n) * 1.4); tVoo = 0; return; } // o quarteirão não tem saída por ali: o rombo fica e ele volta
	vara = {}; vara.ativo = true; vara.de = pos; vara.dir = d; vara.total = total; vara.vel = std::fmin(58.0, std::fmax(46.0, v));
}
void Lutador::seguirNoPredio()
{
	const double dt = Partida::PASSO, antes = vara.feito; const V la = vara.de + vara.dir * vara.feito; if (hipo(pos.x - la.x, pos.z - la.z) > 4 || jogo.cena) { vara.ativo = false; return; } // foi levado para outro lugar
	vara.feito += vara.vel * dt; const V p = vara.de + vara.dir * vara.feito; pos.x = p.x; pos.z = p.z; pos.y = std::fmax(pos.y, 0.4); vel.x = vara.dir.x * vara.vel; vel.z = vara.dir.z * vara.vel; vel.y = std::fmax(-2.0, std::fmin(2.0, vel.y)); invul = std::fmax(invul, 0.15); tVarou = jogo.t;
	const bool alto = jogo.acimaDosPredios(meio());
	if (!alto && std::floor(antes / 1.1) != std::floor(vara.feito / 1.1)) if (const int i = jogo.predioEm(meio(), 0.5); i >= 0) jogo.romper(i, meio() + vara.dir * 0.8, 1.5, vara.dir * 15); // nos que têm andares, o túnel fica aberto
	if (!alto && std::floor(antes / 5.5) != std::floor(vara.feito / 5.5)) // cada parede de dentro que ele leva junto
	{
		const V m = meio(); jogo.saida.lascas(m, 14, 1.4, 9); jogo.saida.poeira(m, vara.dir * 6 + V(0, 1, 0), "#a9a49a", 2.6, 1.6, 1.8, 0.7); jogo.saida.tocar("punho_forte"); tremor(0.6);
	}
	if (vara.feito < vara.total) return;
	vara.ativo = false; if (alto) return; const V m = meio() - vara.dir * 1.4; jogo.baterPredio(m, vara.dir, 3.2, 0); jogo.saida.efeito(Fx::Onda, m, {}, "#ffffff", 7, 0.4); if (m.y < 9) jogo.saida.efeito(Fx::PoRasteiro, V(m.x, 0, m.z) + vara.dir * 2, {}, "#8f8c86", 8, 1.3); jogo.saida.lascas(m, 26, 1.8, 13); for (const char* s : { "explosao", "gelo" }) jogo.saida.tocar(s); tremor(1); // e sai do outro lado com meia parede
}
bool Lutador::cravar(Pedra& q, const V& d)
{
	const Regras& R = jogo.R; V r(d.x, 0, d.z); if (r.tam2() < 0.05) return false; r.normaliza(); // caindo quase reto não há parede
	const V m = pos + V(0, 0.9, 0); const bool atirado = jogo.t - tJogado < 1.6; jogo.ferir(q, m, m + r * (atirado ? 1.1 : 0.8), atirado ? 1.6 : 1.2, 0, atirado ? 0.5 : 0.2, r * -5, "#ffffff"); if (!q.viva) return false; // atirado de propósito contra ela, a pedra racha mais
	cravou = true; tVarou = jogo.t; dir = -r; vel = V(); pos.soma(r, 0.35); quicou = false; const V costas = meio() + r * 0.4;
	fx(Fx::Impacto, costas, 1.2, 0, "#ffffff"); fx(Fx::Onda, costas, 6, 0.35, "#ffffff"); fx(Fx::Po, costas, 3); fx(Fx::Pedra, pos, 1, 14); if (!noAr()) fx(Fx::PoRasteiro, pos, 6, 0.9, "#a98663");
	for (const char* s : { "explosao", "pouso_forte", "punho_forte" }) jogo.saida.tocar(s); tremor(1); jogo.congelar(0.13); brilhoHit = 0.08;
	if (derrotado()) { naPedra = true; muda(Est::caido); alvo->perseg = 0; return true; } // escorrega e fica sentado no pé dela
	vida = std::fmax(1.0, vida - R.pedraDano); tCombo = 1.2; cravo = atordoado = R.pedraPreso; nReacao++; muda(Est::atingido); return true;
}
void Lutador::limites()
{
	if (estado == Est::transformando && cfg.soberano && t >= jogo.R.soberPunho && t < jogo.R.soberRaio) return; // a cena o leva ao espaço; o piso continua sendo o de onde ele saiu
	V& p = pos; const Regras& R = jogo.R; const bool pisava = !noAr(); const double antes = piso;
	piso = estado == Est::cine || (estado == Est::arremessado && vel.tam() > 12) ? jogo.terraEm(p.x, p.z) : jogo.pisoEm(p); // arremessado com força, vara a pedra em vez de pousar nela
	if (jogo.praca) piso = std::fmax(piso, jogo.telhadoEm(V(p.x, pulou() ? p.y : std::fmax(p.y, posAntes.y), p.z))); /* o telhado segura mesmo quem cai depressa */
	if (p.y < piso) { p.y = piso; if (vel.y < 0 && estado != Est::arremessado) vel.y = 0; }
	else if (pisava && (antes > 0 || piso < 0) && vel.y < 0.01 && p.y - piso < 0.6 && estado != Est::arremessado) p.y = piso; // andando no alto da pedra ou descendo uma cratera, o pé acompanha o relevo
	if (jogo.praca && !vara.ativo) fimDoMapa(); if (p.y > R.teto) { p.y = R.teto; vel.y = std::fmin(0.0, vel.y); }
	if (vara.ativo) { seguirNoPredio(); if (vara.ativo) return; }
	if (caca.ativo) return; // na caçada ele passa por cima do que houver no caminho, e pelo rival também: volta a esbarrar nas coisas quando ela acaba
	const V era = p; const bool la = limitesNoPredio(); if (vara.ativo) return; if (!la) jogo.dentro(p);
	if (V n(p.x - era.x, 0, p.z - era.z); !la && jogo.praca && n.tam2() > 1e-8) // bateu num prédio
	{
		baterNoPredio(n.normaliza());
	}
	if (estado == Est::preso || estado == Est::agarrando || e(estado, { Est::trovao, Est::chidori }) || (alvo && e(alvo->estado, { Est::trovao, Est::chidori }))) return;
	if (estado != Est::arremessado)
	{
		if (const Pedra* q = jogo.pedraEm(p, 0.4)) // encosta na forma de verdade da pedra e passa pelos buracos dela
		{
			if (!q->forma) { const double dx = p.x - q->x, dz = p.z - q->z, r = q->r + 0.41; double l = hipo(dx, dz); if (l == 0) l = 1; p.x = q->x + dx / l * r; p.z = q->z + dz / l * r; }
			else
			{
				double f = -9, alt = 0.9; for (const double y : { 0.6, 1.0, 1.5 }) if (const double c = jogo.fundoNaPedra(*q, p + V(0, y, 0)); c > f) { f = c; alt = y; }
				if (f > -0.4)
				{
					const V m = p + V(0, alt, 0); const double e = 0.3; V sai(jogo.fundoNaPedra(*q, m + V(-e, 0, 0)) - jogo.fundoNaPedra(*q, m + V(e, 0, 0)), 0, jogo.fundoNaPedra(*q, m + V(0, 0, -e)) - jogo.fundoNaPedra(*q, m + V(0, 0, e)));
					if (sai.tam2() < 1e-8) sai = V(p.x - q->x, 0, p.z - q->z); if (sai.tam2() < 1e-8) sai = V(1, 0, 0); p.soma(sai.normaliza(), std::fmin(0.6, f + 0.41));
				}
			}
		}
	}
	limitesNoTronco();
	// não deixa um atravessar o outro
	if (alvo && estado != Est::caido && alvo->estado != Est::caido && !ausente() && !alvo->ausente() && !alvo->caca.ativo) { a = p - alvo->pos; const double l = a.tam(); if (l < 0.95) { if (l < 0.01) a.set(1, 0, 0); a.y *= 0.3; a.normaliza(); p.soma(a, (0.95 - l) * 0.5); if (p.y < piso) p.y = piso; } }
}
}
