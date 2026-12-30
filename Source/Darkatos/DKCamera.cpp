#include "DKCamera.h"
#include "Regras/Cena.h"
#include "Misc/App.h"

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
		const dk::Regras& R = P.R; const double T = Tr->t; const int32 Qual = T < 0.95 ? 1 : T < R.soberEspaco ? 2 : T < R.soberCarga + 0.2 ? 3 : T < R.soberOlhar ? 4 : T < R.soberTroca ? 5 : T < R.soberDesce ? 6 : T < R.soberCai ? 7 : 8; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x), Base(Tr->decolou.x, Tr->piso, Tr->decolou.z); auto Suave = [T](double De, double Ate) { return FMath::SmoothStep(De, Ate, T); }; // S: a esquerda dele, que é a de quem filma de trás. Base: de onde saiu e onde cai
		auto DoChao = [&](double Frente, double Lado, double Alto, const dk::V& Meio) // escolhe o lado sem pedra na frente; se os dois têm, chega mais perto
		{
			auto Poe = [&](double s) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado * s); V.y += Alto; return V; };
			const double a1 = P.livreAte(Meio, Poe(1), 0.3), a2 = P.livreAte(Meio, Poe(-1), 0.3); const bool b2 = a2 > a1 + 0.01; return Meio + (Poe(b2 ? -1 : 1) - Meio) * FMath::Max(0.35, b2 ? a2 : a1);
		};
		auto DeTras = [&](double d, double Lado, double e = 0.27) { qPos = Q; qPos.soma(F, -d * cos(e)); qPos.soma(S, Lado); qPos.y += 1.12 + d * sin(e); qOlha = Q; qOlha.y += 1.12; }; // de cima o bastante para o horizonte passar na altura do peito e o sol ficar atrás dele
		if (Qual == 1) { const dk::V O = Tr->corpo->rosto(0); const double q = Suave(0.0, 0.95); qPos = O; qPos.soma(F, 0.98 - 0.36 * q); qPos.soma(S, 0.20); qPos.y -= 0.12; qOlha = O; qOlha.y -= 0.02; fov = 26; k = 60; }
		else if (Qual == 2) // do chão: ele treme, agacha e some no céu; quem filma só levanta a cabeça
		{
			dk::V Meio = Base; Meio.y = FMath::Max(Tr->piso, Tr->ergueu) + 1.05; qPos = DoChao(2.5 - 0.3 * Suave(0.95, R.soberPunho), 1.5, -0.78, Meio); qOlha = Q; qOlha.y += 0.95; fov = 52 - 20 * Suave(R.soberPunho + 0.4, R.soberEspaco); k = 40;
		}
		else if (Qual == 3) // sobe colada nele, olhando para cima; lá no alto nivela, a curva da Terra e o sol entram no quadro, e sem cortar vira o quadro da cena: ele de costas, os braços se abrindo, o sol e a Terra na frente
		{
			const double Falta = 1 - Suave(R.soberEspaco + 0.55, R.soberEspaco + 2.0), Fugiu = Suave(R.soberEspaco, R.soberEspaco + 0.8); // Fugiu: sai na frente e quem filma o alcança
			DeTras(3.6 + 4.2 * Suave(R.soberOrbita - 0.4, R.soberCarga + 0.2) + Falta * (1.1 * Fugiu - 0.9), 0.55 * (1 - Suave(R.soberOrbita, R.soberCarga)) + 1.25 * Falta, 0.27 - 1.22 * Falta); fov = 40 + 14 * Falta; k = T < R.soberOrbita ? 400 : 30; // ele passa de 100 m/s: qualquer atraso o tiraria do quadro
		}
		else if (Qual == 4) // pela frente, de lado, dando a volta: o sol bate no peito e os braços jogam sombra
		{
			const double q = (T - R.soberCarga - 0.2) / (R.soberOlhar - R.soberCarga - 0.2), g = 1.12 - 0.42 * q, d = 3.7 - 0.9 * q; qPos = Q; qPos.soma(F, cos(g) * d); qPos.soma(S, -sin(g) * d); qPos.y += 0.75 + 0.25 * q; qOlha = Q; qOlha.y += 1.22 + 0.10 * q; fov = 38; k = 30;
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
	else if (Tr && Tr->cfg.lendario) // o Raff Lendário: os joelhos no chão, o rosto entre as mãos, os raios vazando com a câmera em volta, o grito de perto, o chão se abrindo visto de cima, a coluna até o céu, os olhos brancos se abrindo e o rugido
	{
		const dk::Regras& R = P.R; const double T = Tr->t, Perto1 = 1.25, Longe1 = R.lendaGrito + 0.95; const int32 Qual = T < Perto1 ? 1 : T < R.lendaVaza ? 2 : T < R.lendaGrito ? 3 : T < Longe1 ? 4 : T < R.lendaColuna ? 5 : T < R.lendaTroca ? 6 : T < R.lendaEstouro ? 7 : 8; corte = corte || Qual != Plano; Plano = Qual;
		const dk::V Q = Onde(*Tr), F = Tr->rumoSol, S(F.z, 0, -F.x); auto Suave = [T](double De, double Ate) { return FMath::SmoothStep(De, Ate, T); }; dk::V Meio = Q; Meio.y += 1.1; // S: a esquerda dele
		auto Livre = [&](double Frente, double Lado, double Alto_, double Menos) // escolhe o lado sem pedra nem parede na frente; se os dois têm, chega mais perto
		{
			auto Poe = [&](double s) { dk::V V = Meio; V.soma(F, Frente); V.soma(S, Lado * s); V.y += Alto_; return V; };
			const double a1 = P.livreAte(Meio, Poe(1), 0.3), a2 = P.livreAte(Meio, Poe(-1), 0.3); const bool b2 = a2 > a1 + 0.01; dk::V V = Meio + (Poe(b2 ? -1 : 1) - Meio) * FMath::Max(Menos, b2 ? a2 : a1); V.y = FMath::Max(V.y, Tr->piso + 0.3); return V;
		};
		if (Qual == 1) { qPos = Livre(4.4 - 0.7 * T, 1.7, -0.7, 0.4); qOlha = Q; qOlha.y += 0.85; fov = 48; k = 30; }
		else if (Qual == 2) { const dk::V O = Tr->corpo->rosto(0); const double q = (T - Perto1) / (R.lendaVaza - Perto1); qPos = O; qPos.soma(F, 1.45 - 0.45 * q); qPos.soma(S, 0.5 - 0.25 * q); qPos.y = FMath::Max(qPos.y - 0.42, Tr->piso + 0.22); qOlha = O; fov = 34; k = 14; }
		else if (Qual == 3) { const double q = (T - R.lendaVaza) / (R.lendaGrito - R.lendaVaza), g = 0.9 - 1.5 * q, d = 3.6 + 2.2 * q; qPos = Livre(cos(g) * d, sin(g) * d, -0.35 + 0.5 * q, 0.45); qOlha = Q; qOlha.y += 1.0; fov = 56; k = 30; }
		else if (Qual == 4) { const double q = Suave(R.lendaGrito, Longe1); qPos = Livre(1.9 + 1.1 * q, 0.55, -0.45, 0.4); qOlha = Q; qOlha.y += 1.35; fov = 66 - 8 * q; k = 40; }
		else if (Qual == 5) { const double q = (T - Longe1) / (R.lendaColuna - Longe1); qPos = Livre(9 + 8 * q, 7 + 5 * q, 3.2 + 4.6 * q, 0.35); qOlha = Q; qOlha.y += 0.8; fov = 60; k = 30; }
		else if (Qual == 6) { const double q = (T - R.lendaColuna) / (R.lendaTroca - R.lendaColuna); qPos = Livre(24 + 7 * q, 13, 0.6 + 1.2 * q, 0.35); qOlha = Q; qOlha.y += 9 + 3 * q; fov = 70; k = 30; }
		else if (Qual == 7) { const dk::V O = Tr->corpo->rosto(0); const double q = Suave(R.lendaTroca + 0.3, R.lendaTroca + 1.35), Sai = Suave(R.lendaEstouro - 0.55, R.lendaEstouro); qPos = O; qPos.soma(F, 1.5 - 0.72 * q + 0.7 * Sai); qPos.soma(S, 0.34 - 0.20 * q); qPos.y += -0.20 + 0.12 * q - 0.2 * Sai; qOlha = O; qOlha.y -= 0.01; fov = 32 - 6 * q + 12 * Sai; k = 16; }
		else { const double q = 1 - exp(-(T - R.lendaEstouro) * 2.6); qPos = Livre(2.2 + 4.6 * q, 1.0 + 1.6 * q, -0.55, 0.4); qOlha = Q; qOlha.y += 1.25; fov = 64 - 8 * q; k = 40; }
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
	else if (P.fase == dk::Fase::intro && P.quemFala >= 0) // a conversa antes da luta: de perto, em quem fala
	{
		const dk::Lutador& q = *P.l[P.quemFala]; const dk::V Q = Onde(q); const double h = q.cfg.altura, g = std::atan2(q.dir.x, q.dir.z) + 0.4, d = 2.7 - FMath::Min(0.5, P.tFase * 0.12);
		qPos.set(Q.x + sin(g) * d, Q.y + h * 0.72, Q.z + cos(g) * d); qOlha.set(Q.x, Q.y + h * 0.8, Q.z); fov = 40; k = 6; corte = corte || Falando != P.quemFala; Falando = P.quemFala;
	}
	else if (P.fase == dk::Fase::ko || P.fase == dk::Fase::fim)
	{
		const dk::Lutador &v = *P.vencedor, &q = *v.alvo; const dk::V Q = Onde(q), W = Onde(v);
		if (P.tFase < 2) { const double g = P.tFase * 0.5; qPos.set(Q.x + sin(Yaw + 2 + g) * 6, Q.y + 2.4, Q.z + cos(Yaw + 2 + g) * 6); qOlha.set(Q.x, Q.y + 0.9, Q.z); k = 5; }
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
		const bool bLivre = a.olhoLivre() && !P.troca.ativo && !P.choque.ativo; // solta do rival: quem gira é o mouse, o analógico direito ou Q e E. As disputas têm enquadramento próprio
		if (bLivre)
		{
			const double Real = Dt > 0 ? FMath::Min(FApp::GetDeltaTime(), 0.1) : 0.0, GiraX = E.camX * 2.8 * Real + Rato.X * 0.0026, GiraY = E.camY * 1.9 * Real + /* na câmera lenta do Treino ela gira na velocidade de sempre */ Rato.Y * 0.0022; Yaw -= GiraX; Sobe = FMath::Clamp(Sobe + GiraY, -0.75, 1.25);
			TMexeu = GiraX != 0 || GiraY != 0 ? 0 : TMexeu + Dt; if (const double v = std::hypot(a.vel.x, a.vel.z); TMexeu > 0.9 && v > 4 && a.estado == dk::Est::livre) Yaw += sin(std::atan2(a.vel.x, a.vel.z) - Yaw) * FMath::Min(1.0, v / 14) * FMath::Min(1.0, (TMexeu - 0.9) * 2) * 0.9 * Dt; // sem ninguém mexer, vai entrando devagar atrás de quem corre; de frente para ela, não gira
			Yaw = std::atan2(sin(Yaw), cos(Yaw));
		}
		else { const double alvoYaw = a.olhoLivre() ? std::atan2(B.x - A.x, B.z - A.z) : std::atan2(a.dir.x, a.dir.z), dif = std::atan2(sin(alvoYaw - Yaw), cos(alvoYaw - Yaw)); Yaw += dif * (1 - exp(-Dt * 8.0)); }
		// analógico direito espia em volta; ao soltar, a câmera volta a mirar o rival
		const double kc = 1 - exp(-Dt * 6.0); GiroOlho += ((bLivre ? 0 : E.camX * -1.5) - GiroOlho) * (bLivre ? 1 : kc); Alto += ((bLivre ? 0 : E.camY * 2.4) - Alto) * kc; P.l[Quem]->olho = Yaw;
		const double fx = sin(Yaw + GiroOlho), fz = cos(Yaw + GiroOlho), dx = B.x - A.x, dy = B.y - A.y, dz = B.z - A.z, dist = FMath::Max((B - A).tam(), 0.001), perto = FMath::Max(0.0, 1 - dist / 9), inc = FMath::Clamp(dy / dist, -0.75, 0.75);
		const double atras = 4.3 + perto * 1.1 - FMath::Abs(inc) * 0.9, ld = (0.95 + perto * 1.9) * (bDividida ? 0.62 : 1.0);
		auto Solo = [&P, &A](const dk::V& O) { const double T = P.terraEm(O.x, O.z); return T + 0.35 + 0.55 * FMath::Max(0.0, T - A.y - 0.3); }; // o chão debaixo da câmera; se ele está numa cratera e ela ficou na beira, sobe para olhar lá dentro
		qPos.set(A.x - fx * atras - fz * ld, A.y + 2.15 - inc * 4.2 + Alto, A.z - fz * atras + fx * ld); qPos.y = FMath::Max(qPos.y, Solo(qPos));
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
		if (P.troca.ativo) // de lado, bem perto, atrás dos dois quando mudam de lugar; se uma pedra tapa, filma do outro lado
		{
			const double z = 5.4 - 0.18 * P.troca.passo; Alvo.set((A.x + B.x) / 2, (A.y + B.y) / 2 + 1.2, (A.z + B.z) / 2);
			auto Filma = [&](double s) { return dk::V(Alvo.x - fz * z * s - fx * 0.5, FMath::Max(0.6, (A.y + B.y) / 2 + 1.5), Alvo.z + fx * z * s - fz * 0.5); };
			qPos = Filma(P.livreAte(Alvo, Filma(1), 0.3) < 1 && P.livreAte(Alvo, Filma(-1), 0.3) >= 1 ? -1 : 1); qOlha.set(Alvo.x, Alvo.y - 0.45, Alvo.z); fov = 52; k = 11;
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
	if (bPedras && !corte && (Pos - qPos).tam() > 6 && P.livreAte(qPos, Pos, 0.2) < 1) corte = true; // muito longe, com pedra no caminho: pula em vez de atravessar
	bCortou = corte; Pos.rumo(qPos, corte ? 1 : 1 - exp(-Dt * k)); Olha.rumo(qOlha, corte ? 1 : 1 - exp(-Dt * (k + 4))); Rola = P.cena ? Rola + (qRola - Rola) * (corte ? 1 : 1 - exp(-Dt * k)) : 0; bPronta = true;
	if (!P.pedraEm(Pos, 0.2)) Pos.y = FMath::Max(0.3, Pos.y);
	dk::V C = Pos;
	if (bPedras && bSolta) { const double Ate = P.livreAte(Alvo, Pos, 0.3); Livre = corte ? Ate : FMath::Min(Ate, Livre + (Ate - Livre) * (1 - exp(-Dt * 4.0))); C = Alvo + (Pos - Alvo) * Livre; } else Livre = 1; // chega para a frente da pedra na hora e recua devagar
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
	Lugar = DK::Lugar(C); Giro = (DK::Lugar(Olha) - Lugar).Rotation(); Giro.Roll = -Rola;
	const FVector Corre = DK::Dir(a.vel) * Pressa; const double QuerDeita = FMath::Clamp(FVector::DotProduct(Corre, FRotationMatrix(Giro).GetUnitAxis(EAxis::Y)) / 40.0, -1.0, 1.0) * 4.0; // deita para o lado da curva, como quem filma de um avião
	Inclina = P.cena || corte ? 0 : Inclina + (QuerDeita - Inclina) * (1 - exp(-Dt * 5.0)); Giro.Roll += Inclina;
	const FRotationMatrix Eixos(Giro); const FVector QuerVento(FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::Y)), FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::Z)), FVector::DotProduct(Corre, Eixos.GetUnitAxis(EAxis::X)));
	Vento = Pressa <= 0 ? FVector::ZeroVector : Vento + (QuerVento - Vento) * (corte ? 1 : 1 - exp(-Dt * 14.0));
	Abertura = FMath::RadiansToDegrees(2.0 * std::atan(std::tan(FMath::DegreesToRadians(Fov) / 2) * Proporcao)); // lá a abertura é medida na vertical
}
