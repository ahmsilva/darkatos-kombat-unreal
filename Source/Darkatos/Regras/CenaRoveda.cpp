// Os dois Ultimates do Roveda. Não vieram do original.
// Sepulcro de Ferro: sem encostar a mão, ele ergue o rival em tiras de ferro, fecha em volta dele uma esfera de chapas arrancadas do chão, crava nela doze lanças e fecha o punho: a esfera é esmagada e despenca.
// Agulha do Mundo, de capacete: o ferro da terra sobe derretido, junta-se no céu numa agulha de vinte e seis metros, esfria e cai; onde ela bate, o chão inteiro floresce em pontas de ferro.
// Quem desenha o ferro é o DKMetal.cpp, pelo estado em Cena::ferro; as poses são cena_sepulcro e cena_agulha, em Content/Dados/movimentos.json, e contam com as durações de cada trecho.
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
const char* const ACO = "#d9ccec"; const char* const TERRA = "#a98663"; const char* const QUENTE = "#ff5a1e";
constexpr double MEIO = 0.95, CASCA = 2.3, AMASSADA = 1.12; // do pé ao meio do rival; o raio da esfera fechada e o dela esmagada
constexpr double PRIMEIRA = 0.75, ENTRE = 0.1; // quando a primeira lança entra, e de quanto em quanto tempo as outras
constexpr double FECHA = 0.85, QUEDA = 0.5; // quando o punho termina de fechar; quanto a esfera leva para cair
constexpr double ALTURA = 30; // a ponta da agulha, antes de cair
}

