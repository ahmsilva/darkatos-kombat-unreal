// Os dois Ultimates do Roveda. Não vieram do original.
// Sepulcro de Ferro: sem encostar a mão, ele ergue o rival em tiras de ferro, fecha em volta dele uma esfera de chapas arrancadas do chão, atravessa a esfera e ele com doze lanças e fecha o punho: a esfera é esmagada com elas dentro. Só quando ele abre a mão ela despenca, ainda com as lanças.
// Agulha do Mundo, de capacete: ele abre um poço até o ferro derretido do fundo da Terra, que sobe em veios, junta-se no céu numa agulha de vinte e seis metros, esfria de cima para baixo, vira aço e cai; onde ela bate, o chão inteiro floresce em pontas de ferro.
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
const char* const ACO = "#d9ccec"; const char* const TERRA = "#a98663"; const char* const QUENTE = "#ff3a0a"; /* a da lava: com mais verde que isso o chão aberto a toma por energia e clareia as rachas para branco (DKRuina::Aplicar) */
constexpr double MEIO = 0.95, CASCA = 2.3, AMASSADA = 1.12; // do pé ao meio do rival; o raio da esfera fechada e o dela esmagada
constexpr double PRIMEIRA = 0.7, ENTRE = 0.15; // quando a primeira lança entra, e de quanto em quanto tempo as outras
constexpr double FECHA = 0.85, LARGA = 0.72, QUEDA = 0.55; // quando o punho termina de fechar; quando a mão se abre, no trecho seguinte; e quanto a esfera leva para cair
constexpr double POCO = 5.6, ABRIU = 2.1, SUBIU = 4.3, VIRA = 3.1; // a que distância dele o poço se abre; os cortes de quando o ferro sobe e de quando a agulha esfria; e a hora em que, no fim, ele vira as costas para ela
constexpr double ALTURA = 30; // a ponta da agulha, antes de cair
}

