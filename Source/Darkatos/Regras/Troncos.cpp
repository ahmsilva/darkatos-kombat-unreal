// As árvores da Praça Sete (Dados::troncos, feitos por Ferramentas/arena/praca.mjs): o tronco segura quem luta, quem voa, os tiros e os raios. A copa fica acima da luta e não segura ninguém.
// Nada aqui depende do tamanho da arena: serve para as árvores de qualquer lugar do mapa.
#include "Cena.h"
#include <cmath>

namespace dk
{
/** o tronco em que p encosta, a menos de folga metros da casca; nulo: nenhum */
const Tronco* Partida::troncoEm(const V& p, double folga) const
{
	if (praca && !semArvores()) for (const Tronco& q : D.troncos) { const double dx = p.x - q.x, dz = p.z - q.z, r = q.r + folga; if (p.y < q.h && dx * dx + dz * dz < r * r) return &q; }
	return nullptr;
}
const Tronco* Partida::troncoPerto(const V& p, double longe, double* falta) const
{
	const Tronco* acha = nullptr; if (praca && !semArvores()) for (const Tronco& q : D.troncos) if (const double d = hipo(p.x - q.x, p.z - q.z) - q.r; d < longe) { longe = d; acha = &q; }
	if (falta) *falta = acha ? std::fmax(0.0, longe) : 1e9; return acha;
}
double Partida::ateTronco(const V& de, const V& dir, double max, double folga, const Tronco** qual) const
{
	if (qual) *qual = nullptr; const double h2 = dir.x * dir.x + dir.z * dir.z; if (!praca || semArvores() || h2 < 1e-9) return max;
	for (const Tronco& q : D.troncos)
	{
		const double dx = q.x - de.x, dz = q.z - de.z, r = q.r + folga, b = dx * dir.x + dz * dir.z, c = dx * dx + dz * dz - r * r, delta = b * b - h2 * c; if (b <= 0 || delta <= 0) continue; // atrás de quem atira, ou passa ao lado
		const double s = std::fmax(0.0, (b - std::sqrt(delta)) / h2), y = de.y + dir.y * s; if (s < max && y < q.h && y > -1) { max = s; if (qual) *qual = &q; }
	}
	return max;
}
/** a pancada na casca: um punhado de pó e lasca, sem quebrar o tronco. dir: para onde ia o que bateu; forca de 0 a 1 */
void Partida::lascarTronco(const V& onde, const V& dir, double forca)
{
	V volta(-dir.x, 0, -dir.z); if (volta.tam2() > 1e-8) volta.normaliza();
	for (int i = 0, n = forca > 0.6 ? 3 : 1; i < n; i++) saida.poeira(onde, volta * (1 + 1.5 * forca) + V(ale() - 0.5, ale() * 0.8, ale() - 0.5), "#6b5138", 0.3 + 0.5 * forca, 0.7 + 0.4 * forca, 1.5, 0.45);
}
/** encostou no tronco: andando ou voando, escorrega para o lado, e assim nem o computador fica preso atrás de uma árvore; arremessado, bate de costas e volta */
void Lutador::limitesNoTronco()
{
	const Tronco* const q = jogo.cena ? nullptr : jogo.troncoEm(pos, 0.38); if (!q) return;
	V n(pos.x - q->x, 0, pos.z - q->z); if (n.tam2() < 1e-8) n = V(-vel.x, 0, -vel.z); if (n.tam2() < 1e-8) n = V(1, 0, 0); n.normaliza(); const double r = q->r + 0.385; pos.x = q->x + n.x * r; pos.z = q->z + n.z * r;
	const double contra = -vel.ponto(n); if (contra <= 0) return; V vai(-n.z, 0, n.x); if (const double passa = vel.ponto(vai); passa < 0 || (passa == 0 && lado)) vai = -vai;
	if (estado != Est::arremessado) { vel.soma(n, contra); vel.soma(vai, contra * 0.6); return; } // de frente para o tronco, a força vai para o lado em que ele já passava
	const bool forte = contra > 10 && jogo.t - tVarou > 0.5; vel.soma(n, contra * 1.3); vel.soma(vai, contra * 0.25); if (!forte) return;
	tVarou = jogo.t; vel *= 0.6; vel.y = std::fmax(vel.y, 2.0); const V m = meio() - n * 0.45; jogo.lascarTronco(m, -n, 1); jogo.saida.efeito(Fx::Impacto, m, {}, "#ffffff", 0.8, 0); jogo.saida.efeito(Fx::Onda, m, {}, "#cfc8ba", 3, 0.3); jogo.saida.tocar("pouso_forte"); jogo.saida.tocar("punho_forte"); tremor(0.4); jogo.congelar(0.06);
	if (jogo.fase == Fase::luta && !derrotado()) { vida = std::fmax(1.0, vida - 25); tCombo = 1.1; } // o mesmo de bater com força num prédio
}
}
