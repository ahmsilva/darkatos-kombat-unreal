#include "DKCapa.h"
#include "DKVento.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr int32 Lin = 29;                             // linhas de pano, contando as da gola
	constexpr float Comprimento = 104.f, Barra = 86.f;    // da gola até a barra e a largura embaixo, em centímetros
	constexpr float Folga = 2.f, FolgaGola = 1.5f, Fatia = 1.f / 240.f; // distância do pano solto e da gola ao corpo; passo da conta do pano
	constexpr float Peso = 1300.f, AteBacia = 38.f;       // da última linha presa até a bacia

	struct FMolde
	{
		struct FBola { FName Osso; FVector Lugar; float R; bool bLivre; }; // bLivre: o pano pode passar pelos dois lados (braços e cabeça)
		struct FPonto { FVector Lugar, Fora; TArray<TPair<FName, double>> Pesos; };
		TArray<FBola> Bolas; TArray<FIntPoint> Elos; TArray<FPonto> Gola, Pele, Costas; int32 Col = 0, Presas = 0; bool bValido = false;
		FMolde()
		{
			FString T; TSharedPtr<FJsonObject> J;
			if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados/capa.json")))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
			const TArray<TSharedPtr<FJsonValue>> *B = nullptr, *E = nullptr, *G = nullptr, *C = nullptr, *A = nullptr;
			if (!J || !J->TryGetArrayField(TEXT("bolas"), B) || !J->TryGetArrayField(TEXT("elos"), E) || !J->TryGetArrayField(TEXT("gola"), G) || !J->TryGetArrayField(TEXT("pele"), C) || !J->TryGetArrayField(TEXT("costas"), A)) { UE_LOG(LogTemp, Error, TEXT("Falta ler capa.json")); return; }
			auto Vetor = [](const TArray<TSharedPtr<FJsonValue>>& L, int32 i) { return FVector(L[i]->AsNumber(), L[i + 1]->AsNumber(), L[i + 2]->AsNumber()); };
			Col = J->GetIntegerField(TEXT("colunas")); Presas = J->GetIntegerField(TEXT("presas"));
			for (const auto& X : *B) { const auto& L = X->AsArray(); const FString N = L[0]->AsString(); Bolas.Add({ FName(*N), Vetor(L, 1), float(L[4]->AsNumber()), N.Contains(TEXT("Arm")) || N.Contains(TEXT("Hand")) || N == TEXT("Head") || N == TEXT("Neck") }); }
			for (const auto& X : *E) { const auto& L = X->AsArray(); Elos.Add(FIntPoint(L[0]->AsNumber(), L[1]->AsNumber())); }
			for (const auto* Lista : { G, C, A }) for (const auto& X : *Lista) { const auto& L = X->AsArray(); FPonto Q; Q.Lugar = Vetor(L[0]->AsArray(), 0); Q.Fora = Vetor(L[1]->AsArray(), 0); for (int32 i = 2; i < L.Num(); i++) { const auto& O = L[i]->AsArray(); Q.Pesos.Emplace(FName(*O[0]->AsString()), O[1]->AsNumber()); } double Soma = 0.0; for (const auto& O : Q.Pesos) Soma += O.Value; for (auto& O : Q.Pesos) O.Value /= FMath::Max(Soma, 0.001); /* o arredondamento do arquivo, longe do centro do mundo, tiraria a gola do lugar */ (Lista == G ? Gola : Lista == C ? Pele : Costas).Add(Q); }
			bValido = Col > 2 && Presas > 0 && Presas < Lin && Gola.Num() == Col * Presas && Pele.Num() == Gola.Num();
			for (const FIntPoint& L : Elos) bValido &= Bolas.IsValidIndex(L.X) && Bolas.IsValidIndex(L.Y);
			if (!bValido) UE_LOG(LogTemp, Error, TEXT("capa.json esta incompleto"));
		}
	};
	const FMolde& Molde() { static const FMolde M; return M; }

	/** aproxima ou afasta dois pontos até a distância R. Encurtar custa menos que esticar: é daí que nascem as dobras */
	void Mola(FVector& A, FVector& B, double R, bool bFixo, double Estica, double Encolhe)
	{
		FVector D = B - A; const double S = FMath::Max(D.Size(), 0.001);
		D *= (S - R) / S * (S > R ? Estica : Encolhe);
		if (bFixo) B -= D; else { A += D * 0.5; B -= D * 0.5; }
	}
	/** afasta X até ficar Alvo acima dos pontos da pele que estão embaixo dele. Devolve o último lado para onde empurrou, ou zero */
	FVector Encosta(FVector& X, const TArray<FVector>& Pele, const TArray<FVector>& Fora, double Alvo, double Escala)
	{
		FVector Lado = FVector::ZeroVector; const double Longe2 = 49.0 * Escala * Escala, Perto2 = 7.0 * Escala * Escala;
		for (int32 j = 0; j < Pele.Num(); j++)
		{
			const FVector D = X - Pele[j]; if (D.SizeSquared() > Longe2) continue;
			const double Alto = FVector::DotProduct(D, Fora[j]); if (Alto < Alvo && (D - Fora[j] * Alto).SizeSquared() < Perto2) { X += Fora[j] * (Alvo - Alto); Lado = Fora[j]; }
		}
		return Lado;
	}
	void Mistura(TArray<FVector>& S, const TArray<FVector>& A, const TArray<FVector>& B, double K) { S.SetNumUninitialized(A.Num()); for (int32 i = 0; i < A.Num(); i++) S[i] = FMath::Lerp(A[i], B[i], K); }
}

