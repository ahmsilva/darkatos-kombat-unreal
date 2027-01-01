#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKTransito.h"
#include "DKVento.h"
#include "DKVisao.h"
#include "Regras/Cena.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr float ForcaSol = 4.4f, ForcaCeu = 1.6f, ForcaRaiosSol = 0.30f; // o sol baixo pega o chão de raspão, então é mais forte do que seria a pino. Mudou aqui, mude também os dois números de corSol e corCeu em Ferramentas/materiais/filme.hlsl
	constexpr float ForcaSolFora = 2.9f, CeuFora = 1.13f, CeuFim = 0.72f; // no espaço e no planeta destruído: a luz de antes do sol baixo
	constexpr double AlturaSol = 21.0; // graus acima do horizonte. É o único número a mudar: a cor do sol, o azul do céu, o horizonte e o brilho do mar saem dele
	FVector DoSol() { const FVector2D R = FVector2D(45, 35).GetSafeNormal(); const double A = FMath::DegreesToRadians(AlturaSol); return FVector(R.X * FMath::Cos(A), R.Y * FMath::Cos(A), FMath::Sin(A)); } // de onde ele vem
	FVector RumoSol(bool bFora) { return bFora ? FVector(-45, -35, -60) : -DoSol(); } // para onde vai a luz
	/** a cor do sol depois de atravessar o ar, a poeira e o ozônio: a mesma conta de Ferramentas/materiais/ceu.hlsl */
	FLinearColor CorDoSol()
	{
		const double M = FMath::Sin(FMath::DegreesToRadians(AlturaSol)); auto Coluna = [M](double H) { const double C = FMath::Sqrt(UE_DOUBLE_HALF_PI * 6360.0 / H); return H * C / ((C - 1) * M + 1); };
		const double Ar = Coluna(8.0), Po = Coluna(1.2) * 0.0071, Oz = 15.0 / FMath::Sqrt(M * M + 0.012); FLinearColor C(FMath::Exp(-(Ar * 0.005802 + Po + Oz * 0.00065)), FMath::Exp(-(Ar * 0.013558 + Po + Oz * 0.001881)), FMath::Exp(-(Ar * 0.0331 + Po + Oz * 0.000085)));
		return FLinearColor(1.f, C.G / C.R, C.B / C.R);
	}
	FLinearColor Hex(const char* H) { return DK::Cor(H); }
	const char* const CorNevoa = "#bcbdb9"; // o ar de longe, na cor do horizonte do céu novo
	FLinearColor SolNaNevoa() { return Hex("#ffd9a4") * 0.55f; }
	constexpr float DensNevoa = 0.046f, AlcanceNevoa = 12000.f, Clarao = 0.9f, LimiarClarao = 1.05f; constexpr float DensLonge = 0.006f; /* a névoa quando se vê a cidade ao longe; o mesmo número, dividido por dez, é NevoaLonge em importar.py */ const FVector LugarBruma(0, 0, 1000), TamBruma(280, 280, 32); constexpr float ForcaFacho = 1100.f; // de dia; o planeta destruído troca todos em ADKArena::Fim
	const char* const CorDoChao = "#8a8468"; // a luz que volta do chão
}
static FQuat GiroDo(const dk::Carro& Q);

ADKArena::ADKArena()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	auto Peca = [this](const TCHAR* Nome, bool bSombra)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nome); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(bSombra); return C;
	};
	Ceu = Peca(TEXT("Ceu"), false); Ceu->bAffectDistanceFieldLighting = false; Ceu->bAffectDynamicIndirectLighting = false; Ceu->SetReceivesDecals(false); Ceu->SetWorldScale3D(FVector(1800.0)); // 900 m de raio
	Chao = Peca(TEXT("Chao"), false); Mar = Peca(TEXT("Mar"), false); Mar->SetReceivesDecals(false); Montanhas = Peca(TEXT("Montanhas"), false); Montanhas->SetReceivesDecals(false);
	Mar->SetRelativeLocation(FVector(0, 0, -400)); Mar->SetRelativeScale3D(FVector(1780, 1780, 1));
	ReflexoMar = CreateDefaultSubobject<UPlanarReflectionComponent>("ReflexoMar"); ReflexoMar->SetupAttachment(RootComponent);
	ReflexoMar->SetRelativeLocation(FVector(0.f, 0.f, -400.f)); ReflexoMar->SetRelativeScale3D(FVector(1780.f, 1780.f, 1.f));
#if WITH_EDITORONLY_DATA
	ReflexoMar->bShowPreviewPlane = false;
#endif
	ReflexoMar->NormalDistortionStrength = 0.20f; ReflexoMar->PrefilterRoughness = 0.02f; // o reflexo quebra e estica com as ondas
	ReflexoMar->DistanceFromPlaneFadeoutStart = 2000.f; ReflexoMar->DistanceFromPlaneFadeoutEnd = 60000.f; ReflexoMar->ScreenPercentage = 70;
	ChaoPraca = Peca(TEXT("ChaoPraca"), false); ChaoPraca->SetVisibility(false);
	Capim = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Capim"); Capim->SetupAttachment(RootComponent); Capim->SetCollisionEnabled(ECollisionEnabled::NoCollision); Capim->SetCastShadow(false); Capim->SetReceivesDecals(false); Capim->bAffectDistanceFieldLighting = false; Capim->bAffectDynamicIndirectLighting = false;

	Sol = CreateDefaultSubobject<UDirectionalLightComponent>("Sol"); Sol->SetupAttachment(RootComponent); Sol->SetMobility(EComponentMobility::Movable);
	Sol->SetRelativeRotation(RumoSol(false).Rotation()); Sol->SetIntensity(ForcaSol); Sol->SetLightColor(CorDoSol());
	Sol->LightSourceAngle = 1.8f; // o sol baixo faz sombras compridas: sombras suaves e naturais que amaciam com a distância
	Sol->ContactShadowLength = 14.f; Sol->ContactShadowLengthInWS = true; Sol->ContactShadowCastingIntensity = 0.5f; Sol->ContactShadowNonCastingIntensity = 0.35f; // contato fino sob pés e pedras; o segundo número é do capim, que não projeta sombra comum
	Sol->bEnableLightShaftOcclusion = true; Sol->OcclusionMaskDarkness = 0.25f;
	Sol->bEnableLightShaftBloom = true; Sol->BloomScale = ForcaRaiosSol; Sol->BloomThreshold = 2.2f; Sol->BloomTint = FColor(255, 224, 170);
	FaixasDeFabrica = Sol->DynamicShadowCascades; Sol->VolumetricScatteringIntensity = 2.7f; // raios volumétricos e dispersão solar entre pedras e coqueiros
	LuzCeu = CreateDefaultSubobject<USkyLightComponent>("LuzCeu"); LuzCeu->SetupAttachment(RootComponent); LuzCeu->SetMobility(EComponentMobility::Movable); LuzCeu->bRealTimeCapture = true; LuzCeu->SetIntensity(ForcaCeu);
	LuzCeu->bLowerHemisphereIsBlack = true; LuzCeu->LowerHemisphereColor = Hex(CorDoChao);
	Nevoa = CreateDefaultSubobject<UExponentialHeightFogComponent>("Nevoa"); Nevoa->SetupAttachment(RootComponent);
	Nevoa->SetFogDensity(DensNevoa); Nevoa->SetFogHeightFalloff(0.001f); Nevoa->SetStartDistance(14000.f); Nevoa->SetFogCutoffDistance(86000.f); Nevoa->SetFogInscatteringColor(Hex(CorNevoa));
	Nevoa->DirectionalInscatteringExponent = 6.f; Nevoa->DirectionalInscatteringStartDistance = 2000.f; Nevoa->SetDirectionalInscatteringColor(SolNaNevoa());
	// névoa volumétrica com alcance de 120 m e dispersão direcional quente para luz volumétrica
	Nevoa->SetVolumetricFog(true); Nevoa->SetVolumetricFogDistance(AlcanceNevoa); Nevoa->SetVolumetricFogExtinctionScale(0.1f); Nevoa->SetVolumetricFogScatteringDistribution(0.70f); Nevoa->SetVolumetricFogAlbedo(FColor(222, 230, 240));
	Bruma = Peca(TEXT("Bruma"), false); Bruma->SetReceivesDecals(false); Bruma->bAffectDistanceFieldLighting = false; Bruma->bAffectDynamicIndirectLighting = false;
	Bruma->SetRelativeLocation(LugarBruma); Bruma->SetRelativeScale3D(TamBruma); // de 6 m abaixo do chão a 26 m de altura
	LuzBrasa = CreateDefaultSubobject<UPointLightComponent>("LuzBrasa"); LuzBrasa->SetupAttachment(RootComponent); LuzBrasa->SetMobility(EComponentMobility::Movable); LuzBrasa->SetCastShadows(false); LuzBrasa->SetIntensityUnits(ELightUnits::Candelas); LuzBrasa->SetIntensity(0.f);
	LuzBrasa->SetAttenuationRadius(2800.f); LuzBrasa->SetSourceRadius(80.f); LuzBrasa->SetSpecularScale(0.3f); LuzBrasa->SetVolumetricScatteringIntensity(2.6f); LuzBrasa->SetVisibility(false);
	Imagem = CreateDefaultSubobject<UPostProcessComponent>("Imagem"); Imagem->SetupAttachment(RootComponent); Imagem->bUnbound = true;
	FPostProcessSettings& S = Imagem->Settings;
	S.bOverride_AutoExposureMethod = S.bOverride_AutoExposureBias = S.bOverride_AutoExposureApplyPhysicalCameraExposure = true; S.AutoExposureMethod = AEM_Manual; S.AutoExposureBias = 0.f; S.AutoExposureApplyPhysicalCameraExposure = false;
	S.bOverride_BloomMethod = S.bOverride_BloomIntensity = S.bOverride_BloomThreshold = true; S.BloomMethod = BM_SOG; S.BloomIntensity = Clarao; S.BloomThreshold = LimiarClarao; // só o que passa do branco vira clarão
	S.bOverride_AmbientOcclusionIntensity = S.bOverride_AmbientOcclusionRadius = true; S.AmbientOcclusionIntensity = 0.75f; S.AmbientOcclusionRadius = 140.f; // vale na qualidade baixa; nas outras quem escurece os cantos é o Lumen (Config/DefaultScalability.ini)
	S.bOverride_MotionBlurAmount = S.bOverride_MotionBlurMax = S.bOverride_MotionBlurPerObjectSize = true; S.MotionBlurAmount = 0.42f; S.MotionBlurMax = 4.0f; S.MotionBlurPerObjectSize = 0.25f;
	S.bOverride_LensFlareIntensity = S.bOverride_LensFlareTint = S.bOverride_LensFlareThreshold = S.bOverride_LensFlareBokehSize = true; S.LensFlareIntensity = 0.16f; S.LensFlareTint = FLinearColor(1.f, 0.90f, 0.78f); S.LensFlareThreshold = 9.f; S.LensFlareBokehSize = 2.2f; // reflexos dentro da lente, só no sol e nos golpes mais fortes
	// cor, contraste, vinheta, borda colorida e grão ficam em Ferramentas/materiais/imagem.hlsl, que toma o lugar do tonemapper; o foco é por câmera, em ADKModo::Focar
}

