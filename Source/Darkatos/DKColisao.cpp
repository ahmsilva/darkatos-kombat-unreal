#include "DKColisao.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	// medido na malha do SK_Lee, em cm: meia largura e meia fundura do tronco em cada osso, já 1,5 cm menores que a roupa, porque encostar pode. Recuo: quanto o meio do corpo fica atrás do osso
	struct FFatia { float Largo, Fundo, Recuo; };
	constexpr FFatia TRONCO[5] = { { 15.f, 12.f, 0.f }, { 15.3f, 12.8f, 0.f }, { 15.5f, 12.8f, 0.f }, { 14.f, 13.5f, 0.f }, { 7.f, 7.5f, 1.5f } };
	const FVector CRANIO(0.3, 1.2, 5.4), CABECA(8.4, 9.6, 11.4); // o meio da cabeça a partir do osso dela, e o tamanho sem as orelhas nem o cabelo
	constexpr float COXA_ALTO = 9.8f, COXA_BAIXO = 7.4f, ANTEBRACO = 3.6f, LIMITE = 16.f;
	struct FAmostra { float Onde, Alem, Raio, Vale; }; // Onde: do cotovelo (0) ao punho (1); Alem: cm depois do punho; Vale: quanto o punho anda para este ponto sair do lugar
	constexpr FAmostra AMOSTRAS[5] = { { 0.45f, 0.f, 4.9f, 1.5f }, { 0.75f, 0.f, 4.2f, 1.2f }, { 1.f, 0.f, 3.5f, 1.f }, { 1.f, 5.f, 4.2f, 1.f }, { 1.f, 8.5f, 3.8f, 1.f } };
	const FVector PONTA[2] = { FVector(0.8, 0.5, -3.1), FVector(1.2, 0.4, -3.5) }; // do último osso de cada fita até o fim do pano

	double Perto(const FVector& P, const FVector& A, const FVector& B) { const FVector D = B - A; return FMath::Clamp(FVector::DotProduct(P - A, D) / FMath::Max(D.SizeSquared(), 1e-6), 0.0, 1.0); }
	/** dobra o braço até o punho chegar em Alvo, com o cotovelo do lado em que já estava. Devolve onde ficam cotovelo e punho */
	void Dobra(const FVector& O, const FVector& C, const FVector& P, const FVector& Alvo, FVector& NovoC, FVector& NovoP)
	{
		const double A = (C - O).Size(), B = (P - C).Size(), D = FMath::Clamp((Alvo - O).Size(), FMath::Abs(A - B) + 0.5, (A + B) * 0.999);
		const FVector U = (Alvo - O).GetSafeNormal(UE_SMALL_NUMBER, (P - O).GetSafeNormal()); FVector H = (C - O) - U * FVector::DotProduct(C - O, U);
		if (!H.Normalize(1e-3)) H = (FVector(0, -1, 0) - U * -U.Y).GetSafeNormal(UE_SMALL_NUMBER, FVector(1, 0, 0)); // braço esticado: o cotovelo vai para trás
		const double X = (A * A - B * B + D * D) / (2.0 * D); NovoC = O + U * X + H * FMath::Sqrt(FMath::Max(0.0, A * A - X * X)); NovoP = O + U * D;
	}
}

