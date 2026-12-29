#include "Rocha.h"
#include <algorithm>
#include <random>

namespace dk
{
namespace
{
	std::mt19937& motor() { static std::mt19937 m(std::random_device{}()); return m; } // sorteio próprio: o da luta continua igual
	double sorteio(double a, double b) { return std::uniform_real_distribution<double>(a, b)(motor()); }
	double hash(int x, int y, int z) { uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / double(0xffffff); }
	/** ruído liso de -1 a 1 */
	double ruido(const V& p)
	{
		const double fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz); double u = p.x - fx, v = p.y - fy, w = p.z - fz;
		u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); w = w * w * (3 - 2 * w); auto li = [](double a, double b, double k) { return a + (b - a) * k; };
		return 2 * li(li(li(hash(x, y, z), hash(x + 1, y, z), u), li(hash(x, y + 1, z), hash(x + 1, y + 1, z), u), v), li(li(hash(x, y, z + 1), hash(x + 1, y, z + 1), u), li(hash(x, y + 1, z + 1), hash(x + 1, y + 1, z + 1), u), v), w) - 1;
	}
	double aspero(const V& p) { return ruido(p * 1.1) * 0.65 + ruido(p * 2.9 + V(7, 3, 11)) * 0.35; }
}

double FormaPedra::campo(const V& p) const
{
	const double rho = std::sqrt(p.x * p.x + p.z * p.z); if (rho > rmax + 2) return rmax - rho;
	double a = std::atan2(p.z, p.x) / 6.283185307179586; a = (a - std::floor(a)) * lados; const int i = static_cast<int>(a) % lados, j = (i + 1) % lados; const double u = a - std::floor(a);
	const double h = std::fmin(niveis - 1.001, std::fmax(0.0, (p.y - y0) / (y1 - y0) * (niveis - 1))); const int k = static_cast<int>(h); const double w = h - k;
	auto r = [&](int c, int n) { return static_cast<double>(raio[static_cast<size_t>(c) * niveis + n]); };
	const double R = (r(i, k) * (1 - u) + r(j, k) * u) * (1 - w) + (r(i, k + 1) * (1 - u) + r(j, k + 1) * u) * w, B = r(i, niveis - 1) * (1 - u) + r(j, niveis - 1) * u;
	const double topo = centro + (borda[i] * (1 - u) + borda[j] * u - centro) * std::fmin(1.0, rho / std::fmax(0.1, B)); return std::fmin(R - rho, topo - p.y);
}

double GradePedra::campo(const V& p) const
{
	const double x = (p.x - o.x) / cel, y = (p.y - o.y) / cel, z = (p.z - o.z) / cel; if (x < 0 || y < 0 || z < 0 || x >= nx - 1 || y >= ny - 1 || z >= nz - 1) return -1;
	const int i = static_cast<int>(x), j = static_cast<int>(y), k = static_cast<int>(z); const double u = x - i, v = y - j, w = z - k; auto li = [](double a, double b, double q) { return a + (b - a) * q; };
	return li(li(li(f[em(i, j, k)], f[em(i + 1, j, k)], u), li(f[em(i, j, k + 1)], f[em(i + 1, j, k + 1)], u), w), li(li(f[em(i, j + 1, k)], f[em(i + 1, j + 1, k)], u), li(f[em(i, j + 1, k + 1)], f[em(i + 1, j + 1, k + 1)], u), w), v);
}