/* ---------- Sepulcro de Ferro ---------- */
void Cena::iniSepulcro()
{
	const std::string& cor = a.cfg.corRaio;
	if (final && i == 1) { passoF = 0; som = false; tocar("vento"); return; }
	switch (final ? 5 : i)
	{
	case 0: // um gesto, e o rival sai do chão
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(34); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 12); limparPerto(soma(a1, dir, 9), 14); alto = no(soma(a1, dir, 8), 5.4); ferro = ferroAntes = Ferro(); ferro.ativo = true; ferro.pe = no(alto, 0); ferro.c = v.meio(); ferro.raio = CASCA; ang = -1; foi = som = false; vez = 0;
		onda(v.meio(), ACO, 6, 0.35); onda(v.meio(), cor, 3, 0.25); dano(30); jogo.congelar(0.13); tremor(0.8); tocar("metal_solta"); tocar("punho_forte"); tocar("metal_campo_sobe"); break;
	case 1: corta(); foi = false; tocar("metal_arranca"); tocar("estrondo"); tremor(0.9); pedra(ferro.pe, 30, 1.8, 15); poRasteiro(ferro.pe, 11, 1.3); marcar(ferro.pe, 5); detritos(ferro.pe, ferro.pe, TERRA, 0.9, 10); break;
	case 2: corta(); vez = 0; tocar("metal_monta"); tocar("metal_chama"); break;
	case 3: corta(); foi = false; jogo.saida.abafar(0.9); tocar("metal_range"); break;
	case 4: corta(); foi = false; break;
	case 5: corta(); ang = -1; foi = som = false; tocar("dash"); ferro.casca = ferro.aperta = 1; ferro.raio = AMASSADA; ferro.crava = ferro.lancas = 0; ferro.prende = 0; break;
	default: break;
	}
}
void Cena::passoSepulcro(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio; const V c = no(alto, 0); ferro.giro += dt * mix(1.5, 0.25, ferro.casca);
	switch (final ? 5 + i : i)
	{
	case 0: // o rival sobe preso; ele só ergue a mão
	{
		const int nn = t < 0.95 ? 0 : 1; const bool troca = nn != ang; ang = nn; const double u = lim(t / 1.7), s = 1 - std::pow(1 - u, 2.4); v.pos = p0 + (alto - p0) * s; a.pos = a1; olhar(a, dir); olhar(v, -dir); a.aura = 0.4; ferro.c = v.pos + CIMA * MEIO; ferro.prende = suave(lim((t - 0.15) / 0.8)); escurece(0.3 * suave(k)); if (t >= 0.2 && !foi) { foi = true; tocar("metal_prende"); pedra(ferro.pe, 10, 0.8, 7); }
		if (!nn) { cam.pos = soma(soma(a1, dir, 2.6 - 0.5 * t), lado, -1.5); cam.pos.y = 0.55; cam.olha = no(a1, 1.35); cam.olha.soma(lado, 0.25); cam.fov = 50; cam.k = 26; cam.rola = 5; } // ele, de baixo, com a mão subindo
		else { const double q = lim((t - 0.95) / 1.05); cam.pos = soma(soma(a1, dir, -3.0 + 0.5 * q), lado, 1.7); cam.pos.y = 1.0; cam.olha = a.meio(); cam.olha.rumo(ferro.c, 0.62); cam.fov = 58; cam.k = 22; cam.rola = -4; }
		corta(troca); break;
	}
	case 1: // o chão se abre em chapas; elas giram em volta dele e vão se encaixando até a esfera fechar
	{
		escurece(0.3 + 0.25 * k); a.pos = a1; a.pos.y = 0.9 * suave(k); olhar(a, dir); a.aura = 0.6; v.pos = alto; v.pos.y += 0.12 * std::sin(t * 7); ferro.c = alto + CIMA * MEIO; ferro.sobe = lim(t / 1.15); const double era = ferro.casca; ferro.casca = suave(lim((t - 0.85) / 1.45)); tremor(0.14 + 0.16 * k); tocar("metal_gira");
		if (std::floor(era * 7) != std::floor(ferro.casca * 7)) { tocar("metal_encaixa"); tremor(0.35); } if (ferro.casca >= 1 && !foi) { foi = true; tocar("metal_tranca"); tremor(0.7); onda(ferro.c, ACO, 6, 0.3); }
		if (!foi && t > 0.9 && vez == 0) { vez = 1; sofre("agonia"); }
		const double g = mix(-0.9, 0.75, suave(k)), d = mix(7.2, 9.4, k); cam.pos = ferro.c + (dir * -std::cos(g) + lado * std::sin(g)) * d; cam.pos.y = mix(0.6, 4.2, suave(k)); cam.olha = ferro.c; cam.olha.y -= 0.7 * (1 - k); cam.fov = 58; cam.k = 22; cam.rola = mix(-7, 3, k); corta(t < 0.03); break;
	}
	case 2: // doze lanças se montam em volta e entram, uma a uma
	{
		escurece(0.55); a.pos = a1; a.pos.y = 0.9; olhar(a, dir); a.aura = 0.6; v.pos = alto; ferro.c = alto + CIMA * MEIO; ferro.casca = 1; ferro.lancas = suave(lim(t / 0.6)); ferro.crava = std::fmax(0.0, (t - PRIMEIRA) / ENTRE); const int entrou = std::min(static_cast<int>(LANCAS), static_cast<int>(std::floor(ferro.crava)));
		while (vez < entrou) { vez++; const bool ultima = vez == LANCAS; dano(ultima ? 16 : 8); tocar(vez % 3 == 1 || ultima ? "metal_crava" : "metal_fura"); tremor(ultima ? 0.9 : 0.4); jogo.congelar(ultima ? 0.09 : 0.02); onda(ferro.c, ACO, ultima ? 7 : 3.4, 0.2); if (vez == 4 || ultima) sofre("agonia"); }
		const double g = mix(2.5, 1.35, suave(k)); cam.pos = ferro.c + (dir * -std::cos(g) + lado * std::sin(g)) * mix(9.5, 7.6, k); cam.pos.y = mix(2.0, 6.6, suave(k)); cam.olha = ferro.c; cam.fov = 60; cam.k = 24; cam.rola = 8 * (1 - k); corta(t < 0.03); break;
	}
	case 3: // o rosto dele, e a mão aberta que começa a fechar
	{
		escurece(0.5); a.pos = a1; a.pos.y = 0.9; olhar(a, dir); a.aura = 0; v.pos = alto; ferro.c = alto + CIMA * MEIO; ferro.lancas = 1; ferro.crava = LANCAS; tremor(0.08 + 0.1 * k); const V o = a.corpo->rosto(0);
		cam.pos = soma(soma(o, dir, 1.35 - 0.2 * k), lado, -0.42 + 0.1 * k); cam.pos.y = o.y - 0.12; cam.olha = o; cam.olha.soma(lado, 0.1); cam.olha.y -= 0.05; cam.fov = 34; cam.k = 60; cam.rola = 0; corta(t < 0.05); break;
	}
	case 4: // o punho fecha, e a esfera é esmagada com ele dentro
	{
		const double q = lim(t / FECHA); escurece(0.5 - 0.1 * k); a.pos = a1; a.pos.y = 0.9; olhar(a, dir); a.aura = 0.7; v.pos = alto; ferro.c = alto + CIMA * MEIO; ferro.aperta = foi ? 1 : 0.55 * q * q; ferro.raio = mix(CASCA, AMASSADA, ferro.aperta); ferro.lancas = 1; ferro.crava = LANCAS; tremor(0.2 + 0.4 * q);
		if (t >= FECHA && !foi) { foi = true; ferro.aperta = 1; ferro.raio = AMASSADA; quadroForte(ferro.c); clarao(0.5); jogo.congelar(0.13); dano(45); onda(ferro.c, ACO, 15, 0.5); onda(ferro.c, cor, 8, 0.35); tocar("metal_esmaga"); tocar("estrondo"); tremor(1.3); sofre("agonia"); }
		const double g = -0.35 + 0.18 * k; cam.pos = ferro.c + (dir * -std::cos(g) + lado * std::sin(g)) * (foi ? 8.2 : mix(7.4, 5.6, suave(q))); cam.pos.y = ferro.c.y - 1.5; cam.olha = ferro.c; cam.fov = foi ? 60 : 52; cam.k = foi ? 18 : 24; cam.rola = -6; corta(t < 0.03); break;
	}
	case 5: // despenca, racha o chão e se abre
	{
		const int nn = t < 1.65 ? 0 : 1; const bool troca = nn != ang; ang = nn; const double u = lim(t / QUEDA), cai = u * u, fecha = suave(lim((t - 2.2) / 0.8)); const V bola = no(alto, AMASSADA * 0.82); ferro.c = alto + CIMA * MEIO; ferro.c.y = mix(ferro.c.y, bola.y, cai); v.pos = no(alto, std::fmax(0.0, ferro.c.y - MEIO)); olhar(v, -dir); a.pos = a1; a.pos.y = 0.9 * (1 - suave(lim((t - 0.9) / 0.7))); olhar(a, dir); a.aura = 0.3 * (1 - lim(t));
		if (u >= 1 && !foi)
		{
			foi = true; arremata(); quadroForte(ferro.c); clarao(0.9); jogo.congelar(0.13); tremor(1.5); for (const char* s : { "metal_desaba", "estrondo", "explosao" }) tocar(s); onda(no(c, 0.4), ACO, 26, 0.8); onda(no(c, 0.6), cor, 14, 0.5); pedra(c, 40, 2.1, 20); detritos(c, c, TERRA, 1.3, 14); marcar(c, 7); poRasteiro(c, 18, 1.7); po(c, 6); quebrarPerto(16); if (jogo.praca) { jogo.soprarVidros(no(c, 3), 30); jogo.soprarCarros(c, 16, 24, nullptr); }
		}
		if (t > 1.1 && !som) { som = true; tocar("metal_abre"); tocar("metal_desaba"); } ferro.abre = lim((t - 1.1) / 1.0); // as chapas se soltam e tombam em volta dele
		if (final) escurece(mix(0.4, 0.2, k)); else if (fecha < 0.6) escurece(0.4 * (1 - fecha)); else { luzPropria = false; ceuFecha(0.1 * (1 - fecha), relogio); } if (!final) ferro.some = fecha;
		if (!nn) { cam.pos = soma(soma(c, dir, 9.5), lado, 6.5); cam.pos.y = 1.1; cam.olha = no(c, mix(4.6, 1.5, cai)); cam.fov = 62; cam.k = 26; cam.rola = 4; }
		else { const double s = suave(lim((t - 1.65) / 1.3)); cam.pos = soma(soma(a1, dir, mix(3.6, 2.9, s)), lado, mix(-1.5, -0.9, s)); cam.pos.y = mix(0.7, 0.95, s); cam.olha = no(a1, 1.4); cam.olha.soma(lado, 0.25); cam.fov = 46; cam.k = 14; cam.rola = 0; }
		corta(troca); break;
	}
	default: // a luta acabou: ele de frente, com o ferro parado no ar em volta
	{
		escurece(0.2); a.pos = a1; olhar(a, dir); a.aura = 0; matou = true; v.vida = 0; ferro.paira = suave(lim(t / 1.6)); ferro.pe = a1; if (!som) { som = true; tocar("metal_campo_sobe"); } a.pos.y = 0.5 * suave(lim((t - 0.4) / 1.8)) + 0.05 * std::sin(t * 1.3) * lim(t / 2);
		filma(no(a1, 0), 3.4 - 0.6 * suave(lim(t / 6)), -0.8, 1.05, 1.5, 46, 40, t < 0.03); cam.olha.soma(lado, 0.3); encerramento(3.0); break;
	}
	}
}