void ADKArena::BeginPlay()
{
	Super::BeginPlay();
	auto Vestir = [this](UStaticMeshComponent* C, UStaticMesh* M, const TCHAR* Mat) { UMaterialInterface* X = DK::Material(Mat); Faltando += !M + !X; C->SetStaticMesh(M); C->SetMaterial(0, X); };
	Vestir(Ceu, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")), TEXT("M_Ceu")); MatCeu = Ceu->CreateDynamicMaterialInstance(0); CeuIlha = MatCeu; if (UMaterialInterface* M = DK::Material(TEXT("M_Ceu_Praca"))) { CeuPraca = UMaterialInstanceDynamic::Create(M, this); CeuPraca->SetScalarParameterValue("Noite", 1.f); } else Faltando++;
	for (UMaterialInstanceDynamic* M : { CeuIlha.Get(), CeuPraca.Get() }) if (M) M->SetVectorParameterValue("RumoSol", FLinearColor(DoSol()));
	Vestir(Mar, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), TEXT("M_Mar")); if (UMaterialInstanceDynamic* M = Mar->CreateDynamicMaterialInstance(0)) M->SetVectorParameterValue("RumoSol", FLinearColor(DoSol()));
	Vestir(Chao, DK::Forma(TEXT("SM_Chao")), TEXT("M_Chao")); MatChao = Chao->CreateDynamicMaterialInstance(0); Vestir(Montanhas, DK::Forma(TEXT("SM_Montanhas")), TEXT("M_Montanhas")); Vestir(Capim, DK::Forma(TEXT("SM_Tufo")), TEXT("M_Capim"));
	MatCapim = Capim->CreateDynamicMaterialInstance(0);
	Vestir(ChaoPraca, DK::Forma(TEXT("SM_Praca_Chao")), TEXT("M_Chao_Praca")); MatChaoPraca = ChaoPraca->CreateDynamicMaterialInstance(0);
	if (const dk::Dados* D = DK::Dados(); D && D->temPraca) // tudo em volta do Pirulito, que é a pedra 0
	{
		const FVector Meio(D->pedrasPraca[0].x * 100, D->pedrasPraca[0].z * 100, 0); ChaoPraca->SetRelativeLocation(Meio); if (MatChaoPraca) MatChaoPraca->SetVectorParameterValue("Praca", FLinearColor(Meio.X / 100, Meio.Y / 100, 50.5f, 0.f)); // 50,5: a linha de parada, LINHA em Regras/Carros.cpp
		for (const TCHAR* N : { TEXT("SM_Praca_Cidade"), TEXT("SM_Praca_Rua"), TEXT("SM_Praca_Arvores") })
		{
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetRelativeLocation(Meio); X->SetVisibility(false); X->SetCastShadow(N != FString(TEXT("SM_Praca_Cidade")));
			X->RegisterComponent(); Vestir(X, DK::Forma(N), N == FString(TEXT("SM_Praca_Arvores")) ? TEXT("M_Folha_Praca") : TEXT("M_Praca")); Cidade.Add(X);
		}
		{ // o guarda-corpo das esquinas: some em pontilhado quando tapa a luta
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetRelativeLocation(Meio); X->SetVisibility(false); X->SetCastShadow(false);
			X->RegisterComponent(); Vestir(X, DK::Forma(TEXT("SM_Praca_Grade")), TEXT("M_Grade_Praca")); Cidade.Add(X);
		}
		for (int32 i = 2; i < 4; i++) if (Cidade[i]->GetMaterial(0)) if (UMaterialInstanceDynamic* M = Cidade[i]->CreateDynamicMaterialInstance(0)) MatsSomem.Add(M);
		PlantarArvores(*D);
		for (int32 i = 0; i < 8; i++) // longe demais para sombra, luz indireta ou mancha
		{
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetCastShadow(false); X->bAffectDistanceFieldLighting = false; X->bAffectDynamicIndirectLighting = false; X->SetRelativeLocation(Meio); X->SetVisibility(false);
			X->RegisterComponent(); Vestir(X, DK::Forma(*FString::Printf(TEXT("SM_Horizonte_%d"), i)), TEXT("M_Horizonte")); Horizonte.Add(X);
		}
		for (int32 i = 0; i < 16; i++) // os prédios, as casas e as árvores dela: oito fatias de perto e oito de longe
		{
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetCastShadow(false); X->bAffectDistanceFieldLighting = false; X->bAffectDynamicIndirectLighting = false; X->SetRelativeLocation(Meio); X->SetVisibility(false);
			X->RegisterComponent(); Vestir(X, DK::Forma(*FString::Printf(TEXT("SM_Cidade_%02d"), i)), TEXT("M_Cidade")); Horizonte.Add(X);
		}
		if (Transito = GetWorld()->SpawnActor<ADKTransito>(); Transito && !Transito->Preparar(Meio)) Faltando++;
		Muro = D->muro;
		for (int32 i = 0; i < static_cast<int32>(D->predios.size()); i++) // os que podem desabar, cada um contado do próprio pé
		{
			const dk::Predio& Q = D->predios[i]; UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetRelativeLocation(FVector(Q.x, Q.z, 0) * 100); X->SetVisibility(false); X->RegisterComponent();
			Vestir(X, DK::Forma(*FString::Printf(TEXT("SM_Predio_%02d"), i)), TEXT("M_Praca")); Predios.Add(X); UMaterialInstanceDynamic* M = X->CreateDynamicMaterialInstance(0); if (M) M->SetScalarParameterValue("Semente", FMath::Frac(i * 0.6180340f)); MatsPredio.Add(M); Montes.Add(nullptr); Vistos.AddDefaulted();
		}
		if (!D->entorno.quarteiroes.empty()) // os quarteirões em volta, até o fim do mapa
		{
			auto Um = [&](const TCHAR* N, const FVector& Lugar) { UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetCastShadow(false); X->SetRelativeLocation(Lugar); X->SetVisibility(false); X->RegisterComponent(); Vestir(X, DK::Forma(N), TEXT("M_Praca")); return X; };
			for (int32 i = 0; i < static_cast<int32>(D->entorno.quarteiroes.size()); i++)
			{
				const dk::Dados::Entorno::Quarteirao& Q = D->entorno.quarteiroes[i]; const FVector Lugar = FVector(Q.x, Q.z, 0) * 100; UStaticMeshComponent* const A = Um(*FString::Printf(TEXT("SM_Entorno_%02d"), i), Lugar); UStaticMeshComponent* const B = Um(*FString::Printf(TEXT("SM_Entorno_%02d_L"), i), Lugar); EntornoPerto.Add(A); EntornoLonge.Add(B); EntornoEm.Add(false);
				UMaterialInstanceDynamic* const M = A->CreateDynamicMaterialInstance(0); if (M) { M->SetScalarParameterValue("Semente", FMath::Frac((i + 60) * 0.6180340f)); B->SetMaterial(0, M); } MatsPredio.Add(M);
			}
			EntornoRua = Um(TEXT("SM_Entorno_Rua"), Meio);
			if (UMaterialInterface* M = DK::Material(TEXT("M_Ruina_Cidade"))) MatArraso = UMaterialInstanceDynamic::Create(M, this); else Faltando++; // o que a pedra do Tengai Shinsei deixa dos quarteirões: ver Arrasar
		}
		for (int32 i = 0; i < 13; i++) // os postes: quatro nas ilhas em volta do Pirulito, quatro no meio das avenidas, quatro nos quarteirões fechados e, juntos numa luz só, os globos do Pirulito. Na qualidade baixa só acendem os quatro primeiros e os globos (Aparecer)
		{
			const int32 Grupo = i / 4; const float An = FMath::DegreesToRadians(i * 90.f + (Grupo < 2 ? 45.f : 0.f)), D = Grupo == 0 ? 3300.f : Grupo == 1 ? 10600.f : Grupo == 2 ? 7600.f : 0.f; static const float Altos[] = { 1420.f, 1180.f, 430.f, 900.f }, Forcas[] = { 620.f, 520.f, 70.f, 150.f }, Raios[] = { 5600.f, 5200.f, 3000.f, 2600.f };
			UPointLightComponent* L = NewObject<UPointLightComponent>(this); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas); L->SetVisibility(false);
			L->SetRelativeLocation(Meio + FVector(FMath::Cos(An) * D, FMath::Sin(An) * D, Altos[Grupo])); L->SetIntensity(Forcas[Grupo]); L->SetAttenuationRadius(Raios[Grupo]); L->SetLightColor(Grupo > 1 ? FLinearColor(1.f, 0.80f, 0.52f) : FLinearColor(1.f, 0.60f, 0.28f)); L->SetSourceRadius(40.f); L->SetSpecularScale(0.6f); L->SetVolumetricScatteringIntensity(2.2f); const float Forca = Forcas[Grupo] * (DKQualidade::Leve() ? 1.25f : 1.f); if (DKQualidade::Leve()) { L->MaxDrawDistance = 7000.f; L->MaxDistanceFadeRange = 2200.f; L->SetAttenuationRadius(Raios[Grupo] * 0.68f); L->SetIntensity(Forca); } /* na placa integrada cada poste custa quase 1 ms: os de longe se apagam aos poucos, e o globo continua aceso no desenho */ L->RegisterComponent(); Postes.Add(L); ForcaPoste.Add(Forca); Pisca.Add(0.f);
			if (Grupo) continue; USpotLightComponent* F = NewObject<USpotLightComponent>(this); F->SetupAttachment(RootComponent); F->SetMobility(EComponentMobility::Movable); F->SetIntensityUnits(ELightUnits::Candelas); F->SetVisibility(false); F->SetCastShadows(true); F->bCastVolumetricShadow = true; // o feixe, com as sombras de quem passa por ele
			F->SetRelativeLocation(L->GetRelativeLocation() - FVector(0, 0, 30)); F->SetRelativeRotation(FRotator(-90, 0, 0)); F->SetInnerConeAngle(24.f); F->SetOuterConeAngle(60.f); F->SetIntensity(ForcaFacho); F->SetAttenuationRadius(3400.f); F->SetLightColor(FLinearColor(1.f, 0.62f, 0.30f)); F->SetSourceRadius(18.f); F->SetSpecularScale(0.7f); F->SetVolumetricScatteringIntensity(5.f); F->RegisterComponent(); Fachos.Add(F);
		}
		for (int32 i = 0; i < 6; i++) { UStaticMesh* F = DK::Forma(*FString::Printf(TEXT("SM_Carro_%d"), i)); UTexture* A = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Arena/T_Carro_%d.T_Carro_%d"), i, i)); Faltando += !F + !A; ModelosCarro.Add(F); FotosCarro.Add(A); }
		for (int32 i = 0; i < 4; i++) // faróis: uma luz por carro, sem sombra
		{
			USpotLightComponent* F = NewObject<USpotLightComponent>(this); F->SetupAttachment(RootComponent); F->SetMobility(EComponentMobility::Movable); F->SetIntensityUnits(ELightUnits::Candelas); F->SetVisibility(false); F->SetCastShadows(false); F->SetInnerConeAngle(9.f); F->SetOuterConeAngle(27.f); F->SetIntensity(900.f);
			F->SetAttenuationRadius(2400.f); F->SetLightColor(FLinearColor(1.f, 0.90f, 0.74f)); F->SetSourceRadius(12.f); F->SetSpecularScale(0.6f); F->SetIndirectLightingIntensity(0.4f); F->SetVolumetricScatteringIntensity(3.f); F->RegisterComponent(); Farois.Add(F);
		}
	}
	for (UStaticMeshComponent* X : { Ceu.Get(), Mar.Get(), Chao.Get(), Montanhas.Get() }) DeDia.Add(X->GetMaterial(0));
	for (const TCHAR* N : { TEXT("M_Ceu_Fim"), TEXT("M_Mar_Fim"), TEXT("M_Chao_Fim"), TEXT("M_Montanhas_Fim") }) { UMaterialInterface* X = DK::Material(N); Faltando += !X; DoFim.Add(X); }
	if (DoFim[2]) { MatChaoFim = UMaterialInstanceDynamic::Create(DoFim[2], this); DoFim[2] = MatChaoFim; }
	if (UMaterialInterface* Mat = DK::Material(TEXT("M_Pedaco_Fim")); !Mat) Faltando++;
	else
	{
		FRandomStream Sorte(31); constexpr int32 Longes = 16, Pertos = 30;
		for (int32 i = 0; i < Longes + Pertos; i++) // os de longe, cada um numa fatia do horizonte e por cima das montanhas, são maiores; os de perto boiam em volta da ilha, acima da luta
		{
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetCastShadow(false); X->SetReceivesDecals(false); X->bAffectDistanceFieldLighting = false; X->bAffectDynamicIndirectLighting = false;
			X->SetStaticMesh(DK::Forma(*FString::Printf(TEXT("SM_Pedra%02d"), i * 7 % 24))); X->SetMaterial(0, Mat); const bool bPerto = i >= Longes; const float An = UE_TWO_PI * (i + Sorte.FRandRange(-0.35f, 0.35f)) / (bPerto ? Pertos : Longes), D = bPerto ? Sorte.FRandRange(62.f, 150.f) : Sorte.FRandRange(230.f, 480.f);
			X->SetRelativeLocation(FVector(FMath::Cos(An) * D, FMath::Sin(An) * D, bPerto ? 14.f + D * Sorte.FRandRange(0.10f, 0.42f) : D * Sorte.FRandRange(0.30f, 0.62f)) * 100.0); X->SetRelativeRotation(FRotator(Sorte.FRandRange(-60.f, 60.f), Sorte.FRandRange(0.f, 360.f), Sorte.FRandRange(-180.f, 180.f)));
			X->SetRelativeScale3D(FVector(bPerto ? 0.35f + 1.5f * FMath::Square(Sorte.FRand()) : D / 100 * Sorte.FRandRange(0.5f, 1.5f))); X->SetVisibility(false); X->RegisterComponent(); Pedacos.Add(X); LugarPedaco.Add(X->GetRelativeTransform());
		}
	}
	if (MatCapim) { const FVector3f V = DKVento::Vetor(); MatCapim->SetVectorParameterValue("Vento", FLinearColor(V.X, V.Y, V.Z, DKVento::Forca())); }
	if (DK::Material(TEXT("M_Nevoa"))) { Vestir(Bruma, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), TEXT("M_Nevoa")); MatBruma = BrumaIlha = Bruma->CreateDynamicMaterialInstance(0); if (UMaterialInterface* M = DK::Material(TEXT("M_Nevoa_Praca"))) { BrumaPraca = UMaterialInstanceDynamic::Create(M, this); const FVector Meio = ChaoPraca->GetRelativeLocation() / 100; BrumaPraca->SetVectorParameterValue("Praca", FLinearColor(Meio.X, Meio.Y, 0.f)); } else Faltando++; } else Faltando++; // sem o material a caixa apareceria inteira: fica sem forma
	if (UMaterialInterface* M = DK::Material(TEXT("M_Imagem"))) { MatImagem = UMaterialInstanceDynamic::Create(M, this); Imagem->Settings.AddBlendable(MatImagem, 1.f); } else Faltando++;

	FString Texto; TSharedPtr<FJsonObject> J; const TArray<TSharedPtr<FJsonValue>>* L = nullptr; // sete números por tufo: x, z, giro, tamanho e cor
	if (FFileHelper::LoadFileToString(Texto, *(FPaths::ProjectContentDir() / TEXT("Dados/capim.json"))) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Texto), J) && J->TryGetArrayField(TEXT("capim"), L))
	{
		const int32 N = L->Num() / 7; auto V = [L](int32 i) { return (*L)[i]->AsNumber(); }; TArray<FTransform> Tufos; Tufos.Reserve(N);
		for (int32 i = 0; i < N; i++) Tufos.Emplace(FRotator(0, -FMath::RadiansToDegrees(V(i * 7 + 2)), 0), FVector(V(i * 7), V(i * 7 + 1), 0) * 100.0, FVector(V(i * 7 + 3)));
		Capim->SetNumCustomDataFloats(3); Capim->AddInstances(Tufos, false, true);
		for (int32 i = 0; i < N; i++) { const float Cor[3] = { float(V(i * 7 + 4)), float(V(i * 7 + 5)), float(V(i * 7 + 6)) }; Capim->SetCustomData(i, MakeArrayView(Cor, 3), i == N - 1); }
	}
	else { Faltando++; UE_LOG(LogTemp, Error, TEXT("Não consegui ler o capim")); }
}

