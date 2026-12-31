#include "DKRuina.h"
#include "DKArena.h"
#include "DKPonte.h"
#include "Async/Async.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "DKQualidade.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"

// Por que não Chaos: a fratura pede autoria no editor, a queda sai diferente a cada vez e as regras não usam colisão. Aqui cada placa tem hora certa, a mesma da câmera e do som, e não custa processador

namespace
{
	constexpr double RDisco = 15.5, Comp = 72, Larg = 25, Antes = 12; // metros: a roda de placas e a faixa, que começa Antes metros atrás da ponta da vala
	float Sv(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3 - 2 * T); }

	/** a mesma conta de ruina.hlsl, sem as asperezas da parede: serve às pedras e fagulhas, que são muitas */
	float Fundura(const dk::Ruina& Q, float X, float Y)
	{
		const FVector2f A(Q.a.x, Q.a.z), B(Q.b.x, Q.b.z), T(Q.torto().x, Q.torto().z), P(X, Y), D = B - A; const float Raso = Q.raso, U = FMath::Clamp(FVector2f::DotProduct(P - A, D) / FMath::Max(D.SizeSquared(), 1e-4f), 0.f, 1.f); const FVector2f V = P - A - D * U;
		const float Longe = V.Size(); if (Longe >= Q.boca() * dk::Ruina::MAIOR) return 0.f; const FVector2f Base = A + D * U, Fora = Longe > 1e-3f ? V / Longe : FVector2f(1, 0); const float R = Q.raioEm(Base.X, Base.Y, Fora.X, Fora.Y, U); if (Longe >= R) return 0.f; const float Jeito = Q.ladeira(Base.X, Base.Y, Fora.X, Fora.Y);
		const float F = FMath::Max(0.5f, static_cast<float>(Q.fundura()) * FMath::Lerp(Raso, 1.f, Sv(0.f, 0.45f, U))), R0 = FMath::Min(static_cast<float>(Q.piso), R * 0.8f);
		for (int32 i = 1; i <= 12; i++) // desce em linha reta até bater na parede, que vai fechando e entortando
		{
			const float K = i / 12.f, Raio = FMath::Lerp(R0, R, FMath::Pow(1 - K, Jeito)); if ((V - T * K).SizeSquared() > Raio * Raio) return -FMath::Lerp(0.5f, F, K - 0.5f / 12);
		}
		return -F;
	}

	struct FMalha
	{
		TArray<FVector> P, N; TArray<FVector2D> U0, U1, U2, U3; TArray<int32> T;
		int32 Ponto(const FVector& Onde, const FVector& Face, const FVector2D& A, const FVector2D& B, const FVector2D& C = FVector2D::ZeroVector, const FVector2D& D = FVector2D::ZeroVector) { P.Add(Onde * 100); N.Add(Face); U0.Add(A); U1.Add(B); U2.Add(C); U3.Add(D); return P.Num() - 1; }
		void Vai(UProceduralMeshComponent* C, int32 Parte) const { C->CreateMeshSection_LinearColor(Parte, P, T, N, U0, U1, U2, U3, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false); }
	};

	/** a parede do buraco sem forma: cada ponto só diz quem é, e M_Poco o leva ao lugar. As posições daqui servem para o Unreal saber até onde ela pode ir */
	void FazerPoco(UProceduralMeshComponent* C)
	{
		struct FColuna { double U, Ang; }; TArray<FColuna> Voltas; constexpr int32 Ponta = 80, Reta = 110;
		for (int32 i = 0; i <= Ponta; i++) Voltas.Add({ 0, UE_HALF_PI + UE_PI * i / Ponta });
		for (int32 i = 1; i <= Reta; i++) Voltas.Add({ i / double(Reta), UE_PI * 1.5 });
		for (int32 i = 1; i <= Ponta; i++) Voltas.Add({ 1, UE_PI * 1.5 + UE_PI * i / Ponta });
		for (int32 i = 1; i <= Reta; i++) Voltas.Add({ 1 - i / double(Reta), UE_PI * 2.5 });
		TArray<double> Aneis; for (int32 i = 0; i < 8; i++) Aneis.Add(0.2 * i / 8); for (int32 i = 0; i < 40; i++) Aneis.Add(0.2 + 0.6 * i / 40); for (int32 i = 0; i <= 10; i++) Aneis.Add(0.8 + 0.2 * i / 10);
		FMalha M; const int32 NV = Voltas.Num();
		for (const double S : Aneis) for (const FColuna& V : Voltas)
		{
			const double Co = FMath::Cos(V.Ang), Si = FMath::Sin(V.Ang), R = 4 + 20 * S; M.Ponto(FVector((V.U - 0.5) * 60 + Co * R, Si * R, S < 0.5 ? -24 : 0), FVector::UpVector, FVector2D(S, V.U), FVector2D(Co, Si));
		}
		for (int32 i = 0; i + 1 < Aneis.Num(); i++) for (int32 k = 0; k + 1 < NV; k++) { const int32 A = i * NV + k, B = A + NV; M.T.Append({ A, A + 1, B, A + 1, B + 1, B }); }
		M.Vai(C, 0);
	}

	/** chão cortado em pedaços de Voronoi; cada um leva no desenho a distância até o próprio meio e dois sorteios, e M_Placa o move inteiro. Meia: metade do tamanho; bRoda: só o que cabe no círculo. Roda fora do jogo, em outro núcleo: não mexe em nada do Unreal */
	void FazerPlacas(FMalha& Topo, FMalha& Lado, FVector2D Meia, double Celula, bool bRoda, int32 Semente)
	{
		FRandomStream Sorte(Semente); const FVector2D Sal(Sorte.FRandRange(-90.f, 90.f), Sorte.FRandRange(-90.f, 90.f)); const int32 NX = FMath::CeilToInt32(Meia.X * 2 / Celula), NY = FMath::CeilToInt32(Meia.Y * 2 / Celula); TArray<FVector2D> Meios;
		for (int32 y = -2; y < NY + 2; y++) for (int32 x = -2; x < NX + 2; x++) Meios.Add(FVector2D((x + 0.5 + Sorte.FRandRange(-0.42f, 0.42f)) * Celula - Meia.X, (y + 0.5 + Sorte.FRandRange(-0.42f, 0.42f)) * Celula - Meia.Y));
		const int32 Fila = NX + 4;
		for (int32 y = 0; y < NY; y++) for (int32 x = 0; x < NX; x++)
		{
			const int32 Eu = (y + 2) * Fila + x + 2; const FVector2D O = Meios[Eu]; if (bRoda && O.Size() > Meia.X) continue;
			TArray<FVector2D> F = { O + FVector2D(-1, -1) * Celula * 2, O + FVector2D(1, -1) * Celula * 2, O + FVector2D(1, 1) * Celula * 2, O + FVector2D(-1, 1) * Celula * 2 };
			for (int32 b = -2; b <= 2; b++) for (int32 a = -2; a <= 2; a++) if (a || b) // corta no meio do caminho até cada vizinho
			{
				const FVector2D Q = Meios[Eu + b * Fila + a], D = Q - O; const double Lim = FVector2D::DotProduct((Q + O) * 0.5, D); TArray<FVector2D> G;
				for (int32 i = 0; i < F.Num(); i++)
				{
					const FVector2D &P = F[i], &R = F[(i + 1) % F.Num()]; const double S = FVector2D::DotProduct(P, D) - Lim, T = FVector2D::DotProduct(R, D) - Lim;
					if (S <= 0) G.Add(P); if ((S < 0 && T > 0) || (S > 0 && T < 0)) G.Add(P + (R - P) * (S / (S - T)));
				}
				F = MoveTemp(G);
			}
			if (F.Num() < 3) continue;
			TArray<FVector2D> Beira; // a borda quebrada: o tremido só depende do lugar, então o vizinho treme igual e a fresta fica fina
			for (int32 i = 0; i < F.Num(); i++)
			{
				const FVector2D P = F[i], R = F[(i + 1) % F.Num()]; const int32 N = FMath::Max(1, FMath::RoundToInt32((R - P).Size() / 0.3));
				for (int32 k = 0; k < N; k++) { const FVector2D V = P + (R - P) * (double(k) / N); const FVector2D S = V * 1.7 + Sal; Beira.Add(V + FVector2D(FMath::PerlinNoise2D(S + 11.3), FMath::PerlinNoise2D(S + 57.9)) * 0.22 - O); }
			}
			const double A = Sorte.FRand(), B = Sorte.FRand(), Grossa = 0.5 + 0.6 * Sorte.FRand(), Tam = Beira[0].Size(); const int32 N = Beira.Num(); const FVector2D U3(B, Tam);
			auto Poe = [&](FMalha& M, const FVector2D& V, double Z, const FVector& Face) { return M.Ponto(FVector(O + V, Z), Face, V, V, FVector2D(Z, A), U3); };
			const int32 Centro = Poe(Topo, FVector2D::ZeroVector, 0, FVector::UpVector), T0 = Topo.P.Num(); for (const FVector2D& V : Beira) Poe(Topo, V * (1 - 0.02 / FMath::Max(V.Size(), 0.1)), 0, FVector::UpVector);
			for (int32 i = 0; i < N; i++) Topo.T.Append({ Centro, T0 + (i + 1) % N, T0 + i });
			const int32 L0 = Lado.P.Num(); constexpr int32 Alturas = 4; const double Encolhe[Alturas] = { 1, 0.97, 0.88, 0.62 }, Desce[Alturas] = { 0, 0.3, 0.7, 1 };
			for (int32 h = 0; h < Alturas; h++) for (int32 i = 0; i < N; i++)
			{
				const FVector2D V = Beira[i], G = (Beira[(i + 1) % N] - Beira[(i + N - 1) % N]).GetSafeNormal(); const double Torto = h ? FMath::PerlinNoise3D(FVector(V * 1.9, h * 1.3 + A * 40)) * 0.16 : 0;
				Poe(Lado, V * (Encolhe[h] + Torto) * (1 - 0.02 / FMath::Max(V.Size(), 0.1)), -Desce[h] * Grossa * (1 + Torto), FVector(G.Y, -G.X, -0.15 - 0.5 * Desce[h]).GetSafeNormal());
			}
			for (int32 h = 0; h + 1 < Alturas; h++) for (int32 i = 0; i < N; i++) { const int32 P = L0 + h * N + i, Q = L0 + h * N + (i + 1) % N; Lado.T.Append({ P, Q, P + N, Q, Q + N, P + N }); }
			const int32 Fim = Poe(Lado, FVector2D::ZeroVector, -Grossa * 1.1, FVector::DownVector), B0 = L0 + (Alturas - 1) * N; for (int32 i = 0; i < N; i++) Lado.T.Append({ Fim, B0 + i, B0 + (i + 1) % N });
		}
	}
}

