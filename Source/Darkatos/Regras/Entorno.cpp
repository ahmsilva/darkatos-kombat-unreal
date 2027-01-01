// O entorno da Praça Sete: os quarteirões em volta dos 55 prédios que caem, até o fim do mapa (Ferramentas/arena/entorno.mjs faz o arquivo). Aqui a parede passa a ter altura: por cima do telhado se voa, e nele se pousa.
// Perto do chão continua valendo a grade vista de cima (Dados::Muro), agora maior; mais no alto, o contorno de cada prédio que ainda sobe acima de quem pergunta.
#include "Cena.h"
#include <algorithm>
#include <cstring>

namespace dk
{
namespace
{
struct LeitorE // o arquivo, número a número; bom vira falso se ele acabar antes da hora
{
	const uint8_t* p; const uint8_t* fim; bool bom = true;
	template <class T> T le() { T v{}; if (fim - p < static_cast<std::ptrdiff_t>(sizeof(T))) { bom = false; return v; } std::memcpy(&v, p, sizeof(T)); p += sizeof(T); return v; }
	int conta(int max) { const int n = le<int32_t>(); if (n < 0 || n > max) bom = false; return bom ? n : 0; }
};
constexpr double DEGRAU = 0.7; // o que se sobe sem pular, o mesmo de Partida::pisoEm
}

bool Dados::lerEntorno(const uint8_t* bytes, size_t quantos)
{
	entorno = {}; if (!temPraca || !muro.n || quantos < 8 || std::memcmp(bytes, "DKE1", 4)) return false; LeitorE f{ bytes + 4, bytes + quantos }; Entorno e; e.raio = f.le<float>(); e.teto = f.le<float>(); e.baixo = f.le<float>();
	for (int i = 0, n = f.conta(500); i < n; i++) { Entorno::Quarteirao q; q.x = f.le<float>(); q.z = f.le<float>(); q.raio = f.le<float>(); q.alto = f.le<float>(); e.quarteiroes.push_back(q); }
	for (int i = 0, n = f.conta(60000); i < n && f.bom; i++)
	{
		Entorno::Solido s; s.dono = f.le<int32_t>(); const int m = f.conta(4000); s.alto = f.le<float>(); if (m < 3 || s.dono < 0 || s.dono >= static_cast<int>(predios.size() + e.quarteiroes.size())) return false;
		s.x0 = s.z0 = 1e9; s.x1 = s.z1 = -1e9; for (int k = 0; k < m; k++) { const double x = f.le<float>(), z = f.le<float>(); s.p.push_back(V(x, 0, z)); s.x0 = std::fmin(s.x0, x); s.x1 = std::fmax(s.x1, x); s.z0 = std::fmin(s.z0, z); s.z1 = std::fmax(s.z1, z); } e.solidos.push_back(std::move(s));
	}
	Muro m; m.x0 = f.le<float>(); m.z0 = f.le<float>(); m.passo = f.le<float>(); m.n = f.conta(4000); if (!f.bom || m.n < 2 || m.passo < 0.1 || e.solidos.empty() || e.raio < 20 || e.teto < 10) return false;
	m.d.reserve(static_cast<size_t>(m.n) * m.n); for (int i = 0, n = m.n * m.n; i < n; i++) m.d.push_back(f.le<int16_t>() * 0.1f); if (!f.bom) return false;
	for (int k = 0; k < m.n; k++) for (int i = 0; i < m.n; i++) { const double x = m.x0 + i * m.passo, z = m.z0 + k * m.passo; if (x >= muro.x0 && z >= muro.z0 && x <= muro.x0 + (muro.n - 1) * muro.passo && z <= muro.z0 + (muro.n - 1) * muro.passo) m.d[static_cast<size_t>(k) * m.n + i] = static_cast<float>(muro.em(x, z)); } // na praça manda praca.json
	const double meia = -m.x0 + Entorno::LONGE; e.lado = static_cast<int>(std::ceil(2 * meia / Entorno::CAIXA)); e.origem = -meia; e.caixas.resize(static_cast<size_t>(e.lado) * e.lado);
	for (int i = 0; i < static_cast<int>(e.solidos.size()); i++)
	{
		const Entorno::Solido& s = e.solidos[i]; auto c = [&](double v) { return std::max(0, std::min(e.lado - 1, static_cast<int>(std::floor((v - e.origem) / Entorno::CAIXA)))); };
		for (int b = c(s.z0 - Entorno::LONGE); b <= c(s.z1 + Entorno::LONGE); b++) for (int a = c(s.x0 - Entorno::LONGE); a <= c(s.x1 + Entorno::LONGE); a++) e.caixas[static_cast<size_t>(b) * e.lado + a].push_back(i);
	}
	muro = std::move(m); entorno = std::move(e); RPraca.raioArena = entorno.raio; RPraca.teto = entorno.teto; return true;
}
const std::vector<int>& Dados::Entorno::perto(double x, double z) const
{
	static const std::vector<int> nada; const int a = static_cast<int>(std::floor((x - origem) / CAIXA)), b = static_cast<int>(std::floor((z - origem) / CAIXA)); return a < 0 || b < 0 || a >= lado || b >= lado ? nada : caixas[static_cast<size_t>(b) * lado + a];
}

bool Partida::temEntorno() const { return praca && !lava.ativo && !D.entorno.solidos.empty(); }
/** os prédios altos em volta de p: metros até a parede mais perto, negativo dentro, no máximo LONGE. sobra: quanto o prédio tem de passar de p para contar; desde: o primeiro dono que conta; dono: de quem é a parede */
double Partida::solidoEm(const V& p, double sobra, int desde, int* dono) const
{
	double m = Dados::Entorno::LONGE; if (dono) *dono = -1;
	for (const int i : D.entorno.perto(p.x, p.z))
	{
		const Dados::Entorno::Solido& s = D.entorno.solidos[i]; if (s.dono < desde || altoDe(s) <= p.y + sobra) continue; const double b = std::fmax(m, 0.0); if (p.x < s.x0 - b || p.x > s.x1 + b || p.z < s.z0 - b || p.z > s.z1 + b) continue;
		if (s.dono < static_cast<int>(predios.size()) && predios[s.dono].caiu) continue; if (const double d = s.fora(p.x, p.z); d < m) { m = d; if (dono) *dono = s.dono; }
	}
	return m;
}
double Partida::muroNo(const V& p, double sobra) const
{
	const double g = muro.em(p.x, p.z); if (cena || !temEntorno() || p.y < D.entorno.baixo || g > 3) return g; return solidoEm(p, sobra); // as cenas são na rua, longe das paredes: para elas o prédio não tem fim
}
V Partida::muroSai(const V& p, double sobra) const
{
	if (cena || !temEntorno() || p.y < D.entorno.baixo || muro.em(p.x, p.z) > 3) return muro.sai(p.x, p.z); constexpr double e = 0.3;
	V g(muroNo(p + V(e, 0, 0), sobra) - muroNo(p - V(e, 0, 0), sobra), 0, muroNo(p + V(0, 0, e), sobra) - muroNo(p - V(0, 0, e), sobra)); if (g.tam2() < 1e-4) return muro.sai(p.x, p.z); g.normaliza(); return g;
}
double Partida::muroAte(const V& de, const V& dir, double max, double folga) const
{
	if (cena || !temEntorno() || de.y < D.entorno.baixo) return muro.ate(de, dir, max, folga); const double h = std::fmax(1e-6, hipo(dir.x, dir.z));
	for (double s = 0; s < max;) { const double f = muroNo(V(de.x + dir.x * s, de.y, de.z + dir.z * s), 0) - folga; if (f <= 0) return s; s += std::fmax(0.2, f / h * 0.8); } return max;
}
/** o telhado debaixo de p, ou -99. Sobe degraus de até 70 cm. Nos prédios já furados quem segura são as lajes (pisoDoPredio) */
double Partida::telhadoEm(const V& p) const
{
	double y = -99; if (cena || !temEntorno() || p.y < 3) return y;
	for (const int i : D.entorno.perto(p.x, p.z))
	{
		const Dados::Entorno::Solido& s = D.entorno.solidos[i]; const double alto = altoDe(s); if (alto <= y || alto > p.y + DEGRAU || p.x < s.x0 || p.x > s.x1 || p.z < s.z0 || p.z > s.z1) continue;
		if (s.dono < static_cast<int>(predios.size())) if (const PredioVivo& e = predios[s.dono]; e.caiu || e.tCai > 0.5 || !e.foi.empty()) continue; if (s.fora(p.x, p.z) < 0) y = alto;
	}
	return y;
}
/** p bateu por cima, no telhado, e não na parede */
bool Partida::noTelhado(const V& p) const
{
	if (cena || !temEntorno() || p.y < 3) return false;
	for (const int i : D.entorno.perto(p.x, p.z)) { const Dados::Entorno::Solido& s = D.entorno.solidos[i]; const double fundo = altoDe(s) - p.y; if (fundo < -0.3 || fundo > 1.6 || p.x < s.x0 || p.x > s.x1 || p.z < s.z0 || p.z > s.z1 || (s.dono < static_cast<int>(predios.size()) && predios[s.dono].caiu)) continue; if (-s.fora(p.x, p.z) > std::fmax(0.0, fundo)) return true; }
	return false;
}
/** o fim do mapa: em vez de uma parede, um ar cada vez mais pesado, que freia quem sai e depois o traz de volta. Vale para os lados e para cima */
void Lutador::fimDoMapa()
{
	if (jogo.cena || !jogo.temEntorno()) return; const Regras& R = jogo.R; const double dt = Partida::PASSO, h = hipo(pos.x, pos.z), sobra = R.raioArena - h;
	if (sobra < 40 && h > 1)
	{
		const V f(pos.x / h, 0, pos.z / h); const double sai = vel.ponto(f), pode = std::fmax(0.0, sobra - 4) * 2.4; if (sai > pode) vel.soma(f, pode - sai); if (sobra < 8) pos.soma(f, -(8 - std::fmax(0.0, sobra)) * 1.2 * dt);
	}
	if (const double pode = std::fmax(0.0, R.teto - pos.y) * 1.6; vel.y > pode) vel.y = pode;
}
}
