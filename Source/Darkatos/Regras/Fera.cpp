// O corpo do dragão, traduzido de src/fera.js: onde cada peça fica conforme ele nada pelo ar.
#include "Cena.h"

namespace dk
{
Eixos Eixos::de(const V& lugar, double gx, double gy, double gz)
{
	const double cx = std::cos(gx), sx = std::sin(gx), cy = std::cos(gy), sy = std::sin(gy), cz = std::cos(gz), sz = std::sin(gz); Eixos r;
	r.x.set(cy * cz, cx * sz + sx * sy * cz, sx * sz - cx * sy * cz); r.y.set(-cy * sz, cx * cz - sx * sy * sz, sx * cz + cx * sy * sz); r.z.set(sy, -sx * cy, cx * cy); r.o = lugar; return r;
}

double Fera::grossura(double s) { const double k = s / COMP; return 0.36 * std::fmin(1.0, 0.62 + s * 0.35) * (1 - std::fmax(0.0, k - 0.35) / 0.65 * 0.9); }
V Fera::espinha(double s) const
{
	const double r = std::fmin(1.0, s / 2.6), solta = r * r * (3 - 2 * r), ax = 1.45 * (1 - mergulho * 0.55), ay = 1.05 * (1 - mergulho * 0.45);
	return { ax * solta * std::sin(s * 0.92 - f), 1.75 - ruge * solta * 0.9 + ay * solta * std::sin(s * 0.74 - f * 0.8 + 0.9), 1.05 - s * (0.6 + mergulho * 0.24) };
}
Eixos Fera::raiz() const { Eixos r = Eixos::de(pos, 0, giro) * Eixos::de({}, inclina); r.x *= esc; r.y *= esc; r.z *= esc; return r; }
Eixos Fera::preso(int i) const
{
	static const double PATAS[] = { 2.5, 2.5, 7, 7, COMP - 0.15 }; const double s = i < ESPINHOS ? 0.5 + i * 0.36 : PATAS[i - ESPINHOS];
	Eixos r; r.o = espinha(s); r.z = r.o - espinha(s + 0.05); r.z.normaliza(); r.x = V(0, 1, 0).cruz(r.z); r.x.normaliza(); r.y = r.z.cruz(r.x); return r;
}
Eixos Fera::cranio() const
{
	return Eixos::de({ 0, 1.75, 1.05 }, 0.06 + std::sin(f * 0.8) * 0.06 - ruge * 0.22 + mergulho * 0.12, std::sin(f) * 0.12 * (1 - mergulho), std::sin(f * 0.7) * 0.06) * Eixos::de({ 0, 0.12, 0.2 }, -ruge * 0.12);
}
Eixos Fera::fio(int lado, int i) const
{
	if (!i) return Eixos::de({ lado * 0.15, 0.03, 0.86 }, 0.15 + std::sin(f) * 0.15, lado * (0.95 + mergulho * 0.5));
	return Eixos::de({ 0, 0, 0.34 }, std::sin(f * 1.3 - i * 0.7) * 0.2 - 0.03, lado * (i < 5 ? 0.26 : 0.05) + std::sin(f - i * 0.6) * 0.1);
}
Eixos Fera::coxa(int i) const { const int l = i % 2 ? -1 : 1; const bool tras = i > 1; return Eixos::de({ l * 0.24, -0.1, 0 }, 0.15 + std::sin(f * 0.9 + i * 1.7) * 0.3 - ruge * (tras ? 0 : 0.7) + mergulho * (tras ? 0.8 : -0.8)); }
Eixos Fera::canela(int i) const { const int l = i % 2 ? -1 : 1; return Eixos::de({ l * 0.34, -0.36, -0.12 }, std::sin(f * 0.9 + i * 1.7) * 0.2 - ruge * 0.3 - mergulho * (i > 1 ? 0 : 0.3)); }
V Fera::ponta(int i) const
{
	if (i == 8) return (raiz() * preso(PRESOS - 1)).ponto({ 0, 0, -1.5 });
	static const V GALHO[] = { { 0.22, 1.3, -1.05 }, { 0.36, 1.18, -0.2 }, { 0.5, 1.34, -0.82 } }; const int l = i < 4 ? 1 : -1; i %= 4; Eixos r = raiz() * cranio();
	if (i) { V p = GALHO[i - 1]; p.x *= l; return r.ponto(p); }
	for (int k = 0; k < 9; k++) r = r * fio(l, k);
	return r.ponto({ 0, 0, 0.34 });
}
Fera Fera::entre(const Fera& x, const Fera& y, double u)
{
	Fera r = y; if (!x.visivel || (y.pos - x.pos).tam() > 3 * y.esc || y.f < x.f || y.f - x.f > 1) return r; // apareceu agora ou pulou: não há meio do caminho
	auto m = [u](double p, double q) { return p + (q - p) * u; };
	r.pos = x.pos; r.pos.rumo(y.pos, u); r.giro = m(x.giro, y.giro); r.inclina = m(x.inclina, y.inclina); r.t = m(x.t, y.t); r.a = m(x.a, y.a); r.nasce = m(x.nasce, y.nasce); r.f = m(x.f, y.f); r.ruge = m(x.ruge, y.ruge); r.mergulho = m(x.mergulho, y.mergulho); return r;
}
}