/** um ponto por célula que a superfície atravessa, no meio dos cortes, e uma face por aresta atravessada */
void GradePedra::malha(MalhaPedra& m) const
{
	m = MalhaPedra(); std::vector<int> id(f.size(), -1); const size_t dx = 1, dz = nx, dy = static_cast<size_t>(nx) * nz;
	for (int y = 0; y + 1 < ny; y++) for (int z = 0; z + 1 < nz; z++) for (int x = 0; x + 1 < nx; x++)
	{
		const size_t c = em(x, y, z); float q[8]; int dentro = 0; for (int i = 0; i < 8; i++) { q[i] = f[c + (i & 1 ? dx : 0) + (i & 2 ? dy : 0) + (i & 4 ? dz : 0)]; dentro += q[i] > 0; }
		if (!dentro || dentro == 8) continue;
		V s; int n = 0; for (int i = 0; i < 8; i++) for (int e = 1; e < 8; e <<= 1) if (!(i & e) && (q[i] > 0) != (q[i | e] > 0))
		{
			const double t = q[i] / (q[i] - q[i | e]); s += V((i & 1) + (e == 1 ? t : 0), ((i >> 1) & 1) + (e == 2 ? t : 0), ((i >> 2) & 1) + (e == 4 ? t : 0)); n++;
		}
		s *= 1.0 / n; V g(((q[1] + q[3] + q[5] + q[7]) - (q[0] + q[2] + q[4] + q[6])), ((q[2] + q[3] + q[6] + q[7]) - (q[0] + q[1] + q[4] + q[5])), ((q[4] + q[5] + q[6] + q[7]) - (q[0] + q[1] + q[2] + q[3])));
		if (g.tam2() < 1e-12) g = V(0, -1, 0); g.normaliza(); float co = 0, ca = 0, qu = 0; for (int i = 0; i < 8; i++) { const size_t e = c + (i & 1 ? dx : 0) + (i & 2 ? dy : 0) + (i & 4 ? dz : 0); co += corte[e]; ca = std::max(ca, calor[e]); qu += queima[e]; }
		id[c] = static_cast<int>(m.pos.size()); m.pos.push_back(lugar(x, y, z) + s * cel); m.nor.push_back(-g); m.corte.push_back(std::min(1.f, co / 1020.f)); m.calor.push_back(ca); m.queima.push_back(qu / 2040.f);
	}
	auto face = [&](size_t a, size_t b, size_t c, size_t d, bool vira)
	{
		const int q[4] = { id[a], id[b], id[c], id[d] }; if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) return;
		if (vira) m.tri.insert(m.tri.end(), { q[0], q[2], q[1], q[0], q[3], q[2] }); else m.tri.insert(m.tri.end(), { q[0], q[1], q[2], q[0], q[2], q[3] });
	};
	for (int y = 1; y + 1 < ny; y++) for (int z = 1; z + 1 < nz; z++) for (int x = 1; x + 1 < nx; x++)
	{
		const size_t c = em(x, y, z); const bool s = f[c] > 0;
		if (s != (f[c + dx] > 0)) face(c - dy - dz, c - dz, c, c - dy, !s); // a face olha para +x quando o lado de dentro é este
		if (s != (f[c + dy] > 0)) face(c - dz - dx, c - dx, c, c - dz, !s);
		if (s != (f[c + dz] > 0)) face(c - dx - dy, c - dy, c, c - dx, !s);
	}
}