UDKCapa::UDKCapa(const FObjectInitializer& Init) : Super(Init)
{
	SetUsingAbsoluteLocation(true); SetUsingAbsoluteRotation(true); SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PrimaryComponentTick.bCanEverTick = PrimaryComponentTick.bStartWithTickEnabled = true;
}

void UDKCapa::Agendar(USkeletalMeshComponent* Corpo, float Dt, float CargaKi)
{
	if (Dono != Corpo) { if (Dono.IsValid()) RemoveTickPrerequisiteComponent(Dono.Get()); Dono = Corpo; AddTickPrerequisiteComponent(Corpo); }
	DtDono = Dt; EnergiaAlvo = FMath::Clamp(CargaKi, 0.f, 2.f); bAgendada = true;
}
void UDKCapa::DefinirDano(float Dano, float Queimado, float Corte)
{
	DanoAtual = FMath::Clamp(Dano, 0.f, 1.f);
	QueimadoAtual = FMath::Clamp(Queimado, 0.f, 1.f);
	CorteAtual = FMath::Clamp(Corte, 0.f, 1.f);
	UMaterialInterface* Atual = GetMaterial(0);
	if (!Atual) return;
	if (!MatDano.IsValid() || MatDano.Get() != Atual)
	{
		UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(Atual);
		MatDano = Mid ? Mid : CreateAndSetMaterialInstanceDynamic(0);
	}
	if (MatDano.IsValid())
	{
		MatDano->SetScalarParameterValue(TEXT("Dano"), DanoAtual);
		MatDano->SetScalarParameterValue(TEXT("Queimado"), QueimadoAtual);
		MatDano->SetScalarParameterValue(TEXT("Corte"), CorteAtual);
	}
}
void UDKCapa::Reiniciar()
{
	bPronta = false; EnergiaAlvo = EnergiaKi = 0.f;
	DefinirDano(0.f, 0.f, 0.f);
}
void UDKCapa::TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcao)
{
	Super::TickComponent(Dt, Tipo, Funcao);
	if (bAgendada) { bAgendada = false; Atualizar(Dono.Get(), DtDono); }
}

