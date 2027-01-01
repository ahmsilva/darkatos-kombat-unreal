#include "DKManto.h"
#include "DKMusculo.h"
#include "DKVento.h"
#include "ProceduralMeshComponent.h"
#include "Async/ParallelFor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr float FatiaManto = 1.f / 240.f; constexpr double PesoManto = 1300.0, FolgaManto = 2.2, FolgaPele = 1.7, FolgaBainha = 4.2; // passo da conta; gravidade do pano; distância dele às bolas do corpo, ao uniforme e ao eixo da bainha

	struct FCorte
	{
		FDKMusculoCapa Musculo; // os nós e, depois deles, a pele, quando o corpo tem musculatura
		struct FNo { FVector Lugar, Fora; double Vai, Manga, Desce; int32 Rumo, Preso; bool bParaCima; TArray<TPair<int32, double>, TInlineAllocator<4>> Pesos; TArray<int32, TInlineAllocator<16>> Rente; }; // Rente: os pontos da pele perto dele // Vai: até onde se afasta do corpo; Desce: distância da gola pelo pano; Rumo: o vizinho que dá a direção da trama
		struct FLiga { int32 A, B; double Longe; };
		struct FBola { int32 Osso; FVector Lugar; double R; bool bLivre; }; // bLivre: o pano pode passar pelos dois lados (braços e cabeça)
		struct FPele { FVector Lugar, Fora; TArray<TPair<int32, double>, TInlineAllocator<4>> Pesos; };
		struct FFino { int32 T[3]; float W[3]; FVector3f Sai, N, Tg; float Sinal; FVector2f Uv; };
		TArray<FName> Ossos; TArray<FNo> Nos; TArray<int32> Tri, TriCostas; /* TriCostas: onde começa, em Tri, cada triângulo solto das costas */ TArray<FLiga> Fios, Dobras; TArray<FBola> Bolas; TArray<FPele> Pele; TArray<FIntPoint> Elos; TArray<FFino> Finos; TArray<int32> Desenho; bool bValido = false;
		FCorte()
		{
			const FString Pasta = FPaths::ProjectContentDir() / TEXT("Dados"); FString Texto; TSharedPtr<FJsonObject> J; TArray<uint8> M;
			if (FFileHelper::LoadFileToString(Texto, *(Pasta / TEXT("capa_mario.json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Texto), J);
			const TArray<TSharedPtr<FJsonValue>> *O = nullptr, *N = nullptr, *T = nullptr, *D = nullptr, *B = nullptr, *E = nullptr;
			if (!J || !J->TryGetArrayField(TEXT("ossos"), O) || !J->TryGetArrayField(TEXT("nos"), N) || !J->TryGetArrayField(TEXT("tri"), T) || !J->TryGetArrayField(TEXT("dobras"), D) || !J->TryGetArrayField(TEXT("bolas"), B) || !J->TryGetArrayField(TEXT("elos"), E) || !FFileHelper::LoadFileToArray(M, *(Pasta / TEXT("capa_mario.malha")))) { UE_LOG(LogTemp, Error, TEXT("Falta Content/Dados/capa_mario: a capa do Mario")); return; }
			for (const auto& X : *O) Ossos.Add(FName(*X->AsString()));
			auto Osso = [&](const FString& Nome) { int32 i = Ossos.Find(FName(*Nome)); return i == INDEX_NONE ? Ossos.Add(FName(*Nome)) : i; };
			for (const auto& X : *N)
			{
				const auto& A = X->AsArray(); auto Num = [&A](int32 i) { return A[i]->AsNumber(); }; FNo& Q = Nos.AddDefaulted_GetRef(); const int32 Rumo = static_cast<int32>(Num(7));
				Q.Lugar = FVector(Num(0), Num(1), Num(2)); Q.Fora = FVector(Num(3), Num(4), Num(5)); Q.Vai = Num(6); Q.Rumo = FMath::Abs(Rumo); Q.bParaCima = Rumo < 0; Q.Manga = Num(8); Q.Desce = Num(9); Q.Preso = static_cast<int32>(Num(10));
				double Soma = 0.0; for (int32 k = 11; k + 1 < A.Num(); k += 2) { Q.Pesos.Add({ static_cast<int32>(Num(k)), Num(k + 1) }); Soma += Num(k + 1); } for (auto& W : Q.Pesos) W.Value /= FMath::Max(Soma, 1e-6);
			}
			for (const auto& X : *T) Tri.Add(static_cast<int32>(X->AsNumber()));
			for (int32 i = 0; i + 2 < Tri.Num(); i += 3) { bool bSolto = true; for (int32 k = 0; k < 3; k++) { const FNo& Q = Nos[Tri[i + k]]; bSolto &= Q.Manga < 0.5 && Q.Vai > 0.0 && Q.Desce > 25.0; } if (bSolto) TriCostas.Add(i); }
			auto Liga = [this](int32 a, int32 b) { return FLiga{ a, b, FVector::Dist(Nos[a].Lugar, Nos[b].Lugar) }; };
			TSet<FIntPoint> Ja; for (int32 i = 0; i < Tri.Num(); i++) { const int32 a = Tri[i], b = Tri[i % 3 == 2 ? i - 2 : i + 1]; bool bTinha = false; Ja.Add(FIntPoint(FMath::Min(a, b), FMath::Max(a, b)), &bTinha); if (!bTinha) Fios.Add(Liga(a, b)); }
			for (int32 i = 0; i + 1 < D->Num(); i += 2) Dobras.Add(Liga(static_cast<int32>((*D)[i]->AsNumber()), static_cast<int32>((*D)[i + 1]->AsNumber())));
			for (const auto& X : *B) { const auto& A = X->AsArray(); const FString Nome = A[0]->AsString(); Bolas.Add({ Osso(Nome), FVector(A[1]->AsNumber(), A[2]->AsNumber(), A[3]->AsNumber()), A[4]->AsNumber(), Nome.Contains(TEXT("Arm")) || Nome.Contains(TEXT("Hand")) || Nome.Contains(TEXT("Head")) || Nome.Contains(TEXT("Neck")) }); }
			for (const auto& X : *E) { const auto& A = X->AsArray(); Elos.Add(FIntPoint(static_cast<int32>(A[0]->AsNumber()), static_cast<int32>(A[1]->AsNumber()))); }
			const TArray<TSharedPtr<FJsonValue>>* S = nullptr;
			if (J->TryGetArrayField(TEXT("pele"), S)) for (const auto& X : *S)
			{
				const auto& A = X->AsArray(); auto Num = [&A](int32 i) { return A[i]->AsNumber(); }; FPele& Q = Pele.AddDefaulted_GetRef(); Q.Lugar = FVector(Num(0), Num(1), Num(2)); Q.Fora = FVector(Num(3), Num(4), Num(5));
				double Soma = 0.0; for (int32 k = 6; k + 1 < A.Num(); k += 2) { Q.Pesos.Add({ static_cast<int32>(Num(k)), Num(k + 1) }); Soma += Num(k + 1); } for (auto& W : Q.Pesos) W.Value /= FMath::Max(Soma, 1e-6);
			}
			Musculo.Ler(TEXT("Mario"), Nos.Num() + Pele.Num());
			for (FNo& Q : Nos) // cada ponto do pano só olha para a pele que tem embaixo dele
			{
				TArray<TPair<double, int32>> Perto; for (int32 i = 0; i < Pele.Num(); i++) if (const double L = FVector::Dist(Q.Lugar, Pele[i].Lugar); L < 12.0 && FVector::DotProduct(Q.Fora, Pele[i].Fora) > 0.0) Perto.Add({ L, i });
				Perto.Sort([](const TPair<double, int32>& X, const TPair<double, int32>& Y) { return X.Key < Y.Key; }); for (int32 k = 0; k < Perto.Num() && k < 16; k++) Q.Rente.Add(Perto[k].Value);
			}
			int32 C[3] = {}; if (M.Num() < 16 || FMemory::Memcmp(M.GetData(), "DKM1", 4)) return; FMemory::Memcpy(C, M.GetData() + 4, 12);
			if (C[0] != Nos.Num() || M.Num() != 16 + C[1] * 72 + C[2] * 4) { UE_LOG(LogTemp, Error, TEXT("capa_mario.malha não é desta capa_mario.json")); return; }
			TArray<int32> Pontas; Pontas.SetNumUninitialized(C[1] * 3); FMemory::Memcpy(Pontas.GetData(), M.GetData() + 16, C[1] * 12); TArray<float> F; F.SetNumUninitialized(C[1] * 15); FMemory::Memcpy(F.GetData(), M.GetData() + 16 + C[1] * 12, C[1] * 60);
			Desenho.SetNumUninitialized(C[2]); FMemory::Memcpy(Desenho.GetData(), M.GetData() + 16 + C[1] * 72, C[2] * 4); Finos.SetNumUninitialized(C[1]);
			for (int32 i = 0; i < C[1]; i++) { const float* X = &F[i * 15]; FFino& Q = Finos[i]; for (int32 k = 0; k < 3; k++) { Q.T[k] = Pontas[i * 3 + k]; Q.W[k] = X[k]; if (!Nos.IsValidIndex(Q.T[k])) return; } Q.Sai = FVector3f(X[3], X[4], X[5]); Q.N = FVector3f(X[6], X[7], X[8]); Q.Tg = FVector3f(X[9], X[10], X[11]); Q.Sinal = X[12]; Q.Uv = FVector2f(X[13], X[14]); }
			bValido = true;
		}
	};
	const FCorte& Corte() { static const FCorte C; return C; }
	void Entre(TArray<FVector>& S, const TArray<FVector>& A, const TArray<FVector>& B, double K) { S.SetNumUninitialized(A.Num()); for (int32 i = 0; i < A.Num(); i++) S[i] = FMath::Lerp(A[i], B[i], K); }
}

void FDKManto::Tranco(const FVector& Vel) { if (!bPronto) return; const FCorte& M = Corte(); for (int32 i = 0; i < V.Num() && i < M.Nos.Num(); i++) if (M.Nos[i].Vai > 0.0) V[i] += Vel * FMath::Min(1.0, 0.25 + M.Nos[i].Desce / 110.0); }
void FDKManto::Reiniciar() { bPronto = false; EnergiaAlvo = CampoAlvo = 0.f; Energia = Campo = 0.0; Sopra = SopraAlvo = FVector::ZeroVector; }

void FDKManto::Medir(USkeletalMeshComponent* Corpo, const UStaticMeshComponent* Bainha)
{
	const FCorte& M = Corte(); const FReferenceSkeleton& R = Corpo->GetSkeletalMeshAsset()->GetRefSkeleton(); const FVector Tras(0, -1, 0); // no modelo a frente é Y
	auto Osso = [&](FName Nome) // do repouso para a pose de agora, já no mundo
	{
		const int32 Qual = R.FindBoneIndex(Nome); if (Qual == INDEX_NONE) return Corpo->GetComponentTransform();
		FTransform Ref = R.GetRefBonePose()[Qual]; for (int32 p = R.GetParentIndex(Qual); p != INDEX_NONE; p = R.GetParentIndex(p)) Ref = Ref * R.GetRefBonePose()[p];
		return Ref.Inverse() * Corpo->GetSocketTransform(Nome);
	};
	TArray<FTransform, TInlineAllocator<24>> Leva; for (const FName& N : M.Ossos) Leva.Add(Osso(N));
	const bool bCarne = M.Musculo.Serve(R); TArray<FVector> Passo; TArray<FTransform, TInlineAllocator<32>> LevaCarne; if (bCarne) { M.Musculo.Levar(Corpo, Passo); for (const FName& N : M.Musculo.Ossos) LevaCarne.Add(Osso(N)); } // com musculatura, o ponto segue também o deltoide e a forma do músculo
	auto NaPele = [&](const auto& Q, int32 n, FVector& A, FVector& F)
	{
		A = F = FVector::ZeroVector; const FVector Onde = bCarne ? Q.Lugar + Passo[n] : Q.Lugar;
		auto Soma = [&](const FTransform& T, double W) { A += T.TransformPosition(Onde) * W; F += T.TransformVectorNoScale(Q.Fora) * W; };
		if (bCarne) for (const auto& W : M.Musculo.Pesos[n]) Soma(LevaCarne[W.Key], W.Value); else for (const auto& W : Q.Pesos) Soma(Leva[W.Key], W.Value);
		F = F.GetSafeNormal();
	};
	Agora.Alvo.SetNumUninitialized(M.Nos.Num()); Agora.Fora.SetNumUninitialized(M.Nos.Num()); Agora.Bolas.SetNumUninitialized(M.Bolas.Num()); Agora.Costas.SetNumUninitialized(M.Bolas.Num());
	for (int32 i = 0; i < M.Nos.Num(); i++) NaPele(M.Nos[i], i, Agora.Alvo[i], Agora.Fora[i]);
	for (int32 i = 0; i < M.Bolas.Num(); i++) { const FTransform& T = Leva[M.Bolas[i].Osso]; Agora.Bolas[i] = T.TransformPosition(M.Bolas[i].Lugar); Agora.Costas[i] = M.Bolas[i].bLivre ? FVector::ZeroVector : T.TransformVectorNoScale(Tras); }
	Agora.Pele.SetNumUninitialized(M.Pele.Num()); Agora.PeleFora.SetNumUninitialized(M.Pele.Num());
	for (int32 i = 0; i < M.Pele.Num(); i++) NaPele(M.Pele[i], M.Nos.Num() + i, Agora.Pele[i], Agora.PeleFora[i]);
	Agora.Bacia = Corpo->GetSocketLocation("Hips"); Agora.Peito = Corpo->GetSocketLocation("Spine2"); Agora.CostasBacia = Osso("Hips").TransformVectorNoScale(Tras); Escala = Corpo->GetComponentScale().X;
	bBainha = Bainha && Bainha->GetStaticMesh() && Bainha->IsVisible(); if (bBainha) { const FTransform T = Bainha->GetRelativeTransform() * Corpo->GetSocketTransform("Bainha"); Agora.Boca = T.TransformPosition(FVector(0, 11, 0.5)); Agora.Ponta = T.TransformPosition(FVector(0, 88, 0.5)); } // ela sai da boca para +Y
	Chao = FMath::Min(1.5, FMath::Min(Corpo->GetSocketLocation("LeftToeBase").Z, Corpo->GetSocketLocation("RightToeBase").Z)); // num buraco, ou no palco dos menus, o chão é mais baixo
}

void FDKManto::Atualizar(USkeletalMeshComponent* Corpo, const UStaticMeshComponent* Bainha, float Dt, UProceduralMeshComponent& Tela)
{
	const FCorte& M = Corte(); if (!Corpo || !Corpo->GetSkeletalMeshAsset() || !M.bValido) return;
	const FVector Era = Tronco; const FQuat GiroEra = Giro; Swap(Antes, Agora); const bool bTinha = bBainha; Medir(Corpo, Bainha); if (!bTinha) { Antes.Boca = Agora.Boca; Antes.Ponta = Agora.Ponta; } Tronco = Agora.Peito; Giro = Corpo->GetSocketQuaternion("Spine1");
	if (!bPronto)
	{
		P = Agora.Alvo; V.Init(FVector::ZeroVector, P.Num()); Bate.Init(FVector::ZeroVector, P.Num()); VelCorpo = FVector::ZeroVector; Antes = Agora; bPronto = true;
		for (int32 i = 0; i < 100; i++) Passo(FatiaManto, 1.f); // assenta antes de aparecer
		V.Init(FVector::ZeroVector, P.Num()); Desenhar(Tela); return;
	}
	// como em UDKCapa: o pano acompanha a maior parte do movimento do corpo e só o resto vira balanço
	const FVector Pulo = Tronco - Era; FQuat Vira = Giro * GiroEra.Inverse(); Vira.EnforceShortestArcWith(FQuat::Identity);
	const bool bParado = Dt <= 0.f, bSalto = (Pulo.Size() > 200.0 && Pulo.Size() > 12000.0 * Dt) || Vira.GetAngle() > FMath::DegreesToRadians(75.0) || bParado; // sumiu e apareceu noutro lugar, ou o jogo parou no impacto
	const FVector Leva = bSalto ? Pulo : Pulo - (Pulo * 0.2).GetClampedToMaxSize(200.0 * Dt); auto Carrega = [&](FVector& X, const FQuat& Q) { X = Era + Leva + Q.RotateVector(X - Era); };
	for (int32 i = 0; i < P.Num(); i++)
	{
		const FQuat Q = bSalto ? Vira : FQuat::Slerp(FQuat::Identity, Vira, FMath::Lerp(0.92, 0.55, FMath::Min(1.0, M.Nos[i].Desce / 110.0) * (1.0 - 0.6 * M.Nos[i].Manga))); // embaixo o pano demora mais a virar; a manga vai com o braço
		Carrega(P[i], Q); V[i] = Q.RotateVector(V[i]);
	}
	if (bParado) { Meio = Agora; for (int32 i = 0; i < P.Num(); i++) if (M.Nos[i].Vai <= 0.0) P[i] = Agora.Alvo[i]; Desviar(); Desenhar(Tela); return; }
	const FQuat QC = bSalto ? Vira : FQuat::Slerp(FQuat::Identity, Vira, 0.85);
	for (TArray<FVector>* L : { &Antes.Alvo, &Antes.Bolas, &Antes.Pele }) for (FVector& X : *L) Carrega(X, QC);
	for (TArray<FVector>* L : { &Antes.Fora, &Antes.Costas, &Antes.PeleFora }) for (FVector& X : *L) X = QC.RotateVector(X);
	Carrega(Antes.Bacia, QC); Carrega(Antes.Peito, QC); if (bTinha) { Carrega(Antes.Boca, QC); Carrega(Antes.Ponta, QC); } Antes.CostasBacia = QC.RotateVector(Antes.CostasBacia);
	if (bSalto) Antes = Agora; else VelCorpo += (Pulo / Dt - VelCorpo) * (1.0 - FMath::Exp(-15.0 * Dt));
	Energia += (EnergiaAlvo - Energia) * (1.0 - FMath::Exp(-(EnergiaAlvo > Energia ? 22.0 : 8.0) * Dt)); Campo += (CampoAlvo - Campo) * (1.0 - FMath::Exp(-(CampoAlvo > Campo ? 4.0 : 2.5) * Dt)); Sopra += (SopraAlvo - Sopra) * (1.0 - FMath::Exp(-3.5 * Dt));
	const int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / FatiaManto - 0.01f), 1, 8); const float H = FMath::Min(Dt / N, 1.f / 150.f); // com a imagem muito lenta o pano anda mais devagar, mas não explode
	for (int32 i = 1; i <= N; i++) Passo(H, i / float(N));
	Desenhar(Tela);
}

/** um passo do pano. Parte: quanto do caminho entre o corpo de antes e o de agora já passou */
void FDKManto::Passo(float H, float Parte)
{
	const FCorte& M = Corte(); const int32 N = P.Num(); Tempo += H; FaseCampo += H * (0.55 + 0.6 * Campo);
	Entre(Meio.Alvo, Antes.Alvo, Agora.Alvo, Parte); Entre(Meio.Fora, Antes.Fora, Agora.Fora, Parte); Entre(Meio.Bolas, Antes.Bolas, Agora.Bolas, Parte); Entre(Meio.Costas, Antes.Costas, Agora.Costas, Parte); Entre(Meio.Pele, Antes.Pele, Agora.Pele, Parte); Entre(Meio.PeleFora, Antes.PeleFora, Agora.PeleFora, Parte);
	Meio.Boca = FMath::Lerp(Antes.Boca, Agora.Boca, double(Parte)); Meio.Ponta = FMath::Lerp(Antes.Ponta, Agora.Ponta, double(Parte)); Meio.Bacia = FMath::Lerp(Antes.Bacia, Agora.Bacia, double(Parte)); Meio.Peito = FMath::Lerp(Antes.Peito, Agora.Peito, double(Parte)); Meio.CostasBacia = FMath::Lerp(Antes.CostasBacia, Agora.CostasBacia, double(Parte)).GetSafeNormal(KINDA_SMALL_NUMBER, FVector(-1, 0, 0));

	static TArray<FVector> Era, Livre; Era = P;
	const FVector Baixo = (Meio.Bacia - Meio.Peito).GetSafeNormal(KINDA_SMALL_NUMBER, FVector(0, 0, -1)), Costas = Meio.CostasBacia, DeLado = FVector::CrossProduct(Baixo, Costas).GetSafeNormal();
	auto SemCapuz = [&](FVector X, double K) { const double S = FVector::DotProduct(X, Baixo); return S < 0.0 ? X - Baixo * (S * K) : X; }; // o que sopra dos pés para a cabeça não vira capuz
	const FVector Ar = SemCapuz((VelCorpo * -0.7).GetClampedToMaxSize(3500.0), 0.85), Vento = SemCapuz((FVector(DKVento::Vetor()) * 145.0).GetClampedToMaxSize(1600.0), 0.75), Lado = FVector(-Vento.Y, Vento.X, 0.0).GetSafeNormal();
	const double Sopro = Ar.Size(), ForcaVento = Vento.Size(), Aperta = PesoManto * FMath::Max(0.0, Costas.Z) * FMath::Min(1.0, Sopro / 2500.0), Atrito = FMath::Exp(-H * 2.4), Quieto = 1.0 - 0.75 * FMath::Min(1.0, Sopro / 900.0), Rajada = 0.82 + 0.18 * FMath::Sin(Tempo * 1.7) + 0.10 * FMath::Sin(Tempo * 4.3 + 1.2);
	for (int32 i = 0; i < N; i++)
	{
		const FCorte::FNo& Q = M.Nos[i]; if (Q.Vai <= 0.0) { P[i] = Meio.Alvo[i]; V[i] = FVector::ZeroVector; continue; }
		const double F = FMath::Min(1.0, Q.Desce / 110.0), Fase = Q.Desce * 0.07, X = (P[i].X + P[i].Y) * 0.05, Solto = 0.45 + 0.55 * (1.0 - Q.Manga), U = FVector::DotProduct(P[i] - Meio.Bacia, DeLado);
		const double Onda = FMath::Sin(Tempo * 4.2 + X - Fase) * 0.35 + FMath::Sin(Tempo * 7.8 - X * 0.7 - Fase * 1.8) * 0.15, Flutua = FMath::Sin(Tempo * 5.6 + X * 1.3 - Fase * 1.3) * 180.0 * F * FMath::Min(1.0, ForcaVento / 150.0);
		FVector A = (Vento * ((0.3 + 0.7 * F) * (1.0 + Onda)) + Lado * Flutua) * (Solto * (1.0 - 0.7 * Campo)) + Ar * Solto;
		if (Energia > 0.001) // carga de ki: a corrente sobe da barra e joga o pano para trás, em chicotadas
		{
			const double S1 = FMath::Sin(Tempo * 23.0 + Q.Desce * 0.145 - U * 0.2), S2 = FMath::Sin(Tempo * 37.0 + Q.Desce * 0.22 + U * 0.27), S3 = FMath::Sin(Tempo * 27.0 + Q.Desce * 0.18 + U * 0.21);
			A += (Costas * (Energia * (320.0 + 980.0 * F) + (S1 * 0.65 + S2 * 0.35 + S1 * S1 * S1 * 0.45) * Energia * (220.0 + 680.0 * F)) - Baixo * (Energia * (180.0 + 480.0 * F)) + DeLado * (S3 * Energia * (180.0 + 520.0 * F))).GetClampedToMaxSize(2800.0) * Solto;
		}
		if (Campo > 0.001) // concentrando: o calor em volta dele ergue o pano em pulsos que sobem da barra
		{
			const double Pulso = 0.5 + 0.5 * FMath::Sin(FaseCampo * 2.1 + F * 1.4), Fase1 = FaseCampo * 4.6 + F * 6.0, Fase2 = FaseCampo * 8.3 + F * 11.0; const FVector Longe = (P[i] - Meio.Bacia).GetSafeNormal2D(KINDA_SMALL_NUMBER, Costas), Volta(-Longe.Y, Longe.X, 0.0);
			A += (FVector(0, 0, PesoManto * (0.52 + 0.66 * Pulso) * (0.35 + 0.65 * F)) + Longe * (PesoManto * 0.24 * F * (0.7 + 0.6 * Pulso)) + Volta * (PesoManto * 0.30 * F * FMath::Sin(FaseCampo * 1.15)) + Meio.Fora[i] * (F * (FMath::Sin(Fase1 + U * 0.13) * 1100.0 + FMath::Sin(Fase2 - U * 0.23) * 850.0))) * (Campo * Solto);
		}
		if (!Sopra.IsNearlyZero(0.01)) A += (Sopra * (PesoManto * Rajada * (0.35 + 0.65 * F)) + Meio.Fora[i] * ((FMath::Sin(Tempo * 5.2 - F * 7.5 + U * 0.06) * 620.0 + FMath::Sin(Tempo * 9.4 - F * 13.0 - U * 0.12) * 260.0) * F * FMath::Min(1.0, Sopra.Size()))) * (Solto * Quieto);
		A += Costas * (F * (Aperta * 0.85 + Sopro * 0.22 * FMath::Sin(Tempo * 15.0 - Fase * 1.8 + U * 0.15))); // voando deitado, o pano flutua sobre as costas; em qualquer voo, ondula
		V[i] = V[i] * Atrito + (A + FVector(0, 0, -PesoManto)) * H; P[i] += V[i] * H;
	}
	auto Solta = [&M](int32 i) { return M.Nos[i].Vai <= 0.0 ? 0.0 : 1.0; };
	for (int32 v = 0; v < 4; v++)
	{
		for (int32 i = 0; i < N; i++)
		{
			const FCorte::FNo& Q = M.Nos[i]; if (Q.Vai <= 0.0) continue;
			P[i] = P[Q.Preso] + (P[i] - P[Q.Preso]).GetClampedToMaxSize(Q.Desce * Escala * 1.03); if (Q.Vai < 900.0) P[i] = Meio.Alvo[i] + (P[i] - Meio.Alvo[i]).GetClampedToMaxSize(Q.Vai * Escala); // não estica como borracha nem sai do corte da roupa
			if (Q.Vai < 14.0 || (Q.Desce < 48.0 && Q.Manga < 0.5)) { const double Alto = FVector::DotProduct(P[i] - Meio.Alvo[i], Meio.Fora[i]), Piso = (Q.Manga >= 0.5 ? -FMath::Min(0.4 + Q.Vai * 0.12, 1.5) : -0.4) * Escala; if (Alto < Piso) P[i] += Meio.Fora[i] * (Piso - Alto); } // nem afunda no ombro
		}
		for (const FCorte::FLiga& L : M.Fios) { const double a = Solta(L.A), b = Solta(L.B); if (a + b <= 0.0) continue; FVector D = P[L.B] - P[L.A]; const double S = FMath::Max(D.Size(), 0.001), R = L.Longe * Escala; D *= (S - R) / S * (S > R ? 1.0 : 0.35) / (a + b); P[L.A] += D * a; P[L.B] -= D * b; }
		for (const FCorte::FLiga& L : M.Dobras) { FVector D = P[L.B] - P[L.A]; const double S = FMath::Max(D.Size(), 0.001), R = L.Longe * 0.97 * Escala, a = Solta(L.A), b = Solta(L.B); if (S >= R || a + b <= 0.0) continue; D *= (S - R) / S * 0.22 / (a + b); P[L.A] += D * a; P[L.B] -= D * b; } // o pano não dobra em quina
	}
	Livre = P; Desviar();
	for (int32 i = 0; i < N; i++)
	{
		if (M.Nos[i].Vai <= 0.0) continue; V[i] = (Livre[i] - Era[i]) / H; // o corpo afasta o pano sem arremessá-lo
		if (!Bate[i].IsZero()) { const double Entra = FVector::DotProduct(V[i], Bate[i]); if (Entra < 0.0) V[i] -= Bate[i] * Entra; V[i] *= FMath::Exp(-H * 6.0); }
		V[i] = V[i].GetClampedToMaxSize(3000.0);
	}
}

/** tira do corpo o pano que entrou nele: as costas saem pelas costas, as mangas pelo lado em que estão */
void FDKManto::Desviar()
{
	const FCorte& M = Corte(); struct FElo { FVector A, D, Costas, Meio; double RA, RD, D2, C2, Longe2; }; TArray<FElo, TInlineAllocator<48>> Elos;
	for (int32 e = M.Elos.Num() - 1; e >= 0; e--)
	{
		const int32 a = M.Elos[e].X, b = M.Elos[e].Y; FElo& E = Elos.AddDefaulted_GetRef(); E.A = Meio.Bolas[a]; E.D = Meio.Bolas[b] - E.A; E.Costas = Meio.Costas[a] + Meio.Costas[b]; E.C2 = E.Costas.SizeSquared(); E.D2 = FMath::Max(E.D.SizeSquared(), 0.001); E.Meio = E.A + E.D * 0.5;
		E.RA = (M.Bolas[a].R + FolgaManto) * Escala; E.RD = (M.Bolas[b].R - M.Bolas[a].R) * Escala; E.Longe2 = FMath::Square(E.D.Size() * 0.5 + FMath::Max(E.RA, E.RA + E.RD));
	}
	for (int32 i = 0; i < P.Num(); i++)
	{
		Bate[i] = FVector::ZeroVector; const FCorte::FNo& Q = M.Nos[i]; if (Q.Vai <= 0.0) continue; FVector& X = P[i];
		if (Q.Vai > 1.2) for (const FElo& E : Elos)
		{
			if (FVector::DistSquared(X, E.Meio) >= E.Longe2) continue;
			const double T = FMath::Clamp(FVector::DotProduct(X - E.A, E.D) / E.D2, 0.0, 1.0), R = E.RA + E.RD * T; const FVector B = E.A + E.D * T; FVector D = X - B; if (D.SizeSquared() >= R * R) continue;
			if (Q.Manga < 0.5 && E.C2 > 0.01) if (const double Frente = FVector::DotProduct(D, E.Costas); Frente < 0.0) D -= E.Costas * (2.0 * Frente / E.C2);
			const FVector Sai = D.GetSafeNormal(KINDA_SMALL_NUMBER, Meio.CostasBacia); X = B + Sai * R; Bate[i] = Sai;
		}
		// por último o uniforme de verdade: escápulas e ombros saem das bolas quando o braço se mexe, e era por ali que o corpo furava a capa
		double Soma = 0.0, Alto = 0.0; FVector Sai = FVector::ZeroVector;
		for (const int32 k : Q.Rente) { const FVector D = X - Meio.Pele[k]; const double L2 = D.SizeSquared(); if (L2 > 14.0 * 14.0 * Escala * Escala) continue; const double W = 1.0 / FMath::Square(L2 + 1.0); Soma += W; Alto += W * FVector::DotProduct(D, Meio.PeleFora[k]); Sai += Meio.PeleFora[k] * W; }
		if (Soma > 0.0) if (const double Quer = FMath::Min(FolgaPele, 0.7 + Q.Vai * 0.35) * Escala, Falta = Quer - Alto / Soma; Falta > 0.0) { Sai = Sai.GetSafeNormal(KINDA_SMALL_NUMBER, Meio.Fora[i]); X += Sai * Falta; Bate[i] = Sai; }
		if (X.Z < Chao) { X.Z = Chao; Bate[i] = FVector::UpVector; }
	}
	if (bBainha) CobrirBainha();
}

/** a bainha é fina e passaria entre os pontos do pano: aqui quem desvia é o triângulo. De vários lugares dela sai uma reta para trás e para cima; o pano que a reta acha do lado de dentro vai para o de fora, e a capa cai por cima da katana */
void FDKManto::CobrirBainha()
{
	const FCorte& M = Corte(); const FVector Eixo = Meio.Ponta - Meio.Boca, Baixo = (Meio.Bacia - Meio.Peito).GetSafeNormal(KINDA_SMALL_NUMBER, FVector(0, 0, -1)), Sai = (Meio.CostasBacia - Baixo * 0.6).GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector), Lado = FVector::CrossProduct(Sai, Eixo).GetSafeNormal();
	if (Lado.IsZero()) return; const double Folga = FolgaBainha * Escala, Fundo = -60.0 * Escala; constexpr int32 Lugares = 8;
	TArray<int32, TInlineAllocator<256>> Perto; for (const int32 i : M.TriCostas) if (FMath::Abs(FVector::DotProduct(P[M.Tri[i]] - Meio.Boca, Lado)) < 10.0 * Escala) Perto.Add(i); // só os que estão na faixa dela
	for (int32 k = 0; k < Lugares; k++)
	{
		const FVector S = Meio.Boca + Eixo * (0.42 + 0.58 * k / (Lugares - 1)); double Alto = Fundo, W[3] = {}; int32 Qual = INDEX_NONE;
		for (const int32 i : Perto)
		{
			const FVector &A = P[M.Tri[i]], E1 = P[M.Tri[i + 1]] - A, E2 = P[M.Tri[i + 2]] - A, H = FVector::CrossProduct(Sai, E2); const double De = FVector::DotProduct(E1, H); if (FMath::Abs(De) < 1e-6) continue;
			const FVector D = S - A, Q = FVector::CrossProduct(D, E1); const double U = FVector::DotProduct(D, H) / De, V2 = FVector::DotProduct(Sai, Q) / De, L = FVector::DotProduct(E2, Q) / De;
			if (U < -0.02 || V2 < -0.02 || U + V2 > 1.02 || L <= Alto || L >= Folga) continue; Alto = L; Qual = i; W[0] = FMath::Max(0.0, 1.0 - U - V2); W[1] = FMath::Max(0.0, U); W[2] = FMath::Max(0.0, V2);
		}
		if (Qual == INDEX_NONE) continue;
		const double Sobe = FMath::Min(4.0 * Escala, Folga - Alto) / (W[0] * W[0] + W[1] * W[1] + W[2] * W[2]); // de pouco em pouco: quando o vento traz a capa de volta, ela sobe na bainha sem dar um salto
		for (int32 j = 0; j < 3; j++) { const int32 n = M.Tri[Qual + j]; P[n] += Sai * (Sobe * W[j]); if (W[j] > 0.15) Bate[n] = Sai; }
	}
}