void FDKColisao::Ler(const USkeletalMesh* Modelo)
{
	static int32 Vezes = 0; Versao = ++Vezes; bTem = false; bPrimeira = true; Agora[0] = Agora[1] = FVector::ZeroVector; Fita[0] = Fita[1] = FFita(); if (!Modelo) return;
	static const FName Nomes[Quantos] = { "Hips", "Spine", "Spine1", "Spine2", "Neck", "Head", "RightUpLeg", "RightLeg", "LeftUpLeg", "LeftLeg", "RightArm", "RightForeArm", "RightHand", "LeftArm", "LeftForeArm", "LeftHand", "RightHandMiddle1", "LeftHandMiddle1" };
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton();
	auto NoModelo = [&R](int32 i) { FTransform T = R.GetRefBonePose()[i]; for (int32 p = R.GetParentIndex(i); p != INDEX_NONE; p = R.GetParentIndex(p)) T = T * R.GetRefBonePose()[p]; return T; };
	for (int32 i = 0; i < Quantos; i++) { Indice[i] = R.FindBoneIndex(Nomes[i]); if (Indice[i] == INDEX_NONE) return; const FTransform T = NoModelo(Indice[i]); Ref[i] = T.GetRotation(); Lugar[i] = T.GetLocation(); }
	for (int32 f = 0; f < 2; f++)
	{
		FFita& F = Fita[f]; FVector L[4];
		for (int32 j = 0; j < 3; j++) { F.Osso[j] = R.FindBoneIndex(*FString::Printf(TEXT("Faixa%c%d"), f ? TEXT('B') : TEXT('A'), j + 1)); if (F.Osso[j] == INDEX_NONE) return; const FTransform T = NoModelo(F.Osso[j]); F.Ref[j] = T.GetRotation(); L[j] = T.GetLocation(); }
		L[3] = L[2] + PONTA[f]; F.Lado = FVector(L[0].X - Lugar[Quadril].X, L[0].Y - Lugar[Quadril].Y, 0).GetSafeNormal();
		for (int32 j = 0; j < 4; j++)
		{
			if (j < 3) { F.Tam[j] = (L[j + 1] - L[j]).Size(); F.Reto[j] = (L[j + 1] - L[j]).GetSafeNormal(); }
			// parada, a fita encosta no quadril e na coxa: a distância de repouso é o limite dela
			F.Coxa[j] = FVector::Dist(L[j], FMath::Lerp(Lugar[CoxaE], Lugar[PernaE], Perto(L[j], Lugar[CoxaE], Lugar[PernaE]))) - 0.2; F.Fora[j] = FVector::DotProduct(L[j] - Lugar[Quadril], F.Lado) - 0.6;
		}
	}
	bTem = true;
}

/** se a bola (Ponto, Raio) entrou no corpo, Sai diz para onde e quanto ela tem de andar */
bool FDKColisao::Empurra(const FCena& C, const FVector& Ponto, float Raio, const FVector& OutroCotovelo, const FVector& OutroPulso, FVector& Sai) const
{
	Sai = FVector::ZeroVector; double Maior = 0.05;
	auto Leva = [&](const FVector& V) { if (const double T = V.Size(); T > Maior) { Maior = T; Sai = V; } };
	{ // cabeça: um ovo que gira com ela
		const FVector Q = C.G[Cabeca].UnrotateVector(Ponto - C.L[Cabeca]) - CRANIO, T = CABECA + FVector(Raio); const double D = (Q / T).Size();
		if (D < 1.0) { const FVector Sentido = D > 0.15 ? Q : FVector(0, 6, 0); Leva(C.G[Cabeca].RotateVector(Sentido * (1.0 / FMath::Max(D, 0.15) - 1.0))); }
	}
	for (int32 i = 0; i < 4; i++) // tronco: fatias ovais entre um osso e o seguinte
	{
		const int32 A = Quadril + i, B = A + 1; const double T = Perto(Ponto, C.L[A], C.L[B]); if ((T <= 0.0 && i > 0) || (T >= 1.0 && i < 3)) continue; // a fatia vizinha cuida
		const FQuat G = FQuat::Slerp(C.G[A], C.G[B], T); const FVector Q = G.UnrotateVector(Ponto - FMath::Lerp(C.L[A], C.L[B], T)) + FVector(0, FMath::Lerp(TRONCO[i].Recuo, TRONCO[i + 1].Recuo, T), 0);
		const double Largo = FMath::Lerp(TRONCO[i].Largo, TRONCO[i + 1].Largo, T) + Raio, Fundo = FMath::Lerp(TRONCO[i].Fundo, TRONCO[i + 1].Fundo, T) + Raio, D = FMath::Sqrt(FMath::Square(Q.X / Largo) + FMath::Square(Q.Y / Fundo) + FMath::Square(Q.Z / Fundo));
		if (D < 1.0) { const FVector Sentido = D > 0.25 ? FVector(Q.X, Q.Y, 0) : FVector(0, Fundo * 0.25, 0); Leva(G.RotateVector(Sentido * (1.0 / FMath::Max(D, 0.25) - 1.0))); }
	}
	auto Cano = [&](const FVector& A, const FVector& B, float RA, float RB, float Parte)
	{
		const double T = Perto(Ponto, A, B); const FVector V = Ponto - FMath::Lerp(A, B, T); const double D = V.Size(), Cabe = FMath::Lerp(RA, RB, static_cast<float>(T)) + Raio;
		if (D < Cabe) Leva(V.GetSafeNormal(1e-3, FVector(0, 1, 0)) * ((Cabe - D) * Parte));
	};
	for (const int32 X : { int32(CoxaD), int32(CoxaE) }) Cano(C.L[X], C.L[X + 1], COXA_ALTO, COXA_BAIXO, 1.f);
	Cano(OutroCotovelo, OutroPulso, ANTEBRACO, ANTEBRACO - 1.f, 0.5f); // cada braço cede metade
	return !Sai.IsZero();
}