/** onde estão agora a gola e o corpo */
void UDKCapa::Medir(USkeletalMeshComponent* Corpo)
{
	const FMolde& M = Molde(); const FReferenceSkeleton& R = Corpo->GetSkeletalMeshAsset()->GetRefSkeleton();
	TMap<FName, FTransform> Leva; // do repouso para a pose de agora, já no mundo
	auto Osso = [&](FName Nome) -> const FTransform&
	{
		if (const FTransform* T = Leva.Find(Nome)) return *T;
		const int32 Qual = R.FindBoneIndex(Nome); if (Qual == INDEX_NONE) return Leva.Add(Nome, Corpo->GetComponentTransform());
		FTransform Ref = R.GetRefBonePose()[Qual]; for (int32 p = R.GetParentIndex(Qual); p != INDEX_NONE; p = R.GetParentIndex(p)) Ref = Ref * R.GetRefBonePose()[p];
		return Leva.Add(Nome, Ref.Inverse() * Corpo->GetSocketTransform(Nome));
	};
	const FVector Tras(0, -1, 0); // no modelo a frente é Y
	Agora.Bolas.SetNumUninitialized(M.Bolas.Num()); Agora.Costas.SetNumUninitialized(M.Bolas.Num()); Agora.Gola.SetNumUninitialized(M.Gola.Num());
	for (int32 i = 0; i < M.Bolas.Num(); i++)
	{
		const FMolde::FBola& B = M.Bolas[i]; const FTransform T = Osso(B.Osso); Agora.Bolas[i] = T.TransformPosition(B.Lugar);
		Agora.Costas[i] = B.bLivre ? FVector::ZeroVector : T.TransformVectorNoScale(Tras);
	}
	auto NaPele = [&](const FMolde::FPonto& Q, FVector& Lugar, FVector& Fora) { Lugar = Fora = FVector::ZeroVector; for (const auto& O : Q.Pesos) { const FTransform& T = Osso(O.Key); Lugar += T.TransformPosition(Q.Lugar) * O.Value; Fora += T.TransformVectorNoScale(Q.Fora) * O.Value; } Fora = Fora.GetSafeNormal(); };
	Agora.Pele.SetNumUninitialized(M.Costas.Num()); Agora.Fora.SetNumUninitialized(M.Costas.Num()); for (int32 i = 0; i < M.Costas.Num(); i++) NaPele(M.Costas[i], Agora.Pele[i], Agora.Fora[i]);
	// a gola anda macia por cima dos ombros; onde um músculo sobe mais que ela, a pele a empurra, e os vizinhos acompanham
	TArray<FVector, TInlineAllocator<160>> Fora; TArray<double, TInlineAllocator<160>> Sobe; Fora.SetNumUninitialized(M.Gola.Num()); Sobe.SetNumUninitialized(M.Gola.Num());
	for (int32 i = 0; i < M.Gola.Num(); i++)
	{
		FVector S = FVector::ZeroVector, Pele; for (const auto& Q : M.Gola[i].Pesos) S += Osso(Q.Key).TransformPosition(M.Gola[i].Lugar) * Q.Value;
		NaPele(M.Pele[i], Pele, Fora[i]); Agora.Gola[i] = S; Sobe[i] = FMath::Clamp(FolgaGola * Corpo->GetComponentScale().X - FVector::DotProduct(S - Pele, Fora[i]), 0.0, 6.0);
	}
	for (int32 v = 0; v < 3; v++)
	{
		const auto Era = Sobe; const auto ForaEra = Fora;
		for (int32 i = 0; i < Era.Num(); i++) { const int32 k = i % M.Col; double S = 0.0; int32 N = 0; FVector D = ForaEra[i]; for (const int32 j : { k ? i - 1 : -1, k < M.Col - 1 ? i + 1 : -1, i - M.Col, i + M.Col }) if (Era.IsValidIndex(j)) { S += Era[j]; D += ForaEra[j]; N++; } Sobe[i] = FMath::Max(Era[i], S / N); Fora[i] = D.GetSafeNormal(); }
	}
	for (int32 i = 0; i < Sobe.Num(); i++) { Agora.Gola[i] += Fora[i] * Sobe[i]; if (i >= M.Col * 4) Encosta(Agora.Gola[i], Agora.Pele, Agora.Fora, FolgaGola * Corpo->GetComponentScale().X, Corpo->GetComponentScale().X); }
	Agora.Bacia = Corpo->GetSocketLocation("Hips"); Agora.Peito = Corpo->GetSocketLocation("Spine2"); Agora.CostasBacia = Osso("Hips").TransformVectorNoScale(Tras); Agora.CostasPeito = Osso("Spine2").TransformVectorNoScale(Tras);
	Escala = Corpo->GetComponentScale().X;
	Chao = FMath::Min(1.5, FMath::Min(Corpo->GetSocketLocation("LeftToeBase").Z, Corpo->GetSocketLocation("RightToeBase").Z)); // num buraco, ou no palco dos menus, o chão é mais baixo
}