void ADKArena::Montar()
{
	const dk::Dados* D = DK::Dados(); UMaterialInterface* Mat = DK::Material(TEXT("M_Pedra")); Faltando += !Mat + !D; if (!D) return;
	for (int32 i = PedrasPraca.Num(); i < static_cast<int32>(D->pedrasPraca.size()); i++) // o modelo começa no chão
	{
		const dk::Pedra& Q = D->pedrasPraca[i]; UStaticMesh* M = DK::Forma(TEXT("SM_Pirulito")); UMaterialInterface* X = DK::Material(TEXT("M_Praca")); Faltando += !M + !X;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetStaticMesh(M); C->SetMaterial(0, X); C->SetVisibility(false);
		C->SetRelativeLocation(FVector(Q.x, Q.z, 0) * 100.0); C->RegisterComponent(); PedrasPraca.Add(C); if (!i) if (UMaterialInstanceDynamic* O = C->CreateDynamicMaterialInstance(0)) O->SetScalarParameterValue("Ouro", 1.f);
	}
	for (int32 i = Pedras.Num(); i < static_cast<int32>(D->pedras.size()); i++)
	{
		const dk::Pedra& Q = D->pedras[i]; UStaticMesh* M = DK::Forma(*FString::Printf(TEXT("SM_Pedra%02d"), i)); Faltando += !M;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetStaticMesh(M); C->SetMaterial(0, Mat);
		C->SetRelativeLocation(FVector(Q.x, Q.z, Q.h * 0.5 - 0.3) * 100.0); C->RegisterComponent(); Pedras.Add(C); // h já desconta os 60 cm enterrados
	}
}

/** as árvores do pacote HighPoly_Tree_Model (Ferramentas/arena/arvore.mjs), no lugar dos troncos das regras. Sem ele, ficam as de SM_Praca_Arvores, que nascem nos mesmos lugares */
void ADKArena::PlantarArvores(const dk::Dados& D)
{
	auto Tem = [](const TCHAR* N) { return FPackageName::DoesPackageExist(FString(TEXT("/Game/")) + N); }; // o pacote é opcional: a falta dele não é erro
	if (D.troncos.empty() || !Tem(TEXT("Materiais/M_Arvore_Praca")) || !Tem(TEXT("Arena/SM_Arvore_Praca"))) return;
	UMaterialInterface* const Base = DK::Material(TEXT("M_Arvore_Praca")); if (!Base) return; UMaterialInstanceDynamic* const Mat = UMaterialInstanceDynamic::Create(Base, this); MatsSomem.Add(Mat);
	auto Planta = [&](UInstancedStaticMeshComponent* X, const TCHAR* N)
	{
		X->SetupAttachment(RootComponent); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetVisibility(false); X->SetCastShadow(false); X->bAffectDistanceFieldLighting = false; X->bAffectDynamicIndirectLighting = false; X->NumCustomDataFloats = 3; /* o material lê três de uma vez; só o primeiro conta */
		X->NanitePixelProgrammableDistance = 4800.f; // mais longe que isto nada fica pontilhado: a folha é recortada na forma e passa pelo caminho rápido
		X->SetStaticMesh(DK::Forma(N)); X->SetMaterial(0, Mat); X->RegisterComponent();
		for (const dk::Tronco& Q : D.troncos) X->SetCustomDataValue(X->AddInstance(FTransform(FRotator(0.0, FMath::RadiansToDegrees(Q.giro), 0.0), FVector(Q.x, Q.z, 0.0) * 100.0, FVector(Q.e))), 0, float(Q.tom)); // as regras contam o giro de x para z, que aqui são X e Y
		X->MarkRenderStateDirty();
	};
	ArvoreCheia = NewObject<UInstancedStaticMeshComponent>(this); Planta(ArvoreCheia, TEXT("SM_Arvore_Praca"));
	if (Tem(TEXT("Arena/SM_Arvore_Leve"))) { ArvoreLeve = NewObject<UHierarchicalInstancedStaticMeshComponent>(this); Planta(ArvoreLeve, TEXT("SM_Arvore_Leve")); }
}

/** a copa, o tronco e a grade que estiverem entre a câmera e um dos dois somem em pontilhado (Ferramentas/materiais/some.hlsl) */
void ADKArena::Desimpedir(const dk::Partida& P)
{
	for (int32 i = 0; i < 2; i++) { const dk::Lutador* const L = P.l[i]; const FLinearColor Peito(L->pos.x * 100, L->pos.z * 100, (L->pos.y + L->cfg.altura * 0.6) * 100); for (UMaterialInstanceDynamic* M : MatsSomem) if (M) M->SetVectorParameterValue(i ? TEXT("Some1") : TEXT("Some0"), Peito); }
}

