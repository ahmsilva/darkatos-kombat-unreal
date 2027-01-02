#include "DKPose.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"

using namespace dkp;

namespace
{
	const FVector Ex(1, 0, 0), Ey(0, 1, 0), Ez(0, 0, 1); // no modelo: X é a esquerda do lutador, Y a frente, Z para cima
	FQuat Gx(float G) { return FQuat(Ex, FMath::DegreesToRadians(G)); }
	FQuat Gy(float G) { return FQuat(Ey, FMath::DegreesToRadians(G)); }
	FQuat Gz(float G) { return FQuat(Ez, FMath::DegreesToRadians(G)); }
	/** giro do corpo: primeiro cai de lado, depois inclina, depois vira */
	FQuat Corpo(float Frente, float Gira, float Lado) { return Gz(Gira) * Gx(-Frente) * Gy(-Lado); }
	/** o joelho nunca chega a travar: nos últimos 3% da perna o pé vai ficando para trás do alvo aos poucos. Com um limite seco, ele abria 17 graus em 2 cm e parava de estalo */
	float Estica(float Longe, float Toda)
	{
		const float De = Toda * 0.97f, Sobra = Toda * 0.9985f - De; return Longe <= De ? Longe : De + Sobra * (1.f - FMath::Exp((De - Longe) / Sobra));
	}
	/** leva a direção e a dobradiça de repouso para as novas */
	FQuat Encaixa(const FVector& De, const FVector& DobraDe, const FVector& Para, const FVector& DobraPara)
	{
		return FRotationMatrix::MakeFromZX(Para, DobraPara).ToQuat() * FRotationMatrix::MakeFromZX(De, DobraDe).ToQuat().Inverse();
	}
}

FDKPose FDKPose::Espelho() const
{
	FDKPose S = *this;
	for (int32 i = 0; i < PorLado; i++) { S.V[OmbroSobe + i] = V[OmbroSobe + PorLado + i]; S.V[OmbroSobe + PorLado + i] = V[OmbroSobe + i]; }
	for (int32 i : { int32(QuadrilX), int32(QuadrilGira), int32(QuadrilLado), int32(QuadrilTorce), int32(TroncoGira), int32(TroncoLado), int32(CabecaGira), int32(CabecaLado) }) S.V[i] = -V[i];
	return S;
}

void FDKPose::Limita()
{
	for (int32 l = 0; l < 2; l++)
	{
		const int32 B = l * PorLado;
		V[B + Cotovelo] = FMath::Clamp(V[B + Cotovelo], 2.f, 148.f); V[B + Joelho] = FMath::Clamp(V[B + Joelho], 2.f, 150.f);
		V[B + Planta] = FMath::Clamp(V[B + Planta], 0.f, 1.f); V[B + Pe] = FMath::Clamp(V[B + Pe], -25.f, 65.f);
	}
}

