#include "DKCapa.h"
#include "DKManto.h"
#include "DKMusculo.h"
#include "DKVento.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr float Folga = 2.f, Fatia = 1.f / 240.f; // distância do pano solto ao corpo; passo da conta do pano
	constexpr float Peso = 1300.f;

	struct FMolde
	{
		FDKMusculoCapa Musculo; // os mesmos pontos, na ordem gola, pele, costas e ombros, quando o corpo tem musculatura
		struct FBola { FName Osso; FVector Lugar; float R; bool bLivre; }; // bLivre: o pano pode passar pelos dois lados (braços e cabeça)
		struct FPonto { FVector Lugar, Fora; TArray<TPair<FName, double>> Pesos; };
		TArray<FBola> Bolas; TArray<FIntPoint> Elos; TArray<FPonto> Gola, Pele, Costas, Ombros; int32 Col = 0, Presas = 0; bool bValido = false;
		int32 Lin = 29;                             // linhas de pano, contando as da gola
		float Comprimento = 104.f, Barra = 86.f;    // da gola até a barra e a largura embaixo, em centímetros
		float FolgaGola = 1.5f, AteBacia = 38.f;    // distância da gola ao corpo; da última linha presa até a bacia
		/** a capa costurada no traje: Manto, do decote até onde o pano se solta, em cm; Relevo, por ponto do desenho do manto, quanto o pano sai da grade para seguir as dobras do traje; em cada vão da grade entram SubC colunas e SubL linhas */
		TArray<float> Relevo; float Manto = 0.f; int32 SubC = 2, SubL = 2;
		/** a capa modelada (corpo/dedos/9_capa.py): cada ponto tem um lugar na grade de pano (coluna e linha, com fração), quanto sai dela e para onde olha quando o pano está esticado */
		struct FFio { float C, L, Sai; FVector3f N, T; float Sinal; FVector2f Uv; };
		TArray<FFio> Fios; TArray<int32> Tri; TArray<float> VaoU, VaoW; // em cada nó da grade desenhada, com o pano em repouso: de uma coluna à outra e de uma linha à outra
		FMolde(const TCHAR* Arquivo, const TCHAR* Quem)
		{
			FString T; TSharedPtr<FJsonObject> J;
			if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados") / Arquivo))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
			const TArray<TSharedPtr<FJsonValue>> *B = nullptr, *E = nullptr, *G = nullptr, *C = nullptr, *A = nullptr, *O2 = nullptr;
			if (!J || !J->TryGetArrayField(TEXT("bolas"), B) || !J->TryGetArrayField(TEXT("elos"), E) || !J->TryGetArrayField(TEXT("gola"), G) || !J->TryGetArrayField(TEXT("pele"), C) || !J->TryGetArrayField(TEXT("costas"), A) || !J->TryGetArrayField(TEXT("ombros"), O2)) { UE_LOG(LogTemp, Error, TEXT("Falta ler %s"), Arquivo); return; }
			auto Vetor = [](const TArray<TSharedPtr<FJsonValue>>& L, int32 i) { return FVector(L[i]->AsNumber(), L[i + 1]->AsNumber(), L[i + 2]->AsNumber()); };
			Col = J->GetIntegerField(TEXT("colunas")); Presas = J->GetIntegerField(TEXT("presas"));
			J->TryGetNumberField(TEXT("linhas"), Lin); J->TryGetNumberField(TEXT("comprimento"), Comprimento); J->TryGetNumberField(TEXT("barra"), Barra); J->TryGetNumberField(TEXT("bacia"), AteBacia); J->TryGetNumberField(TEXT("folgaGola"), FolgaGola);
			for (const auto& X : *B) { const auto& L = X->AsArray(); const FString N = L[0]->AsString(); Bolas.Add({ FName(*N), Vetor(L, 1), float(L[4]->AsNumber()), N.Contains(TEXT("Arm")) || N.Contains(TEXT("Hand")) || N == TEXT("Head") || N == TEXT("Neck") }); }
			for (const auto& X : *E) { const auto& L = X->AsArray(); Elos.Add(FIntPoint(L[0]->AsNumber(), L[1]->AsNumber())); }
			for (const auto* Lista : { G, C, A, O2 }) for (const auto& X : *Lista) { const auto& L = X->AsArray(); FPonto Q; Q.Lugar = Vetor(L[0]->AsArray(), 0); Q.Fora = Vetor(L[1]->AsArray(), 0); for (int32 i = 2; i < L.Num(); i++) { const auto& O = L[i]->AsArray(); Q.Pesos.Emplace(FName(*O[0]->AsString()), O[1]->AsNumber()); } double Soma = 0.0; for (const auto& O : Q.Pesos) Soma += O.Value; for (auto& O : Q.Pesos) O.Value /= FMath::Max(Soma, 0.001); /* o arredondamento do arquivo, longe do centro do mundo, tiraria a gola do lugar */ (Lista == G ? Gola : Lista == C ? Pele : Lista == A ? Costas : Ombros).Add(Q); }
			bValido = Col > 2 && Presas > 0 && Presas < Lin && Gola.Num() == Col * Presas && Pele.Num() == Gola.Num() && Ombros.Num() % FMath::Max(Col, 1) == 0 && Ombros.Num() < Col * (Lin - Presas);
			for (const FIntPoint& L : Elos) bValido &= Bolas.IsValidIndex(L.X) && Bolas.IsValidIndex(L.Y);
			if (const TArray<TSharedPtr<FJsonValue>>* R = nullptr; J->TryGetArrayField(TEXT("relevo"), R))
			{
				J->TryGetNumberField(TEXT("manto"), Manto); J->TryGetNumberField(TEXT("subColunas"), SubC); J->TryGetNumberField(TEXT("subLinhas"), SubL);
				Relevo.Reserve(R->Num()); for (const auto& X : *R) Relevo.Add(X->AsNumber()); bValido &= Manto > 0.f && SubC > 0 && SubL > 0 && Relevo.Num() == ((Col - 1) * SubC + 1) * ((Presas - 1) * SubL + 1);
			}
			if (FString N; J->TryGetStringField(TEXT("malha"), N)) LerMalha(FPaths::ProjectContentDir() / TEXT("Dados") / N);
			if (!bValido) UE_LOG(LogTemp, Error, TEXT("%s esta incompleto"), Arquivo);
			Musculo.Ler(Quem, Gola.Num() + Pele.Num() + Costas.Num() + Ombros.Num());
		}
		void LerMalha(const FString& Arquivo)
		{
			TArray<uint8> D; int32 Cab[4] = {}; const int32 Ini = 4 + sizeof(Cab); if (!FFileHelper::LoadFileToArray(D, *Arquivo) || D.Num() < Ini || FMemory::Memcmp(D.GetData(), "DKC2", 4)) { bValido = false; return; }
			FMemory::Memcpy(Cab, D.GetData() + 4, sizeof(Cab)); const int64 NV = Cab[2], NI = Cab[3], NG = int64(Col * 2 - 1) * (Lin * 2 - 1);
			if (Cab[0] != Col || Cab[1] != Lin || NV <= 0 || NI <= 0 || D.Num() != Ini + (NG * 2 + NV * 12 + NI) * 4) { bValido = false; return; }
			VaoU.SetNumUninitialized(NG); FMemory::Memcpy(VaoU.GetData(), D.GetData() + Ini, NG * 4); VaoW.SetNumUninitialized(NG); FMemory::Memcpy(VaoW.GetData(), D.GetData() + Ini + NG * 4, NG * 4); TArray<float> F; F.SetNumUninitialized(NV * 12); FMemory::Memcpy(F.GetData(), D.GetData() + Ini + NG * 8, NV * 48);
			Tri.SetNumUninitialized(NI); FMemory::Memcpy(Tri.GetData(), D.GetData() + Ini + NG * 8 + NV * 48, NI * 4); for (const int32 i : Tri) bValido &= i >= 0 && i < NV;
			Fios.Reserve(NV); for (const float* X = F.GetData(); Fios.Num() < NV; X += 12) Fios.Add({ X[0], X[1], X[2], FVector3f(X[3], X[4], X[5]), FVector3f(X[6], X[7], X[8]), X[9], FVector2f(X[10], X[11]) });
		}
	};
	const FMolde& Molde(int32 Qual) { static const FMolde Dedos(TEXT("capa.json"), TEXT("Dedos")); if (!Qual) return Dedos; if (Qual == 3) { static const FMolde Roveda(TEXT("capa_roveda.json"), TEXT("Roveda")); return Roveda; } static const FMolde Soberano(TEXT("capa_soberano.json"), TEXT("Soberano")); return Soberano; }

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
	SetCollisionEnabled(ECollisionEnabled::NoCollision); SetReceivesDecals(false); // as marcas do chão (cratera, queimado, gelo) são projetadas numa caixa que sobe até a barra: sem isto a terra aparecia pintada no pano
	PrimaryComponentTick.bCanEverTick = PrimaryComponentTick.bStartWithTickEnabled = true;
}

