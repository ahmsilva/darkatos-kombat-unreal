// Os poderes do Roveda, o senhor do metal. Não existem no original: o Estilhaço, o Enxame de Lâminas, a Lança de Ferro e as Algemas de Ferro; e o Mestre do Magnetismo, a transformação dele, em que o capacete se monta peça por peça na cabeça
// e o ferro da terra passa a obedecer: o enxame cresce, a lança dá lugar ao Colosso de Ferro e as algemas, aos Espinhos de Ferro. Tudo sai do chão aos pedaços e se junta no ar.
// Quem desenha é o DKMetal.cpp; as poses estão em Content/Dados/movimentos.json.
#include "Regras.h"
#include <algorithm>

namespace dk
{
namespace
{
const V UP(0, 1, 0);
const char* const ACO = "#c9b8dc"; // o brilho do metal quando bate
const char* const CHAO = "#a98663";
double amort(double k, double dt) { return 1 - expo(-k * dt); }
double hipo2(double x, double z) { return std::sqrt(x * x + z * z); }
double lim(double x) { return std::fmin(1.0, std::fmax(0.0, x)); }
double suave(double k) { return k * k * (3 - 2 * k); }
bool e(Est x, std::initializer_list<Est> L) { for (Est y : L) if (x == y) return true; return false; }
V deitado(const V& d, const V& senao) { V r(d.x, 0, d.z); if (r.tam2() < 1e-4) r = V(senao.x, 0, senao.z); if (r.tam2() < 1e-4) r = V(0, 0, 1); return r.normaliza(); }
/** vira d para o rumo quer, no máximo tantos radianos */
void dobra(V& d, const V& quer, double max) { const double ang = d.angulo(quer); if (ang > 1e-3) d.rumo(quer, std::fmin(1.0, max / ang)).normaliza(); }
}

/* ---------- Y segurado: o Enxame de Lâminas. Lascas de ferro saem do chão uma a uma e giram em volta dele, que continua andando; cada uma para um tiro do rival; ao soltar o botão, todas partem ---------- */
int Lutador::maxEnxame() const { return transformado() ? 10 : 6; }
/** o lugar da lâmina k no anel, com giro radianos de volta */
V Lutador::vagaNoEnxame(double k) const
{
	const int n_ = maxEnxame(); const double g = giroEnxame + k * 6.283185307179586 / n_, r = transformado() ? 1.95 : 1.55; const V f = deitado(d3, dir), l = f.cruz(UP);
	return V(pos.x, pos.y + cfg.altura * 0.72 + std::sin(g * 2 + k) * 0.22, pos.z) + l * (std::sin(g) * r) + f * (std::cos(g) * r);
}
void Lutador::abrirEnxame()
{
	muda(Est::enxame); nEnxame = 0; tEnxame = 0; giroEnxame = 0; soltou = false;
	jogo.saida.tocar("metal_chama"); jogo.saida.aviso(lado, transformado() ? "Tempestade de Aço!" : "Enxame de Lâminas!"); jogo.saida.fala(lado, "rajadas");
}
void Lutador::atualizarEnxame(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const bool g = transformado(); const int cabe = maxEnxame(); const double custa = R.bolaKi / cabe; aura = 0.3; giroEnxame += dt * (soltou ? 7.5 : 3.4);
	{ const double vy = vel.y; const V f = frente(); V q = f.cruz(UP); q *= it.x; q.soma(f, it.z); if (q.tam() > 1) q.normaliza(); q *= R.laserAndar * (g ? 1.35 : 1); q.y = vel.y; vel.rumo(q, amort(9, dt)); vel.y = vy * (1 - amort(6, dt)); } // ele voa: fica na altura em que está
	tEnxame -= dt; int vivas = 0; FerroE* proxima = nullptr;
	for (FerroE& x : ferros) if (x.que == FerroE::lamina && !x.solta && x.morre < 0) { vivas++; if (!proxima || x.vaga < proxima->vaga) proxima = &x; }
	if (!soltou)
	{
		jogo.saida.tocar("metal_gira");
		if (it.ki && nEnxame < cabe && tEnxame <= 0 && ki >= custa)
		{
			tEnxame = g ? R.enxameCada * 0.62 : R.enxameCada; ki -= custa; FerroE x; x.que = FerroE::lamina; x.obj = novoObj(); x.vaga = nEnxame; x.grande = g; x.dura = 1.9; x.forca = R.bolaDano * (g ? R.transKi : 1) / cabe; x.larg = g ? 1.3 : 1;
			const double a_ = jogo.ale() * 6.283, d = 1.2 + jogo.ale() * 1.6; x.de = V(pos.x + std::cos(a_) * d, piso, pos.z + std::sin(a_) * d); x.de.y = jogo.terraEm(x.de.x, x.de.z); x.pos = x.antes = x.de; x.dir = UP; ferros.push_back(x); nEnxame++;
			jogo.saida.tocar("metal_monta"); if (!noAr()) fx(Fx::Pedra, x.de, 0.3, 2);
		}
		if ((!it.ki || (ki < custa && nEnxame < cabe) || t > 4.2 || it.defesaP) && t > 0.3)
		{
			if (it.defesaP || !vivas) { cdKi = 0.3; tSeg = -0.4; muda(it.defesaP ? Est::defesa : Est::livre); return; } // largou: as que giravam caem
			soltou = true; tEnxame = 0.06; fica = vivas; jogo.saida.tocar("metal_solta"); jogo.saida.fala(lado, "forte");
		}
		return;
	}
	if (tEnxame > 0) return;
	if (!proxima) { if (tEnxame < -0.22) { cdKi = 0.35; tSeg = -0.4; tRajada = 9; muda(Est::livre); } return; }
	FerroE& x = *proxima; tEnxame = g ? 0.055 : 0.07; x.solta = true; x.t = std::fmax(x.t, FerroE::JUNTA); x.dura = x.t + 1.7; x.ultima = vivas == 1 && fica >= 4; // quatro ou mais: a última arremessa
	V m = o.meio(); m.soma(o.vel, std::fmin(0.5, (m - x.pos).tam() / R.laminaVel) * 0.5); x.dir = (m - x.pos).normaliza(); x.dir += V(jogo.ale() - 0.5, jogo.ale() - 0.3, jogo.ale() - 0.5) * 0.16; x.dir.normaliza(); tRajada = 0; maoAlt = !maoAlt;
	jogo.saida.tocar("metal_lanca"); fx(Fx::Onda, x.pos, 0.8, 0.14, ACO);
}

/* ---------- RT + Y: a Lança de Ferro se junta em cima da mão, pedaço por pedaço, e sai; transformado, o Colosso de Ferro, um bloco do tamanho de um caminhão arrancado da terra. Se o rival já vem com um raio, ele responde com um feixe magnético, que disputa força ---------- */
bool Lutador::erguerLanca()
{
	const Regras& R = jogo.R; const Lutador& o = *alvo; const bool g = transformado();
	if ((o.raio || (o.estado == Est::chidori && o.golpeT && o.golpeT->fase == 0) || (o.estado == Est::negras && !o.soltou)) && ki >= (g ? R.transPoderKi : R.raioKi)) { iniciarRaio(); return true; }
	if (ki < custoPoder() || (g && cdNegras > 0)) { negou = 0.4; if (g) jogo.saida.tocar("falhou"); return false; }
	ki -= custoPoder(); if (g) cdNegras = R.transPoderDescanso; soltou = false; muda(Est::lanca);
	FerroE x; x.que = g ? FerroE::bloco : FerroE::lanca; x.obj = novoObj(); x.grande = g; x.larg = g ? 2.5 : 1; x.forca = g ? R.transPoder : R.lancaDano; x.dura = 3; const V f = deitado(d3, dir); x.dir = d3; x.de = V(pos.x, 0, pos.z) - f * (g ? 3.2 : 0.6); x.de.y = jogo.terraEm(x.de.x, x.de.z); x.pos = x.antes = lugarDaLanca(0); ferros.push_back(x);
	if (g) { fx(Fx::Pedra, x.de, 1.5, 16); fx(Fx::Detritos, x.de, 0.7, 7, CHAO, x.de); fx(Fx::PoRasteiro, x.de, 7, 1, CHAO); fx(Fx::Marca, x.de, 3); tremor(0.5); jogo.saida.tocar("metal_arranca"); } else { fx(Fx::Pedra, x.de, 0.5, 5); jogo.saida.tocar("metal_monta"); }
	jogo.saida.tocar("metal_chama"); jogo.saida.aviso(lado, g ? "Colosso de Ferro!" : cfg.raio + "!"); jogo.saida.fala(lado, "raio_carga"); return true;
}
/** onde o ferro se junta enquanto ele o segura no ar: a lança, ao lado da cabeça; o bloco, por cima dele. u: quanto já subiu, de 0 a 1 */
V Lutador::lugarDaLanca(double u) const
{
	const V f = deitado(d3, dir), l = f.cruz(UP); const double s = suave(lim(u));
	if (transformado()) return pos - f * (3.2 - 2.0 * s) + UP * (-1.5 + 7.1 * s);
	return pos + l * 0.75 - f * (0.35 + 0.5 * lim((u - 0.75) * 4)) + UP * (cfg.altura * (0.75 + 0.4 * s)); // no fim ela recua, para sair com força
}
void Lutador::atualizarLanca(double dt)
{
	const Regras& R = jogo.R; const bool g = transformado(); const double vy = vel.y, prepara = g ? PREPARA_BLOCO : PREPARA_LANCA; vel *= 1 - amort(10, dt); vel.y = vy * (1 - amort(8, dt)); aura = 0.55;
	if (!soltou)
	{
		FerroE* x = nullptr; for (FerroE& y : ferros) if (!y.solta && y.morre < 0 && (y.que == FerroE::lanca || y.que == FerroE::bloco)) x = &y; if (!x) { muda(Est::livre); return; }
		x->pos = lugarDaLanca(t / prepara); V m = alvo->meio(); m.soma(alvo->vel, std::fmin(0.7, dist / (g ? R.blocoVel : R.lancaVel)) * 0.55); x->dir = (m - x->pos).normaliza(); if (g) tremor(0.12 + 0.2 * t / prepara); if (t < prepara) return;
		soltou = true; x->solta = true; x->t = std::fmax(x->t, FerroE::JUNTA); x->dura = x->t + (g ? 2.6 : 1.9); vel.soma(x->dir, g ? -9 : -5); tremor(g ? 0.8 : 0.45); jogo.congelar(g ? 0.05 : 0.03); jogo.saida.tocar(g ? "metal_bloco" : "metal_lanca_forte"); jogo.saida.tocar("dash"); jogo.saida.fala(lado, "raio_fogo");
		fx(Fx::Onda, x->pos, g ? 7 : 3, 0.3, ACO); fx(Fx::Barreira, x->pos + x->dir * 1.5, g ? 4 : 2, 0, "#ffffff", x->pos + x->dir * 3); if (!noAr()) fx(Fx::PoRasteiro, pos, g ? 9 : 4, 0.8, CHAO);
	}
	if (t > prepara + 0.36) muda(Est::livre);
}

/* ---------- RT + X: as Algemas de Ferro prendem o rival e o erguem. Com o direcional para trás ele vem até a mão, tonto; sem isso, é jogado contra o chão. Transformado, os Espinhos de Ferro rasgam a terra até o rival ---------- */
void Lutador::lancarAlgemas()
{
	soltou = puxando = false; puxaFerro = false; tAlgema = 0; muda(Est::algema); jogo.saida.tocar("metal_chama"); jogo.saida.aviso(lado, transformado() ? "Espinhos de Ferro!" : "Algemas de Ferro!");
}
void Lutador::atualizarAlgema(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; Lutador& o = *alvo; const bool g = transformado(); const double vy = vel.y; vel *= 1 - amort(10, dt); vel.y = vy * (1 - amort(8, dt)); aura = 0.45; if (t < PREPARA_ALGEMA) return; const V f = deitado(d3, dir);
	if (!soltou)
	{
		soltou = true; if (!g)
		{
			FerroE x; x.que = FerroE::algema; x.obj = novoObj(); x.solta = true; x.dura = 0.85; x.dir = d3; x.de = V(pos.x, piso, pos.z) + f * 1.2; x.de.y = jogo.terraEm(x.de.x, x.de.z); x.pos = x.antes = meio() + d3 * 1.1; ferros.push_back(x); jogo.saida.tocar("metal_lanca"); fx(Fx::Onda, x.pos, 1.8, 0.2, ACO); if (!noAr()) fx(Fx::Pedra, x.de, 0.4, 4);
			return;
		}
		jogo.saida.tocar("metal_arranca"); tremor(0.6); if (!noAr()) { fx(Fx::Marca, pos + f * 0.8, 2); fx(Fx::Pedra, pos + f * 0.8, 0.9, 8); } const V pe(pos.x, 0, pos.z); const double longe = std::fmin(34.0, hipo2(d3.x, d3.z) * dist); const int quantos = 6;
		for (int k = 0; k < quantos; k++) // uma fila que corre até ele; só o último, debaixo do rival, leva a força toda
		{
			const bool fim = k == quantos - 1; FerroE x; x.que = FerroE::espinho; x.obj = novoObj(); x.grande = fim; x.ultima = fim; x.solta = !fim; x.t = -0.055 * k; x.larg = fim ? 2.1 : 1.0 + 0.12 * k; x.alto = fim ? 5.2 : 2.0 + 0.45 * k; x.dura = FerroE::AVISA + 1.0; x.forca = fim ? R.transHab : R.transHab * 0.12; x.dir = f;
			const V l = f.cruz(UP); x.pos = pe + f * (2.4 + (longe - 4.5) * k / (quantos - 1.0)) + l * (k % 2 ? 0.55 : -0.55); if (!fim && longe < 7 && k) continue; x.pos.y = jogo.terraEm(x.pos.x, x.pos.z); x.antes = x.de = x.pos; ferros.push_back(x);
		}
		return;
	}
	if (g) { if (t > PREPARA_ALGEMA + 0.42) muda(Est::livre); return; }
	FerroE* x = nullptr; for (FerroE& y : ferros) if (y.que == FerroE::algema && y.morre < 0) x = &y;
	if (!puxando)
	{
		if (x && x->pegou) { puxando = true; tAlgema = 0; puxaFerro = it.z < -0.4; jogo.saida.tocar("metal_prende"); jogo.saida.tocar("punho"); jogo.congelar(0.07); tremor(0.4); fx(Fx::Onda, o.meio(), 2.4, 0.25, ACO); jogo.saida.fala(lado, "habilidade_acerto"); return; }
		if (!x || t > PREPARA_ALGEMA + 1.0) muda(Est::livre); return;
	}
	const auto larga = [&] { if (x) x->morre = 0; puxando = false; };
	if (o.estado != Est::atingido) { larga(); muda(Est::livre); return; } // escapou
	tAlgema += dt; if (tAlgema < 0.3 && it.z < -0.4) puxaFerro = true;
	if (tAlgema < ERGUE_ALGEMA) { const double quer = std::fmin(R.teto, std::fmax(pos.y, o.piso) + (puxaFerro ? 1.6 : 4.2)); o.vel = V(0, (quer - o.pos.y) * 9, 0); return; } // sobe de braços presos
	if (puxaFerro)
	{
		o.vel = d3; o.vel *= -R.puxaVel; if (Pedra* p = jogo.pedraEm(o.pos, 0.55)) { jogo.varar(*p, o.pos, -d3, 1.35, R.puxaVel); o.tVarou = jogo.t; }
		if (dist < 1.9)
		{
			larga(); o.vel = V(); Pancada h; h.poder = true; h.dano = R.algemaDano * 0.6; h.dir = d3; h.de = this; o.receber(h); if (o.estado == Est::atingido) { o.vel = V(); o.atordoado = R.puxaTonto; } // chega tonto: dá para emendar um combo
			jogo.congelar(0.08); jogo.saida.tocar("metal_acerto"); jogo.saida.tocar("punho_forte"); muda(Est::livre); return;
		}
		if (tAlgema > ERGUE_ALGEMA + R.puxaDur) { larga(); o.vel *= 0.2; o.atordoado = o.t + 0.2; muda(Est::livre); }
		return;
	}
	larga(); Pancada h; h.poder = true; h.dano = R.algemaDano; h.dir = (f * 0.45 - UP).normaliza(); h.tipo = Tipo::forte; h.lanca = 34; h.altura = -1; h.de = this; o.receber(h); if (o.estado == Est::arremessado) o.vel = h.dir * 42; // a mão desce, e ele desce junto
	fx(Fx::Barreira, o.meio(), 2.2, 0, "#ffffff", o.meio() + h.dir); jogo.saida.tocar("metal_solta"); jogo.saida.tocar("dash"); tremor(0.6); muda(Est::livre); cdKi = 0.15;
}

/* ---------- o ferro que está no ar, girando em volta dele ou já solto ---------- */
void Lutador::levarFerros(double dt)
{
	const Regras& R = jogo.R; Lutador& o = *alvo;
	for (FerroE& x : ferros)
	{
		x.antes = x.pos; x.t += dt; x.giroAntes = x.giro; if (x.morre >= 0) { x.morre += dt; continue; }
		const auto morre = [&] { if (x.morre < 0) x.morre = 0; };
		const auto bate = [&](double dano, const V& d, double lanca) { Pancada h; h.poder = true; h.dano = dano; h.dir = d; h.tipo = lanca > 0 ? Tipo::forte : Tipo::leve; h.lanca = lanca; h.de = this; return o.receber(h); };
		const auto noMuro = [&] { return hipo2(x.pos.x, x.pos.z) > R.raioArena + 6 || (jogo.praca && x.pos.y < 60 && jogo.muro.em(x.pos.x, x.pos.z) < 0.2); };
		const auto rombo = [&](double raio) { if (jogo.praca && jogo.muro.em(x.pos.x, x.pos.z) < 0.4) { const V n_ = jogo.muro.sai(x.pos.x, x.pos.z); jogo.baterPredio(x.pos, n_, raio, 0); } };
		const auto naPedra = [&](double raio, double forca) { if (Pedra* q = jogo.pedraEm(x.pos, 0.2)) { jogo.ferir(*q, x.pos - x.dir, x.pos + x.dir * 1.6, raio, 1, forca, x.dir * 8, cfg.corRaio); return true; } return false; };
		if (x.que == FerroE::lamina && !x.solta) // girando em volta dele
		{
			if (estado != Est::enxame) { morre(); continue; }
			const V quer = vagaNoEnxame(x.vaga); x.pos = x.de; x.pos.rumo(quer, suave(lim(x.t / FerroE::JUNTA))); x.dir = (quer - pos); x.dir.y = 0; x.dir = x.dir.normaliza().cruz(UP); x.giro += dt * 5; if (x.t < FerroE::JUNTA) continue;
			for (Projetil& p : jogo.projeteis) // o tiro do rival bate nela, e não nele
			{
				if (p.de == this || p.desviado || p.t > 2 || (p.pos - meio()).tam() > 3.1 + p.vel.tam() * dt) continue; p.t = 99; p.desviado = true; x.pos = p.pos; morre(); fx(Fx::Impacto, p.pos, 0.45, 0, ACO); fx(Fx::Onda, p.pos, 1.4 + p.bola * 2, 0.2, ACO); jogo.saida.tocar("metal_apara"); if (p.bola > 0) { tremor(0.35); jogo.congelar(0.04); } break;
			}
			continue;
		}
		if (x.que == FerroE::lamina || x.que == FerroE::lanca)
		{
			const bool lanca_ = x.que == FerroE::lanca; if (!x.solta) { if (estado != Est::lanca) morre(); continue; } // quem foi acertado deixa cair
			if (!x.pegou) dobra(x.dir, (o.meio() - x.pos).normaliza(), (lanca_ ? 0.55 : 1.5) * dt); const double v = lanca_ ? R.lancaVel : R.laminaVel; x.giro += dt * (lanca_ ? 9 : 4);
			for (int k = 0; k < 2 && x.morre < 0; k++)
			{
				x.pos.soma(x.dir, v * dt / 2); const V r = o.meio() - x.pos;
				if (!x.pegou && !o.derrotado() && r.tam() < (lanca_ ? 1.35 : 1.0))
				{
					V d = x.dir; if (x.ultima || lanca_) { d.y += 0.18; d.normaliza(); } const Deu q = bate(x.forca, d, lanca_ ? 32 : x.ultima ? 22 : 0);
					if (q == Deu::refletiu) { x.pegou = true; x.dir = o.paraOLado(x.dir); x.t = 0.4; x.dura = 1; }
					else if (q != Deu::nada)
					{
						morre(); x.pegou = true; fx(Fx::Onda, o.meio(), lanca_ ? 5 : 1.5, lanca_ ? 0.3 : 0.16, ACO); jogo.saida.tocar(q == Deu::defendeu ? "metal_apara" : lanca_ ? "metal_crava" : "metal_acerto");
						if (q == Deu::acertou && lanca_) { jogo.congelar(0.1); tremor(0.8); jogo.saida.tocar("punho_forte"); jogo.saida.fala(lado, "habilidade_acerto"); } else if (q == Deu::acertou && x.ultima) { jogo.congelar(0.07); tremor(0.5); }
					}
				}
				else if (const double chao_ = jogo.terraEm(x.pos.x, x.pos.z); x.pos.y < chao_ + 0.15 || noMuro()) { if (x.pos.y < chao_ + 0.15) { x.pos.y = chao_ + 0.15; fx(Fx::Marca, x.pos, lanca_ ? 1.6 : 0.5); fx(Fx::Pedra, x.pos, lanca_ ? 0.8 : 0.3, lanca_ ? 8 : 2); } else rombo(lanca_ ? 1.9 : 0.7); jogo.saida.tocar(lanca_ ? "metal_crava" : "metal_fura"); x.cravada = true; morre(); }
				else if (naPedra(lanca_ ? 1 : 0.4, lanca_ ? 0.6 : 0.2)) { jogo.saida.tocar("metal_fura"); x.cravada = true; morre(); }
			}
			if (x.t > x.dura) morre();
		}
		else if (x.que == FerroE::bloco)
		{
			if (!x.solta) { x.giro += dt * 0.5; if (estado != Est::lanca) morre(); continue; }
			if (!x.pegou) dobra(x.dir, (o.meio() - x.pos).normaliza(), 0.5 * dt); x.pos.soma(x.dir, R.blocoVel * dt); x.giro += dt * 2.6; if ((x.tFx -= dt) <= 0) { x.tFx = 0.09; fx(Fx::Pedra, x.pos, 0.4, 2); }
			const double chao_ = jogo.terraEm(x.pos.x, x.pos.z); const bool nele = !x.pegou && !o.derrotado() && (o.meio() - x.pos).tam() < x.larg + 0.7, noChao_ = x.pos.y < chao_ + x.larg * 0.55;
			if (!nele && !noChao_ && !noMuro() && !naPedra(2.4, 1) && x.t <= x.dura) continue;
			V d = x.dir; d.y = std::fmax(d.y, 0.0) + 0.25; d.normaliza(); Deu q = Deu::nada; if (nele || (!o.derrotado() && (o.meio() - x.pos).tam() < x.larg + 3)) q = bate(nele ? x.forca : x.forca * 0.45, d, 36); // estourou perto: pega de raspão
			if (q == Deu::refletiu) { x.pegou = true; x.dir = o.paraOLado(x.dir); x.t = 1; x.dura = 1.8; continue; }
			if (noMuro()) rombo(3.2); if (noChao_ || x.pos.y < chao_ + 5) { const V c(x.pos.x, chao_, x.pos.z); fx(Fx::Marca, c, 5); fx(Fx::Detritos, c, 0.9, 10, CHAO, c); fx(Fx::PoRasteiro, c, 13, 1.3, CHAO); }
			morre(); fx(Fx::Onda, x.pos, 12, 0.5, ACO); fx(Fx::Pedra, x.pos, 1.6, 18); jogo.saida.tocar("metal_desaba"); jogo.saida.tocar("explosao"); jogo.saida.tocar("estrondo"); jogo.congelar(q == Deu::acertou ? 0.13 : 0.03); tremor(1); jogo.soprarCarros(x.pos, 11, 24, this); jogo.soprarVidros(x.pos, 14); if (q == Deu::acertou) jogo.saida.fala(lado, "habilidade_acerto");
		}
		else if (x.que == FerroE::algema)
		{
			if (x.pegou) { x.pos = o.meio(); x.giro += dt * 3; if (estado != Est::algema || o.estado != Est::atingido) morre(); continue; }
			if (estado != Est::algema) { morre(); continue; } dobra(x.dir, (o.meio() - x.pos).normaliza(), 3.2 * dt); x.pos.soma(x.dir, R.algemaVel * dt); x.giro += dt * 12;
			if ((o.meio() - x.pos).tam() < 1.3) { if (o.serPuxado(this)) { x.pegou = true; x.t = 0; x.pos = o.meio(); } else morre(); }
			else if (x.t > x.dura || noMuro() || x.pos.y < jogo.terraEm(x.pos.x, x.pos.z)) morre();
		}
		else // espinho: o chão avisa, ele sobe de uma vez, fica um instante e volta para a terra
		{
			if (x.t >= 0 && !x.solta) { x.solta = true; V p = o.pos; p.soma(o.vel, 0.28); jogo.paraRua(p); jogo.dentro(p); x.pos = x.antes = x.de = V(p.x, jogo.terraEm(p.x, p.z), p.z); x.alto = std::fmin(12.0, std::fmax(x.alto, o.pos.y - x.pos.y + 3.4)); fx(Fx::Pedra, x.pos, 0.4, 5); } // só na hora escolhe onde: atrás de quem corre
			const double avisa = x.ultima ? FerroE::AVISA : 0.12; if (x.t >= avisa && !x.subiu) { x.subiu = true; jogo.saida.tocar(x.ultima ? "metal_espinho" : "metal_fura"); fx(Fx::Marca, x.pos, x.larg * 1.4); fx(Fx::Pedra, x.pos, x.ultima ? 1.1 : 0.5, x.ultima ? 12 : 4); tremor(x.ultima ? 0.85 : 0.3); if (x.ultima) { fx(Fx::PoRasteiro, x.pos, 7, 0.9, CHAO); jogo.saida.tocar("tremor"); jogo.soprarCarros(x.pos, x.larg * 2.2, 16, this); } }
			if (x.subiu && !x.pegou && x.t < avisa + 0.3 && hipo2(o.pos.x - x.pos.x, o.pos.z - x.pos.z) < x.larg + 0.35 && o.pos.y - x.pos.y < x.alto + 0.5)
			{
				const Deu q = bate(x.forca, x.ultima ? (UP + x.dir * 0.3).normaliza() : UP, x.ultima ? 27 : 0); if (q != Deu::nada) x.pegou = true; if (q == Deu::acertou && x.ultima) { jogo.saida.tocar("metal_crava"); jogo.congelar(0.1); tremor(0.9); fx(Fx::Onda, o.meio(), 5, 0.3, ACO); jogo.saida.fala(lado, "habilidade_acerto"); }
			}
			if (x.t > avisa + (x.ultima ? 0.95 : 0.7)) morre();
		}
	}
	ferros.erase(std::remove_if(ferros.begin(), ferros.end(), [](const FerroE& x) { return x.morre >= FerroE::SOME; }), ferros.end());
}

/* ---------- RT + F: o Mestre do Magnetismo. Ele fecha os olhos e abre a mão; o ferro sobe da terra em volta; as placas do capacete voam para a cabeça dele e se encaixam, uma depois da outra; os olhos se abrem, e o chão inteiro responde ---------- */
void Lutador::vestirCapacete(double dt, const Comandos& it)
{
	const Regras& R = jogo.R; const auto passou = [&](double q) { return t >= q && t - dt < q; }; const char* cr = cfg.corRaio.c_str(); vel = V(); invul = std::fmax(invul, 0.05);
	if (it.defesaP && t > 0.4 && t < R.ferroAbre - 0.1) t = R.ferroAbre; // a defesa pula a cena
	if (passou(dt)) { jogo.saida.tocar("ar_some"); jogo.saida.tocar("metal_campo_sobe"); }
	if (passou(R.ferroErgue)) { jogo.saida.tocar("metal_arranca"); tremor(0.35); if (!noAr()) { fx(Fx::Pedra, pos, 0.7, 10); fx(Fx::PoRasteiro, pos, 6, 1, CHAO); } }
	if (t > R.ferroErgue && t < R.ferroFecha) { tremor(0.05); const double cada = (R.ferroFecha - R.ferroJunta) / 10; for (int k = 0; k < 10; k++) if (passou(R.ferroJunta + cada * (k + 1) - 0.03)) { jogo.saida.tocar(k == 9 ? "metal_tranca" : "metal_encaixa"); tremor(k == 9 ? 0.3 : 0.12); } }
	if (passou(R.ferroOlhos)) { jogo.saida.tocar("metal_olhos"); tremor(0.2); }
	aura = t < R.ferroErgue ? 0 : 0.5; if (t > R.ferroOlhos && t < R.ferroAbre) tremor(0.1 + 0.3 * (t - R.ferroOlhos) / (R.ferroAbre - R.ferroOlhos));
	if (t >= R.ferroAbre && !soltou)
	{
		soltou = true; tTrans = R.transDura; cdPuxa = cdNegras = 0; nCorrente = 0; casca = couraca(); ki = std::fmin(R.ki, ki + 50); const V p = meio(), pe(pos.x, piso, pos.z);
		jogo.saida.efeito(Fx::Clarao, {}, {}, "#e6d8ff", 0.7, 0); fx(Fx::Onda, p, 14, 0.6, cr); fx(Fx::Onda, p, 7, 0.4, ACO); if (!noAr()) { fx(Fx::Pedra, pe, 1.3, 16); fx(Fx::Marca, pe, 4); fx(Fx::Detritos, pe, 0.7, 9, CHAO, pe); fx(Fx::PoRasteiro, pe, 14, 1.3, CHAO); }
		for (const char* s : { "metal_abre", "estrondo" }) jogo.saida.tocar(s); jogo.saida.aviso(lado, maiusculas(cfg.transforma) + "!"); jogo.saida.fala(lado, "transforma"); tremor(1); jogo.congelar(0.07); estourar(R.ondaRaio, R.ondaDano * 0.4);
	}
	if (t > R.ferroPrep) { invul = 0.3; muda(Est::livre); }
}
}
