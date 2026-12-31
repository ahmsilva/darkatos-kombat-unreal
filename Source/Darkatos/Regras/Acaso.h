#pragma once
// Sorteio e ruído da destruição: é daqui que sai a forma de cada buraco, e nenhuma se repete. Separado dos sorteios da luta (Partida::ale), que continuam na mesma ordem
#include "Regras.h"
#include <random>

namespace dk
{
inline std::mt19937& motorDaQuebra() { static std::mt19937 m(std::random_device{}()); return m; }
inline double sorteio(double a, double b) { return std::uniform_real_distribution<double>(a, b)(motorDaQuebra()); }
/** um lugar qualquer do ruído: somado aos pontos, dá outra forma */
inline V sorteiaLugar() { const double x = sorteio(-500, 500), y = sorteio(-500, 500), z = sorteio(-500, 500); return V(x, y, z); }
inline double acasoEm(int x, int y, int z) { uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffffff) / double(0xffffff); }
/** ruído liso de -1 a 1 */
inline double ruido(const V& p)
{
	const double fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz); double u = p.x - fx, v = p.y - fy, w = p.z - fz;
	u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); w = w * w * (3 - 2 * w); auto li = [](double a, double b, double k) { return a + (b - a) * k; };
	return 2 * li(li(li(acasoEm(x, y, z), acasoEm(x + 1, y, z), u), li(acasoEm(x, y + 1, z), acasoEm(x + 1, y + 1, z), u), v), li(li(acasoEm(x, y, z + 1), acasoEm(x + 1, y, z + 1), u), li(acasoEm(x, y + 1, z + 1), acasoEm(x + 1, y + 1, z + 1), u), v), w) - 1;
}
inline double aspero(const V& p) { return ruido(p * 1.1) * 0.65 + ruido(p * 2.9 + V(7, 3, 11)) * 0.35; }
}