UDKCapa::~UDKCapa() = default;

void UDKCapa::Vestir(int32 Qual)
{
	if (Molda != Qual) { Molda = Qual; ClearAllMeshSections(); MatDano.Reset(); } // cada capa tem o seu número de pontos e material
	if (!Mario()) Manto.Reset(); else if (!Manto) Manto = MakeShared<FDKManto>();
	Reiniciar();
}
double UDKCapa::Comprido() const { return Molde(Molda).Comprimento * Escala * (1.0 + (0.5 - 0.22 * Envolve) * Grandeza); } // em volta do corpo ela só encosta no chão; ao vento, pode ser mais comprida
double UDKCapa::Largo(double F, double Topo) const { const double B = Molde(Molda).Barra * Escala; return Topo + (B - Topo) * FMath::Pow(F, 0.6) + B * 1.5 * Grandeza * FMath::Pow(F, 1.5); } // alarga depressa até cobrir os ombros; o que cresce, cresce embaixo

void UDKCapa::Agendar(USkeletalMeshComponent* Corpo, float Dt, float CargaKi, float QuantoCampo)
{
	if (Dono != Corpo) { if (Dono.IsValid()) RemoveTickPrerequisiteComponent(Dono.Get()); Dono = Corpo; AddTickPrerequisiteComponent(Corpo); }
	DtDono = Dt; EnergiaAlvo = FMath::Clamp(CargaKi, 0.f, 2.f); CampoAlvo = FMath::Clamp(QuantoCampo, 0.f, 1.f); bAgendada = true;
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
		if (!Molda) MatDano->SetScalarParameterValue(TEXT("Sol"), SolAtual); // só o pano do Dedos queima
	}
}
void UDKCapa::Tranco(const FVector& Vel)
{
	if (Mario()) { if (Manto) Manto->Tranco(Vel); return; }
	if (bPronta) for (int32 i = 0; i < V.Num(); i++) V[i] += Vel * FMath::Min(1.0, 1.4 * i / V.Num()); // as linhas vão da gola à barra
}

void UDKCapa::Reiniciar()
{
	bPronta = false; EnergiaAlvo = EnergiaKi = CampoAlvo = Campo = Grandeza = GrandezaAlvo = Envolve = EnvolveAlvo = 0.f; Sopra = SopraAlvo = FVector::ZeroVector; if (Manto) Manto->Reiniciar();
	SolAtual = 0.f; DefinirDano(0.f, 0.f, 0.f);
}
void UDKCapa::TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcao)
{
	Super::TickComponent(Dt, Tipo, Funcao);
	if (bAgendada) { bAgendada = false; Atualizar(Dono.Get(), DtDono); }
}