void FDKColisao::Aplicar(FCompactPose& Saida, const FTransform& Mundo, const float Livre[2], float Dt, bool bSeco)
{
	if (!bTem) return;
	const FBoneContainer& Ossos = Saida.GetBoneContainer(); TArray<FCompactPoseBoneIndex, TInlineAllocator<Quantos>> I;
	FCena C; FTransform T[Quantos];
	for (int32 i = 0; i < Quantos; i++)
	{
		I.Add(Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(Indice[i]))); if (I[i] == INDEX_NONE) return;
		T[i] = Saida[I[i]]; for (FCompactPoseBoneIndex p = Ossos.GetParentBoneIndex(I[i]); p != INDEX_NONE; p = Ossos.GetParentBoneIndex(p)) T[i] = T[i] * Saida[p];
		C.L[i] = T[i].GetLocation(); C.G[i] = (T[i].GetRotation() * Ref[i].Inverse()).GetNormalized();
	}
	for (int32 l = 0; l < 2; l++)
	{
		const int32 B = l ? BracoE : BracoD, O = l ? AnteD : AnteE; const FVector Ombro = C.L[B], Cot = C.L[B + 1], Pul = C.L[B + 2], Mao = (C.L[l ? MeioE : MeioD] - Pul).GetSafeNormal(); FVector Quer = FVector::ZeroVector;
		if (Livre[l] > 0.01f)
		{
			for (int32 Vez = 0; Vez < 4; Vez++) // sair de um lugar pode entrar em outro
			{
				FVector NC, NP; Dobra(Ombro, Cot, Pul, Pul + Quer, NC, NP); FVector Mais = FVector::ZeroVector;
				for (const FAmostra& A : AMOSTRAS) { FVector S; if (Empurra(C, FMath::Lerp(NC, NP, static_cast<double>(A.Onde)) + Mao * A.Alem, A.Raio, C.L[O], C.L[O + 1], S) && (S * A.Vale).SizeSquared() > Mais.SizeSquared()) Mais = S * A.Vale; }
				if (Mais.IsZero()) break;
				Quer = (Quer + Mais).GetClampedToMaxSize(LIMITE);
			}
			Quer *= Livre[l];
		}
		if (bSeco || bPrimeira) Agora[l] = Quer; else if (Dt > 0.f) Agora[l] += (Quer - Agora[l]) * (1.f - FMath::Exp(-Dt * (Quer.SizeSquared() > Agora[l].SizeSquared() ? 45.f : 14.f)));
		if (Agora[l].SizeSquared() < 0.0025) continue;
		FVector NC, NP; Dobra(Ombro, Cot, Pul, Pul + Agora[l], NC, NP);
		// a mão continua apontando para onde a pose mandou
		const FQuat GBraco = FQuat::FindBetweenVectors(Cot - Ombro, NC - Ombro) * T[B].GetRotation(), GAnte = FQuat::FindBetweenVectors(Pul - Cot, NP - NC) * T[B + 1].GetRotation(), Pai = T[B].GetRotation() * Saida[I[B]].GetRotation().Inverse();
		Saida[I[B]].SetRotation((Pai.Inverse() * GBraco).GetNormalized()); Saida[I[B + 1]].SetRotation((GBraco.Inverse() * GAnte).GetNormalized()); Saida[I[B + 2]].SetRotation((GAnte.Inverse() * T[B + 2].GetRotation()).GetNormalized());
	}
	Fitas(Saida, Mundo, C, Dt, bSeco); bPrimeira = false;
}