void FDKEsqueleto::Ler(const USkeletalMesh* Modelo)
{
	bValido = false; if (!Modelo) return;
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton();
	static const FName Nomes[Quantos] = { "Hips", "Spine", "Spine1", "Spine2", "Neck", "Head", "RightShoulder", "RightArm", "RightForeArm", "RightHand", "RightUpLeg", "RightLeg", "RightFoot", "RightToeBase", "LeftShoulder", "LeftArm", "LeftForeArm", "LeftHand", "LeftUpLeg", "LeftLeg", "LeftFoot", "LeftToeBase", "EspadaMao" };
	static const int32 Pais[Quantos] = { -1, Quadril, Coluna, Coluna1, Coluna2, Pescoco, Coluna2, OmbroD, BracoD, AnteD, Quadril, CoxaD, PernaD, PeD, Coluna2, OmbroE, BracoE, AnteE, Quadril, CoxaE, PernaE, PeE, MaoD };
	auto NoModelo = [&R](int32 i) { FTransform T = R.GetRefBonePose()[i]; for (int32 p = R.GetParentIndex(i); p != INDEX_NONE; p = R.GetParentIndex(p)) T = T * R.GetRefBonePose()[p]; return T; };
	for (int32 i = 0; i < Quantos; i++)
	{
		Indice[i] = R.FindBoneIndex(Nomes[i]); Pai[i] = Pais[i]; Alinha[i] = FQuat::Identity;
		if (Indice[i] == INDEX_NONE) { if (i != EspadaMao) return; continue; }
		Ref[i] = NoModelo(Indice[i]);
	}
	const int32 Raiz = R.GetParentIndex(Indice[Quadril]); const FTransform TR = Raiz == INDEX_NONE ? FTransform::Identity : NoModelo(Raiz); RefRaiz = TR.GetRotation(); RefRaizPos = TR.GetLocation();
	static const FName NArmTw[2] = { "RightArmTwist", "LeftArmTwist" }, NForeTw[2] = { "RightForeArmTwist", "LeftForeArmTwist" };
	for (int32 l = 0; l < 2; l++)
	{
		IndArmTwist[l] = R.FindBoneIndex(NArmTw[l]);
		RefArmTwist[l] = IndArmTwist[l] != INDEX_NONE ? NoModelo(IndArmTwist[l]).GetRotation() : FQuat::Identity;
		IndForeArmTwist[l] = R.FindBoneIndex(NForeTw[l]);
		RefForeArmTwist[l] = IndForeArmTwist[l] != INDEX_NONE ? NoModelo(IndForeArmTwist[l]).GetRotation() : FQuat::Identity;
	}
	for (int32 l = 0; l < 2; l++)
	{
		const int32 B = l ? BracoE : BracoD, C = l ? CoxaE : CoxaD;
		for (int32 i : { B, B + 1, C, C + 1 }) Alinha[i] = FQuat::FindBetweenVectors(Ref[i + 1].GetLocation() - Ref[i].GetLocation(), -Ez);
		Alinha[B + 2] = Alinha[B + 1]; // a mão segue o antebraço
	}
	bValido = true;
}