/** um jogo de placas pronto para vestir um buraco */
struct FDKPlacas { FMalha Topo, Lado; };

/** encomenda o próximo jogo de placas, sempre outro: o tamanho e o corte dos pedaços são sorteados. Fica pronto em outro núcleo enquanto a luta corre */
void ADKRuina::Pedir(bool bFaixa)
{
	const int32 Semente = FMath::Rand() ^ (FMath::Rand() << 15); const double Celula = bFaixa ? FMath::FRandRange(1.6, 2.4) : FMath::FRandRange(1.4, 2.2);
	Vindo[bFaixa] = Async(EAsyncExecution::ThreadPool, [bFaixa, Semente, Celula] { TSharedPtr<FDKPlacas> P = MakeShared<FDKPlacas>(); FazerPlacas(P->Topo, P->Lado, bFaixa ? FVector2D(Comp, Larg) * 0.5 : FVector2D(RDisco, RDisco), Celula, !bFaixa, Semente); return P; });
}

ADKRuina::ADKRuina()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	auto Malha = [this](const FString& Nome, bool bMarcas) { UProceduralMeshComponent* C = CreateDefaultSubobject<UProceduralMeshComponent>(*Nome); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(bMarcas); C->bAffectDistanceFieldLighting = false; C->SetVisibility(false); return C; };
	for (int32 i = 0; i < PECAS; i++) { FDKBuraco& B = Pecas[i]; B.Poco = Malha(FString::Printf(TEXT("Poco%d"), i), false); B.Placas[0] = Malha(FString::Printf(TEXT("Roda%d"), i), true); B.Placas[1] = Malha(FString::Printf(TEXT("Faixa%d"), i), true); for (UProceduralMeshComponent* C : { B.Placas[0].Get(), B.Placas[1].Get() }) C->SetBoundsScale(1.3f); }
	Rachas = CreateDefaultSubobject<UDecalComponent>("Rachas"); Rachas->SetupAttachment(RootComponent); Rachas->DecalSize = FVector(100); Rachas->SetRelativeRotation(FRotator(-90, 0, 0)); Rachas->SetFadeScreenSize(0.f); Rachas->SortOrder = 1000; Rachas->SetVisibility(false);
	for (int32 i = 0; i < 3; i++) // uma no fundo, uma no meio e uma na boca; na vala, ao longo dela
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i)); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f); L->SetVisibility(false); L->SetIndirectLightingIntensity(0.f); L->SetSourceRadius(60.f); L->SetSpecularScale(0.2f); Luzes.Add(L);
	}
}