Rocha::Rocha(const GradePedra& caco) : g(caco) { contar(area0); }
Rocha::Rocha(const FormaPedra& forma)
{
	inteira = forma.inteira; 	const double R = forma.rmax + 0.6, topo = std::fmax(forma.centro, *std::max_element(forma.borda.begin(), forma.borda.end())); g.o = V(-R, -0.9, -R); g.cel = forma.cel;
	const int n = static_cast<int>(std::ceil(2 * R / g.cel)) + 1; g.abre(n, static_cast<int>(std::ceil((topo + 1.8) / g.cel)) + 1, n);
	for (int y = 0; y < g.ny; y++) for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) g.f[g.em(x, y, z)] = static_cast<float>(std::fmax(-1.5, std::fmin(1.5, forma.campo(g.lugar(x, y, z)))));
	contar(area0);
}
void Rocha::contar(std::vector<int>& area)
{
	area.assign(g.ny, 0); size_t t = 0; const size_t c = static_cast<size_t>(g.nx) * g.nz; for (int y = 0; y < g.ny; y++) { int q = 0; for (size_t i = 0; i < c; i++) q += g.f[y * c + i] > 0; area[y] = q; if (y * g.cel + g.o.y > 0) t += q; }
	vol = t * g.cel * g.cel * g.cel;
}
double Rocha::altura() const { const size_t c = static_cast<size_t>(g.nx) * g.nz; for (int y = g.ny - 1; y > 0; y--) for (size_t i = 0; i < c; i++) if (g.f[y * c + i] > 0) return g.o.y + (y + 0.5) * g.cel; return 0; }
V Rocha::saida(const V& p) const { const double e = g.cel; V d(campo(p + V(-e, 0, 0)) - campo(p + V(e, 0, 0)), 0, campo(p + V(0, 0, -e)) - campo(p + V(0, 0, e))); if (d.tam2() < 1e-8) d = V(p.x, 0, p.z); if (d.tam2() < 1e-8) d = V(1, 0, 0); return d.normaliza(); }

double Rocha::cavar(const V& a, const V& b, double raio, double calor)
{
	const double folga = raio * 1.35 + 0.8, inv = 1 / g.cel; auto faixa = [&](double p, double q, double o, int n, int& i, int& f) { i = std::max(0, static_cast<int>(std::floor((std::fmin(p, q) - folga - o) * inv))); f = std::min(n - 1, static_cast<int>(std::ceil((std::fmax(p, q) + folga - o) * inv))); };
	int x0, x1, y0, y1, z0, z1; faixa(a.x, b.x, g.o.x, g.nx, x0, x1); faixa(a.y, b.y, g.o.y, g.ny, y0, y1); faixa(a.z, b.z, g.o.z, g.nz, z0, z1); if (x0 > x1 || y0 > y1 || z0 > z1) return 0;
	const V d = b - a; const double l2 = std::fmax(1e-9, d.tam2()); size_t tirou = 0; bool mexeu = false;
	const float resta = static_cast<float>(quente); std::vector<std::pair<size_t, float>> brasa;
	for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++)
	{
		const size_t c = g.em(x, y, z); if (g.f[c] < -0.6f) continue; const V p = g.lugar(x, y, z), q = p - a; const double u = std::fmin(1.0, std::fmax(0.0, q.ponto(d) / l2)), s = (q - d * u).tam();
		if (s > folga) continue; const double novo = s - raio * (1 + 0.3 * aspero(p));
		if (novo < g.f[c]) { if (g.f[c] > 0 && novo <= 0) tirou++; if (novo > -0.45) g.corte[c] = 255; g.f[c] = static_cast<float>(std::fmax(-1.0, novo)); mexeu = true; }
		if (calor > 0 && novo < 0.7) { const double k = calor * (1 - std::fmax(0.0, novo) / 0.7); g.queima[c] = std::max<uint8_t>(g.queima[c], static_cast<uint8_t>(k * 255)); brasa.push_back({ c, static_cast<float>(k) }); }
	}
	if (!mexeu) return 0;
	for (float& q : g.calor) q *= resta; for (const auto& q : brasa) g.calor[q.first] = std::max(g.calor[q.first], q.second); quente = 1; versao++;
	const double v = tirou * g.cel * g.cel * g.cel; vol -= v; return v;
}