/** a capa modelada: cada ponto fica no lugar dele do triângulo do pano e sai para fora o que saía no modelo */
void FDKManto::Desenhar(UProceduralMeshComponent& Tela) const
{
	const FCorte& M = Corte(); const int32 N = P.Num(), NF = M.Finos.Num(); struct FQuadro { FVector3f P, U, B, N; }; TArray<FQuadro> Nos; Nos.SetNumUninitialized(N);
	for (int32 i = 0; i < N; i++) { Nos[i].P = FVector3f(P[i] - Tronco); Nos[i].N = FVector3f::ZeroVector; }
	for (int32 i = 0; i < M.Tri.Num(); i += 3) { FQuadro &A = Nos[M.Tri[i]], &B = Nos[M.Tri[i + 1]], &C = Nos[M.Tri[i + 2]]; const FVector3f F = FVector3f::CrossProduct(C.P - A.P, B.P - A.P); A.N += F; B.N += F; C.N += F; }
	for (int32 i = 0; i < N; i++) { FQuadro& Q = Nos[i]; const FCorte::FNo& O = M.Nos[i]; Q.N = Q.N.GetSafeNormal(KINDA_SMALL_NUMBER, FVector3f(Meio.Fora.IsValidIndex(i) ? Meio.Fora[i] : FVector::UpVector)); FVector3f U = (Nos[O.Rumo].P - Q.P) * (O.bParaCima ? -1.f : 1.f); U -= Q.N * FVector3f::DotProduct(U, Q.N); Q.U = U.GetSafeNormal(KINDA_SMALL_NUMBER, FVector3f(1, 0, 0)); Q.B = FVector3f::CrossProduct(Q.N, Q.U); }
	TArray<FVector> V3, N3; TArray<FVector2D> Uv; TArray<FProcMeshTangent> Tan; V3.SetNumUninitialized(NF); N3.SetNumUninitialized(NF); Uv.SetNumUninitialized(NF); Tan.SetNum(NF); const float E = static_cast<float>(Escala);
	ParallelFor(TEXT("DKManto"), NF, 1024, [&](int32 i)
	{
		const FCorte::FFino& F = M.Finos[i]; FVector3f O = FVector3f::ZeroVector, U = O, B = O, D = O; for (int32 k = 0; k < 3; k++) { const FQuadro& Q = Nos[F.T[k]]; O += Q.P * F.W[k]; U += Q.U * F.W[k]; B += Q.B * F.W[k]; D += Q.N * F.W[k]; }
		auto Leva = [&](const FVector3f& X) { return U * X.X + B * X.Y + D * X.Z; };
		V3[i] = FVector(O + Leva(F.Sai) * E); N3[i] = FVector(Leva(F.N).GetSafeNormal(KINDA_SMALL_NUMBER, D)); Tan[i].TangentX = FVector(Leva(F.Tg).GetSafeNormal(KINDA_SMALL_NUMBER, U)); Tan[i].bFlipTangentY = F.Sinal < 0.f; Uv[i] = FVector2D(F.Uv);
	});
	Tela.SetWorldLocation(Tronco); // a peça anda com o corpo: parada na origem, a imagem borraria só a capa no voo rápido
	if (Tela.GetNumSections() > 0) Tela.UpdateMeshSection_LinearColor(0, V3, N3, Uv, TArray<FLinearColor>(), Tan); else Tela.CreateMeshSection_LinearColor(0, V3, M.Desenho, N3, Uv, TArray<FLinearColor>(), Tan, false);
}