/** a capa caída nas costas, com as dobras já começadas */
void UDKCapa::Nascer()
{
	const FMolde& M = Molde(); const int32 Col = M.Col, K = M.Presas; const double Dl = Comprimento * Escala / (Lin - K);
	P.SetNumUninitialized(Col * Lin); V.Init(FVector::ZeroVector, Col * Lin); Bate.Init(FVector::ZeroVector, Col * Lin); VelCorpo = FVector::ZeroVector;
	for (int32 i = 0; i < Agora.Gola.Num(); i++) P[i] = Agora.Gola[i];
	const int32 Base = (K - 1) * Col; const FVector Centro = P[Base + Col / 2], Baixo = (Agora.Bacia - Agora.Peito).GetSafeNormal(), Lado = FVector::CrossProduct(Baixo, Agora.CostasPeito).GetSafeNormal();
	for (int32 l = K; l < Lin; l++) for (int32 k = 0; k < Col; k++)
	{
		const double F = (l - K + 1) / double(Lin - K), Onda = FMath::Sin(k * 1.35) * 3.0 * F; const FVector De = P[Base + k] - Centro;
		P[l * Col + k] = Centro + Baixo * (l - K + 1) * Dl + Lado * FVector::DotProduct(De, Lado) * (1.0 + F * 0.45) + Agora.CostasPeito * ((3.0 + F * 6.0 + Onda) * Escala);
	}
	Antes = Agora; bPronta = true;
	for (int32 i = 0; i < 150; i++) Passo(Fatia, 1.f); // assenta antes de aparecer
	V.Init(FVector::ZeroVector, Col * Lin);
}

void UDKCapa::Atualizar(USkeletalMeshComponent* Corpo, float Dt)
{
	if (!Corpo || !Corpo->GetSkeletalMeshAsset() || !Molde().bValido) return;
	const FVector Era = Tronco; const FQuat GiroEra = Giro; const int32 Col = Molde().Col;
	Swap(Antes, Agora); Medir(Corpo); Tronco = Agora.Peito; Giro = Corpo->GetSocketQuaternion("Spine1");
	if (!bPronta) { Nascer(); Desenhar(); return; }

	// o pano acompanha a maior parte do movimento do corpo e só o resto vira balanço: numa arrancada ele arrasta, mas não fica para trás
	const FVector Pulo = Tronco - Era; FQuat Vira = Giro * GiroEra.Inverse(); Vira.EnforceShortestArcWith(FQuat::Identity);
	const bool bParado = Dt <= 0.f, bSalto = (Pulo.Size() > 200.0 && Pulo.Size() > 12000.0 * Dt) || Vira.GetAngle() > FMath::DegreesToRadians(75.0) || bParado; // sumiu e apareceu noutro lugar, ou o jogo parou no impacto
	const FVector Leva = bSalto ? Pulo : Pulo - (Pulo * 0.2).GetClampedToMaxSize(200.0 * Dt);
	auto Carrega = [&](FVector& X, const FQuat& Q) { X = Era + Leva + Q.RotateVector(X - Era); };
	for (int32 l = 0; l < Lin; l++)
	{
		const FQuat Q = bSalto ? Vira : FQuat::Slerp(FQuat::Identity, Vira, FMath::Lerp(0.92, 0.55, l / double(Lin - 1))); // embaixo o pano demora mais a virar
		for (int32 i = l * Col; i < (l + 1) * Col; i++) { Carrega(P[i], Q); V[i] = Q.RotateVector(V[i]); }
	}
	if (bParado) { for (int32 i = 0; i < Agora.Gola.Num(); i++) P[i] = Agora.Gola[i]; Meio = Agora; Desviar(); Desenhar(); return; }
	// o corpo de antes vem junto: sobra só o que ele mexeu, e o pano o encontra aos poucos em vez de já acordar dentro dele
	const FQuat QC = bSalto ? Vira : FQuat::Slerp(FQuat::Identity, Vira, 0.85);
	for (TArray<FVector>* L : { &Antes.Bolas, &Antes.Gola, &Antes.Pele }) for (FVector& X : *L) Carrega(X, QC);
	for (TArray<FVector>* L : { &Antes.Costas, &Antes.Fora }) for (FVector& X : *L) X = QC.RotateVector(X);
	Carrega(Antes.Bacia, QC); Carrega(Antes.Peito, QC); Antes.CostasBacia = QC.RotateVector(Antes.CostasBacia); Antes.CostasPeito = QC.RotateVector(Antes.CostasPeito);
	if (bSalto) Antes = Agora; else VelCorpo += (Pulo / Dt - VelCorpo) * (1.0 - FMath::Exp(-15.0 * Dt));
	const float TaxaKi = EnergiaAlvo > EnergiaKi ? 22.f : 8.f;
	EnergiaKi += (EnergiaAlvo - EnergiaKi) * (1.f - FMath::Exp(-TaxaKi * Dt));

	const int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / Fatia - 0.01f), 1, 12);
	for (int32 i = 1; i <= N; i++) Passo(Dt / N, i / float(N));
	Desenhar();
}

