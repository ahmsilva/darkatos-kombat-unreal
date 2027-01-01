#include "DKMusculo.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AnimInstance.h"
#include "Animation/Skeleton.h"
#include "BonePose.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#if WITH_EDITOR
#include "BoneWeights.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#endif

namespace
{
	const TCHAR* const LADO[2] = { TEXT("Left"), TEXT("Right") };
	/** o meio do que um braço alcança. O sinal do quaternio sai daqui: o braço pode passar de 180 graus sem o deltoide virar do avesso. O mesmo número está em gerar.py */
	const FVector4 MEIO(0.47, -0.17, 0.0, 0.866);
	FVector4 EmQuatro(const FQuat& Q) { return FVector4(Q.X, Q.Y, Q.Z, Q.W); }
}

void FDKMusculo::Ler(const USkeletalMesh* Modelo)
{
	bTem = false; if (!Modelo) return;
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); if (R.FindBoneIndex("LeftDeltoide") == INDEX_NONE) return;
	FString Nome = Modelo->GetName(); Nome.RemoveFromStart(TEXT("SK_"));
	FString T; TSharedPtr<FJsonObject> J; if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados/musculos") / Nome + TEXT(".json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
	const TSharedPtr<FJsonObject> *A = nullptr, *C = nullptr; const TArray<TSharedPtr<FJsonValue>>* G = nullptr;
	if (!J || !J->TryGetObjectField(TEXT("amostras"), A) || !J->TryGetObjectField(TEXT("contas"), C) || !J->TryGetArrayField(TEXT("cotovelo"), G) || G->Num() != 3) { UE_LOG(LogTemp, Error, TEXT("Falta ler musculos/%s.json"), *Nome); return; }
	for (int32 i = 0; i < 3; i++) Graus[i] = (*G)[i]->AsNumber();
	if (!(Graus[0] < Graus[1] && Graus[1] < Graus[2])) { UE_LOG(LogTemp, Error, TEXT("musculos/%s.json: o cotovelo esta fora de ordem"), *Nome); return; }
	for (int32 l = 0; l < 2; l++)
	{
		FLado& L = Lados[l]; static const TCHAR* const OSSOS[Quantos] = { TEXT("Shoulder"), TEXT("Arm"), TEXT("ForeArm"), TEXT("Hand"), TEXT("Deltoide") };
		for (int32 i = 0; i < Quantos; i++) { L.Indice[i] = R.FindBoneIndex(FName(*(FString(LADO[l]) + OSSOS[i]))); if (L.Indice[i] == INDEX_NONE) return; }
		auto Giro = [&R](int32 i) { FQuat Q = R.GetRefBonePose()[i].GetRotation(); for (int32 p = R.GetParentIndex(i); p != INDEX_NONE; p = R.GetParentIndex(p)) Q = R.GetRefBonePose()[p].GetRotation() * Q; return Q.GetNormalized(); };
		L.RefOmbro = Giro(L.Indice[Ombro]); L.RefBraco = Giro(L.Indice[Braco]); L.Meio = l ? FVector4(MEIO.X, -MEIO.Y, -MEIO.Z, MEIO.W) : MEIO;
		const TArray<TSharedPtr<FJsonValue>> *Qa = nullptr, *Qc = nullptr; L.Amostras.Reset(); L.Contas.Reset(); L.Nomes.Reset();
		if (!(*A)->TryGetArrayField(LADO[l], Qa) || !(*C)->TryGetArrayField(LADO[l], Qc) || Qa->Num() != Qc->Num() || Qa->Num() < 2) { UE_LOG(LogTemp, Error, TEXT("musculos/%s.json esta incompleto"), *Nome); return; }
		for (const TSharedPtr<FJsonValue>& V : *Qa) { const TArray<TSharedPtr<FJsonValue>>& X = V->AsArray(); if (X.Num() != 4) return; L.Amostras.Add(FVector4(X[0]->AsNumber(), X[1]->AsNumber(), X[2]->AsNumber(), X[3]->AsNumber())); }
		for (const TSharedPtr<FJsonValue>& V : *Qc) { const TArray<TSharedPtr<FJsonValue>>& X = V->AsArray(); if (X.Num() != Qa->Num()) return; for (const TSharedPtr<FJsonValue>& N : X) L.Contas.Add(N->AsNumber()); }
		for (int32 k = 0; k + 1 < L.Amostras.Num(); k++) L.Nomes.Add(FName(*FString::Printf(TEXT("Musculo_Ombro%d_%s"), k, LADO[l])));
		for (int32 k = 0; k < 2; k++) L.Cotovelo[k] = FName(*FString::Printf(TEXT("Musculo_Cotovelo%d_%s"), k, LADO[l]));
	}
	bTem = true;
}