/** onde estão agora a gola e o corpo */
void UDKCapa::Medir(USkeletalMeshComponent* Corpo)
{
	const FMolde& M = Molde(Molda); const FReferenceSkeleton& R = Corpo->GetSkeletalMeshAsset()->GetRefSkeleton();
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
	const bool bCarne = M.Musculo.Serve(R); TArray<FVector> Passo; if (bCarne) M.Musculo.Levar(Corpo, Passo); // com musculatura, o ponto segue também o deltoide e a forma do músculo
	const int32 DaPele = M.Gola.Num(), DasCostas = DaPele + M.Pele.Num(), DosOmbros = DasCostas + M.Costas.Num();
	auto NaPele = [&](const FMolde::FPonto& Q, int32 n, FVector& Lugar, FVector& Fora)
	{
		Lugar = Fora = FVector::ZeroVector; const FVector Onde = bCarne ? Q.Lugar + Passo[n] : Q.Lugar;
		auto Soma = [&](FName Nome, double W) { const FTransform& T = Osso(Nome); Lugar += T.TransformPosition(Onde) * W; Fora += T.TransformVectorNoScale(Q.Fora) * W; };
		if (bCarne) for (const auto& O : M.Musculo.Pesos[n]) Soma(M.Musculo.Ossos[O.Key], O.Value); else for (const auto& O : Q.Pesos) Soma(O.Key, O.Value);
		Fora = Fora.GetSafeNormal();
	};
	Agora.Pele.SetNumUninitialized(M.Costas.Num()); Agora.Fora.SetNumUninitialized(M.Costas.Num()); for (int32 i = 0; i < M.Costas.Num(); i++) NaPele(M.Costas[i], DasCostas + i, Agora.Pele[i], Agora.Fora[i]);
	Agora.Ombros.SetNumUninitialized(M.Ombros.Num()); Agora.Sai.SetNumUninitialized(M.Ombros.Num()); for (int32 i = 0; i < M.Ombros.Num(); i++) { NaPele(M.Ombros[i], DosOmbros + i, Agora.Ombros[i], Agora.Sai[i]); Agora.Ombros[i] += Agora.Sai[i] * (0.8 * Corpo->GetComponentScale().X); }
	// a gola anda macia por cima dos ombros; onde um músculo sobe mais que ela, a pele a empurra, e os vizinhos acompanham
	TArray<FVector, TInlineAllocator<160>> Fora; TArray<double, TInlineAllocator<160>> Sobe; Fora.SetNumUninitialized(M.Gola.Num()); Sobe.SetNumUninitialized(M.Gola.Num());
	for (int32 i = 0; i < M.Gola.Num(); i++)
	{
		FVector S, Pele; NaPele(M.Gola[i], i, S, Fora[i]); NaPele(M.Pele[i], DaPele + i, Pele, Fora[i]); Agora.Gola[i] = S; Sobe[i] = FMath::Clamp(M.FolgaGola * Corpo->GetComponentScale().X - FVector::DotProduct(S - Pele, Fora[i]), 0.0, 6.0);
	}
	for (int32 v = 0; v < 3; v++)
	{
		const auto Era = Sobe; const auto ForaEra = Fora;
		for (int32 i = 0; i < Era.Num(); i++) { const int32 k = i % M.Col; double S = 0.0; int32 N = 0; FVector D = ForaEra[i]; for (const int32 j : { k ? i - 1 : -1, k < M.Col - 1 ? i + 1 : -1, i - M.Col, i + M.Col }) if (Era.IsValidIndex(j)) { S += Era[j]; D += ForaEra[j]; N++; } Sobe[i] = FMath::Max(Era[i], S / N); Fora[i] = D.GetSafeNormal(); }
	}
	for (int32 i = 0; i < Sobe.Num(); i++) { Agora.Gola[i] += Fora[i] * Sobe[i]; if (i >= M.Col * 4 && M.Relevo.IsEmpty()) /* a costurada já tem a pele exata embaixo de cada ponto */ Encosta(Agora.Gola[i], Agora.Pele, Agora.Fora, M.FolgaGola * Corpo->GetComponentScale().X, Corpo->GetComponentScale().X); }
	Agora.Bacia = Corpo->GetSocketLocation("Hips"); Agora.Peito = Corpo->GetSocketLocation("Spine2"); Agora.CostasBacia = Osso("Hips").TransformVectorNoScale(Tras); Agora.CostasPeito = Osso("Spine2").TransformVectorNoScale(Tras);
	Escala = Corpo->GetComponentScale().X;
	Chao = FMath::Min(1.5, FMath::Min(Corpo->GetSocketLocation("LeftToeBase").Z, Corpo->GetSocketLocation("RightToeBase").Z)); // num buraco, ou no palco dos menus, o chão é mais baixo
}

/** a capa caída nas costas, com as dobras já começadas */
void UDKCapa::Nascer()
{
	const FMolde& M = Molde(Molda); const int32 Col = M.Col, Lin = M.Lin, K = M.Presas; const double Dl = Comprido() / (Lin - K);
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
	if (Mario()) { if (Manto) { Manto->EnergiaAlvo = EnergiaAlvo; Manto->CampoAlvo = CampoAlvo; Manto->SopraAlvo = SopraAlvo; Manto->Atualizar(Corpo, Bainha.Get(), Dt, *this); } return; }
	if (!Corpo || !Corpo->GetSkeletalMeshAsset() || !Molde(Molda).bValido) return;
	const FVector Era = Tronco; const FQuat GiroEra = Giro; const int32 Col = Molde(Molda).Col, Lin = Molde(Molda).Lin;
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
	for (TArray<FVector>* L : { &Antes.Bolas, &Antes.Gola, &Antes.Ombros, &Antes.Pele }) for (FVector& X : *L) Carrega(X, QC);
	for (TArray<FVector>* L : { &Antes.Costas, &Antes.Fora, &Antes.Sai }) for (FVector& X : *L) X = QC.RotateVector(X);
	Carrega(Antes.Bacia, QC); Carrega(Antes.Peito, QC); Antes.CostasBacia = QC.RotateVector(Antes.CostasBacia); Antes.CostasPeito = QC.RotateVector(Antes.CostasPeito);
	if (bSalto) Antes = Agora; else VelCorpo += (Pulo / Dt - VelCorpo) * (1.0 - FMath::Exp(-15.0 * Dt));
	const float TaxaKi = EnergiaAlvo > EnergiaKi ? 22.f : 8.f;
	EnergiaKi += (EnergiaAlvo - EnergiaKi) * (1.f - FMath::Exp(-TaxaKi * Dt)); Campo += (CampoAlvo - Campo) * (1.f - FMath::Exp(-(CampoAlvo > Campo ? 4.5f : 2.5f) * Dt));

	Grandeza += (GrandezaAlvo - Grandeza) * (1.f - FMath::Exp(-(GrandezaAlvo > Grandeza ? 2.6f : 1.8f) * Dt)); Sopra += (SopraAlvo - Sopra) * (1.0 - FMath::Exp(-2.2 * Dt)); Envolve += (EnvolveAlvo - Envolve) * (1.f - FMath::Exp(-2.2f * Dt)); // cresce como quem enche os pulmões, sem esticão

	const int32 N = FMath::Clamp(FMath::CeilToInt32(Dt / Fatia - 0.01f), 1, 12);
	for (int32 i = 1; i <= N; i++) Passo(Dt / N, i / float(N));
	Desenhar();
}