std::vector<CacoPedra> Rocha::romper(double apoio)
{
	std::vector<CacoPedra> sai; const size_t dx = 1, dz = g.nx, dy = static_cast<size_t>(g.nx) * g.nz;
	for (int vez = 0; vez < 3; vez++)
	{
		// 1. o que não se liga mais ao chão
		std::vector<uint8_t> preso(g.f.size(), 0); std::vector<size_t> fila; const int chao = std::max(1, static_cast<int>(-g.o.y / g.cel));
		for (size_t c = 0; c < dy * chao; c++) if (g.f[c] > 0) { preso[c] = 1; fila.push_back(c); }
		while (!fila.empty()) { const size_t c = fila.back(); fila.pop_back(); for (const size_t n : { c + dx, c - dx, c + dz, c - dz, c + dy, c - dy }) if (n < g.f.size() && !preso[n] && g.f[n] > 0) { preso[n] = 1; fila.push_back(n); } } // a beira da grade é sempre ar
		std::vector<float> solto(g.f.size(), -0.12f); size_t q = 0; for (size_t c = 0; c < g.f.size(); c++) if (g.f[c] <= 0) solto[c] = g.f[c]; else if (!preso[c]) { solto[c] = g.f[c]; g.f[c] = -0.12f; q++; }
		if (q) { versao++; partir(solto, sai, 0); }
		// 2. o que está de pé sobre pouca pedra, ou com o peso para fora do apoio
		std::vector<int> area; contar(area); double cima = 0, px = 0, pz = 0, pior = apoio; int onde = -1;
		for (int y = g.ny - 1; y > chao + 1; y--)
		{
			double mx = 0, mz = 0; if (area[y]) for (int z = 0; z < g.nz; z++) for (int x = 0; x < g.nx; x++) if (g.f[g.em(x, y, z)] > 0) { mx += x; mz += z; }
			if (cima * g.cel * g.cel * g.cel > 0.8 && area0[y] > 0)
			{
				double k = area[y] / static_cast<double>(area0[y]);
				if (area[y] && k < 0.85) { const double ex = px / cima - mx / area[y], ez = pz / cima - mz / area[y]; if (std::sqrt(ex * ex + ez * ez) > 0.8 * std::sqrt(area[y] / 3.1416)) k = std::fmin(k, 0.3); }
				if (k < pior) { pior = k; onde = y; }
			}
			cima += area[y]; px += mx; pz += mz;
		}
		if (onde < 0 || !cortarEm(g.o.y + onde * g.cel, 0.5, sai, 0)) break;
	}
	std::vector<int> area; contar(area); return sai;
}
std::vector<CacoPedra> Rocha::despedacar(double y, int n) { std::vector<CacoPedra> sai; cortarEm(y, 0.35, sai, n); std::vector<int> area; contar(area); return sai; }

bool Rocha::cortarEm(double y, double torto, std::vector<CacoPedra>& sai, int n)
{
	const double ix = sorteio(-0.22, 0.22), iz = sorteio(-0.22, 0.22), s = sorteio(0, 50); std::vector<float> solto(g.f.size()); size_t q = 0; // a quebra nunca é reta nem na horizontal
	for (int j = 0; j < g.ny; j++) for (int z = 0; z < g.nz; z++) for (int x = 0; x < g.nx; x++)
	{
		const size_t c = g.em(x, j, z); const V p = g.lugar(x, j, z); const double d = p.y - (y + p.x * ix + p.z * iz + aspero(V(p.x + s, p.y * 0.4, p.z)) * torto * 1.6); // para cima da quebra
		solto[c] = static_cast<float>(std::fmin(g.f[c], d)); if (solto[c] > 0) q++; if (std::fabs(d) < g.cel * 1.6) g.corte[c] = 255; g.f[c] = static_cast<float>(std::fmin(g.f[c], -d));
	}
	if (!q) return false; versao++; partir(solto, sai, n); return true;
}