void FDKMusculo::Aplicar(FCompactPose& Saida, FBlendedCurve& Curvas) const
{
	if (!bTem) return;
	const FBoneContainer& Ossos = Saida.GetBoneContainer();
	for (const FLado& L : Lados)
	{
		FCompactPoseBoneIndex C[Quantos] = { FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE), FCompactPoseBoneIndex(INDEX_NONE) }; bool bFalta = false;
		for (int32 i = 0; i < Quantos; i++) { C[i] = Ossos.MakeCompactPoseIndex(FMeshPoseBoneIndex(L.Indice[i])); bFalta |= C[i] == INDEX_NONE; }
		if (bFalta) continue;
		// quanto o braço girou em relação ao ombro desde o repouso, nos eixos do modelo
		FQuat Q = (L.RefOmbro * Saida[C[Braco]].GetRotation() * L.RefBraco.Inverse()).GetNormalized(); if (Dot4(EmQuatro(Q), L.Meio) < 0.0) Q = FQuat(-Q.X, -Q.Y, -Q.Z, -Q.W);
		const FQuat Metade = FQuat(Q.X, Q.Y, Q.Z, Q.W + 1.0).GetNormalized();
		Saida[C[Deltoide]].SetRotation((L.RefOmbro.Inverse() * Metade * L.RefOmbro).GetNormalized()); Saida[C[Deltoide]].SetTranslation(Saida[C[Braco]].GetTranslation());
		// cada forma vale 1 na pose em que foi simulada e 0 nas outras; no meio do caminho elas se misturam pela distância
		const int32 N = L.Amostras.Num(); TArray<float, TInlineAllocator<24>> Longe; for (const FVector4& A : L.Amostras) Longe.Add(FMath::Sqrt(static_cast<float>(FMath::Square(Q.X - A.X) + FMath::Square(Q.Y - A.Y) + FMath::Square(Q.Z - A.Z) + FMath::Square(Q.W - A.W))));
		for (int32 k = 1; k < N; k++) { float V = 0.f; for (int32 i = 0; i < N; i++) V += L.Contas[i * N + k] * Longe[i]; if (V > 0.004f) Curvas.Set(L.Nomes[k - 1], FMath::Min(V, 1.f)); }
		const FVector Desce = Saida[C[Ante]].GetTranslation().GetSafeNormal(), Segue = Saida[C[Ante]].GetRotation().RotateVector(Saida[C[Mao]].GetTranslation()).GetSafeNormal(); const float Dobra = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>(FVector::DotProduct(Desce, Segue)), -1.f, 1.f)));
		const float Meio_ = Dobra < Graus[1] ? FMath::GetRangePct(Graus[0], Graus[1], Dobra) : 1.f - FMath::GetRangePct(Graus[1], Graus[2], Dobra), Toda = FMath::GetRangePct(Graus[1], Graus[2], Dobra);
		if (Meio_ > 0.004f) Curvas.Set(L.Cotovelo[0], FMath::Min(Meio_, 1.f)); if (Toda > 0.004f) Curvas.Set(L.Cotovelo[1], FMath::Min(Toda, 1.f));
	}
}