/** um passo do pano. Parte: quanto do caminho entre o corpo de antes e o de agora já passou */
void UDKCapa::Passo(float H, float Parte)
{
	const FMolde& M = Molde(Molda); const int32 Col = M.Col, Lin = M.Lin, K = M.Presas; const double Dl = Comprido() / (Lin - K); Tempo += H; FaseCampo += H * (0.55f + 0.6f * Campo);
	Mistura(Meio.Bolas, Antes.Bolas, Agora.Bolas, Parte); Mistura(Meio.Costas, Antes.Costas, Agora.Costas, Parte); Mistura(Meio.Gola, Antes.Gola, Agora.Gola, Parte); Mistura(Meio.Ombros, Antes.Ombros, Agora.Ombros, Parte); Mistura(Meio.Sai, Antes.Sai, Agora.Sai, Parte); Mistura(Meio.Pele, Antes.Pele, Agora.Pele, Parte); Mistura(Meio.Fora, Antes.Fora, Agora.Fora, Parte);
	Meio.Bacia = FMath::Lerp(Antes.Bacia, Agora.Bacia, Parte); Meio.Peito = FMath::Lerp(Antes.Peito, Agora.Peito, Parte); Meio.CostasBacia = FMath::Lerp(Antes.CostasBacia, Agora.CostasBacia, Parte).GetSafeNormal(); Meio.CostasPeito = FMath::Lerp(Antes.CostasPeito, Agora.CostasPeito, Parte).GetSafeNormal();
	for (int32 i = 0; i < Meio.Gola.Num(); i++) P[i] = Meio.Gola[i];

	static TArray<FVector> Era; Era = P;
	FVector Ar = (VelCorpo * -0.7).GetClampedToMaxSize(3500.0); const FVector Baixo = (Meio.Bacia - Meio.Peito).GetSafeNormal(); if (const double Sobe = FVector::DotProduct(Ar, Baixo); Sobe < 0.0) Ar -= Baixo * (Sobe * 0.85); // de marcha a ré ela abre atrás, sem virar capuz
	const double Sopro = Ar.Size(), Aperta = Peso * FMath::Max(0.0, Meio.CostasBacia.Z) * FMath::Min(1.0, Sopro / 2500.0), Atrito = FMath::Exp(-H * (2.4 + 2.2 * Campo)); // o ar empurra a capa para trás no voo e some na freada
	// vento global da arena (m/s -> cm/s²), mantendo a direção N/S/L/O com ondulação natural e estabilidade em tempestades
	const FVector VentoAr(DKVento::Vetor());
	const double ForcaVento = FMath::Clamp(double(DKVento::Forca()), 0.3, 2.0);
	FVector VentoBase = (VentoAr * 145.0).GetClampedToMaxSize(1600.0);
	if (const double SobeV = FVector::DotProduct(VentoBase, Baixo); SobeV < 0.0) VentoBase -= Baixo * (SobeV * 0.75); // rajada para cima não vira capuz
	const FVector DirVento = VentoBase.GetSafeNormal();
	const FVector LadoVento = FVector::CrossProduct(DirVento, FVector::UpVector).GetSafeNormal();
	const bool bKi = EnergiaKi > 0.001f;
	const FVector LadoCorpo = bKi ? FVector::CrossProduct(Baixo, Meio.CostasBacia).GetSafeNormal() : FVector::ZeroVector;
	// a capa grande: o vento dela enche o pano para um lado, em rajadas, e ondas largas descem da gola até a barra; as beiradas vêm para a frente e envolvem o corpo
	const double G = Grandeza, Rajada = 0.82 + 0.18 * FMath::Sin(Tempo * 1.7) + 0.10 * FMath::Sin(Tempo * 4.3 + 1.2), Leveza = 1.0 - 0.3 * G; const FVector Enche = Sopra * (Peso * Rajada), Frente = -Meio.CostasBacia, Atravessa = Sopra.IsNearlyZero(0.01) ? Meio.CostasBacia : (Meio.CostasBacia - Sopra.GetSafeNormal() * FVector::DotProduct(Meio.CostasBacia, Sopra.GetSafeNormal())).GetSafeNormal();
	const double Quieto = 1.0 - FMath::Min(1.0, Sopro / 900.0); // no voo rápido quem manda é o ar da corrida
	// envolvendo: cada ponto é puxado, com jeito, para um sino em volta do corpo, das costas até o lado das pernas
	const FVector AtrasPlano = Meio.CostasBacia.GetSafeNormal2D(), LadoPlano = FVector::CrossProduct(Meio.CostasPeito, Baixo).GetSafeNormal2D(); const int32 Macias = M.Ombros.Num() / Col; // LadoPlano: para onde vão as colunas
	double Topo = 0.0; for (int32 k = 1; k < Col; k++) Topo += FVector::Dist(Agora.Gola[(K - 1) * Col + k], Agora.Gola[(K - 1) * Col + k - 1]);
	// concentrando: onde cada ponto do pano ficaria boiando, sem peso. Dos ombros para baixo ele se ergue atrás do corpo, cada vez mais deitado, e ondas lentas descem até a barra. A conta parte da inclinação das costas: agachado, com a mão no chão, elas já estão quase deitadas, e o pano tem de se erguer acima delas. O pano é puxado de leve para lá (abaixo), e por isso ainda balança e não atravessa o corpo
	static TArray<FVector> Boia; const int32 Raiz = FMath::Min(K + Macias, Lin - 1) - 1; const bool bBoia = Campo > 0.001f;
	if (bBoia)
	{
		Boia.SetNumUninitialized(P.Num()); const FVector Eixo = P[Raiz * Col + Col / 2]; const double Cheio = 0.30 + 0.70 * Campo, LargoRaiz = Largo((Raiz - K + 1) / double(Lin - K), Topo);
		const double Costas = FMath::Clamp(FMath::Atan2(FVector::DotProduct(Baixo, AtrasPlano), -Baixo.Z) * 180.0 / UE_DOUBLE_PI, 0.0, 80.0), Deitado = FMath::Min(1.0, Costas / 60.0), SobeDe = FMath::Lerp(28.0, 16.0, Deitado), SobeAte = FMath::Lerp(84.0, 46.0, Deitado); // em graus: 0, o pano cai reto; 90, corre deitado atrás dele
		for (int32 k = 0; k < Col; k++)
		{
			const double Beirada = k * 2.0 / (Col - 1) - 1.0; FVector X = P[Raiz * Col + k]; const double Fundo = FVector::DotProduct(X - Eixo, AtrasPlano); // Fundo: nas beiradas a gola vem para a frente; embaixo o pano se endireita
			for (int32 l = Raiz + 1; l < Lin; l++)
			{
				const double f = (l - Raiz) / double(Lin - 1 - Raiz), Sobe = FMath::DegreesToRadians(Costas + Cheio * FMath::Lerp(SobeDe, SobeAte, f) + (0.35 + 0.65 * f) * (12.0 * FMath::Sin(FaseCampo * 1.9 - f * 4.2) + 6.0 * FMath::Sin(FaseCampo * 3.1 - f * 6.5 + Beirada * 1.8))), Vira = FMath::DegreesToRadians(13.0 * f * FMath::Sin(FaseCampo * 1.15 - f * 2.0));
				X += ((AtrasPlano * FMath::Cos(Vira) + LadoPlano * FMath::Sin(Vira)) * FMath::Sin(Sobe) - FVector::UpVector * FMath::Cos(Sobe)) * Dl;
				Boia[l * Col + k] = X + LadoPlano * (Beirada * 0.46 * (Largo((l - K + 1) / double(Lin - K), Topo) - LargoRaiz)) - AtrasPlano * (Fundo * 0.8 * f);
			}
		}
	}
	for (int32 l = K; l < Lin; l++)
	{
		const double F = (l - K + 1) / double(Lin - K);
		const double EscalaVento = 0.30 + 0.70 * F; // gola firme, barra solta acompanhando o vento
		for (int32 k = 0; k < Col; k++)
		{
			const int32 i = l * Col + k;
			const double Onda = FMath::Sin(Tempo * 4.2 + k * 0.55 - l * 0.32) * 0.35 + FMath::Sin(Tempo * 7.8 - k * 0.35 - l * 0.58) * 0.15;
			const double Flutua = FMath::Sin(Tempo * 5.6 + k * 0.72 - l * 0.41) * (65.0 + 115.0 * ForcaVento) * F;
			FVector ForcaAr = (VentoBase * (EscalaVento * (1.0 + Onda)) + LadoVento * Flutua).GetClampedToMaxSize(2200.0) * ((1.0 - 0.6 * Envolve) * (1.0 - 0.7 * Campo)); // dentro do campo o vento de fora quase não chega
			const double Beirada = k * 2.0 / (Col - 1) - 1.0; // -1 e 1 nas beiradas, 0 no meio das costas
			if (l - K < Macias) ForcaAr += (Meio.Ombros[(l - K) * Col + k] - P[i]).GetClampedToMaxSize(12.0 * Escala) * (650.0 * (1.0 - (l - K) / (Macias + 1.0)) * (0.65 + 0.35 * Beirada * Beirada)); // descansa por cima dos ombros, sem estar preso
			if (bKi)
			{
				// carga de ki / especial: corrente ascendente de baixo para cima (+l) jogando a capa para trás com chicoteio rápido e brusco
				const double S1 = FMath::Sin(Tempo * 23.0 + l * 0.62 - k * 0.85), S2 = FMath::Sin(Tempo * 37.0 + l * 0.95 + k * 1.15);
				const double ChicoteTras = (S1 * 0.65 + S2 * 0.35 + S1 * S1 * S1 * 0.45) * (EnergiaKi * (220.0 + 680.0 * F));
				const double ChicoteLado = (FMath::Sin(Tempo * 27.0 + l * 0.78 + k * 0.92) * 0.6 + FMath::Cos(Tempo * 43.0 + l * 1.10 - k * 0.70) * 0.4) * (EnergiaKi * (180.0 + 520.0 * F));
				const FVector KiForca = (Meio.CostasBacia * (EnergiaKi * (320.0 + 980.0 * F) + ChicoteTras) - Baixo * (EnergiaKi * (180.0 + 480.0 * F)) + LadoCorpo * ChicoteLado).GetClampedToMaxSize(2800.0);
				ForcaAr = (ForcaAr + KiForca).GetClampedToMaxSize(3200.0);
			}
			if (bBoia && l > Raiz)
			{
				// o campo de quem concentra: o peso some, uma mola macia leva o pano para onde ele boia, e um tremular miúdo corre por cima
				const double Fase = FaseCampo * 4.6 + F * 6.0, Ligeira = FaseCampo * 8.3 + F * 11.0; const FVector Trama = P[l * Col + FMath::Min(k + 1, Col - 1)] - P[l * Col + FMath::Max(k - 1, 0)], Face = FVector::CrossProduct(Trama, P[i] - P[i - Col]).GetSafeNormal(KINDA_SMALL_NUMBER, Meio.CostasBacia);
				ForcaAr += (FVector(0, 0, Peso * Leveza) + ((Boia[i] - P[i]) * 90.0).GetClampedToMaxSize(6000.0) + Face * (F * (FMath::Sin(Fase + k * 0.35) * 520.0 + FMath::Sin(Ligeira - k * 0.6) * 380.0))) * Campo;
			}
			if (G > 0.01)
			{
				const double Beira = Beirada * Beirada, Onda1 = FMath::Sin(Tempo * 5.2 - F * 7.5 + k * 0.16), Onda2 = FMath::Sin(Tempo * 9.4 - F * 13.0 - k * 0.31);
				ForcaAr += (Enche * (0.35 + 0.65 * F) + Atravessa * ((Onda1 * 620.0 + Onda2 * 260.0) * F * G) + Frente * (Beira * G * (1.0 - Envolve) * 520.0 * FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, F * 1.15)))) * (0.25 + 0.75 * Quieto);
			}
			if (Envolve > 0.01)
			{
				const double Volta = Beirada * (1.15 + 0.75 * F) * (0.96 + 0.05 * FMath::Sin(Tempo * 0.9)), Raio = (27.0 + 48.0 * FMath::Pow(F, 0.85)) * Escala * (1.0 + 0.05 * FMath::Sin(Tempo * 1.6 + Beirada * 3.0 - F * 4.0)); const FVector De = P[i] - Meio.Bacia;
				ForcaAr += ((AtrasPlano * (FMath::Cos(Volta) * Raio - FVector::DotProduct(De, AtrasPlano)) + LadoPlano * (FMath::Sin(Volta) * Raio - FVector::DotProduct(De, LadoPlano))) * 95.0).GetClampedToMaxSize(2600.0) * (Envolve * FMath::Sqrt(F) * Quieto);
			}
			const double Ergue = F * (Aperta * 0.85 + Sopro * 0.22 * FMath::Sin(Tempo * 15.0 - l * 0.55 + k * 0.4)); // voando deitado, o pano flutua sobre as costas; em qualquer voo, ondula
			V[i] = V[i] * Atrito + (FVector(0, 0, -Peso * Leveza) + Ar + ForcaAr + Meio.CostasBacia * Ergue) * H; P[i] += V[i] * H;
		}
	}
	for (int32 v = 0; v < 3; v++) for (int32 l = K; l < Lin; l++)
	{
		const double W = Largo((l - K + 1) / double(Lin - K), Topo) / (Col - 1), Dg = FMath::Sqrt(W * W + Dl * Dl); const bool bFixo = l == K;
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
	if (!Molda) for (int32 q = 0; q < Macias; q++) for (int32 k = 0; k < Col; k++) // em cima dos ombros o vento não levanta o pano do Dedos: ele escorrega um pouco, mas não se afasta da pele. Quando a capa cresce, afrouxa
	{
		FVector& X = P[(K + q) * Col + k]; const FVector &C = Meio.Ombros[q * Col + k], &Sai = Meio.Sai[q * Col + k], D = X - C; const double Frouxo = Escala * (1.0 + 2.5 * Grandeza), Alto = FVector::DotProduct(D, Sai);
		X = C + (D - Sai * Alto).GetClampedToMaxSize((1.5 + 2.0 * q) * Frouxo) + Sai * FMath::Min(Alto, (0.5 + 0.5 * q) * Frouxo);
	}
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
	const FMolde& M = Molde(Molda); const int32 Col = M.Col, K = M.Presas; const double Dl = Comprido() / (M.Lin - K), Fora = Folga * Escala;
	const FVector Coluna = Meio.Peito - Meio.Bacia; const double Coluna2 = FMath::Max(Coluna.SizeSquared(), 1.0); const FVector Baixo = -Coluna.GetSafeNormal(), Ombros = FVector::CrossProduct(Baixo, Meio.CostasPeito).GetSafeNormal();
	struct FElo { FVector A, D, Costas, Meio; double RA, RD, Longe2, D2; }; TArray<FElo, TInlineAllocator<64>> Elos;
	for (int32 e = M.Elos.Num() - 1; e >= 0; e--) // o tronco por último: se o braço aperta o pano contra as costas, quem manda são as costas
	{
		const int32 a = M.Elos[e].X, b = M.Elos[e].Y; FElo& E = Elos.AddDefaulted_GetRef(); E.A = Meio.Bolas[a]; E.D = Meio.Bolas[b] - E.A; E.Costas = (Meio.Costas[a] + Meio.Costas[b]).GetSafeNormal();
		E.RA = M.Bolas[a].R * Escala + Fora; E.RD = (M.Bolas[b].R - M.Bolas[a].R) * Escala; E.Meio = E.A + E.D * 0.5; E.D2 = FMath::Max(E.D.SizeSquared(), 0.001); E.Longe2 = FMath::Square(E.D.Size() * 0.5 + FMath::Max(E.RA, E.RA + E.RD));
	}
	// a gola vem até a frente dos ombros: quanto cada coluna dela passa para a frente do meio do corpo, o pano logo abaixo também pode passar
	const int32 Macias = M.Ombros.Num() / Col; TArray<double, TInlineAllocator<40>> Avanca; Avanca.SetNumUninitialized(Col);
	for (int32 k = 0; k < Col; k++)
	{
		const FVector D = P[(K - 1) * Col + k] - Meio.Bacia; const double T = FMath::Clamp(FVector::DotProduct(D, Coluna) / Coluna2, 0.0, 1.3);
		Avanca[k] = FMath::Max(0.0, 2.0 * Escala - FVector::DotProduct(D - Coluna * T, FMath::Lerp(Meio.CostasBacia, Meio.CostasPeito, FMath::Min(T, 1.0)).GetSafeNormal())) + 2.0 * Escala;
	}
	for (int32 i = K * Col; i < P.Num(); i++)
	{
		FVector& X = P[i]; Bate[i] = FVector::ZeroVector; const double Desce = (i / Col - K + 1) * Dl, Rente = M.Relevo.IsEmpty() ? 0.0 : FMath::Max(0.0, 1.0 - (i / Col - K) / 3.0) * 0.8 * Escala; // ao sair da costura o pano ainda vem rente ao traje, e se afasta aos poucos
		// fica atrás do corpo; das pernas para baixo pode avançar um pouco, para cair dos lados; a capa grande, também por fora dos braços
		{
			const double T = FMath::Clamp(FVector::DotProduct(X - Meio.Bacia, Coluna) / Coluna2, 0.0, 1.0); const FVector C = FMath::Lerp(Meio.CostasBacia, Meio.CostasPeito, T).GetSafeNormal();
			const double Falta = 2.0 * Escala - FMath::Max(0.0, Desce - M.AteBacia * Escala) * 0.6 - FMath::Max(0.0, FMath::Abs(FVector::DotProduct(X - Meio.Bacia, Ombros)) - 26.0 * Escala) * Grandeza * 1.1 - Avanca[i % Col] * (1.0 - FMath::SmoothStep(8.0, 34.0, Desce / Escala)) - FVector::DotProduct(X - Meio.Bacia - Coluna * T, C); if (Falta > 0.0) { X += C * Falta; Bate[i] = C; }
		}
		// abre no máximo até ficar de pé nas costas: se passasse dos ombros, enroscava na cabeça
		if (const double Falta = FMath::Max(0.0, Desce - 26.0 * Escala) * 0.2 - FVector::DotProduct(X - P[(K - 1) * Col + i % Col], Baixo); Falta > 0.0) { X += Baixo * Falta; Bate[i] = Baixo; }
		for (const FElo& E : Elos)
		{
			if (FVector::DistSquared(X, E.Meio) >= E.Longe2) continue;
			const double T = FMath::Clamp(FVector::DotProduct(X - E.A, E.D) / E.D2, 0.0, 1.0), R = E.RA + E.RD * T - Rente; const FVector B = E.A + E.D * T; FVector D = X - B;
			if (D.SizeSquared() >= R * R) continue;
			const double Frente = FVector::DotProduct(D, E.Costas); if (Frente < 0.0 && i / Col >= K + Macias) D -= E.Costas * (2.0 * Frente); // sai sempre pelas costas, nunca pela barriga; só o que cobre os ombros fica do lado em que está
			const FVector N = D.GetSafeNormal(KINDA_SMALL_NUMBER, E.Costas.IsZero() ? Meio.CostasPeito : E.Costas); X = B + N * R; Bate[i] = N;
		}
		if (i < (K + 10) * Col) if (const FVector N = Encosta(X, Meio.Pele, Meio.Fora, Fora - Rente, Escala); !N.IsZero()) Bate[i] = N;
		if (X.Z < Chao) { X.Z = Chao; Bate[i] = FVector::UpVector; }
	}
}

