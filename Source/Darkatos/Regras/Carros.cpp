// Os carros da Praça Sete: passam pelas duas avenidas, param no sinal e em quem estiver na frente; golpe, ki, raio e corpo arremessado fazem voar, amassar e explodir.
#include "Cena.h"
#include "Rocha.h"

namespace dk
{
static V medida(double x, double y, double z) { return V(x, y, z) * Carro::ESCALA; }
const Carro::Tipo Carro::TIPOS[6] = { { medida(1.88, 0.725, 0.81), 1 }, { medida(2.125, 0.76, 0.865), 1 }, { medida(2.155, 0.84, 0.91), 0.85 }, { medida(5.95, 1.475, 1.25), 0.4 }, { medida(1.82, 0.705, 0.80), 1 }, { medida(2.14, 0.955, 0.875), 0.8 } }; // as medidas de Ferramentas/arena/carros_reais.py
namespace
{
constexpr double LONGE = Partida::CARRO_LONGE, LINHA = 50.5, SEGUE = 11, FREIA = 12, PESO = 20; // LINHA: a linha de parada, contada do Pirulito
/** a que distância do meio da avenida corre a pista: na Amazonas (via par) e na Afonso Pena, mais larga; perto do Pirulito as duas abrem para passar por fora do círculo vermelho. As mesmas contas estão em chao_praca.hlsl */
double daPista(int via, int pista, double s) { const double a = std::fabs(s), u = std::fmin(1.0, std::fmax(0.0, (a - 24) / 36)), k = u * u * (3 - 2 * u), longe = via % 2 ? (pista ? 14.0 : 9.0) : (pista ? 10.6 : 6.2), perto = pista ? 15.6 : 12.4; return perto + (longe - perto) * k; }
V eixoDa(int via) { const double a = 0.78539816 + (via % 2) * 1.57079633; const double s = via < 2 ? 1 : -1; return V(std::cos(a) * s, 0, -std::sin(a) * s); }
V giraV(const double* q, const V& v) { const V u(q[0], q[1], q[2]), t = u.cruz(v) * 2; return v + t * q[3] + u.cruz(t); }
V voltaV(const double* q, const V& v) { const double p[4] = { -q[0], -q[1], -q[2], q[3] }; return giraV(p, v); }
void deitar(Carro& c, const V& d) { const double g = std::atan2(-d.z, d.x) / 2; c.q[0] = c.q[2] = 0; c.q[1] = std::sin(g); c.q[3] = std::cos(g); }
/** quanto p está para fora da caixa do carro; negativo: dentro. Fora: o caminho mais curto para sair */
double daCaixa(const Carro& c, const V& p, V* fora = nullptr)
{
	const V l = voltaV(c.q, p - c.pos), m = c.meia(); const double x = std::fabs(l.x) - m.x, y = std::fabs(l.y) - m.y, z = std::fabs(l.z) - m.z; const double maior = std::fmax(x, std::fmax(y, z));
	if (fora) *fora = giraV(c.q, x > z ? V(l.x < 0 ? -1 : 1, 0, 0) : V(0, 0, l.z < 0 ? -1 : 1));
	return maior <= 0 ? maior : V(std::fmax(0.0, x), std::fmax(0.0, y), std::fmax(0.0, z)).tam();
}
}

void Partida::porCarro(Carro& c, double s)
{
	const int via = c.via, pista = c.pista, porta = via * 2 + pista; c = Carro(); c.via = via; c.pista = pista; c.vez = entrou[porta]++; daFila(fila, porta, c.vez, c.tipo, c.cor); c.s = s; c.v = s > -LONGE + 1 ? SEGUE * (0.85 + 0.3 * ale()) : 2.5; // quem entra vinha parado na fila
	const V d = eixoDa(via), lado(-d.z, 0, d.x); deitar(c, d); c.pos = V(D.pedrasPraca[0].x, c.meia().y, D.pedrasPraca[0].z) + d * s + lado * daPista(via, c.pista, s); c.vel = d * c.v;
}
/** o n-ésimo carro de cada porta. O ônibus só anda pela direita */
void Partida::daFila(unsigned fila, int porta, unsigned vez, int& tipo, int& cor)
{
	unsigned h = fila * 2654435761u ^ (static_cast<unsigned>(porta) * 40503u + 977u) * 2246822519u ^ (vez + 1) * 3266489917u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
	const double k = (h % 10000) / 10000.0; cor = static_cast<int>(h / 10000 % 1000); tipo = k < 0.25 ? 4 : k < 0.47 ? 0 : k < 0.69 ? 1 : k < 0.84 ? 2 : k < (porta % 2 ? 0.88 : 0.96) ? 5 : porta % 2 ? 3 : 1;
}
void Partida::porCarros()
{
	carros.clear(); if (!praca || semArvores()) return; carros.resize(CARROS); tSinal = ale() * 20; fila = 1 + static_cast<unsigned>(ale() * 1e6); for (unsigned& q : entrou) q = 0;
	for (int i = 0; i < CARROS; i++) { Carro& c = carros[i]; c.via = i % 4; c.pista = i / 4 % 2; porCarro(c, i / 8 == 1 ? -LINHA - 34 + 22 * ale() : -235 + (i / 8) * 150 + 25 * ale() + (i / 4 % 2) * 60); } // ninguém começa dentro da praça
}
Carro* Partida::carroEm(const V& p, double folga) { if (!cena) for (Carro& c : carros) if ((p - c.pos).tam2() < 100 && daCaixa(c, p) < folga) return &c; return nullptr; }

/** a pancada afunda a lataria onde pegou, trinca os vidros e, forte, arranca a peça que estava ali */
void Partida::amassar(Carro& c, const V& onde, double f)
{
	V l = voltaV(c.q, onde - c.pos); const V m = c.meia(); l.x = std::fmax(-m.x, std::fmin(m.x, l.x)); l.y = std::fmax(-m.y, std::fmin(m.y, l.y)); l.z = std::fmax(-m.z, std::fmin(m.z, l.z));
	Carro::Mossa* a = &c.mossa[0]; for (Carro::Mossa& q : c.mossa) { if (q.f > 0 && (q.p - l).tam() < 0.85) { a = &q; break; } if (q.f < a->f) a = &q; } if (a->f <= 0 || (a->p - l).tam() > 0.85) *a = { l, std::fmax(a->f * 0.5, 0.0) }; a->f = std::fmin(1.0, a->f + f);
	{ const double lados[5] = { l.x / m.x, -l.x / m.x, l.y / m.y, l.z / m.z, -l.z / m.z }; for (int i = 0; i < 5; i++) if (lados[i] > 0) { const double k = lados[i] * lados[i] * lados[i]; c.esmaga[i] = std::fmin(1.0, c.esmaga[i] + f * (c.tipo == 3 ? 0.3 : 0.55) * k * k); } } // forte e em cheio, a estrutura toda cede por aquele lado
	 const double era = c.vidro; c.vidro = std::fmin(1.0, c.vidro + f * 0.45); if (era < 0.95 && c.vidro > 0.3) saida.efeito(Fx::Faiscas, c.pos + V(0, m.y * 0.6, 0), {}, "#dfeaf0", 1, 6 + 16 * f); // os cacos de vidro
	if (a->f < 0.5) return; const double x = l.x / m.x; const bool bus = c.tipo == 3, reta = c.tipo == 5, esq = l.z < 0; unsigned p = 0; // reta: a frente da Kombi não tem capô
	if (std::fabs(x) > 0.93 && l.y < 0.1 * m.y) p = x > 0 ? Carro::FRENTE : Carro::TRASEIRA; else if (l.y < -0.45 * m.y && std::fabs(std::fabs(x) - 0.61) < 0.16) p = Carro::RODA << ((x > 0 ? 0u : 2u) + (esq ? 1u : 0u)); else if (!bus) p = x > (reta ? 0.72 : 0.5) ? (reta ? 0u : Carro::CAPO) : x < -0.72 ? (reta ? 0u : Carro::TAMPA) : x > -0.12 && x < 0.42 ? Carro::PORTA << (esq ? 1u : 0u) : x > -0.55 && x <= -0.12 ? Carro::PORTA << (2u + (esq ? 1u : 0u)) : 0u;
	if (p && !(c.falta & p)) { c.falta |= p; a->f *= 0.8; }
}
void Partida::jogarCarro(Carro& c, const V& empurra, const V& onde, Lutador* de, double estrago)
{
	if (c.descanso > 0) return; c.descanso = 0.22; const double leve = Carro::TIPOS[c.tipo].leve; const V v = empurra * leve;
	if (!c.solto) { c.solto = true; c.tSolto = 0; } c.vel = c.vel * 0.4 + v; c.vel.y = std::fmax(c.vel.y, v.y); c.gira += (onde - c.pos).cruz(v) * (0.16 / (0.6 + c.meia().x * 0.5)) + V(ale() - 0.5, ale() - 0.5, ale() - 0.5) * (v.tam() * 0.10); if (const double g = c.gira.tam(); g > 7) c.gira *= 7 / g;
	c.dano += estrago; amassar(c, onde, 0.15 + 0.6 * estrago); c.de = de; c.tDe = t; c.parado = 0; c.dorme = false; c.pos.y = std::fmax(c.pos.y, c.meia().y + 0.05);
	saida.efeito(Fx::Impacto, onde, {}, "#ffffff", 0.35, 0); saida.quebra(estrago > 0.6 ? "batida" : "lata", 0.35 + 0.5 * estrago, onde); if (estrago <= 0.6) saida.tocar("punho_forte"); tremor = std::fmax(tremor, 0.15 + 0.2 * std::fmin(1.0, estrago));
}
void Partida::soprarCarros(const V& onde, double raio, double forca, Lutador* de)
{
	for (Carro& c : carros) { V d = c.pos - onde; const double l = d.tam(); if (l > raio) continue; d.y = 0; d.normaliza(); const double k = forca * (1 - 0.6 * l / raio); jogarCarro(c, V(d.x * k, 4 + k * 0.45, d.z * k), c.pos - d * c.meia().z - V(0, 0.4, 0), de, k / 16); }
}
void Partida::explodirCarro(Carro& c)
{
	c.queimado = 1; c.dano = 9; c.vidro = 1; c.falta |= Carro::CAPO | Carro::TAMPA | Carro::FRENTE | (Carro::PORTA << static_cast<int>(ale() * 3.99)) | (Carro::RODA << static_cast<int>(ale() * 3.99)); if (c.tipo == 3) c.falta &= ~(Carro::CAPO | Carro::TAMPA | Carro::PORTA * 15u); if (c.tipo == 5) c.falta &= ~(Carro::CAPO | Carro::TAMPA); amassar(c, c.pos + V(0, c.meia().y, 0), 0.4); for (double& e : c.esmaga) e = std::fmin(1.0, e + (0.12 + 0.25 * ale()) * (c.tipo == 3 ? 0.3 : 1)); /* o ônibus é uma armação comprida: guarda a forma */ c.vel.y += 8 * Carro::TIPOS[c.tipo].leve; c.gira += V(ale() - 0.5, 0, ale() - 0.5) * 5; c.dorme = false; c.tFumo = c.tChama = c.tSolto = 0;
	const V p = c.pos; saida.efeito(Fx::ExplodeCarro, p, {}, "#ff7a1a", c.tipo == 3 ? 1.6 : 1, 0); saida.efeito(Fx::Marca, V(p.x, 0, p.z), {}, "#1a1410", 3, 0); saida.quebra("estouro", c.tipo == 3 ? 1 : 0.8, p); tremor = std::fmax(tremor, 0.75);
	if (const double d = praca ? muro.em(p.x, p.z) : 99; d < 5) { const V n = muro.sai(p.x, p.z); const V m = V(p.x, 1.6, p.z) - n * d; baterPredio(m, n, 2.4 - d * 0.3, 1); } // o prédio ao lado sente
	for (Carro& o : carros) if (&o != &c && o.queimado <= 0) // e os carros vizinhos são empurrados e podem pegar fogo também: um depois do outro
	{
		V d = o.pos - p; const double l = d.tam(), longe = 7.5 + c.meia().x * 0.5; if (l > longe) continue; d.y = 0; d.normaliza(); const double k = 1 - 0.7 * l / longe; jogarCarro(o, d * (15 * k) + V(0, 8 * k, 0), o.pos - d * o.meia().z, c.de, 0.5 + 0.9 * k);
	}
	if (fase != Fase::luta || cena) return;
	for (Lutador* q : l) // quem está colado leva um pouco; nunca nocauteia
	{
		V d = q->meio() - p; if (d.tam() > 4.2 + c.meia().x * 0.4 || t - q->tEsmagado < 0.6) continue; q->tEsmagado = t; d.y = 0; d.normaliza(); Pancada h; h.poder = true; h.conta = false; h.dano = std::fmin(35.0, q->vida - 1); if (h.dano <= 0) continue; h.dir = d; h.tipo = Tipo::forte; h.lanca = 16; h.de = q->alvo; q->receber(h);
	}
}

/** a queda: gravidade, giro e o encontro das oito quinas com o asfalto */
void Partida::cairCarro(Carro& c, double dt)
{
	c.tSolto += dt; const V motor = c.pos + giraV(c.q, V(c.meia().x * 0.75, 0.2, 0));
	if (c.queimado <= 0 && c.dano > 1.1 && c.fogo <= 0 && (c.tFumo -= dt) <= 0) { c.tFumo = 0.55; saida.efeito(Fx::Fumaceira, motor, {}, "#8b8d90", 0.45, 1.6); } // o motor solta vapor
	if (c.queimado <= 0 && c.dano > 2.1 && c.fogo <= 0) c.fogo = c.dano > 3.4 ? 0.02 : 1.2 + ale() * 1.6; // pegou fogo: logo o tanque estoura; destruído de uma vez, na hora
	if (c.fogo > 0) { if ((c.tFumo -= dt) <= 0) { c.tFumo = 0.18; saida.efeito(Fx::Brasas, motor, {}, "#ff7a1a", 0.6, 5); saida.efeito(Fx::Fumaceira, motor, {}, "#ff6a1a", 0.5, 1.1); } if ((c.fogo -= dt) <= 0) { c.fogo = 0; explodirCarro(c); return; } }
	if (c.queimado > 0 && (c.tFumo -= dt) <= 0) { c.tFumo = 1.1; saida.efeito(Fx::Fumaceira, c.pos + V(0, 0.5, 0), {}, "#ff5a1a", 0.9, 2.6); if (c.tSolto < 9) saida.efeito(Fx::Brasas, c.pos, {}, "#ff7a1a", 1.2, 8); }
	if (c.queimado > 0 && c.tSolto < 11 && (c.tChama -= dt) <= 0) { c.tChama = 0.13; saida.efeito(Fx::FogoGolpe, c.pos + giraV(c.q, V((ale() - 0.5) * c.meia().x * 1.3, c.meia().y * 0.4, (ale() - 0.5) * c.meia().z)), {}, "#ff7a1a", 0.55, c.tSolto < 7 ? 3 : 1); } // a carcaça continua ardendo
	if (c.dorme) { if ((c.parado += dt) > 16) { c.pos.y -= dt * 0.6; if (c.parado > 21) { bool cabe = true; for (const Carro& o : carros) if (&o != &c && !o.solto && o.via == c.via && o.s < -LONGE + 20) cabe = false; if (cabe) porCarro(c, -LONGE); } } return; } // depois de um tempo o asfalto engole, e outro entra pela avenida
	const V m = c.meia(); const double inercia = 1 / ((m.x * m.x + m.y * m.y + m.z * m.z) * 0.45); c.vel.y -= PESO * dt; c.pos.soma(c.vel, dt);
	const V w = c.gira * (dt / 2); const double* q = c.q; const double n[4] = { q[0] + w.x * q[3] + w.y * q[2] - w.z * q[1], q[1] + w.y * q[3] + w.z * q[0] - w.x * q[2], q[2] + w.z * q[3] + w.x * q[1] - w.y * q[0], q[3] - w.x * q[0] - w.y * q[1] - w.z * q[2] }, l4 = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2] + n[3] * n[3]); for (int i = 0; i < 4; i++) c.q[i] = n[i] / l4;
	double fundo = 0, batida = 0; int toques = 0; V onde;
	const bool bus = c.tipo == 3 || c.tipo == 5; for (int i = 0; i < 12; i++) // o contorno do carro: o fundo, a linha da cintura e o teto, que é mais curto e mais estreito
	{
		const V r = giraV(c.q, V((i & 1 ? 1 : -1) * m.x * (i < 8 ? 1 : bus ? 0.98 : i & 1 ? 0.16 : 0.62) * (1 - 0.2 * c.esmaga[i & 1 ? 0 : 1]), i < 4 ? -m.y : i < 8 ? m.y * 0.2 : m.y * (1 - 0.55 * c.esmaga[2]), (i & 2 ? 1 : -1) * m.z * (i < 8 ? 1 : bus ? 0.95 : 0.76))); const double y = c.pos.y + r.y; const double chao = crateras.empty() ? 0 : std::fmin(0.0, terraEm(c.pos.x + r.x, c.pos.z + r.z)); if (y >= chao) continue; toques++; if (chao - y > fundo) { fundo = chao - y; onde = c.pos + r; }
		const V vp = c.vel + c.gira.cruz(r); if (vp.y >= 0) continue; batida = std::fmax(batida, -vp.y); const V rn = r.cruz(V(0, 1, 0)); const double j = -(1 + (vp.y < -3 ? 0.18 : 0)) * vp.y / (1 + rn.tam2() * inercia);
		V imp(0, j, 0); const V vt(vp.x, 0, vp.z); if (const double s = vt.tam(); s > 1e-3) { const V tt = vt * (1 / s), rt = r.cruz(tt); imp -= tt * std::fmin(0.6 * j, s / (1 + rt.tam2() * inercia)); }
		c.vel += imp; c.gira += r.cruz(imp) * inercia;
	}
	if (toques) { c.pos.y += std::fmin(fundo * 0.6, 0.3); const double f = std::exp(-dt * 1.5); c.gira *= f; c.vel.x *= f; c.vel.z *= f; }
	if (batida > 4)
	{
		c.dano += batida * 0.035; amassar(c, onde, batida * 0.045); saida.efeito(Fx::Faiscas, onde, {}, "#ffb45a", 1, 6 + batida); if (t - c.tSom > 0.12) { c.tSom = t; saida.quebra(batida > 9 ? "batida" : "lata", batida / 15, onde); } saida.efeito(Fx::Po, V(onde.x, 0, onde.z), {}, "#8f8c86", 1.2, 0); tremor = std::fmax(tremor, std::fmin(0.5, batida * 0.03));
	}
	else if (toques && t - c.tSom > 0.09 && hipo(c.vel.x, c.vel.z) > 5) { c.tSom = t; saida.efeito(Fx::Faiscas, onde, {}, "#ffb45a", 0.7, 7); } // a lataria raspa no asfalto
	if (const double d = muro.em(c.pos.x, c.pos.z); d < m.z + 0.3) // bateu num prédio
	{
		const V n = muro.sai(c.pos.x, c.pos.z); c.pos.soma(n, std::fmin(0.4, m.z + 0.3 - d)); if (const double contra = -c.vel.ponto(n); contra > 0) { c.vel.soma(n, contra * 1.25); c.gira *= 0.7; if (contra > 6 && t - c.tPedra > 0.3) { c.tPedra = t; const V p = c.pos - n * m.z; c.dano += contra * 0.04; amassar(c, p, contra * 0.045); saida.quebra("batida", contra / 22, p); saida.efeito(Fx::Faiscas, p, {}, "#ffb45a", 1, 14); baterPredio(p, n, std::fmin(2.6, 0.5 + contra * 0.09), c.queimado > 0 ? 0.6 : 0); } }
	}
	if (const double vel = c.vel.tam(); vel > 6) for (Carro& o : carros) if (&o != &c && o.descanso <= 0 && (o.pos - c.pos).tam2() < 100 && daCaixa(o, c.pos) < m.z + 0.2) // um carro leva o outro
	{
		V d = o.pos - c.pos; d.normaliza(); if (c.vel.ponto(d) < 4) continue; const V p = c.pos + d * m.z; jogarCarro(o, c.vel * 0.55 + V(0, 2.5, 0), p, c.de, std::fmin(0.9, vel * 0.04)); amassar(c, p, vel * 0.03); c.dano += vel * 0.03; c.vel *= 0.55; break;
	}
	if (const double vel = c.vel.tam(); vel > 7 && t - c.tPedra > 0.5) if (Pedra* const p = pedraEm(c.pos, 0.7)) { c.tPedra = t; V dir = c.vel; dir.normaliza(); varar(*p, c.pos - V(0, 0.9, 0), dir, 0.8, vel); c.vel *= -0.3; c.vel.y = 3; c.dano += vel * 0.04; saida.quebra("batida", vel / 22, c.pos); }
	c.parado = toques && c.vel.tam() < 0.45 && c.gira.tam() < 0.35 ? c.parado + dt : 0; if (c.parado > 0.7) { c.dorme = true; c.parado = 0; }
}