void FDKEsqueleto::Resolver(const FDKPose& P, float Piso, FCorpo& Corpo_, bool bSemChao) const
{
	FQuat (&G)[Quantos] = Corpo_.G; FVector (&L)[Quantos] = Corpo_.L;
	auto Leva = [&](int32 i) { L[i] = L[Pai[i]] + G[Pai[i]].RotateVector(Ref[i].GetLocation() - Ref[Pai[i]].GetLocation()); };
	G[Quadril] = Corpo(P[QuadrilFrente], P[QuadrilGira], P[QuadrilLado]) * Gz(P[QuadrilTorce]);
	L[Quadril] = Ref[Quadril].GetLocation() + FVector(-P[QuadrilX], P[QuadrilY], P[QuadrilZ]);
	static const float Parte[3] = { 0.26f, 0.34f, 0.4f };
	for (int32 i = 0; i < 3; i++) { G[Coluna + i] = G[Coluna + i - 1] * Corpo(P[TroncoFrente] * Parte[i], P[TroncoGira] * Parte[i], P[TroncoLado] * Parte[i]); Leva(Coluna + i); }
	G[Pescoco] = G[Coluna2] * Corpo(P[CabecaFrente] * 0.45f, P[CabecaGira] * 0.45f, P[CabecaLado] * 0.45f); Leva(Pescoco);
	G[Cabeca] = G[Pescoco] * Corpo(P[CabecaFrente] * 0.55f, P[CabecaGira] * 0.55f, P[CabecaLado] * 0.55f); Leva(Cabeca);
	float Fundo = FMath::Min(L[Quadril].Z - 13.f, L[Cabeca].Z - 6.f) - Piso;
	for (int32 l = 0; l < 2; l++)
	{
		const int32 V = l * PorLado, O = l ? OmbroE : OmbroD; const float S = l ? 1.f : -1.f; // X do modelo é a esquerda
		// a escápula acompanha o braço que sobe, como em gente
		const float Alto = FMath::Max(0.f, FMath::Max(FMath::Abs(P[V + BracoFrente]), P[V + BracoAbre]) - 70.f);
		G[O] = G[Coluna2] * Gz(S * P[V + OmbroFrente]) * Gy(-S * (P[V + OmbroSobe] + Alto * 0.22f)); Leva(O);
		const FQuat Braco = G[Coluna2] * Gx(P[V + BracoFrente]) * Gy(-S * P[V + BracoAbre]) * Gz(S * P[V + BracoTorce]), Ante = Braco * Gx(P[V + Cotovelo]);
		G[O + 1] = Braco * Alinha[O + 1]; Leva(O + 1);
		G[O + 2] = Ante * Gz(S * P[V + MaoTorce] * 0.45f) * Alinha[O + 2]; Leva(O + 2);
		G[O + 3] = Ante * Gz(S * P[V + MaoTorce]) * Gx(P[V + MaoDobra]) * Gy(-S * P[V + MaoVira]) * Alinha[O + 3]; Leva(O + 3);
		if (P[V + Planta] < 0.98f) Fundo = FMath::Min(Fundo, L[O + 3].Z - 7.f - Piso);
	}
	auto PernaSolta = [&](int32 l, FQuat* Q)
	{
		const int32 V = l * PorLado, C = l ? CoxaE : CoxaD; const float S = l ? 1.f : -1.f;
		const FQuat Coxa = G[Quadril] * Gx(P[V + CoxaFrente]) * Gy(-S * P[V + CoxaAbre]) * Gz(-S * P[V + CoxaTorce]), Perna = Coxa * Gx(-P[V + Joelho]);
		Q[0] = Coxa * Alinha[C]; Q[1] = Perna * Alinha[C + 1]; // as poses pedem até 65 graus de ponta, e um tornozelo solto não chega lá: de pé no ar ele só pende; com o corpo deitado, no voo rápido, estica mais
		const float Deitado = 1.f - FMath::Clamp(static_cast<float>(G[Quadril].RotateVector(Ez).Z), 0.f, 1.f), Pede = P[V + Pe], Pende = Pede <= 12.f ? Pede : 12.f + (Pede - 12.f) * FMath::Lerp(0.28f, 0.62f, Deitado), Solto = FMath::Max(0.f, Pende);
		Q[2] = Perna * Gx(-Pende) * Gy(S * Solto * 0.2f); Q[3] = Q[2] * Gx(Solto * 0.28f); // relaxado, a sola vira um pouco para dentro e os dedos não seguem a ponta
	};
	FQuat Solta[2][4];
	for (int32 l = 0; l < 2; l++) // a perna solta também não entra no chão
	{
		PernaSolta(l, Solta[l]); const int32 C = l ? CoxaE : CoxaD; if (P[l * PorLado + Planta] > 0.02f) continue;
		FVector A = L[Quadril] + G[Quadril].RotateVector(Ref[C].GetLocation() - Ref[Quadril].GetLocation());
		for (int32 i = 0; i < 3; i++) { A += Solta[l][i].RotateVector(Ref[C + i + 1].GetLocation() - Ref[C + i].GetLocation()); Fundo = FMath::Min(Fundo, A.Z - (i == 1 ? 8.f : i == 2 ? 2.f : 6.f) - Piso); }
	}
	if (Fundo < 0.f && !bSemChao) for (int32 i = 0; i < Quantos; i++) if (i < CoxaD || (i >= OmbroE && i < CoxaE)) L[i].Z -= Fundo;
	for (int32 l = 0; l < 2; l++)
	{
		const int32 V = l * PorLado, C = l ? CoxaE : CoxaD; const float S = l ? 1.f : -1.f, Peso = FMath::Clamp(P[V + Planta], 0.f, 1.f); FQuat* Q = Solta[l];
		Leva(C);
		if (Peso > 0.001f)
		{
			// o joelho vai para onde o pé aponta; os dois comprimentos da perna dão o ângulo
			const FQuat Rumo = FQuat::FindBetweenVectors(Ez, FVector(-S * P[V + ChaoFora], -P[V + ChaoFrente], 1.f)) * Gz(-S * P[V + PlantaGira]), GiroPe = Rumo * Gx(-P[V + PlantaPonta]); // a sola deita no chão inclinado
			const FVector Sola(0.f, 0.f, Ref[C + 2].GetLocation().Z), Ponta = Ref[C + 3].GetLocation() - Ref[C + 2].GetLocation(); // com a ponta apoiada o tornozelo sobe
			FVector Alvo = FVector(S * P[V + PlantaX], P[V + PlantaY], Piso + P[V + PlantaZ]) + Rumo.RotateVector(Sola);
			if (P[V + PlantaPonta] > 0.f) Alvo += Rumo.RotateVector(Ponta) - GiroPe.RotateVector(Ponta);
			const float A = (Ref[C + 1].GetLocation() - Ref[C].GetLocation()).Size(), B = (Ref[C + 2].GetLocation() - Ref[C + 1].GetLocation()).Size();
			FVector Vai = Alvo - L[C]; const float Longe = FMath::Max(12.f, Estica(Vai.Size(), A + B)); Vai = Vai.GetSafeNormal(KINDA_SMALL_NUMBER, -Ez);
			const FVector Frente = Gz(-S * P[V + PlantaGira] * 0.7f).RotateVector(Ey) + G[Quadril].RotateVector(Ey) * 0.35f + Ex * (S * 0.06f);
			FVector Dobra = FVector::CrossProduct(Vai, Frente).GetSafeNormal(KINDA_SMALL_NUMBER, Ex); if (Dobra.X < 0.f && FMath::Abs(P[V + PlantaGira]) < 80.f && FMath::Abs(P[QuadrilGira]) < 80.f) Dobra = -Dobra;
			const float Cos = FMath::Clamp((A * A + Longe * Longe - B * B) / (2.f * A * Longe), -1.f, 1.f); const FVector Coxa = FQuat(Dobra, FMath::Acos(Cos)).RotateVector(Vai);
			const FVector Joe = L[C] + Coxa * A, Perna = (L[C] + Vai * Longe - Joe).GetSafeNormal();
			const FVector D0 = (Ref[C + 1].GetLocation() - Ref[C].GetLocation()).GetSafeNormal(), D1 = (Ref[C + 2].GetLocation() - Ref[C + 1].GetLocation()).GetSafeNormal();
			const FQuat Ik[4] = { Encaixa(D0, Ex, Coxa, Dobra), Encaixa(D1, Ex, Perna, Dobra), GiroPe, P[V + PlantaPonta] > 0.f ? Rumo : GiroPe }; // na ponta do pé os dedos ficam no chão
			for (int32 i = 0; i < 4; i++) Q[i] = FQuat::Slerp(Q[i], Ik[i], Peso).GetNormalized();
		}
		for (int32 i = 0; i < 4; i++) { G[C + i] = Q[i]; if (i) Leva(C + i); }
	}
	G[EspadaMao] = G[MaoD] * Gx(-P[Fio]); L[EspadaMao] = L[MaoD];
}

