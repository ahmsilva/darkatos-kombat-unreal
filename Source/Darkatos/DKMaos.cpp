#include "DKMaos.h"
#include "BonePose.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	struct FPoses
	{
		TMap<FString, FDKMao> Mapa; int32 Faltando = 0;
		FPoses()
		{
			FString T; TSharedPtr<FJsonObject> J; const TSharedPtr<FJsonObject>* Tudo = nullptr;
			if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados/maos.json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
			if (!J || !J->TryGetObjectField(TEXT("maos"), Tudo)) { Faltando++; UE_LOG(LogTemp, Error, TEXT("Falta ler maos.json")); return; }
			for (const auto& Par : (*Tudo)->Values)
			{
				const TArray<TSharedPtr<FJsonValue>>& L = Par.Value->AsArray(); FDKMao M;
				if (L.Num() != FDKMao::Total) { Faltando++; UE_LOG(LogTemp, Error, TEXT("A mao %s precisa de %d numeros em maos.json"), *FString(Par.Key), FDKMao::Total); continue; }
				for (int32 i = 0; i < L.Num(); i++) M.V[i] = L[i]->AsNumber();
				Mapa.Add(FString(Par.Key), M);
			}
		}
	};
	FPoses& Poses() { static FPoses P; return P; }
	/** mola sem repique, exata para qualquer tamanho de quadro */
	void Mola(float& X, float& V, float Alvo, float W, float Dt) { const float D = X - Alvo, E = FMath::Exp(-W * Dt), T = (V + W * D) * Dt; X = Alvo + (D + T) * E; V = (V - W * T) * E; }
}

const FDKMao& FDKMao::Pegar(const TCHAR* Nome)
{
	FPoses& P = Poses(); if (const FDKMao* M = P.Mapa.Find(Nome)) return *M;
	P.Faltando++; UE_LOG(LogTemp, Error, TEXT("Falta a mao %s em maos.json"), Nome); static const FDKMao Nada; return Nada;
}
void FDKMao::LimitaPulso(float& Torce, float& Dobra, float Peso) const
{
	/** nos últimos 10% a junta vai cedendo, para a mão não parar de estalo */
	auto Cede = [](float X, float Baixo, float Cima) { const float L = X < 0.f ? Baixo : Cima, A = L * 0.9f, R = L - A, S = FMath::Abs(X); return S <= A ? X : FMath::Sign(X) * (A + R * (1.f - FMath::Exp((A - S) / R))); };
	const float F = Fechada(); Torce = FMath::Lerp(Torce, Cede(Torce, 88.f, 80.f), Peso); Dobra = FMath::Lerp(Dobra, Cede(Dobra, FMath::Lerp(76.f, 32.f, F), FMath::Lerp(82.f, 22.f, F)), Peso);
}
int32 FDKMao::Faltando() { return Poses().Faltando; }