void ADKRuina::BeginPlay()
{
	Super::BeginPlay();
	auto Mat = [this](const TCHAR* Nome) -> UMaterialInstanceDynamic* { UMaterialInterface* X = DK::Material(Nome); if (!X) { Faltando++; return nullptr; } return UMaterialInstanceDynamic::Create(X, this); };
	FazerPoco(Pecas[0].Poco); Pedir(false); Pedir(true); // as placas entram em Vestir
	for (int32 i = 0; i < PECAS; i++)
	{
		FDKBuraco& B = Pecas[i];
		B.Parede = Mat(TEXT("M_Poco")); B.TopoIlha = Mat(TEXT("M_Placa")); B.TopoPraca = Mat(TEXT("M_Placa_Praca")); B.Lado = Mat(TEXT("M_Placa_Lado"));
		B.Poco->SetMaterial(0, B.Parede); for (UProceduralMeshComponent* C : { B.Placas[0].Get(), B.Placas[1].Get() }) { C->SetMaterial(0, B.TopoIlha); C->SetMaterial(1, B.Lado); }
		for (UMaterialInstanceDynamic* M : { B.TopoIlha.Get(), B.TopoPraca.Get() }) if (M) Leem.Add(M);
	}
	Brasa = Mat(TEXT("M_Racha")); if (Brasa) Leem.Add(Brasa); Rachas->SetDecalMaterial(Brasa); Carimbo = Mat(TEXT("M_Carimbo"));
	const int32 Lado = DKQualidade::Leve() ? 2048 : 4096; // 5 cm por ponto na ilha
	for (auto& T : Mapas) { T = NewObject<UTextureRenderTarget2D>(this); T->RenderTargetFormat = RTF_RGBA8; T->ClearColor = FLinearColor(0, 0, 0.5f, 1); T->bAutoGenerateMips = false; T->AddressX = T->AddressY = TA_Clamp; T->Filter = TF_Bilinear; T->bForceLinearGamma = true; T->TargetGamma = 1.f; T->InitCustomFormat(Lado, Lado, PF_B8G8R8A8, true); T->UpdateResourceImmediate(true); }
}