/* ---------- Sepulcro de Ferro ---------- */
void Cena::iniSepulcro()
{
	const std::string& cor = a.cfg.corRaio;
	if (final && i == 1) { passoF = 0; tocar("vento"); return; } // segue a mesma tomada
	switch (final ? 5 : i)
	{
	case 0: // um gesto, e o rival sai do chão
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(34); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 12); limparPerto(soma(a1, dir, 9), 14); alto = no(soma(a1, dir, 8), 5.4); ferro = ferroAntes = Ferro(); ferro.ativo = true; ferro.pe = no(alto, 0); ferro.c = v.meio(); ferro.raio = CASCA; ang = -1; foi = som = false; vez = 0;
		onda(v.meio(), ACO, 6, 0.35); onda(v.meio(), cor, 3, 0.25); dano(30); jogo.congelar(0.13); tremor(0.8); tocar("metal_solta"); tocar("punho_forte"); tocar("metal_campo_sobe"); break;
	case 1: corta(); foi = false; tocar("metal_arranca"); tocar("estrondo"); tremor(0.9); pedra(ferro.pe, 30, 1.8, 15); poRasteiro(ferro.pe, 11, 1.3); marcar(ferro.pe, 5); detritos(ferro.pe, ferro.pe, TERRA, 0.9, 10); break;
	case 2: corta(); vez = 0; foi = false; tocar("metal_monta"); tocar("metal_chama"); break;
	case 3: corta(); foi = false; jogo.saida.abafar(0.9); tocar("metal_range"); break;
	case 4: corta(); foi = false; break;
	case 5: corta(); ang = -1; foi = som = false; ferro.casca = ferro.aperta = ferro.lancas = ferro.prende = 1; ferro.raio = AMASSADA; ferro.crava = LANCAS; break;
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
	case 2: // doze lanças se montam em volta e entram, uma a uma, pelas frestas da esfera fechada, até sair do outro lado
	{
		escurece(0.55); a.pos = a1; a.pos.y = 0.9; olhar(a, dir); a.aura = 0.6; v.pos = alto; olhar(v, -dir); ferro.c = alto + CIMA * MEIO; ferro.casca = 1; ferro.lancas = suave(lim(t / 0.6)); ferro.crava = std::fmax(0.0, (t - PRIMEIRA) / ENTRE); const int entrou = std::min(static_cast<int>(LANCAS), static_cast<int>(std::floor(ferro.crava + 0.35)));
		while (vez < entrou) { vez++; const bool ultima = vez == LANCAS; dano(ultima ? 16 : 8); tocar(vez % 3 == 1 || ultima ? "metal_crava" : "metal_fura"); tremor(ultima ? 0.9 : 0.4); jogo.congelar(ultima ? 0.09 : 0.02); onda(ferro.c, ACO, ultima ? 7 : 3.4, 0.2); if (vez == 4 || ultima) sofre("agonia"); }
		const double g = mix(1.25, 0.62, suave(k)); cam.pos = ferro.c + (dir * -std::cos(g) + lado * std::sin(g)) * mix(9.4, 8.2, suave(k)); cam.pos.y = mix(5.2, 6.9, suave(k)); cam.olha = ferro.c; cam.fov = 50; cam.k = 24; cam.rola = 6 * (1 - k); corta(t < 0.03); break;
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
	case 5: case 6: // a esfera fica no ar enquanto ele a segura; ele abre a mão e só então ela cai, com as lanças cravadas. Depois da batida é uma tomada só, que sai dela e chega nele. Quando decide a luta, o 6 é a continuação do 5: as contas são pelo tempo somado, sem emenda
	{
		const bool fica = final && i == 1; const double T = fica ? t + dura(0) : t, u = lim((T - LARGA) / QUEDA), cai = u * u, abriu = final ? 0 : lim((T - 1.95) / 1.0), fecha = final ? 0 : suave(lim((T - 4.3) / 0.8)); const int nn = T < LARGA + QUEDA ? 0 : 1; const bool troca = nn != ang; ang = nn;
		ferro.c = alto + CIMA * MEIO; ferro.c.y = mix(ferro.c.y, AMASSADA * 0.82, cai); v.pos = no(alto, std::fmax(0.0, ferro.c.y - MEIO)); olhar(v, -dir); a.pos = a1; a.pos.y = final ? 0.9 + 0.35 * suave(lim((T - 2.2) / 3.5)) + 0.05 * std::sin((T - 2.2) * 1.3) * lim((T - 2.2) / 2) : 0.9 * (1 - suave(lim((T - 3.7) / 1.1))); olhar(a, dir); a.aura = 0.4 * (1 - lim((T - LARGA) / 0.8));
		if (T < LARGA) tremor(0.06); if (T >= LARGA && !som) { som = true; tocar("metal_solta"); }
		if (u >= 1 && !foi)
		{
			foi = true; arremata(); quadroForte(ferro.c); clarao(0.7); jogo.congelar(0.13); tremor(1.5); for (const char* s : { "metal_desaba", "estrondo", "explosao" }) tocar(s); onda(no(c, 0.4), ACO, 26, 0.8); onda(no(c, 0.6), cor, 14, 0.5); pedra(c, 40, 2.1, 20); detritos(c, c, TERRA, 1.3, 14); marcar(c, 7); poRasteiro(c, 18, 1.7); po(c, 6); quebrarPerto(16); if (jogo.praca) { jogo.soprarVidros(no(c, 3), 30); jogo.soprarCarros(c, 16, 24, nullptr); }
		}
		if (abriu > 0 && vez != 77) { vez = 77; tocar("metal_abre"); tocar("metal_desaba"); } ferro.abre = abriu; ferro.some = fecha; // a luta continua: as chapas e as lanças se soltam e tombam em volta dele
		if (fecha < 0.6) escurece(mix(0.4, 0.2, lim(T / 3.2)) * (1 - fecha)); else { luzPropria = false; ceuFecha(0.1 * (1 - fecha), relogio); }
		if (!nn) { cam.pos = soma(soma(a1, dir, -2.5 + 0.25 * T), lado, 1.5); cam.pos.y = 1.75; cam.olha = a.meio(); cam.olha.y += 0.5; cam.olha.rumo(no(alto, mix(alto.y + MEIO, 2.4, cai)), 0.5); cam.fov = 60; cam.k = 20; cam.rola = -3; } // por trás dele: a mão que segura e, lá na frente, a esfera
		else
		{
			const double s = suave(lim((T - (final ? 2.3 : 3.4)) / (final ? 2.9 : 1.9))), r = 1 - s, leve = 0.5 * lim((T - 1.27) / 6); const V De = soma(soma(a1, dir, 14.2 - leve), lado, 5.4), Por = soma(soma(a1, dir, 8.6), lado, 8.2), Ate = soma(soma(a1, dir, 2.9 - leve), lado, 0.75);
			cam.pos = De * (r * r) + Por * (2 * r * s) + Ate * (s * s); cam.pos.y = mix(1.1, a.pos.y + 0.42, s); cam.olha = no(c, 1.5); cam.olha.rumo(soma(no(a1, a.pos.y + 1.36), lado, 0.12), suave(lim(s * 1.25))); cam.fov = mix(58, 46, s); cam.k = 22; cam.rola = 3 * r;
		}
		corta(troca); if (!fica) break;
		matou = true; v.vida = 0; ferro.paira = suave(lim((T - 4.4) / 2.2)); if (passoF == 0 && t > 0.6 && vez != 78) { vez = 78; tocar("metal_campo_sobe"); } encerramento(2.8); break;
	}
	default: break;
	}
}