void FDKEsqueleto::Braco(FCorpo& C, int32 Lado, const FDKAlvo& Alvo)
{
	if (Alvo.Peso <= 0.001f) return;
	const int32 B = Lado ? BracoE : BracoD; FVector* L = C.L; FQuat* G = C.G; const FVector D0 = L[B + 1] - L[B], D1 = L[B + 2] - L[B + 1]; const double U = D0.Size(), A = D1.Size();
	FVector Vai = Alvo.Punho - L[B]; const double Longe = FMath::Clamp(Vai.Size(), FMath::Abs(U - A) + 3.0, (U + A) * 0.998); Vai = Vai.GetSafeNormal(KINDA_SMALL_NUMBER, -Ez);
	const FVector Aponta = Alvo.Polo.IsNearlyZero() ? D0 : Alvo.Polo.GetSafeNormal() * U; FVector Lado_ = Aponta - Vai * FVector::DotProduct(Aponta, Vai); if (Lado_.SizeSquared() < 1.0) Lado_ = -Ez - Vai * FVector::DotProduct(-Ez, Vai); Lado_ = Lado_.GetSafeNormal(KINDA_SMALL_NUMBER, Ey);
	const double Cos = FMath::Clamp((U * U + Longe * Longe - A * A) / (2.0 * U * Longe), -1.0, 1.0); const FVector Cotovelo_ = Vai * (U * Cos) + Lado_ * (U * FMath::Sqrt(1.0 - Cos * Cos));
	const FVector N0 = FMath::Lerp(D0 / U, Cotovelo_ / U, static_cast<double>(Alvo.Peso)).GetSafeNormal(), N1 = FMath::Lerp(D1 / A, (Vai * Longe - Cotovelo_).GetSafeNormal(), static_cast<double>(Alvo.Peso)).GetSafeNormal();
	const FQuat Q0 = FQuat::FindBetweenNormals(D0 / U, N0), Q1 = FQuat::FindBetweenNormals(D1 / A, N1);
	G[B] = Q0 * G[B]; G[B + 1] = Q1 * G[B + 1]; G[B + 2] = Q1 * G[B + 2]; L[B + 1] = L[B] + N0 * U; L[B + 2] = L[B + 1] + N1 * A;
	if (!Lado) { G[EspadaMao] = Q1 * G[EspadaMao]; L[EspadaMao] = L[MaoD]; }
	if (Alvo.bMao) // o antebraço leva boa parte da volta da mão, como em gente: toda no pulso, a pele torce feito papel de bala
	{
		FQuat R = Alvo.Mao * G[B + 2].Inverse(); if (R.W < 0.0) R = FQuat(-R.X, -R.Y, -R.Z, -R.W); const double Volta = 2.0 * FMath::Atan2(R.X * N1.X + R.Y * N1.Y + R.Z * N1.Z, R.W);
		G[B + 1] = FQuat(N1, Volta * 0.7 * Alvo.Peso) * G[B + 1]; const FQuat Era = G[B + 2]; G[B + 2] = FQuat::Slerp(G[B + 2], Alvo.Mao, Alvo.Peso).GetNormalized(); if (!Lado) G[EspadaMao] = (G[B + 2] * Era.Inverse() * G[EspadaMao]).GetNormalized(); // o cabo vai com a mão
	}
}