void FDKDedos::Ler(const USkeletalMesh* Modelo)
{
	bTem = false; if (!Modelo) return;
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); static const TCHAR* Nomes[5] = { TEXT("Index"), TEXT("Middle"), TEXT("Ring"), TEXT("Pinky"), TEXT("Thumb") };
	auto NoModelo = [&R](int32 i) { FTransform T = R.GetRefBonePose()[i]; for (int32 p = R.GetParentIndex(i); p != INDEX_NONE; p = R.GetParentIndex(p)) T = T * R.GetRefBonePose()[p]; return T; };
	for (int32 l = 0; l < 2; l++)
	{
		FLado& L = Lado[l]; const FString Mao = l ? TEXT("LeftHand") : TEXT("RightHand"); const int32 M = R.FindBoneIndex(*Mao); if (M == INDEX_NONE) return;
		const FTransform TM = NoModelo(M); FVector Lugar[5][3];
		for (int32 k = 0; k < 5; k++)
		{
			for (int32 j = 0; j < 3; j++)
			{
				const int32 O = R.FindBoneIndex(*(Mao + Nomes[k] + FString::FromInt(j + 1))); if (O == INDEX_NONE) return;
				const FTransform T = NoModelo(O); L.Osso[k][j] = O; L.Ref[k][j] = T.GetRotation(); Lugar[k][j] = T.GetLocation();
			}
			L.RefPai[k] = TM.GetRotation(); L.Dir[k][0] = (Lugar[k][1] - Lugar[k][0]).GetSafeNormal(); L.Dir[k][1] = L.Dir[k][2] = (Lugar[k][2] - Lugar[k][1]).GetSafeNormal();
		}
		L.Nos = (Lugar[1][0] - TM.GetLocation()).Size(); L.Ponta = (Lugar[1][0] - TM.GetLocation()).GetSafeNormal(); L.Minimo = Lugar[3][0] - Lugar[0][0]; L.Minimo = (L.Minimo - L.Ponta * FVector::DotProduct(L.Minimo, L.Ponta)).GetSafeNormal();
		L.Palma = FVector::CrossProduct(L.Ponta, L.Minimo).GetSafeNormal(); if (L.Palma.X * (l ? 1.0 : -1.0) > 0.0) L.Palma = -L.Palma; // com os braços em A a palma olha para o corpo; X é a esquerda
	}
	bTem = true;
}

void FDKDedos::Aplicar(const FDKMao M[2], FCompactPose& Saida) const
{
	if (!bTem) return;
	const FBoneContainer& Ossos = Saida.GetBoneContainer();
	for (int32 l = 0; l < 2; l++)
	{
		const FLado& L = Lado[l]; const float* V = M[l].V; FQuat Antes = FQuat::Identity;
		for (int32 k = 0; k < 5; k++) for (int32 j = 0; j < 3; j++)
		{
			FQuat G;
			if (k < 4)
			{
				G = FQuat(FVector::CrossProduct(L.Dir[k][j], L.Palma).GetSafeNormal(), FMath::DegreesToRadians(V[k * 4 + j]));
				if (!j) { const FVector& D = L.Dir[k][0]; G = FQuat(L.Palma, FMath::Atan2(FVector::DotProduct(FVector::CrossProduct(D, L.Ponta), L.Palma), FVector::DotProduct(D, L.Ponta)) * V[k * 4 + 3]) * G; }
			}
			else
			{
				const float* P = V + FDKMao::Polegar + j * 3; const FVector Vai = (L.Ponta * P[0] + L.Palma * P[1] + L.Minimo * P[2]).GetSafeNormal(UE_SMALL_NUMBER, L.Dir[k][j]);
				G = FQuat::FindBetweenNormals(L.Dir[k][j], Antes.Inverse().RotateVector(Vai)); Antes = Antes * G;
			}
			const FCompactPoseBoneIndex C = Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(L.Osso[k][j])); if (C == INDEX_NONE) continue;
			Saida[C].SetRotation(((j ? L.Ref[k][j - 1] : L.RefPai[k]).Inverse() * G * L.Ref[k][j]).GetNormalized());
		}
	}
}

void FDKMaoViva::Passo(float Dt, const FDKMao& Alvo, float Pressa, float AlvoDobra, float AlvoTorce)
{
	if (!bTemPose) { Agora = Alvo; Vel = FDKMao(); Dobra = AlvoDobra; Torce = AlvoTorce; VelDobra = VelTorce = 0.f; bTemPose = true; return; }
	if (Dt <= 0.f) return;
	static const float Ritmo[5] = { 1.2f, 1.05f, 0.9f, 0.76f, 1.1f };
	for (int32 i = 0; i < FDKMao::Total; i++) Mola(Agora.V[i], Vel.V[i], Alvo.V[i], Pressa * Ritmo[i < FDKMao::Polegar ? i / 4 : 4], Dt);
	Mola(Dobra, VelDobra, AlvoDobra, FMath::Min(Pressa, 16.f), Dt); Mola(Torce, VelTorce, AlvoTorce, FMath::Min(Pressa, 16.f) * 0.85f, Dt);
}
