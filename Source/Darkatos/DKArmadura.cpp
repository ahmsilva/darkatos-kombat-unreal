#include "DKArmadura.h"
#include "BonePose.h"
#include "Engine/SkeletalMesh.h"

namespace
{
	const FVector Ex(1, 0, 0), Ey(0, 1, 0); // no modelo: X é a esquerda do lutador, Y a frente, Z para cima
	FQuat Giro(const FVector& Eixo, float Graus) { return FQuat(Eixo, FMath::DegreesToRadians(Graus)); }
	/** o maior dos dois, sem quina na troca */
	float Maior(float A, float B, float Folga) { return (A + B + FMath::Sqrt(FMath::Square(A - B) + Folga * Folga) - Folga) * 0.5f; }
	/** quanto a coxa vai para a frente e quanto abre, em graus. S: 1 na esquerda, -1 na direita */
	void Mede(const FVector& V, float S, float& Frente, float& Abre)
	{
		Abre = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(V.X) * S, -1.f, 1.f)));
		Frente = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(V.Y), -static_cast<float>(V.Z))) * FMath::Cos(FMath::DegreesToRadians(Abre));
	}
}

void FDKArmadura::Ler(const USkeletalMesh* Modelo)
{
	bTem = false; if (!Modelo) return;
	static const FName Nomes[Quantos] = { "LeftShoulder", "RightShoulder", "LeftArm", "RightArm", "LeftForeArm", "RightForeArm", "Hips", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg", "LeftOmbreira", "RightOmbreira", "AbaFrente", "AbaTras", "LeftAba", "RightAba" };
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); FVector Lugar[Quantos];
	for (int32 i = 0; i < Quantos; i++)
	{
		Indice[i] = R.FindBoneIndex(Nomes[i]); if (Indice[i] == INDEX_NONE) return;
		FTransform T = R.GetRefBonePose()[Indice[i]]; for (int32 p = R.GetParentIndex(Indice[i]); p != INDEX_NONE; p = R.GetParentIndex(p)) T = T * R.GetRefBonePose()[p];
		Ref[i] = T.GetRotation(); Lugar[i] = T.GetLocation();
	}
	for (int32 l = 0; l < 2; l++) { RetoBraco[l] = (Lugar[AnteE + l] - Lugar[BracoE + l]).GetSafeNormal(); RetoCoxa[l] = (Lugar[PernaE + l] - Lugar[CoxaE + l]).GetSafeNormal(); }
	bTem = true;
}

void FDKArmadura::Aplicar(FCompactPose& Saida) const
{
	if (!bTem) return;
	const FBoneContainer& Ossos = Saida.GetBoneContainer(); TArray<FCompactPoseBoneIndex, TInlineAllocator<Quantos>> C;
	for (int32 i = 0; i < Quantos; i++) { C.Add(Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(Indice[i]))); if (C[i] == INDEX_NONE) return; }
	// quanto um osso girou em relação ao pai desde o repouso, nos eixos do modelo; e o caminho de volta
	auto Girou = [&](int32 Pai, int32 Osso) { return Ref[Pai] * Saida[C[Osso]].GetRotation() * Ref[Osso].Inverse(); };
	auto Gira = [&](int32 Pai, int32 Osso, const FQuat& G) { Saida[C[Osso]].SetRotation((Ref[Pai].Inverse() * G * Ref[Osso]).GetNormalized()); };

	float Frente[2], Abre[2];
	for (int32 l = 0; l < 2; l++)
	{
		// a ombreira sobe com o braço, cada vez menos, até uns 40 graus; quase não roda para dentro, que amassaria contra a gola
		const FVector& Reto = RetoBraco[l]; const FVector Vai = Girou(OmbroE + l, BracoE + l).RotateVector(Reto); FVector Eixo = FVector::CrossProduct(Reto, Vai); const double Sen = Eixo.Size();
		const float Ang = FMath::RadiansToDegrees(FMath::Atan2(Sen, FVector::DotProduct(Vai, Reto))); Eixo *= 40.0 * FMath::Tanh(Ang * 0.42 / 40.0) / FMath::Max(Sen, 1e-6); Eixo.Z *= 0.35;
		const double Quanto = Eixo.Size(); Gira(OmbroE + l, OmbreiraE + l, Giro(Eixo / FMath::Max(Quanto, 1e-6), Quanto));

		const float S = l ? -1.f : 1.f; float F0, A0; Mede(RetoCoxa[l], S, F0, A0); Mede(Girou(Quadril, CoxaE + l).RotateVector(RetoCoxa[l]), S, Frente[l], Abre[l]); Frente[l] -= F0; Abre[l] -= A0;
		// a aba do lado abre com a coxa e quase não sobe com ela: a perna passa por dentro
		Gira(Quadril, AbaE + l, Giro(Ey, -S * FMath::Clamp(Abre[l] + 0.1f * FMath::Max(Frente[l], 0.f), -4.f, 80.f)) * Giro(Ex, 0.2f * Frente[l]));
	}
	// as do meio sobem com a coxa que estiver mais alta
	Gira(Quadril, AbaFrente, Giro(Ex, FMath::Min(Maior(Maior(Frente[0], Frente[1], 12.f), 0.f, 8.f), 125.f)));
	Gira(Quadril, AbaTras, Giro(Ex, -FMath::Min(Maior(Maior(-Frente[0], -Frente[1], 12.f), 0.f, 8.f), 80.f)));
}