void FDKEsqueleto::Juntar(FCorpo& C, float Peso) const
{
	if (Peso <= 0.001f || Indice[EspadaMao] == INDEX_NONE) return;
	FQuat* G = C.G; FVector* L = C.L; const auto Espelha = [](const FVector& X) { return FVector(-X.X, X.Y, X.Z); }; // a esquerda pega o cabo como a direita, espelhada
	const FVector Fio0 = Ref[EspadaMao].GetRotation().RotateVector(Ey), Palma = Ref[EspadaMao].GetLocation() - Ref[MaoD].GetLocation(), Fio1 = Espelha(Fio0), PalmaE = Espelha(Palma); // a lâmina corre no +Y do osso
	const double Alcanca = ((L[AnteE] - L[BracoE]).Size() + (L[MaoE] - L[AnteE]).Size()) * 0.985; FVector Rumo = G[EspadaMao].RotateVector(Fio0);
	for (int32 k = 0; k < 5; k++)
	{
		Rumo = G[EspadaMao].RotateVector(Fio0); const FQuat GE = FQuat::FindBetweenVectors(G[MaoE].RotateVector(Fio1), Rumo) * G[MaoE];
		FDKAlvo A; A.Peso = Peso; auto Mede = [&]() { A.Punho = L[MaoD] + G[MaoD].RotateVector(Palma) - Rumo * 11.0 - GE.RotateVector(PalmaE); }; Mede();
		if (const double Falta = (A.Punho - L[BracoE]).Size() - Alcanca; Falta > 0.0)
		{
			const FQuat GD = G[MaoD], GEsp = G[EspadaMao]; FDKAlvo B; B.Peso = 1.f; B.Punho = L[MaoD] + (L[BracoE] - A.Punho).GetSafeNormal() * (Falta * Peso);
			Braco(C, 0, B); G[MaoD] = GD; G[EspadaMao] = GEsp; Mede();
		}
		Braco(C, 1, A);
	}
	const FVector Era = G[MaoE].RotateVector(Fio1); G[MaoE] = FQuat::FindBetweenVectors(Era, FMath::Lerp(Era, Rumo, static_cast<double>(Peso)).GetSafeNormal(KINDA_SMALL_NUMBER, Rumo)) * G[MaoE];
}

