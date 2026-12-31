// Os oito prédios em volta da Praça Sete por dentro: cada caco de fachada, placa de laje, pilar, divisória e móvel é uma peça que apanha, se solta e deixa de segurar o que está em cima (Ferramentas/arena/predios.mjs faz o arquivo).
// Aqui fica o que vale para a luta: onde se passa, em que se pisa e o que cai. As peças soltas vão para DKEstruturas, que as entrega à física do Unreal
#include "Cena.h"
#include "Acaso.h"
#include <algorithm>
#include <cstring>

namespace dk
{
namespace
{
struct Leitor // o arquivo, número a número; bom vira falso se ele acabar antes da hora
{
	const uint8_t* p; const uint8_t* fim; bool bom = true;
	template <class T> T le() { T v{}; if (fim - p < static_cast<std::ptrdiff_t>(sizeof(T))) { bom = false; return v; } std::memcpy(&v, p, sizeof(T)); p += sizeof(T); return v; }
	int conta(int max) { const int n = le<int32_t>(); if (n < 0 || n > max) bom = false; return bom ? n : 0; }
};
/** a semente mais perto de cada ponto, procurando só nas caixas vizinhas */
struct Caixas
{
	double L; std::map<std::pair<int, int>, std::vector<int>> m; const std::vector<std::pair<double, double>>& s;
	Caixas(const std::vector<std::pair<double, double>>& s_, double L_, double volta = 0) : L(L_), s(s_) { for (int i = 0; i < static_cast<int>(s.size()); i++) for (const double k : { -volta, 0.0, volta }) { if (k && !volta) continue; const double x = s[i].first + k; if (volta && (x < -2 * L || x > volta + 2 * L)) continue; auto& c = m[{ cel(x), cel(s[i].second) }]; if (std::find(c.begin(), c.end(), i) == c.end()) c.push_back(i); if (!volta) break; } }
	int cel(double x) const { return static_cast<int>(std::floor(x / L)); }
	int perto(double x, double y, double volta) const { double melhor = 1e18; int q = -1; for (int r = 1; r < 4 && q < 0; r++) for (int a = -r; a <= r; a++) for (int b = -r; b <= r; b++) { const auto c = m.find({ cel(x) + a, cel(y) + b }); if (c == m.end()) continue; for (const int i : c->second) { double d = std::fabs(s[i].first - x); if (volta) d = std::fmin(d, volta - d); const double e = d * d + (s[i].second - y) * (s[i].second - y); if (e < melhor) { melhor = e; q = i; } } } return q; }
};
double acaso(int k) { const double x = std::sin(k * 12.9898 + 4.1) * 43758.5453; return x - std::floor(x); } // sorteio que não mexe na ordem dos sorteios da luta
}

bool Dados::lerEstruturas(const uint8_t* bytes, size_t quantos)
{
	estruturas.clear(); qualEstrutura.assign(predios.size(), -1); Leitor f{ bytes, bytes + quantos }; if (quantos < 8 || std::memcmp(bytes, "DKP1", 4)) return false; f.p += 4; const int total = f.conta(64);
	for (int z = 0; z < total && f.bom; z++)
	{
		Estrutura e; e.predio = f.le<int32_t>(); if (e.predio < 0 || e.predio >= static_cast<int>(predios.size())) return false; const Predio& P = predios[e.predio]; e.volta = f.le<float>(); e.fundo = f.le<float>(); f.le<float>();
		for (int i = 0, n = f.conta(200); i < n; i++) e.niveis.push_back(f.le<float>()); std::vector<std::pair<double, double>> cacos, plano[2]; std::vector<uint16_t> donos;
		for (int i = 0, n = f.conta(60000); i < n; i++) { const double s = f.le<float>(); cacos.push_back({ s, f.le<float>() }); } for (size_t i = 0; i < cacos.size(); i++) donos.push_back(f.le<uint16_t>());
		for (auto& q : plano) for (int i = 0, n = f.conta(60000); i < n; i++) { const double x = f.le<float>(); q.push_back({ x, f.le<float>() }); }
		for (size_t i = 0; i < e.niveis.size() && f.bom; i++) { Estrutura::Andar a; a.plano = f.le<int32_t>() ? 1 : 0; for (size_t k = 0; k < plano[a.plano].size(); k++) a.peca.push_back(f.le<uint16_t>()); e.andares.push_back(std::move(a)); }
		uint32_t soma = 0; e.porNivel.resize(e.niveis.size() + 1);
		for (int i = 0, n = f.conta(65000); i < n && f.bom; i++)
		{
			Estrutura::Peca q; q.tipo = f.le<uint8_t>(); q.nivel = f.le<uint8_t>(); q.preso = f.le<uint8_t>(); q.vazia = f.le<uint8_t>() != 0; q.bloco = f.le<uint16_t>(); q.quantas = f.le<uint16_t>(); q.de = soma; soma += q.quantas; for (float* x : { &q.x, &q.y, &q.z, &q.mx, &q.my, &q.mz }) *x = f.le<int16_t>() * 0.01f; q.giro = f.le<float>(); q.co = std::cos(q.giro); q.se = std::sin(q.giro);
			if (!q.vazia && (q.tipo == Estrutura::pilar || q.tipo == Estrutura::parede || q.tipo == Estrutura::movel) && q.nivel < e.porNivel.size()) e.porNivel[q.nivel].push_back(static_cast<uint16_t>(i)); e.pecas.push_back(q);
		}
		for (int i = 0, n = f.conta(2000000); i < n && f.bom; i++) { Estrutura::Fio q; q.para = f.le<uint16_t>(); q.custo = f.le<uint16_t>() * 0.01f; if (q.para >= e.pecas.size()) return false; e.fios.push_back(q); }
		if (!f.bom || soma != e.fios.size() || e.niveis.empty() || e.volta < 1) return false;
		double a2 = 0; for (size_t i = 0; i < P.p.size(); i++) { const V &a = P.p[i], &b = P.p[(i + 1) % P.p.size()]; e.contorno.push_back(V(a.x - P.x, 0, a.z - P.z)); a2 += (a.x - P.x) * (b.z - P.z) - (b.x - P.x) * (a.z - P.z); } e.sinal = a2 < 0 ? -1 : 1;
		double s = 0; for (size_t i = 0; i < e.contorno.size(); i++) { e.soma.push_back(s); s += (e.contorno[(i + 1) % e.contorno.size()] - e.contorno[i]).tam(); } for (double& x : e.soma) x *= e.volta / s; e.soma.push_back(e.volta);
		/* que peça está em cada palmo da fachada e de cada desenho de laje, já pronto: na luta é só olhar */
		{ e.fs = static_cast<int>(std::ceil(e.volta / Estrutura::PALMO)); e.fh = static_cast<int>(std::ceil(std::fmin(e.niveis.back() + 2.4, 50.0) / Estrutura::PALMO)); const Caixas c(cacos, 4, e.volta); e.mapa.assign(static_cast<size_t>(e.fs) * e.fh, Estrutura::NADA); for (int i = 0; i < e.fs; i++) for (int j = 0; j < e.fh; j++) if (const int k = c.perto((i + 0.5) * Estrutura::PALMO, (j + 0.5) * Estrutura::PALMO, e.volta); k >= 0) e.mapa[static_cast<size_t>(i) * e.fh + j] = donos[k]; }
		for (int w = 0; w < 2; w++)
		{
			Estrutura::Chao& c = e.chao[w]; double x1 = -1e9, z1 = -1e9; c.x0 = c.z0 = 1e9; for (const V& p : e.contorno) { c.x0 = std::fmin(c.x0, p.x); c.z0 = std::fmin(c.z0, p.z); x1 = std::fmax(x1, p.x); z1 = std::fmax(z1, p.z); } c.nx = static_cast<int>((x1 - c.x0) / Estrutura::PALMO) + 1; c.nz = static_cast<int>((z1 - c.z0) / Estrutura::PALMO) + 1; if (plano[w].empty()) { c.nx = c.nz = 0; continue; }
			const Caixas m(plano[w], w ? 5.4 : 2.7); c.semente.assign(static_cast<size_t>(c.nx) * c.nz, Estrutura::NADA); for (int i = 0; i < c.nx; i++) for (int j = 0; j < c.nz; j++) if (const int k = m.perto(c.x0 + (i + 0.5) * Estrutura::PALMO, c.z0 + (j + 0.5) * Estrutura::PALMO, 0); k >= 0) c.semente[static_cast<size_t>(i) * c.nz + j] = static_cast<uint16_t>(k);
		}
		for (Estrutura::Peca& q : e.pecas) if (q.tipo == Estrutura::fachada && !q.vazia) { const Estrutura::Perto k = e.perto(q.x, q.z); const V o = V(q.x + P.x, 0, q.z + P.z) + k.n * (1.4 - k.f); q.cega = muro.em(o.x, o.z) < -0.5; } // encostada no vizinho: por ali não se sai
		qualEstrutura[e.predio] = static_cast<int>(estruturas.size()); estruturas.push_back(std::move(e));
	}
	return f.bom && !estruturas.empty();
}
Estrutura::Perto Estrutura::perto(double x, double z) const
{
	Perto r; double m = 1e18; bool dentro = false; const size_t n = contorno.size(); size_t lado = 0; V o;
	for (size_t i = 0; i < n; i++)
	{
		const V &a = contorno[i], &b = contorno[(i + 1) % n]; const double ux = b.x - a.x, uz = b.z - a.z, t = std::fmin(1.0, std::fmax(0.0, ((x - a.x) * ux + (z - a.z) * uz) / std::fmax(1e-9, ux * ux + uz * uz))), dx = x - a.x - ux * t, dz = z - a.z - uz * t;
		if (const double d = dx * dx + dz * dz; d < m) { m = d; lado = i; r.s = soma[i] + (soma[i + 1] - soma[i]) * t; o = V(dx, 0, dz); }
		if ((a.z > z) != (b.z > z) && x < ux * (z - a.z) / (b.z - a.z) + a.x) dentro = !dentro;
	}
	r.f = dentro ? -std::sqrt(m) : std::sqrt(m); const V u = contorno[(lado + 1) % n] - contorno[lado]; r.n = V(u.z * sinal, 0, -u.x * sinal); r.n.normaliza(); if (r.f > 0.05 && o.ponto(r.n) < r.f * 0.7) r.n = o * (1 / r.f); return r; // fora, na quina, a parede olha para quem está ali
}
uint16_t Estrutura::naFachada(double s, double y) const { if (y < 0) y = 0; const int j = static_cast<int>(y / PALMO); if (j >= fh || !fs) return NADA; s = std::fmod(std::fmod(s, volta) + volta, volta); return mapa[static_cast<size_t>(std::min(fs - 1, static_cast<int>(s / PALMO))) * fh + j]; }
uint16_t Estrutura::naLaje(size_t andar, double x, double z) const { if (andar >= andares.size()) return NADA; const Andar& a = andares[andar]; const Chao& c = chao[a.plano]; const int i = static_cast<int>(std::floor((x - c.x0) / PALMO)), j = static_cast<int>(std::floor((z - c.z0) / PALMO)); if (i < 0 || j < 0 || i >= c.nx || j >= c.nz) return NADA; const uint16_t k = c.semente[static_cast<size_t>(i) * c.nz + j]; return k == NADA ? NADA : a.peca[k]; }
size_t Estrutura::nivelDe(double y) const { size_t n = 0; while (n < niveis.size() && y >= niveis[n] - 0.3) n++; return n; }

const Estrutura* Partida::estrutura(int i) const { return i >= 0 && i < static_cast<int>(D.qualEstrutura.size()) && D.qualEstrutura[i] >= 0 ? &D.estruturas[D.qualEstrutura[i]] : nullptr; }
int Partida::predioAberto(const V& p, double folga) const
{
	for (const Estrutura& q : D.estruturas) { if (q.predio >= static_cast<int>(predios.size())) break; const PredioVivo& e = predios[q.predio]; if (e.foi.empty() || e.caiu) continue; const Predio& P = D.predios[q.predio]; if (hipo(p.x - P.x, p.z - P.z) > P.raio + std::fmax(0.0, folga)) continue; if (q.perto(p.x - P.x, p.z - P.z).f < folga) return q.predio; }
	return -1;
}
bool Partida::emPe(int i, uint16_t k) const { const Estrutura* q = estrutura(i); return q && k != Estrutura::NADA && !q->pecas[k].vazia && (q->pecas[k].cega || predios[i].foi.empty() || !predios[i].foi[k]); }
int Partida::pecaEm(int i, const V& p, double folga, int detalhe) const
{
	const Estrutura* e = estrutura(i); if (!e || p.y > D.predios[i].alto + 6) return -1; const Estrutura& q = *e; const double x = p.x - D.predios[i].x, z = p.z - D.predios[i].z; const Estrutura::Perto k = q.perto(x, z); if (k.f > folga) return -1;
	if (k.f > -q.fundo - folga) { const uint16_t c = q.naFachada(k.s, p.y); return emPe(i, c) ? c : -1; }
	const size_t n = q.nivelDe(p.y); for (size_t a = n ? n - 1 : 0; a <= n && a < q.niveis.size(); a++) if (p.y < q.niveis[a] + std::fmin(folga, 0.12) && p.y > q.niveis[a] - Estrutura::LAJE - std::fmin(folga, 0.12)) if (const uint16_t c = q.naLaje(a, x, z); emPe(i, c)) return c;
	if (!detalhe) return -1; const double beira = std::fmin(folga, 0.25);
	for (const uint16_t c : q.porNivel[n]) { const Estrutura::Peca& w = q.pecas[c]; if ((w.tipo == Estrutura::movel && detalhe < 2) || std::fabs(p.y - w.y) > w.my + 0.05) continue; const double dx = x - w.x, dz = z - w.z; if (std::fabs(dx * w.co + dz * w.se) < w.mx + beira && std::fabs(-dx * w.se + dz * w.co) < w.mz + beira && emPe(i, c)) return c; }
	return -1;
}
double Partida::parede(const V& de, const V& dir, double max, double folga, int detalhe) const
{
	const double h = std::fmax(1e-6, hipo(dir.x, dir.z)); double antes = 0;
	for (double s = 0; s < max;)
	{
		const V p = de + dir * s; if (const int i = predioAberto(p, folga + 0.5); i >= 0) { if (pecaEm(i, p, std::fmin(folga, 0.1 + s * 0.5), detalhe) >= 0 || (muroNo(p, 0) < -0.5 && D.predios[i].fora(p.x, p.z) > 0.1)) return s; s += 0.2; continue; }
		const double f = muroNo(p, 0) - folga; if (f <= 0) { if (s > antes && temEntorno()) { double fora = antes, la = s; for (int k = 0; k < 6; k++) { const double m = (fora + la) * 0.5; (muroNo(de + dir * m, 0) > folga ? fora : la) = m; } return la; } return s; } // vindo de cima, o passo pode ter afundado no telhado: volta até a casca
		double anda = std::fmax(0.2, f / h * 0.8); if (dir.y < 0 && temEntorno()) anda = std::fmin(anda, std::fmax(0.2, 2.5 / -dir.y)); antes = s; s += anda;
	}
	return max;
}
bool Partida::tiroNaParede(const V& p) const { if (const int i = predioAberto(p, 0.3); i >= 0) return pecaEm(i, p, 0.1, 2) >= 0; return muroNo(p, 0) < 0.1 && !acimaDosPredios(p); }
V Partida::costasDaParede(const V& p, const V& dir) const
{
	const int i = predioAberto(p, 1); if (i < 0) return muroSai(p, 0); const Estrutura::Perto k = estrutura(i)->perto(p.x - D.predios[i].x, p.z - D.predios[i].z); if (k.f > -estrutura(i)->fundo - 0.4) return k.n * (dir.ponto(k.n) > 0 ? -1.0 : 1.0);
	V d(-dir.x, 0, -dir.z); if (d.tam2() < 1e-4) d = V(1, 0, 0); return d.normaliza();
}
void Partida::tirarPeca(int i, int k, const V& vel, bool caiu)
{
	PredioVivo& e = predios[i]; const Estrutura& q = *estrutura(i); if (e.foi.empty()) { e.foi.assign(q.pecas.size(), 0); e.dor.assign(q.pecas.size(), 0.f); } if (e.foi[k] || q.pecas[k].vazia) return;
	e.foi[k] = 1; e.sujo = true; if (soltas.size() < 8000) soltas.push_back({ i, static_cast<uint16_t>(k), vel, caiu });
}
int Partida::romper(int i, const V& onde, double raio, const V& empurra)
{
	const Estrutura* e_ = estrutura(i); if (!e_ || predios[i].tCai >= 0) return 0; const Estrutura& q = *e_; PredioVivo& e = predios[i]; if (e.dor.empty()) e.dor.assign(q.pecas.size(), 0.f);
	/* o rombo é uma mancha de ruído em volta do golpe, outra a cada vez: aqui vai longe, ali quase nada, e mais comprido para um lado. O meio sai sempre, para quem bate abrir passagem */
	const V sal = sorteiaLugar(); const double gira = sorteio(0, 3.1416), gc = std::cos(gira), gs = std::sin(gira), oval = sorteio(0.8, 1.25), empe = sorteio(0.82, 1.22); const int vez = static_cast<int>(sal.x * 100);
	static constexpr double DURO[] = { 0.9, 1.5, 2.4, 0.5, 0.25, 0.9 }, LONGE = 1.45; const double R0 = raio * 1.15 + 0.35, R = R0 * LONGE, F = raio * 1.1, x = onde.x - D.predios[i].x, y = onde.y, z = onde.z - D.predios[i].z; int saiu = 0;
	for (size_t k = 0; k < q.pecas.size(); k++)
	{
		const Estrutura::Peca& w = q.pecas[k]; const double dy = std::fabs(y - w.y) - w.my * 0.8; if (dy > R || w.vazia || (!e.foi.empty() && e.foi[k])) continue; const double dx = x - w.x, dz = z - w.z; if (std::fabs(dx) > R + w.mx + w.mz || std::fabs(dz) > R + w.mx + w.mz) continue;
		const double a = std::fmax(0.0, std::fabs(dx * w.co + dz * w.se) - w.mx * 0.8), b = std::fmax(0.0, std::fabs(-dx * w.se + dz * w.co) - w.mz * 0.8), c = std::fmax(0.0, dy), reto = std::sqrt(a * a + b * b + c * c); if (reto >= R) continue;
		const double solta = std::fmin(1.0, std::fmax(0.0, (reto / R0 - 0.3) / 0.4)), h = hipo(dx, dz), o = h > 1e-3 ? (dx * gc + dz * gs) / h : 0, sobe = std::fabs(w.y - y) / (h + std::fabs(w.y - y) + 1e-3), estica = (oval + (1 / oval - oval) * o * o) * (1 + (empe - 1) * sobe) * (1 + 0.42 * ruido(V(w.x, w.y, w.z) * 0.55 + sal) + 0.2 * ruido(V(w.x, w.y, w.z) * 1.6 + sal));
		const double d = reto / (1 + (std::fmin(LONGE, std::fmax(0.45, estica)) - 1) * solta); if (d >= R0) continue;
		if ((e.dor[k] += static_cast<float>(F * std::fmin(1.0, 2 * (1 - d / R0)))) < DURO[w.tipo] * (1 + (0.6 * acaso(static_cast<int>(k) + static_cast<int>(e.sorte * 100)) - 0.25) * solta)) continue; V fora(w.x - x, w.y - y, w.z - z); fora.normaliza(); const double g = 0.55 + 0.6 * acaso(static_cast<int>(k) + vez); // no meio do golpe vai com ele; na beirada, espirra
		tirarPeca(i, static_cast<int>(k), (empurra * (1 - 0.55 * d / R0) + fora * (1.2 + empurra.tam() * 0.22)) * g + V(0, 0.8 * g, 0), false); saiu++;
	}
	return saiu;
}
/** refaz a conta do apoio: da rua para cima, cada peça segura a vizinha até um tanto de metros em balanço; o que ficou sem caminho até o chão cai. O tanto muda de um canto do prédio para outro, e de uma luta para outra: o mesmo golpe no mesmo lugar não derruba sempre o mesmo pedaço */
void Partida::firmar(int i)
{
	const Estrutura& q = *estrutura(i); PredioVivo& e = predios[i]; e.sujo = false; if (e.foi.empty()) return; const size_t n = q.pecas.size(); static thread_local std::vector<float> custo; static thread_local std::vector<uint32_t> fila; double tinha = 0, tem = 0;
	auto espalha = [&](bool inteiro) // quantos metros em balanço cada peça está; inteiro: a conta do prédio de fábrica
	{
		custo.assign(n, 99.f); fila.clear(); for (size_t k = 0; k < n; k++) if (q.pecas[k].preso && !q.pecas[k].vazia && (inteiro || !e.foi[k])) { custo[k] = 0; fila.push_back(static_cast<uint32_t>(k)); }
		for (size_t j = 0; j < fila.size() && j < 400000; j++) { const uint32_t eu = fila[j]; const Estrutura::Peca& w = q.pecas[eu]; const float c = custo[eu]; if (!inteiro && c >= e.limite[eu]) continue; /* esta vai cair: não segura ninguém */ for (uint32_t a = w.de; a < w.de + w.quantas; a++) { const Estrutura::Fio& f = q.fios[a]; if ((inteiro || !e.foi[f.para]) && c + f.custo < custo[f.para] - 1e-4f) { custo[f.para] = c + f.custo; fila.push_back(f.para); } } }
	};
	if (e.limite.empty()) // nunca menos do que ela já aguentava com o prédio inteiro: nada cai longe do golpe
	{
		espalha(true); e.limite.resize(n); for (size_t k = 0; k < n; k++) { const Estrutura::Peca& w = q.pecas[k]; const V p(w.x, w.y, w.z); const double L = Estrutura::LIMITE * (1 + 0.36 * ruido(p * 0.16 + V(e.sorte, 0, 3)) + 0.16 * ruido(p * 0.6 + V(0, e.sorte, 8))); e.limite[k] = static_cast<float>(std::fmax(L, std::fmin(custo[k] + 0.5, Estrutura::LIMITE))); }
	}
	for (size_t k = 0; k < n; k++) { const Estrutura::Peca& w = q.pecas[k]; if (!w.preso || w.vazia) continue; if (w.preso == 1 && w.nivel == 0 && w.tipo != Estrutura::parede && w.tipo != Estrutura::movel) { const double peso = w.tipo == Estrutura::pilar ? 1 : 0.35; tinha += peso; if (!e.foi[k]) tem += peso; } }
	espalha(false);
	std::vector<int> cai; double y = 0; for (size_t k = 0; k < n; k++) if (!e.foi[k] && !q.pecas[k].vazia && custo[k] >= e.limite[k]) { cai.push_back(static_cast<int>(k)); y += q.pecas[k].y; }
	if ((tem < tinha * 0.55 || cai.size() > n * 0.28) && fase == Fase::luta && !cena) { derrubarPredio(i); return; }
	const int sal = static_cast<int>(sorteio(0, 90000)); for (const int k : cai) tirarPeca(i, k, V((acaso(k + sal) - 0.5) * 0.8, -0.4 - acaso(k + sal + 7), (acaso(k + sal + 3) - 0.5) * 0.8), true); e.sujo = false; if (cai.size() < 6) return;
	const double g = std::fmin(1.0, static_cast<double>(cai.size()) / 90); saida.quebra(g > 0.35 ? "laje" : "bloco", 0.45 + 0.55 * g, V(D.predios[i].x, y / static_cast<double>(cai.size()), D.predios[i].z)); tremor = std::fmax(tremor, 0.25 + 0.5 * g); e.dano += 3 + 14 * g; e.tConfere = t + 0.35; // o andar que despenca também castiga o resto
}
double Partida::pisoDoPredio(const V& p) const
{
	const int i = predioAberto(p, -0.1); if (i < 0 || predios[i].tCai > 0.5) return -99; const Estrutura& q = *estrutura(i); const double x = p.x - D.predios[i].x, z = p.z - D.predios[i].z;
	for (size_t a = q.niveis.size(); a-- > 0;) if (q.niveis[a] <= p.y + 0.7) if (emPe(i, q.naLaje(a, x, z))) return q.niveis[a]; return -99;
}
/** o soco que não achou ninguém pega na parede, no pilar ou no móvel da frente */
bool Partida::socarParede(Lutador& q, bool forte)
{
	if (!praca || cena || fase != Fase::luta) return false; const V m = q.meio() + q.d3 * 0.95; const int i = predioAberto(m, 0.6); if (i >= 0 ? pecaEm(i, m, 0.4, 2) < 0 : muroNo(m, 0) > 0.35 || acimaDosPredios(m)) return false;
	const V n = costasDaParede(m, q.d3); baterPredio(m, n, forte ? 1.5 : 0.85, 0); saida.tocar("punho_forte"); tremor = std::fmax(tremor, forte ? 0.4 : 0.2); congelar(forte ? 0.05 : 0.025); return true;
}

/** dentro, ou na porta, de um prédio aberto: quem segura é cada peça que ainda está em pé. Falso: não é o caso, e vale a parede de sempre */
bool Lutador::limitesNoPredio()
{
	V& p = pos; const int i = jogo.praca && !jogo.cena ? jogo.predioAberto(p, 0.75) : -1; if (i < 0) { tBarrado = 0; return false; }
	const Estrutura& q = *jogo.estrutura(i); const Predio& P = jogo.D.predios[i]; constexpr double ALTO = 1.75, CORPO = 0.36; const bool veio = !pulou(), jogado = estado == Est::arremessado, forca = jogado || (dashing && passo <= 0); double barrou = 0; V parou;
	if (const double h = hipo(p.x, p.z); h > jogo.R.raioArena) { p.x *= jogo.R.raioArena / h; p.z *= jogo.R.raioArena / h; }
	/* piso e teto */
	if (jogo.predios[i].tCai < 0) for (size_t a = 0; a < q.niveis.size(); a++)
	{
		const double cima = q.niveis[a], baixo = cima - Estrutura::LAJE, era = veio ? posAntes.y : p.y; const bool desceu = vel.y < 0 && era >= cima - 0.05 && p.y < cima - 0.02, bate = p.y + ALTO > baixo && p.y < cima - 0.02; if (!desceu && !bate) continue; if (!jogo.emPe(i, q.naLaje(a, p.x - P.x, p.z - P.z))) continue;
		if (forca && std::fabs(vel.y) > 14) { jogo.baterPredio(V(p.x, cima - 0.14, p.z), V(), 1.6, 0); vel *= 0.8; jogo.saida.quebra("laje", 0.6, p); tremor(0.5); jogo.congelar(0.04); continue; } // vara a laje
		if (desceu || cima - p.y <= 0.7) { p.y = cima; piso = std::fmax(piso, cima); if (vel.y < 0 && !jogado) vel.y = 0; } else { p.y -= std::fmin(0.3, p.y + ALTO - baixo); p.y = std::fmax(p.y, piso); vel.y = std::fmin(0.0, vel.y); }
	}
	/* a fachada: segura dos dois lados, menos onde há buraco */
	const Estrutura::Perto k = q.perto(p.x - P.x, p.z - P.z);
	if (k.f > -q.fundo - CORPO - 0.05)
	{
		bool tem = false; for (const double y : { 0.6, 1.1, 1.6 }) tem |= jogo.emPe(i, q.naFachada(k.s, p.y + y));
		if (tem && p.y < P.alto + 1) { const double era = veio ? q.perto(posAntes.x - P.x, posAntes.z - P.z).f : k.f; const bool deFora = era > -q.fundo * 0.5; const V n = k.n * (deFora ? 1.0 : -1.0); p.soma(n, deFora ? std::fmax(0.0, 0.56 - k.f) : std::fmax(0.0, k.f + q.fundo + CORPO + 0.06)); barrou = std::fmax(barrou, -vel.ponto(n)); parou = n; baterNoPredio(n); if (vara.ativo) return true; }
	}
	/* pilares, divisórias e móveis */
	const std::vector<uint16_t>& L = q.porNivel[q.nivelDe(p.y + 0.9)]; for (const uint16_t c : L)
	{
		const Estrutura::Peca& w = q.pecas[c]; if (w.y - w.my > p.y + 1.6 || w.y + w.my < p.y + 0.35) continue; const double dx = p.x - P.x - w.x, dz = p.z - P.z - w.z, a = dx * w.co + dz * w.se, b = -dx * w.se + dz * w.co, oa = w.mx + CORPO - std::fabs(a), ob = w.mz + CORPO - std::fabs(b); if (oa <= 0 || ob <= 0 || !jogo.emPe(i, c)) continue;
		const V n = oa < ob ? V(w.co, 0, w.se) * (a < 0 ? -1.0 : 1.0) : V(-w.se, 0, w.co) * (b < 0 ? -1.0 : 1.0); const double contra = -vel.ponto(n);
		if (contra > (w.tipo == Estrutura::movel ? 5 : w.tipo == Estrutura::parede ? 9 : 24)) // com embalo, leva junto
		{
			const V m(w.x + P.x, std::fmin(w.y, p.y + 1), w.z + P.z); jogo.tirarPeca(i, c, vel * 0.55 + V(0, 1.5, 0), false); vel *= w.tipo == Estrutura::movel ? 0.96 : w.tipo == Estrutura::parede ? 0.88 : 0.6;
			if (jogo.t - tVidro > 0.12) { tVidro = jogo.t; jogo.saida.quebra(w.tipo == Estrutura::movel ? "entulho" : "parede", w.tipo == Estrutura::movel ? 0.9 : 0.6, m); jogo.saida.lascas(m, w.tipo == Estrutura::movel ? 6 : 14, 0.8, 7); if (w.tipo != Estrutura::movel) { jogo.saida.poeira(m, vel * 0.15, "#a9a49a", 1.2, 1.2, 1.8, 0.45); tremor(0.35); } } continue;
		}
		p.soma(n, std::fmin(oa, ob) + 0.01); if (contra > 0) { vel.soma(n, contra); barrou = std::fmax(barrou, contra); parou = n; }
	}
	if (gente() || barrou < 1.5 || estado != Est::livre) tBarrado = std::fmax(0.0, tBarrado - Partida::PASSO); // o computador não fica preso atrás de parede: abre caminho com o ombro
	else if ((tBarrado += Partida::PASSO) > 0.5) { tBarrado = 0; jogo.baterPredio(meio() - parou * 0.7, parou, 1.6, 0); tremor(0.35); }
	return true;
}
}
