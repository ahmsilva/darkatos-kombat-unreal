// A Alvorada Escarlate, o Ultimate do Mario transformado (o sem transformação, o Purgatório Carmesim, está em Cena.cpp).
// Ele lança o rival ao céu, sobe atrás dele, corta de seis lados e deixa uma flor de fogo no ar; a flor vira um sol; de cima dele a espada cresce, e ele desce com ela até abrir o chão. O sol nasce às costas dele. Não veio do original.
#include "Cena.h"

namespace dk
{
namespace
{
const V CIMA(0, 1, 0);
double suave(double k) { return k * k * (3 - 2 * k); }
double mix(double a, double b, double k) { return a + (b - a) * k; }
double lim(double x) { return std::fmin(1.0, std::fmax(0.0, x)); }
V no(const V& p, double y) { return { p.x, y, p.z }; }
V soma(V p, const V& d, double k) { return p.soma(d, k); }
const char* const CLARO = "#ffc23d"; const char* const BRASA = "#ff5a1e";
constexpr double MEIA = /* meia volta */ 3.14159265358979323846;
constexpr int CORTES = 6; constexpr double PRIMEIRO = 0.35, CADA = 0.42, PASSA = 0.065, LONGE = 8.5; // os cortes da flor: quando vem o primeiro, de quanto em quanto tempo, metade do que cada um dura e de quão longe ele parte
/** o ângulo do corte k: cada um começa trinta graus adiante de onde o anterior acabou, e os seis fecham doze pontas */
double angulo(int k) { return (20 + 210.0 * k) * MEIA / 180; }
constexpr double SOBRE = 9; // quanto acima do rival ele ergue a espada
}

void Cena::iniAlvorada()
{
	const std::string& cor = a.cfg.corRaio; const V chao_ = no(alto, 0);
	if (final && i == 1) { passoF = 0; som = false; tick = 0; tocar("vento"); return; }
	switch (final ? 6 : i)
	{
	case 0: // o corte que sobe
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(34); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 12); limparPerto(soma(a1, dir, 14), 16); alto = no(soma(a1, dir, 4), jogo.praca ? 44 : 27); petalas.clear(); flor = 1; solNasce = lamina = laminaAntes = fenda = 0;
		bate(v.meio(), 1.4, 0.15); dano(35); clarao(0.35); corte(v.meio(), cor, 1.4, 5.5, 0.35); fogo(v.meio(), 1.6, 16); tocar("esp_forte"); tocar("fogao"); brasa.cor = BRASA; brasa.onde = a1; break;
	case 1: foi = false; ang = -1; tick = 0; tocar("carga"); tocar("fogo"); break;
	case 2: vez = 0; berrou = false; corta(); break;
	case 3: foi = som = false; tocar("tempestade_rugido"); tocar("ar_suga"); break;
	case 4: jogo.saida.abafar(0.9); break;
	case 5: bateu = false; ang = -1; tocar("sonico"); tocar("decola_forte"); tocar("fogao"); break;
	case 6: // o chão se abre de uma vez
	{
		const V c = chao_; a.pos = soma(c, dir, -1.7); v.pos = soma(c, dir, 8); olhar(a, dir); olhar(v, -dir); petalas.clear(); lamina = laminaAntes = 0; ang = -1; tick = 0.35; som = caiu = false; vez = 0; limparPerto(c, 12); limparPerto(soma(c, dir, 14), 16); quebrarPerto(22);
		arremata(); fendaDe = soma(c, dir, -3); fendaAte = soma(c, dir, 27); abre(fendaDe, fendaAte, "#ff3a0a", 8); ate = v.pos;
		quadroForte(no(v.pos, 1)); clarao(1.1); jogo.congelar(0.13); jogo.tremor = 1.5; for (const char* s : { "esp_forte", "explosao", "tempestade_explosao", "fogao", "estrondo" }) tocar(s);
		for (int x = 0; x < 4; x++) geiser(soma(c, dir, 3 + 7 * x), 15 - 2 * x, 2.4, "#ff3a0a"); onda(no(c, 0.4), CLARO, 40, 1.0); onda(no(v.pos, 0.6), cor, 22, 0.7); explosao(no(v.pos, 1.4), cor, 9); pedra(c, 40, 2.2, 20); detritos(c, soma(c, dir, 18), "#ff3a0a", 1.4, 12); marcar(c, 6, "#2a120a");
		if (jogo.praca) jogo.soprarVidros(no(c, 4), 40); break;
	}
	default: break;
	}
}

