// Os prédios da Praça Sete apanham, perdem a base, desabam e viram um monte de entulho em que se pisa. Quem desenha é DKArena e DKDestrocos
#include "Cena.h"
#include "Rocha.h"
#include "Acaso.h"
#include <algorithm>

namespace dk
{
namespace { double suave(double x) { x = std::fmin(1.0, std::fmax(0.0, x)); return x * x * (3 - 2 * x); } double altura2(double a, double b, double x) { return suave((x - a) / (b - a)); } int novaVersao() { static int n = 0; return ++n; } } // o número não se repete nem de uma partida para outra

double Predio::fora(double px, double pz) const
{
	double m = 1e18; bool dentro = false; const size_t n = p.size();
	for (size_t i = 0, j = n - 1; i < n; j = i++)
	{
		const V &a = p[j], &b = p[i]; const double ux = b.x - a.x, uz = b.z - a.z, t = std::fmin(1.0, std::fmax(0.0, ((px - a.x) * ux + (pz - a.z) * uz) / std::fmax(1e-9, ux * ux + uz * uz))), dx = a.x + ux * t - px, dz = a.z + uz * t - pz; m = std::fmin(m, dx * dx + dz * dz);
		if ((a.z > pz) != (b.z > pz) && px < ux * (pz - a.z) / (b.z - a.z) + a.x) dentro = !dentro;
	}
	return dentro ? -std::sqrt(m) : std::sqrt(m);
}
double Predio::aguenta() const { return 26 + alto * 0.35 + raio * 0.25; }
double Predio::dura() const { return 0.7 + std::sqrt(2 * alto / 9.0); }
double Predio::monte(double px, double pz, double sorte) const
{
	if (hipo(px - x, pz - z) > raio + BEIRA) return 0; auto nota = [&](double f, double y) { return ruido(V(px * f, sorte + y, pz * f)); }; const double miudo = nota(0.34, 5.3), d = BEIRA * (0.72 + 0.28 * miudo) - fora(px, pz); if (d <= 0) return 0; // d: metros para dentro da beirada do entulho
	const double h = std::fmin(6.0, 1.8 + alto * 0.05);
	return h * altura2(0, h * 1.9, d) * std::fmax(0.25, 0.78 + 0.42 * nota(0.11, 0) + 0.2 * miudo + 0.07 * nota(0.8, 9.7));
}

void Partida::restaurarPredios() { predios.assign(praca ? D.predios.size() : 0, PredioVivo()); for (PredioVivo& e : predios) e.sorte = sorteio(1, 900); if (praca) { muro = D.muro; muroVersao = novaVersao(); } }
int Partida::predioEm(const V& p, double folga) const
{
	int qual = -1; for (size_t i = 0; i < predios.size(); i++)
	{
		const Predio& q = D.predios[i]; if (predios[i].caiu || hipo(p.x - q.x, p.z - q.z) > q.raio + folga) continue; if (const double d = q.fora(p.x, p.z); d < folga) { folga = d; qual = static_cast<int>(i); }
	}
	return qual;
}
bool Partida::acimaDosPredios(const V& p) const { if (temEntorno() && !cena) return p.y >= D.entorno.baixo && muro.em(p.x, p.z) < 2.5 && muroNo(p, 0) >= 2.5; const int i = predioEm(p, 2.5); return i >= 0 && p.y > D.predios[i].alto + 0.5; }
void Partida::baterPredio(const V& onde, const V& paraFora, double raio, double calor)
{
	if (!praca) return; int i = predioEm(onde, 3); if (!temEntorno() || cena) { if (i >= 0 && onde.y > D.predios[i].alto + 0.5) return; } // passou por cima do telhado
	else { int dono; if (solidoEm(onde, -0.5, 0, &dono) < 3) i = dono < static_cast<int>(predios.size()) ? dono : -1; else if (onde.y > D.entorno.baixo) return; } // os do entorno só racham
	double forca = 0.15 + raio * 0.3; saida.efeito(Fx::Fachada, onde, onde + paraFora, {}, raio, calor); if (i >= 0) if (const Estrutura* const q = estrutura(i)) // um dos que têm andares: o buraco é de verdade
	{
		const Estrutura::Perto k = q->perto(onde.x - D.predios[i].x, onde.z - D.predios[i].z); V m = onde; if (k.f > -0.3) m.soma(k.n, -k.f - 0.3); const V vai = paraFora.tam2() > 0.01 ? paraFora * -(3 + raio * 2.4) : V(0, -5, 0); if (romper(i, m, raio, vai) > 5) forca += 0.2;
	}
	if (!cena) saida.quebra("parede", forca, onde); /* na cena, quem escolhe os sons é o roteiro */
	if (i < 0 || fase != Fase::luta || cena) return;
	PredioVivo& e = predios[i]; if (e.tCai >= 0) return; const double base = onde.y < 12 ? 1 : onde.y < 25 ? 0.5 : 0.25; // quem segura o prédio é a base
	const double peso = raio * raio * base; e.dano += peso; e.lado += paraFora * peso; if (e.dano >= D.predios[i].aguenta()) derrubarPredio(i);
}
void Partida::soprarVidros(const V& onde, double raio)
{
	if (!praca) return; int saiu = 0; V antes[3]; // as fachadas em volta, cada uma no ponto que recebe o sopro
	for (int k = 0; k < 12 && saiu < 3; k++)
	{
		const double g = k * 0.5235988; const V d(std::cos(g), 0, std::sin(g)); const double s = muroAte(onde, d, raio, 0); if (s >= raio) continue; V m = onde + d * s; bool perto = false; for (int j = 0; j < saiu; j++) perto |= (antes[j] - m).tam() < raio * 0.8; if (perto) continue;
		if (const int i = predioEm(m, 3); temEntorno() ? acimaDosPredios(m) : i < 0 || m.y > D.predios[i].alto) continue; antes[saiu++] = m; saida.efeito(Fx::Vidros, m, m + muroSai(m, 0), {}, std::fmax(2.5, raio * 0.85 - s * 0.45), 0);
	}
	if (saiu) saida.quebra("vidraca", 0.3 + raio / 30, antes[0]);
}
void Partida::arrasar(const V& c, double de, double ate, double k, const std::string& cor)
{
	for (Pedra& q : pedras)
	{
		if (!q.viva) continue; const double larg = q.forma ? q.forma->rmax : q.r; V d(q.x - c.x, 0, q.z - c.z); const double l = d.tam(), beira = std::fmax(0.0, l - larg); if (beira < de || beira >= ate) continue; if (l < 0.1) d = V(1, 0, 0); d.normaliza();
		const V boca = V(q.x, std::fmin(q.h * 0.6, 0.8 + ale() * 2.6), q.z) - d * larg; ferir(q, boca, boca + d * (larg * (0.4 + 1.5 * k)), 0.5 + 1.1 * k, 0.5, 0.4 + 0.6 * k, d * (5 + 13 * k), cor);
	}
	if (!praca) return; const double gira = ale() * 0.45;
	for (int i = 0; i < 14; i++) // a parede que recebe a força em cada direção
	{
		const double g = gira + i * 0.4487990; const V d(std::cos(g), 0, std::sin(g)); const double s = muroAte(c, d, ate, 0); if (s < de || s >= ate) continue;
		V m = c + d * s; m.y = std::fmax(c.y, 0.0) + 1.2 + ale() * (2 + 7 * k); baterPredio(m, muroSai(m, 0), 1.1 + 1.5 * k, 0.7);
	}
}
int Partida::predioPerto(const V& p, double longe) const
{
	int qual = -1; for (size_t i = 0; i < predios.size(); i++)
	{
		const Predio& q = D.predios[i]; if (predios[i].caiu || predios[i].tCai >= 0 || q.fora(a.pos.x, a.pos.z) < 6 || q.fora(b.pos.x, b.pos.z) < 6) continue;
		if (const double d = q.fora(p.x, p.z); d < longe) { longe = d; qual = static_cast<int>(i); }
	}
	return qual;
}
void Partida::derrubarPredio(int i)
{
	PredioVivo& e = predios[i]; const Predio& q = D.predios[i]; if (e.tCai >= 0) return; e.tCai = 0; e.dano = q.aguenta(); e.lado.y = 0; if (e.lado.tam2() < 1e-6) e.lado = V(-q.x, 0, -q.z); e.lado.normaliza(); if (!cena) { const double g = sorteio(-0.35, 0.35), c = std::cos(g), s = std::sin(g); e.lado = V(e.lado.x * c - e.lado.z * s, 0, e.lado.x * s + e.lado.z * c); } // tomba para onde a base foi comida, um pouco mais para um lado ou para o outro
	saida.efeito(Fx::Desaba, V(q.x, 0, q.z), V(q.x, 0, q.z) + e.lado, {}, i, q.alto); if (!cena) saida.quebra("desmorona", 0.45 + q.alto / 90, V(q.x, std::fmin(q.alto * 0.3, 15.0), q.z)); /* um som só, comprido: o prédio desce dentro dele, e o laço de escombros vem por baixo */ tremor = std::fmax(tremor, 0.8);
}
void Partida::passoPredios(double dt)
{
	for (size_t i = 0; i < predios.size(); i++)
	{
		PredioVivo& e = predios[i]; if (e.tCai < 0 && e.sujo && t >= e.tConfere) { e.tConfere = t + 0.12; firmar(static_cast<int>(i)); } if (e.tCai < 0) continue; const Predio& q = D.predios[i]; const double T = q.dura(); if (e.tCai >= T + 0.5) continue;
		const double era = e.tCai; e.tCai += dt; const double k = e.tCai / T, k0 = era / T; const double longe = std::fmax(0.0, std::fmin(q.fora(a.pos.x, a.pos.z), q.fora(b.pos.x, b.pos.z)));
		if (k < 1) tremor = std::fmax(tremor, (0.25 + 0.5 * k) / (1 + longe * 0.03));
		if (k0 < 0.6 && k >= 0.6) // o entulho chega à calçada: quem está colado apanha uma vez e é jogado para a rua
		{
			for (Lutador* o : l)
			{
				if (fase != Fase::luta || cena || o->vara.ativo || t - o->tVarou < 0.8 || o->pos.y > std::fmin(16.0, q.alto) || q.fora(o->pos.x, o->pos.z) > 4.5) continue;
				Pancada h; h.dano = 60; h.dir = muro.sai(o->pos.x, o->pos.z); h.tipo = Tipo::forte; h.lanca = 20; h.de = o->alvo; h.conta = false; if (o->receber(h) == Deu::acertou) o->tEsmagado = t;
			}
			for (Carro& c : carros) if (c.descanso <= 0 && q.fora(c.pos.x, c.pos.z) < 5) { const V n = muro.sai(c.pos.x, c.pos.z); jogarCarro(c, n * 12 + V(0, 5, 0), c.pos - n * c.meia().z, nullptr, 1.1); }
		}
		if (k0 < 0.8 && k >= 0.8) { e.caiu = true; if (!cena || (!cena->final && cena->qual != Cena::tengai)) abrirMuro(static_cast<int>(i)); /* no final cai a cidade inteira e não há mais luta: refazer as paredes a cada prédio só travaria a imagem. No Tengai Shinsei quem as abre, uma por passo, é Cena::contempla */ if (!cena) saida.quebra("laje", 1, V(q.x, 2, q.z)); tremor = std::fmax(tremor, 1 / (1 + longe * 0.03)); }
	}
}
/** o prédio i virou entulho: onde ele estava se passa. Só as células que dependiam dele são refeitas */
void Partida::abrirMuro(int i)
{
	const Predio& q = D.predios[i]; const std::vector<float> era = muro.d; const int n = muro.n; if (!n) return; const bool tem = temEntorno(); const double PATIO = tem ? 0.3 : 6; // o pátio de trás, que não é prédio nem rua, também abre; com o entorno ele tem laje e fica
	const double longe = q.raio + 60; const int x0 = std::max(0, static_cast<int>((q.x - longe - muro.x0) / muro.passo)), x1 = std::min(n - 1, static_cast<int>((q.x + longe - muro.x0) / muro.passo)), z0 = std::max(0, static_cast<int>((q.z - longe - muro.z0) / muro.passo)), z1 = std::min(n - 1, static_cast<int>((q.z + longe - muro.z0) / muro.passo));
	auto emPe = [&](double x, double z) { double m = 1e9; for (size_t k = 0; k < predios.size(); k++) { const Predio& o = D.predios[k]; if (!predios[k].caiu && hipo(x - o.x, z - o.z) - o.raio < m) m = std::fmin(m, o.fora(x, z)); } if (tem) if (const double e = solidoEm(V(x, 1, z), 0, static_cast<int>(predios.size())); e < Dados::Entorno::LONGE) m = std::fmin(m, e); return m; }; // distância ao prédio em pé mais perto
	std::vector<uint8_t> abre(era.size(), 0); std::vector<float> perto(era.size(), 1e9f);
	for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++)
	{
		const size_t c = static_cast<size_t>(z) * n + x; const double X = muro.x0 + x * muro.passo, Z = muro.z0 + z * muro.passo, f = q.fora(X, Z); perto[c] = static_cast<float>(f); if (era[c] < 0 && f < PATIO && emPe(X, Z) > 0) abre[c] = 1;
	}
	for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++)
	{
		const size_t c = static_cast<size_t>(z) * n + x; const double X = muro.x0 + x * muro.passo, Z = muro.z0 + z * muro.passo, f = perto[c];
		if (era[c] >= 0 ? f > era[c] + 0.4 : !abre[c]) { if (era[c] < 0) muro.d[c] = static_cast<float>(-std::fmax(0.3, std::fmin(-static_cast<double>(era[c]), std::fmax(0.3, f - PATIO)))); continue; } // perto de outro: não muda
		double m = std::fmin(12.0, std::fmin(emPe(X, Z), tem ? 99 : 165 - hipo(X, Z))); // além daí há prédio que não desaba
		const int R = 8; for (int b = std::max(0, z - R); b <= std::min(n - 1, z + R); b++) for (int a_ = std::max(0, x - R); a_ <= std::min(n - 1, x + R); a_++) { const size_t e = static_cast<size_t>(b) * n + a_; if (era[e] < 0 && !abre[e]) m = std::fmin(m, hipo(a_ - x, b - z) * muro.passo - 0.7); }
		muro.d[c] = static_cast<float>(std::fmax(0.05, m));
	}
	muroVersao = novaVersao();
}
void Partida::semParedes() { muroVersao = novaVersao(); }
double Partida::monteEm(double x, double z) const
{
	if (lava.ativo) return 0;
	double h = 0; for (size_t i = 0; i < predios.size(); i++) if (predios[i].caiu) h = std::fmax(h, D.predios[i].monte(x, z, predios[i].sorte) * subiuMonte(static_cast<int>(i))); return h;
}
double Partida::subiuMonte(int i) const { const double T = D.predios[i].dura(); return predios[i].tCai < 0 ? 0 : altura2(0.62, 1.05, predios[i].tCai / T); }
double Partida::atravessa(const V& de, V& dir) const
{
	const double passo = 0.5, max = 78; V melhor; double curto = max;
	for (int k = 0; k < 11; k++) // a rua do outro lado pode não estar bem na frente: procura a saída mais perto, dando preferência a seguir reto
	{
		const double g = (k % 2 ? 1 : -1) * ((k + 1) / 2) * 0.15, c = std::cos(g), s = std::sin(g); const V d(dir.x * c - dir.z * s, 0, dir.x * s + dir.z * c); if (k && curto < max * 0.6) break;
		bool entrou = false; for (double q = 0; q < curto; q += passo) { const double x = de.x + d.x * q, z = de.z + d.z * q; if (hipo(x, z) > R.raioArena - 1) break; const double f = muroNo(V(x, de.y, z)); entrou |= f < 0; if (!entrou && q > 6) break; /* só acompanha a fachada */ if (entrou && f > 0.8) { curto = q; melhor = d; break; } }
	}
	if (curto >= max) return 0; dir = melhor; return curto;
}
}