/** a conta usa poucos pontos; o desenho põe mais um entre cada dois, em curva, para a dobra não sair em quina nem a sombra em triângulos */
void UDKCapa::Desenhar()
{
	const FMolde& M = Molde(Molda); if (M.Relevo.Num() > 0) { DesenharCosturada(); return; }
	const int32 Col = M.Col, Lin = M.Lin, C2 = Col * 2 - 1, L2 = Lin * 2 - 1, N = C2 * L2;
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
	if (M.Fios.Num() > 0) { DesenharModelada(Lugar, Normais, C2, L2); return; }
	SetWorldLocation(Tronco); // a peça anda com o corpo: parada na origem, a imagem borraria só a capa no voo rápido
	if (GetNumSections() > 0) { UpdateMeshSection_LinearColor(0, Lugar, Normais, Uv, TArray<FLinearColor>(), Tan); return; }
	TArray<int32> Tri; for (int32 l = 0; l < L2 - 1; l++) for (int32 k = 0; k < C2 - 1; k++) { const int32 i = l * C2 + k; Tri.Append({ i, i + C2, i + 1, i + 1, i + C2, i + C2 + 1 }); }
	CreateMeshSection_LinearColor(0, Lugar, Tri, Normais, Uv, TArray<FLinearColor>(), Tan, false);
}