/** um passo do pano. Parte: quanto do caminho entre o corpo de antes e o de agora já passou */
void UDKCapa::Passo(float H, float Parte)
{
	const FMolde& M = Molde(); const int32 Col = M.Col, K = M.Presas; const double Dl = Comprimento * Escala / (Lin - K); Tempo += H;
	Mistura(Meio.Bolas, Antes.Bolas, Agora.Bolas, Parte); Mistura(Meio.Costas, Antes.Costas, Agora.Costas, Parte); Mistura(Meio.Gola, Antes.Gola, Agora.Gola, Parte); Mistura(Meio.Pele, Antes.Pele, Agora.Pele, Parte); Mistura(Meio.Fora, Antes.Fora, Agora.Fora, Parte);
	Meio.Bacia = FMath::Lerp(Antes.Bacia, Agora.Bacia, Parte); Meio.Peito = FMath::Lerp(Antes.Peito, Agora.Peito, Parte); Meio.CostasBacia = FMath::Lerp(Antes.CostasBacia, Agora.CostasBacia, Parte).GetSafeNormal(); Meio.CostasPeito = FMath::Lerp(Antes.CostasPeito, Agora.CostasPeito, Parte).GetSafeNormal();
	for (int32 i = 0; i < Meio.Gola.Num(); i++) P[i] = Meio.Gola[i];

	static TArray<FVector> Era; Era = P;
	FVector Ar = (VelCorpo * -0.7).GetClampedToMaxSize(3500.0); const FVector Baixo = (Meio.Bacia - Meio.Peito).GetSafeNormal(); if (const double Sobe = FVector::DotProduct(Ar, Baixo); Sobe < 0.0) Ar -= Baixo * (Sobe * 0.85); // de marcha a ré ela abre atrás, sem virar capuz
	const double Sopro = Ar.Size(), Aperta = Peso * FMath::Max(0.0, Meio.CostasBacia.Z) * FMath::Min(1.0, Sopro / 2500.0), Atrito = FMath::Exp(-H * 2.4); // o ar empurra a capa para trás no voo e some na freada
	// vento global da arena (m/s -> cm/s²), mantendo a direção N/S/L/O com ondulação natural e estabilidade em tempestades
	const FVector VentoAr(DKVento::Vetor());
	const double ForcaVento = FMath::Clamp(double(DKVento::Forca()), 0.3, 2.0);
	FVector VentoBase = (VentoAr * 145.0).GetClampedToMaxSize(1600.0);
	if (const double SobeV = FVector::DotProduct(VentoBase, Baixo); SobeV < 0.0) VentoBase -= Baixo * (SobeV * 0.75); // rajada para cima não vira capuz
	const FVector DirVento = VentoBase.GetSafeNormal();
	const FVector LadoVento = FVector::CrossProduct(DirVento, FVector::UpVector).GetSafeNormal();
	const bool bKi = EnergiaKi > 0.001f;
	const FVector LadoCorpo = bKi ? FVector::CrossProduct(Baixo, Meio.CostasBacia).GetSafeNormal() : FVector::ZeroVector;
	for (int32 l = K; l < Lin; l++)
	{
		const double F = (l - K + 1) / double(Lin - K);
		const double EscalaVento = 0.30 + 0.70 * F; // gola firme, barra solta acompanhando o vento
		for (int32 k = 0; k < Col; k++)
		{
			const int32 i = l * Col + k;
			const double Onda = FMath::Sin(Tempo * 4.2 + k * 0.55 - l * 0.32) * 0.35 + FMath::Sin(Tempo * 7.8 - k * 0.35 - l * 0.58) * 0.15;
			const double Flutua = FMath::Sin(Tempo * 5.6 + k * 0.72 - l * 0.41) * (65.0 + 115.0 * ForcaVento) * F;
			FVector ForcaAr = (VentoBase * (EscalaVento * (1.0 + Onda)) + LadoVento * Flutua).GetClampedToMaxSize(2200.0);
			if (bKi)
			{
				// carga de ki / especial: corrente ascendente de baixo para cima (+l) jogando a capa para trás com chicoteio rápido e brusco
				const double S1 = FMath::Sin(Tempo * 23.0 + l * 0.62 - k * 0.85), S2 = FMath::Sin(Tempo * 37.0 + l * 0.95 + k * 1.15);
				const double ChicoteTras = (S1 * 0.65 + S2 * 0.35 + S1 * S1 * S1 * 0.45) * (EnergiaKi * (220.0 + 680.0 * F));
				const double ChicoteLado = (FMath::Sin(Tempo * 27.0 + l * 0.78 + k * 0.92) * 0.6 + FMath::Cos(Tempo * 43.0 + l * 1.10 - k * 0.70) * 0.4) * (EnergiaKi * (180.0 + 520.0 * F));
				const FVector KiForca = (Meio.CostasBacia * (EnergiaKi * (320.0 + 980.0 * F) + ChicoteTras) - Baixo * (EnergiaKi * (180.0 + 480.0 * F)) + LadoCorpo * ChicoteLado).GetClampedToMaxSize(2800.0);
				ForcaAr = (ForcaAr + KiForca).GetClampedToMaxSize(3200.0);
			}
			const double Ergue = F * (Aperta * 0.85 + Sopro * 0.22 * FMath::Sin(Tempo * 15.0 - l * 0.55 + k * 0.4)); // voando deitado, o pano flutua sobre as costas; em qualquer voo, ondula
			V[i] = V[i] * Atrito + (FVector(0, 0, -Peso) + Ar + ForcaAr + Meio.CostasBacia * Ergue) * H; P[i] += V[i] * H;
		}
	}
	double Topo = 0.0; for (int32 k = 1; k < Col; k++) Topo += FVector::Dist(Agora.Gola[(K - 1) * Col + k], Agora.Gola[(K - 1) * Col + k - 1]);
	for (int32 v = 0; v < 3; v++) for (int32 l = K; l < Lin; l++)
	{
		const double W = FMath::Lerp(Topo, double(Barra * Escala), (l - K + 1) / double(Lin - K)) / (Col - 1), Dg = FMath::Sqrt(W * W + Dl * Dl); const bool bFixo = l == K;
		for (int32 k = 0; k < Col; k++)
		{
			const int32 i = l * Col + k;
			Mola(P[i - Col], P[i], Dl, bFixo, 1.0, 0.5);
			if (k) { Mola(P[i - 1], P[i], W, false, 1.0, 0.2); Mola(P[i - Col - 1], P[i], Dg, bFixo, 0.4, 0.1); Mola(P[i - Col], P[i - 1], Dg, bFixo, 0.4, 0.1); }
			if (k > 1) Mola(P[i - 2], P[i], W * 2.0, false, 0.0, 0.12);
			if (l > K) Mola(P[i - Col * 2], P[i], Dl * 2.0, l == K + 1, 0.0, 0.25); // o pano não dobra em quina
		}
	}
	for (int32 i = K * Col; i < P.Num(); i++) { const FVector& Pn = P[(K - 1) * Col + i % Col]; P[i] = Pn + (P[i] - Pn).GetClampedToMaxSize((i / Col - K + 1) * Dl * 1.04); } // o pano não estica como borracha
	static TArray<FVector> Livre; Livre = P; Desviar();
	for (int32 i = K * Col; i < P.Num(); i++)
	{
		V[i] = (Livre[i] - Era[i]) / H; // o corpo afasta o pano sem arremessá-lo
		if (!Bate[i].IsZero()) { const double Entra = FVector::DotProduct(V[i], Bate[i]); if (Entra < 0.0) V[i] -= Bate[i] * Entra; V[i] *= FMath::Exp(-H * 6.0); }
		V[i] = V[i].GetClampedToMaxSize(3000.0);
	}
}

