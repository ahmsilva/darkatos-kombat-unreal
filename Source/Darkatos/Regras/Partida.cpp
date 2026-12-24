// Tradução da simulação de src/main.js: rounds, relógio, tiros, disputa de raios e nocaute.
#include "Regras.h"
#include <random>

namespace dk
{
const char* nome(Fase f) { static const char* N[] = { "intro", "luta", "ko", "fim" }; return N[static_cast<int>(f)]; }

Partida::Partida(const Dados& D_, const Opcoes& op_, Corpo* c1, Corpo* c2, Saida& s)
	: D(D_), R(D_.R), op(op_), saida(s), a(*D_.ficha(op_.p1), c1, *this, 0), b(*D_.ficha(op_.p2), c2, *this, 1), l{ &a, &b }
{
	auto motor = std::make_shared<std::mt19937>(std::random_device{}()); ale = aleIA = [motor] { return std::uniform_real_distribution<double>(0, 1)(*motor); };
	a.alvo = &b; b.alvo = &a; comecar();
}
void Partida::comecar()
{
	const Nivel& n = *D.nivel(op.nivel); treino = !op.dois && n.parado; vit[0] = vit[1] = 0; round = 1; vitAlvo = treino ? 1 : (op.rounds + 1) / 2; semLimite = treino || op.tempo <= 0; empate = false;
	for (Entrada& e : entradas) { e.limpar(); e.prender(); }
	saida.tocar("gongo"); iniciarRound();
}
void Partida::iniciarRound()
{
	const bool segue = round > 1 || empate; const auto sa = a.stats; const auto sb = b.stats;
	pedras = D.pedras; projeteis.clear(); a.reset({ 0, 0, 9 }); b.reset({ 0, 0, -9 }); if (segue) { a.stats = sa; b.stats = sb; }
	a.dir.set(0, 0, -1); b.dir.set(0, 0, 1); a.estado = b.estado = Est::espera; a.guardar(); b.guardar();
	const Nivel& n = *D.nivel(op.nivel); ia[0].reset(op.demo ? new Rival(n, *this) : nullptr); ia[1].reset(op.dois ? nullptr : new Rival(n, *this));
	fase = Fase::intro; tFase = 0; lento = 1; gelo = 0; choque = {}; vencedor = nullptr; cena.reset(); acabou = empate = false; faltaFalaFim = false; tempo = op.tempo;
	b.multDano = op.dois ? 1 : n.forca; a.multDano = 1;
	static const char* NUMERO[] = { "", "um", "dois", "tres", "quatro" };
	const bool rounds = vitAlvo > 1, ultimo = rounds && vit[0] == vitAlvo - 1 && vit[1] == vitAlvo - 1; const std::string fala = !rounds ? "prontos" : ultimo ? "round_final" : std::string("round_") + NUMERO[round < 5 ? round : 4];
	anuncio = rounds ? std::fmax(1.5, saida.duracaoNarrador(fala) - 0.5) : 1.2; introFim = anuncio; anunciou = false;
}
void Partida::projetil(Lutador* de, const V& pos, const V& vel, double bola, double dano)
{
	Projetil p; p.de = de; p.pos = p.antes = pos; p.vel = vel; p.bola = bola; p.dano = dano; p.fogo = de->cfg.fogo; p.laser = de->cfg.olhos && !bola; p.obj = novoObj(); projeteis.push_back(p);
}
Pedra* Partida::pedraEm(const V& p, double folga)
{
	for (Pedra& q : pedras) if (q.viva && p.y < q.h && (p.x - q.x) * (p.x - q.x) + (p.z - q.z) * (p.z - q.z) < (q.r + folga) * (q.r + folga)) return &q;
	return nullptr;
}
void Partida::quebrar(Pedra& p) { p.viva = false; tremor = std::fmax(tremor, 0.6); saida.efeito(Fx::Quebrar, { p.x, p.h * 0.5, p.z }, {}, "#a98663", p.r, p.h); }
void Partida::dentro(V& p) const { const double h = hipo(p.x, p.z); if (h > R.raioArena) { p.x *= R.raioArena / h; p.z *= R.raioArena / h; } }
// um combo da lista terminou: mostra o nome
void Partida::combo(Lutador* q, const std::string& n) { if (n.empty()) return; saida.aviso(q->lado, n + "!"); q->ki = std::fmin(R.ki, q->ki + 3); }

void Partida::nocaute(Lutador* quem, Lutador* de)
{
	if (fase != Fase::luta) return;
	fase = Fase::ko; tFase = 0; vencedor = de; lento = 0.22; de->pararRaio(); if (de->estado == Est::raio || de->estado == Est::laser) de->muda(Est::livre);
	ganhou(de); saida.letreiro("K.O.", 2.2); saida.narrador("ko"); saida.fala(quem->lado, acabou ? "derrota" : "dano_forte"); saida.tocar("explosao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.8, 0);
}
// acabou o tempo: ganha quem tem mais vida; com vidas iguais ninguém pontua e o round se repete
void Partida::esgotou()
{
	const double d = std::floor(a.vida + 0.5) - std::floor(b.vida + 0.5); projeteis.clear(); fase = Fase::ko; tFase = 0; lento = 1; acabou = false; empate = d == 0; vencedor = &a;
	for (Lutador* x : l) { x->pararRaio(); x->sopro.reset(); x->muda(Est::livre); }
	if (d) ganhou(d > 0 ? &a : &b);
	saida.letreiro("Tempo!", 1.6); saida.narrador("tempo"); saida.tocar("gongo");
}

/* ---- especial: cena provisória ---- */
void Partida::iniciarCena(Lutador* x, Lutador* v)
{
	projeteis.clear(); cena = std::make_unique<CenaE>(); cena->a = x; cena->v = v;
	for (Lutador* q : { x, v }) { q->pararRaio(); q->sopro.reset(); q->muda(Est::cine); q->vel = V(); q->dashing = false; q->congelouAgora = false; }
	saida.fala(x->lado, "especial_acerto");
}
void Partida::passoCena(double dt)
{
	Lutador &x = *cena->a, &v = *cena->v; cena->t += dt; constexpr int VEZES = 10;
	for (Lutador* q : { &x, &v }) { q->t += dt; q->tRajada += dt; q->brilhoHit -= dt; }
	v.tCombo = 1;
	while (cena->batidas < VEZES && cena->t > 0.15 + cena->batidas * 0.2)
	{
		cena->batidas++; const double d = x.cfg.danoEspecial / VEZES * x.multDano * x.cfg.energia; v.vida = std::fmax(1.0, v.vida - d); v.brilhoHit = 0.1; v.comboTomado++; x.stats.golpes++; x.stats.dano += d; x.stats.maiorCombo = std::max(x.stats.maiorCombo, v.comboTomado); if (v.vida <= 1) cena->matou = true;
		v.torce = cena->batidas % 2 ? 1 : -1; v.zona = "cabeca"; v.nReacao++; saida.efeito(Fx::Impacto, v.meio(), {}, x.cfg.cor, cena->batidas == VEZES ? 1.6 : 0.7, 0); saida.tocar("punho_forte"); tremor = std::fmax(tremor, 0.4);
	}
	if (cena->t < 2.4) return;
	const bool matou = cena->matou; cena.reset(); for (Lutador* q : { &x, &v }) { q->pos.y = std::fmax(0.0, q->pos.y); q->vel = V(); }
	x.invul = 0.5; x.muda(Est::livre); v.muda(Est::caido); v.comboTomado = 0; x.perseg = 0; dentro(x.pos); dentro(v.pos);
	if (matou && !treino) { v.vida = 0; nocaute(&v, &x); }
}

// dois raios ao mesmo tempo viram disputa de força
void Partida::disputa(double dt, const Comandos& ca, const Comandos& cb)
{
	auto fogo = [](const Lutador& q) { return q.raio && q.raio->fogo; };
	if (!choque.ativo) { if (!(fogo(a) && fogo(b)) || a.dist < 3) return; choque = {}; choque.ativo = true; a.raio->choque = b.raio->choque = true; saida.tocar("raio"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0); }
	choque.t += dt; auto forca = [&](const Lutador& q, const Comandos& k) { return (k.forca ? k.forca * dt * (0.7 + ale() * 0.6) : k.socoP || k.chuteP || k.raioP || k.kiP || k.esp2P ? 1 : 0) * 0.03 * q.cfg.energia; };
	const double fa = forca(a, ca), fb = forca(b, cb); choque.pos += fa - fb;
	const double d = std::fmax(1.0, (a.raio->orig - b.raio->orig).tam()); a.raio->comp = d * choque.pos; b.raio->comp = d * (1 - choque.pos); a.raio->t = b.raio->t = 0.2;
	V p = a.raio->orig; p.rumo(b.raio->orig, choque.pos); if (ale() < 0.3) saida.efeito(Fx::Impacto, p, {}, ale() < 0.5 ? a.cfg.corRaio : b.cfg.corRaio, 0.7, 0);
	if (choque.pos > 0.88 || choque.pos < 0.12 || choque.t > 6)
	{
		Lutador &g = choque.pos >= 0.5 ? a : b, &q = *g.alvo; choque.ativo = false; q.pararRaio(); g.raio->choque = false; g.raio->t = 0.1; q.atordoado = 1; q.muda(Est::atingido); q.nReacao++;
		saida.efeito(Fx::Explosao, p, {}, g.cfg.corRaio, 4, 0); saida.tocar("explosao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.5, 0);
	}
}

void Partida::simular(double dt)
{
	t += dt; tFase += dt;
	if (fase == Fase::intro && !anunciou)
	{
		static const char* TXT[] = { "Prontos?", "Round final" }; anunciou = true; const bool rounds = vitAlvo > 1, ultimo = rounds && vit[0] == vitAlvo - 1 && vit[1] == vitAlvo - 1; static const char* NUMERO[] = { "", "um", "dois", "tres", "quatro" };
		saida.letreiro(!rounds ? TXT[0] : ultimo ? TXT[1] : "Round " + std::to_string(round), anuncio - 0.1); saida.narrador(!rounds ? "prontos" : ultimo ? "round_final" : std::string("round_") + NUMERO[round < 5 ? round : 4]);
	}
	if (fase == Fase::intro && tFase > introFim) { saida.narrador("lutem"); fase = Fase::luta; tFase = 0; a.muda(Est::livre); b.muda(Est::livre); saida.letreiro("Lutem!", 0.8); }
	Comandos cmd[2];
	for (int i = 0; i < 2; i++)
	{
		const bool gente = !op.demo && (i == 0 || op.dois); Comandos h; if (gente) { h = entradas[i].ler(); if (travaEntrada && i == 0) { h = travado; travado.soltaApertos(); } }
		if (fase != Fase::luta) continue;
		cmd[i] = gente ? h : ia[i]->pensar(dt, *l[i]);
	}
	// treino: ki volta rápido e a vida enche 1,5 s depois do último golpe
	if (treino && fase == Fase::luta) for (Lutador* q : l) { if (q->estado == Est::livre) q->ki = std::fmin(R.ki, q->ki + 60 * dt); q->hab = R.habMax; if (q->tCombo < -0.4) q->vida = R.vida; }
	if (cena) { passoCena(dt); return; }
	disputa(dt, cmd[0], cmd[1]); a.atualizar(dt, cmd[0]); if (!cena) b.atualizar(dt, cmd[1]);
	if (cena) return;
	for (int i = static_cast<int>(projeteis.size()) - 1; i >= 0; i--)
	{
		Projetil p = projeteis[i]; Lutador& o = *p.de->alvo; p.t += dt; bool fim = p.t > 2.2;
		for (int k = 0; k < 2 && !fim; k++)
		{
			p.pos.soma(p.vel, dt / 2); const std::string cor = p.fogo ? "#ff7a1a" : p.de->cfg.corRaio;
			auto estoura = [&]
			{
				saida.efeito(Fx::Explosao, p.pos, {}, cor, (p.fogo ? 2.2 : 1.4) + p.bola, 0); saida.tocar("blast_forte"); if (!p.fogo) return;
				saida.efeito(Fx::FogoGolpe, p.pos, {}, cor, 1.6, 0); saida.efeito(Fx::Onda, p.pos, {}, "#ffc23d", 6, 0.4); tremor = std::fmax(tremor, 0.6); if (p.pos.y < 2.5) saida.efeito(Fx::Marca, V(p.pos.x, 0, p.pos.z), {}, "#2a1a12", 2.4, 0);
			};
			if ((o.meio() - p.pos).tam() < 0.95 + p.bola * 0.45)
			{
				Pancada h; h.dir = p.vel; h.dir.normaliza(); h.de = p.de;
				if (p.bola) { h.dano = R.bolaDano * (0.6 + p.bola * 0.6) * p.de->cfg.energia; h.tipo = Tipo::forte; h.lanca = 26; } else { h.dano = (p.dano >= 0 ? p.dano : R.rajadaDano) * p.de->cfg.energia; h.tipo = Tipo::rajada; }
				const Deu r = o.receber(h); if (r == Deu::acertou || r == Deu::defendeu) { fim = true; if (p.bola) estoura(); }
			}
			else if (p.pos.y < 0.1 || pedraEm(p.pos, 0)) { if (p.bola) estoura(); saida.efeito(Fx::Impacto, p.pos, {}, cor, 0.3, 0); if (p.pos.y < 0.4) saida.efeito(Fx::Po, p.pos, {}, "#a98d6c", 0.6, 0); fim = true; }
		}
		if (fim) projeteis.erase(projeteis.begin() + i); else projeteis[i] = p;
	}
	// o relógio para nas cenas, na disputa de raios e enquanto alguém solta o especial
	if (fase == Fase::luta && !semLimite && !choque.ativo && a.estado != Est::especial && b.estado != Est::especial && (tempo = std::fmax(0.0, tempo - dt)) <= 0) esgotou();
	if (fase == Fase::ko && empate)
	{
		if (tFase > 1.7 && !falouEmpate) { falouEmpate = true; saida.letreiro("Empate!", 1.6); saida.narrador("empate"); }
		if (tFase > 3.6) { falouEmpate = false; iniciarRound(); }
	}
	else if (fase == Fase::ko)
	{
		if (tFase > 0.5) lento = 1;
		if (tFase > 2 && vencedor->estado != Est::vitoria)
		{
			vencedor->muda(Est::vitoria); const std::string ev = vencedor->vida >= R.vida && saida.duracaoNarrador("perfeito") > 0 ? "perfeito" : "vence_" + vencedor->cfg.id;
			saida.narrador(ev); fimNarra = 2 + std::fmax(saida.duracaoNarrador(ev), 0.2); faltaFalaFim = acabou; vencedor->dir = camera - vencedor->pos; vencedor->dir.y = 0; vencedor->dir.normaliza();
		}
		if (faltaFalaFim && tFase > fimNarra) { saida.fala(vencedor->lado, "vitoria"); faltaFalaFim = false; }
		if (tFase > std::fmax(4.2, fimNarra + 0.3)) { if (acabou) fase = Fase::fim; else { round++; saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0); iniciarRound(); } }
	}
}

void Partida::quadro(double real)
{
	double dt = real; if (gelo > 0) { gelo -= real; dt = 0; }
	dt *= fase == Fase::ko && lento < 1 ? lento : 1;
	if (fase == Fase::ko && lento < 1) tFase += real * 0.5;
	sobra += dt; int n = 0;
	while (sobra >= PASSO && n++ < 5) { sobra -= PASSO; for (Lutador* q : l) q->guardar(); for (Projetil& p : projeteis) p.antes = p.pos; simular(PASSO); }
	if (n >= 5) sobra = 0;
	entre = sobra / PASSO;
	for (Lutador* q : l) if (q->laser && q->estado != Est::laser) q->pararRaio(); // no original isto acontece ao desenhar
}
}
