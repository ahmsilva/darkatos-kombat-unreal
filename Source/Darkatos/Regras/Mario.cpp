// Os poderes do Mario Boros. Não existem no original: a Roda de Fogo, a Maré de Brasa, o Tigre de Brasa e o Sol Carmesim, a transformação dele, que troca os três por versões maiores.
// Quem desenha é o DKFogo.cpp; as poses estão em Content/Dados/movimentos.json.
#include "Regras.h"
#include <algorithm>

namespace dk
{
namespace
{
const V UP(0, 1, 0);
const char* const FOGO = "#ff9a3c"; // a cor que ADKModo manda para o DKFogo
double amort(double k, double dt) { return 1 - expo(-k * dt); }
double hipo2(double x, double z) { return std::sqrt(x * x + z * z); }
bool e(Est x, std::initializer_list<Est> L) { for (Est y : L) if (x == y) return true; return false; }
V deitado(const V& d, const V& senao) { V r(d.x, 0, d.z); if (r.tam2() < 1e-4) r = V(senao.x, 0, senao.z); if (r.tam2() < 1e-4) r = V(0, 0, 1); return r.normaliza(); }
}

/* ---------- Y segurado: a Roda de Fogo. Ele gira a espada na frente do corpo, anda devagar, corta quem encosta e devolve os tiros do rival ---------- */
double Lutador::raioRoda() const { return (transformado() ? jogo.R.rodaRaio * 1.6 : jogo.R.rodaRaio) * std::fmin(1.0, 0.4 + t * 4); }
void Lutador::girarRoda()
{
	ki -= jogo.R.rodaKi; muda(Est::roda); nRoda = 0; tRoda = 0.12; giroRoda = 0; tKi = 0;
	jogo.saida.tocar("esp_vento"); jogo.saida.tocar("fogao"); jogo.saida.aviso(lado, transformado() ? "Roda do Sol!" : "Roda de Fogo!"); jogo.saida.fala(lado, "rajadas");
}
void Lutador::atualizarRoda(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const bool g = transformado(); const double r = raioRoda(), corte = g ? R.bolaDano * R.transKi / 6.4 : R.rodaDano; const V c = meio() + d3 * 0.5; // corte: os cinco (o último vale 2,4) somam, no Sol Carmesim, o ki segurado de qualquer transformado
	aura = 0.4; giroRoda += dt * (g ? 27 : 22); ki = std::fmax(0.0, ki - R.rodaGasta * dt);
	{ const double vy = vel.y; const V f = frente(); V q = f.cruz(UP); q *= it.x; q.soma(f, it.z); if (q.tam() > 1) q.normaliza(); q *= R.laserAndar * (g ? 1.35 : 1); q.y = vel.y; vel.rumo(q, amort(9, dt)); vel.y = noAr() ? std::fmax(-6.0, vy - 14 * dt) : vy; }
	if ((tKi -= dt) <= 0) { tKi = 0.24; jogo.saida.tocar("fogo"); if (static_cast<int>(giroRoda) % 2) jogo.saida.tocar("esp_vento"); }
	for (Projetil& p : jogo.projeteis) // o tiro que entra na roda volta em brasa para quem atirou
	{
		if (p.de == this) continue; const V d = p.pos - c; if (d.tam() > r + 1.1 + p.vel.tam() * dt || p.vel.ponto(d) > 0) continue;
		const double v = std::fmax(40.0, p.vel.tam()); p.vel = (o.meio() - p.pos).normaliza() * (v * 1.15); p.de = this; p.t = 0; p.desviado = p.negro = p.laser = p.esfera = false; p.fogo = true; p.obj = novoObj(); p.antes = p.pos;
		fx(Fx::FogoGolpe, p.pos, 0.6 + p.bola * 0.6, 0, FOGO); fx(Fx::Onda, p.pos, 1.6 + p.bola * 2, 0.22, "#ffc23d"); jogo.saida.tocar("contra"); if (p.bola > 0) { jogo.saida.tocar("fogao"); jogo.congelar(0.05); tremor(0.35); jogo.saida.aviso(lado, "DEVOLVEU!"); }
	}
	const V vai = o.pos - pos; const double alto = std::fabs(vai.y), longe = hipo2(vai.x, vai.z);
	if (g && longe > r * 0.7 && dist < R.rodaPuxa && !o.derrotado() && o.invul <= 0 && e(o.estado, { Est::livre, Est::ataque, Est::ki, Est::bola, Est::raio, Est::atingido, Est::metralha })) o.pos.soma(deitado(-vai, -dir), 7.5 * dt * (1 - dist / R.rodaPuxa * 0.6)); // a do sol puxa o ar, e o rival com ele; a guarda segura no lugar
	tRoda -= dt; bool acaba = false;
	if (tRoda <= 0 && longe < r + 0.7 && alto < r + 0.8 && dir.ponto(deitado(vai, dir)) > -0.2)
	{
		tRoda = 0.17; nRoda++; const bool fecha = nRoda >= 5; Pancada h; h.poder = true; h.dano = corte * (fecha ? 2.4 : 1); h.dir = d3; h.tipo = fecha ? Tipo::forte : Tipo::leve; h.lanca = fecha ? (g ? 26 : 18) : 0; h.de = this; h.fim = fecha;
		if (const Deu q = o.receber(h); q == Deu::acertou) { fx(Fx::FogoGolpe, o.meio(), fecha ? 1.7 : 0.55, 0, FOGO); jogo.saida.tocar(fecha ? "esp_forte" : "esp_corte"); jogo.congelar(fecha ? 0.09 : 0.03); tremor(fecha ? 0.7 : 0.15); if (fecha) { jogo.saida.tocar("explosao"); jogo.saida.fala(lado, "habilidade_acerto"); } }
		else if (q == Deu::defendeu) jogo.saida.tocar("esp_aco"); acaba = fecha; // cinco cortes e o rival sai voando: ninguém fica preso nela
	}
	if (!acaba && t > 0.35 && (!it.ki || ki <= 0 || t > R.rodaDur || it.defesaP)) acaba = true; if (!acaba) return;
	if (g && nRoda < 5) // solta sem ter fechado: tudo o que ela juntou estoura em volta
	{
		fx(Fx::FogoGolpe, meio(), 3.4, 0, FOGO); fx(Fx::Onda, meio(), 9, 0.45, "#ffc23d"); jogo.saida.tocar("fogao"); jogo.saida.tocar("explosao"); tremor(0.7); jogo.soprarCarros(pos, 8, 18, this); if (!noAr()) fx(Fx::Marca, pos, 3);
		if (dist < 6.5) { Pancada h; h.poder = true; h.dano = corte * std::fmin(3.2, 6.4 - nRoda); h.dir = d3; h.tipo = Tipo::forte; h.lanca = 26; h.de = this; o.receber(h); }
	}
	cdKi = 0.35; tSeg = -0.4; tRajada = 9; muda(it.defesaP ? Est::defesa : Est::livre);
}

/* ---------- RT + Y: a Maré de Brasa, uma onda que sobe do chão; no Sol Carmesim, a Erupção, colunas que nascem debaixo do rival. Se o rival já vem com um raio, sai o Dragão Carmesim, que disputa força com ele ---------- */
bool Lutador::chamarMare()
{
	const Regras& R = jogo.R; const Lutador& o = *alvo; const bool g = transformado();
	if ((o.raio || (o.estado == Est::chidori && o.golpeT && o.golpeT->fase == 0) || (o.estado == Est::negras && !o.soltou)) && ki >= (g ? R.transPoderKi : R.raioKi)) { iniciarRaio(); return true; }
	if (ki < custoPoder() || (g && cdNegras > 0)) { negou = 0.4; if (g) jogo.saida.tocar("falhou"); return false; }
	ki -= custoPoder(); if (g) cdNegras = R.transPoderDescanso; soltou = false; muda(Est::mare);
	jogo.saida.tocar("carga"); jogo.saida.tocar("esp_saca"); jogo.saida.aviso(lado, g ? "Erupção Carmesim!" : cfg.raio + "!"); jogo.saida.fala(lado, "raio_carga"); return true;
}
void Lutador::atualizarMare(double dt)
{
	const Regras& R = jogo.R; const bool g = transformado(); const double vy = vel.y; vel *= 1 - amort(10, dt); if (noAr()) vel.y = std::fmax(-22.0, vy - 40 * dt); aura = 0.6; // no ar ele desce para cravar a espada
	if (!soltou && t >= PREPARA_MARE)
	{
		soltou = true; const V f = deitado(d3, dir), pe(pos.x, piso, pos.z); jogo.saida.tocar("fogao"); jogo.saida.tocar("esp_forte"); jogo.saida.tocar("tremor"); jogo.saida.fala(lado, "raio_fogo"); jogo.congelar(0.04); tremor(0.6);
		fx(Fx::FogoGolpe, pe + f * 1.1 + UP * 0.3, 1.5, 0, FOGO); fx(Fx::Marca, pe + f * 1.2, 1.8); if (!noAr()) fx(Fx::Pedra, pe + f * 1.2, 0.8, 8);
		if (g) for (int i = 0; i < 4; i++) { BrasaE b; b.que = BrasaE::coluna; b.obj = novoObj(); b.grande = true; b.ultima = i == 3; b.t = -0.3 * i; b.larg = i == 3 ? 2.7 : 2.0; b.forca = R.transPoder / 4.6 * (i == 3 ? 1.6 : 1); b.dir = f; b.pos = b.antes = pe; brasas.push_back(b); }
		else { BrasaE b; b.que = BrasaE::onda; b.obj = novoObj(); b.larg = 5.2; b.forca = R.mareDano; b.dir = f; b.dura = R.mareAlcance / R.mareVel; b.pos = pe + f * 1.6; b.pos.y = jogo.terraEm(b.pos.x, b.pos.z); b.antes = b.pos; brasas.push_back(b); }
	}
	if (t > PREPARA_MARE + 0.42) muda(Est::livre);
}

/* ---------- RT + X: o Tigre de Brasa, que sai da lâmina, corre sozinho pelo chão, pula e morde; no Sol Carmesim são dois, um por cada lado ---------- */
void Lutador::soltarTigre()
{
	soltou = false; muda(Est::tigre); jogo.saida.tocar("fogo"); jogo.saida.tocar("esp_saca"); jogo.saida.aviso(lado, transformado() ? "Tigres Gêmeos!" : cfg.trovao + "!");
}
void Lutador::atualizarTigre(double dt)
{
	const Regras& R = jogo.R; const bool g = transformado(); const double vy = vel.y; vel *= 1 - amort(10, dt); if (noAr()) vel.y = std::fmax(-10.0, vy - 22 * dt); aura = 0.5;
	if (!soltou && t >= PREPARA_TIGRE)
	{
		soltou = true; const V f = deitado(d3, dir), l = f.cruz(UP); jogo.saida.tocar("fera"); jogo.saida.tocar("fogao"); jogo.saida.tocar("esp_forte"); tremor(0.45); vel.soma(f, -5);
		for (int i = 0; i < (g ? 2 : 1); i++)
		{
			BrasaE b; b.que = BrasaE::tigre; b.obj = novoObj(); b.grande = g; b.curva = g ? (i ? 1 : -1) : 0; b.dura = R.tigreDur; b.forca = g ? R.transHab / 2 : R.tigreDano; b.ultima = !g || i; b.dir = (f + l * (b.curva * 0.75)).normaliza(); b.pos = pos + f * 1.4 + l * (b.curva * 0.9); const double chao_ = jogo.terraEm(b.pos.x, b.pos.z); b.alto = std::fmin(3.0, std::fmax(0.0, pos.y - chao_)); b.pos.y = chao_ + b.alto; b.antes = b.pos; brasas.push_back(b);
			fx(Fx::FogoGolpe, b.pos + UP * 0.9, 1.3, 0, FOGO);
		}
	}
	if (t > PREPARA_TIGRE + 0.34) muda(Est::livre);
}

/* ---------- o fogo que já saiu da mão dele ---------- */
void Lutador::levarBrasas(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const size_t eram = brasas.size();
	for (size_t i = 0; i < eram; i++)
	{
		BrasaE b = brasas[i]; b.antes = b.pos; b.t += dt; if (b.morre >= 0) { b.morre += dt; brasas[i] = b; continue; }
		auto morre = [&] { if (b.morre < 0) b.morre = 0; };
		auto bate = [&](double dano, const V& d, double lanca) { Pancada h; h.poder = true; h.dano = dano; h.dir = d; h.tipo = lanca > 0 ? Tipo::forte : Tipo::leve; h.lanca = lanca; h.de = this; return o.receber(h); };
		const auto barrado = [&] { return hipo2(b.pos.x, b.pos.z) > R.raioArena + 4 || (jogo.praca && jogo.muro.em(b.pos.x, b.pos.z) < 0.2); };
		auto parede = [&] { if (jogo.praca && jogo.muro.em(b.pos.x, b.pos.z) < 0.2) { const V n = jogo.muro.sai(b.pos.x, b.pos.z); jogo.baterPredio(b.pos + UP * 1.6, n, 1.8, 0.6); } fx(Fx::FogoGolpe, b.pos + UP * 1.2, 2, 0, FOGO); jogo.saida.tocar("explosao"); morre(); };
		auto pedra = [&] { if (Pedra* q = jogo.pedraEm(b.pos + UP * 0.8, 0.3)) { const V p = b.pos + UP; jogo.ferir(*q, p - b.dir, p + b.dir * 1.6, 0.9, 1, 0.4, b.dir * 6, cfg.corRaio); return true; } return false; };
		if (b.que == BrasaE::onda)
		{
			const V quer = deitado(o.pos - b.pos, b.dir), l = b.dir.cruz(UP); if (!b.pegou) { b.dir.soma(l, std::fmax(-1.0, std::fmin(1.0, quer.ponto(l) * 3)) * 0.55 * dt); b.dir.normaliza(); } // vira pouco: dá para sair do caminho
			b.pos.soma(b.dir, R.mareVel * dt); b.pos.y = jogo.terraEm(b.pos.x, b.pos.z); pedra();
			if ((b.tFx -= dt) <= 0) { b.tFx = 0.11; fx(Fx::Marca, b.pos, 1.7); if (static_cast<int>(b.t * 9) % 3 == 0) jogo.saida.tocar("fogo"); }
			const V r = o.pos - b.pos; const double frente_ = r.x * b.dir.x + r.z * b.dir.z, lat = std::fabs(r.x * l.x + r.z * l.z);
			if (!b.pegou && lat < b.larg * 0.5 + 0.5 && frente_ < 1.5 && frente_ > -1.4)
			{
				if (r.y < R.mareAltura)
				{
					b.pegou = true; V d = b.dir * 0.5 + UP * 0.85; d.normaliza(); const Deu q = bate(b.forca, d, 21); fx(Fx::FogoGolpe, o.meio(), 1.8, 0, FOGO); if (q == Deu::acertou) { jogo.saida.tocar("explosao"); jogo.congelar(0.08); tremor(0.7); jogo.saida.fala(lado, "habilidade_acerto"); } else if (q != Deu::nada) morre();
				}
				else if (r.y < 11) { b.pegou = true; morre(); BrasaE c; c.que = BrasaE::coluna; c.obj = novoObj(); c.dir = b.dir; c.larg = 1.9; c.forca = b.forca * 0.75; c.ultima = true; c.t = BrasaE::AVISA * 0.45; c.solta = true; c.pos = c.antes = V(o.pos.x, jogo.terraEm(o.pos.x, o.pos.z), o.pos.z); brasas.push_back(c); } // ele está logo acima: a onda se junta e sobe atrás dele
			}
			if (b.morre < 0 && barrado()) parede(); if (b.t > b.dura) morre();
		}
		else if (b.que == BrasaE::tigre)
		{
			const V l = b.dir.cruz(UP); V mira = o.pos - b.pos; const double longe = hipo2(mira.x, mira.z), sobe = o.pos.y - jogo.terraEm(b.pos.x, b.pos.z);
			if (b.curva != 0) mira.soma(deitado(mira, b.dir).cruz(UP), b.curva * std::fmin(7.0, longe * 0.55) * std::fmax(0.0, 1 - b.t / 0.7)); // cada um abre para o seu lado antes de fechar no rival
			const V quer = deitado(mira, b.dir); const double vira = std::atan2(quer.ponto(l), quer.ponto(b.dir)), max = (b.curva != 0 ? 4.6 : 3.0) * dt, g = std::fmax(-max, std::fmin(max, vira)); b.dir = (b.dir * std::cos(g) + l * std::sin(g)).normaliza();
			const double v = R.tigreVel * std::fmin(1.0, 0.45 + b.t * 2.2); b.pos.soma(b.dir, v * dt); const double pula = longe < 8.5 && sobe > 1 ? std::fmin(sobe, 7.5) : 0; b.alto += (pula - b.alto) * amort(pula > b.alto ? 10 : 6, dt); b.pos.y = jogo.terraEm(b.pos.x, b.pos.z) + b.alto;
			if ((b.tFx -= dt) <= 0) { b.tFx = 0.16; fx(Fx::Marca, V(b.pos.x, b.pos.y - b.alto, b.pos.z), 0.7); jogo.saida.tocar("fogo"); }
			if ((o.meio() - (b.pos + UP * 1.1 + b.dir * 0.9)).tam() < 1.75 && !o.derrotado())
			{
				V d = b.dir + UP * (b.ultima ? 0.4 : 0.12); d.normaliza(); const Deu q = bate(b.forca, d, b.ultima ? 25 : 0);
				if (q != Deu::nada) { morre(); fx(Fx::FogoGolpe, o.meio(), 2.1, 0, FOGO); jogo.saida.tocar("explosao"); if (q == Deu::acertou) { jogo.saida.tocar("fera"); fx(Fx::Onda, o.meio(), 5, 0.35, "#ffc23d"); jogo.congelar(0.1); tremor(0.8); jogo.saida.fala(lado, "habilidade_acerto"); if (!b.ultima) o.atordoado = std::fmax(o.atordoado, 0.5); } else if (q == Deu::defendeu) o.vel.soma(b.dir, 16); }
			}
			if (b.morre < 0 && (barrado() || pedra())) parede(); if (b.t > b.dura) { morre(); fx(Fx::FogoGolpe, b.pos + UP, 1.1, 0, FOGO); }
		}
		else
		{
			if (b.t >= 0 && !b.solta) { b.solta = true; V p = o.pos; p.soma(o.vel, 0.3); jogo.paraRua(p); jogo.dentro(p); b.pos = b.antes = V(p.x, jogo.terraEm(p.x, p.z), p.z); jogo.saida.tocar("tremor"); } // só na hora escolhe onde: atrás de quem corre
			if (b.t >= BrasaE::AVISA && !b.subiu) { b.subiu = true; jogo.saida.tocar("fogao"); jogo.saida.tocar("explosao"); fx(Fx::Marca, b.pos, b.larg * 1.3); fx(Fx::Pedra, b.pos, 0.9, 7); fx(Fx::Onda, b.pos + UP * 0.4, b.larg * 2.4, 0.35, "#ffc23d"); tremor(b.ultima ? 0.8 : 0.4); jogo.soprarCarros(b.pos, b.larg * 2.2, 14, this); }
			if (b.subiu && !b.pegou && b.t < BrasaE::AVISA + 0.32 && hipo2(o.pos.x - b.pos.x, o.pos.z - b.pos.z) < b.larg + 0.4 && o.pos.y - b.pos.y < 13)
			{
				const Deu q = bate(b.forca, b.ultima ? (UP + b.dir * 0.3).normaliza() : UP, b.ultima ? 24 : 0); if (q != Deu::nada) b.pegou = true; if (q == Deu::acertou) { fx(Fx::FogoGolpe, o.meio(), b.ultima ? 2 : 0.9, 0, FOGO); jogo.congelar(b.ultima ? 0.09 : 0.04); if (b.ultima) jogo.saida.fala(lado, "habilidade_acerto"); }
			}
			if (b.t > BrasaE::AVISA + 0.62) morre();
		}
		brasas[i] = b;
	}
	brasas.erase(std::remove_if(brasas.begin(), brasas.end(), [](const BrasaE& b) { return b.morre >= BrasaE::SOME; }), brasas.end());
}

/* ---------- RT + F: o Sol Carmesim. O fogo da espada se apaga e corre para o peito; o coração bate duas vezes; os olhos se abrem acesos; ele ergue a lâmina, o fogo sobe em volta e o corte acende um sol atrás dele ---------- */
void Lutador::acenderSol(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; const auto passou = [&](double q) { return t >= q && t - dt < q; }; const char* cr = cfg.corRaio.c_str(); vel = V(); invul = std::fmax(invul, 0.05);
	if (it.defesaP && t > 0.4 && t < R.solAcende - 0.1) t = R.solAcende; // a defesa pula a cena
	if (passou(dt)) { furioso = false; jogo.saida.tocar("ar_some"); jogo.saida.tocar("ar_suga"); } // a fúria vira parte da forma
	if (passou(R.solPulsa) || passou(R.solPulsa + 0.62)) { jogo.saida.tocar("punho_forte"); jogo.saida.tocar("fogo"); fx(Fx::Onda, meio() + UP * 0.2, t < R.solPulsa + 0.3 ? 2.6 : 4, 0.35, "#ff5a10"); tremor(0.25); }
	if (passou(R.solOlhos + 0.35)) { jogo.saida.tocar("olhos_abre"); jogo.saida.tocar("fogo"); tremor(0.15); }
	if (passou(R.solErgue)) { jogo.saida.tocar("katana"); jogo.saida.tocar("fogao"); jogo.saida.tocar("carga"); }
	if (t < R.solErgue) aura = 0; else if (t < R.solAcende) { aura = 1; tremor(0.1 + 0.35 * (t - R.solErgue) / (R.solAcende - R.solErgue)); if ((tKi -= dt) <= 0) { tKi = 0.22; jogo.saida.tocar("fogo"); } }
	if (t >= R.solAcende && !soltou)
	{
		soltou = true; furioso = false; tTrans = R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0; casca = couraca(); ki = std::fmin(R.ki, ki + 50); const V p = meio(), pe(pos.x, piso, pos.z);
		jogo.saida.efeito(Fx::Clarao, {}, {}, "#ffd9a0", 0.9, 0); fx(Fx::FogoGolpe, p, 4.2, 0, FOGO); fx(Fx::Onda, p, 13, 0.55, "#ffc23d"); fx(Fx::Onda, p, 7, 0.4, cr); if (!noAr()) { fx(Fx::Pedra, pe, 1.2, 14); fx(Fx::Marca, pe, 4); }
		for (const char* s : { "esp_forte", "explosao", "fogao", "barreira_forte" }) jogo.saida.tocar(s); jogo.saida.aviso(lado, maiusculas(cfg.transforma) + "!"); jogo.saida.fala(lado, "transforma"); tremor(1); jogo.congelar(0.07);
		estourar(R.ondaRaio, R.ondaDano * 0.4);
	}
	if (t > R.solPrep) { invul = 0.3; muda(Est::livre); }
}
}