/* ---------- Agulha do Mundo ---------- */
void Cena::iniAgulha()
{
	const std::string& cor = a.cfg.corRaio;
	if (final && i == 1) { passoF = 0; som = false; tocar("vento"); return; }
	switch (final ? 5 : i)
	{
	case 0: // ele afasta o rival sem tocar nele, e a terra racha
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(34); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 12); limparPerto(soma(a1, dir, 12), 18); alto = no(soma(a1, dir, 12), 0); ferro = ferroAntes = Ferro(); ferro.ativo = true; ferro.grande = true; ferro.pe = alto; ferro.c = alto; ferro.comp = 26; ferro.grossa = 3.1; ferro.ponta = no(alto, ALTURA); ang = -1; foi = caiu = false;
		onda(v.meio(), ACO, 8, 0.4); dano(35); jogo.congelar(0.13); tremor(1); tocar("metal_solta"); tocar("punho_forte"); tocar("metal_campo_sobe"); brasa.cor = QUENTE; brasa.onde = alto; break;
	case 1: corta(); tick = 0; foi = false; tocar("metal_arranca"); tocar("tremor"); tocar("metal_funde"); pedra(alto, 24, 1.6, 15); poRasteiro(alto, 14, 1.4); break;
	case 2: corta(); vez = 0; tocar("metal_espinho"); tocar("metal_prende"); tremor(0.8); pedra(alto, 14, 1.1, 9); break;
	case 3: corta(); jogo.saida.abafar(1.1); tocar("metal_olhos"); break;
	case 4: corta(); tocar("dash"); tocar("sonico"); tocar("metal_bloco"); break;
	case 5:
	{
		corta(); ang = -1; som = caiu = false; tick = 0.3; quebrarPerto(24); arremata(); abre(soma(alto, dir, -2), soma(alto, dir, 2), QUENTE, 10); de = v.pos; ate = soma(alto, dir, 10.5); limparPerto(ate, 4); ferro.prende = 0;
		quadroForte(no(alto, 1)); clarao(1.1); jogo.congelar(0.15); jogo.tremor = 1.5; for (const char* s : { "metal_agulha", "estrondo", "explosao", "metal_desaba" }) tocar(s); onda(no(alto, 0.4), ACO, 44, 1.0); onda(no(alto, 0.6), cor, 24, 0.7); pedra(alto, 50, 2.5, 24); detritos(alto, soma(alto, dir, 10), TERRA, 1.6, 16); poRasteiro(alto, 26, 2); marcar(alto, 8); if (jogo.praca) { jogo.soprarVidros(no(alto, 4), 45); jogo.soprarCarros(alto, 22, 30, nullptr); } break;
	}
	default: break;
	}
}
void Cena::passoAgulha(double k, double dt)
{
	const V c = no(alto, 0); ferro.giro += dt * 0.8;
	switch (final ? 5 + i : i)
	{
	case 0: // o rival desliza para longe; ele sai do chão de braços abertos
	{
		const double u = lim(t / 0.9), s = 1 - std::pow(1 - u, 2.6); v.pos = p0 + (alto - p0) * s; v.pos.y = std::sin(u * 3.14159) * 1.1; a.pos = a1; a.pos.y = 2.2 * suave(k); olhar(a, dir); olhar(v, -dir); a.aura = 0.5; escurece(0.35 * suave(k)); tremor(0.15 + 0.3 * k); ferro.sobe = 0.35 * k; if (u >= 1 && !caiu) { caiu = true; tocar("pouso_forte"); poRasteiro(alto, 5, 0.8); }
		cam.pos = soma(soma(a1, dir, 4.4 - 0.6 * k), lado, 1.8 - 0.5 * k); cam.pos.y = 0.5; cam.olha = a.pos; cam.olha.y += 1.15; cam.fov = 56; cam.k = 20; cam.rola = -5; corta(t < 0.03); break;
	}
	case 1: // de trás do rival, olhando para cima: o ferro da terra sobe em brasa e vai tomando a forma da agulha
	{
		escurece(0.35 + 0.4 * suave(k)); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.7; v.pos = alto; olhar(v, -dir); ferro.sobe = 0.35 + 0.65 * lim(t / 1.4); ferro.agulha = suave(lim((t - 0.25) / 2.2)); ferro.quente = 1 - 0.55 * suave(lim((t - 1.6) / 1.2)); brasa.forca = 0.55 * lim(t) * (1 - 0.4 * k); tremor(0.2 + 0.25 * k); tocar("metal_gira");
		if ((tick -= dt) <= 0) { tick = 0.28; const double g = ale(0, 6.28), d = ale(5, 12); const V p = c + dir * (std::cos(g) * d) + lado * (std::sin(g) * d); pedra(p, 5, 0.9, 9); poRasteiro(p, 3.5, 0.9); }
		if (t > 2.35 && !foi) { foi = true; tocar("metal_tranca"); onda(no(alto, ALTURA + 10), ACO, 20, 0.5); tremor(0.8); }
		const double s = suave(k); cam.pos = soma(soma(c, dir, mix(5.5, 11, s)), lado, mix(2.2, 6.5, s)); cam.pos.y = mix(0.8, 0.55, s); cam.olha = no(c, mix(2.5, 21, suave(lim((t - 0.3) / 1.9)))); cam.olha.soma(dir, -2); cam.fov = mix(58, 72, s); cam.k = 18; cam.rola = 6 * (1 - s); corta(t < 0.03); break;
	}
	case 2: // pontas de ferro fecham em volta do rival: não há para onde correr
	{
		escurece(0.75); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.6; v.pos = alto; olhar(v, -dir); ferro.sobe = ferro.agulha = 1; ferro.quente = 0.45 - 0.15 * k; ferro.prende = suave(lim(t / 0.35)); tremor(0.15); if (t > 0.35 && vez == 0) { vez = 1; dano(25); tremor(0.6); sofre("agonia"); }
		cam.pos = soma(soma(c, dir, -3.9 + 0.5 * k), lado, -2.0 + 0.5 * k); cam.pos.y = 0.45; cam.olha = no(c, 1.55 + 1.3 * suave(lim((t - 0.6) / 0.9))); cam.fov = 60; cam.k = 22; cam.rola = -6; corta(t < 0.03); break;
	}
	case 3: // o capacete, e os olhos dentro dele
	{
		escurece(0.55); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0; v.pos = alto; olhar(v, -dir); ferro.quente = 0.3; tremor(0.1 + 0.15 * k); const V o = a.corpo->rosto(0);
		cam.pos = soma(soma(o, dir, 1.3 - 0.35 * suave(k)), lado, 0.34 - 0.2 * k); cam.pos.y = o.y - 0.16; cam.olha = o; cam.fov = 33; cam.k = 60; cam.rola = 0; corta(t < 0.05); break;
	}
	case 4: // a agulha cai, e a câmera cai com ela
	{
		const double u = lim(t / 0.96), y = mix(ALTURA, 0.6, std::pow(u, 2.1)); escurece(0.6); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.6; v.pos = alto; olhar(v, -dir); ferro.ponta = no(alto, y); ferro.quente = 0.3 + 0.7 * u * u; ferro.prende = 1; tremor(0.3 + 0.6 * k); onda(no(alto, y + 2), ACO, 5, 0.12);
		cam.pos = soma(soma(c, dir, 6.2), lado, 4.6); cam.pos.y = std::fmax(1.2, y + 6.5 - 5.0 * u); cam.olha = no(c, std::fmax(0.9, y - 3.5 + 2.2 * u)); cam.fov = 72; cam.k = 60; cam.rola = 9 * (1 - u); corta(t < 0.03); break;
	}
	case 5: // ela entra no chão, e em volta tudo floresce em ferro
	{
		const int nn = t < 2.35 ? 0 : 1; const bool troca = nn != ang; ang = nn; const double g = suave(lim(t / 0.5)), fecha = final ? 0 : suave(lim((t - 2.7) / 1.1)), u = lim(t / 1.0); ferro.ponta = no(alto, -5.5 * g); ferro.quente = std::fmax(0.0, 1 - t * 0.45); ferro.flor = lim((t - 0.05) / 0.55); ferro.florRaio = 10; ferro.florOnde = c; ferro.some = fecha;
		ruina.corte = 1.3 + 2.4 * g; ruina.fundo = 0.6 + 1.8 * g; ruina.piso = 1.2 + 1.2 * g; ruina.arranca = 0.8 * g; ruina.racha = 8 + 15 * lim(t); ruina.acende = 0.8; ruina.calor = std::fmax(0.15, 1 - 0.35 * t); ruina.queima = 3 + 4 * g; ruina.queimado = g; brasa.forca = 0.8 * std::fmax(0.25, 1 - 0.3 * t); if (fecha > 0) assenta(fecha);
		v.pos = de + (ate - de) * u; v.pos.y = std::sin(u * 3.14159) * 5.5; olhar(v, -dir); if (u >= 1 && !caiu) { caiu = true; tocar("pouso_forte"); poRasteiro(ate, 5, 0.8); tremor(0.4); }
		a.pos = a1; a.pos.y = mix(2.2, final ? 2.2 : 0, fecha); olhar(a, dir); a.aura = 0.3 * (1 - fecha); tremor(1.1 - lim(t / 1.8)); if (t > 0.05 && !som) { som = true; tocar("metal_espinho"); }
		if (t < 1.3 && (tick -= dt) <= 0) { tick = 0.3; const double q = ale(0, 6.28), d = ale(4, 11); pedra(c + dir * (std::cos(q) * d) + lado * (std::sin(q) * d), 8, 1.3, 13); }
		if (fecha < 0.6) escurece(mix(0.6, 0.2, suave(lim((t - 0.5) / 2)))); else { luzPropria = false; ceuFecha(0.12 * (1 - fecha), relogio); }
		if (!nn) { const double s = suave(lim(t / 2.35)); cam.pos = soma(soma(c, dir, mix(21, 17, s)), lado, mix(-15, -19, s)); cam.pos.y = mix(2.4, 7.5, s); cam.olha = no(c, mix(7, 8.5, s)); cam.fov = 66; cam.k = 16; cam.rola = 0; }
		else { const double s = suave(lim((t - 2.35) / 1.4)); cam.pos = soma(soma(a1, dir, mix(4.0, 3.2, s)), lado, mix(1.6, 1.0, s)); cam.pos.y = a.pos.y + mix(0.4, 0.8, s); cam.olha = a.pos; cam.olha.y += 1.4; cam.olha.soma(lado, -0.3); cam.fov = 48; cam.k = 20; cam.rola = 0; }
		corta(troca); break;
	}
	default: // a luta acabou: ele no ar, de costas para a agulha fincada
	{
		escurece(0.2); a.pos = a1; a.pos.y = 2.2 + 0.07 * std::sin(t * 1.3); olhar(a, dir * -1.0); a.aura = 0; matou = true; v.vida = 0; ferro.flor = 1; ferro.paira = suave(lim(t / 1.6)); ferro.pe = a1; ferro.quente = 0; brasa.forca = 0.25 + 0.04 * std::sin(t * 7); if (!som) { som = true; tocar("metal_campo_sobe"); }
		const double s = suave(lim(t / 6)); cam.pos = soma(soma(a1, dir, -4.6 + 0.9 * s), lado, 1.1); cam.pos.y = a.pos.y + 0.35; cam.olha = a.pos; cam.olha.y += 1.45; cam.olha.soma(lado, -0.3); cam.fov = 52; cam.k = 40; cam.rola = 0; corta(t < 0.03); encerramento(3.0); break; // por trás dele, a agulha e a flor de ferro
	}
	}
}
}