void FDKMusculoCapa::Ler(const TCHAR* Quem, int32 Quantos)
{
	const FString Arquivo = FString::Printf(TEXT("musculos/capa_%s.json"), Quem); FString T; TSharedPtr<FJsonObject> J; if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados") / Arquivo))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
	const TArray<TSharedPtr<FJsonValue>> *O = nullptr, *P = nullptr; const TSharedPtr<FJsonObject>* F = nullptr;
	if (!J || !J->TryGetArrayField(TEXT("ossos"), O) || !J->TryGetArrayField(TEXT("pesos"), P) || !J->TryGetObjectField(TEXT("formas"), F) || P->Num() != Quantos) { UE_LOG(LogTemp, Error, TEXT("%s nao e desta capa: rode Ferramentas/animar/musculos/capas.py"), *Arquivo); return; }
	for (const auto& X : *O) Ossos.Add(FName(*X->AsString()));
	for (const auto& X : *P) { const auto& A = X->AsArray(); auto& W = Pesos.AddDefaulted_GetRef(); for (int32 i = 0; i + 1 < A.Num(); i += 2) { const int32 Osso = static_cast<int32>(A[i]->AsNumber()); if (!Ossos.IsValidIndex(Osso)) return; W.Add({ Osso, A[i + 1]->AsNumber() / 255.0 }); } }
	for (const auto& X : (*F)->Values) { FForma& Q = Formas.AddDefaulted_GetRef(); Q.Nome = FName(*FString(X.Key)); const auto& A = X.Value->AsArray(); for (int32 i = 0; i + 3 < A.Num(); i += 4) { const int32 Ponto = static_cast<int32>(A[i]->AsNumber()); if (Ponto < 0 || Ponto >= Quantos) return; Q.Anda.Add({ Ponto, FVector(A[i + 1]->AsNumber(), A[i + 2]->AsNumber(), A[i + 3]->AsNumber()) }); } }
	bValido = true;
}

bool FDKMusculoCapa::Serve(const FReferenceSkeleton& R) const { return bValido && R.FindBoneIndex("LeftDeltoide") != INDEX_NONE; }

void FDKMusculoCapa::Levar(const USkeletalMeshComponent* Corpo, TArray<FVector>& Passo) const
{
	Passo.Init(FVector::ZeroVector, Pesos.Num()); const UAnimInstance* A = Corpo->GetAnimInstance(); if (!A) return;
	for (const FForma& F : Formas) if (const double V = A->GetCurveValue(F.Nome); V > 0.0) for (const auto& X : F.Anda) Passo[X.Key] += X.Value * V;
}