/** o que está à vista: a ilha ou a praça. O planeta destruído é o mesmo para as duas */
void ADKArena::Aparecer()
{
	const bool bCidade = NaPraca(), bIlha = !bCidade; auto Poe = [](USceneComponent* X, bool b) { if (X && X->IsVisible() != b) X->SetVisibility(b); };
	for (UStaticMeshComponent* X : { Chao.Get(), Mar.Get(), Montanhas.Get() }) Poe(X, bIlha); Poe(Capim, bIlha && !bFim && !bArraso); Poe(ChaoPraca, bCidade); for (int32 i = 0; i < Predios.Num(); i++) { Poe(Predios[i], bCidade && Vistos[i].Queda < 1.1f && !Vistos[i].bTrocado && !Vistos[i].bSemPredio); Poe(Montes[i], bCidade && Vistos[i].Subiu > 0.f && !Vistos[i].bSemMonte); } for (int32 i = 0; i < Cidade.Num(); i++) { Poe(Cidade[i], bCidade && !(i == 2 && ArvoreCheia) && !(i == 0 && EntornoRua && EntornoRua->GetStaticMesh()) && !(bArraso && i > 1)); if (const bool b = (i == 2 && DKQualidade::Atual() > 0) || (i == 1 && DKQualidade::Atual() > (DKQualidade::Leve() ? 2 : 0)); Cidade[i]->CastShadow != b) Cidade[i]->SetCastShadow(b); } /* 0 cidade ao longe, 1 rua, 2 árvores de reserva, 3 guarda-corpo: na qualidade baixa só os prédios fazem sombra; na placa integrada, a rua só faz na épica e são duas faixas de sombra, porque cada faixa redesenha tudo */ if (const int32 Faixas = DKQualidade::Leve() && bCidade && DKQualidade::Atual() < 3 ? 2 : FaixasDeFabrica; Sol->DynamicShadowCascades != Faixas) Sol->SetDynamicShadowCascades(Faixas); if (const float L = bCidade ? 45.f : 14.f; Sol->ContactShadowLength != L) { Sol->ContactShadowLength = L; Sol->MarkRenderStateDirty(); } /* na cidade, a sombra de contato desenha cada beirada de janela e de laje */ for (int32 i = 0; i < Postes.Num(); i++) if (UPointLightComponent* L = Postes[i]) Poe(L, !bArraso && (i < 4 || i == 12 || DKQualidade::Atual() > 0) && bCidade && !Agora.bAstro && !Agora.bOrbita && !bPalco);
	if (ArvoreCheia) { const int32 Q = DKQualidade::Atual(); const bool bLeve = ArvoreLeve && (Q < 1 || DKQualidade::Leve()); Poe(ArvoreCheia, bCidade && !bLeve && !bArraso); Poe(ArvoreLeve, bCidade && bLeve && !bArraso); for (UPrimitiveComponent* X : { static_cast<UPrimitiveComponent*>(ArvoreCheia.Get()), static_cast<UPrimitiveComponent*>(ArvoreLeve.Get()) }) if (const bool b = Q > (DKQualidade::Leve() ? 1 : 0); X && X->CastShadow != b) X->SetCastShadow(b); }
	const bool bFeixe = DKQualidade::Atual() > 1 && !DKQualidade::Leve() && bCidade && !Agora.bAstro && !Agora.bOrbita && !bPalco && !bArraso; for (int32 i = 0; i < Fachos.Num(); i++) if (Fachos[i]->IsVisible() != bFeixe) { Fachos[i]->SetVisibility(bFeixe); if (Pisca[i] <= 0.f) Postes[i]->SetIntensity(ForcaPoste[i] * (bFeixe ? 0.55f : 1.f)); } if (!bFeixe) for (USpotLightComponent* F : Farois) Poe(F, false);
	for (USpotLightComponent* F : Fachos) if (const bool b = DKQualidade::Atual() > 2; F->bCastVolumetricShadow != b) { F->bCastVolumetricShadow = b; F->MarkRenderStateDirty(); } // a sombra dentro do feixe é cara: só na épica
	Poe(EntornoRua, bCidade); for (int32 i = 0; i < EntornoPerto.Num(); i++) { Poe(EntornoPerto[i], bCidade && EntornoEm[i]); Poe(EntornoLonge[i], bCidade && !EntornoEm[i]); if (const bool b = DKQualidade::Atual() > 1 && !DKQualidade::Leve(); EntornoPerto[i]->CastShadow != b) EntornoPerto[i]->SetCastShadow(b); } /* com o entorno, Cidade[0], que era só vista, fica guardada */
	PorBruma(); bLonge = bCidade && !Agora.bAstro && !Agora.bOrbita; if (const bool b = DKQualidade::Atual() < 1; b != bLongeLeve) { bLongeLeve = b; for (int32 i = 0; i < FMath::Min(Horizonte.Num(), 8); i++) if (UStaticMesh* F = DK::Forma(*FString::Printf(TEXT("SM_Horizonte_%s%d"), b ? TEXT("L_") : TEXT(""), i))) Horizonte[i]->SetStaticMesh(F); } /* na baixa, o chão e as luzes mais leves; os prédios, do 8 em diante, são os mesmos */ for (UStaticMeshComponent* X : Horizonte) Poe(X, bLonge); ArDeLonge();
}
/** o tamanho do céu e a névoa: com a cidade ao longe, o céu fica além dela e o ar é ralo. O volume perto da câmera (AlcanceNevoa) não muda, porque a escala dele compensa */
void ADKArena::ArDeLonge()
{
	const float Dens = bFim ? 0.020f : bLonge ? DensLonge : DensNevoa; Nevoa->SetFogDensity(Dens); Nevoa->SetFogCutoffDistance(bLonge ? 1500000.f : 86000.f); Nevoa->SetVolumetricFogExtinctionScale(bLonge ? 0.1f * DensNevoa / DensLonge : 0.1f);
	if (const FVector T(bLonge ? 36000.0 : 1800.0); !Ceu->GetComponentScale().Equals(T)) Ceu->SetWorldScale3D(T);
}
FVector ADKArena::LugarDaBruma() const { const FVector P = ChaoPraca->GetRelativeLocation(); return LugarBruma + (MatBruma && MatBruma == BrumaPraca ? FVector(P.X, P.Y, 0) : FVector::ZeroVector); }
/** cada arena tem a sua névoa com volume; o planeta destruído usa a da ilha */
void ADKArena::PorBruma()
{
	UMaterialInstanceDynamic* const M = NaPraca() && BrumaPraca ? BrumaPraca : BrumaIlha; if (!M || M == MatBruma) return; MatBruma = M; Bruma->SetMaterial(0, M);
	if (!bFim) Bruma->SetRelativeLocation(LugarDaBruma()); Acender(true);
}
void ADKArena::Abalar(const FVector& Onde, float Forca)
{
	if (!NaPraca()) return; for (int32 i = 0; i < Postes.Num(); i++) if (const float D = FVector::Dist2D(Postes[i]->GetComponentLocation(), Onde); D < 2200.f + 2600.f * Forca) Pisca[i] = FMath::Max(Pisca[i], (0.25f + 0.6f * Forca) * FMath::FRandRange(0.6f, 1.2f)); if (Forca > 0.8f) TApagao = FMath::Max(TApagao, 0.3f * Forca);
}
void ADKArena::Poeirar(const FVector& Onde, float Forca)
{
	if (!NaPraca() || DKQualidade::Atual() < 2) return; int32 k = 0; for (int32 i = 0; i < 4; i++) { if (Poeiras[i].W > 0.05f && FVector3f::Dist(FVector3f(Poeiras[i]), FVector3f(Onde / 100)) < 5.f) { k = i; break; } if (Poeiras[i].W < Poeiras[k].W) k = i; } // sem a névoa com volume não há o que encher
	const FVector P = Onde / 100; Poeiras[k] = FVector4f(P.X, P.Y, FMath::Max(P.Z, 1.0), FMath::Clamp(FMath::Max(Poeiras[k].W, Forca), 0.f, 1.f)); bPoeira = true;
}
/** as luzes que falham depois de uma pancada, e o pó que assenta */
void ADKArena::Falhar(float Dt)
{
	const float T = GetWorld()->GetTimeSeconds(); for (int32 i = 0; i < Pisca.Num(); i++) if (Pisca[i] > 0.f)
	{
		Pisca[i] -= Dt; const bool bAceso = Pisca[i] <= 0.f || FMath::PerlinNoise1D(T * 17.f + i * 31.7f) > -0.08f; const float K = bAceso ? 1.f : 0.06f, B = Fachos.IsValidIndex(i) && Fachos[i]->IsVisible() ? 0.55f : 1.f, Baixo = 1.f - 0.72f * Retrato; Postes[i]->SetIntensity(ForcaPoste[i] * K * B * Baixo); if (Fachos.IsValidIndex(i)) Fachos[i]->SetIntensity(ForcaFacho * K * Baixo);
	}
	if (TApagao > 0.f || bApagao) { TApagao -= Dt; bApagao = TApagao > 0.f; if (const float A = bApagao && FMath::PerlinNoise1D(T * 13.f) < 0.05f ? 0.75f : 0.f; A != Apagao) { Apagao = A; for (const TArray<TObjectPtr<UMaterialInstanceDynamic>>* L : { &MatsPredio, &MatsQuebra }) for (UMaterialInstanceDynamic* M : *L) if (M) M->SetScalarParameterValue("Apagao", A); } }
	if (!bPoeira || !BrumaPraca) return; static const FName Nomes[] = { "Poeira0", "Poeira1", "Poeira2", "Poeira3" }; bPoeira = false;
	for (int32 i = 0; i < 4; i++) { FVector4f& Q = Poeiras[i]; if (Q.W > 0.f) { Q.W *= FMath::Exp(-Dt / 3.4f); if (Q.W < 0.02f) Q.W = 0.f; bPoeira |= Q.W > 0.f; } BrumaPraca->SetVectorParameterValue(Nomes[i], FLinearColor(Q.X, Q.Y, Q.Z, Q.W)); }
}
/** o poste fica quase em cima de quem luta: no close a luz laranja desce de raspão pela testa e pelas bochechas e cada ruga vira uma faixa. Na cena ele baixa, e quem ilumina o rosto é ADKLutador::Ascensao */
void ADKArena::Retratar(float Quer, float Dt)
{
	const float Antes = Retrato; Retrato += (Quer - Retrato) * (1.f - FMath::Exp(-(Quer > Retrato ? 16.f : 3.f) * Dt)); if (FMath::Abs(Quer - Retrato) < 0.01f) Retrato = Quer; Agora.Retrato = Retrato; if (Retrato == Antes) return;
	for (int32 i = 0; i < Postes.Num(); i++) if (Pisca[i] <= 0.f) // os que estão falhando são de Falhar
	{
		const bool bFacho = Fachos.IsValidIndex(i); const float Baixo = 1.f - 0.72f * Retrato; Postes[i]->SetIntensity(ForcaPoste[i] * Baixo * (bFacho && Fachos[i]->IsVisible() ? 0.55f : 1.f)); if (bFacho) Fachos[i]->SetIntensity(ForcaFacho * Baixo);
	}
}
/** os carros inteiros mais perto de quem luta ganham luz de farol de verdade; os outros só o brilho da lente */
void ADKArena::AcenderFarois(const dk::Partida& P, const FVector& Foco, bool bAqui)
{
	const int32 Max = !bAqui || DKQualidade::Leve() || bPalco || DKQualidade::Atual() < 2 ? 0 : DKQualidade::Atual() > 2 ? 4 : 2; TArray<TPair<double, int32>> Perto; if (Max) for (int32 i = 0; i < static_cast<int32>(P.carros.size()); i++) if (const dk::Carro& Q = P.carros[i]; Q.dano < 1.4 && !Q.solto) if (const double D = FVector::Dist2D(DK::Lugar(Q.pos), Foco); D < 6500) Perto.Emplace(D, i);
	Perto.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	for (int32 k = 0; k < Farois.Num(); k++)
	{
		const bool bTem = k < Max && Perto.IsValidIndex(k); if (Farois[k]->IsVisible() != bTem) Farois[k]->SetVisibility(bTem); if (!bTem) continue; const dk::Carro& Q = P.carros[Perto[k].Value]; const FQuat G = GiroDo(Q);
		Farois[k]->SetWorldLocationAndRotation(DK::Lugar(Q.pos) + G.RotateVector(FVector(Q.meia().x * 100 + 6, 0, -Q.meia().y * 12)), G * FRotator(-5, 0, 0).Quaternion()); Farois[k]->SetIntensity(900.f * FMath::Clamp(1.f - (Perto[k].Key - 5000.f) / 1500.f, 0.f, 1.f)); // apaga aos poucos antes de passar para outro
	}
}
void ADKArena::Escolher(bool bNaPraca)
{
	if (bNaPraca == bPraca) return; bPraca = bNaPraca; for (UStaticMeshComponent* X : bPraca ? Pedras : PedrasPraca) X->SetVisibility(false); SomePedra.Reset(); Aparecer();
}

/** a pedra do Tengai Shinsei caiu. Na praça, os quarteirões em volta passam a vestir o material que desaba quando a onda chega neles, as luzes da rua se apagam e o trânsito some; na ilha, só o chão queima. Os 55 prédios que caem de verdade são de MostrarPredios */
void ADKArena::Arrasar(const dk::Partida& P, bool bPreparo)
{
	const auto& X = P.arraso; const bool bSim = X.ativo || bPreparo; if (bSim && bPraca && MatArraso) MatArraso->SetVectorParameterValue("Onda", FLinearColor(X.centro.x, X.centro.z, bPreparo ? 260.f : X.alcance, 0.f)); OndeArraso = DK::Lugar(X.centro);
	if (const bool b = bSim && !bPreparo && X.alcance >= 800; b != bAssentou) // a onda acabou: nada mais se mexe, e a sombra pode ficar guardada
	{
		bAssentou = b; auto Guarda = [b](UStaticMeshComponent* C) { if (C) { C->ShadowCacheInvalidationBehavior = b ? EShadowCacheInvalidationBehavior::Rigid : EShadowCacheInvalidationBehavior::Auto; C->MarkRenderStateDirty(); } };
		for (UStaticMeshComponent* C : EntornoPerto) Guarda(C); for (UStaticMeshComponent* C : EntornoLonge) Guarda(C); Guarda(EntornoRua); if (Cidade.IsValidIndex(1)) Guarda(Cidade[1]);
	}
	if (bSim == bArraso && bPraca == bArrasoPraca) return; bArraso = bSim; bArrasoPraca = bPraca; const bool bCidade = bArraso && bPraca && MatArraso;
	auto Veste = [&](UStaticMeshComponent* C, UMaterialInterface* Inteiro) { if (C && Inteiro) { C->SetMaterial(0, bCidade ? static_cast<UMaterialInterface*>(MatArraso.Get()) : Inteiro); } };
	for (int32 i = 0; i < EntornoPerto.Num(); i++) { UMaterialInterface* const M = MatsPredio.IsValidIndex(Predios.Num() + i) ? static_cast<UMaterialInterface*>(MatsPredio[Predios.Num() + i].Get()) : nullptr; Veste(EntornoPerto[i], M); Veste(EntornoLonge[i], M); }
	UMaterialInterface* const Comum = DK::Material(TEXT("M_Praca")); Veste(EntornoRua, Comum); if (Cidade.IsValidIndex(1)) Veste(Cidade[1], Comum);
	if (!bFim && DoFim.Num() > 2 && DeDia[2] && DoFim[2]) Chao->SetMaterial(0, bArraso && !bPraca ? DoFim[2].Get() : DeDia[2].Get());
	Aparecer();
}
void ADKArena::Fim(bool bSim)
{
	if (bSim == bFim || DoFim.Num() < 4) return; bFim = bSim; UStaticMeshComponent* const Quem[4] = { Ceu, Mar, Chao, Montanhas };
	for (int32 i = 0; i < 4; i++) if (DeDia[i] && DoFim[i]) Quem[i]->SetMaterial(0, bFim ? DoFim[i].Get() : !i && MatCeu ? static_cast<UMaterialInterface*>(MatCeu.Get()) : DeDia[i].Get()); // o céu volta para o da arena, não para o da ilha
	Aparecer(); if (bFim) ReflexoMar->SetVisibility(false); // quem o traz de volta é Luz
	 for (UStaticMeshComponent* X : Pedacos) X->SetVisibility(bFim); // lava não espelha
	// o ar de longe fica ralo, para o espaço aparecer; a fumaça com volume sobe a 74 m; e a lava e o plasma estouram mais na câmera
	Nevoa->SetVolumetricFogDistance(bFim ? 16000.f : AlcanceNevoa); Bruma->SetRelativeLocation(bFim ? FVector(0, 0, 3400) : LugarDaBruma()); Bruma->SetRelativeScale3D(bFim ? FVector(280, 280, 80) : TamBruma);
	if (MatBruma) BrumaIlha->SetScalarParameterValue("Fim", bFim ? 1.f : 0.f); Imagem->Settings.BloomIntensity = bFim ? 1.25f : Clarao; Imagem->Settings.BloomThreshold = bFim ? 0.95f : LimiarClarao;
}

