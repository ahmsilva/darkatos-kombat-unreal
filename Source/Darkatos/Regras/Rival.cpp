// Tradução de src/ia.js. A ordem dos sorteios é a mesma do original: dá para comparar os dois com a mesma semente.
#include "Regras.h"

namespace dk
{
double Rival::ale(double a, double b) { return a + jogo.aleIA() * (b - a); }

bool Rival::querMudar(const Lutador& eu)
{
	if (n.mole || eu.cfg.transforma.empty() || eu.derrotado() || eu.alvo->derrotado() || (eu.transformado() && (!eu.cfg.portoes || eu.portao >= 2))) return false; // no Fácil ele não usa isso
	if (muda < 0) muda = ale(0.3, 0.85);
	const double vida = eu.vida / eu.cfg.vida; if (eu.portao == 1) return vida < 0.3;
	return vida < muda || eu.alvo->transformado(); // responde à transformação do outro
}
Comandos Rival::pensar(double dt, Lutador& eu)
{
	Comandos it; if (n.parado) return it;
	const Regras& R = jogo.R; auto sorte = [this] { return jogo.aleIA(); };
	Lutador& o = *eu.alvo; const double d = eu.temDist ? eu.dist : 20;
	t -= dt; apertar -= dt; guarda -= dt; const bool quer = querMudar(eu); junta = quer && !eu.transformado();
	// reação a ameaças: decide uma única vez por golpe do rival
	uint64_t am = 0; double amAltura = 0; bool eRaio = false, eSopro = false, eCfg = false, eTrovao = false, eGolpe = false, eVolta = false;
	if (o.estado == Est::ataque && d < 7) { am = o.golpe->obj; amAltura = o.golpe->altura; eGolpe = true; }
	else if (o.estado == Est::raio && o.raio && o.raio->fogo) { am = o.raio->obj; eRaio = true; }
	else if (o.estado == Est::laser) { if (o.laser) am = o.laser->obj; }
	else if (o.palma && !o.palma->pegou && d < R.soberPalmaAlcance) { am = o.palma->obj; eSopro = true; }
	else if (o.estado == Est::volta && o.golpeT) { if (o.golpeT->fase == 3 && o.golpeT->t > 0.1) { am = o.golpeT->obj; eVolta = true; } }
	else if (o.estado == Est::sopro && d < 16) { if (o.sopro) am = o.sopro->obj; eSopro = true; }
	else if (o.estado == Est::especial && o.t > 0.8) { am = o.cfg.obj; amAltura = o.cfg.altura; eCfg = true; }
	else if ((o.estado == Est::trovao || o.estado == Est::chidori) && o.golpeT) { am = o.golpeT->obj; eTrovao = true; }
	if (am && am != viu)
	{
		const double s = sorte(); zGuarda = amAltura != 0 && sorte() < n.defende ? amAltura : 0; usaPercep = sorte() < n.desvia * 1.6 && eu.ki > 35;
		superC = eu.estado == Est::atingido && eGolpe && sorte() < 0.45;
		if (s < n.desvia && !eSopro) { atraso = n.reacao * 0.4; guarda = 0.1; desvio = true; }
		else if (s < n.desvia + n.defende) { atraso = n.reacao; guarda = eRaio || eSopro || eCfg || eTrovao ? 1.1 : ale(0.35, 0.8); desvio = false; }
		if (eVolta && guarda > 0) { atraso = desvio ? 0.24 : 0.08; guarda = desvio ? 0.14 : 0.7; } // o soco chega 0,36 s depois disto
	}
	viu = am; atraso -= dt;
	if (t <= 0) escolher(eu, o, d);
	if (o.ausente() && plano != "cercar") novo("cercar", 0.5); // ele está dando a volta no mundo: não há em quem bater
	if (o.estado == Est::congelado && plano != "bater" && plano != "avancar") novo("avancar", 1.5);
	if (eu.estado == Est::congelado || eu.estado == Est::preso) it.soco = sorte() < dt * 3 / n.ritmo;
	if (eu.emChoque()) it.forca = n.choque;
	else if (guarda > 0 && atraso <= 0)
	{
		if (desvio && superC) { it.z = 1; it.soco = true; antes["soco"] = false; guarda = 0; }
		else if (usaPercep && !desvio && o.estado == Est::ataque) it.percep = true;
		else { it.defesa = true; it.z = zGuarda; }
	}
	else if (plano == "cercar") { it.x = lado * 0.8; it.z = d > 14 ? 0.7 : d < 7 * j.longe ? -0.5 : 0; if (d < 3 && apertar <= 0) novo("bater", 1.4); }
	else if (plano == "avancar") { it.z = 1; if (!n.mole && d > 12 && !cacou && eu.ki > 30) { it.dragao = true; cacou = true; } it.dash = d > 5 && eu.dragao <= 0; if (d < 9) novo("bater", ale(1, 2)); }
	else if (plano == "bater")
	{
		if (solta > 0) { solta -= dt; (pe ? it.chute : it.soco) = solta > 0; it.z = zSolta; }
		else if (eu.estado == Est::arremessado) {}
		else if (o.estado == Est::percepcao && d < 3 && eu.estado == Est::livre) { solta = 1.1; pe = false; it.soco = true; zSolta = 0; }
		else if (apertar <= 0)
		{
			apertar = ale(0.13, 0.22) * (n.mole ? 2.6 : 1);
			if (d > 14 && o.estado != Est::arremessado) t = 0;
			else if (eu.estado == Est::ataque && !eu.acertou) {}
			else if (eu.estado == Est::livre || sorte() < n.combo)
			{
				const std::vector<Combo>& L = eu.noAr() ? eu.estilo().ar : eu.estilo().combos; const bool livre = eu.estado == Est::livre;
				if (livre) cmd = L[static_cast<size_t>(sorte() * L.size())].cmd;
				if (livre && !n.mole) for (const Combo& q : L) if (const auto g = q.golpes.empty() ? jogo.D.golpes.end() : jogo.D.golpes.find(q.golpes.back()); g != jogo.D.golpes.end() && g->second.agarra) // o combo que termina agarrando: melhor com uma parede ou uma pedra por perto, e contra quem só se defende
				{
					bool perto = jogo.praca && jogo.muro.em(eu.pos.x, eu.pos.z) < 16 && !jogo.acimaDosPredios(eu.pos); for (const Pedra& p : jogo.pedras) perto = perto || (p.viva && hipo(p.x - eu.pos.x, p.z - eu.pos.z) < p.r + 16);
					if (sorte() < (o.estado == Est::defesa ? 0.4 : perto ? 0.16 : 0.05)) cmd = q.cmd; break;
				}
				const size_t i = livre ? 0 : static_cast<size_t>(eu.n + 1); char c = i < cmd.size() ? cmd[i] : 's';
				if ((c == 'h' && (junta || eu.hab < R.habCusto)) || (c == 'k' && eu.ki < 8)) c = 's';
				it.soco = c == 's' || c == 'f' || c == 't'; it.chute = c == 'c' || c == 'u' || c == 'b'; pe = it.chute; it.ki = c == 'k'; it.esp2 = c == 'h'; it.z = c == 'f' || c == 'u' ? 1 : c == 't' || c == 'b' ? -1 : 0;
				if ((it.soco || it.chute) && eu.estado == Est::ataque && eu.n >= 1 && sorte() < 0.14) { solta = ale(0.5, 1.1); zSolta = std::floor(ale(-1, 2)); }
			}
			else t = 0;
		}
	}
	else if (plano == "atirar" && eu.soberano()) { it.ki = true; novo("cercar", 1); } // um toque só: a Volta ao Mundo
	else if (plano == "atirar") { it.x = lado * 0.6; if (apertar <= 0) { apertar = 0.19 * n.ritmo; it.ki = true; } if (eu.ki < 8) t = 0; }
	else if (plano == "olhar") it.x = lado * 0.35;
	else if (plano == "ult") { it.ult = true; if (eu.estado == Est::especial) novo("bater", 1); }
	else if (plano == "bola")
	{
		it.ki = true;
		if (eu.cfg.olhos) { if (eu.estado != Est::laser && viuL) t = 0; viuL = eu.estado == Est::laser; }
		else if (eu.estado == Est::bola && eu.t > 0.7) { it.ki = false; t = 0; }
	}
	else if (plano == "sumir") { it.sumir = true; novo("bater", 1.2); }
	else if (plano == "carregar") { it.carregar = true; if (d < 9 || eu.ki >= (querUlt ? 99.9 : 92)) t = 0; }
	else if (plano == "raio") { it.raio = true; novo("cercar", 1.2); }
	else if (plano == "sopro") { it.esp2 = true; if (eu.estado == Est::sopro || eu.estado == Est::palma || eu.estado == Est::onda || eu.estado == Est::agarrar || eu.estado == Est::trovao) novo("cercar", 1.1); }
	else if (plano == "fugir") { it.z = -1; it.dash = true; it.x = lado * 0.7; if (d > 26) novo("carregar", 1.6); }

	if (!it.defesa && eu.estado == Est::livre && !it.soco && !it.chute) { const double dy = o.pos.y + alto - eu.pos.y; if (dy > 1.5) it.subir = true; else if (dy < -1.5) it.descer = true;
		if (jogo.temEntorno() && !jogo.cena && d > 3) // um prédio entre os dois: sobe até passar por cima e só desce do outro lado
		{
			V r = o.meio() - eu.meio(); const double l = r.tam(); r *= 1 / l; const V plano_(r.x, 0, r.z); const double h = plano_.tam(), ve = std::fmin(l, 45.0);
			if (jogo.parede(eu.meio(), r, ve, 0.3, 0) < ve - 0.6) { it.descer = false; it.subir = h > 0.02 && jogo.muroAte(eu.meio(), plano_ * (1 / h), std::fmin(l * h, 30.0), 0.5) < std::fmin(l * h, 30.0) - 0.6; if (it.z < 0.5 && plano != "fugir" && plano != "cercar") it.z = 1; }
		} }
	if (eu.estado == Est::atingido && eu.comboTomado >= 4 && sorte() < n.desvia * dt * 6) it.vinga = true;
	if (quer && eu.estado == Est::livre && eu.podeTransformar()) { it = Comandos(); it.vinga = true; antes["vinga"] = false; }
	if (eu.estado == Est::arremessado && sorte() < dt * 4 / n.ritmo) it.dash = true;
	if (((o.raio && o.raio->fogo) || (o.laser && !n.mole)) && !it.defesa && sorte() < n.defende) { it.x = lado; it.dash = true; }
	if (o.estado == Est::ataque && o.golpe && o.golpe->agarra && eu.estado == Est::defesa && sorte() < (n.defende + n.desvia) * dt * 5) { it.dash = true; it.x = lado; it.defesa = false; } // a guarda não segura agarrão: larga e sai de lado
	if (o.estado == Est::agarrar && o.t > 0.15 && sorte() < (n.defende + n.desvia) * dt * 5) { it.dash = true; it.x = lado; it.defesa = false; }
	if (((o.estado == Est::trovao && o.t > 0.2) || (o.estado == Est::chidori && o.golpeT && o.golpeT->fase == 1 && d < 16)) && o.golpeT->fase < 2 && !it.defesa && sorte() < (n.defende + n.desvia) * dt * 5) { it.dash = true; it.x = lado; it.z = 0; }
	if (o.estado == Est::volta && o.golpeT && o.golpeT->fase == 3 && o.golpeT->t > 0.28 && !it.defesa && sorte() < (n.defende + n.desvia) * dt * 6) { it.dash = true; it.x = lado; it.z = 0; }
	// bordas: transforma "segurando" em "apertou agora"
	auto borda = [this](const char* k, bool v, bool& p) { p = v && !antes[k]; antes[k] = v; };
	borda("soco", it.soco, it.socoP); borda("chute", it.chute, it.chuteP); borda("ki", it.ki, it.kiP); borda("defesa", it.defesa, it.defesaP); borda("dash", it.dash, it.dashP); borda("raio", it.raio, it.raioP);
	borda("esp2", it.esp2, it.esp2P); borda("percep", it.percep, it.percepP); borda("vinga", it.vinga, it.vingaP); borda("dragao", it.dragao, it.dragaoP); borda("sumir", it.sumir, it.sumirP); borda("ult", it.ult, it.ultP);
	if (solta <= 0) antes["soco"] = antes["chute"] = false;
	if (it.ki) antes["ki"] = false;
	if (it.esp2) antes["esp2"] = false;
	return it;
}

void Rival::escolher(Lutador& eu, Lutador& o, double d)
{
	const Regras& R = jogo.R; auto sorte = [this] { return jogo.aleIA(); };
	const double r = sorte(), k = n.ritmo; lado = sorte() < 0.5 ? -1 : 1; alto = sorte() < 0.35 ? ale(1, 7) : 0;
	querUlt = !n.mole && eu.temEspecial() && sorte() < 0.85; // só no round final: ali ele junta ki para o especial
	if (n.mole && sorte() < 0.5) return novo("olhar", ale(0.8, 2)); // no Fácil ele hesita bastante
	if (!n.mole && eu.temEspecial() && eu.ki >= 99.5 && d < 40 && o.estado != Est::caido) return novo("ult", 0.5);
	const bool aberto = o.estado == Est::ki || o.estado == Est::atingido || o.estado == Est::arremessado || o.estado == Est::caido || o.estado == Est::congelado;
	if (jogo.temEntorno() && d > 45) return novo("avancar", 2); // o mapa é grande: longe assim, a primeira coisa é chegar
	const bool pronto = !junta && (eu.lendario() ? eu.temHabilidade() : eu.hab >= R.habCusto), longe = o.estado == Est::caido || o.estado == Est::arremessado, sopro = !eu.cfg.sopro.empty(), agarra = !eu.cfg.agarrao.empty(), trovao = !eu.cfg.trovao.empty();
	const bool sober = eu.soberano(), volta = sober && eu.cdNegras <= 0 && eu.ki >= R.soberVoltaKi;
	if (sober && eu.temHabilidade() && !longe && d < 20 && r < 0.2 * j.habil) return novo("sopro", 0.6);
	if (eu.lendario() && eu.temHabilidade() && !longe && d > 1.5 && d < 14 && r < (o.estado == Est::defesa ? 0.55 : 0.34) * j.habil) return novo("sopro", 0.6); // o Martelo
	if (volta && !longe && d > 4 && r > 1 - 0.14 * j.atira) return novo("atirar", 0.3);
	if (!sober && sopro && pronto && o.cdGelo <= 0 && d > 2.5 && d < 12 && r < 0.24 * j.habil) return novo("sopro", 0.6);
	if (agarra && pronto && d > 1.5 && d < 11 && !longe && r < (o.estado == Est::defesa ? 0.5 : 0.24) * j.habil) return novo("sopro", 0.6);
	if (trovao && pronto && d > 4 && d < 21 && !longe && r < (aberto ? 0.45 : 0.22) * j.habil) return novo("sopro", 0.6);
	if (!junta && !sopro && !agarra && !trovao && eu.hab >= R.habCusto + 1 && d < 4.5 && r < 0.2 * j.habil) return novo("sopro", 0.6);
	if (!n.mole && !junta && eu.ki >= 45 && o.estado != Est::caido && sorte() < (0.3 * n.combo * n.combo - 0.08) * j.some) return novo("sumir", 0.3);
	if (eu.ki >= R.raioKi && d > 8 && r < (aberto ? 0.6 : 0.26)) return novo("raio", 0.3);
	if (eu.ki < (querUlt && r < 0.5 ? 99 : 25) && d > (querUlt ? 12 : 15) && r < 0.75) return novo("carregar", ale(0.8, 2));
	if (eu.ki < 18 && d < 10 && r < 0.3 * j.foge) return novo("fugir", 1);
	if (d > 9)
	{
		const double chega = std::min(0.85, 0.5 * j.ataca), bola = chega + 0.1 * j.atira;
		if (r < chega) return novo("avancar", 2);
		if (r < bola && eu.ki > 30 && !eu.recarga) { viuL = false; return novo("bola", eu.cfg.olhos ? 3 : 1.6); }
		if (r < bola + 0.18 * j.atira && (sober ? volta : eu.ki > 20)) return novo("atirar", ale(0.6, 1.3));
		return novo("cercar", ale(0.4, 0.9) * k);
	}
	if (r < 0.66 * j.ataca / std::sqrt(k)) return novo("bater", ale(0.9, 1.8));
	if (r < 1 - 0.15 * j.foge) return novo("cercar", ale(0.4, 0.9) * k);
	novo("fugir", 0.7);
}
}
