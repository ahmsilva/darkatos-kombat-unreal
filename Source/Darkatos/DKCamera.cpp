#include "DKCamera.h"
#include "Regras/Cena.h"
#include "Misc/App.h"

namespace
{
	double Passou(double De, double Ate, double T) { return FMath::SmoothStep(De, Ate, T); }
	/** os lugares de filmar em volta de alguém: tantos metros à frente dele, para a esquerda dele e para cima do chão dele */
	struct FVolta { dk::V O, F, S; FVolta(const dk::V& Lugar, const dk::V& Dir) : O(Lugar), F(dk::V(Dir.x, 0, Dir.z).normaliza()), S(F.z, 0, -F.x) {} dk::V Em(double Frente, double Lado, double Alto) const { dk::V V = O; V.soma(F, Frente); V.soma(S, Lado); V.y += Alto; return V; } };
}

/** a entrada de cada um na luta: as horas são as de Partida::encenar. Falando guarda quem está em cena e em que tomada, para cortar quando muda */
bool FDKCamera::DeEntrada(const dk::Partida& P, dk::V& qPos, dk::V& qOlha, double& fov, double& k, bool& corte)
{
	using dk::Partida; const int32 Quem = P.quemFala; const dk::Lutador& q = *P.l[Quem]; const double T = P.naEntrada(Quem, true), h = q.cfg.altura; int32 Qual = 0;
	dk::V Q = q.pos; if (!q.pulou()) { Q = q.posAntes; Q.rumo(q.pos, P.entre); } const FVolta M(P.marca[Quem], q.dir), C(Q, q.dir); const dk::V Olho = q.corpo ? q.corpo->rosto(0) : C.Em(0.1, 0, h * 0.9); k = 30;
	if (q.cfg.heroi) // de baixo, ele descendo do céu; depois perto, de peito aberto
	{
		Qual = T < 1.8 ? 0 : 1;
		if (!Qual) { qPos = M.Em(3.5, 1.15, 0.35); qOlha = C.Em(0, 0, 1.0); fov = 46; }
		else { const double s = Passou(1.8, 4.6, T); qPos = M.Em(2.6 - 0.6 * s, 0.6, h * 0.62); qOlha = M.Em(0, 0, h * 0.78); fov = 37; }
	}
	else if (q.cfg.portoes) // de lado para o mortal; depois de frente para a mão que chama
	{
		Qual = T < 1.5 ? 0 : 1;
		if (!Qual) { qPos = M.Em(4.3, 2.2, 0.7); qOlha = C.Em(0, 0, 1.05); fov = 50; }
		else { const double s = Passou(1.5, 4.4, T); qPos = M.Em(2.9 - 0.45 * s, 0.85, h * 0.7); qOlha = M.Em(0.1, 0, h * 0.74); fov = 39; }
	}
	else if (q.cfg.explode) // rente ao chão vazio, e o Raff cai nele; depois sobe junto com o rosto
	{
		Qual = T < 1.65 ? 0 : 1;
		if (!Qual) { qPos = M.Em(5.0, 1.7, 0.42); qOlha = M.Em(0, 0, 1.15); fov = 50; }
		else { const double s = Passou(1.65, 4.4, T); qPos = M.Em(2.35 - 0.5 * s, 0.55, h * 0.5); qOlha.set(M.O.x, Olho.y - 0.12, M.O.z); fov = 37; k = 9; }
	}
	else if (q.cfg.metal) // de baixo, ele descendo no meio do ferro que gira; rente ao chão, o pouso; depois perto, as lâminas se cravando em volta e os olhos se abrindo
	{
		Qual = T < 2.15 ? 0 : T < Partida::ROVEDA_LARGA - 0.2 ? 1 : 2; // a segunda tomada, rente ao chão: as botas chegando, a ponta do pé primeiro
		if (!Qual) { qPos = M.Em(5.4 - 0.45 * T, -1.7, 0.35); qOlha = C.Em(0, 0, 1.1); fov = 54; }
		else if (Qual == 1) { const double s = Passou(2.15, 3.45, T); qPos = M.Em(2.7 - 0.25 * s, 1.15 - 0.3 * s, 0.3); qOlha = C.Em(0, 0, 0.62 + 0.2 * s); fov = 46; }
		else { const double s = Passou(3.45, 6.2, T); qPos = M.Em(2.6 - 0.95 * s, 0.55, h * (0.52 + 0.24 * s)); qOlha = M.Em(0, 0, h * (0.74 + 0.08 * s)); fov = 38; }
	}
	else if (q.cfg.chamas) // de costas, com a capa no vento; de frente para o corte em brasa; e o sorriso
	{
		Qual = T < 1.2 ? 0 : T < 2.45 ? 1 : 2;
		if (!Qual) { qPos = M.Em(-2.7 + 0.2 * T, -1.0, 0.95); qOlha = M.Em(0, 0, h * 0.68); fov = 44; }
		else if (Qual == 1) { qPos = M.Em(3.0, -0.95, 0.85); qOlha = M.Em(0, 0, h * 0.62); fov = 48; }
		else { const double s = Passou(2.45, 5.0, T); qPos = M.Em(2.1 - 0.4 * s, 0.5, h * 0.8); qOlha = M.Em(0, 0, h * 0.83); fov = 33; }
	}
	else if (q.cfg.espada) // ele inteiro, visto do chão, vindo para cima da câmera; de frente, parando; os olhos; e a mão no cabo
	{
		Qual = T < 1.15 ? 0 : T < 2.55 ? 1 : T < 3.25 ? 2 : 3;
		if (!Qual) { qPos = C.Em(3.0 - 0.35 * T, 0.8, 0.32); qOlha = C.Em(0, 0, h * 0.6); fov = 44; }
		else if (Qual == 1) { qPos = M.Em(3.3, -0.35, 0.8); qOlha = C.Em(0, 0, h * 0.7); fov = 37; }
		else if (Qual == 2) { qPos = Olho; qPos.soma(M.F, 0.98 - 0.1 * (T - 2.55)); qPos.soma(M.S, -0.1); qPos.y -= 0.02; qOlha = Olho; fov = 25; }
		else { const double s = Passou(3.25, 5.4, T); qPos = M.Em(2.3 - 0.25 * s, 0.95, 1.05); qOlha = M.Em(0, 0, 1.2); fov = 38; }
	}
	else return false;
	const int32 Vez = Quem * 10 + Qual; corte = corte || Falando != Vez; Falando = Vez; return true;
}