/** cada ponta da faixa é uma corda de quatro pontos no espaço do mundo */
void FDKColisao::Fitas(FCompactPose& Saida, const FTransform& Mundo, const FCena& C, float Dt, bool bSeco)
{
	const FBoneContainer& Ossos = Saida.GetBoneContainer(); const double Escala = FMath::Max(Mundo.GetScale3D().X, 0.01); const FQuat Corpo = Mundo.GetRotation(); Relogio += Dt;
	const FVector Coxa0 = Mundo.TransformPosition(C.L[CoxaE]), Coxa1 = Mundo.TransformPosition(C.L[PernaE]), Meio = Mundo.TransformPosition(C.L[Quadril]);
	for (int32 f = 0; f < 2; f++)
	{
		FFita& F = Fita[f]; TArray<FCompactPoseBoneIndex, TInlineAllocator<3>> I; bool bFalta = false;
		for (int32 j = 0; j < 3; j++) { I.Add(Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(F.Osso[j]))); bFalta |= I[j] == INDEX_NONE; } if (bFalta) continue;
		const FQuat GQuadril = (C.G[Quadril] * Ref[Quadril]).GetNormalized(), GiroMundo = Corpo * C.G[Quadril];
		const FVector Raiz = Mundo.TransformPosition(C.L[Quadril] + GQuadril.RotateVector(Saida[I[0]].GetTranslation())), Fora = GiroMundo.RotateVector(F.Lado);
		const FVector Andou = Raiz - F.P[0];
		if (!F.bViva || bSeco || Andou.SizeSquared() > FMath::Square(400.0) || Andou.ContainsNaN()) // apareceu em outro lugar: recomeça caída
		{
			F.P[0] = Raiz; F.V[0] = FVector::ZeroVector; for (int32 j = 0; j < 3; j++) { F.P[j + 1] = F.P[j] + GiroMundo.RotateVector(F.Reto[j]) * (F.Tam[j] * Escala); F.V[j + 1] = FVector::ZeroVector; } F.bViva = true;
		}
		else
		{
			// o corpo voa a muitos metros por segundo: a fita só sente parte disso, senão viraria um risco reto o tempo todo
			const double Leva = Dt > 0.f ? 0.6 : 1.0; for (int32 j = 1; j < 4; j++) F.P[j] += Andou * Leva;
			const FVector De = F.P[0] + Andou * Leva; const int32 N = FMath::Clamp(FMath::CeilToInt(Dt * 120.f), 1, 6); const double H = FMath::Min(Dt, 0.05f) / N; F.P[0] = Raiz;
			if (Dt > 0.f) for (int32 n = 1; n <= N; n++)
			{
				const FVector Topo = FMath::Lerp(De, Raiz, static_cast<double>(n) / N); FVector Novo[4] = { Topo };
				for (int32 j = 1; j < 4; j++)
				{
					const FVector Vento = FVector(FMath::Sin(Relogio * 1.7f + f), FMath::Cos(Relogio * 1.3f + j * 0.4f), 0) * 45.0; FVector& Q = Novo[j]; const FVector& Pai = Novo[j - 1]; const double Tam = F.Tam[j - 1] * Escala;
					Q = F.P[j] + F.V[j] * H + (FVector(0, 0, -980.0) + Vento) * (H * H);
					Q = FMath::Lerp(Q, Pai + GiroMundo.RotateVector(F.Reto[j - 1]) * Tam, 0.05); // pano grosso: resiste um pouco a dobrar
					for (int32 Vez = 0; Vez < 2; Vez++)
					{
						Q = Pai + (Q - Pai).GetSafeNormal(1e-4, FVector(0, 0, -1)) * Tam;
						const FVector Eixo = FMath::Lerp(Coxa0, Coxa1, Perto(Q, Coxa0, Coxa1)), S = Q - Eixo; if (const double D = S.Size(), Cabe = F.Coxa[j] * Escala; D < Cabe) Q = Eixo + S.GetSafeNormal(1e-3, Fora) * Cabe;
						if (const double Falta = F.Fora[j] * Escala - FVector::DotProduct(Q - Meio, Fora); Falta > 0.0 && FVector::DotProduct(Q - Meio, GiroMundo.GetAxisZ()) > -9.0 * Escala) Q += Fora * Falta; // só na altura do quadril; mais embaixo quem manda é a coxa
					}
					Q = Pai + (Q - Pai).GetSafeNormal(1e-4, FVector(0, 0, -1)) * Tam;
				}
				for (int32 j = 1; j < 4; j++) { F.V[j] = ((Novo[j] - F.P[j]) / FMath::Max(H, 1e-5) * FMath::Exp(-3.2 * H)).GetClampedToMaxSize(900.0); F.P[j] = Novo[j]; }
			}
		}
		FQuat Pai = GQuadril;
		for (int32 j = 0; j < 3; j++)
		{
			const FVector Era = C.G[Quadril].RotateVector(F.Reto[j]), Vai = Corpo.UnrotateVector(F.P[j + 1] - F.P[j]).GetSafeNormal(1e-4, Era);
			const FQuat G = (FQuat::FindBetweenNormals(Era, Vai) * C.G[Quadril] * F.Ref[j]).GetNormalized(); Saida[I[j]].SetRotation((Pai.Inverse() * G).GetNormalized()); Pai = G;
		}
	}
}
