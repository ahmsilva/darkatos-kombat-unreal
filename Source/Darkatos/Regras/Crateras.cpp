// O chão que os especiais abriram e que ficou aberto: onde se pisa dentro dele. A forma é a mesma de Ferramentas/materiais/ruina.hlsl (FRuina::forma, ladeira, beira e poco), conta por conta: mudou lá, mude aqui
#include "Regras.h"

namespace dk
{
namespace
{
	double lim(double x) { return std::fmax(0.0, std::fmin(1.0, x)); }
	double sv(double a, double b, double x) { const double t = lim((x - a) / (b - a)); return t * t * (3 - 2 * t); }
	double mix(double a, double b, double k) { return a + (b - a) * k; }
	float frac(float x) { return x - std::floor(x); }
	float h3(float x, float y, float z) { x = frac(x * 0.1031f); y = frac(y * 0.1031f); z = frac(z * 0.1031f); const float d = x * (z + 31.32f) + y * (y + 31.32f) + z * (x + 31.32f); x += d; y += d; z += d; return frac((x + y) * z); }
	float n3(float x, float y, float z)
	{
		const float i = std::floor(x), j = std::floor(y), k = std::floor(z); auto s = [](float f) { return f * f * (3 - 2 * f); }; const float u = s(x - i), v = s(y - j), w = s(z - k); auto l = [](float a, float b, float q) { return a + (b - a) * q; };
		return l(l(l(h3(i, j, k), h3(i + 1, j, k), u), l(h3(i, j + 1, k), h3(i + 1, j + 1, k), u), v), l(l(h3(i, j, k + 1), h3(i + 1, j, k + 1), u), l(h3(i, j + 1, k + 1), h3(i + 1, j + 1, k + 1), u), v), w);
	}
	float fb(float x, float y, float z) { return n3(x, y, z) * 0.57f + n3(x * 2.2f + 7, y * 2.2f + 7, z * 2.2f + 7) * 0.29f + n3(x * 4.7f + 3, y * 4.7f + 3, z * 4.7f + 3) * 0.14f; }
}

double Ruina::boca() const { return corte * mix(1, 0.94, sv(0, 1, fecha)); }
double Ruina::fundura() const { return mix(fundo, std::fmin(std::fmin(fundo * 0.6, 5.5), boca() * 0.55), sv(0, 1, fecha)); }
double Ruina::area() const { return regiao <= 0 ? 0 : mix(regiao, std::fmin(regiao, std::fmax(15.0, boca() + 1.5)), sv(0, 1, fecha)); } // as placas só vão até 15 m do meio: além disso o chão fica inteiro, só rachado
double Ruina::levanta() const { return arranca * mix(1, 0.28, sv(0, 1, fecha)); }
V Ruina::torto() const { V t = tomba * mix(1, 0.4, sv(0, 1, fecha)); const double l = t.tam(), m = mix(l, std::fmin(l, boca() * 0.25), sv(0, 1, fecha)); if (l > 1e-6) t *= m / l; return t; }

double Ruina::forma(double x, double z, double fx, double fz) const
{
	const double g = semente * 7.3, o = fx * std::cos(g) + fz * std::sin(g), q = semente * 3.17; const float se = static_cast<float>(semente); auto f = [](double v) { return static_cast<float>(v); };
	return std::fmax(0.68, std::fmin(MAIOR, 1 + (o * o - 0.5) * 0.42 * (q - std::floor(q)) + (n3(f(x * 0.11 + fx * 1.15), f(z * 0.11 + fz * 1.15), se) - 0.5) * 0.62 + (n3(f(x * 0.5 + fx * 3.2), f(z * 0.5 + fz * 3.2), se + 11) - 0.5) * 0.24));
}
double Ruina::raioEm(double x, double z, double fx, double fz, double u) const { const double m = boca() * mix(mix(raso, 1, 0.3), 1, sv(0, 0.35, u)), A = area(); return std::fmin(m * forma(x, z, fx, fz), std::fmax(m, A - 1 + 99 * sv(15, 17, A))); }
double Ruina::ladeira(double x, double z, double fx, double fz) const { return 1 + 1.5 * n3(static_cast<float>(x * 0.09 + fx * 0.9), static_cast<float>(z * 0.09 + fz * 0.9), static_cast<float>(semente) + 23); }

double Ruina::terra(double x, double z) const
{
	const double B = boca(); if (tapada || B < 0.6 || regiao <= 0) return 0;
	const double dx = b.x - a.x, dz = b.z - a.z; double vx = x - a.x, vz = z - a.z; const double u = lim((vx * dx + vz * dz) / std::fmax(dx * dx + dz * dz, 1e-4)); vx -= dx * u; vz -= dz * u;
	const double l = hipo(vx, vz); if (l > B * MAIOR + 8) return 0; const double cx = a.x + dx * u, cz = a.z + dz * u, fx = l > 1e-3 ? vx / l : 1, fz = l > 1e-3 ? vz / l : 0, R = raioEm(cx, cz, fx, fz, u), borda = std::exp(-std::fmax(l - R, 0.0) / 2.3) * levanta() * 0.8; if (l >= R) return l > R + 8 ? 0 : borda * (1 - sv(area() - 3, area() - 0.5, l)); // a beira de placas levantadas
	const double F = std::fmax(0.5, fundura() * mix(raso, 1, sv(0, 0.45, u))), reto = ladeira(cx, cz, fx, fz), patamar = 0.15 + 0.7 * (semente * 5.71 - std::floor(semente * 5.71)); const V T = torto(); const float se = static_cast<float>(semente); const bool torce = T.tam2() > 1e-4; // poço reto: todos os andares olham para o mesmo lado
	double fundoAqui = 0; auto fora = [&](double s) // positivo: neste andar da parede o ponto já está para fora dela
	{
		const double w = std::fmax(0.0, (s - 0.2) / 0.6), y = s < 0.2 ? -F : mix(-F, -0.5, w), k = lim((-y - 0.5) / std::fmax(F - 0.5, 0.01)), px = x - cx - T.x * k, pz = z - cz - T.z * k, d = std::fmax(hipo(px, pz), 1e-3);
		const double Q = torce ? raioEm(cx, cz, px / d, pz / d, u) : R, r0 = std::fmin(piso, Q * 0.8), solta = std::fmin(1.0, Q * 0.35); double r = s < 0.2 ? r0 * s * 5 : mix(r0, Q, std::pow(w, torce ? ladeira(cx, cz, px / d, pz / d) : reto)); const float qx = static_cast<float>(cx + px / d * r), qz = static_cast<float>(cz + pz / d * r), qy = static_cast<float>(y);
		const double parede = sv(0.2, 0.32, s) * (1 - sv(0.76, 0.88, s)), f = fb(qx * 0.5f + se, qz * 0.5f + se, qy * 0.7f + se) - 0.5, m = n3(qx * 1.9f + se, qz * 1.9f + se, qy * 1.9f + se) - 0.5, g = y * 0.8 + f * 1.6, degrau = std::fabs(g - std::floor(g) - 0.5) * 2 - 0.5;
		r += parede * solta * (f * 2.4 + m * 0.6 + degrau * patamar); fundoAqui = y + (1 - parede) * (s < 0.5 ? m * 0.2 + f * 0.9 * sv(0.03, 0.16, s) * std::fmin(1.0, F * 0.3) : f * 0.5 + m * 0.3); return d - std::fmax(r, 0.0);
	};
	double de = 0, ate = 0.8; if (fora(ate) >= 0) return borda; for (int i = 0; i < 14; i++) { const double m = (de + ate) / 2; (fora(m) >= 0 ? de : ate) = m; } fora(ate);
	return mix(fundoAqui, borda, sv(R - 1, R, l)); // junto da boca ainda há placa por cima do vão
}

void Partida::cicatrizar(const Ruina& r)
{
	if (r.racha < 0.5 && r.corte < 0.6) return;
	Ruina q = r; q.numero = ++nCratera; q.tapada = r.corte < 0.6 || r.regiao <= 0; q.ergue = 0; crateras.push_back(q); int n = 0; for (size_t i = crateras.size(); i-- > 0;) if (!crateras[i].tapada && ++n > ABERTAS) crateras[i].tapada = true;
	if (crateras.size() > 60) crateras.erase(crateras.begin());
}
double Partida::terraEm(double x, double z) const
{
	double alto = 0; for (size_t i = crateras.size(); i-- > 0;) // a mais nova manda
	{
		const Ruina& r = crateras[i]; if (r.tapada) continue; const double longe = r.boca() * Ruina::MAIOR + 9; if ((x < std::fmin(r.a.x, r.b.x) - longe) || x > std::fmax(r.a.x, r.b.x) + longe || z < std::fmin(r.a.z, r.b.z) - longe || z > std::fmax(r.a.z, r.b.z) + longe) continue;
		double h = r.terra(x, z); if (h < 0) { for (const auto& [e, f] : { std::pair{ 0.3, 0.0 }, { -0.3, 0.0 }, { 0.0, 0.3 }, { 0.0, -0.3 } }) h += r.terra(x + e, z + f); return h / 5; } // a planta do pé tira a média das lascas
		alto = std::fmax(alto, h);
	}
	return alto;
}
void Partida::chaoFirme(V& p, double folga) const
{
	if (crateras.empty()) return; const double alcance = praca ? 46 : R.raioArena - 6;
	auto livre = [&](double x, double z) { for (const Ruina& r : crateras) if (!r.tapada) { const double dx = r.b.x - r.a.x, dz = r.b.z - r.a.z, u = lim(((x - r.a.x) * dx + (z - r.a.z) * dz) / std::fmax(dx * dx + dz * dz, 1e-4)); if (hipo(x - r.a.x - dx * u, z - r.a.z - dz * u) < r.boca() * Ruina::MAIOR + folga) return false; } return true; };
	if (livre(p.x, p.z)) return;
	for (double d = 1; d < 90; d += 1) for (int i = 0; i < 24; i++) { const double g = i * 0.2617994, x = p.x + std::cos(g) * d, z = p.z + std::sin(g) * d; if (hipo(x, z) < alcance && (!praca || muro.em(x, z) > 1.2) && livre(x, z)) { p.x = x; p.z = z; return; } }
}
}