/** a vitória de cada um. v.t: há quanto tempo ele está comemorando */
bool FDKCamera::DeVitoria(const dk::Partida& P, const dk::Lutador& v, const dk::V& W, dk::V& qPos, dk::V& qOlha, double& fov, double& k, bool& corte)
{
	const double T = v.estadoAntes == v.estado && v.tAntes <= v.t ? v.tAntes + (v.t - v.tAntes) * P.entre : v.t, h = v.cfg.altura; int32 Qual = 0; const FVolta C(W, v.dir); const dk::V Olho = v.corpo ? v.corpo->rosto(0) : C.Em(0.1, 0, h * 0.9); k = 14;
	if (v.soberano()) // pairando, visto de baixo; depois a câmera anda em volta dele
	{
		Qual = T < 1.9 ? 0 : 1;
		if (!Qual) { qPos = C.Em(4.2, 1.6, -0.4); qOlha = C.Em(0, 0, 1.1); fov = 48; }
		else { const double g = -0.6 + 0.16 * (T - 1.9); qPos = C.Em(2.9 * std::cos(g), 2.9 * std::sin(g), 0.95); qOlha = C.Em(0, 0, h * 0.72); fov = 40; }
	}
	else if (v.cfg.heroi) // a capa, de costas; depois de frente, e ele sobe
	{
		Qual = T < 1.6 ? 0 : 1;
		if (!Qual) { qPos = C.Em(-2.8, 1.05, 0.45); qOlha = C.Em(0, 0, h * 0.62); fov = 46; }
		else { const double s = Passou(1.6, 5.5, T); qPos = C.Em(3.1 - 0.7 * s, -0.7, FMath::Lerp(0.55, 0.95, s)); qOlha = C.Em(0, 0, h * 0.72); fov = 40; k = 8; }
	}
	else if (v.cfg.portoes) // o salto do punho; depois chega devagar no polegar e no sorriso
	{
		Qual = T < 1.35 ? 0 : 1;
		if (!Qual) { qPos = C.Em(3.0, 1.0, 0.45); qOlha = C.Em(0, 0, 1.3); fov = 52; }
		else { const double s = Passou(1.35, 3.9, T), g = 0.14 * (1.0 - s * 0.6), d = FMath::Lerp(3.0, 1.75, s); qPos = C.Em(d * std::cos(g), d * std::sin(g), h * FMath::Lerp(0.72, 0.85, s)); qOlha = C.Em(0, 0, h * FMath::Lerp(0.76, 0.86, s)); fov = FMath::Lerp(44.0, 33.0, s); k = 8; }
	}
	else if (v.lendario()) // o urro visto do chão; depois ele, enorme, de perto
	{
		Qual = T < 1.7 ? 0 : 1;
		if (!Qual) { qPos = C.Em(4.3, 1.5, 0.4); qOlha = C.Em(0, 0, h * 0.62); fov = 50; }
		else { const double s = Passou(1.7, 5.0, T); qPos = C.Em(2.9 - 0.6 * s, -0.55, h * 0.58); qOlha.set(W.x, Olho.y - 0.15, W.z); fov = 40; k = 8; }
	}
	else if (v.cfg.explode) // a gargalhada de baixo; depois ele encara
	{
		Qual = T < 2.5 ? 0 : 1;
		if (!Qual) { qPos = C.Em(2.7, 0.8, 0.55); qOlha = C.Em(0, 0, h * 0.68); fov = 45; }
		else { const double s = Passou(2.5, 5.4, T); qPos = C.Em(2.1 - 0.4 * s, -0.4, h * 0.76); qOlha = C.Em(0, 0, h * 0.83); fov = 35; }
	}
	else if (v.cfg.metal) // a mão que brinca com uma lasca de ferro; depois o rosto, de baixo
	{
		Qual = T < 2.0 ? 0 : 1;
		if (!Qual) { qPos = C.Em(3.3, 1.2, 0.5); qOlha = C.Em(0, 0, h * 0.64); fov = 46; }
		else { const double s = Passou(2.0, 5.5, T); qPos = C.Em(2.4 - 0.6 * s, -0.5, h * 0.66); qOlha = C.Em(0, 0, h * 0.82); fov = 36; k = 8; }
	}
	else if (v.cfg.chamas) // a espada entrando na bainha; depois de frente, braços cruzados e sorriso
	{
		Qual = T < 1.9 ? 0 : 1;
		if (!Qual) { qPos = C.Em(1.7, 1.15, 1.0); qOlha = C.Em(0, 0, 1.08); fov = 42; }
		else { const double s = Passou(1.9, 5.5, T); qPos = C.Em(3.1 - 1.0 * s, -0.4, h * 0.74); qOlha = C.Em(0, 0, h * 0.79); fov = 37; }
	}
	else if (v.cfg.espada) // a bainha; ele de frente; e, de trás, o rosto por cima do ombro
	{
		Qual = T < 1.9 ? 0 : T < 2.85 ? 1 : 2;
		if (!Qual) { qPos = C.Em(1.6, 1.15, 0.98); qOlha = C.Em(0, 0, 1.05); fov = 40; }
		else if (Qual == 1) { qPos = C.Em(2.7, -0.5, 1.2); qOlha = C.Em(0, 0, h * 0.74); fov = 38; }
		else { const double s = Passou(2.85, 5.5, T); qPos = C.Em(-1.45 + 0.2 * s, 1.85 - 0.25 * s, 1.35); qOlha = C.Em(0, 0, h * 0.83); fov = 34; }
	}
	else return false;
	const int32 Vez = 100 + Qual; corte = corte || Falando != Vez; Falando = Vez; return true;
}