FString UDKMusculos::Vestir(USkeletalMesh* Modelo, const FString& Arquivo)
{
#if WITH_EDITOR
	if (!Modelo || !Modelo->GetSkeleton()) return TEXT("ERRO: falta o modelo ou o esqueleto");
	TArray<uint8> D; uint32 TamCab = 0; if (!FFileHelper::LoadFileToArray(D, *Arquivo) || D.Num() < 8 || FMemory::Memcmp(D.GetData(), "DKMU", 4)) return TEXT("ERRO: nao li ") + Arquivo;
	FMemory::Memcpy(&TamCab, D.GetData() + 4, 4); if (int64(TamCab) + 8 > D.Num()) return TEXT("ERRO: arquivo cortado");
	const FUTF8ToTCHAR Texto(reinterpret_cast<const ANSICHAR*>(D.GetData() + 8), TamCab); TSharedPtr<FJsonObject> J; FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(FString(Texto.Length(), Texto.Get())), J); if (!J) return TEXT("ERRO: cabecalho ilegivel");
	int64 Onde = 8 + TamCab; bool bCurto = false; auto Pega = [&](auto& Lista, int64 N) { Lista.SetNumUninitialized(N); const int64 B = N * Lista.GetTypeSize(); if (Onde + B > D.Num()) { bCurto = true; Lista.Reset(); return; } FMemory::Memcpy(Lista.GetData(), D.GetData() + Onde, B); Onde += B; };
	struct FForma { FName Nome; float Escala; TArray<uint32> Ponto; TArray<int16> Anda, Vira; };
	const int32 N = J->GetIntegerField(TEXT("pontos")); TArray<FVector3f> Lugar; TArray<uint8> Osso, Peso, Muda; TArray<FForma> Formas; Pega(Lugar, N); Pega(Osso, N * 4); Pega(Peso, N * 4); Pega(Muda, N);
	for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("formas"))) { const TSharedPtr<FJsonObject> O = V->AsObject(); const int32 Q = O->GetIntegerField(TEXT("n")); FForma& F = Formas.AddDefaulted_GetRef(); F.Nome = FName(*O->GetStringField(TEXT("nome"))); F.Escala = O->GetNumberField(TEXT("escala")); Pega(F.Ponto, Q); Pega(F.Anda, Q * 3); Pega(F.Vira, Q * 3); }
	if (bCurto || Onde != D.Num()) return TEXT("ERRO: o tamanho do arquivo nao bate");

	FMeshDescription* M = Modelo->GetMeshDescription(0); if (!M || M->IsEmpty()) return TEXT("ERRO: o modelo nao guarda a malha original");
	// de cada ponto da malha para o do arquivo: o mais perto, a menos de meio milímetro. Confere antes de mexer em qualquer coisa
	FSkeletalMeshAttributes At(*M); const TVertexAttributesRef<FVector3f> Pos = At.GetVertexPositions(); TMap<FIntVector, TArray<int32>> Grade; auto Casa = [](const FVector3f& P) { return FIntVector(FMath::FloorToInt32(P.X * 4.f), FMath::FloorToInt32(P.Y * 4.f), FMath::FloorToInt32(P.Z * 4.f)); };
	for (int32 i = 0; i < N; i++) Grade.FindOrAdd(Casa(Lugar[i])).Add(i);
	TMap<int32, TArray<FVertexID>> Donos; for (const FVertexID Id : M->Vertices().GetElementIDs())
	{
		const FVector3f P = Pos[Id]; const FIntVector K = Casa(P); int32 Melhor = INDEX_NONE; float Perto = FMath::Square(0.05f);
		for (int32 x = -1; x < 2; x++) for (int32 y = -1; y < 2; y++) for (int32 z = -1; z < 2; z++) if (const TArray<int32>* L = Grade.Find(K + FIntVector(x, y, z))) for (const int32 i : *L) if (const float S = (Lugar[i] - P).SizeSquared(); S < Perto) { Perto = S; Melhor = i; }
		if (Melhor != INDEX_NONE) Donos.FindOrAdd(Melhor).Add(Id);
	}
	if (Donos.Num() < N * 0.995f) return FString::Printf(TEXT("ERRO: so %d dos %d pontos existem no modelo; gere a musculatura de novo"), Donos.Num(), N);

	Modelo->Modify(); Modelo->ModifyMeshDescription(0);
	FReferenceSkeleton Ref = Modelo->GetRefSkeleton(); bool bOssoNovo = false;
	for (int32 l = 0; l < 2; l++)
	{
		const FName Novo(*(FString(LADO[l]) + TEXT("Deltoide"))); if (Ref.FindRawBoneIndex(Novo) != INDEX_NONE) continue;
		const int32 Pai = Ref.FindRawBoneIndex(FName(*(FString(LADO[l]) + TEXT("Shoulder")))), Br = Ref.FindRawBoneIndex(FName(*(FString(LADO[l]) + TEXT("Arm")))); if (Pai == INDEX_NONE || Br == INDEX_NONE || Ref.GetRawParentIndex(Br) != Pai) return TEXT("ERRO: falta o osso do ombro ou do braco");
		const FTransform Onde_(FQuat::Identity, Ref.GetRawRefBonePose()[Br].GetTranslation()); { FReferenceSkeletonModifier Mexe(Ref, nullptr); Mexe.Add(FMeshBoneInfo(Novo, Novo.ToString(), Pai), Onde_); }
		const FBoneID B = At.CreateBone(); At.GetBoneNames().Set(B, Novo); At.GetBoneParentIndices().Set(B, Pai); At.GetBonePoses().Set(B, Onde_); bOssoNovo = true;
	}
	TArray<FBoneIndexType> Qual; for (const TSharedPtr<FJsonValue>& V : J->GetArrayField(TEXT("ossos"))) { const int32 i = Ref.FindRawBoneIndex(FName(*V->AsString())); if (i == INDEX_NONE) return TEXT("ERRO: o modelo nao tem o osso ") + V->AsString(); Qual.Add(i); }
	FSkinWeightsVertexAttributesRef Pesos = At.GetVertexSkinWeights(); int32 Trocados = 0;
	for (const auto& Par : Donos) if (Muda[Par.Key])
	{
		TArray<UE::AnimationCore::FBoneWeight, TInlineAllocator<4>> W; for (int32 k = 0; k < 4; k++) if (const uint8 P = Peso[Par.Key * 4 + k]) W.Add(UE::AnimationCore::FBoneWeight(Qual[Osso[Par.Key * 4 + k]], P / 255.f));
		for (const FVertexID Id : Par.Value) { Pesos.Set(Id, UE::AnimationCore::FBoneWeights::Create(W)); Trocados++; }
	}
	for (const FName Velha : At.GetMorphTargetNames()) if (Velha.ToString().StartsWith(TEXT("Musculo_"))) At.UnregisterMorphTargetAttribute(Velha);
	for (const FForma& F : Formas)
	{
		At.RegisterMorphTargetAttribute(F.Nome, true); TVertexAttributesRef<FVector3f> Anda = At.GetVertexMorphPositionDelta(F.Nome); TVertexInstanceAttributesRef<FVector3f> Vira = At.GetVertexInstanceMorphNormalDelta(F.Nome); const TVertexInstanceAttributesRef<FVector3f> Normal = At.GetVertexInstanceNormals();
		for (int32 q = 0; q < F.Ponto.Num(); q++) if (const TArray<FVertexID>* L = Donos.Find(F.Ponto[q]))
		{
			const FVector3f Eixo = FVector3f(F.Vira[q * 3], F.Vira[q * 3 + 1], F.Vira[q * 3 + 2]) * (2.f / 32000.f); const float Ang = Eixo.Size(); const FQuat4f Giro = Ang > 1e-5f ? FQuat4f(Eixo / Ang, Ang) : FQuat4f::Identity;
			for (const FVertexID Id : *L) { Anda[Id] = FVector3f(F.Anda[q * 3], F.Anda[q * 3 + 1], F.Anda[q * 3 + 2]) * F.Escala; for (const FVertexInstanceID In : M->GetVertexVertexInstanceIDs(Id)) Vira[In] = Giro.RotateVector(Normal[In]) - Normal[In]; }
		}
	}
	if (bOssoNovo) { Modelo->SetRefSkeleton(Ref); Modelo->GetRefBasesInvMatrix().Reset(); Modelo->CalculateInvRefMatrices(); }
	// a normal das formas vem do arquivo; se o modelo refizesse as dele, elas seriam ignoradas
	const bool bRefaz = Modelo->GetLODInfo(0)->BuildSettings.bRecomputeNormals;
	Modelo->CommitMeshDescription(0); USkeleton* E = Modelo->GetSkeleton(); E->Modify(); if (bOssoNovo && !E->MergeAllBonesToBoneTree(Modelo, false)) return TEXT("ERRO: o esqueleto nao aceitou o osso novo");
	for (const FForma& F : Formas) E->AccumulateCurveMetaData(F.Nome, false, true); // sem isto a curva não chega à forma
	Modelo->PostEditChange(); Modelo->MarkPackageDirty(); E->MarkPackageDirty();
	return FString::Printf(TEXT("%d de %d pontos achados, %d pesos trocados, %d formas, %d ossos%s"), Donos.Num(), N, Trocados, Formas.Num(), Ref.GetRawBoneNum(), bRefaz ? TEXT(", normais refeitas pelo Unreal") : TEXT(""));
#else
	return TEXT("ERRO: so dentro do editor");
#endif
}