FQuat FDKEsqueleto::Livrar(const FCorpo& C) const
{
	static const struct { int32 A, B; double R0, R1; } Pernas[] = { { CoxaD, PernaD, 17.5, 16.5 }, { PernaD, PeD, 16.5, 10 }, { PeD, DedoD, 10, 8 }, { CoxaE, PernaE, 17.5, 16.5 }, { PernaE, PeE, 16.5, 10 }, { PeE, DedoE, 10, 8 } }; // a grossura já conta a calça larga do Mario
	const FVector Fio0 = Ref[EspadaMao].GetRotation().RotateVector(Ey), Palma = Ref[EspadaMao].GetLocation() - Ref[MaoD].GetLocation(); FQuat T = FQuat::Identity;
	for (int32 k = 0; k < 10; k++)
	{
		const FQuat Mao = T * C.G[MaoD]; const FVector Cabo = C.L[MaoD] + Mao.RotateVector(Palma), Rumo = (T * C.G[EspadaMao]).RotateVector(Fio0); double Pior = 0.05, Gira = 0.0; FVector Eixo = FVector::ZeroVector;
		for (const auto& S : Pernas)
		{
			const FVector A = C.L[S.A], B = C.L[S.B], Osso = (B - A).GetSafeNormal(); FVector Na, Nela; FMath::SegmentDistToSegmentSafe(Cabo + Rumo * 8.0, Cabo + Rumo * 86.0, A, B, Na, Nela);
			const double U = FMath::Clamp((Nela - A).Size() / FMath::Max(1.0, (B - A).Size()), 0.0, 1.0), Entra = FMath::Lerp(S.R0, S.R1, U) + 1.5 - (Na - Nela).Size(); if (Entra <= Pior) continue;
			const FVector Vem = Cabo - Nela, Sai = Vem - Osso * FVector::DotProduct(Vem, Osso); FVector N = Na - Nela; N -= Osso * FVector::DotProduct(N, Osso); N = N.GetSafeNormal(); // sai sempre pelo lado em que está a mão
			if (N.IsNearlyZero() || FVector::DotProduct(N, Sai) < 0.0) { N = FVector::CrossProduct(Rumo, Osso).GetSafeNormal(KINDA_SMALL_NUMBER, Sai.GetSafeNormal()); if (FVector::DotProduct(N, Sai) < 0.0) N = -N; }
			const FVector Braco_ = Na - Cabo, E_ = FVector::CrossProduct(Braco_, N).GetSafeNormal(); if (E_.IsNearlyZero()) continue; Pior = Entra; Eixo = E_; Gira = FMath::Min(0.35, Entra * 1.05 / FMath::Max(8.0, Braco_.Size()));
		}
		if (Eixo.IsNearlyZero()) break; T = (FQuat(Eixo, Gira) * T).GetNormalized();
	}
	FVector E1; double G1; T.ToAxisAndAngle(E1, G1); if (G1 > UE_DOUBLE_PI) { G1 = 2.0 * UE_DOUBLE_PI - G1; E1 = -E1; } return FQuat(E1, FMath::Min(G1, 0.9)); // mais que isso quebraria o pulso
}

