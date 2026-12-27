#include "DKCamera.h"
#include "Regras/Cena.h"

void FDKCamera::Atualizar(dk::Partida& P, int32 Quem, float Dt, float Proporcao, bool bDividida)
{
	using std::sin; using std::cos; using std::exp;
	// lugares entre um passo e outro das regras, como na imagem
	auto Onde = [&P](const dk::Lutador& L) { dk::V V = L.pos; if ((L.pos - L.posAntes).tam() < 1.8) { V = L.posAntes; V.rumo(L.pos, P.entre); } return V; };
	const dk::Lutador &a = *P.l[Quem], &b = *P.l[1 - Quem]; const dk::V A = Onde(a), B = Onde(b); const dk::Entrada& E = P.entradas[Quem];
	if (bCena && !P.cena) { bCena = false; Soltar(); }
	dk::V qPos, qOlha; double fov = bDividida ? 64 : 58, k = 9; bool corte = !bPronta;
	if (P.cena && !P.cena->final && P.cena->relogio <= 0.0 && bPronta) { qPos = Pos; qOlha = Olha; fov = Fov; } // o golpe que abre a cena para a imagem antes de ela dizer onde filma: até lá, a câmera espera
	else if (P.cena) // a cena diz onde a câmera fica
	{
		auto& C = P.cena->cam; qPos = C.posAntes; qPos.rumo(C.pos, P.entre); qOlha = C.olhaAntes; qOlha.rumo(C.olha, P.entre); fov = C.fov; k = C.k; corte = corte || C.corte; C.corte = false; bCena = true;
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
		else { const double g = std::atan2(v.dir.x, v.dir.z) + 0.35; qPos.set(W.x + sin(g) * 3.4, W.y + 1.2, W.z + cos(g) * 3.4); qOlha.set(W.x, W.y + 1.15, W.z); fov = 46; k = 4; }
	}
	else
	{
		if (Falando >= 0) { Falando = -1; corte = true; }
		const double alvoYaw = std::atan2(a.dir.x, a.dir.z), dif = std::atan2(sin(alvoYaw - Yaw), cos(alvoYaw - Yaw)); Yaw += dif * (1 - exp(-Dt * 8.0));
		// analógico direito espia em volta; ao soltar, a câmera volta a mirar o rival
		const double kc = 1 - exp(-Dt * 6.0); GiroOlho += (E.camX * -1.5 - GiroOlho) * kc; Alto += (E.camY * 2.4 - Alto) * kc;
		const double fx = sin(Yaw + GiroOlho), fz = cos(Yaw + GiroOlho), dx = B.x - A.x, dy = B.y - A.y, dz = B.z - A.z, dist = FMath::Max((B - A).tam(), 0.001), perto = FMath::Max(0.0, 1 - dist / 9), inc = FMath::Clamp(dy / dist, -0.75, 0.75);
		const double atras = 4.3 + perto * 1.1 - FMath::Abs(inc) * 0.9, ld = (0.95 + perto * 1.9) * (bDividida ? 0.62 : 1.0);
		qPos.set(A.x - fx * atras - fz * ld, FMath::Max(0.35, A.y + 2.15 - inc * 4.2 + Alto), A.z - fz * atras + fx * ld);
		const double m = FMath::Min(dist, 16.0) * 0.5 / dist; qOlha.set(A.x + dx * m, A.y + 1.15 + dy * m, A.z + dz * m);
		if (a.dashing) fov = bDividida ? 73 : 68;
		if (a.vel.tam2() > 400) k = 20;
		if (a.raio && a.raio->fogo) { qPos.x -= fx * 1.4 + fz * 1.1; qPos.z -= fz * 1.4 - fx * 1.1; qPos.y += 0.5; fov = 64; }
		if (P.choque.ativo) { const double l = FMath::Min(dist * 0.75 + 5, 40.0); qPos.set(A.x + dx * 0.4 - fz * l, FMath::Max(1.0, (A.y + B.y) / 2 + 3 + l * 0.12), A.z + dz * 0.4 + fx * l); qOlha.set(A.x + dx / 2, A.y + dy / 2 + 1, A.z + dz / 2); k = 5; }
		else if (((a.raio && !a.raio->fogo) || (a.estado == dk::Est::especial && a.t < 0.78)) && !P.op.demo) { if (!bClose) corte = bClose = true; if (a.cfg.olhos && a.raio) // o calor nasce em volta dos olhos: a câmera chega no rosto
			{
				const double h = a.cfg.altura, z = 1.9 - a.t * 0.75; qPos.set(A.x + fx * z + fz * -0.75, A.y + h * 0.76, A.z + fz * z + fx * 0.75); qOlha.set(A.x + fx * 0.12, A.y + h * 0.78, A.z + fz * 0.12); fov = 42;
			}
			else { const double z = 3.1 - a.t * 0.8; qPos.set(A.x + fx * z + fz * -1.5, A.y + 1.25, A.z + fz * z + fx * 1.5); qOlha.set(A.x, A.y + 1.2, A.z); fov = 50; } }
		else if (a.estado == dk::Est::transformando && a.corpo && !P.op.demo) // primeiro o olho mudando, de perto; quando o raio cai, corta para o corpo inteiro
		{
			const bool bRaio = a.t >= P.R.transRaio; if (!bClose || bRaio != bAberto) corte = bClose = true; bAberto = bRaio;
			if (bRaio) { qPos.set(A.x + fx * 4.2 + fz * 1.2, A.y + 0.9, A.z + fz * 4.2 - fx * 1.2); qOlha.set(A.x, A.y + 1.25, A.z); fov = 56; k = 5; }
			else { const dk::V O = a.corpo->rosto(-1); const double z = 0.95 - 0.5 * FMath::SmoothStep(0.0, 0.8, a.t); qPos.set(O.x + a.dir.x * z + a.dir.z * z * 0.25, O.y + 0.02, O.z + a.dir.z * z - a.dir.x * z * 0.25); qOlha = O; fov = 30; k = 14; }
		}
		else if (bClose) { bClose = false; corte = true; }
	}
	bCortou = corte; Pos.rumo(qPos, corte ? 1 : 1 - exp(-Dt * k)); Olha.rumo(qOlha, corte ? 1 : 1 - exp(-Dt * (k + 4))); bPronta = true;
	if (!P.pedraEm(Pos, 0.2)) Pos.y = FMath::Max(0.3, Pos.y);
	if (Quem == 0) P.camera = Pos; TTremor += Dt; const double t = P.tremor * 0.35; dk::V C = Pos;
	C.x += (sin(TTremor * 47) + sin(TTremor * 83 + 2)) * 0.25 * t; C.y += (sin(TTremor * 59 + 1) + sin(TTremor * 71 + 4)) * 0.25 * t;
	Fov += (fov - Fov) * (corte ? 1 : 1 - exp(-Dt * 7.0));
	Lugar = DK::Lugar(C); Giro = (DK::Lugar(Olha) - Lugar).Rotation();
	Abertura = FMath::RadiansToDegrees(2.0 * std::atan(std::tan(FMath::DegreesToRadians(Fov) / 2) * Proporcao)); // lá a abertura é medida na vertical
}