/** a capa costurada no traje. O manto sai em pontos miúdos, com o relevo que o faz seguir as dobras do traje (a mesma conta de Ferramentas/animar/capa.mjs), e dali o pano segue solto. Em volta, um cordão de costura no decote e a bainha enrolada nas duas beiras: sem eles o pano parecia papel */
void UDKCapa::DesenharCosturada()
{
	constexpr int32 Gomos = 6; constexpr double Cordao = 0.38, Beirada = 0.24; // pontos na volta do cordão; raios, em cm
	const FMolde& M = Molde(Molda); const int32 Col = M.Col, Lin = M.Lin, K = M.Presas, C2 = (Col - 1) * M.SubC + 1, LM = (K - 1) * M.SubL + 1, L2 = LM + (Lin - K) * 2, N = C2 * L2;
	const double VaoManto = M.Manto / (K - 1), VaoSolto = M.Comprimento / (Lin - K), Total = M.Manto + M.Comprimento; auto Vao = [&](int32 l) { return l < K - 1 ? VaoManto : VaoSolto; };
	// de B a C, passando liso por A e D; os vãos entre eles podem ser diferentes
	auto Entre = [](const FVector* A, const FVector& B, const FVector& C, const FVector* D, double t, double h0, double h, double h1)
	{
		const FVector Reto = (C - B) / h, TB = A ? ((B - *A) * (h / h0) + Reto * h0) / (h0 + h) : Reto, TC = D ? ((*D - C) * (h / h1) + Reto * h1) / (h1 + h) : Reto; const double t2 = t * t, t3 = t2 * t;
		return B * (2 * t3 - 3 * t2 + 1) + C * (3 * t2 - 2 * t3) + (TB * (t3 - 2 * t2 + t) + TC * (t3 - t2)) * h;
	};
	TArray<FVector> Grade, V3, N3; TArray<FVector2D> Uv; TArray<FProcMeshTangent> Tan; Grade.SetNumUninitialized(N);
	const int32 Volta = L2 * 2 + C2 - 2, Todos = N + Volta * (Gomos + 1); V3.SetNumUninitialized(Todos); N3.SetNumUninitialized(Todos); Uv.SetNumUninitialized(Todos); Tan.SetNum(Todos);
	TArray<FVector, TInlineAllocator<64>> Fila; Fila.SetNumUninitialized(Col);
	for (int32 y = 0; y < L2; y++)
	{
		const int32 l = FMath::Min(Lin - 2, y < LM ? y / M.SubL : K - 1 + (y - LM + 1) / 2); const double t = y < LM ? y / double(M.SubL) - l : (y - LM + 1) * 0.5 + K - 1 - l, v = (y < LM ? y * VaoManto / M.SubL : M.Manto + (y - LM + 1) * 0.5 * VaoSolto) / Total;
		for (int32 k = 0; k < Col; k++) { const int32 i = l * Col + k; Fila[k] = Entre(l ? &P[i - Col] : nullptr, P[i], P[i + Col], l + 2 < Lin ? &P[i + Col * 2] : nullptr, t, Vao(l - 1), Vao(l), Vao(l + 1)) - Tronco; }
		for (int32 x = 0; x < C2; x++) { const int32 k = FMath::Min(Col - 2, x / M.SubC); Grade[y * C2 + x] = Entre(k ? &Fila[k - 1] : nullptr, Fila[k], Fila[k + 1], k + 2 < Col ? &Fila[k + 2] : nullptr, x / double(M.SubC) - k, 1, 1, 1); Uv[y * C2 + x] = FVector2D(x / double(C2 - 1), v); }
	}
	// para que lado ficam as colunas e as linhas em cada ponto; U x W olha para o corpo
	auto Rumos = [&](const TArray<FVector>& X, int32 i, FVector& U, FVector& W) { const int32 y = i / C2, x = i % C2; U = X[x < C2 - 1 ? i + 1 : i] - X[x ? i - 1 : i]; W = X[y < L2 - 1 ? i + C2 : i] - X[y ? i - C2 : i]; };
	FVector U, W; constexpr int32 Some = 8; // em quantas linhas do pano solto a dobra do manto se desfaz
	for (int32 i = 0; i < N; i++)
	{
		const int32 y = i / C2; V3[i] = Grade[i]; if (y >= LM + Some) continue;
		const double Sai = y < LM ? M.Relevo[i] : M.Relevo[(LM - 1) * C2 + i % C2] * (1.0 - FMath::SmoothStep(0.0, 1.0, (y - LM + 1) / double(Some + 1))); Rumos(Grade, i, U, W); V3[i] += FVector::CrossProduct(W, U).GetSafeNormal() * (Sai * Escala);
	}
	for (int32 i = 0; i < N; i++) { Rumos(V3, i, U, W); N3[i] = FVector::CrossProduct(U, W).GetSafeNormal(); Tan[i].TangentX = U.GetSafeNormal(); }
	// o cordão: sobe pela beira direita, dá a volta no decote e desce pela esquerda
	auto Caminho = [&](int32 q) { return q < L2 ? (L2 - 1 - q) * C2 : q < L2 + C2 - 1 ? q - L2 + 1 : (q - L2 - C2 + 3) * C2 - 1; };
	FVector LadoEra = FVector::ZeroVector;
	for (int32 q = 0; q < Volta; q++)
	{
		const int32 i = Caminho(q); const bool bDecote = q >= L2 - 1 && q <= L2 + C2 - 2; const double R = bDecote ? Cordao : Beirada;
		const FVector Vai = (V3[Caminho(FMath::Min(q + 1, Volta - 1))] - V3[Caminho(FMath::Max(q - 1, 0))]).GetSafeNormal(), Lado = FVector::CrossProduct(Vai, -N3[i]).GetSafeNormal(KINDA_SMALL_NUMBER, LadoEra), Cima = FVector::CrossProduct(Lado, Vai); LadoEra = Lado;
		for (int32 g = 0; g <= Gomos; g++)
		{
			const double A = g * UE_DOUBLE_TWO_PI / Gomos, Anda = A * R; const int32 j = N + q * (Gomos + 1) + g; const FVector D = Cima * FMath::Cos(A) + Lado * FMath::Sin(A);
			V3[j] = V3[i] + D * (R * Escala); N3[j] = D; Uv[j] = Uv[i] + (bDecote ? FVector2D(0.0, Anda / Total) : FVector2D(Anda / M.Barra, 0.0)); Tan[j].TangentX = bDecote ? Vai : Lado * FMath::Cos(A) - Cima * FMath::Sin(A);
		}
	}
	SetWorldLocation(Tronco); // a peça anda com o corpo: parada na origem, a imagem borraria só a capa no voo rápido
	if (GetNumSections() > 0) { UpdateMeshSection_LinearColor(0, V3, N3, Uv, TArray<FLinearColor>(), Tan); return; }
	TArray<int32> Tri; Tri.Reserve(((L2 - 1) * (C2 - 1) + (Volta - 1) * Gomos) * 6);
	for (int32 y = 0; y < L2 - 1; y++) for (int32 x = 0; x < C2 - 1; x++) { const int32 i = y * C2 + x; Tri.Append({ i, i + C2, i + 1, i + 1, i + C2, i + C2 + 1 }); }
	for (int32 q = 0; q < Volta - 1; q++) for (int32 g = 0; g < Gomos; g++) { const int32 a = N + q * (Gomos + 1) + g, b = a + Gomos + 1; Tri.Append({ a, b, a + 1, a + 1, b, b + 1 }); }
	CreateMeshSection_LinearColor(0, V3, Tri, N3, Uv, TArray<FLinearColor>(), Tan, false);
}

