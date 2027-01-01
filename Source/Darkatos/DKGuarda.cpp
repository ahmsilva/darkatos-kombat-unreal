#include "DKGuarda.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	constexpr double BocaDaBainha = 11.5, ArcoY = 48.8, ArcoRaio = 589.0; // cm ao longo da lâmina; a katana do Mario é um arco deste raio, e desliza por ele. A do Boris é reta
	/** Gira, Sobe: quanto a bainha vira na cintura, a boca para a frente e para cima, em graus; Frente: quanto a mão esquerda a leva adiante, em cm; Lamina: o ponto da lâmina na boca da bainha; Abre, Lado: quanto a lâmina foge do eixo da bainha; Alto: quanto passa por cima da boca;
	    Pega: quanto a mão gira em volta do cabo; Fio: a inclinação da espada na mão */
	enum { Gira, Sobe, Frente, Lamina, Abre, Lado, Alto, Pega, Fio, Quantos_ };
	struct FChave { float T; float V[Quantos_]; };
	struct FJanela { float A, B, C, D; float Em(float T) const { return (B > A ? FMath::SmoothStep(A, B, T) : 1.f) * (1.f - (D > C ? FMath::SmoothStep(C, D, T) : 0.f)); } };

	// a ponta passa por cima da mão esquerda, acha a boca, a lâmina desce devagar, para a dois dedos do fim e entra com um empurrão
	const FChave SOLENE[] = {
		{ 0.15f, { 52, 0, 8, 62, -22, 0, 2, 60, -15 } }, { 0.55f, { 62, 4, 9, 66, -20, 0, 2, 60, -15 } }, { 0.95f, { 66, 4, 9.5f, 85, -3, 0, 0, 62, -15 } }, { 1.1f, { 65, 3, 9.5f, 80, 0, 0, 0, 62, -15 } },
		{ 1.75f, { 46, -4, 9, 20, 0, 0, 0, 50, 25 } }, { 1.95f, { 42, -6, 8, 17.5f, 0, 0, 0, 46, 30 } }, { 2.1f, { 40, -6, 7, 11.5f, 0, 0, 0, 46, 32 } }, { 2.7f, { 0, 0, 0, 11.5f, 0, 0, 0, 46, 32 } } };
	const FChave RAPIDA[] = {
		{ 0.f, { 56, 0, 9, 80, -14, 0, 1, 60, -15 } }, { 0.24f, { 66, 4, 9.5f, 84, -3, 0, 0, 62, -15 } }, { 0.28f, { 65, 3, 9.5f, 79, 0, 0, 0, 62, -15 } }, { 0.5f, { 24, -2, 6, 16, 0, 0, 0, 48, 28 } },
		{ 0.58f, { 20, -2, 5, 11.5f, 0, 0, 0, 46, 32 } }, { 0.85f, { 0, 0, 0, 11.5f, 0, 0, 0, 46, 32 } } };
	const FChave CURTA[] = { { 0.f, { 0, 0, 0, 70, 0, 0, 0, 0, 0 } }, { 0.12f, { 0, 0, 0, 60, 0, 0, 0, 0, 0 } }, { 0.28f, { 0, 0, 0, 11.5f, 0, 0, 0, 0, 0 } } };
	const FChave SAQUE[] = { { 0.f, { 0, 0, 2, 11.5f, 0, 0, 0, 46, 32 } }, { 0.055f, { 34, 0, 6, 48, 0, 0, 0, 50, 15 } }, { 0.09f, { 40, 0, 6, 80, 0, 0, 0, 55, -5 } }, { 0.13f, { 0, 0, 0, 88, -6, 0, 2, 55, -5 } } };

	const FChave PRONTA[] = { { -1.92f, { 24, 2, 6, 11.5f, 0, 0, 0, 46, 32 } }, { -1.84f, { 24, 2, 6, 13.5f, 0, 0, 0, 46, 32 } } }; // o polegar empurra a guarda dois centímetros: a espada está solta
	const FChave ARMADO[] = { { 0.f, { 24, 2, 6, 13.5f, 0, 0, 0, 46, 32 } }, { 0.055f, { 36, 1, 6, 48, 0, 0, 0, 50, 15 } }, { 0.09f, { 40, 0, 6, 80, 0, 0, 0, 55, -5 } }, { 0.13f, { 0, 0, 0, 88, -6, 0, 2, 55, -5 } } };

	/** passa pelas chaves sem passar do ponto: onde o movimento volta ou para, a rampa é zero */
	template <int32 N> void Curva(const FChave (&K)[N], float T, float* S)
	{
		T = FMath::Clamp(T, K[0].T, K[N - 1].T); int32 i = 0; while (i + 2 < N && T > K[i + 1].T) i++;
		auto Rampa = [&K](int32 j, int32 k) { if (j == 0 || j == N - 1) return 0.f; const float A = (K[j].V[k] - K[j - 1].V[k]) / (K[j].T - K[j - 1].T), B = (K[j + 1].V[k] - K[j].V[k]) / (K[j + 1].T - K[j].T); return A * B > 0.f ? 2.f * A * B / (A + B) : 0.f; };
		const float H = K[i + 1].T - K[i].T, u = (T - K[i].T) / H, u2 = u * u, u3 = u2 * u;
		for (int32 k = 0; k < Quantos_; k++) S[k] = (2 * u3 - 3 * u2 + 1) * K[i].V[k] + (u3 - 2 * u2 + u) * H * Rampa(i, k) + (3 * u2 - 2 * u3) * K[i + 1].V[k] + (u3 - u2) * H * Rampa(i + 1, k);
	}
	FQuat Em3(double X, double Y, double Z, float Graus) { return FQuat(FVector(X, Y, Z), FMath::DegreesToRadians(Graus)); }
}