void FDKEsqueleto::Aplicar(const FDKPose& P, float Piso, const FDKAlvo* Alvos, const FDKMolde& Molde, FCompactPose& Saida, FQuat* Alivio, float Dt) const
{
	FCorpo Pronto; Resolver(P, Piso, Pronto); for (int32 l = 0; l < 2; l++) Braco(Pronto, l, Alvos[l]);
	if (Alivio && Indice[EspadaMao] != INDEX_NONE)
	{
		*Alivio = FQuat::Slerp(*Alivio, Livrar(Pronto), 1.f - FMath::Exp(-Dt * 30.f)).GetNormalized(); const FQuat Cede = FQuat::Slerp(FQuat::Identity, *Alivio, 1.f - FMath::Clamp(Alvos[0].Peso, 0.f, 1.f));
		Pronto.G[MaoD] = (Cede * Pronto.G[MaoD]).GetNormalized(); Pronto.G[EspadaMao] = (Cede * Pronto.G[EspadaMao]).GetNormalized();
	}
	Juntar(Pronto, FMath::Clamp(P[Duas], 0.f, 1.f) * (1.f - FMath::Clamp(Alvos[1].Peso, 0.f, 1.f)));
	if (Molde.Peso > 0.001f) { for (int32 i = 0; i < Quantos; i++) Pronto.G[i] = FQuat::Slerp(Pronto.G[i], Molde.G[i], Molde.Peso).GetNormalized(); Pronto.L[Quadril] += Molde.Desvio * Molde.Peso; } // do quadril para fora, o lugar de cada osso sai dos giros
	const FQuat* G = Pronto.G; const FVector* L = Pronto.L;

	const FBoneContainer& Ossos = Saida.GetBoneContainer();
	for (int32 i = 0; i < Quantos; i++)
	{
		if (Indice[i] == INDEX_NONE) continue;
		const FCompactPoseBoneIndex C = Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(Indice[i])); if (C == INDEX_NONE) continue;
		const FQuat Meu = G[i] * Ref[i].GetRotation(), Dele = i ? G[Pai[i]] * Ref[Pai[i]].GetRotation() : RefRaiz;
		Saida[C].SetRotation((Dele.Inverse() * Meu).GetNormalized());
		if (!i) Saida[C].SetTranslation(RefRaiz.UnrotateVector(L[0] - RefRaizPos));
	}
	// Ossos opcionais de torcao anatomica (deltoide superior + pronacao do antebraco em SK_Marcao_Final)
	for (int32 l = 0; l < 2; l++)
	{
		const int32 V = l * PorLado, B = l ? BracoE : BracoD; const float S = l ? 1.f : -1.f;
		if (IndArmTwist[l] != INDEX_NONE)
		{
			const FCompactPoseBoneIndex C = Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(IndArmTwist[l]));
			if (C != INDEX_NONE)
			{
				const FQuat GTw = (G[B] * Alinha[B].Inverse() * Gz(-S * P[V + BracoTorce] * 0.62f) * Alinha[B]).GetNormalized();
				const FQuat Meu = GTw * RefArmTwist[l], Dele = G[B] * Ref[B].GetRotation();
				Saida[C].SetRotation((Dele.Inverse() * Meu).GetNormalized());
			}
		}
		if (IndForeArmTwist[l] != INDEX_NONE)
		{
			const FCompactPoseBoneIndex C = Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(IndForeArmTwist[l]));
			if (C != INDEX_NONE)
			{
				const FQuat GTw = (G[B + 1] * Alinha[B + 1].Inverse() * Gz(S * P[V + MaoTorce] * 0.35f) * Alinha[B + 1]).GetNormalized();
				const FQuat Meu = GTw * RefForeArmTwist[l], Dele = G[B + 1] * Ref[B + 1].GetRotation();
				Saida[C].SetRotation((Dele.Inverse() * Meu).GetNormalized());
			}
		}
	}
}