/** tira do corpo o pano que entrou nele */
void UDKCapa::Desviar()
{
	const FMolde& M = Molde(); const int32 Col = M.Col, K = M.Presas; const double Dl = Comprimento * Escala / (Lin - K), Fora = Folga * Escala;
	const FVector Coluna = Meio.Peito - Meio.Bacia; const double Coluna2 = FMath::Max(Coluna.SizeSquared(), 1.0); const FVector Baixo = -Coluna.GetSafeNormal();
	struct FElo { FVector A, D, Costas, Meio; double RA, RD, Longe2, D2; }; TArray<FElo, TInlineAllocator<64>> Elos;
	for (int32 e = M.Elos.Num() - 1; e >= 0; e--) // o tronco por último: se o braço aperta o pano contra as costas, quem manda são as costas
	{
		const int32 a = M.Elos[e].X, b = M.Elos[e].Y; FElo& E = Elos.AddDefaulted_GetRef(); E.A = Meio.Bolas[a]; E.D = Meio.Bolas[b] - E.A; E.Costas = (Meio.Costas[a] + Meio.Costas[b]).GetSafeNormal();
		E.RA = M.Bolas[a].R * Escala + Fora; E.RD = (M.Bolas[b].R - M.Bolas[a].R) * Escala; E.Meio = E.A + E.D * 0.5; E.D2 = FMath::Max(E.D.SizeSquared(), 0.001); E.Longe2 = FMath::Square(E.D.Size() * 0.5 + FMath::Max(E.RA, E.RA + E.RD));
	}
	for (int32 i = K * Col; i < P.Num(); i++)
	{
		FVector& X = P[i]; Bate[i] = FVector::ZeroVector; const double Desce = (i / Col - K + 1) * Dl;
		// fica atrás do corpo; das pernas para baixo pode avançar um pouco, para cair dos lados
		{
			const double T = FMath::Clamp(FVector::DotProduct(X - Meio.Bacia, Coluna) / Coluna2, 0.0, 1.0); const FVector C = FMath::Lerp(Meio.CostasBacia, Meio.CostasPeito, T).GetSafeNormal();
			const double Falta = 2.0 * Escala - FMath::Max(0.0, Desce - AteBacia * Escala) * 0.6 - FVector::DotProduct(X - Meio.Bacia - Coluna * T, C); if (Falta > 0.0) { X += C * Falta; Bate[i] = C; }
		}
		// abre no máximo até ficar de pé nas costas: se passasse dos ombros, enroscava na cabeça
		if (const double Falta = Desce * 0.2 - FVector::DotProduct(X - P[(K - 1) * Col + i % Col], Baixo); Falta > 0.0) { X += Baixo * Falta; Bate[i] = Baixo; }
		for (const FElo& E : Elos)
		{
			if (FVector::DistSquared(X, E.Meio) >= E.Longe2) continue;
			const double T = FMath::Clamp(FVector::DotProduct(X - E.A, E.D) / E.D2, 0.0, 1.0), R = E.RA + E.RD * T; const FVector B = E.A + E.D * T; FVector D = X - B;
			if (D.SizeSquared() >= R * R) continue;
			const double Frente = FVector::DotProduct(D, E.Costas); if (Frente < 0.0) D -= E.Costas * (2.0 * Frente); // sai sempre pelas costas, nunca pela barriga
			const FVector N = D.GetSafeNormal(KINDA_SMALL_NUMBER, E.Costas.IsZero() ? Meio.CostasPeito : E.Costas); X = B + N * R; Bate[i] = N;
		}
		if (i < (K + 6) * Col) if (const FVector N = Encosta(X, Meio.Pele, Meio.Fora, Fora, Escala); !N.IsZero()) Bate[i] = N;
		if (X.Z < Chao) { X.Z = Chao; Bate[i] = FVector::UpVector; }
	}
}