void ADKArena::Reiniciar() { TApagao = 0.f; for (float& X : Pisca) X = FMath::Min(X, 0.01f); for (FVector4f& Q : Poeiras) Q.W = 0.f; bPoeira = true; Molhado = 0.f; if (MatChao) MatChao->SetScalarParameterValue("Molhado", 0.f); if (MatChaoPraca) MatChaoPraca->SetScalarParameterValue("Molhado", 0.f); Agora = FEstado(); Acender(true); }

/** a pancada afunda e racha o chão; quem o quebra é ADKRuina. Força negativa: também queima */
void ADKArena::Marcar(const FVector& Onde, float Raio, const FLinearColor& Cor)
{
	if (Raio < 0.4f || Onde.Z > 350.0 || FMath::Abs(Onde.X) > 15600.0 || FMath::Abs(Onde.Y) > 15600.0) return; const FVector4f M(Onde.X / 100, Onde.Y / 100, FMath::Min(Raio, 9.f) * 1.05f, FMath::Clamp(Raio / 2.6f, 0.35f, 1.5f) * (Cor.R < 0.035f ? -1.f : 1.f));
	for (const FVector4f& Q : NovasMarcas) if (FVector2f(Q.X - M.X, Q.Y - M.Y).Size() < 0.3f * M.Z) return; if (NovasMarcas.Num() < 64) NovasMarcas.Add(M); // no mesmo lugar e no mesmo instante, uma basta
}

void ADKArena::Atualizar(const dk::Partida& P, TArrayView<const FVista> Vistas, const FDKVisao& Visao)
{
	if (const UWorld* W = GetWorld())
	{
		DKVento::Atualizar(W->GetTimeSeconds(), Agora.Escuro);
		const FVector3f V = DKVento::Vetor(); const float F = DKVento::Forca(); const FLinearColor ParamVento(V.X, V.Y, V.Z, F);
		if (MatCapim) MatCapim->SetVectorParameterValue("Vento", ParamVento);
		SomePedaco.SetNumZeroed(Pedacos.Num());
		if (bFim) for (int32 i = 0; i < Pedacos.Num(); i++) // sem peso: sobem, descem e giram devagar, cada um no seu tempo
		{
			const double t = W->GetTimeSeconds(), Alto = LugarPedaco[i].GetLocation().Z; const FQuat Gira(FVector(FMath::Sin(i * 2.4), FMath::Cos(i * 1.7), 0.6).GetSafeNormal(), t * (0.010 + 0.006 * (i % 5)) * (i % 2 ? 1.0 : -1.0));
			Pedacos[i]->SetRelativeLocationAndRotation(LugarPedaco[i].GetLocation() + FVector(0, 0, Alto * 0.035 * FMath::Sin(t * (0.16 + 0.03 * (i % 7)) + i * 1.9)), Gira * LugarPedaco[i].GetRotation());
			const bool bVe = !Visao.Some(SomePedaco[i], Visao.Tampa(Pedacos[i]->Bounds.Origin / 100.0, Pedacos[i]->Bounds.SphereRadius / 100.0)); if (Pedacos[i]->IsVisible() != bVe) Pedacos[i]->SetVisibility(bVe);
		}
	}
	const bool bDuas = Vistas.Num() > 1; const FVector Foco = bDuas ? (Vistas[0].Foco + Vistas[1].Foco) / 2 : Vistas[0].Foco;
	if (Nevoa->IsVisible()) Ceu->SetWorldLocation(FVector(Foco.X, Foco.Y, 0));
	if (P.praca) Desimpedir(P); Falhar(FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f)); MostrarCarros(P, Foco, Vistas); MostrarPredios(P, NaPraca()); MostrarEntorno(Vistas, NaPraca()); if (P.praca && !bFim && NaPraca() && BrumaPraca && MatBruma == BrumaPraca && P.temEntorno()) if (const FVector B(Foco.X, Foco.Y, LugarBruma.Z); FVector::DistSquared2D(B, Bruma->GetRelativeLocation()) > FMath::Square(300.0)) { Bruma->SetRelativeLocation(B); BrumaPraca->SetVectorParameterValue("Praca", FLinearColor(B.X / 100, B.Y / 100, 50.5f, 0.f)); } /* a neblina vai com a luta */ TArray<TObjectPtr<UStaticMeshComponent>>& As = P.praca ? PedrasPraca : Pedras; const int32 Nq = FMath::Min(As.Num(), static_cast<int32>(P.pedras.size())); if (Trocas.Num() < Nq) Trocas.SetNum(Nq); SomePedra.SetNumZeroed(Nq);
	if (P.praca == bPraca) for (int32 i = 0; i < Nq; i++) // no preparo o cenário mostrado pode ser o outro
	{
		UPrimitiveComponent* const T2 = Trocas[i]; const dk::Pedra& Q = P.pedras[i]; bool bVe = Q.viva;
		if (bVe)
		{
			const FVector2D M(Q.x * 100, Q.z * 100); bVe = !Visao.Some(SomePedra[i], Visao.TampaPedra(Q) || (P.cena && P.cena->tampa(Q))); // só nas cenas, em que a câmera tem lugar marcado, o que fica na frente dela some; na luta é a câmera que desvia (FDKCamera)
			if (const FVector L = As[i]->GetRelativeLocation(); FVector2D::Distance(FVector2D(L), M) > 0.1) As[i]->SetRelativeLocation(FVector(M, L.Z)); // as cenas trocam pedras de lugar
		}
		if (As[i]->IsVisible() != (bVe && !T2)) As[i]->SetVisibility(bVe && !T2);
		if (T2 && T2->IsVisible() != bVe) T2->SetVisibility(bVe);
	}
}

float ADKArena::MonteDe(int32 i, float X, float Y) const { const dk::Dados* D = DK::Dados(); return D && Vistos.IsValidIndex(i) ? float(D->predios[i].monte(X, Y, Vistos[i].Sorte)) : 0.f; }
float ADKArena::Monte(float X, float Y) const
{
	const dk::Dados* D = DK::Dados(); float H = 0.f; if (D) for (int32 i = 0; i < Vistos.Num(); i++) if (Vistos[i].Subiu > 0.f) H = FMath::Max(H, float(D->predios[i].monte(X, Y, Vistos[i].Sorte)) * Vistos[i].Subiu); return H;
}
/** a malha do entulho, com o mesmo relevo em que se pisa */
void ADKArena::FazerMonte(int32 i)
{
	const dk::Predio& Q = DK::Dados()->predios[i]; UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->bAffectDistanceFieldLighting = false; C->SetRelativeLocation(FVector(Q.x, Q.z, 0) * 100); C->SetVisibility(false); C->RegisterComponent(); Montes[i] = C;
	const float Lado = Q.raio + dk::Predio::BEIRA + 1.f, Passo = FMath::Clamp(Lado / 34.f, 0.6f, 1.6f); const int32 N = FMath::CeilToInt32(Lado * 2 / Passo) + 1; TArray<float> H; H.SetNum(N * N); auto L = [&](int32 k) { return k * Passo - Lado; };
	for (int32 y = 0; y < N; y++) for (int32 x = 0; x < N; x++) H[y * N + x] = Q.monte(Q.x + L(x), Q.z + L(y), Vistos[i].Sorte);
	TArray<FVector> P, F; TArray<int32> T, Id; Id.Init(-1, N * N); auto Em = [&](int32 x, int32 y) { return H[FMath::Clamp(y, 0, N - 1) * N + FMath::Clamp(x, 0, N - 1)]; };
	auto Ponto = [&](int32 x, int32 y) { int32& K = Id[y * N + x]; if (K < 0) { K = P.Add(FVector(L(x), L(y), Em(x, y) > 0.f ? Em(x, y) : -0.3) * 100); F.Add(FVector(Em(x - 1, y) - Em(x + 1, y), Em(x, y - 1) - Em(x, y + 1), 2 * Passo).GetSafeNormal()); } return K; };
	for (int32 y = 0; y + 1 < N; y++) for (int32 x = 0; x + 1 < N; x++)
	{
		if (Em(x, y) + Em(x + 1, y) + Em(x, y + 1) + Em(x + 1, y + 1) <= 0.f) continue; const int32 A = Ponto(x, y), B = Ponto(x + 1, y), D = Ponto(x, y + 1), E = Ponto(x + 1, y + 1); T.Append({ A, D, B, B, D, E });
	}
	C->CreateMeshSection_LinearColor(0, P, T, F, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false); if (UMaterialInterface* M = DK::Material(TEXT("M_Monte_Praca"))) C->SetMaterial(0, M); else Faltando++;
}
/** o que as regras dizem de cada prédio: rachado, tombando para o lado em que a base foi comida, ou já entulho */
void ADKArena::Trocar(int32 i, bool bQuebrado) { if (!Predios.IsValidIndex(i)) return; Vistos[i].bTrocado = bQuebrado; if (bQuebrado) { Predios[i]->SetAffectIndirectLightingWhileHidden(true); Predios[i]->SetVisibility(false); } }
FTransform ADKArena::OndeEsta(int32 i) const { return Predios.IsValidIndex(i) ? Predios[i]->GetRelativeTransform() : FTransform::Identity; }