void Cena::passoAlvorada(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio; solAntes = solOnde; laminaAntes = lamina; for (Petala& p : petalas) p.t += dt; const V c = no(alto, 0);
	switch (final ? 6 + i : i)
	{
	case 0: // de trás dele, rente ao chão: o rival some no alto
	{
		const double u = lim(t / 1.05), s = 1 - std::pow(1 - u, 2.2); v.pos = p0 + (alto - p0) * s; a.pos = a1; olhar(a, dir); olhar(v, -dir); a.aura = 0.2; corteEspada(t < 0.22, 1.5); escurece(0.45 * suave(k)); if (t < 0.7 && sorte(0.7)) fogo(v.meio(), 0.8, 3);
		cam.pos = soma(soma(a1, dir, -3.3 + 0.5 * k), lado, 2.1 - 1.1 * k); cam.pos.y = 0.45; cam.olha = a.meio(); cam.olha.rumo(v.pos, 0.3 + 0.35 * s); cam.fov = 64; cam.k = 18; cam.rola = -6 * k; corta(t < 0.03); break;
	}
	case 1: // agacha com o fogo subindo em volta; e sobe na direção de quem olha
	{
		constexpr double SALTA = 0.55; const int nn = t < SALTA ? 0 : 1; const bool troca = nn != ang; ang = nn; const double u = lim((t - SALTA) / (1.3 - SALTA)), s = std::pow(u, 1.25); escurece(0.45 + 0.25 * k); v.pos = alto; v.pos.y += 0.3 * std::sin(relogio * 2); olhar(v, -dir); a.aura = nn ? 0.6 : 0.4 + 0.6 * lim(t / 0.4); corteEspada(false, 1.7); brasa.forca = 0.5;
		a.pos = a1; if (nn) { a.pos = a1 + (soma(alto, dir, -2.5) - a1) * s; a.pos.y = (alto.y - 3) * s; }
		if (nn && !foi) { foi = true; clarao(0.4); jogo.tremor = 1; tocar("decola_forte"); tocar("explosao"); tocar("fogao"); onda(no(a1, 0.4), CLARO, 18, 0.55); fogo(no(a1, 0.8), 3, 16); pedra(a1, 22, 1.4, 14); marcar(a1, 4, "#2a120a"); poRasteiro(a1, 10, 0.8); }
		if (nn) { fogo(soma(a.pos, CIMA, -0.6), 1.2, 3); tremor(0.3); }
		if (!nn) { cam.pos = soma(soma(a1, dir, 3.0 - 0.7 * t), lado, -1.3 + 0.9 * t); cam.pos.y = 0.42; cam.olha = no(a1, 0.85); cam.fov = 48; cam.k = 20; cam.rola = 5; }
		else { cam.pos = soma(soma(alto, dir, 3.6), lado, 2.6); cam.pos.y = alto.y + 2.6; cam.olha = a.pos; cam.olha.rumo(v.pos, 0.2); cam.fov = 60; cam.k = 40; cam.rola = 14 * (1 - u); }
		corta(troca); break;
	}
	case 2: // seis cortes, de seis lados; a câmera dá a volta neles
	{
		escurece(0.75); a.aura = 0.25; v.pos = alto; v.pos.y += 0.18 * std::sin(t * 5); auto rumoDe = [&](double g) { return lado * std::cos(g) + CIMA * std::sin(g); };
		int n_ = static_cast<int>(std::floor((t - PRIMEIRO + CADA * 0.5) / CADA)); n_ = std::max(0, std::min(CORTES - 1, n_)); const double q = t - (PRIMEIRO + CADA * n_); const V m = alto + V(0, 1, 0); const bool corta_ = std::fabs(q) < PASSA;
		if (corta_) a.pos = m + rumoDe(angulo(n_)) * (LONGE * q / PASSA); // atravessa num piscar
		else if (q < 0) { const double s = suave(lim((q + CADA * 0.5) / (CADA * 0.5 - PASSA))), g = angulo(n_) + MEIA - (n_ ? 30 * MEIA / 180 * 0.5 * (1 - s) : 0); a.pos = m + rumoDe(g) * (LONGE * (1 + 0.1 * (1 - s))); }
		else { const bool ultimo = n_ == CORTES - 1; const double s = suave(lim((q - PASSA) / (ultimo ? 0.6 : CADA * 0.5 - PASSA))), g = angulo(n_) + (ultimo ? 0 : 30 * MEIA / 180 * 0.5 * s); a.pos = m + rumoDe(g) * (LONGE * (1 + 0.1 * s)); }
		a.pos.y -= 1; { V d = m - a.pos; d.y = 0; if (corta_ || d.tam2() < 1) d = lado * (std::cos(angulo(n_)) < 0 ? -1.0 : 1.0); olhar(a, d.normaliza()); } olhar(v, -dir); corteEspada(std::fabs(q) < PASSA + 0.07, 1.8);
		if (corta_ && vez <= n_)
		{
			vez = n_ + 1; const double g = angulo(n_); const V r = rumoDe(g), perp = lado * -std::sin(g) + CIMA * std::cos(g); const bool ultimo = n_ == CORTES - 1; petalas.push_back({ m - r * (LONGE + 1.5), m + r * (LONGE + 1.5), perp * (n_ % 2 ? 1.1 : -1.1) + dir * (n_ % 2 ? 0.8 : -0.8), 0, n_ * 1.7 });
			dano(ultimo ? 30 : 16); jogo.congelar(ultimo ? 0.1 : 0.045); tremor(ultimo ? 0.9 : 0.45); corte(v.meio(), n_ % 2 ? cor : CLARO, g, ultimo ? 9 : 6, 0.3); fogo(v.meio(), ultimo ? 2.4 : 1.3, 16); onda(v.meio(), CLARO, ultimo ? 9 : 4.5, 0.3); tocar("esp_corte"); tocar(n_ % 2 ? "katana" : "esp_forte"); tocar("fogo"); if (ultimo) { quadroForte(v.meio()); tocar("explosao"); tocar("fogao"); clarao(0.4); }
			if (n_ == 2) sofre("agonia");
		}
		const double yaw = mix(-0.75, 3.75, suave(k)), sobe = mix(-0.42, 0.34, suave(k)), longe_ = mix(13, 18.5, suave(k)); cam.pos = m + (dir * -std::cos(yaw) + lado * std::sin(yaw)) * (longe_ * std::cos(sobe)); cam.pos.y += longe_ * std::sin(sobe); cam.olha = m; cam.olha.rumo(a.pos, 0.14); cam.fov = 60; cam.k = 22; cam.rola = 9 * std::sin(t * 1.6); corta(t < 0.03); break;
	}
	case 3: // a flor se fecha num sol atrás do rival; em cima dele, a espada cresce
	{
		escurece(0.75 - 0.35 * suave(k)); v.pos = alto; olhar(v, dir); a.pos = soma(alto, dir, -1.5); a.pos.y += SOBRE; olhar(a, dir); a.aura = 0.7; corteEspada(false, 2); flor = 1 - suave(lim((t - 0.35) / 0.7)); solOnde = soma(alto, dir, 5) + CIMA; solRaio = 6; solNasce = suave(lim((t - 0.3) / 0.8)); lamina = 15 * suave(lim((t - 0.6) / 0.85)); tremor(0.15 + 0.35 * k);
		if (t >= 0.35 && !foi) { foi = true; tocar("explosao"); tocar("fogao"); clarao(0.45); onda(v.meio(), CLARO, 16, 0.6); }
		if (t >= 0.65 && !som) { som = true; tocar("katana"); tocar("fogao"); tocar("esp_saca"); }
		cam.pos = soma(soma(alto, dir, -12.5), lado, mix(-8, 2.5, suave(k))); cam.pos.y = alto.y - mix(6.5, 4, k); cam.olha = alto; cam.olha.y += 2 + 3.6 * suave(k); cam.fov = 66; cam.k = 20; cam.rola = 0; corta(t < 0.03); break;
	}
	case 4: // o rosto dele, com o sol embaixo e a lâmina acima
	{
		escurece(0.4); v.pos = alto; a.pos = soma(alto, dir, -1.5); a.pos.y += SOBRE; olhar(a, dir); a.aura = 0; lamina = 15; solNasce = 1; corteEspada(false, 2); tremor(0.12); const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; f.y = 0; f.normaliza();
		cam.pos = soma(soma(o, f, 1.05 - 0.16 * k), lado, 0.3 - 0.12 * k); cam.pos.y = o.y - 0.16; cam.olha = o; cam.olha.y -= 0.02; cam.fov = 32; cam.k = 60; corta(t < 0.05); break;
	}
	case 5: // desce com a espada na frente e leva o rival junto
	{
		constexpr double CHAO = 0.72; const int nn = t < CHAO ? 0 : 1; const bool troca = nn != ang; ang = nn; const double u = lim(t / 0.98), y = (alto.y + SOBRE) * (1 - std::pow(u, 1.7)); escurece(0.45); a.pos = soma(c, dir, -1.5); a.pos.y = std::fmax(0.0, y); olhar(a, dir); a.aura = 0.5; corteEspada(true, 2); lamina = 15; solNasce = 1 - 0.6 * k; tremor(0.35 + 0.4 * k);
		v.pos = alto; if (a.pos.y - 1.2 < alto.y) { v.pos.y = std::fmax(0.0, a.pos.y - 1.2); if (!bateu) { bateu = true; quadroForte(v.meio()); jogo.congelar(0.1); clarao(0.5); dano(40); corte(v.meio(), CLARO, 1.57, 10, 0.4); fogo(v.meio(), 3, 16); onda(v.meio(), CLARO, 12, 0.45); tocar("esp_forte"); tocar("esp_corte"); tocar("explosao"); sofre("agonia"); } fogo(v.meio(), 1.2, 3); } olhar(v, -dir);
		if (!nn) { cam.pos = soma(soma(a.pos, dir, -5.2), lado, 2.6); cam.pos.y = a.pos.y + 5.5; cam.olha = soma(a.pos, dir, 1.6); cam.olha.y = a.pos.y - 5; cam.fov = 74; cam.k = 40; cam.rola = -8; } // por cima do ombro dele, com o chão vindo
		else { cam.pos = soma(soma(c, dir, 11), lado, 5.5); cam.pos.y = 0.7; cam.olha = a.pos; cam.olha.y = std::fmax(1.5, a.pos.y); cam.fov = 70; cam.k = 60; cam.rola = 0; }
		corta(troca); break;
	}
	case 6: // o corte abre o chão de ponta a ponta, e o sol nasce atrás dele
	{
		constexpr double PERTO = 1.75; const int nn = t < PERTO ? 0 : 1; const bool troca = nn != ang; ang = nn; const double g = suave(lim(t / 0.5)), fecha = final ? 0 : suave(lim((t - 2.7) / 1.4)); a.pos = soma(c, dir, -1.7); a.pos.y = 0; olhar(a, dir); a.aura = 0.3 * (1 - fecha); corteEspada(false, mix(2, 0.6, lim(t / 3)));
		ruina.corte = 1.2 + 1.5 * g; ruina.fundo = 0.6 + 2.2 * g; ruina.piso = 0.8 + 0.7 * g; ruina.arranca = 0.8 * g; ruina.racha = 10 + 16 * lim(t); ruina.acende = 1; ruina.calor = 1; ruina.queima = 4 + 6 * g; ruina.queimado = g; brasa.forca = 0.9; if (fecha > 0) assenta(fecha);
		fenda = lim(t * 7) * (1 - 0.35 * lim(t - 1)) * (1 - fecha); v.pos = ate; v.pos.y = std::fmin(0.0, 0.1 - ruina.fundura()) + std::sin(lim(t / 0.9) * MEIA) * 5; if (t > 0.9 && !caiu) { caiu = true; tremor(0.4); tocar("pouso_forte"); }
		solRaio = 12; solOnde = soma(c, dir, -34); solOnde.y = mix(-13, 8, suave(lim((t - 0.5) / 2.2))); solNasce = lim(t * 3) * (1 - fecha); if (troca) solAntes = solOnde;
		if (fecha < 0.6) escurece(mix(0.7, 0.12, suave(lim((t - 0.6) / 2)))); else { luzPropria = false; ceuFecha(0.12 * (1 - fecha), relogio); } tremor(1 - lim(t / 1.6)); if (t < 1.4 && (tick -= dt) <= 0) { tick = 0.3; geiser(soma(c, dir, ale(3, 24)), ale(7, 12), 1.5, "#ff3a0a"); tocar("fogo"); }
		if (!nn) { const double s = suave(lim(t / PERTO)); cam.pos = soma(soma(c, dir, mix(22, 17, s)), lado, mix(15, 8.5, s)); cam.pos.y = mix(2.2, 8, s); cam.olha = no(soma(c, dir, 3), 3.4); cam.fov = 64; cam.k = 16; cam.rola = 0; }
		else { const double s = suave(lim((t - PERTO) / 2.4)); cam.pos = soma(soma(a.pos, dir, mix(5.4, 3.7, s)), lado, mix(-2.3, -1.0, s)); cam.pos.y = mix(0.5, 0.75, s); cam.olha = no(a.pos, 1.5); cam.olha.soma(lado, 0.35); cam.fov = 50; cam.k = 14; }
		corta(troca); break;
	}
	default: // a luta acabou: ele de frente, com o sol nas costas
	{
		escurece(0.12); a.aura = 0; constexpr double GUARDOU = GUARDA_ALVORADA + GUARDA_CLIQUE; if (t < GUARDOU) corteEspada(false, 0.6 - 0.3 * lim(t)); brasa.forca = 0.6 + 0.05 * std::sin(t * 9); fenda = 0.6; solNasce = 1; solOnde = soma(c, dir, -34); solOnde.y = 8 + 1.5 * suave(lim(t / 8)); matou = true; v.vida = 0;
		if (t >= GUARDOU && !som) { som = true; tocar("clique"); } if ((tick -= dt) <= 0) { tick = t < 5 ? 1.3 : 4; tocar("fogo"); }
		filma(a.pos, 3.5 - 0.7 * suave(lim(t / 6)), -0.8, 0.95, 1.28, 46, 40, t < 0.03); cam.olha.soma(lado, 0.35); encerramento(3.2); break;
	}
	}
}
}