/** a parede é igual em todas as peças, porque quem lhe dá forma é o material; as placas são novas a cada buraco */
void ADKRuina::Vestir(FDKBuraco& B, bool bFaixa)
{
	if (UProceduralMeshComponent *De = Pecas[0].Poco, *Para = B.Poco; De != Para && !Para->GetNumSections()) for (int32 k = 0; k < De->GetNumSections(); k++) Para->SetProcMeshSection(k, *De->GetProcMeshSection(k));
	if (B.bVestida[bFaixa]) return; B.bVestida[bFaixa] = true; const TSharedPtr<FDKPlacas> P = Vindo[bFaixa].Get(); P->Topo.Vai(B.Placas[bFaixa], 0); P->Lado.Vai(B.Placas[bFaixa], 1); Pedir(bFaixa);
}

void ADKRuina::Asfalto(bool bNaPraca, bool bDestruido)
{
	if (bNaPraca != bPraca || bDestruido != bFim) { bPraca = bNaPraca; bFim = bDestruido; Limpar(); } // outro chão: o que quebrou ficou no antigo
	const float M = bPraca ? 156.f : 104.f; if (M != Meia || !Publicado) { Meia = M; const FLinearColor Onde(0, 0, Meia, 0); for (UMaterialInstanceDynamic* X : Leem) X->SetVectorParameterValue("DanoOnde", Onde); if (Carimbo) Carimbo->SetVectorParameterValue("DanoOnde", Onde); Publicar(Mapas[Vale]); }
	for (FDKBuraco& B : Pecas) if (B.Lado) B.Lado->SetScalarParameterValue("Asfalto", bPraca && !bFim ? 1.f : 0.f); // o lado da placa mostra a capa de asfalto e a base de brita
	for (FDKBuraco& B : Pecas) { UMaterialInstanceDynamic* const T = bFim ? B.Lado : bPraca && B.TopoPraca ? B.TopoPraca : B.TopoIlha; for (UProceduralMeshComponent* C : { B.Placas[0].Get(), B.Placas[1].Get() }) if (C && T && C->GetMaterial(0) != T) C->SetMaterial(0, T); }
}

void ADKRuina::Preparar(ADKArena* DoJogo)
{
	Arena = DoJogo; TInlineComponentArray<UPrimitiveComponent*> Todas(Arena); int32 Achei = 0;
	for (UPrimitiveComponent* C : Todas) for (int32 i = 0; i < C->GetNumMaterials(); i++)
	{
		UMaterialInterface* X = C->GetMaterial(i); FLinearColor V; if (!X || !X->GetVectorParameterValue(FHashedMaterialParameterInfo(FName("Buraco0")), V)) continue;
		UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(X); Chaos.Add(M ? M : C->CreateDynamicMaterialInstance(i)); Achei++;
	}
	if (Arena->MatChaoFim) Chaos.Add(Arena->MatChaoFim); // o chão do mapa destruído também abre
	for (UMaterialInstanceDynamic* M : Chaos) if (M) Leem.Add(M); Publicado = nullptr; // os que acabaram de entrar também recebem o mapa
	if (!Achei) Faltando++; // sem isso o chão ficaria inteiro por cima da cratera
}