/** de que quarteirões se veem os detalhes: os que estão perto de alguma câmera. A folga na volta impede que o modelo fique trocando na divisa */
void ADKArena::MostrarEntorno(TArrayView<const FVista> Vistas, bool bAqui)
{
	static constexpr double Alcance[] = { 0.0, 7000.0, 14000.0, 20000.0 }; const double Ate = Alcance[FMath::Clamp(DKQualidade::Atual(), 0, 3)] * (DKQualidade::Leve() ? 0.4 : 1.0); const dk::Dados* D = DK::Dados(); if (!D || !bAqui) return;
	for (int32 i = 0; i < EntornoPerto.Num() && i < static_cast<int32>(D->entorno.quarteiroes.size()); i++)
	{
		const dk::Dados::Entorno::Quarteirao& Q = D->entorno.quarteiroes[i]; double Falta = 1e9; for (const FVista& V : Vistas) { const double L = FMath::Max(0.0, FVector2D::Distance(FVector2D(V.Camera), FVector2D(Q.x, Q.z) * 100) - Q.raio * 100), H = FMath::Max(0.0, V.Camera.Z - Q.alto * 100); Falta = FMath::Min(Falta, FMath::Sqrt(L * L + H * H)); }
		const bool b = Ate > 0 && Falta < Ate + (EntornoEm[i] ? 1500.0 : 0.0); EntornoEm[i] = b; if (EntornoPerto[i]->IsVisible() != b) EntornoPerto[i]->SetVisibility(b); if (EntornoLonge[i]->IsVisible() == b) EntornoLonge[i]->SetVisibility(!b);
	}
}
void ADKArena::AbrirVista(const FDKVisao& Visao)
{
	const dk::Dados* D = DK::Dados(); if (!D) return; const bool bVale = Visao.bForte && NaPraca();
	for (int32 i = 0; i < Vistos.Num() && i < static_cast<int32>(D->predios.size()); i++)
	{
		FPredioVisto& V = Vistos[i]; if (!bVale) { V.bSemPredio = V.bSemMonte = false; continue; } const dk::Predio& Q = D->predios[i]; const double Folga = Q.raio + dk::Predio::BEIRA; bool bPerto = false;
		for (const FDKVisao::FGente& G : Visao.Gente) bPerto |= FMath::PointDistToSegment(FVector(Q.x, Q.z, 0), FVector(Visao.De.X, Visao.De.Y, 0), FVector(G.Meio.X, G.Meio.Y, 0)) < Folga;
		const double Alto = Q.alto * (1 - FMath::Square(FMath::Clamp(V.Queda, 0.f, 1.f)));
		V.bSemPredio = Visao.Some(V.SomePredio, bPerto && !V.bTrocado && V.Queda < 1.1f && Visao.Cruza([&](const FVector& P) { return P.Z < Alto && Q.fora(P.X, P.Y) < 0.1; }, true));
		V.bSemMonte = Visao.Some(V.SomeMonte, bPerto && V.Subiu > 0.f && Visao.Cruza([&](const FVector& P) { const double H = Q.monte(P.X, P.Y, V.Sorte) * V.Subiu; return H > 0.2 && P.Z < H + 0.15; }, false));
	}
}
bool ADKArena::SemMonte(double X, double Y) const
{
	const dk::Dados* D = DK::Dados(); if (D) for (int32 i = 0; i < Vistos.Num(); i++) if (Vistos[i].bSemMonte && D->predios[i].monte(X, Y, Vistos[i].Sorte) > 0.2) return true; return false;
}
void ADKArena::MostrarPredios(const dk::Partida& P, bool bAqui)
{
	const dk::Dados* D = DK::Dados(); if (!D) return; if (P.praca && MuroVisto != P.muroVersao) { MuroVisto = P.muroVersao; Muro = P.muro; } const float Agora_ = GetWorld()->GetTimeSeconds(); bool bFez = false;
	for (int32 i = 0; i < Predios.Num(); i++)
	{
		static const dk::Partida::PredioVivo Inteiro; const dk::Partida::PredioVivo& E = i < static_cast<int32>(P.predios.size()) ? P.predios[i] : Inteiro; const dk::Predio& Q = D->predios[i]; FPredioVisto& V = Vistos[i]; const float T = Q.dura(), Queda = E.tCai < 0 ? -1.f : FMath::Min(E.tCai / T, 1.2), Subiu = E.tCai < 0 ? 0.f : P.subiuMonte(i); UStaticMeshComponent* X = Predios[i];
		if (V.Sorte != E.sorte) { V.Sorte = E.sorte; if (Montes[i]) { Montes[i]->DestroyComponent(); Montes[i] = nullptr; } } // luta nova: o entulho dela é outro
		if (const float R = FMath::Clamp(E.dano / Q.aguenta(), 0.0, 1.0); FMath::Abs(R - V.Ruina) > 0.004f || (R == 0.f && V.Ruina != 0.f)) { V.Ruina = R; if (MatsPredio[i]) MatsPredio[i]->SetScalarParameterValue("Ruina", R); if (MatsQuebra.IsValidIndex(i) && MatsQuebra[i]) MatsQuebra[i]->SetScalarParameterValue("Ruina", R); }
		if (Queda != V.Queda)
		{
			V.Queda = Queda; const FVector Pe = FVector(Q.x, Q.z, 0) * 100; if (Queda < 0.f) X->SetRelativeLocationAndRotation(Pe, FQuat::Identity);
			else // primeiro treme e estala, depois a base some por baixo e ele desce inteiro, cada vez mais inclinado
			{
				const float Seg = E.tCai, Cai = FMath::Max(0.f, Seg - 0.55f), Desce = FMath::Min(Q.alto + 4.0, 4.5 * Cai * Cai * (1 + 0.15 * Cai)), Treme = 0.05f * FMath::Min(1.f, Seg * 3); const FVector Lado(E.lado.x, E.lado.z, 0); const float Vira = FMath::DegreesToRadians(FMath::Min(13.0, 5 + Q.alto * 0.09) * (0.75 + 0.45 * FMath::Frac(E.sorte * 0.731))) * FMath::Square(FMath::Clamp(Seg / T, 0.f, 1.f));
				X->SetRelativeLocationAndRotation(Pe + FVector(FMath::PerlinNoise1D(Agora_ * 19 + i) * Treme, FMath::PerlinNoise1D(Agora_ * 23 + i + 50) * Treme, -Desce) * 100, FQuat(FVector::CrossProduct(FVector::UpVector, Lado).GetSafeNormal(1e-6, FVector(1, 0, 0)), Vira));
			}
		}
		const bool bVe = bAqui && Queda < 1.1f && !V.bTrocado && !V.bSemPredio, bLuz = V.bTrocado && Queda < 1.1f; if (X->IsVisible() != bVe) X->SetVisibility(bVe); if (static_cast<bool>(X->bAffectIndirectLightingWhileHidden) != bLuz) X->SetAffectIndirectLightingWhileHidden(bLuz);
		V.Subiu = Subiu; if (Subiu > 0.f && !Montes[i] && !bFez) { bFez = true; FazerMonte(i); } /* um por quadro: no Fim do Mundo a cidade inteira cai junta */ UProceduralMeshComponent* C = Montes[i]; if (!C) continue; const bool bMonte = bAqui && Subiu > 0.f && !V.bSemMonte; if (C->IsVisible() != bMonte) C->SetVisibility(bMonte); if (bMonte && C->GetRelativeScale3D().Z != Subiu) C->SetRelativeScale3D(FVector(1, 1, FMath::Max(0.02f, Subiu)));
	}
}

/** onde ficam as rodas de cada tipo, em metros, contadas do meio do carro (Ferramentas/arena/carros_reais.py) */
struct FMedida { float Frente, Tras, Raio; }; static const FMedida Medidas[] = { { 1.097f, -1.337f, 0.281f }, { 1.329f, -1.292f, 0.313f }, { 1.330f, -1.342f, 0.364f }, { 3.171f, -2.373f, 0.531f }, { 1.094f, -1.274f, 0.300f }, { 1.107f, -1.116f, 0.306f } };
/** a tinta e as medidas do carro, no material dele e no das peças que voam */
void ADKArena::Vestir(UMaterialInstanceDynamic* M, const dk::Carro& Q) const
{
	const dk::V H = Q.meia() * (1 / dk::Carro::ESCALA); const FMedida& E = Medidas[Q.tipo]; /* o material conta tudo no tamanho de fábrica do modelo: quem aumenta é a peça na tela */ if (UTexture* F = FotosCarro.IsValidIndex(Q.tipo) ? FotosCarro[Q.tipo].Get() : nullptr) M->SetTextureParameterValue("tA", F);
	M->SetVectorParameterValue("Pintura", ADKTransito::Tinta(Q.tipo, Q.cor)); M->SetVectorParameterValue("Dim", FLinearColor(H.x, H.y * 2, H.z, E.Raio)); M->SetVectorParameterValue("Eixo", FLinearColor(E.Frente, E.Tras, Q.tipo == 3 ? 1.f : 0.f));
}
static void Estragar(UMaterialInstanceDynamic* M, const dk::Carro& Q)
{
	static const FName Nomes[] = { "Mossa0", "Mossa1", "Mossa2", "Mossa3", "Mossa4", "Mossa5", "Mossa6", "Mossa7" }; constexpr double E = 1 / dk::Carro::ESCALA; for (int32 i = 0; i < 8; i++) M->SetVectorParameterValue(Nomes[i], FLinearColor(Q.mossa[i].p.x * E, Q.mossa[i].p.y * E, Q.mossa[i].p.z * E, Q.mossa[i].f));
	M->SetVectorParameterValue("Esmaga0", FLinearColor(Q.esmaga[0], Q.esmaga[1], Q.esmaga[2], 0.f)); M->SetVectorParameterValue("Esmaga1", FLinearColor(Q.esmaga[3], Q.esmaga[4], 0.f, 0.f));
	M->SetScalarParameterValue("Amassado", FMath::Clamp(Q.dano / 1.8, 0.0, 1.0)); M->SetScalarParameterValue("Vidro", Q.vidro); M->SetScalarParameterValue("Queimado", Q.queimado); M->SetScalarParameterValue("Brasa", Q.tSolto > 9.0 ? 0.0 : FMath::Exp(-Q.tSolto / 2.0)); // em poucos segundos sobra só o carvão
}
static FQuat GiroDo(const dk::Carro& Q) { return FQuat(-Q.q[0], -Q.q[2], -Q.q[1], Q.q[3]).GetNormalized(); } // trocar a altura de lugar espelha o mundo: o giro inverte

/** a peça sai do lugar dela no carro, com a velocidade dele e um tranco para fora */
void ADKArena::Soltar(const dk::Carro& Q, int32 Peca)
{
	if (Q.tipo == 3 && Peca < 6) return; const int32 Max = DKQualidade::Atual() > 2 ? 22 : DKQualidade::Atual() ? 12 : 6; const int32 i = VezPeca++ % Max;
	while (PecasCarro.Num() <= i) { UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetMobility(EComponentMobility::Movable); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetBoundsScale(1.3f); X->SetRelativeScale3D(FVector(dk::Carro::ESCALA)); X->RegisterComponent(); PecasCarro.Add(X); Soltas.AddDefaulted(); }
	UStaticMeshComponent* X = PecasCarro[i]; X->SetStaticMesh(ModelosCarro.IsValidIndex(Q.tipo) ? ModelosCarro[Q.tipo].Get() : nullptr); UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(X->GetMaterial(0)); if (!M) { X->SetMaterial(0, DK::Material(TEXT("M_Carro"))); M = X->CreateDynamicMaterialInstance(0); } if (!M) return;
	Vestir(M, Q); Estragar(M, Q); M->SetScalarParameterValue("So", Peca); M->SetScalarParameterValue("Farol", 0.f);
	const dk::V& H = Q.meia(); const float hl = H.x, hy = H.y, hz = H.z, Lado = Peca % 2 ? -1.f : 1.f; constexpr float Esc = dk::Carro::ESCALA; const FMedida E = { Medidas[Q.tipo].Frente * Esc, Medidas[Q.tipo].Tras * Esc, Medidas[Q.tipo].Raio * Esc }; FPecaSolta& S = Soltas[i]; S = FPecaSolta(); FVector Fora;
	if (Peca == 0) { S.Meio = FVector(hl * 0.74f, 0, hy * 0.25f); Fora = FVector(0.2f, 0, 1); } else if (Peca == 1) { S.Meio = FVector(-hl * 0.88f, 0, hy * 0.35f); Fora = FVector(-0.5f, 0, 1); }
	else if (Peca < 6) { S.Meio = FVector(hl * (Peca < 4 ? 0.15f : -0.33f), Lado * hz * 0.95f, -hy * 0.15f); Fora = FVector(0, Lado, 0.4f); S.Chapa = FVector::RightVector; }
	else if (Peca < 8) { S.Meio = FVector(hl * (Peca == 6 ? 0.96f : -0.96f), 0, -hy * 0.5f); Fora = FVector(Peca == 6 ? 1 : -1, 0, 0.3f); S.Chapa = FVector::ForwardVector; S.Baixo = 12.f; }
	else { S.Meio = FVector(Peca < 10 ? E.Frente : E.Tras, Lado * hz * 0.90f, E.Raio - hy); Fora = FVector(0, Lado, 0.7f); S.Chapa = FVector::RightVector; S.Baixo = 11.f; }
	S.Meio *= 100; S.Baixo *= Esc; S.Rot = GiroDo(Q); S.Pos = DK::Lugar(Q.pos) + S.Rot.RotateVector(S.Meio); S.Vel = DK::Dir(Q.vel) * 100 * 0.8f + S.Rot.RotateVector(Fora) * FMath::FRandRange(250.f, 620.f) + FVector(0, 0, FMath::FRandRange(100.f, 380.f)); S.Gira = FMath::VRand() * FMath::FRandRange(3.f, 9.f); S.T = 0.f; X->SetVisibility(true);
	if (Q.queimado > 0) { S.bFogo = true; S.Vel = S.Vel * 1.7f + FVector(FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(-300.f, 300.f), FMath::FRandRange(250.f, 700.f)); S.Gira *= 1.6f; } // o tanque estourou: voa longe e em chamas
}
void ADKArena::VoarPecas(const dk::Partida& P, bool bAqui)
{
	const float Dt = FMath::Clamp(P.t - TPecas, 0.0, 0.05); if (P.t < TPecas) for (FPecaSolta& S : Soltas) S.T = -1.f; TPecas = P.t;
	for (int32 i = 0; i < Soltas.Num(); i++)
	{
		FPecaSolta& S = Soltas[i]; UStaticMeshComponent* X = PecasCarro[i]; if (S.T < 0 || !bAqui) { if (X->IsVisible()) X->SetVisibility(false); continue; }
		S.T += Dt; if (S.T > 18.f) { S.T = -1.f; continue; } S.Vel.Z -= 1600 * Dt; S.Pos += S.Vel * Dt; const float Ang = S.Gira.Size() * Dt; if (Ang > 1e-4f) S.Rot = (FQuat(S.Gira.GetSafeNormal(), Ang) * S.Rot).GetNormalized();
		if (Parede(S.Pos.X / 100, S.Pos.Y / 100) < 0.2f) { const FVector F(SaiDaParede(S.Pos.X / 100, S.Pos.Y / 100)); const float C = S.Vel | F; if (C < 0) S.Vel -= F * C * 1.4f; S.Pos += F * 10; }
		if (S.Pos.Z < S.Baixo) // no chão: quica, raspa e deita
		{
			S.Pos.Z = S.Baixo; if (S.Vel.Z < -120) { S.Vel.Z *= -0.32f; S.Gira = S.Gira * 0.6f + FMath::VRand() * 1.5f; } else S.Vel.Z = 0; const float Freia = FMath::Exp(-Dt * 2.6f); S.Vel.X *= Freia; S.Vel.Y *= Freia; S.Gira *= FMath::Exp(-Dt * 6);
			const FVector N = S.Rot.RotateVector(S.Chapa); S.Rot = (FQuat::Slerp(FQuat::Identity, FQuat::FindBetweenNormals(N, FVector(0, 0, N.Z < 0 ? -1 : 1)), 1 - FMath::Exp(-Dt * 7)) * S.Rot).GetNormalized();
		}
		if (S.bFogo && S.T < 2.6f && Efeitos && FMath::FRand() < Dt * (DKQualidade::Atual() ? 20.f : 7.f)) Efeitos->Labareda(FVector3f(S.Pos / 100), 0.24f, FVector3f(S.Vel / 100), 1); // deixa um rastro de fogo e fumaça
		if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(X->GetMaterial(0))) M->SetScalarParameterValue("Brasa", S.T > 9.f ? 0.f : FMath::Exp(-S.T / 2.f)); // a peça solta esfria como o carro
		X->SetWorldLocationAndRotation(S.Pos - S.Rot.RotateVector(S.Meio) - FVector(0, 0, FMath::Max(0.f, S.T - 16.f) * 20), S.Rot); if (!X->IsVisible()) X->SetVisibility(true);
	}
}