/* ---------- Agulha do Mundo ---------- */
void Cena::iniAgulha()
{
	const std::string& cor = a.cfg.corRaio;
	if (final && i == 1) { passoF = 0; tocar("vento"); return; }
	switch (final ? 5 : i)
	{
	case 0: // ele afasta o rival sem tocar nele, e a terra racha
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(34); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 12); limparPerto(soma(a1, dir, 12), 18); alto = no(soma(a1, dir, 12), 0); ferro = ferroAntes = Ferro(); ferro.ativo = true; ferro.grande = true; ferro.pe = alto; ferro.c = alto; ferro.comp = 26; ferro.grossa = 3.1; ferro.ponta = no(alto, ALTURA); ferro.boca = no(soma(a1, dir, POCO), 0); ang = -1; foi = caiu = false;
		onda(v.meio(), ACO, 8, 0.4); dano(35); jogo.congelar(0.13); tremor(1); tocar("metal_solta"); tocar("punho_forte"); tocar("metal_campo_sobe"); brasa.cor = QUENTE; brasa.onde = ferro.boca; break;
	case 1: // a terra se abre entre os dois
		corta(); abre(ferro.boca, ferro.boca, QUENTE, 9); tick = 0; ang = -1; foi = som = false; for (const char* s : { "metal_arranca", "tremor", "estrondo" }) tocar(s); tremor(1); pedra(ferro.boca, 30, 1.6, 13); detritos(ferro.boca, ferro.boca, TERRA, 0.9, 12); poRasteiro(ferro.boca, 10, 1.4); break;
	case 2: corta(); vez = 0; tocar("metal_espinho"); tocar("metal_prende"); tremor(0.8); pedra(alto, 14, 1.1, 9); ferro.veio = ferro.seca = 1; break;
	case 3: corta(); jogo.saida.abafar(1.1); tocar("metal_olhos"); break;
	case 4: corta(); tocar("dash"); tocar("sonico"); tocar("metal_bloco"); break;
	case 5:
	{
		corta(); ang = -1; som = caiu = foi = false; tick = 0.3; assenta(1); /* o poço esfria e fica no chão */ quebrarPerto(24); arremata(); abre(soma(alto, dir, -2), soma(alto, dir, 2), QUENTE, 10); de = v.pos; ate = soma(alto, dir, 10.5); limparPerto(ate, 4); ferro.prende = 0;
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
		const double u = lim(t / 0.9), s = 1 - std::pow(1 - u, 2.6); v.pos = p0 + (alto - p0) * s; v.pos.y = std::sin(u * 3.14159) * 1.1; a.pos = a1; a.pos.y = 2.2 * suave(k); olhar(a, dir); olhar(v, -dir); a.aura = 0.5; escurece(0.35 * suave(k)); tremor(0.15 + 0.3 * k); if (u >= 1 && !caiu) { caiu = true; tocar("pouso_forte"); poRasteiro(alto, 5, 0.8); }
		cam.pos = soma(soma(a1, dir, 4.4 - 0.6 * k), lado, 1.8 - 0.5 * k); cam.pos.y = 0.5; cam.olha = a.pos; cam.olha.y += 1.15; cam.fov = 56; cam.k = 20; cam.rola = -5; corta(t < 0.03); break;
	}
	case 1: // o poço até o ferro derretido; ele subindo em veios; e, no céu, a agulha esfriando até virar aço
	{
		const int nn = t < ABRIU ? 0 : t < SUBIU ? 1 : 2; const bool troca = nn != ang; ang = nn; const V b = ferro.boca; const double desce = std::pow(lim(t / 1.5), 1.5);
		escurece(0.35 + 0.35 * suave(k)); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.7; v.pos = alto; olhar(v, -dir); ferro.sobe = 1; ferro.quente = 1;
		ruina.corte = 0.5 + 2.6 * suave(lim(t / 1.3)); ruina.fundo = 0.6 + 12.4 * desce; ruina.piso = 0.5 + 1.4 * desce; ruina.arranca = 0.4 * suave(lim(t / 1.1)) + 0.5 * suave(lim((t - ABRIU) / 1.5)); ruina.ergue = 1.8 * suave(lim((t - 1.9) / 1.6)) * (1 - suave(lim((t - SUBIU) / 1.4))); /* as lajes só sobem depois do mergulho, senão tampam o poço, e voltam ao chão antes da grade, senão tampam o rival */ ruina.racha = 3 + 11 * lim(t / 2); ruina.acende = 0.38 * lim(t * 1.5); ruina.calor = nn == 0 ? 0.2 + 0.25 * lim(t / 1.2) : 0.75; ruina.queima = 3 + 2.5 * lim(t / 2); ruina.queimado = lim(t); brasa.onde = b; brasa.forca = 0.42 * lim(t / 1.2) * (1 - 0.45 * suave(lim((t - 5.0) / 1.2)));
		ferro.veio = lim((t - 1.35) / 1.75); ferro.seca = suave(lim((t - 4.5) / 0.95)); ferro.agulha = lim((t - 2.5) / 2.9); ferro.esfria = lim((t - 4.95) / 1.05); tremor(nn == 2 ? 0.14 : 0.3 + 0.3 * lim(t)); tocar(nn == 2 ? "metal_gira" : "metal_funde");
		if (t > 1.35 && !som) { som = true; jogo.saida.efeito(Fx::Lava, b, {}, QUENTE, 7, 1.5); tocar("explosao"); tocar("fogao"); tremor(1); clarao(0.3); brasas(b, QUENTE, 3.4, 120); }
		if (nn < 2 && t > 1.35 && (tick -= dt) <= 0) // o que o ferro arrasta com ele: pedras, torrões em brasa, terra e fumaça
		{
			tick = 0.26; vez++; const double g = ale(0, 6.28); const V r = dir * std::cos(g) + lado * std::sin(g), beira = soma(b, r, ruina.corte + 0.7);
			if (vez % 4 == 0) { jogo.saida.efeito(Fx::Lava, soma(b, r, 1.0), {}, QUENTE, ale(4, 8), 0.9); fumaceira(b, 1.5, 1.4); } else if (vez % 4 == 1) detritos(beira, soma(beira, r, ale(2.5, 5)), TERRA, 0.7, 6); else if (vez % 4 == 2) { pedra(beira, 9, 1.1, 13); poRasteiro(beira, 4, 0.9); } else { detritos(soma(b, r, 0.8), soma(b, r, ale(4, 6)), QUENTE, 0.45, 5); brasas(b, QUENTE, 3, 60); }
		}
		if (ferro.esfria > 0 && ferro.esfria < 1 && (tick -= dt) <= 0) { tick = 0.09; const V p = no(soma(soma(alto, dir, ale(-1.3, 1.3)), lado, ale(-1.3, 1.3)), ALTURA + 26 * (1 - ferro.esfria) + ale(-1, 1)); poeira(p, V{ ale(-1, 1), ale(0.5, 2), ale(-1, 1) }, "#cfd2d8", ale(1.0, 1.8), ale(0.9, 1.6), 2.2, 0.28); pedra(p, 3, 0.5, 3); } // a casca estala e solta vapor por onde o frio passa
		if (ferro.esfria >= 1 && !foi) { foi = true; tocar("metal_tranca"); tocar("metal_bloco"); onda(no(alto, ALTURA + 10), ACO, 22, 0.5); tremor(0.9); }
		if (nn == 0) { const double s = suave(lim(t / 1.35)), sai = suave(lim((t - 1.45) / 0.65)); cam.pos = soma(soma(b, dir, 2.3 - 1.5 * s + 1.6 * sai), lado, 1.5 - 1.0 * s + 1.0 * sai); cam.pos.y = mix(mix(8.5, 4.6, s), 9.0, sai); cam.olha = no(b, mix(0, -9, s) + 7 * sai); cam.fov = 62; cam.k = 30; cam.rola = 12 * (1 - s) - 5 * sai; } // mergulha até a boca, vê o fundo e recua quando o ferro vem
		else if (nn == 1) { const double s = suave(lim((t - ABRIU) / (SUBIU - ABRIU))); cam.pos = soma(soma(b, dir, 2.0 + 2.0 * s), lado, 11.5 + 1.5 * s); cam.pos.y = 1.0; cam.olha = no(soma(b, dir, 1.6 * s), mix(2.4, 11.5, s)); cam.fov = mix(60, 74, s); cam.k = 18; cam.rola = 4 * (1 - s); } // de lado, rente ao chão: ele, o poço e o rival; e o ferro subindo para o céu
		else { const double s = lim((t - SUBIU) / 2.1), g = mix(0.25, 0.75, s); cam.pos = soma(soma(alto, dir, 17 * std::cos(g)), lado, 17 * std::sin(g)); cam.pos.y = mix(33, 27, suave(s)); cam.olha = no(alto, mix(46, 38, suave(s))); cam.fov = 68; cam.k = 24; cam.rola = -5 + 5 * s; } // lá em cima: o brilho desce por ela e deixa aço
		corta(troca); break;
	}
	case 2: // pontas de ferro fecham em volta do rival: não há para onde correr
	{
		escurece(0.75); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.6; v.pos = alto; olhar(v, -dir); ferro.sobe = ferro.agulha = ferro.esfria = 1; ferro.quente = 1; ruina.calor = 0.6; ruina.arranca = 0.25; ruina.ergue = 0; brasa.forca = 0.2; ferro.prende = suave(lim(t / 0.35)); tremor(0.15); if (t > 0.35 && vez == 0) { vez = 1; dano(25); tremor(0.6); sofre("agonia"); }
		cam.pos = soma(soma(c, dir, -2.5 + 0.4 * k), lado, 3.4 - 0.5 * k); cam.pos.y = 0.8; cam.olha = no(c, 1.55 + 1.3 * suave(lim((t - 0.6) / 0.9))); cam.fov = 60; cam.k = 22; cam.rola = -6; corta(t < 0.03); break;
	}
	case 3: // o capacete, e os olhos dentro dele
	{
		brasa.forca = 0.1; escurece(0.55); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0; v.pos = alto; olhar(v, -dir); tremor(0.1 + 0.15 * k); const V o = a.corpo->rosto(0);
		cam.pos = soma(soma(o, dir, 1.3 - 0.35 * suave(k)), lado, 0.34 - 0.2 * k); cam.pos.y = o.y - 0.16; cam.olha = o; cam.fov = 33; cam.k = 60; cam.rola = 0; corta(t < 0.05); break;
	}
	case 4: // a agulha cai, e a câmera cai com ela
	{
		const double u = lim(t / 0.96), y = mix(ALTURA, 0.6, std::pow(u, 2.1)); escurece(0.6); a.pos = a1; a.pos.y = 2.2; olhar(a, dir); a.aura = 0.6; v.pos = alto; olhar(v, -dir); ferro.ponta = no(alto, y); ferro.quente = 1; brasa.forca = 0.2; ferro.esfria = 1 - 0.45 * u * u; /* o ar em brasa na ponta */ ferro.prende = 1; tremor(0.3 + 0.6 * k); onda(no(alto, y + 2), ACO, 5, 0.12);
		cam.pos = soma(soma(c, dir, 6.2), lado, 4.6); cam.pos.y = std::fmax(1.2, y + 6.5 - 5.0 * u); cam.olha = no(c, std::fmax(0.9, y - 3.5 + 2.2 * u)); cam.fov = 72; cam.k = 60; cam.rola = 9 * (1 - u); corta(t < 0.03); break;
	}
	case 5: // ela entra no chão, e em volta tudo floresce em ferro
	{
		const int nn = t < 2.35 ? 0 : 1; const bool troca = nn != ang; ang = nn; const double g = suave(lim(t / 0.5)), fecha = final ? 0 : suave(lim((t - 2.7) / 1.1)), u = lim(t / 1.0); ferro.ponta = no(alto, -5.5 * g); ferro.quente = std::fmax(0.0, 1 - t * 0.45); ferro.esfria = lim(0.45 + 0.3 * t); ferro.flor = lim((t - 0.05) / 0.55); ferro.florRaio = 10; ferro.florOnde = c; ferro.some = fecha;
		ruina.corte = 1.3 + 2.4 * g; ruina.fundo = 0.6 + 1.8 * g; ruina.piso = 1.2 + 1.2 * g; ruina.arranca = 0.8 * g; ruina.racha = 8 + 15 * lim(t); ruina.acende = 0.34; ruina.calor = std::fmax(0.15, 1 - 0.35 * t); ruina.queima = 3 + 4 * g; ruina.queimado = g; brasa.forca = 0.45 * std::fmax(0.35, 1 - 0.3 * t); if (fecha > 0) assenta(fecha);
		v.pos = de + (ate - de) * u; v.pos.y = std::sin(u * 3.14159) * 5.5; olhar(v, -dir); if (u >= 1 && !caiu) { caiu = true; tocar("pouso_forte"); poRasteiro(ate, 5, 0.8); tremor(0.4); }
		a.pos = a1; a.pos.y = mix(2.2, final ? 2.2 : 0, fecha); olhar(a, dir); a.aura = 0.3 * (1 - fecha); tremor(1.1 - lim(t / 1.8)); if (t > 0.05 && !som) { som = true; tocar("metal_espinho"); }
		if (t < 1.3 && (tick -= dt) <= 0) { tick = 0.3; const double q = ale(0, 6.28), d = ale(4, 11); pedra(c + dir * (std::cos(q) * d) + lado * (std::sin(q) * d), 8, 1.3, 13); }
		if (fecha < 0.6) escurece(mix(0.6, 0.2, suave(lim((t - 0.5) / 2)))); else { luzPropria = false; ceuFecha(0.12 * (1 - fecha), relogio); }
		if (!nn) { const double s = suave(lim(t / 2.35)); cam.pos = soma(soma(c, dir, mix(21, 17, s)), lado, mix(15, 19, s)); cam.pos.y = mix(2.4, 7.5, s); cam.olha = no(c, mix(7, 8.5, s)); cam.fov = 66; cam.k = 16; cam.rola = 0; }
		else if (final) fimDaAgulha(t);
		else { const double s = suave(lim((t - 2.35) / 1.4)); cam.pos = soma(soma(a1, dir, mix(4.0, 3.2, s)), lado, mix(1.6, 1.0, s)); cam.pos.y = a.pos.y + mix(0.4, 0.8, s); cam.olha = a.pos; cam.olha.y += 1.4; cam.olha.soma(lado, -0.3); cam.fov = 48; cam.k = 20; cam.rola = 0; }
		corta(troca); break;
	}
	default: // a luta acabou: a mesma tomada segue
	{
		escurece(0.2); a.pos = a1; a.pos.y = 2.2 + 0.07 * std::sin(t * 1.3); a.aura = 0; matou = true; v.vida = 0; ferro.flor = ferro.esfria = 1; ferro.quente = 0; ferro.paira = suave(lim((t - 0.3) / 2.2)); brasa.forca = 0.16 + 0.03 * std::sin(t * 7) * lim(t); if (t > 0.5 && vez != 78) { vez = 78; tocar("metal_campo_sobe"); } fimDaAgulha(t + dura(0)); encerramento(2.8); break;
	}
	}
}
/** o fim, numa tomada só: por trás dele, olhando a agulha que ele fincou; e ele se vira no ar, de costas para ela, até encarar quem filma */
void Cena::fimDaAgulha(double T)
{
	const double q = suave(lim((T - VIRA) / 1.9)), g = 3.14159265 * q, s = suave(lim((T - 2.35) / 5)); olhar(a, dir * std::cos(g) + lado * std::sin(g));
	cam.pos = soma(soma(a1, dir, -5.0 + 1.5 * s), lado, 1.9 - 0.8 * s); cam.pos.y = a.pos.y + 0.1 + 0.25 * s; cam.olha = no(a1, a.pos.y + 1.25); cam.olha.soma(lado, -0.35 * s); cam.fov = mix(56, 50, s); cam.k = 40; cam.rola = 0;
}
}