void ADKRuina::Publicar(UTextureRenderTarget2D* T) { if (Publicado == T || !T) return; Publicado = T; for (UMaterialInstanceDynamic* M : Leem) M->SetTextureParameterValue("tD", T); }

namespace
{
	const FName Nomes[4] = { "Buraco0", "Buraco1", "Buraco2", "Buraco3" };
	/** os números de ruina.hlsl. bPlacas: com o buraco à vista; senão, só a queimada e as rachaduras */
	void Numeros(const dk::Ruina& R, bool bPlacas, FLinearColor (&Q)[4])
	{
		const FVector A = DK::Lugar(R.a), B = DK::Lugar(R.b), T = DK::Dir(R.torto()); const float Area = bPlacas && R.area() > 0.05 ? static_cast<float>(R.area()) : 0.f;
		Q[0] = FLinearColor(A.X / 100, A.Y / 100, B.X / 100, B.Y / 100); Q[1] = FLinearColor(Area, R.boca(), R.fundura(), R.semente); Q[2] = FLinearColor(R.queima, R.queimado, R.levanta(), R.ergue * (1 - R.fecha)); Q[3] = FLinearColor(T.X, T.Y, R.piso, R.raso);
	}
	float Distancia(const dk::Ruina& X, const dk::Ruina& Y) // entre os meios dos cortes
	{
		double D = 1e9; for (int32 i = 0; i <= 6; i++) { const dk::V P = X.a + (X.b - X.a) * (i / 6.0), E = Y.b - Y.a; const double U = FMath::Clamp((P - Y.a).ponto(E) / FMath::Max(E.tam2(), 1e-4), 0.0, 1.0); D = FMath::Min(D, (P - Y.a - E * U).tam()); } return D;
	}
}

void ADKRuina::Carimbar(const dk::Ruina* R, const FVector4f* M, int32 N, bool bAbre, bool bFica)
{
	if (!Carimbo) return; UTextureRenderTarget2D *De = Mapas[Vale], *Para = Mapas[1 - Vale]; Carimbo->SetTextureParameterValue("tD", De);
	FLinearColor Q[4]; if (R) Numeros(*R, true, Q); for (int32 i = 0; i < 4; i++) Carimbo->SetVectorParameterValue(Nomes[i], R ? Q[i] : FLinearColor(0, 0, 0, 0));
	Carimbo->SetScalarParameterValue("Racha", R ? R->racha : 0.f); Carimbo->SetScalarParameterValue("Queimado", R ? R->queimado : 0.f); Carimbo->SetScalarParameterValue("Abre", bAbre ? 1.f : 0.f);
	static const FName Quais[8] = { "Marca0", "Marca1", "Marca2", "Marca3", "Marca4", "Marca5", "Marca6", "Marca7" }; for (int32 i = 0; i < 8; i++) Carimbo->SetVectorParameterValue(Quais[i], i < N ? FLinearColor(M[i].X, M[i].Y, M[i].Z, M[i].W) : FLinearColor(0, 0, 0, 0));
	UKismetRenderingLibrary::DrawMaterialToRenderTarget(this, Para, Carimbo); if (bFica) Vale = 1 - Vale; Publicar(Para);
}

void ADKRuina::Zerar() { UKismetRenderingLibrary::ClearRenderTarget2D(this, Mapas[Vale], FLinearColor(0, 0, 0.5f, 1)); Publicar(Mapas[Vale]); }

void ADKRuina::Refazer(const dk::Partida& P)
{
	Zerar(); for (const dk::Ruina& R : P.crateras) if (R.numero <= Ultima) Carimbar(&R, nullptr, 0, !R.tapada, true);
	for (int32 i = 0; i < Marcas.Num(); i += 8) Carimbar(nullptr, &Marcas[i], FMath::Min(8, Marcas.Num() - i), false, true);
}

void ADKRuina::Esconder(FDKBuraco& B) { for (UPrimitiveComponent* C : { static_cast<UPrimitiveComponent*>(B.Poco), static_cast<UPrimitiveComponent*>(B.Placas[0]), static_cast<UPrimitiveComponent*>(B.Placas[1]) }) if (C->IsVisible()) C->SetVisibility(false); }

FDKBuraco* ADKRuina::Proxima() { FDKBuraco* Melhor = nullptr; for (FDKBuraco& B : Pecas) if (!B.bUsado) return &B; else if (!Melhor || B.Ordem < Melhor->Ordem) Melhor = &B; return Melhor; }