/** cada carro no lugar e no giro das regras, com as mossas, os vidros e a tinta dele */
void ADKArena::MostrarCarros(const dk::Partida& P, const FVector& Foco, TArrayView<const FVista> Vistas)
{
	const bool bAqui = P.praca == bPraca && NaPraca() && !P.cena && !Agora.bOrbita && !Agora.bAstro; if (Transito) { TArray<FVector, TInlineAllocator<2>> Cameras; for (const FVista& V : Vistas) Cameras.Add(V.Camera); Transito->Atualizar(P, bLonge && P.praca == bPraca && !bArraso, bAqui, Cameras); } /* antes dos de baixo: é ele que diz quais carros inteiros e longe desenha por aqui */ const int32 N = bAqui ? static_cast<int32>(P.carros.size()) : 0;
	for (int32 i = 0; i < FMath::Max(N, Carros.Num()); i++)
	{
		if (i >= N) { if (Carros[i]->IsVisible()) Carros[i]->SetVisibility(false); continue; }
		if (!Carros.IsValidIndex(i))
		{
			UStaticMeshComponent* X = NewObject<UStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetMobility(EComponentMobility::Movable); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetReceivesDecals(false); X->SetBoundsScale(1.3f); X->SetRelativeScale3D(FVector(dk::Carro::ESCALA)); X->RegisterComponent(); Carros.Add(X); QualCarro.Add(-1); FaltaVista.Add(0); CarroSujo.Add(false);
		}
		if (Transito && Transito->Cuida(i)) { if (Carros[i]->IsVisible()) Carros[i]->SetVisibility(false); FaltaVista[i] = 0; continue; }
		const dk::Carro& Q = P.carros[i]; UStaticMeshComponent* X = Carros[i]; const int32 Qual = Q.cor * 8 + Q.tipo; UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(X->GetMaterial(0));
		if (QualCarro[i] != Qual)
		{
			X->SetStaticMesh(ModelosCarro.IsValidIndex(Q.tipo) ? ModelosCarro[Q.tipo].Get() : nullptr); if (!M) { X->SetMaterial(0, DK::Material(TEXT("M_Carro"))); M = X->CreateDynamicMaterialInstance(0); } if (!M) continue; QualCarro[i] = Qual; FaltaVista[i] = 0; Vestir(M, Q);
		}
		if (const uint32 Novas = Q.falta & ~FaltaVista[i]) for (int32 k = 0; k < 12; k++) if (Novas >> k & 1) Soltar(Q, k); FaltaVista[i] = Q.falta;
		X->SetRelativeLocationAndRotation(DK::Lugar(Q.pos + Q.vel * (Q.dorme ? 0.0 : P.entre * dk::Partida::PASSO)), GiroDo(Q));
		if (M) { const bool bSujo = Q.dano > 0 || Q.solto || Q.vidro > 0 || Q.queimado > 0 || Q.mossa[0].f > 0; if (bSujo || CarroSujo[i]) Estragar(M, Q); CarroSujo[i] = bSujo; /* o carro inteiro não gasta dezesseis números por quadro */ M->SetScalarParameterValue("Falta", Q.falta); M->SetScalarParameterValue("Roda", FMath::Fmod(Q.roda / dk::Carro::ESCALA, 1000.0)); M->SetScalarParameterValue("Farol", Q.dano > 1.4 ? 0.f : 1.f); M->SetScalarParameterValue("Freio", Q.freia ? 1.f : 0.f); }
		if (const int32 Ate = Q.dano > 0 || Q.solto ? 0 : 12000; X->WorldPositionOffsetDisableDistance != Ate) X->SetWorldPositionOffsetDisableDistance(Ate); // longe, a roda de um carro inteiro não precisa girar
		if (!X->IsVisible()) X->SetVisibility(true);
	}
	AcenderFarois(P, Foco, bAqui); VoarPecas(P, bAqui);
}

void ADKArena::Molhar(bool bSim, float Dt)
{
	const float Era = Molhado; Molhado = FMath::Clamp(Molhado + Dt * (bSim ? 1.f / 5.f : -1.f / 26.f), 0.f, 1.f); // encharca em cinco segundos e demora a secar
	if (Molhado != Era) for (UMaterialInstanceDynamic* M : { MatChao.Get(), MatChaoPraca.Get() }) if (M) M->SetScalarParameterValue("Molhado", FMath::SmoothStep(0.f, 1.f, Molhado));
}
FVector ADKArena::SolDoDia() { return DoSol(); }
void ADKArena::Nublar(float Quanto, float Furo, const FVector2f& Onde, bool bTemporal)
{
	const int32 Q = DKQualidade::Atual(); const float Passos = !bTemporal ? 18.f : DKQualidade::Leve() || Q < 1 ? 9.f : Q < 2 ? 13.f : 18.f; // quantos pontos de cada olhar o céu calcula
	if (Quanto == NuvensVistas && (Quanto <= 0.f || (Furo == FuroVisto && Onde == OndeFuro && Passos == PassosVistos))) return; NuvensVistas = Quanto; FuroVisto = Furo; OndeFuro = Onde; PassosVistos = Passos;
	for (UMaterialInstanceDynamic* M : { CeuIlha.Get(), CeuPraca.Get() }) if (M) { M->SetScalarParameterValue("Nuvens", Quanto); M->SetVectorParameterValue("Furo", FLinearColor(Onde.X, Onde.Y, Furo, 0.f)); M->SetScalarParameterValue("Passos", Passos); }
}
FLinearColor ADKArena::CorDaChuva() const
{
	if (bFim) return FLinearColor(0.34f, 0.17f, 0.11f); // no planeta destruído a luz vem da lava
	const FLinearColor Limpo = bPraca ? FLinearColor(0.17f, 0.18f, 0.24f) : FLinearColor(0.60f, 0.64f, 0.74f), Fechado = bPraca ? FLinearColor(0.17f, 0.15f, 0.26f) : FLinearColor(0.34f, 0.31f, 0.48f);
	return FMath::Lerp(Limpo, Fechado, Agora.Escuro) + FLinearColor(0.85f, 0.80f, 1.1f) * (0.6f * Raio) + Agora.Cor * (0.22f * Agora.Brasa);
}
void ADKArena::Tempestade(float K) { Agora.Escuro = K; Acender(); }