/** separa o que se soltou em pedaços; n = 0: conforme o tamanho */
void Rocha::partir(std::vector<float>& solto, std::vector<CacoPedra>& sai, int n)
{
	const size_t dx = 1, dz = g.nx, dy = static_cast<size_t>(g.nx) * g.nz; std::vector<int> grupo(solto.size(), -1); int G = 0; const double cel3 = g.cel * g.cel * g.cel;
	for (size_t ini = 0; ini < solto.size(); ini++) if (solto[ini] > 0 && grupo[ini] < 0)
	{
		std::vector<size_t> eu{ ini }; grupo[ini] = G; for (size_t i = 0; i < eu.size(); i++) for (const size_t v : { eu[i] + dx, eu[i] - dx, eu[i] + dz, eu[i] - dz, eu[i] + dy, eu[i] - dy }) if (v < solto.size() && solto[v] > 0 && grupo[v] < 0) { grupo[v] = G; eu.push_back(v); }
		const double volume = eu.size() * cel3; const int eue = G++; if (volume < 0.12) continue; // farelo: vira só poeira
		auto onde = [&](size_t c) { return V(g.o.x + (c % g.nx) * g.cel, g.o.y + (c / dy) * g.cel, g.o.z + ((c % dy) / g.nx) * g.cel); };
		const int N = n ? n : inteira ? 1 : std::max(1, std::min(7, static_cast<int>(std::lround(std::cbrt(volume) * 1.1)))); std::vector<V> sem;
		for (int i = 0; i < N; i++) { V melhor; double longe = -1; for (int k = 0; k < 6; k++) { const V p = onde(eu[static_cast<size_t>(sorteio(0, 0.9999) * eu.size())]); double d = 1e9; for (const V& s : sem) d = std::fmin(d, (s - p).tam()); if (sem.empty()) d = sorteio(0, 1); if (d > longe) { longe = d; melhor = p; } } sem.push_back(melhor); }
		int mi[3] = { g.nx, g.ny, g.nz }, ma[3] = { 0, 0, 0 }; for (const size_t c : eu) { const int p[3] = { static_cast<int>(c % g.nx), static_cast<int>(c / dy), static_cast<int>((c % dy) / g.nx) }; for (int k = 0; k < 3; k++) { mi[k] = std::min(mi[k], p[k]); ma[k] = std::max(ma[k], p[k]); } }
		for (int i = 0; i < N; i++)
		{
			CacoPedra C; C.g.cel = g.cel; C.g.o = g.lugar(mi[0] - 2, mi[1] - 2, mi[2] - 2); C.g.abre(ma[0] - mi[0] + 5, ma[1] - mi[1] + 5, ma[2] - mi[2] + 5); V soma_; int q = 0;
			for (int y = 0; y < C.g.ny; y++) for (int z = 0; z < C.g.nz; z++) for (int x = 0; x < C.g.nx; x++)
			{
				const int X = x + mi[0] - 2, Y = y + mi[1] - 2, Z = z + mi[2] - 2; if (X < 0 || Y < 0 || Z < 0 || X >= g.nx || Y >= g.ny || Z >= g.nz) continue; const size_t c = g.em(X, Y, Z), e = C.g.em(x, y, z);
				double s = solto[c]; if (s > 0 && grupo[c] != eue) s = -0.12; const V p = g.lugar(X, Y, Z); uint8_t co = g.corte[c];
				if (N > 1 && s > -0.7) { const double r = aspero(p * 1.3) * 0.35; for (int k = 0; k < N; k++) if (k != i) { V d = sem[k] - sem[i]; if (d.tam2() < 1e-6) continue; d.normaliza(); const double l = -(p - (sem[i] + sem[k]) * 0.5).ponto(d) + (i < k ? r : -r); if (l < s) { s = l; } if (l < g.cel * 1.6) co = 255; } }
				C.g.f[e] = static_cast<float>(std::fmax(-1.0, s)); C.g.corte[e] = co; C.g.queima[e] = g.queima[c]; C.g.calor[e] = static_cast<float>(g.calor[c] * quente); if (s > 0) { soma_ += p; q++; }
			}
			if (q * cel3 < 0.06) continue; C.volume = q * cel3; C.meio = soma_ * (1.0 / q); C.g.o -= C.meio; sai.push_back(std::move(C));
		}
	}
}
}