FDKBuraco* ADKRuina::Livre()
{
	FDKBuraco* Melhor = Proxima(); if (Melhor->bGasta) Melhor->bVestida[0] = Melhor->bVestida[1] = false; Melhor->bGasta = true;
	Esconder(*Melhor); Melhor->bUsado = true; Melhor->Numero = 0; Melhor->Ordem = ++Vez; Melhor->R = dk::Ruina(); return Melhor;
}

void ADKRuina::Encostar()
{
	static const FName NA[3] = { "VizA0", "VizA1", "VizA2" }, NB[3] = { "VizB0", "VizB1", "VizB2" };
	for (FDKBuraco& B : Pecas)
	{
		if (!B.bUsado) continue; int32 n = 0; FLinearColor VA[3], VB[3]; for (int32 i = 0; i < 3; i++) VA[i] = VB[i] = FLinearColor(0, 0, 0, 0);
		if (B.R.boca() > 0.5 && B.R.area() > 0) for (const FDKBuraco& O : Pecas)
		{
			if (&O == &B || !O.bUsado || n == 3 || O.R.boca() < 0.5 || O.R.area() <= 0 || Distancia(B.R, O.R) > B.R.area() + O.R.area() + 3 + (B.R.boca() + O.R.boca()) * (dk::Ruina::MAIOR - 1)) continue;
			FLinearColor Q[4]; Numeros(O.R, true, Q); const bool bNova = O.Ordem > B.Ordem; VA[n] = Q[0]; VB[n++] = FLinearColor(Q[1].R, Q[1].G, Q[1].A, bNova ? 1.f : 2.f);
		}
		for (UMaterialInstanceDynamic* M : { B.Parede.Get(), B.TopoIlha.Get(), B.TopoPraca.Get(), B.Lado.Get() }) if (M) for (int32 i = 0; i < 3; i++) { M->SetVectorParameterValue(NA[i], VA[i]); M->SetVectorParameterValue(NB[i], VB[i]); }
	}
}

void ADKRuina::Aplicar(FDKBuraco& Bu, bool bAgora)
{
	const dk::Ruina& R = Bu.R; const float Corte = R.boca(), Fundo = R.fundura(), Calor = R.calor * (1 - Sv(0.f, 0.7f, R.fecha));
	const bool bAberto = R.area() > 0.05 && !R.tapada, bVala = R.raso < 1; const FVector A = DK::Lugar(R.a), B = DK::Lugar(R.b), Meio = (A + B) * 0.5, Torto = DK::Dir(R.torto()), Eixo = bVala ? (B - A).GetSafeNormal2D(1e-6, FVector::ForwardVector) : FVector::ForwardVector;
	FLinearColor Q[4]; Numeros(R, true, Q); auto Poe = [&](UMaterialInstanceDynamic* M) { for (int32 i = 0; i < 4; i++) M->SetVectorParameterValue(Nomes[i], Q[i]); };
	const FLinearColor Cor = DK::Cor(R.cor), Quente = Cor.R > 0.9f && Cor.G < 0.1f ? FLinearColor(1.f, 0.36f, 0.07f) : FMath::Lerp(Cor, FLinearColor::White, 0.5f); // fogo amarela; energia clareia
	const TPair<FName, float> Valores[] = { { "t", Relogio }, { "Calor", Calor }, { "Racha", R.racha }, { "Acende", R.acende * Resfria }, { "Vidro", R.vidro }, { "Eletrico", R.eletrico * (1 - R.fecha) } };
	for (UMaterialInstanceDynamic* M : { Bu.Parede.Get(), Bu.TopoIlha.Get(), Bu.TopoPraca.Get(), Bu.Lado.Get(), bAgora ? Brasa.Get() : nullptr }) if (M) { Poe(M); M->SetVectorParameterValue("Cor", Cor); M->SetVectorParameterValue("Quente", Quente); M->SetVectorParameterValue("Giro", FLinearColor(Eixo.X, Eixo.Y, 0)); for (const auto& N : Valores) M->SetScalarParameterValue(N.Key, N.Value); }
	Vestir(Bu, bVala); Bu.bVala = bVala; Bu.bMostra = bAberto; Bu.Poco->SetWorldLocationAndRotation(bVala ? A + Eixo * 2400 : A, Eixo.Rotation()); Bu.Placas[0]->SetWorldLocationAndRotation(A, FRotator::ZeroRotator); Bu.Placas[1]->SetWorldLocationAndRotation(A + Eixo * (Comp * 0.5 - Antes) * 100, Eixo.Rotation());
	if (!bAgora) return;
	for (UMaterialInstanceDynamic* M : Chaos) if (M) Poe(M);
	const double Alcance = FMath::Max(R.corte * dk::Ruina::MAIOR + R.racha * 1.65, R.queima + 2) + (B - A).Size2D() / 200; Rachas->SetWorldLocation(FVector(Meio.X, Meio.Y, 0)); Rachas->SetWorldScale3D(FVector(4.5, Alcance, Alcance)); // a caixa alcança as placas erguidas
	for (int32 i = 0; i < Luzes.Num(); i++)
	{
		const double U = bVala ? 0.25 + 0.3 * i : 0, Desce = bVala ? 0.45 : 0.85 - 0.42 * i; const float Forca = Calor * (bVala ? 90.f : i == 2 ? 70.f : 160.f) * FMath::Clamp(Corte / 3, 0.f, 1.f) * (0.92f + 0.08f * FMath::Sin(Relogio * (9 + i * 2) + i)) * (R.eletrico > 0.5 ? 0.6f + 0.6f * FMath::FRand() : 1.f);
		UPointLightComponent* L = Luzes[i]; const bool bTem = bAberto && Forca > 0.5f; if (L->IsVisible() != bTem) L->SetVisibility(bTem); if (!bTem) continue;
		L->SetWorldLocation(FMath::Lerp(A, B, U) + (Torto * Desce + FVector(0, 0, -Fundo * Desce)) * 100 + FVector(0, 0, 60)); L->SetLightColor(FMath::Lerp(Cor, Quente, 0.35f)); L->SetIntensity(Forca); L->SetAttenuationRadius((9 + Corte * 1.5f) * 100);
	}
}