/** a capa modelada presa na grade: cada ponto fica no lugar dele do pano e sai para fora o que saía no modelo. Lugar e Normais: a grade já com os pontos do meio */
void UDKCapa::DesenharModelada(const TArray<FVector>& Lugar, const TArray<FVector>& Normais, int32 C2, int32 L2)
{
	const FMolde& M = Molde(Molda); const int32 NG = C2 * L2, N = M.Fios.Num(); const double Sai = Escala * (1.0 + 0.7 * Grandeza); // a capa maior tem dobras mais fundas
	// em cada ponto da grade: para onde vão as colunas e as linhas, e quanto o pano está esticado em relação ao repouso
	struct FNo { FVector U, W, N; double EU, EW; }; TArray<FNo> No; No.SetNumUninitialized(NG);
	for (int32 i = 0; i < NG; i++)
	{
		const int32 l = i / C2, k = i % C2, k0 = FMath::Max(0, k - 1), k1 = FMath::Min(C2 - 1, k + 1), l0 = FMath::Max(0, l - 1), l1 = FMath::Min(L2 - 1, l + 1); FNo& Q = No[i]; Q.N = Normais[i];
		Q.U = Lugar[l * C2 + k1] - Lugar[l * C2 + k0]; Q.W = Lugar[l1 * C2 + k] - Lugar[l0 * C2 + k]; const double SU = Q.U.Size(), SW = Q.W.Size(); Q.U /= FMath::Max(SU, 0.001); Q.W /= FMath::Max(SW, 0.001);
		Q.EU = FMath::Clamp(SU / FMath::Max(0.001, M.VaoU[i] * Escala), 0.6, 1.8); Q.EW = FMath::Clamp(SW / FMath::Max(0.001, M.VaoW[i] * Escala), 0.6, 1.8);
	}
	TArray<FVector> V3, N3; TArray<FVector2D> Uv; TArray<FProcMeshTangent> Tan; V3.SetNumUninitialized(N); N3.SetNumUninitialized(N); Uv.SetNumUninitialized(N); Tan.SetNum(N);
	for (int32 i = 0; i < N; i++)
	{
		const FMolde::FFio& F = M.Fios[i]; const double X = FMath::Clamp(F.C * 2.0, 0.0, C2 - 1.0), Y = FMath::Clamp(F.L * 2.0, 0.0, L2 - 1.0); const int32 k = FMath::Min(int32(X), C2 - 2), l = FMath::Min(int32(Y), L2 - 2), a = l * C2 + k; const double x = X - k, y = Y - l;
		const double P4[4] = { (1 - x) * (1 - y), x * (1 - y), (1 - x) * y, x * y }; const int32 I4[4] = { a, a + 1, a + C2, a + C2 + 1 };
		FVector O = FVector::ZeroVector, U = FVector::ZeroVector, W = FVector::ZeroVector, D = FVector::ZeroVector; double EU = 0.0, EW = 0.0; for (int32 j = 0; j < 4; j++) { const FNo& Q = No[I4[j]]; O += Lugar[I4[j]] * P4[j]; U += Q.U * P4[j]; W += Q.W * P4[j]; D += Q.N * P4[j]; EU += Q.EU * P4[j]; EW += Q.EW * P4[j]; }
		V3[i] = O + D * (F.Sai * Sai); N3[i] = (U * (F.N.X / EU) + D * F.N.Y - W * (F.N.Z / EW)).GetSafeNormal(KINDA_SMALL_NUMBER, D); Tan[i].TangentX = (U * (F.T.X * EU) + D * F.T.Y - W * (F.T.Z * EW)).GetSafeNormal(KINDA_SMALL_NUMBER, U); Tan[i].bFlipTangentY = F.Sinal < 0.f; Uv[i] = FVector2D(F.Uv);
	}
	SetWorldLocation(Tronco);
	if (GetNumSections() > 0) UpdateMeshSection_LinearColor(0, V3, N3, Uv, TArray<FLinearColor>(), Tan); else CreateMeshSection_LinearColor(0, V3, M.Tri, N3, Uv, TArray<FLinearColor>(), Tan, false);
}