void FDKCamera::Atualizar(dk::Partida& P, int32 Quem, float Dt, float Proporcao, bool bDividida)
{
	using std::sin; using std::cos; using std::exp;
	// lugares entre um passo e outro das regras, como na imagem
	auto Onde = [&P](const dk::Lutador& L) { dk::V V = L.pos; if (!L.pulou()) { V = L.posAntes; V.rumo(L.pos, P.entre); } return V; };
	const dk::Lutador &a = *P.l[Quem], &b = *P.l[1 - Quem]; const dk::V A = Onde(a), B = Onde(b); const dk::Entrada& E = P.entradas[Quem];
	if (bCena && !P.cena) { bCena = false; Soltar(); }
	const dk::Lutador* Tr = P.cena || P.fase != dk::Fase::luta ? nullptr : a.estado == dk::Est::transformando && a.corpo ? &a : b.estado == dk::Est::transformando && b.corpo ? &b : nullptr; const bool bPlaneta = !P.cena && (a.noPlaneta() || b.noPlaneta()); if (!Tr && !bPlaneta && Plano) { Plano = 0; Soltar(); }
	dk::V qPos, qOlha; double fov = bDividida ? 64 : 58, k = 9; bool corte = !bPronta, bNele = false; double qRola = 0, QuerPressa = 0; dk::V Alvo; // Alvo: quem a câmera não pode perder atrás de uma pedra
	if (P.cena && !P.cena->final && P.cena->relogio <= 0.0 && bPronta) { qPos = Pos; qOlha = Olha; fov = Fov; Alvo.set(A.x, A.y + 1.45, A.z); bNele = true; } // o golpe que abre a cena para a imagem antes de ela dizer onde filma: até lá, a câmera espera
	else if (P.cena) // a cena diz onde a câmera fica
	{
		auto& C = P.cena->cam; qPos = C.posAntes; qPos.rumo(C.pos, P.entre); qOlha = C.olhaAntes; qOlha.rumo(C.olha, P.entre); qRola = C.rolaAntes + (C.rola - C.rolaAntes) * P.entre; fov = C.fov; k = C.k; corte = corte || C.corte; C.corte = false; bCena = true;
	}
	else if (bPlaneta) // a Volta ao Mundo: a Terra inteira, com a ilha perto da beira direita, e o risco de luz dando a volta nela
	{
		const double q = (a.noPlaneta() ? a : b).golpeT->t / P.R.soberVoltaPlaneta; const dk::V O = dk::Cena::longe(), N = (dk::Cena::voltaNaTerra(0) - O).normaliza(), S = (dk::Cena::voltaNaTerra(0.25) - O).normaliza(); const double g = 0.72 - 0.14 * q;
		qPos = O + (N * cos(g) + S * sin(g)) * (186.0 - 14 * q) + dk::V(0, 46, 0); qOlha = O; fov = 45; k = 60; corte = corte || Plano != 20; Plano = 20;
	}
	else if (Tr && Tr->cfg.soberano) // o Soberano: a raiva no rosto, o salto visto do chão, a silhueta de braços abertos contra o sol, a luz varrendo o peito, os olhos, a capa enorme de costas, o mergulho e o meteoro chegando na ilha
	{
		const dk::Regras& R = P.R; const double T = Tr->t, Corta = R.soberCarga + 0.35; const int32 Qual = T < 0.95 ? 1 : T < R.soberEspaco ? 2 : T < Corta ? 3 : T < R.soberOlhar ? 4 : T < R.soberTroca ? 5 : T < R.soberDesce ? 6 : T < R.soberCai ? 7 : 8; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x), Base(Tr->decolou.x, Tr->piso, Tr->decolou.z); auto Suave = [T](double De, double Ate) { return FMath::SmoothStep(De, Ate, T); }; // S: a esquerda dele, que é a de quem filma de trás. Base: de onde saiu e onde cai
		auto DoChao = [&](double Frente, double Lado, double Alto, const dk::V& Meio) // escolhe o lado sem pedra na frente; se os dois têm, chega mais perto
		{
			auto Poe = [&](double s) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado * s); V.y += Alto; return V; };
			const double a1 = P.livreAte(Meio, Poe(1), 0.3), a2 = P.livreAte(Meio, Poe(-1), 0.3); const bool b2 = a2 > a1 + 0.01; return Meio + (Poe(b2 ? -1 : 1) - Meio) * FMath::Max(0.35, b2 ? a2 : a1);
		};
		auto DeTras = [&](double d, double Lado, double e = 0.27, double Volta = 0) { qPos = Q; qPos.soma(F, -d * cos(e) * cos(Volta) + Lado * sin(Volta)); qPos.soma(S, d * cos(e) * sin(Volta) + Lado * cos(Volta)); qPos.y += 1.12 + d * sin(e); qOlha = Q; qOlha.y += 1.12; }; // de cima o bastante para o horizonte passar na altura do peito e o sol ficar atrás dele. Volta: quanto a câmera andou em roda dele, de trás para a esquerda
		if (Qual == 1) { const dk::V O = Tr->corpo->rosto(0); const double q = Suave(0.0, 0.95); qPos = O; qPos.soma(F, 0.98 - 0.36 * q); qPos.soma(S, 0.20); qPos.y -= 0.12; qOlha = O; qOlha.y -= 0.02; fov = 26; k = 60; }
		else if (Qual == 2) // do chão: ele treme, agacha e some no céu; quem filma só levanta a cabeça
		{
			dk::V Meio = Base; Meio.y = FMath::Max(Tr->piso, Tr->ergueu) + 1.05; qPos = DoChao(2.5 - 0.3 * Suave(0.95, R.soberPunho), 1.5, -0.78, Meio); qOlha = Q; qOlha.y += 0.95; fov = 52 - 10 * Suave(R.soberPunho + 0.4, R.soberEspaco); k = 40;
		}
		else if (Qual == 3) // sobe colada nele, vendo o rosto e os punhos de baixo; enquanto ele freia e os braços descem, ela dá a volta devagar, a curva da Terra e o sol entram no quadro, e sem cortar vira o quadro da cena: ele de costas, os braços se abrindo, o sol e a Terra na frente
		{
			const double Falta = 1 - Suave(R.soberEspaco + 0.55, R.soberEspaco + 2.0), Fugiu = Suave(R.soberEspaco, R.soberEspaco + 0.8), Roda = 2.5 * (1 - Suave(R.soberEspaco + 0.9, R.soberEspaco + 3.4)); // Fugiu: sai na frente e quem filma o alcança
			DeTras(3.6 + 4.2 * Suave(R.soberOrbita - 0.4, Corta) + Falta * (1.1 * Fugiu - 0.9), 0.55 * (1 - Suave(R.soberOrbita, R.soberCarga)) + 1.25 * Falta, 0.27 - 1.05 * Falta, Roda); fov = 40 + 14 * Falta; k = T < R.soberOrbita ? 400 : 30; // ele passa de 100 m/s: qualquer atraso o tiraria do quadro
		}
		else if (Qual == 4) // pela frente, de lado, dando a volta: o sol bate no peito e os braços jogam sombra
		{
			const double q = (T - Corta) / (R.soberOlhar - Corta), g = 1.12 - 0.42 * q, d = 3.7 - 0.9 * q; qPos = Q; qPos.soma(F, cos(g) * d); qPos.soma(S, -sin(g) * d); qPos.y += 0.75 + 0.25 * q; qOlha = Q; qOlha.y += 1.22 + 0.10 * q; fov = 38; k = 30;
		}
		else if (Qual == 5) // os olhos acendem de perto; em soberPleno quem filma recua, sem cortar, e mostra ele inteiro de braços abertos até o clarão
		{
			const dk::V O = Tr->corpo->rosto(0); const double q = Suave(R.soberOlhar, R.soberOlhar + 0.6), Sai = Suave(R.soberPleno - 0.1, R.soberTroca + 0.3); qPos = O; qPos.soma(F, 0.86 - 0.24 * q); qPos.soma(S, 0.40 - 0.06 * q); qPos.y -= 0.07; qOlha = O; qOlha.y -= 0.008;
			dk::V Longe = Q, Peito = Q; Longe.soma(F, 3.2); Longe.soma(S, 0.9); Longe.y += 1.05; Peito.y += 1.28; qPos.rumo(Longe, Sai); qOlha.rumo(Peito, Sai); fov = FMath::Lerp(20 + 5 * Suave(R.soberOlhar + 0.6, R.soberPleno), 46.0, Sai); k = 60;
		}
		else if (Qual == 6) { DeTras(3.4 + 4.6 * (1 - exp(-(T - R.soberTroca) * 1.5)), -0.7 * (1 - Suave(R.soberTroca, R.soberDesce))); fov = 42; k = 30; } // já é o Soberano: o clarão, e a capa enorme se abrindo contra o sol
		else if (Qual == 7) { qPos.set(Base.x, dk::Lutador::ORBITA + 6.2, Base.z); qPos.soma(F, -5.6); qPos.soma(S, 1.2); qOlha = Q; qOlha.y += 0.9; fov = 46; k = 30; } // fica parada vendo ele cair na direção da Terra
		else // na arena: o meteoro cresce no céu, bate, e ele se levanta de frente para a câmera
		{
			dk::V Meio = Base; Meio.y += 1.0; const double Sai = Suave(R.soberRaio + 0.25, R.soberPrep); qPos = DoChao(3.9 - 0.7 * Sai, 4.6 - 1.7 * Sai, -0.45, Meio); qOlha = Q; qOlha.y += 0.8 + 0.25 * Sai; fov = 50 - 6 * Sai; k = 24;
		}
	}
	else if (Tr && Tr->cfg.lendario) // o Raff Lendário: as mãos na cabeça, os raios vazando com a câmera em volta, o grito de cara para a câmera com a luz saindo da boca, o mesmo grito de lado com os raios em leque, a coluna até o céu, os olhos brancos se abrindo e o rugido
	{
		const dk::Regras& R = P.R; const double T = Tr->t; const int32 Qual = T < R.lendaGrito ? 1 : T < R.lendaPilar ? 2 : T < R.lendaRosto ? 3 : T < R.lendaLado ? 4 : T < R.lendaColuna ? 5 : T < R.lendaTroca ? 6 : T < R.lendaEstouro ? 7 : 8; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x); auto Suave = [T](double De, double Ate) { return FMath::SmoothStep(De, Ate, T); }; dk::V Meio = Q; Meio.y += 1.1; // S: a esquerda dele
		auto Livre = [&](double Frente, double Lado, double Alto_, double Menos) // escolhe o lado sem pedra nem parede na frente; se os dois têm, chega mais perto
		{
			auto Poe = [&](double s) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado * s); V.y += Alto_; return V; };
			const double a1 = P.livreAte(Meio, Poe(1), 0.3), a2 = P.livreAte(Meio, Poe(-1), 0.3); const bool b2 = a2 > a1 + 0.01; dk::V V = Meio + (Poe(b2 ? -1 : 1) - Meio) * FMath::Max(Menos, b2 ? a2 : a1); V.y = FMath::Max(V.y, Tr->piso + 0.3); return V;
		};
		auto Rosto_ = [&](double Perto, double Baixo, double Desce) { const dk::V O = Tr->corpo->rosto(0); qPos = O; qPos.soma(F, Perto); qPos.y = FMath::Max(qPos.y - Baixo, Tr->piso + 0.3); qOlha = O; qOlha.y -= Desce; };
		if (Qual == 1) { qPos = Livre(2.9 - 1.2 * T, 0.7, -0.45, 0.4); qOlha = Q; qOlha.y += 1.25; fov = 46; k = 30; }
		else if (Qual == 2) { const double q = (T - R.lendaGrito) / (R.lendaPilar - R.lendaGrito); Rosto_(1.02 - 0.10 * q, 0.15, 0.065); fov = 29; k = 400; } // o rosto e os ombros enchem a tela, um pouco de baixo
		else if (Qual == 3) { const double q = (T - R.lendaPilar) / (R.lendaRosto - R.lendaPilar); qPos = Livre(1.6, 6.2 - 0.5 * q, -0.55, 0.4); qOlha = Q; qOlha.y += 1.12; fov = 38; k = 60; } // de longe e de lado, inteiro, na coluna de luz
		else if (Qual == 4) { const double q = (T - R.lendaRosto) / (R.lendaLado - R.lendaRosto); Rosto_(0.96 - 0.14 * q, 0.09, 0.045); fov = 29; k = 400; } // o mesmo rosto, mais perto, até a luz tomar tudo
		else if (Qual == 5) { const double q = (T - R.lendaLado) / (R.lendaColuna - R.lendaLado); qPos = Livre(1.7, 2.9 + 0.2 * q, -0.05, 0.4); qOlha = Q; qOlha.y += 1.44; fov = 38; k = 60; } // de lado, da coxa para cima, no escuro
		else if (Qual == 6) { const double q = (T - R.lendaColuna) / (R.lendaTroca - R.lendaColuna); qPos = Livre(38 + 2 * q, 12, 3.2, 0.35); qOlha = Q; qOlha.y += 3.2; fov = 46; k = 60; } // muito longe, parada: a cúpula de luz e o negativo
		else if (Qual == 7) { const double q = 1 - exp(-(T - R.lendaTroca) * 1.6); const double Olhos_ = Tr->corpo->rosto(0).y; qPos = Q; qPos.soma(F, 1.22 + 0.12 * q); qPos.soma(S, -0.88); qPos.y = FMath::Max(Olhos_ - 0.86, Tr->piso + 0.3); qOlha = Q; qOlha.soma(S, 0.08); qOlha.y = Olhos_ - 0.30; fov = 50; k = 60; } // de baixo, com o punho dele quase na lente
		else { const double q = 1 - exp(-(T - R.lendaEstouro) * 2.6); qPos = Livre(2.2 + 4.6 * q, 1.0 + 1.6 * q, -0.55, 0.4); qOlha = Q; qOlha.y += 1.25; fov = 64 - 8 * q; k = 40; }
	}
	else if (Tr && Tr->cfg.chamas) // o Sol Carmesim: o fogo entrando no peito, os olhos, a volta em torno dele enquanto a espada sobe, e o sol que se acende às costas
	{
		const dk::Regras& R = P.R; const double T = Tr->t; const int32 Qual = T < R.solOlhos ? 1 : T < R.solErgue ? 2 : T < R.solAcende ? 3 : 4; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x); dk::V Meio = Q; Meio.y += 1.1;
		auto Livre = [&](double Frente, double Lado, double Alto_) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado); V.y += Alto_; const double q = P.livreAte(Meio, V, 0.3); V = Meio + (V - Meio) * FMath::Max(0.4, q); V.y = FMath::Max(V.y, Tr->piso + 0.3); return V; }; // parede ou pedra no caminho: chega mais perto
		if (Qual == 1) { const double q = FMath::SmoothStep(0.0, R.solOlhos, T); qPos = Livre(3.3 - 1.5 * q, 1.5 - 1.1 * q, -0.6 + 0.3 * q); qOlha = Q; qOlha.y += 1.1 + 0.18 * q; fov = 46 - 6 * q; k = 40; }
		else if (Qual == 2) { const double q = (T - R.solOlhos) / (R.solErgue - R.solOlhos); const dk::V O = Tr->corpo->rosto(0); qPos = O; qPos.soma(F, 0.84 - 0.14 * q); qPos.soma(S, 0.10); qPos.y = FMath::Max(O.y - 0.05, Tr->piso + 0.3); qOlha = O; qOlha.y -= 0.01; fov = 24; k = 400; }
		else if (Qual == 3) { const double q = (T - R.solErgue) / (R.solAcende - R.solErgue), g = 2.75 - 2.45 * FMath::SmoothStep(0.0, 1.0, q), d = 3.5 + 1.1 * q; qPos = Livre(cos(g) * d, sin(g) * d, -0.7 + 0.5 * q); qOlha = Q; qOlha.y += 1.2 + 0.55 * q; fov = 56; k = 60; } // das costas para a frente, com a lâmina subindo
		else { const double q = 1 - exp(-(T - R.solAcende) * 2.4); qPos = Livre(2.6 + 4.2 * q, 0.5 + 0.7 * q, -0.72 + 0.1 * q); qOlha = Q; qOlha.y += 1.45; fov = 64 - 8 * q; k = 40; }
	}
	else if (Tr && Tr->cfg.metal) // o Mestre do Magnetismo: o rosto de olhos fechados, o ferro subindo do chão, a volta em torno da cabeça enquanto o capacete se monta, os olhos lá dentro, e ele inteiro quando tudo responde
	{
		const dk::Regras& R = P.R; const double T = Tr->t; const int32 Qual = T < R.ferroErgue ? 1 : T < R.ferroJunta ? 2 : T < R.ferroOlhos ? 3 : T < R.ferroAbre ? 4 : 5; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x), O = Tr->corpo->rosto(0); dk::V Meio = Q; Meio.y += 1.1;
		auto Livre = [&](double Frente, double Lado, double Alto_) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado); V.y += Alto_; const double q = P.livreAte(Meio, V, 0.3); V = Meio + (V - Meio) * FMath::Max(0.4, q); V.y = FMath::Max(V.y, Tr->piso + 0.3); return V; };
		if (Qual == 1) { const double q = FMath::SmoothStep(0.0, R.ferroErgue, T); qPos = Livre(2.0 - 0.7 * q, 0.55 - 0.25 * q, 0.35 + 0.1 * q); qOlha = O; qOlha.y -= 0.16 - 0.06 * q; fov = 36; k = 40; }
		else if (Qual == 2) { const double q = (T - R.ferroErgue) / (R.ferroJunta - R.ferroErgue); qPos = Livre(4.3 - 0.4 * q, -1.9, -0.78); qOlha = Q; qOlha.y += 1.15 + 0.15 * q; fov = 58; k = 40; } // rente ao chão
		else if (Qual == 3) { const double q = FMath::SmoothStep(0.0, 1.0, (T - R.ferroJunta) / (R.ferroOlhos - R.ferroJunta)), g = 2.3 - 2.0 * q, d = 1.55 - 0.3 * q; qPos = O; qPos.soma(F, cos(g) * d); qPos.soma(S, sin(g) * d); qPos.y += 0.10 - 0.14 * q; qOlha = O; qOlha.y += 0.02; qOlha.soma(F, -0.06); fov = 34; k = 60; } // das costas para a frente, com as placas chegando
		else if (Qual == 4) { const double q = (T - R.ferroOlhos) / (R.ferroAbre - R.ferroOlhos); qPos = O; qPos.soma(F, 0.98 - 0.16 * q); qPos.soma(S, 0.05); qPos.y = FMath::Max(O.y - 0.07, Tr->piso + 0.3); qOlha = O; fov = 27; k = 400; }
		else { const double q = 1 - exp(-(T - R.ferroAbre) * 2.4); qPos = Livre(2.6 + 4.4 * q, -0.6 - 0.9 * q, -0.74 + 0.1 * q); qOlha = Q; qOlha.y += 1.35; fov = 64 - 8 * q; k = 40; }
	}
	else if (Tr) // a transformação: os dois olhos fechados, um de cada vez abrindo, os dois juntos e, quando explode, o corpo inteiro
	{
		const dk::Regras& R = P.R; const double T = Tr->t; const int32 Qual = T < R.transOlhoD ? 1 : T < R.transOlhoE ? 2 : T < R.transDois ? 3 : T < R.transRaio ? 4 : 5; corte = corte || Qual != Plano; Plano = Qual;
		if (Qual < 5)
		{
			const dk::V O = Tr->corpo->rosto(Qual == 2 ? 1 : Qual == 3 ? -1 : 0), F = Tr->corpo->frente(); dk::V S(F.z, 0, -F.x); S.normaliza(); // S: para o lado do rosto
			double Z = 0.36, X = 0, Y = -0.004; fov = 10; k = 60;
			if (Qual == 1) { Z = 0.78 - 0.30 * FMath::SmoothStep(0.0, 1.4, T); fov = 17; Y = -0.008; } // chega devagar
			else if (Qual == 4) { const double Q = (T - R.transDois) / (R.transRaio - R.transDois); Z = 0.44 + 0.10 * Q; fov = 18; Y = -0.014; }
			else { const double Q = T - (Qual == 2 ? R.transOlhoD : R.transOlhoE); Z = 0.38 - 0.03 * Q; X = (Qual == 2 ? 1 : -1) * 0.05; }
			qPos = O; qPos.soma(F, Z); qPos.soma(S, X); qPos.y += Y; qOlha = O; qOlha.y += Y;
		}
		else { const dk::V Q = Onde(*Tr); const double g = std::atan2(Tr->dir.x, Tr->dir.z) + 0.55 - (T - R.transRaio) * 0.28, d = 3.6 + (T - R.transRaio) * 0.55; qPos.set(Q.x + sin(g) * d, Q.y + 0.55, Q.z + cos(g) * d); qOlha.set(Q.x, Q.y + 1.2, Q.z); fov = 54; k = 6; } // de baixo, girando em volta
	}
	else if (P.fase == dk::Fase::intro && P.quemFala >= 0 && P.naEntrada(P.quemFala) >= 0 && DeEntrada(P, qPos, qOlha, fov, k, corte)) {}
	else if (P.fase == dk::Fase::intro && P.quemFala >= 0) // a conversa antes da luta: de perto, em quem fala
	{
		const dk::Lutador& q = *P.l[P.quemFala]; const dk::V Q = Onde(q); const double h = q.cfg.altura, g = std::atan2(q.dir.x, q.dir.z) + 0.4, d = 2.7 - FMath::Min(0.5, P.tFase * 0.12);
		qPos.set(Q.x + sin(g) * d, Q.y + h * 0.72, Q.z + cos(g) * d); qOlha.set(Q.x, Q.y + h * 0.8, Q.z); fov = 40; k = 6; corte = corte || Falando != P.quemFala; Falando = P.quemFala;
	}
	else if (P.fase == dk::Fase::ko || P.fase == dk::Fase::fim)
	{
		const dk::Lutador &v = *P.vencedor, &q = *v.alvo; const dk::V Q = Onde(q), W = Onde(v);
		if (P.tFase < 2) { const double g = P.tFase * 0.5; qPos.set(Q.x + sin(Yaw + 2 + g) * 6, Q.y + 2.4, Q.z + cos(Yaw + 2 + g) * 6); qOlha.set(Q.x, Q.y + 0.9, Q.z); k = 5; }
		else if (P.acabou && v.estado == dk::Est::vitoria && DeVitoria(P, v, W, qPos, qOlha, fov, k, corte)) {}
		else if (v.cfg.portoes)
		{
			// Finalização AAA do Marcão: aproximação lenta frontal olhando direto para a câmera enquanto fala a frase de vitória
			const double s = FMath::SmoothStep(0.0, 2.4, P.tFase - 2.0);
			const double h = v.cfg.altura, g = std::atan2(v.dir.x, v.dir.z) + 0.14 * (1.0 - s * 0.6);
			const double d = FMath::Lerp(3.0, 1.58, s);
			qPos.set(W.x + sin(g) * d, W.y + h * FMath::Lerp(0.72, 0.85, s), W.z + cos(g) * d);
			qOlha.set(W.x, W.y + h * FMath::Lerp(0.76, 0.87, s), W.z);
			fov = FMath::Lerp(44.0, 31.0, s); k = 4.5;
		}
		else { const double g = std::atan2(v.dir.x, v.dir.z) + 0.35; qPos.set(W.x + sin(g) * 3.4, W.y + 1.2, W.z + cos(g) * 3.4); qOlha.set(W.x, W.y + 1.15, W.z); fov = 46; k = 4; }
	}
	else
	{
		if (Falando >= 0) { Falando = -1; corte = true; }
		const dk::Lutador* Cq = P.troca.ativo || P.choque.ativo ? nullptr : a.caca.ativo && !a.caca.some ? &a : b.caca.ativo && !b.caca.some ? &b : nullptr; // Cq: quem está no meio da caçada, a sequência atrás do rival arremessado
		const bool bLivre = a.olhoLivre() && !P.troca.ativo && !P.choque.ativo && !Cq; // solta do rival: quem gira é o mouse, o analógico direito ou Q e E. As disputas têm enquadramento próprio
		if (bLivre)
		{
			const double Real = Dt > 0 ? FMath::Min(FApp::GetDeltaTime(), 0.1) : 0.0, GiraX = E.camX * 2.8 * Real + Rato.X * 0.0026, GiraY = E.camY * 1.9 * Real + /* na câmera lenta do Treino ela gira na velocidade de sempre */ Rato.Y * 0.0022; Yaw -= GiraX; Sobe = FMath::Clamp(Sobe + GiraY, -0.75, 1.25);
			TMexeu = GiraX != 0 || GiraY != 0 ? 0 : TMexeu + Dt; if (const double v = std::hypot(a.vel.x, a.vel.z); TMexeu > 0.9 && v > 4 && a.estado == dk::Est::livre) Yaw += sin(std::atan2(a.vel.x, a.vel.z) - Yaw) * FMath::Min(1.0, v / 14) * FMath::Min(1.0, (TMexeu - 0.9) * 2) * 0.9 * Dt; // sem ninguém mexer, vai entrando devagar atrás de quem corre; de frente para ela, não gira
			Yaw = std::atan2(sin(Yaw), cos(Yaw));
		}
		else { const double alvoYaw = a.olhoLivre() ? std::atan2(B.x - A.x, B.z - A.z) : std::atan2(a.dir.x, a.dir.z), dif = std::atan2(sin(alvoYaw - Yaw), cos(alvoYaw - Yaw)); Yaw += dif * (1 - exp(-Dt * 8.0)); }
		// analógico direito espia em volta; ao soltar, a câmera volta a mirar o rival
		const double kc = 1 - exp(-Dt * 6.0); GiroOlho += ((bLivre ? 0 : E.camX * -1.5) - GiroOlho) * (bLivre ? 1 : kc); Alto += ((bLivre ? 0 : E.camY * 2.4) - Alto) * kc; P.l[Quem]->olho = Yaw;
		const int32 Seguidos = bLivre || Cq || P.troca.ativo || P.choque.ativo ? 0 : FMath::Max(a.comboTomado, b.comboTomado); GiroCombo += ((Seguidos >= 2 ? FMath::Min(0.34, -0.16 + 0.075 * Seguidos) : 0.0) - GiroCombo) * (1 - exp(-Dt * 2.6)); // no combo ela anda em volta, chega perto e desce: os golpes vêm na direção de quem vê
		const double fx = sin(Yaw + GiroOlho + GiroCombo), fz = cos(Yaw + GiroOlho + GiroCombo), dx = B.x - A.x, dy = B.y - A.y, dz = B.z - A.z, dist = FMath::Max((B - A).tam(), 0.001), perto = FMath::Max(0.0, 1 - dist / 9), inc = FMath::Clamp(dy / dist, -0.75, 0.75);
		const double Entrou = FMath::Clamp((GiroCombo + 0.05) / 0.39, 0.0, 1.0) * (Seguidos >= 2 ? 1 : 0), atras = 4.3 + perto * 1.1 - FMath::Abs(inc) * 0.9 - 0.9 * Entrou, ld = (0.95 + perto * 1.9) * (bDividida ? 0.62 : 1.0);
		auto Solo = [&P, &A](const dk::V& O) { const double T = P.terraEm(O.x, O.z); return T + 0.35 + 0.55 * FMath::Max(0.0, T - A.y - 0.3); }; // o chão debaixo da câmera; se ele está numa cratera e ela ficou na beira, sobe para olhar lá dentro
		qPos.set(A.x - fx * atras - fz * ld, A.y + 2.15 - 0.75 * Entrou - inc * 4.2 + Alto, A.z - fz * atras + fx * ld); qPos.y = FMath::Max(qPos.y, Solo(qPos));
		const double m = FMath::Min(dist, 16.0) * 0.5 / dist; qOlha.set(A.x + dx * m, A.y + 1.15 + dy * m, A.z + dz * m);
		if (bLivre) // olha para onde a câmera aponta, com o lutador um pouco para o lado
		{
			const double ce = cos(Sobe), se = sin(Sobe), l = bDividida ? 0.35 : 0.55, Recua = 5.0; const dk::V M(A.x - fz * l, A.y + 1.5, A.z + fx * l); qPos.set(M.x - fx * ce * Recua, M.y + se * Recua, M.z - fz * ce * Recua); qPos.y = FMath::Max(qPos.y, Solo(qPos)); qOlha.set(M.x + fx * ce * 6, M.y - se * 6, M.z + fz * ce * 6); k = 22 / (P.treino ? FMath::Clamp(P.op.vel, 0.25, 1.0) : 1.0);
		}
		if (a.chao() > 0.5) qPos.y = FMath::Max(qPos.y, a.chao() + 0.9); // no alto de uma pedra, a câmera não desce para dentro dela
		if (a.dashing && !P.troca.ativo && !P.choque.ativo) QuerPressa = FMath::SmoothStep(15.0, 38.0, a.vel.tam()) * (a.passo > 0 ? 0.45 : 1.0); // o passo curto só dá um cheiro
		if (QuerPressa > 0.5 && !bCorria) { bCorria = true; Embalo = 1; } else if (QuerPressa < 0.2) bCorria = false;
		fov += (bDividida ? 9 : 12) * Pressa + 5 * Embalo + (a.rompeu ? 3 * Pressa : 0); // a lente abre com a velocidade, passa do ponto na arrancada e abre mais um pouco quando ele rompe a barreira do som
		if (!bLivre && (a.vel.tam2() > 400 || a.estado == dk::Est::volta)) k = 20;
		if (a.raio && a.raio->fogo) { const double g = a.raio->larg > 1 ? 1.9 : 1; qPos.x -= (fx * 1.4 + fz * 1.1) * g; qPos.z -= (fz * 1.4 - fx * 1.1) * g; qPos.y += 0.5 * g; fov = g > 1 ? 70 : 64; } // o feixe do Soberano é largo demais para a câmera de sempre
		Alvo.set(A.x, A.y + 1.45, A.z); bNele = true;
		if (!Cq) { SeqVez = -1; SeqRola *= exp(-Dt * 6.0); } if (!P.troca.ativo) { Troca = -1; RolaTroca = FMath::DegreesToRadians(SeqRola); } if (P.troca.ativo) // de lado, bem perto, girando com os dois
		{
			using dk::Partida; struct FPlano { double g, z, alto, olha, fov, rola, vai; }; // g: graus para o lado; alto e olha: altura da câmera e do alvo; rola: imagem inclinada; vai: quanto chega perto por segundo
			static const FPlano Planos[] = { { 0, 3.7, 1.0, 1.1, 46, 0, 0.35 }, { 30, 3.0, 0.7, 1.15, 46, -7, 0.25 }, { -24, 3.4, 0.55, 1.15, 48, 5, 0.3 }, { 14, 3.0, 1.7, 1.15, 46, 7, 0.25 }, { -32, 3.1, 0.9, 1.15, 46, -5, 0.25 }, { 0, 4.2, 0.6, 1.15, 50, -4, 0.6 }, { 0, 2.8, 1.4, 1.38, 44, 8, 0.6 } }; // um por lance, e o último é a pancada que decide
			static const FPlano Fim[] = { { 18, 3.2, 0.8, 1.15, 46, 5, 0.5 }, { -10, 4.4, -0.5, 2.2, 54, -6, 0 }, { 24, 4.0, 1.9, 1.4, 50, 8, 0.8 }, { -20, 7.0, 0.9, 0.9, 56, 0, 0.6 } }; static const double Troca3[] = { 0, Partida::REMATE_SOBE - 0.04, Partida::REMATE_SOME + 0.02, Partida::REMATE_CHAO - 0.08 }; // o golpe final: de lado, de baixo, em cima e no chão
			const auto& S = P.troca; int32 Qual = 0; double De = 0, Soco = 0; const FPlano* O = &Planos[0]; const dk::Remate* Rm = S.etapa == 3 && S.vence >= 0 ? dk::Remate::de(P.l[S.vence]->cfg) : nullptr; FPlano Dele; int32 Segue = 0;
			if (S.etapa == 1)
			{
				for (int32 n = 0; n < Partida::LANCES; n++) { const double C = Partida::LANCE_HORA[n] + Partida::LANCE_BATE; if (n == Partida::LANCES - 1 ? S.t >= C - 0.01 : S.t >= C + 0.30) { Qual = n + 1; De = C; } if (S.t >= C && S.lances[n].vence >= 0) Soco = FMath::Exp(-(S.t - C) * 9.0); }
				O = &Planos[Qual];
			}
			else if (Rm) { for (int32 i = 0; i < static_cast<int32>(Rm->cam.size()); i++) if (S.t >= Rm->cam[i].t) Qual = i; const dk::Remate::Plano& K = Rm->cam[Qual]; De = K.t; Segue = K.segue; Dele = { K.g, K.z, K.alto, K.olha, K.fov, K.rola, K.vai }; O = &Dele; }
			else if (S.etapa == 3) { for (int32 i = 0; i < 4; i++) if (S.t >= Troca3[i]) { Qual = i; De = Troca3[i]; } O = &Fim[Qual]; }
			const int32 Vez = S.etapa * 20 + Qual; if (Troca != Vez) { Troca = Vez; corte = true; }
			const bool bPerto = S.etapa == 1 || S.etapa == 3; const dk::V& E = S.eixo; const double g = bPerto ? FMath::DegreesToRadians(O->g) : 0, z = bPerto ? O->z - O->vai * (S.t - De) - 0.35 * Soco : 6.2, Lx = -E.z * cos(g) - E.x * sin(g), Lz = E.x * cos(g) - E.z * sin(g); // sempre do mesmo lado dos dois: a fica na esquerda, como na barra
			double Pe = (A.y + B.y) / 2; if (S.etapa == 3 && S.vence >= 0) { const dk::V& Q = S.vence ? A : B; const dk::V& G = S.vence ? B : A; Pe = Rm ? (Segue == 1 ? S.centro.y + 0.45 * (Q.y - S.centro.y) : Segue == 2 ? Q.y : Segue == 3 ? P.pisoEm(Q) : Segue == 4 ? G.y : S.centro.y) : Qual == 1 ? S.centro.y + 0.45 * (Q.y - S.centro.y) : Qual == 2 ? Q.y : Qual == 3 ? P.pisoEm(Q) : S.centro.y; } // quem apanha manda no enquadramento
			Alvo.set((A.x + B.x) / 2, Pe + 1.2, (A.z + B.z) / 2);
			qPos.set(Alvo.x + Lx * z, FMath::Max(0.4, Pe + O->alto), Alvo.z + Lz * z); qOlha.set(Alvo.x, Pe + O->olha, Alvo.z); fov = bPerto ? O->fov : 50; k = 40; RolaTroca = bPerto ? FMath::DegreesToRadians(O->rola) : 0;
		}
		else if (Cq) // em volta dos dois, na diagonal: um sempre mais perto do que o outro. A cada golpe ela passa para outro ângulo, sem cortar; sobe quando o rival é martelado e desce quando ele é lançado para o alto
		{
			struct FAngulo { double Lado, Alto, Perto, Rola; }; static const FAngulo Angulos[] = { { 30, 0.16, 1.0, -3 }, { 42, -0.06, 0.9, 5 }, { 24, 0.34, 1.04, -2 }, { 48, 0.02, 0.88, -6 }, { 34, 0.24, 0.96, 4 } }; // Lado: graus fora da linha entre os dois; Alto: radianos; Rola: graus
			const auto& Q = Cq->caca; const dk::V M = (A + B) * 0.5, Meio(M.x, M.y + 1.05, M.z); const double Sep = (A - B).tam(); const int32 Vez = Q.etapa * 16 + Q.passo;
			if (SeqVez < 0) { SeqGiro = std::atan2(Pos.x - M.x, Pos.z - M.z); SeqAlto = 0.16; SeqT = 0; SeqVez = Vez; } // parte de onde a câmera já está
			SeqT += Dt; if (Vez != SeqVez) { SeqVez = Vez; if (SeqT > 0.5) { SeqT = 0; SeqQual = (SeqQual + 1) % UE_ARRAY_COUNT(Angulos); } } // golpes em rajada não a deixam tonta
			const FAngulo& O = Angulos[SeqQual]; const double z = FMath::Clamp(4.2 + Sep * 0.62, 4.7, 19.0) * O.Perto * (bDividida ? 1.15 : 1.0), Abre = FMath::DegreesToRadians(O.Lado + 1.5 * FMath::Clamp(Sep - 10, 0.0, 16.0));
			auto Lugar_ = [&](double g, double e) { return Meio + dk::V(sin(g) * cos(e), sin(e), cos(g) * cos(e)) * z; };
			dk::V Linha(Q.manda.x, 0, Q.manda.z); if (Linha.tam2() < 0.06) Linha = Q.frente; const double Base = std::atan2(-Linha.x, -Linha.z); double Melhor = 1e9, Falta = 0;
			for (const double g : { Base + Abre, Base - Abre, Base + UE_DOUBLE_PI - Abre, Base + UE_DOUBLE_PI + Abre }) // das quatro diagonais, a mais perto de onde ela já está e sem nada na frente
			{
				const double d = std::atan2(sin(g - SeqGiro), cos(g - SeqGiro)), c = FMath::Abs(d) + 2.2 * (1 - P.livreAte(Meio, Lugar_(g, 0.16), 0.4)); if (c < Melhor) { Melhor = c; Falta = d; }
			}
			const double Ritmo = 1 - exp(-Dt * 4.6); SeqGiro += Falta * Ritmo; SeqAlto += (FMath::Clamp(O.Alto - Q.manda.y * 0.42, -0.38, 0.72) - SeqAlto) * Ritmo; SeqRola += (O.Rola - SeqRola) * Ritmo; RolaTroca = FMath::DegreesToRadians(SeqRola);
			Alvo.set(M.x, M.y + 1.2, M.z); qPos = Lugar_(SeqGiro, SeqAlto); qPos.y = FMath::Max(qPos.y, Solo(qPos)); qOlha = Meio; fov = (bDividida ? 64 : 60) + 6 * Pressa; k = FMath::Min(26.0, 6 + 42 * Q.total); // entra suave e depois não os deixa escapar
		}
		else if (P.choque.ativo)
		{
			const double l = FMath::Min(dist * 0.75 + 5, 40.0); auto Filma = [&](int32 i) { const double s = i % 2 ? 1 : -1; return dk::V(A.x + dx * 0.4 - fz * l * s, FMath::Max(1.0, (A.y + B.y) / 2 + 3 + l * 0.12) + (i - 1) / 2 * 7.0, A.z + dz * 0.4 + fx * l * s); };
			if (!Choque) for (Choque = 1; Choque < 6; Choque++) if (const dk::V F = Filma(Choque); P.livreAte(A + dk::V(0, 1.4, 0), F, 0.3) >= 1 && P.livreAte(B + dk::V(0, 1.4, 0), F, 0.3) >= 1 && P.livreAte(dk::V(A.x + dx * 0.3, A.y + dy * 0.3 + 1.4, A.z + dz * 0.3), F, 0.3) >= 1 && P.livreAte(dk::V(A.x + dx * 0.5, A.y + dy * 0.5 + 1.4, A.z + dz * 0.5), F, 0.3) >= 1 && P.livreAte(dk::V(A.x + dx * 0.7, A.y + dy * 0.7 + 1.4, A.z + dz * 0.7), F, 0.3) >= 1) break; // o primeiro lugar, dos dois lados e cada vez mais alto, de onde se veem os dois e o caminho entre eles
			qPos = Filma(Choque); qOlha.set(A.x + dx / 2, A.y + dy / 2 + 1, A.z + dz / 2); k = 5;
		}
		else if (((a.raio && !a.raio->fogo) || (a.estado == dk::Est::chidori && a.golpeT && !a.golpeT->fase) || (a.estado == dk::Est::especial && a.t < 0.78)) && !P.op.demo && !bLivre) { if (!bClose) corte = bClose = true; if (a.cfg.olhos && a.raio) // o calor nasce em volta dos olhos: a câmera chega no rosto
			{
				const double h = a.cfg.altura, z = 1.9 - a.t * 0.75; qPos.set(A.x + fx * z + fz * -0.75, A.y + h * 0.76, A.z + fz * z + fx * 0.75); qOlha.set(A.x + fx * 0.12, A.y + h * 0.78, A.z + fz * 0.12); fov = 42;
			}
			else { const double z = 3.1 - a.t * 0.8; qPos.set(A.x + fx * z + fz * -1.5, A.y + 1.25, A.z + fz * z + fx * 1.5); qOlha.set(A.x, A.y + 1.2, A.z); fov = 50; } }
		else if (bClose) { bClose = false; corte = true; }
		if (!P.choque.ativo) Choque = 0;
		if (bLivre) GiroPedra = QuerGiro = 0; // com ela livre, ninguém gira a câmera além de quem joga: atrás de uma parede, só chega mais perto
		else if (Cq) GiroPedra = QuerGiro = 0;
		else if (!P.choque.ativo && !P.troca.ativo && !bClose) // pedra atrás dele: dá a volta até um lado de onde se veja o lutador
		{
			auto Gira = [&](double g) { const double x = qPos.x - A.x, z = qPos.z - A.z; return dk::V(A.x + x * cos(g) - z * sin(g), qPos.y, A.z + x * sin(g) + z * cos(g)); };
			const double l = (qPos - Alvo).tam(); double Melhor = 1e9, Vai = 0;
			for (const double g : { 0.0, 0.35, -0.35, 0.7, -0.7, 1.1, -1.1, 1.5, -1.5 }) if (const double c = FMath::Max(0.0, 3.4 - P.livreAte(Alvo, Gira(g), 0.6) * l) * 1.6 + FMath::Abs(g) * 0.9 - (g * QuerGiro > 0 || g == QuerGiro ? 0.3 : 0.0); c < Melhor) { Melhor = c; Vai = g; } // prefere o lado em que já está, para não ficar trocando
			QuerGiro = Vai; const bool bAperto = P.livreAte(Alvo, Gira(GiroPedra), 0.3) * l < 1.4; GiroPedra += (QuerGiro - GiroPedra) * (corte ? 1 : 1 - exp(-Dt * (bAperto ? 14.0 : 5.0)));
			if (FMath::Abs(GiroPedra) > 0.002) { qPos = Gira(GiroPedra); qOlha.rumo(dk::V(A.x, A.y + 1.15, A.z), FMath::Min(0.6, FMath::Abs(GiroPedra) * 0.45)); }
		}
	}
	Rato = FVector2D::ZeroVector;
	if (!((qPos - qOlha).tam2() < 1e12)) { qPos = Pos; qOlha = Olha; } // conta que deu errado (NaN): fica onde está. Se entrasse em Pos, a tela ficaria preta para sempre
	const bool bPedras = P.cena ? !P.cena->final && P.cena->relogio <= 0.0 : !(Tr && Tr->cfg.soberano) && !bPlaneta, bSolta = !P.choque.ativo || !bNele; if (!bNele) Alvo = qOlha; // nas cenas é a pedra que sai da frente (ADKArena::Atualizar), e a transformação do Soberano escolhe os lugares dela
	if (bPedras && !corte && (Pos - qPos).tam() > 6 && P.livreAte(qPos, Pos, 0.2, false) < 1) corte = true; // muito longe, com pedra no caminho: pula em vez de atravessar
	bCortou = corte; Pos.rumo(qPos, corte ? 1 : 1 - exp(-Dt * k)); Olha.rumo(qOlha, corte ? 1 : 1 - exp(-Dt * (k + 4))); Rola = P.cena ? Rola + (qRola - Rola) * (corte ? 1 : 1 - exp(-Dt * k)) : 0; bPronta = true;
	if (!P.pedraEm(Pos, 0.2)) Pos.y = FMath::Max(0.3, Pos.y);
	dk::V C = Pos;
	if (bPedras && bSolta) { const double Ate = P.livreAte(Alvo, Pos, 0.3, false); Livre = corte ? Ate : FMath::Min(Ate, Livre + (Ate - Livre) * (1 - exp(-Dt * 4.0))); C = Alvo + (Pos - Alvo) * Livre; } else Livre = 1; // chega para a frente da pedra na hora e recua devagar. Tronco não a puxa: ela dá a volta nele (GiroPedra) e, enquanto isso, ele some em pontilhado (some.hlsl)
	if (Quem == 0) P.camera = C; TTremor += Dt; const double t = P.tremor * 0.35;
	C.x += (sin(TTremor * 47) + sin(TTremor * 83 + 2)) * 0.25 * t; C.y += (sin(TTremor * 59 + 1) + sin(TTremor * 71 + 4)) * 0.25 * t;
	if (P.gelo > GeloAntes + 0.02 && !P.cena) for (const dk::Lutador* Q : P.l) if (Q->estado == dk::Est::ataque && Q->conectou) { SocoVel += Q->d3 * (FMath::Clamp(P.gelo * 34.0, 1.4, 6.0) * (bDividida ? 0.6 : 1.0)); break; }
	GeloAntes = P.gelo; if (P.cena || corte) { Soco = dk::V(); SocoVel = dk::V(); }
	for (int32 i = 0, N = FMath::Clamp(FMath::CeilToInt32(Dt / 0.008f), 1, 8); i < N; i++) { const double H = FMath::Min(static_cast<double>(Dt), 0.064) / N; SocoVel -= (Soco * 676.0 + SocoVel * 24.0) * H; Soco += SocoVel * H; }
	C.x += Soco.x; C.y += Soco.y * 0.6; C.z += Soco.z;
	Pressa = corte && QuerPressa <= 0 ? 0 : Pressa + (QuerPressa - Pressa) * (1 - exp(-Dt * (QuerPressa > Pressa ? 9.0 : 5.0))); Embalo *= exp(-Dt * 4.0); if (P.cena) Pressa = Embalo = 0;
	if (const double v = Pressa * (a.rompeu ? 0.022 : 0.009); v > 0.0005) { C.x += (sin(TTremor * 41 + 1) + sin(TTremor * 67)) * 0.5 * v; C.y += (sin(TTremor * 53 + 3) + sin(TTremor * 79 + 2)) * 0.5 * v; } // o vento batendo em quem filma
	if (P.gelo > 0.1 && !P.cena) fov -= 7; // nos golpes fortes a câmera entra no impacto
	Fov += (fov - Fov) * (corte ? 1 : 1 - exp(-Dt * 7.0));
	Lugar = DK::Lugar(C); Giro = (DK::Lugar(Olha) - Lugar).Rotation(); Giro.Roll = -Rola + FMath::RadiansToDegrees(RolaTroca);
	const FVector Corre = DK::Dir(a.vel) * Pressa; const double QuerDeita = FMath::Clamp(FVector::DotProduct(Corre, FRotationMatrix(Giro).GetUnitAxis(EAxis::Y)) / 40.0, -1.0, 1.0) * 4.0; // deita para o lado da curva, como quem filma de um avião
	Inclina = P.cena || corte ? 0 : Inclina + (QuerDeita - Inclina) * (1 - exp(-Dt * 5.0)); Giro.Roll += Inclina;
	const FRotationMatrix Eixos(Giro); const FVector QuerVento(FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::Y)), FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::Z)), FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::X)));
	Vento = Pressa <= 0 ? FVector::ZeroVector : Vento + (QuerVento - Vento) * (corte ? 1 : 1 - exp(-Dt * 14.0));
	Abertura = FMath::RadiansToDegrees(2.0 * std::atan(std::tan(FMath::DegreesToRadians(Fov) / 2) * Proporcao)); // lá a abertura é medida na vertical
}