/** junta tempestade, luz da cena e brasa. Com tudo em zero, cada valor é exatamente o do construtor */
void ADKArena::Acender(bool bForcar)
{
	Agora.bPraca = bPraca && !bPalco && !Agora.bFim && !Agora.bAstro && !Agora.bOrbita; if (Agora == Aceso && !bForcar) return; Aceso = Agora;
	const bool bFora = Agora.bFim || Agora.bAstro; const float Forte = bFora || Agora.bOrbita ? ForcaSolFora : ForcaSol, F = bFora ? CeuFora : 1.f;
	const float K = Agora.Escuro, B = Agora.Brasa; const FLinearColor Quente = FMath::Lerp(FLinearColor::White, Agora.Cor, 0.7f);
	Sol->SetIntensity(Forte * (Agora.bPropria ? Agora.Sol : 1 - 0.654f * K) * (1 - 0.3f * B)); const float Lilas = K * (1.f - 0.85f * Agora.Retrato); /* com um rosto em close, a tempestade escurece mas não tinge a pele */ Sol->SetLightColor(FMath::Lerp(FMath::Lerp(bFora ? Hex("#fff1d0") : CorDoSol(), Hex("#b9a0ff"), Lilas), Quente, 0.5f * B));
	ClaraoCeu(F * (Agora.bPropria ? Agora.Ceu : 1 - 0.467f * K)); LuzCeu->SetLightColor(FMath::Lerp(FLinearColor::White, Quente, 0.75f * B)); LuzCeu->SetLowerHemisphereColor(FMath::Lerp(Hex(CorDoChao), Agora.Cor * 0.6f, 0.6f * B));
	if (Agora.bFim) // o planeta destruído: sem atmosfera, o sol chega duro e quase branco; o céu é frio e a luz quente vem da lava, de baixo
	{
		static const FLinearColor Lava = Hex("#ff3a0a"); Sol->SetIntensity(Forte * (Agora.bPropria ? Agora.Sol : 1.25f - 0.4f * K)); Sol->SetLightColor(FLinearColor(1.f, 0.74f, 0.54f));
		ClaraoCeu(CeuFim * (Agora.bPropria ? Agora.Ceu : 0.85f)); LuzCeu->SetLightColor(FLinearColor::White); LuzCeu->SetLowerHemisphereColor(FLinearColor(0.52f, 0.145f, 0.045f)); Nevoa->SetFogInscatteringColor(FLinearColor(0.20f, 0.066f, 0.040f)); Nevoa->SetDirectionalInscatteringColor(FLinearColor(0.34f, 0.14f, 0.05f));
		if (MatBruma) { MatBruma->SetScalarParameterValue("Tempestade", 0.f); MatBruma->SetScalarParameterValue("Fogo", FMath::Max(B, 0.35f)); MatBruma->SetVectorParameterValue("CorFogo", Lava); MatBruma->SetVectorParameterValue("OndeFogo", FLinearColor(Agora.Onde / 100.0)); }
	}
	else
	{
		Nevoa->SetFogInscatteringColor(FMath::Lerp(Agora.bNoite ? Hex("#07040f") : FMath::Lerp(Hex(CorNevoa), Hex("#2a1c46"), K), Agora.Cor * 0.55f, 0.6f * B));
		const FLinearColor SolNevoa = Agora.bNoite ? FLinearColor::Black : FMath::Lerp(SolNaNevoa(), Hex("#524075") * 0.12f, K); Nevoa->SetDirectionalInscatteringColor(FMath::Lerp(SolNevoa, Agora.Cor * 0.35f, 0.5f * B));
	}
	if (Agora.bPraca) // noite na cidade: a lua fria de cima e o céu alaranjado; a tempestade e as cenas escurecem a partir daí. A luz do céu de noite sai de Ferramentas/materiais/ceu.hlsl (Noite)
	{
		Sol->SetIntensity((Agora.bPropria ? 1.7f * FMath::Min(Agora.Sol, 1.3f) : 1.7f * (1 - 0.3f * K)) * (1 - 0.3f * B)); Sol->SetLightColor(FMath::Lerp(FMath::Lerp(FLinearColor(0.72f, 0.80f, 1.f), Hex("#b9a0ff"), Lilas), Quente, 0.5f * B)); ClaraoCeu(Agora.bPropria ? FMath::Min(Agora.Ceu, 1.2f) : 1.f - 0.25f * K); LuzCeu->SetLowerHemisphereColor(FMath::Lerp(FLinearColor(0.10f, 0.065f, 0.04f), Agora.Cor * 0.6f, 0.6f * B));
		Nevoa->SetFogInscatteringColor(FMath::Lerp(FMath::Lerp(FLinearColor(0.060f, 0.036f, 0.030f), Hex("#1a1230"), K), Agora.Cor * 0.55f, 0.6f * B)); Nevoa->SetDirectionalInscatteringColor(FLinearColor::Black);
	}
	const float U = Agora.Luto;
	if (U > 0.f) // luto: dia de nuvem cinza. Uma luz principal clara e quase sem cor, de lado, e o resto do ar azul de aço, bem mais fraco: metade do rosto fica na sombra, mas ninguém some
	{
		Sol->SetIntensity(FMath::Lerp(Sol->Intensity, 2.3f, U)); Sol->SetLightColor(FMath::Lerp(Sol->GetLightColor(), FLinearColor(1.f, 0.94f, 0.87f), U)); ClaraoCeu(FMath::Lerp(CeuBase, Agora.bPraca ? 0.8f : 0.62f, U)); LuzCeu->SetLightColor(FMath::Lerp(FLinearColor::White, FLinearColor(0.66f, 0.79f, 1.f), U)); LuzCeu->SetLowerHemisphereColor(FMath::Lerp(Hex(CorDoChao), FLinearColor(0.10f, 0.115f, 0.13f), U));
		Nevoa->SetFogInscatteringColor(FMath::Lerp(Agora.bPraca ? FLinearColor(0.060f, 0.036f, 0.030f) : Hex(CorNevoa), Agora.bPraca ? FLinearColor(0.036f, 0.042f, 0.054f) : FLinearColor(0.150f, 0.175f, 0.205f), U)); Nevoa->SetDirectionalInscatteringColor((Agora.bPraca ? FLinearColor::Black : SolNaNevoa()) * (1.f - U));
	}
	if (MatImagem) MatImagem->SetScalarParameterValue("Luto", U);
	MatCeu = Agora.bPraca && CeuPraca ? CeuPraca : CeuIlha; if (!bFim && MatCeu && Ceu->GetMaterial(0) != MatCeu) Ceu->SetMaterial(0, MatCeu); Sol->SetEnableLightShaftBloom(!Agora.bPraca);
	if (Agora.bOrbita) // quase só o sol, dourado e forte: um lado do corpo aceso, o outro em sombra funda, e os braços jogam sombra no peito
	{
		// na subida ainda é o sol da arena, no lugar e na cor dele, com o azul do céu em volta; os dois somem junto com o ar, e só então o outro nasce
		const float Q = Agora.Carga, Dia = 1.f - FMath::SmoothStep(0.10f, 0.42f, Agora.Altura), Nasce = FMath::SmoothStep(0.42f, 0.7f, Agora.Altura); const bool bSobe = Agora.Altura < 0.42f; bSolFora = true;
		Sol->SetWorldRotation((bSobe ? -DoSol() : -Agora.Rumo).Rotation()); Sol->SetIntensity(bSobe ? (bPraca ? 1.7f : ForcaSol) * Dia + Forte * 0.1f * (1.f - Dia) : Forte * ((1.7f + 0.6f * Q) * Nasce + 0.1f * (1.f - Nasce)));
		Sol->SetLightColor(!bSobe ? FLinearColor(1.f, 0.79f, 0.56f) /* dourado, mas a pele continua com cor de pele: mais forte ou mais laranja, o rosto estoura no close dos olhos */ : bPraca ? FLinearColor(0.72f, 0.80f, 1.f) : CorDoSol()); Sol->SetBloomScale(0.42f + 0.25f * Q);
		ClaraoCeu(0.10f + 0.05f * Q + (bPraca ? 0.15f : 0.9f) * Dia); LuzCeu->SetLightColor(FMath::Lerp(FLinearColor(0.62f, 0.78f, 1.f), FLinearColor::White, Dia)); LuzCeu->SetLowerHemisphereColor(FMath::Lerp(FLinearColor(0.10f, 0.16f, 0.26f), bPraca ? FLinearColor(0.10f, 0.065f, 0.04f) : FLinearColor(0.30f, 0.34f, 0.40f), Dia));
	}
	else if (U > 0.f) { bSolFora = true; Sol->SetWorldRotation((-Agora.Rumo).Rotation()); Sol->SetBloomScale(ForcaRaiosSol * (1.f - U)); }
	else if (bSolFora || bSolAlto != bFora) { bSolFora = false; bSolAlto = bFora; Sol->SetRelativeRotation(RumoSol(bFora).Rotation()); Sol->SetBloomScale(ForcaRaiosSol); } // fora da ilha o sol continua no lugar em que cada cena foi composta
	if (!Agora.bOrbita) { const float Some = Agora.bFim ? 1.f : 1.f - B; Sol->SetBloomScale(ForcaRaiosSol * (1.f - U) * Some); Sol->SetVolumetricScatteringIntensity(2.7f * FMath::Lerp(0.35f, 1.f, Some)); } // com o chão em brasa (raio colossal, cratera, fogo) quem manda na cena é o golpe: o sol continua no céu, sem raios
	if (MatCeu) { MatCeu->SetScalarParameterValue("Tempestade", K); MatCeu->SetScalarParameterValue("Luto", U); MatCeu->SetScalarParameterValue("Brasa", B); MatCeu->SetVectorParameterValue("CorBrasa", Agora.Cor); }
	if (MatBruma && !Agora.bFim) { MatBruma->SetScalarParameterValue("Tempestade", K); MatBruma->SetScalarParameterValue("Fogo", B); MatBruma->SetVectorParameterValue("CorFogo", Agora.Cor); MatBruma->SetVectorParameterValue("OndeFogo", FLinearColor(Agora.Onde / 100.0)); }
	const bool bBrasa = B > 0.f; if (LuzBrasa->IsVisible() != bBrasa) LuzBrasa->SetVisibility(bBrasa);
	if (bBrasa) { LuzBrasa->SetWorldLocation(Agora.Onde + FVector(0, 0, 300)); LuzBrasa->SetLightColor(Agora.Cor); }
}

/** a luz que vem do céu; a cor dela não muda na tempestade (M_Ceu mostra o céu de dia para quem mede a luz) */
void ADKArena::ClaraoCeu(float X) { CeuBase = X; LuzCeu->SetIntensity(ForcaCeu * (X + 1.1f * Raio)); }
void ADKArena::Relampejar(const FVector& Onde, float Forca)
{
	if (Forca <= 0.f && Raio <= 0.f) return;
	Raio = FMath::Min(Forca, 1.4f); LuzCeu->SetIntensity(ForcaCeu * (CeuBase + 1.1f * Raio)); if (MatCeu) { MatCeu->SetScalarParameterValue("Raio", Raio); if (Raio > 0.f) MatCeu->SetVectorParameterValue("OndeRaio", FLinearColor(Onde)); }
}

float ADKArena::ArAceso() const { if (NaPraca()) return Nevoa->IsVisible() && ChaoPraca->IsVisible() ? 0.55f : 0.f; return Nevoa->IsVisible() && Chao->IsVisible() ? FMath::Clamp(Sol->Intensity / (bFim ? ForcaSolFora : ForcaSol), 0.f, 1.2f) : 0.f; }
FVector ADKArena::RumoDaLuz() const { return Sol->GetForwardVector(); }

void ADKArena::LuzDoPalco(float X) { bPalco = X >= 0.f; Aparecer(); if (X >= 0.f) { Agora.Brasa = 0.f; Acender(); Sol->SetIntensity(Sol->Intensity * 2.6f / (Agora.bFim || Agora.bAstro || Agora.bOrbita ? ForcaSolFora : ForcaSol)); ClaraoCeu(X / 1.5f * 1.96f / ForcaCeu); } // 1.96: o céu do sol baixo é mais escuro que o antigo, e o retrato não pode mudar
	 else Acender(true); }

void ADKArena::Luz(const dk::Cena* C, float Breu, const dk::V* Lava, const FDKOrbita* O)
{
	const dk::Espaco E = C ? C->espaco : dk::Espaco::nenhum; const bool bAstro = E == dk::Espaco::terra || E == dk::Espaco::lua || E == dk::Espaco::sol; if (C && !C->subida.ativo) O = nullptr; const bool bFora = bAstro || O;
	Agora.bAstro = bAstro; Agora.bOrbita = O != nullptr; Agora.Rumo = O ? O->Sol : FVector::ZeroVector; Agora.Carga = O ? O->Carga : 0.f; Agora.Altura = O ? O->Altura : 1.f;
	Agora.Luto = C && !bFora && !Lava ? FMath::Clamp(static_cast<float>(C->luto), 0.f, 1.f) : 0.f; if (Agora.Luto > 0.f) Agora.Rumo = FVector(DK::Dir(C->luzDe)).GetSafeNormal(UE_SMALL_NUMBER, DoSol());
	Agora.Escuro = C ? C->nublado : Breu; Agora.bNoite = E == dk::Espaco::noite; Agora.bPropria = C && C->luzPropria;
	if (E != dk::Espaco::nenhum || O) Lava = nullptr; Agora.bFim = Lava != nullptr;
	if (Agora.bPropria) { Agora.Sol = C->sol / 2.6; Agora.Ceu = C->luzCeu / 1.5; }
	const float DaCena = C && !bFora ? FMath::Clamp(float(C->brasa.forca), 0.f, 1.f) : 0.f, Alvo = FMath::Max(DaCena, Lava ? 0.3f : bArraso && !bFora ? 0.24f : 0.f); /* a cidade em brasa clareia a noite por baixo */ const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
	if (Alvo > 0.f) { const bool bCena = DaCena >= Alvo; Agora.Cor = DK::Cor(bCena ? C->brasa.cor : "#ff3a0a"); Agora.Onde = DK::Lugar(bCena ? C->brasa.onde : Lava ? *Lava : dk::V(OndeArraso.X / 100, 0, OndeArraso.Y / 100)); Agora.Onde.Z = FMath::Max(Agora.Onde.Z, 0.0); }
	Agora.Brasa += (Alvo - Agora.Brasa) * (1 - FMath::Exp(-Dt / (Alvo > Agora.Brasa ? 0.12f : 0.35f))); // acende depressa e esfria devagar, mesmo se a força pular
	if (bFora || FMath::Abs(Alvo - Agora.Brasa) < 0.004f) Agora.Brasa = Alvo;
	Acender();
	if (Agora.Brasa > 0.f) { const float T = GetWorld()->GetTimeSeconds(); LuzBrasa->SetIntensity(90.f * Agora.Brasa * (0.92f + 0.05f * FMath::Sin(T * 11.f) + 0.03f * FMath::Sin(T * 27.f + 1.f))); } // treme como fogo
	if (bFora) Ceu->SetWorldLocation(O ? O->Centro : DK::Lugar(C->centro)); // fica escondido atrás das estrelas, mas continua iluminando quem está no espaço
	Aparecer(); const bool bIlha = !NaPraca();
	const bool bReflexo = DKQualidade::Espelha() && bIlha && !bFora && !bFim; if (ReflexoMar && ReflexoMar->IsVisible() != bReflexo) ReflexoMar->SetVisibility(bReflexo);
	const bool bNevoa = !bFora; if (Nevoa->IsVisible() != bNevoa) Nevoa->SetVisibility(bNevoa); if (const bool bBruma = bNevoa && (!NaPraca() || (BrumaPraca && ChaoPraca->IsVisible())); Bruma->IsVisible() != bBruma) Bruma->SetVisibility(bBruma); // no espaço não há névoa
}