void FDKGuarda::Ler(const USkeletalMesh* Modelo, bool bCurva)
{
	bValida = false; bArco = bCurva; if (!Modelo) return; const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); const int32 B = R.FindBoneIndex("Bainha"), M = R.FindBoneIndex("EspadaMao"); if (B == INDEX_NONE || M == INDEX_NONE) return;
	auto NoModelo = [&R](int32 i) { FTransform T = R.GetRefBonePose()[i]; for (int32 p = R.GetParentIndex(i); p != INDEX_NONE; p = R.GetParentIndex(p)) T = T * R.GetRefBonePose()[p]; return T; };
	RefBainha = NoModelo(B); RefEspada = NoModelo(M); bValida = true;
}

FTransform FDKGuarda::Caida() const
{
	if (!bValida || Cai <= 0.f) return FTransform::Identity; const FVector Cinto(0, 20, 0); // o mesmo de Em
	const FQuat Q = (RefBainha.GetRotation().Inverse() * Em3(1, 0, 0, Cai) * RefBainha.GetRotation()).GetNormalized(); return FTransform(Q, Cinto - Q.RotateVector(Cinto));
}

void FDKGuarda::Em(EModo Modo, float T, const FDKEsqueleto* Esqueleto, const FDKPose* Pose, float Piso, const FTransform& OssoBainha, const FTransform& OssoEspada, float SacaDe, float NaMao)
{
	using Es = FDKEsqueleto; Alvos[0] = Alvos[1] = FDKAlvo(); if (!bValida) { Espada = Bainha = FTransform::Identity; return; }
	float K[Quantos_] = {}; FJanela Trilho{ 0, 0, 9, 9 }, Direita{ 9, 9, 9, 9 }, Esquerda{ 9, 9.1f, 10, 10 }; float Arqueia = 0.f; // Trilho: quando a espada larga a mão e passa a obedecer ao caminho da bainha
	switch (Modo)
	{
	case Solene: Curva(SOLENE, T, K); Trilho = { 0.2f, 0.85f, 9, 9 }; Direita = { 0, 0, 2.15f, 2.55f }; Esquerda = { 0.3f, 0.8f, 2.3f, 2.75f }; Arqueia = 8.f; break;
	case Rapida: Curva(RAPIDA, T, K); Trilho = { 0, 0.22f, 9, 9 }; Direita = { 0, 0, 0.6f, 0.82f }; Esquerda = { 0, 0.15f, 0.7f, 0.85f }; Arqueia = 5.f; break;
	case Curta: Curva(CURTA, T, K); Trilho = { 0, 0.14f, 9, 9 }; break;
	case Saque: Curva(SAQUE, T, K); K[Lamina] = FMath::Max(K[Lamina], SacaDe); Trilho = { 0, 0, 0.045f, 0.12f }; Direita = { -0.02f, 0.03f, 9, 9 }; Esquerda = { -0.01f, 0.03f, 0.08f, 0.13f }; break;
	case Pronta: Curva(PRONTA, T, K); Trilho = Direita = Esquerda = { 0, 0, 9, 9 }; break;
	case SaqueArmado: Curva(ARMADO, T, K); Trilho = { 0, 0, 0.045f, 0.12f }; Direita = { 0, 0, 9, 9 }; Esquerda = { 0, 0, 0.08f, 0.13f }; break;
	default: K[Lamina] = BocaDaBainha; break;
	}
	Es::FCorpo C; const bool bBraco = Esqueleto && Pose && Modo != Curta; FTransform Osso = OssoBainha, Solta = OssoEspada; Osso.SetScale3D(FVector::OneVector); Solta.SetScale3D(FVector::OneVector);
	if (Esqueleto && Pose) // na pose deste quadro, que ainda não chegou aos ossos da tela
	{
		Esqueleto->Resolver(*Pose, Piso, C); const FQuat &GQ = C.G[Es::Quadril], &GM = C.G[Es::MaoD];
		Osso = FTransform((GQ * RefBainha.GetRotation()).GetNormalized(), C.L[Es::Quadril] + GQ.RotateVector(RefBainha.GetLocation() - Esqueleto->Repouso(Es::Quadril)));
		Solta = FTransform((C.G[Es::EspadaMao] * RefEspada.GetRotation()).GetNormalized(), C.L[Es::MaoD] + GM.RotateVector(RefEspada.GetLocation() - Esqueleto->Repouso(Es::MaoD)));
	}

	// a bainha gira em volta de onde o cinto a prende, a um palmo da boca
	const FQuat Quadril = Osso.GetRotation() * RefBainha.GetRotation().Inverse(), RB = (Quadril * Em3(0, 0, 1, K[Gira]) * Em3(1, 0, 0, K[Sobe] + Cai) * RefBainha.GetRotation()).GetNormalized();
	const FVector Cinto(0, 20, 0), PB = Osso.TransformPositionNoScale(Cinto) + Quadril.RotateVector(FVector(0, K[Frente], 0)) - RB.RotateVector(Cinto); const FTransform Saia(RB, PB);

	// a espada no caminho: corre pelo eixo (ou pelo arco) da bainha e, antes de entrar, abre em volta da boca
	const double Fora = K[Lamina] - BocaDaBainha; Sobra = K[Lamina]; FQuat Corre = FQuat::Identity; FVector Cabo(0, -Fora, 0); const FVector Boca(0, BocaDaBainha, 0);
	if (bArco) { const FVector Centro(0, ArcoY, -ArcoRaio); Corre = FQuat(FVector(1, 0, 0), Fora / ArcoRaio); Cabo = Centro - Corre.RotateVector(Centro); }
	const FQuat Foge = Em3(0, 0, 1, K[Lado]) * Em3(1, 0, 0, K[Abre]);
	FQuat RE = (RB * Foge * Corre).GetNormalized(); FVector PE = Saia.TransformPositionNoScale(Boca + Foge.RotateVector(Cabo - Boca) + FVector(0, 0, K[Alto]));
	const float W = Trilho.Em(T); RE = FQuat::Slerp(Solta.GetRotation(), RE, W).GetNormalized(); PE = FMath::Lerp(Solta.GetLocation(), PE, static_cast<double>(W)) + FVector(0, 1, 0.15) * (Arqueia * FMath::Sin(UE_PI * W)); // no meio do caminho passa longe da barriga

	if (bBraco)
	{
		if (const float Peso = Direita.Em(T); Peso > 0.001f) // a mão vai com o cabo
		{
			FDKAlvo& A = Alvos[0]; A.Peso = Peso; A.bMao = true; A.Mao = (RE * Em3(0, 1, 0, K[Pega] * W) * RefEspada.GetRotation().Inverse() * Em3(1, 0, 0, FMath::Lerp((*Pose)[dkp::Fio], K[Fio], W))).GetNormalized();
			A.Punho = PE - A.Mao.RotateVector(RefEspada.GetLocation() - Esqueleto->Repouso(Es::MaoD));
			const FVector Braco = C.L[Es::AnteD] - C.L[Es::BracoD], Ombro = C.L[Es::BracoD]; const double Chega = (Braco.Size() + (C.L[Es::MaoD] - C.L[Es::AnteD]).Size()) * 0.985, Falta = (A.Punho - Ombro).Size() - Chega;
			if (Falta > 0.0 && Peso > 0.99f) { const FVector Vem = (Ombro - A.Punho).GetSafeNormal() * Falta; A.Punho += Vem; PE += Vem; } // o braço acabou: a espada fica na mão, e não no ar
			A.Polo = FMath::Lerp(Braco.GetSafeNormal(), FVector(-1.0, 0.2, 0.1).GetSafeNormal(), static_cast<double>(FMath::SmoothStep(0.f, 1.f, W)));
		}
		if (const float Peso = Esquerda.Em(T); Peso > 0.001f) // a esquerda fecha na boca da bainha, na mesma pega de quando ele descansa a mão nela (repouso_boris)
		{
			const FQuat Giro = bArco ? FQuat(0.1585, 0.0496, -0.9542, 0.2486) : FQuat(0.1945, -0.0996, -0.9409, 0.2589); const FVector Onde = bArco ? FVector(-5.12, 17.49, 6.01) : FVector(-4.28, 13.1, 4.17);
			FDKAlvo& A = Alvos[1]; A.Peso = Peso; A.bMao = true; A.Mao = (RB * Giro).GetNormalized(); A.Punho = Saia.TransformPositionNoScale(Onde);
		}
	}
	RE = (RE * Vira(NaMao * (1.f - W))).GetNormalized(); // na mão o gume olha para o rival, na bainha olha para cima: o cabo rola na palma pelo caminho
	Espada = FTransform(RE, PE).GetRelativeTransform(Osso); Bainha = Saia.GetRelativeTransform(Osso);
}
