// Os prédios da Praça Sete apanham, perdem a base, desabam e viram um monte de entulho em que se pisa. Quem desenha é DKArena e DKDestrocos
#include "Cena.h"
#include "Rocha.h"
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
double Predio::monte(double px, double pz) const
{
	if (hipo(px - x, pz - z) > raio + BEIRA) return 0; const double d = BEIRA - fora(px, pz); if (d <= 0) return 0; // d: metros para dentro da beirada do entulho
	const double h = std::fmin(6.0, 1.8 + alto * 0.05), onda = std::sin(px * 0.41 + 1.3) * std::sin(pz * 0.37 + 0.4) * 0.5 + std::sin(px * 0.93 + pz * 0.71) * 0.3 + std::sin(px * 1.7 - pz * 1.3 + 2) * 0.12;
	return h * altura2(0, h * 1.9, d) * (0.78 + 0.34 * onda);
}

void Partida::restaurarPredios() { predios.assign(praca ? D.predios.size() : 0, PredioVivo()); if (praca) { muro = D.muro; muroVersao = novaVersao(); } }
int Partida::predioEm(const V& p, double folga) const
{
	int qual = -1; for (size_t i = 0; i < predios.size(); i++)
	{
		const Predio& q = D.predios[i]; if (predios[i].caiu || hipo(p.x - q.x, p.z - q.z) > q.raio + folga) continue; if (const double d = q.fora(p.x, p.z); d < folga) { folga = d; qual = static_cast<int>(i); }
	}
	return qual;
}
bool Partida::acimaDosPredios(const V& p) const { const int i = predioEm(p, 2.5); return i >= 0 && p.y > D.predios[i].alto + 0.5; }
void Partida::baterPredio(const V& onde, const V& paraFora, double raio, double calor)
{
	if (!praca) return; const int i = predioEm(onde, 3); if (i >= 0 && onde.y > D.predios[i].alto + 0.5) return; // passou por cima do telhado
	saida.efeito(Fx::Fachada, onde, onde + paraFora, {}, raio, calor); if (i < 0 || fase != Fase::luta || cena) return;
	PredioVivo& e = predios[i]; if (e.tCai >= 0) return; const double base = onde.y < 12 ? 1 : onde.y < 25 ? 0.5 : 0.25; // quem segura o prédio é a base
	const double peso = raio * raio * base; e.dano += peso; e.lado += paraFora * peso; if (e.dano >= D.predios[i].aguenta()) derrubarPredio(i);
}
void Partida::soprarVidros(const V& onde, double raio)
{
	if (!praca) return; int saiu = 0; V antes[3]; // as fachadas em volta, cada uma no ponto que recebe o sopro
	for (int k = 0; k < 12 && saiu < 3; k++)
	{
		const double g = k * 0.5235988; const V d(std::cos(g), 0, std::sin(g)); const double s = muro.ate(onde, d, raio, 0); if (s >= raio) continue; V m = onde + d * s; bool perto = false; for (int j = 0; j < saiu; j++) perto |= (antes[j] - m).tam() < raio * 0.8; if (perto) continue;
		if (const int i = predioEm(m, 3); i < 0 || m.y > D.predios[i].alto) continue; antes[saiu++] = m; saida.efeito(Fx::Vidros, m, m + muro.sai(m.x, m.z), {}, std::fmax(2.5, raio * 0.85 - s * 0.45), 0);
	}
	if (saiu) saida.tocar("gelo");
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
		const double g = gira + i * 0.4487990; const V d(std::cos(g), 0, std::sin(g)); const double s = muro.ate(c, d, ate, 0); if (s < de || s >= ate) continue;
		V m = c + d * s; m.y = std::fmax(c.y, 0.0) + 1.2 + ale() * (2 + 7 * k); baterPredio(m, muro.sai(m.x, m.z), 1.1 + 1.5 * k, 0.7);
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
	PredioVivo& e = predios[i]; const Predio& q = D.predios[i]; if (e.tCai >= 0) return; e.tCai = 0; e.dano = q.aguenta(); e.lado.y = 0; if (e.lado.tam2() < 1e-6) e.lado = V(-q.x, 0, -q.z); e.lado.normaliza(); // tomba para onde a base foi comida
	saida.efeito(Fx::Desaba, V(q.x, 0, q.z), V(q.x, 0, q.z) + e.lado, {}, i, q.alto); if (!cena) { saida.tocar("estrondo"); saida.tocar("tremor"); } /* na cena, quem escolhe os sons é o roteiro */ tremor = std::fmax(tremor, 0.8);
}
void Partida::passoPredios(double dt)
{
	for (size_t i = 0; i < predios.size(); i++)
	{
		PredioVivo& e = predios[i]; if (e.tCai < 0) continue; const Predio& q = D.predios[i]; const double T = q.dura(); if (e.tCai >= T + 0.5) continue;
		const double era = e.tCai; e.tCai += dt; const double k = e.tCai / T, k0 = era / T; const double longe = std::fmax(0.0, std::fmin(q.fora(a.pos.x, a.pos.z), q.fora(b.pos.x, b.pos.z)));
		if (k < 1) tremor = std::fmax(tremor, (0.25 + 0.5 * k) / (1 + longe * 0.03));
		if (std::floor(era / 0.42) != std::floor(e.tCai / 0.42) && k < 1.05 && !cena) saida.tocar(std::fmod(std::floor(e.tCai / 0.42), 2) > 0 ? "explosao" : "pouso_forte");
		if (k0 < 0.6 && k >= 0.6) // o entulho chega à calçada: quem está colado apanha uma vez e é jogado para a rua
		{
			for (Lutador* o : l)
			{
				if (fase != Fase::luta || cena || o->vara.ativo || t - o->tVarou < 0.8 || o->pos.y > std::fmin(16.0, q.alto) || q.fora(o->pos.x, o->pos.z) > 4.5) continue;
				Pancada h; h.dano = 60; h.dir = muro.sai(o->pos.x, o->pos.z); h.tipo = Tipo::forte; h.lanca = 20; h.de = o->alvo; h.conta = false; if (o->receber(h) == Deu::acertou) o->tEsmagado = t;
			}
			for (Carro& c : carros) if (c.descanso <= 0 && q.fora(c.pos.x, c.pos.z) < 5) { const V n = muro.sai(c.pos.x, c.pos.z); jogarCarro(c, n * 12 + V(0, 5, 0), c.pos - n * c.meia().z, nullptr, 1.1); }
		}
		if (k0 < 0.8 && k >= 0.8) { e.caiu = true; if (!cena || !cena->final) abrirMuro(static_cast<int>(i)); /* no final cai a cidade inteira e não há mais luta: refazer as paredes a cada prédio só travaria a imagem */ if (!cena) saida.tocar("estrondo"); tremor = std::fmax(tremor, 1 / (1 + longe * 0.03)); }
	}
}
/** o prédio i virou entulho: onde ele estava se passa. Só as células que dependiam dele são refeitas */
void Partida::abrirMuro(int i)
{
	const Predio& q = D.predios[i]; const std::vector<float> era = muro.d; const int n = muro.n; if (!n) return; constexpr double PATIO = 6; // o pátio de trás, que não é prédio nem rua, também abre
	const double longe = q.raio + 60; const int x0 = std::max(0, static_cast<int>((q.x - longe - muro.x0) / muro.passo)), x1 = std::min(n - 1, static_cast<int>((q.x + longe - muro.x0) / muro.passo)), z0 = std::max(0, static_cast<int>((q.z - longe - muro.z0) / muro.passo)), z1 = std::min(n - 1, static_cast<int>((q.z + longe - muro.z0) / muro.passo));
	auto emPe = [&](double x, double z) { double m = 1e9; for (size_t k = 0; k < predios.size(); k++) { const Predio& o = D.predios[k]; if (!predios[k].caiu && hipo(x - o.x, z - o.z) - o.raio < m) m = std::fmin(m, o.fora(x, z)); } return m; }; // distância ao prédio em pé mais perto
	std::vector<uint8_t> abre(era.size(), 0); std::vector<float> perto(era.size(), 1e9f);
	for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++)
	{
		const size_t c = static_cast<size_t>(z) * n + x; const double X = muro.x0 + x * muro.passo, Z = muro.z0 + z * muro.passo, f = q.fora(X, Z); perto[c] = static_cast<float>(f); if (era[c] < 0 && f < PATIO && emPe(X, Z) > 0) abre[c] = 1;
	}
	for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++)
	{
		const size_t c = static_cast<size_t>(z) * n + x; const double X = muro.x0 + x * muro.passo, Z = muro.z0 + z * muro.passo, f = perto[c];
		if (era[c] >= 0 ? f > era[c] + 0.4 : !abre[c]) { if (era[c] < 0) muro.d[c] = static_cast<float>(-std::fmax(0.3, std::fmin(-static_cast<double>(era[c]), std::fmax(0.3, f - PATIO)))); continue; } // perto de outro: não muda
		double m = std::fmin(12.0, std::fmin(emPe(X, Z), 165 - hipo(X, Z))); // além daí há prédio que não desaba
		const int R = 8; for (int b = std::max(0, z - R); b <= std::min(n - 1, z + R); b++) for (int a_ = std::max(0, x - R); a_ <= std::min(n - 1, x + R); a_++) { const size_t e = static_cast<size_t>(b) * n + a_; if (era[e] < 0 && !abre[e]) m = std::fmin(m, hipo(a_ - x, b - z) * muro.passo - 0.7); }
		muro.d[c] = static_cast<float>(std::fmax(0.05, m));
	}
	muroVersao = novaVersao();
}
double Partida::monteEm(double x, double z) const
{
	double h = 0; for (size_t i = 0; i < predios.size(); i++) if (predios[i].caiu) h = std::fmax(h, D.predios[i].monte(x, z) * subiuMonte(static_cast<int>(i))); return h;
}
double Partida::subiuMonte(int i) const { const double T = D.predios[i].dura(); return predios[i].tCai < 0 ? 0 : altura2(0.62, 1.05, predios[i].tCai / T); }
double Partida::atravessa(const V& de, V& dir) const
{
	const double passo = 0.5, max = 78; V melhor; double curto = max;
	for (int k = 0; k < 11; k++) // a rua do outro lado pode não estar bem na frente: procura a saída mais perto, dando preferência a seguir reto
	{
		const double g = (k % 2 ? 1 : -1) * ((k + 1) / 2) * 0.15, c = std::cos(g), s = std::sin(g); const V d(dir.x * c - dir.z * s, 0, dir.x * s + dir.z * c); if (k && curto < max * 0.6) break;
		bool entrou = false; for (double q = 0; q < curto; q += passo) { const double x = de.x + d.x * q, z = de.z + d.z * q; if (hipo(x, z) > R.raioArena - 1) break; const double f = muro.em(x, z); entrou |= f < 0; if (!entrou && q > 6) break; /* só acompanha a fachada */ if (entrou && f > 0.8) { curto = q; melhor = d; break; } }
	}
	if (curto >= max) return 0; dir = melhor; return curto;
}
}