void ADKRuina::Mostrar(const dk::Partida& P, float Dt)
{
	if (bAquece) Limpar();
	Relogio += Dt; const dk::Cena* C = P.cena.get(); const bool bAqui = !C || C->espaco == dk::Espaco::nenhum; // nas cenas do espaço o chão ficou para trás
	if (P.nCratera < Ultima) Limpar(); // luta nova
	if (Arena && Arena->NovasMarcas.Num()) // as pancadas que afundaram o chão desde o último quadro
	{
		const int32 N = FMath::Min(8, Arena->NovasMarcas.Num()); if (Marcas.Num() > 400) Marcas.RemoveAt(0, 100); Marcas.Append(Arena->NovasMarcas.GetData(), N); Carimbar(nullptr, Arena->NovasMarcas.GetData(), N, false, true); Arena->NovasMarcas.RemoveAt(0, N); Pintado = -1.f;
	}
	const bool bAbrindo = C && bAqui && C->ruina.viva; const bool bGuardou = !P.crateras.empty() && P.crateras.back().numero > Ultima; if (Vivo && !Vivo->Numero && !bAbrindo && !bGuardou) { Esconder(*Vivo); Vivo->bUsado = false; Vivo = nullptr; } // a cena acabou sem deixar nada
	for (const dk::Ruina& R : P.crateras) if (R.numero > Ultima) // o que a cena abriu passou a ser do cenário: as mesmas peças, no mesmo lugar
	{
		if (!Vivo || (Vivo->Numero && Vivo->Numero != R.numero)) { Vivo = Livre(); Pintado = -1.f; } if (!Vivo->Numero) Resfria = 1.f; Vivo->Numero = R.numero; Vivo->R = R; if (R.fecha < 1 && !bAbrindo && &R == &P.crateras.back()) break; // ainda assentando
		Vivo->R.fecha = 1; Vivo->R.calor = 0; Ultima = R.numero; Carimbar(&Vivo->R, nullptr, 0, !R.tapada, true); Aplicar(*Vivo, true);
		for (UMaterialInstanceDynamic* M : Chaos) if (M) M->SetVectorParameterValue("Buraco1", FLinearColor(0, 0, 0, 0)); // daqui em diante quem abre o chão é o mapa
		if (R.tapada) { Esconder(*Vivo); Vivo->bUsado = Vivo->bMostra = false; } Encostar(); Vivo = nullptr; Pintado = -1.f;
	}
	bool bTapou = false; for (const dk::Ruina& R : P.crateras) if (R.tapada && R.numero <= Ultima && !Tapadas.Contains(R.numero)) { Tapadas.Add(R.numero); for (FDKBuraco& B : Pecas) if (B.bUsado && B.Numero == R.numero) { Esconder(B); B.bUsado = B.bMostra = false; bTapou = true; } }
	if (bTapou) { Refazer(P); Encostar(); Pintado = -1.f; }
	if (bAbrindo)
	{
		if (!Vivo) { Vivo = Livre(); Pintado = -1.f; } Vivo->R = dk::Ruina::entre(C->ruinaAntes, C->ruina, P.entre); Resfria = 1.f;
	}
	if (Vivo)
	{
		const dk::Ruina& R = Vivo->R; const float Agora = R.racha + R.queima + R.queimado * 6 + R.corte; if (Pintado < 0 || (FMath::Abs(Agora - Pintado) > 0.25f && Relogio - Pintou > 0.06f)) { Pintado = Agora; Pintou = Relogio; Carimbar(&R, nullptr, 0, false, false); } // as fendas correm enquanto a cena anda, aos estalos: pintar o mapa inteiro em todo quadro pesaria
		Aplicar(*Vivo, true); Encostar();
	}
	else if (Resfria > 0.f) { Resfria = Resfria < 0.02f ? 0.f : Resfria * FMath::Exp(-Dt * 0.5f); if (Brasa) { Brasa->SetScalarParameterValue("t", Relogio); Brasa->SetScalarParameterValue("Acende", 0.15f * Resfria); } for (UPointLightComponent* L : Luzes) if (L->IsVisible()) L->SetVisibility(false); } // o fundo das fendas esfria aos poucos
	const bool bBrasa = bAqui && Resfria > 0.f; if (Rachas->IsVisible() != bBrasa) Rachas->SetVisibility(bBrasa); if (!bAqui) for (UPointLightComponent* L : Luzes) if (L->IsVisible()) L->SetVisibility(false);
	for (FDKBuraco& B : Pecas) { const bool b = bAqui && B.bUsado && B.bMostra; if (B.Poco->IsVisible() != b) B.Poco->SetVisibility(b); for (int32 i = 0; i < 2; i++) if (const bool q = b && (i == 1) == B.bVala; B.Placas[i]->IsVisible() != q) B.Placas[i]->SetVisibility(q); }
	if (!bAbrindo && !Vivo) if (FDKBuraco& B = *Proxima(); !B.bUsado) // o próximo buraco já se veste agora, com calma, e não na hora em que o chão se abre
	{
		if (B.bGasta) { B.bGasta = false; B.bVestida[0] = B.bVestida[1] = false; } if (!B.bVestida[0] && Vindo[0].IsReady()) Vestir(B, false);
	}
}