void Partida::passoCarros(double dt)
{
	if (carros.empty()) return; tSinal += dt; const double ciclo = std::fmod(tSinal, 26); const bool conversa = fase == Fase::intro || fase == Fase::fim, verde[2] = { !conversa && ciclo < 10.5, !conversa && ciclo >= 13 && ciclo < 23.5 }; // na conversa de entrada e na vitória fica tudo vermelho, para nenhum carro passar por cima de quem fala; // no intervalo os dois ficam vermelhos, para o cruzamento esvaziar
	for (Carro& c : carros)
	{
		c.descanso -= dt; if (c.solto) { cairCarro(c, dt); continue; }
		V e = eixoDa(c.via), lado(-e.z, 0, e.x); const V reto = e, fora0 = lado; { const double k = daPista(c.via, c.pista, c.s + 0.5) - daPista(c.via, c.pista, c.s - 0.5); e = reto + fora0 * k; e.normaliza(); lado = V(-e.z, 0, e.x); deitar(c, e); } const V m = c.meia(); double livre = 60;
		if (!verde[c.via % 2] && c.s + m.x < -LINHA + 0.5) livre = -LINHA - c.s - m.x + 1.5;
		auto na = [&](const V& p, double largo, double meio, double conta) { const V d = p - c.pos; const double f = d.ponto(e), a = std::fabs(d.ponto(lado)); if (f > 0 && f < 30 && a < m.z + largo) livre = std::fmin(livre, f - m.x - meio - conta + 1.5); };
		if (c.presa < 5) for (const Carro& o : carros) if (&o != &c && o.pos.y < 3) { const V x = giraV(o.q, V(1, 0, 0)); const double ao = std::fabs(x.ponto(e)); na(o.pos, 0.35 + o.meia().z * ao + o.meia().x * (1 - ao), o.meia().x * ao + o.meia().z * (1 - ao), 2); }
		for (const Lutador* q : l) if (q->pos.y < 2.2 && c.s > -LINHA - 6) // conta pela faixa, que faz curva dentro da praça
			{
				const V d = q->pos - V(D.pedrasPraca[0].x, 0, D.pedrasPraca[0].z); const double s = d.ponto(reto), falta = s - c.s; if (falta > 0 && falta < 30 && std::fabs(d.ponto(fora0) - daPista(c.via, c.pista, s)) < m.z + 0.9) livre = std::fmin(livre, falta - m.x - 1.1);
			}
		if (!crateras.empty()) { for (double f = 0; f < 24; f += 1.5) { const V p = c.pos + e * (m.x + f); if (terraEm(p.x, p.z) < -0.4) { livre = std::fmin(livre, f); break; } } if (terraEm(c.pos.x, c.pos.z) < -0.4) { jogarCarro(c, c.vel + V(0, 1, 0), c.pos, nullptr, 0.2); continue; } } // para antes do buraco; se ele abriu embaixo, cai dentro
		const double quer = std::fmin(SEGUE * (c.tipo == 3 ? 0.8 : 1), std::sqrt(2 * 7 * std::fmax(0.0, livre - 1.5))); const double antes = c.v; c.v = std::fmax(0.0, quer > c.v ? std::fmin(quer, c.v + 4 * dt) : std::fmax(quer, c.v - FREIA * dt)); c.freia = c.v < antes - 1e-4 || c.v < 0.2;
		c.presa = c.v < 0.2 && std::fabs(c.s) < LINHA ? c.presa + dt : std::fmax(0.0, c.presa - dt * 3); // travou no cruzamento: depois de um tempo os motoristas se acertam
		c.s += c.v * dt; c.roda += c.v * dt; c.vel = e * c.v; c.pos = V(D.pedrasPraca[0].x, c.pos.y, D.pedrasPraca[0].z) + reto * c.s + fora0 * daPista(c.via, c.pista, c.s); if (c.s > LONGE) { bool cabe = true; for (const Carro& o : carros) if (&o != &c && !o.solto && o.via == c.via && o.s < -LONGE + 20) cabe = false; if (cabe) porCarro(c, -LONGE); }
	}
	if (fase != Fase::luta && fase != Fase::ko) return;
	for (Lutador* qq : l)
	{
		Lutador& q = *qq; if (q.estado == Est::cine || q.estado == Est::transformando || q.estado == Est::preso || q.ausente()) continue; const V corpo = q.pos + V(0, 0.9, 0); const double vel = q.vel.tam();
		const bool bate = q.estado == Est::ataque && q.golpe && q.t >= q.golpe->bate && q.t < q.golpe->bate + 0.12, voa = vel > 15;
		for (Carro& c : carros)
		{
			if ((c.pos - corpo).tam2() > 130) continue; V fora; const double d = daCaixa(c, corpo, &fora);
			if (bate && c.descanso <= 0) if (const V mao = corpo + q.dir * 1.2; daCaixa(c, mao) < 0.7) { const bool forte = q.golpe->lanca > 0; jogarCarro(c, q.dir * (forte ? 23.0 : 12.0) + V(0, forte ? 14 : 7, 0), mao - V(0, 0.4, 0), &q, forte ? 0.9 : 0.4); continue; }
			if (d > 0.35) continue;
			const V rel = c.vel - q.vel; const bool dela = c.solto && c.de == &q && t - c.tDe < 0.9;
			if (c.solto && !c.dorme && !dela && c.vel.tam() > 8 && rel.ponto(corpo - c.pos) > 0) { if (atropelar(q, c, c.tipo == 3 ? 85 : 60, 24, c.de == q.alvo)) c.vel *= 0.6; continue; }
			if (voa && c.descanso <= 0) // o corpo que chega voando amassa o carro e o leva junto
			{
				V v = q.vel; v.normaliza(); const bool lancado = q.estado == Est::arremessado; jogarCarro(c, v * (vel * 0.55) + V(0, 5, 0), corpo, lancado ? q.alvo : &q, 0.8);
				if (lancado && t - q.tVarou > 0.5) { q.tVarou = t; if (fase == Fase::luta && !q.derrotado()) { q.vida = std::fmax(1.0, q.vida - 25); q.tCombo = 1.1; } q.vel *= 0.6; congelar(0.05); }
				continue;
			}
			if (!c.solto && c.v > 5 && c.vel.ponto(corpo - c.pos) > 0 && q.pos.y < 2) { if (atropelar(q, c, 40, 18, false)) { c.v *= 0.4; c.dano += 0.3; } continue; }
			if (q.pos.y < c.pos.y + c.meia().y - 0.1 && !dela) { const V empurra(fora.x, 0, fora.z); q.pos.soma(empurra, std::fmin(0.35 - d, 6 * dt + std::fmax(0.0, c.v * dt))); if (const double k = q.vel.ponto(empurra); k < 0) q.vel -= empurra * k; dentro(q.pos); } // parado, é parede
		}
	}
}
/** um carro pega alguém. mata: só o que o rival jogou pode nocautear */
bool Partida::atropelar(Lutador& o, Carro& c, double dano, double lanca, bool mata)
{
	if (fase != Fase::luta || cena || t - o.tEsmagado < 0.7) return false; Pancada h; h.poder = true; h.conta = false; h.dano = mata ? dano : std::fmin(dano, o.vida - 1); if (h.dano <= 0) return false;
	h.dir = V(c.vel.x, 0, c.vel.z); h.dir.normaliza(); h.tipo = Tipo::forte; h.lanca = lanca; h.de = o.alvo; const Deu r = o.receber(h); if (r == Deu::nada) return false; o.tEsmagado = t; if (r == Deu::desviou || r == Deu::refletiu) return false;
	saida.efeito(Fx::Impacto, o.meio(), {}, "#ffffff", 0.6, 0); saida.tocar("punho_forte"); saida.quebra("lata", 0.6, c.pos); tremor = std::fmax(tremor, 0.4); return true;
}
}