/** a conta usa poucos pontos; o desenho põe mais um entre cada dois, em curva, para a dobra não sair em quina nem a sombra em triângulos */
void UDKCapa::Desenhar()
{
	const int32 Col = Molde().Col, C2 = Col * 2 - 1, L2 = Lin * 2 - 1, N = C2 * L2;
	TArray<FVector> Lugar, Normais; TArray<FVector2D> Uv; TArray<FProcMeshTangent> Tan; Lugar.SetNumUninitialized(N); Normais.SetNumUninitialized(N); Uv.SetNumUninitialized(N); Tan.SetNum(N);
	for (int32 l = 0; l < Lin; l++) for (int32 k = 0; k < Col; k++) Lugar[l * 2 * C2 + k * 2] = P[l * Col + k] - Tronco;
	auto Curva = [&](int32 De, int32 Salto, int32 Qual, int32 Fim) // o ponto do meio entre dois vizinhos, na linha que começa em De
	{
		const FVector &B = Lugar[De + Salto * (Qual - 1)], &C = Lugar[De + Salto * (Qual + 1)];
		const FVector A = Qual > 2 ? Lugar[De + Salto * (Qual - 3)] : B * 2.0 - C, D = Qual + 3 <= Fim ? Lugar[De + Salto * (Qual + 3)] : C * 2.0 - B;
		return ((B + C) * 9.0 - A - D) / 16.0;
	};
	for (int32 l = 0; l < L2; l += 2) for (int32 k = 1; k < C2; k += 2) Lugar[l * C2 + k] = Curva(l * C2, 1, k, C2 - 1);
	for (int32 l = 1; l < L2; l += 2) for (int32 k = 0; k < C2; k++) Lugar[l * C2 + k] = Curva(k, C2, l, L2 - 1);
	for (int32 i = 0; i < N; i++)
	{
		const int32 l = i / C2, k = i % C2; const FVector U = Lugar[k < C2 - 1 ? i + 1 : i] - Lugar[k ? i - 1 : i], W = Lugar[l < L2 - 1 ? i + C2 : i] - Lugar[l ? i - C2 : i];
		Normais[i] = FVector::CrossProduct(U, W).GetSafeNormal(); Tan[i].TangentX = U.GetSafeNormal(); Uv[i] = FVector2D(k / double(C2 - 1), l / double(L2 - 1));
	}
	SetWorldLocation(Tronco); // a peça anda com o corpo: parada na origem, a imagem borraria só a capa no voo rápido
	if (GetNumSections() > 0) { UpdateMeshSection_LinearColor(0, Lugar, Normais, Uv, TArray<FLinearColor>(), Tan); return; }
	TArray<int32> Tri; for (int32 l = 0; l < L2 - 1; l++) for (int32 k = 0; k < C2 - 1; k++) { const int32 i = l * C2 + k; Tri.Append({ i, i + C2, i + 1, i + 1, i + C2, i + C2 + 1 }); }
	CreateMeshSection_LinearColor(0, Lugar, Tri, Normais, Uv, TArray<FLinearColor>(), Tan, false);
}