void ADKRuina::Limpar()
{
	for (UMaterialInstanceDynamic* M : Chaos) if (M) for (const FName& N : Nomes) M->SetVectorParameterValue(N, FLinearColor(0, 0, 0, 0));
	for (FDKBuraco& B : Pecas) { Esconder(B); B.bUsado = B.bMostra = false; B.Numero = 0; } for (UPointLightComponent* L : Luzes) L->SetVisibility(false); Rachas->SetVisibility(false);
	bAquece = false; Vivo = nullptr; Resfria = 0.f; Pintado = -1.f; Ultima = 0; Tapadas.Reset(); Marcas.Reset(); if (Arena) Arena->NovasMarcas.Reset(); if (Mapas[Vale]) Zerar();
}

void ADKRuina::Aquecer(const FVector& Olho, const FVector& Frente)
{
	const FVector P = Olho + Frente.GetSafeNormal2D(1e-6, FVector::ForwardVector) * 1500; dk::Ruina R; R.viva = true; R.a = R.b = DK::DeLugar(FVector(P.X, P.Y, 0)); R.regiao = 8; R.corte = 3; R.fundo = 3; R.piso = 2; R.calor = R.acende = R.queimado = 1; R.racha = 8; R.queima = 8; R.ergue = 0.5;
	FDKBuraco& B = Pecas[0]; if (!bAquece) { bAquece = true; Carimbar(&R, nullptr, 0, false, false); } Resfria = 1.f; B.bUsado = true; B.R = R; Aplicar(B, true); Rachas->SetVisibility(true); for (UPrimitiveComponent* C : { static_cast<UPrimitiveComponent*>(B.Poco), static_cast<UPrimitiveComponent*>(B.Placas[0]), static_cast<UPrimitiveComponent*>(B.Placas[1]) }) C->SetVisibility(true);
}

float ADKRuina::Piso(float X, float Y) const
{
	const FDKBuraco* Dono = nullptr; for (const FDKBuraco& B : Pecas) if (B.bUsado && B.bMostra && (!Dono || B.Ordem > Dono->Ordem)) { const double L = B.R.boca() * dk::Ruina::MAIOR + 0.5; const dk::V &P = B.R.a, &Q = B.R.b; if (X > FMath::Min(P.x, Q.x) - L && X < FMath::Max(P.x, Q.x) + L && Y > FMath::Min(P.z, Q.z) - L && Y < FMath::Max(P.z, Q.z) + L && Fundura(B.R, X, Y) < 0.f) Dono = &B; }
	return Dono ? Fundura(Dono->R, X, Y) : 0.f;
}
