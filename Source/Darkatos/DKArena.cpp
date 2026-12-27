#include "DKArena.h"
#include "DKPonte.h"
#include "DKVento.h"
#include "Regras/Cena.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PlanarReflectionComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr float ForcaSol = 2.6f, ForcaCeu = 1.25f, ForcaRaiosSol = 0.35f;
	FVector RumoSol() { return FVector(-45, -35, -60); } // para onde vai a luz do sol da arena
	FLinearColor Hex(const char* H) { return DK::Cor(H); }
	constexpr float DensNevoa = 0.046f, AlcanceNevoa = 12000.f, Clarao = 0.9f, LimiarClarao = 1.05f; const FVector LugarBruma(0, 0, 1000), TamBruma(280, 280, 32); // de dia; o planeta destruído troca todos em ADKArena::Fim
	const char* const CorDoChao = "#8a8468"; // a luz que volta do chão
}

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
	ReflexoMar->NormalDistortionStrength = 0.08f; ReflexoMar->PrefilterRoughness = 0.015f;
	ReflexoMar->DistanceFromPlaneFadeoutStart = 2000.f; ReflexoMar->DistanceFromPlaneFadeoutEnd = 60000.f; ReflexoMar->ScreenPercentage = 60;
	Capim = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Capim"); Capim->SetupAttachment(RootComponent); Capim->SetCollisionEnabled(ECollisionEnabled::NoCollision); Capim->SetCastShadow(false); Capim->SetReceivesDecals(false); Capim->bAffectDistanceFieldLighting = false; Capim->bAffectDynamicIndirectLighting = false;

	Sol = CreateDefaultSubobject<UDirectionalLightComponent>("Sol"); Sol->SetupAttachment(RootComponent); Sol->SetMobility(EComponentMobility::Movable);
	Sol->SetRelativeRotation(RumoSol().Rotation()); Sol->SetIntensity(ForcaSol); Sol->SetLightColor(Hex("#fff1d0"));
	Sol->LightSourceAngle = 2.4f; // sombras suaves e naturais que amaciam com a distância
	Sol->ContactShadowLength = 12.f; Sol->ContactShadowLengthInWS = true; Sol->ContactShadowCastingIntensity = 0.5f; Sol->ContactShadowNonCastingIntensity = 0.35f; // contato fino sob pés e pedras; o segundo número é do capim, que não projeta sombra comum
	Sol->bEnableLightShaftOcclusion = true; Sol->OcclusionMaskDarkness = 0.25f;
	Sol->bEnableLightShaftBloom = true; Sol->BloomScale = ForcaRaiosSol; Sol->BloomThreshold = 2.2f; Sol->BloomTint = FColor(255, 232, 185);
	Sol->VolumetricScatteringIntensity = 3.4f; // raios volumétricos e dispersão solar entre pedras e coqueiros
	LuzCeu = CreateDefaultSubobject<USkyLightComponent>("LuzCeu"); LuzCeu->SetupAttachment(RootComponent); LuzCeu->SetMobility(EComponentMobility::Movable); LuzCeu->bRealTimeCapture = true; LuzCeu->SetIntensity(ForcaCeu);
	LuzCeu->bLowerHemisphereIsBlack = true; LuzCeu->LowerHemisphereColor = Hex(CorDoChao);
	Nevoa = CreateDefaultSubobject<UExponentialHeightFogComponent>("Nevoa"); Nevoa->SetupAttachment(RootComponent);
	Nevoa->SetFogDensity(DensNevoa); Nevoa->SetFogHeightFalloff(0.001f); Nevoa->SetStartDistance(14000.f); Nevoa->SetFogCutoffDistance(86000.f); Nevoa->SetFogInscatteringColor(Hex("#a9bccf"));
	Nevoa->DirectionalInscatteringExponent = 6.f; Nevoa->DirectionalInscatteringStartDistance = 2000.f; Nevoa->SetDirectionalInscatteringColor(Hex("#ffe6b3") * 0.45f);
	// névoa volumétrica com alcance de 120 m e dispersão direcional quente para luz volumétrica
	Nevoa->SetVolumetricFog(true); Nevoa->SetVolumetricFogDistance(AlcanceNevoa); Nevoa->SetVolumetricFogExtinctionScale(0.1f); Nevoa->SetVolumetricFogScatteringDistribution(0.55f); Nevoa->SetVolumetricFogAlbedo(FColor(222, 230, 240));
	Bruma = Peca(TEXT("Bruma"), false); Bruma->SetReceivesDecals(false); Bruma->bAffectDistanceFieldLighting = false; Bruma->bAffectDynamicIndirectLighting = false;
	Bruma->SetRelativeLocation(LugarBruma); Bruma->SetRelativeScale3D(TamBruma); // de 6 m abaixo do chão a 26 m de altura
	LuzBrasa = CreateDefaultSubobject<UPointLightComponent>("LuzBrasa"); LuzBrasa->SetupAttachment(RootComponent); LuzBrasa->SetMobility(EComponentMobility::Movable); LuzBrasa->SetCastShadows(false); LuzBrasa->SetIntensityUnits(ELightUnits::Candelas); LuzBrasa->SetIntensity(0.f);
	LuzBrasa->SetAttenuationRadius(2800.f); LuzBrasa->SetSourceRadius(80.f); LuzBrasa->SetSpecularScale(0.3f); LuzBrasa->SetVolumetricScatteringIntensity(1.5f); LuzBrasa->SetVisibility(false);
	Imagem = CreateDefaultSubobject<UPostProcessComponent>("Imagem"); Imagem->SetupAttachment(RootComponent); Imagem->bUnbound = true;
	FPostProcessSettings& S = Imagem->Settings;
	S.bOverride_AutoExposureMethod = S.bOverride_AutoExposureBias = S.bOverride_AutoExposureApplyPhysicalCameraExposure = true; S.AutoExposureMethod = AEM_Manual; S.AutoExposureBias = 0.f; S.AutoExposureApplyPhysicalCameraExposure = false;
	S.bOverride_BloomMethod = S.bOverride_BloomIntensity = S.bOverride_BloomThreshold = true; S.BloomMethod = BM_SOG; S.BloomIntensity = Clarao; S.BloomThreshold = LimiarClarao; // só o que passa do branco vira clarão
	S.bOverride_AmbientOcclusionIntensity = S.bOverride_AmbientOcclusionRadius = true; S.AmbientOcclusionIntensity = 0.55f; S.AmbientOcclusionRadius = 180.f;
	S.bOverride_MotionBlurAmount = S.bOverride_MotionBlurMax = S.bOverride_MotionBlurPerObjectSize = true; S.MotionBlurAmount = 0.42f; S.MotionBlurMax = 4.0f; S.MotionBlurPerObjectSize = 0.25f;
	S.bOverride_ColorSaturation = S.bOverride_ColorContrast = S.bOverride_ColorGain = true; S.ColorSaturation = FVector4(1.08, 1.07, 1.05, 1.0); S.ColorContrast = FVector4(1.05, 1.05, 1.04, 1.0); S.ColorGain = FVector4(1.02, 1.01, 0.99, 1.0);
	S.bOverride_FilmSlope = S.bOverride_FilmToe = S.bOverride_FilmShoulder = true; S.FilmSlope = 0.90f; S.FilmToe = 0.54f; S.FilmShoulder = 0.28f;
	S.bOverride_WhiteTemp = S.bOverride_VignetteIntensity = true; S.WhiteTemp = 6350.f; S.VignetteIntensity = 0.18f;
}

void ADKArena::BeginPlay()
{
	Super::BeginPlay();
	auto Vestir = [this](UStaticMeshComponent* C, UStaticMesh* M, const TCHAR* Mat) { UMaterialInterface* X = DK::Material(Mat); Faltando += !M + !X; C->SetStaticMesh(M); C->SetMaterial(0, X); };
	Vestir(Ceu, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")), TEXT("M_Ceu")); MatCeu = Ceu->CreateDynamicMaterialInstance(0);
	Vestir(Mar, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), TEXT("M_Mar"));
	Vestir(Chao, DK::Forma(TEXT("SM_Chao")), TEXT("M_Chao")); MatChao = Chao->CreateDynamicMaterialInstance(0); Vestir(Montanhas, DK::Forma(TEXT("SM_Montanhas")), TEXT("M_Montanhas")); Vestir(Capim, DK::Forma(TEXT("SM_Tufo")), TEXT("M_Capim"));
	MatCapim = Capim->CreateDynamicMaterialInstance(0);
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
	if (DK::Material(TEXT("M_Nevoa"))) { Vestir(Bruma, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")), TEXT("M_Nevoa")); MatBruma = Bruma->CreateDynamicMaterialInstance(0); } else Faltando++; // sem o material a caixa apareceria inteira: fica sem forma
	if (UMaterialInterface* M = DK::Material(TEXT("M_Imagem"))) Imagem->Settings.AddBlendable(M, 1.f); else Faltando++;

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

void ADKArena::Montar(const dk::Partida& P)
{
	UMaterialInterface* Mat = DK::Material(TEXT("M_Pedra")); Faltando += !Mat + P.pedras.empty();
	for (int32 i = Pedras.Num(); i < static_cast<int32>(P.pedras.size()); i++)
	{
		const dk::Pedra& Q = P.pedras[i]; UStaticMesh* M = DK::Forma(*FString::Printf(TEXT("SM_Pedra%02d"), i)); Faltando += !M;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetStaticMesh(M); C->SetMaterial(0, Mat);
		C->SetRelativeLocation(FVector(Q.x, Q.z, Q.h * 0.5 - 0.3) * 100.0); C->RegisterComponent(); Pedras.Add(C); // h já desconta os 60 cm enterrados
	}
}

void ADKArena::Fim(bool bSim)
{
	if (bSim == bFim || DoFim.Num() < 4) return; bFim = bSim; UStaticMeshComponent* const Quem[4] = { Ceu, Mar, Chao, Montanhas };
	for (int32 i = 0; i < 4; i++) if (DeDia[i] && DoFim[i]) Quem[i]->SetMaterial(0, bFim ? DoFim[i] : DeDia[i]);
	Capim->SetVisibility(!bFim && Chao->IsVisible()); ReflexoMar->SetVisibility(!bFim); for (UStaticMeshComponent* X : Pedacos) X->SetVisibility(bFim); // lava não espelha
	if (bFim) for (UDecalComponent* D : Marcas) D->SetVisibility(false); // as manchas de terra eram do chão antigo
	// o ar de longe fica ralo, para o espaço aparecer; a fumaça com volume sobe a 74 m; e a lava e o plasma estouram mais na câmera
	Nevoa->SetFogDensity(bFim ? 0.020f : DensNevoa); Nevoa->SetVolumetricFogDistance(bFim ? 16000.f : AlcanceNevoa); Bruma->SetRelativeLocation(bFim ? FVector(0, 0, 3400) : LugarBruma); Bruma->SetRelativeScale3D(bFim ? FVector(280, 280, 80) : TamBruma);
	if (MatBruma) MatBruma->SetScalarParameterValue("Fim", bFim ? 1.f : 0.f); Imagem->Settings.BloomIntensity = bFim ? 1.25f : Clarao; Imagem->Settings.BloomThreshold = bFim ? 0.95f : LimiarClarao;
}

void ADKArena::Reiniciar() { Agora = FEstado(); Acender(true); for (UDecalComponent* D : Marcas) D->SetVisibility(false); VezMarca = 0; }

void ADKArena::Marcar(const FVector& Onde, float Raio, const FLinearColor& Cor)
{
	const int32 i = VezMarca++ % 220;
	if (!Marcas.IsValidIndex(i))
	{
		UMaterialInterface* Mat = DK::Material(TEXT("M_Marca")); if (!Mat) return;
		UDecalComponent* D = NewObject<UDecalComponent>(this); D->SetupAttachment(RootComponent); D->SetDecalMaterial(UMaterialInstanceDynamic::Create(Mat, this)); D->SetFadeScreenSize(0.f); D->RegisterComponent(); Marcas.Add(D);
	}
	UDecalComponent* D = Marcas[i]; UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial());
	M->SetScalarParameterValue("Id", FMath::FRand() * 97.f); M->SetVectorParameterValue("Cor", Cor);
	D->DecalSize = FVector(60.f, Raio * 115.f, Raio * 92.f); D->SetSortOrder(VezMarca); D->SetWorldLocationAndRotation(FVector(Onde.X, Onde.Y, 0), FRotator(-90.f, FMath::FRandRange(0.f, 360.f), 0.f)); D->SetVisibility(true); D->MarkRenderStateDirty();
}

void ADKArena::Atualizar(const dk::Partida& P, TArrayView<const FVista> Vistas)
{
	if (const UWorld* W = GetWorld())
	{
		DKVento::Atualizar(W->GetTimeSeconds(), Agora.Escuro);
		const FVector3f V = DKVento::Vetor(); const float F = DKVento::Forca(); const FLinearColor ParamVento(V.X, V.Y, V.Z, F);
		if (MatCapim) MatCapim->SetVectorParameterValue("Vento", ParamVento);
		if (bFim) for (int32 i = 0; i < Pedacos.Num(); i++) // sem peso: sobem, descem e giram devagar, cada um no seu tempo
		{
			const double t = W->GetTimeSeconds(), Alto = LugarPedaco[i].GetLocation().Z; const FQuat Gira(FVector(FMath::Sin(i * 2.4), FMath::Cos(i * 1.7), 0.6).GetSafeNormal(), t * (0.010 + 0.006 * (i % 5)) * (i % 2 ? 1.0 : -1.0));
			Pedacos[i]->SetRelativeLocationAndRotation(LugarPedaco[i].GetLocation() + FVector(0, 0, Alto * 0.035 * FMath::Sin(t * (0.16 + 0.03 * (i % 7)) + i * 1.9)), Gira * LugarPedaco[i].GetRotation());
		}
	}
	const bool bDuas = Vistas.Num() > 1; const FVector Foco = bDuas ? (Vistas[0].Foco + Vistas[1].Foco) / 2 : Vistas[0].Foco;
	if (Nevoa->IsVisible()) Ceu->SetWorldLocation(FVector(Foco.X, Foco.Y, 0));
	Trocas.SetNum(Pedras.Num());
	for (int32 i = 0; i < Pedras.Num(); i++)
	{
		UPrimitiveComponent* const T2 = Trocas[i]; const dk::Pedra& Q = P.pedras[i]; bool bVe = Q.viva;
		if (bVe)
		{
			const FVector2D M(Q.x * 100, Q.z * 100); bVe = !(P.cena && P.cena->tampa(Q));
			if (P.cena) for (const FVista& V : Vistas) // só nas cenas, em que a câmera tem lugar marcado, o que fica na frente dela some; na luta é a câmera que desvia (FDKCamera)
			{
				const FVector2D C(V.Camera), D = FVector2D(V.Foco) - C; const double T = FMath::Clamp(FVector2D::DotProduct(M - C, D) / FMath::Max(D.SizeSquared(), 1.0), 0.0, 1.0);
				if (FVector2D::Distance(C + D * T, M) < Q.r * 115 + 50 && FMath::Lerp(V.Camera.Z, V.Foco.Z, T) < Q.h * 100 + (V.Foco.Z > Q.h * 100 - 60 ? -60 : 80)) bVe = false;
			}
			if (const FVector L = Pedras[i]->GetRelativeLocation(); FVector2D::Distance(FVector2D(L), M) > 0.1) Pedras[i]->SetRelativeLocation(FVector(M, L.Z)); // as cenas trocam pedras de lugar
		}
		if (Pedras[i]->IsVisible() != (bVe && !T2)) Pedras[i]->SetVisibility(bVe && !T2);
		if (T2 && T2->IsVisible() != bVe) T2->SetVisibility(bVe);
	}
}

void ADKArena::Tempestade(float K) { Agora.Escuro = K; Acender(); }

/** junta tempestade, luz da cena e brasa. Com tudo em zero, cada valor é exatamente o do construtor */
void ADKArena::Acender(bool bForcar)
{
	if (Agora == Aceso && !bForcar) return; Aceso = Agora;
	const float K = Agora.Escuro, B = Agora.Brasa; const FLinearColor Quente = FMath::Lerp(FLinearColor::White, Agora.Cor, 0.7f);
	Sol->SetIntensity(ForcaSol * (Agora.bPropria ? Agora.Sol : 1 - 0.654f * K) * (1 - 0.3f * B)); Sol->SetLightColor(FMath::Lerp(FMath::Lerp(Hex("#fff1d0"), Hex("#b9a0ff"), K), Quente, 0.5f * B));
	ClaraoCeu(Agora.bPropria ? Agora.Ceu : 1 - 0.467f * K); LuzCeu->SetLightColor(FMath::Lerp(FLinearColor::White, Quente, 0.75f * B)); LuzCeu->SetLowerHemisphereColor(FMath::Lerp(Hex(CorDoChao), Agora.Cor * 0.6f, 0.6f * B));
	if (Agora.bFim) // o planeta destruído: sem atmosfera, o sol chega duro e quase branco; o céu é frio e a luz quente vem da lava, de baixo
	{
		static const FLinearColor Lava = Hex("#ff3a0a"); Sol->SetIntensity(ForcaSol * (Agora.bPropria ? Agora.Sol : 1.25f - 0.4f * K)); Sol->SetLightColor(FLinearColor(1.f, 0.74f, 0.54f));
		ClaraoCeu(Agora.bPropria ? Agora.Ceu : 0.85f); LuzCeu->SetLightColor(FLinearColor::White); LuzCeu->SetLowerHemisphereColor(FLinearColor(0.52f, 0.145f, 0.045f)); Nevoa->SetFogInscatteringColor(FLinearColor(0.20f, 0.066f, 0.040f)); Nevoa->SetDirectionalInscatteringColor(FLinearColor(0.34f, 0.14f, 0.05f));
		if (MatBruma) { MatBruma->SetScalarParameterValue("Tempestade", 0.f); MatBruma->SetScalarParameterValue("Fogo", FMath::Max(B, 0.35f)); MatBruma->SetVectorParameterValue("CorFogo", Lava); MatBruma->SetVectorParameterValue("OndeFogo", FLinearColor(Agora.Onde / 100.0)); }
	}
	else
	{
		Nevoa->SetFogInscatteringColor(FMath::Lerp(Agora.bNoite ? Hex("#07040f") : FMath::Lerp(Hex("#a9bccf"), Hex("#2a1c46"), K), Agora.Cor * 0.55f, 0.6f * B));
		const FLinearColor SolNevoa = Agora.bNoite ? FLinearColor::Black : FMath::Lerp(Hex("#ffe6b3") * 0.45f, Hex("#524075") * 0.12f, K); Nevoa->SetDirectionalInscatteringColor(FMath::Lerp(SolNevoa, Agora.Cor * 0.35f, 0.5f * B));
	}
	if (Agora.bOrbita) // quase só o sol, dourado e forte: um lado do corpo aceso, o outro em sombra funda, e os braços jogam sombra no peito
	{
		const float Q = Agora.Carga, Dia = 1.f - FMath::SmoothStep(0.06f, 0.5f, Agora.Altura), Nasce = FMath::SmoothStep(0.42f, 0.7f, Agora.Altura); bSolFora = true; // na subida ainda há céu; a luz dele acaba antes de o sol nascer
		 Sol->SetWorldRotation((-Agora.Rumo).Rotation()); Sol->SetIntensity(ForcaSol * ((1.9f + 1.5f * Q) * Nasce + 0.5f * Dia + 0.1f * (1.f - Nasce))); Sol->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.72f, 0.42f), FLinearColor(0.80f, 0.88f, 1.f), Dia)); Sol->SetBloomScale(0.42f + 0.25f * Q);
		ClaraoCeu(0.10f + 0.05f * Q + 0.5f * Dia); LuzCeu->SetLightColor(FLinearColor(0.62f, 0.78f, 1.f)); LuzCeu->SetLowerHemisphereColor(FLinearColor(0.10f, 0.16f, 0.26f));
	}
	else if (bSolFora) { bSolFora = false; Sol->SetRelativeRotation(RumoSol().Rotation()); Sol->SetBloomScale(ForcaRaiosSol); }
	if (MatCeu) { MatCeu->SetScalarParameterValue("Tempestade", K); MatCeu->SetScalarParameterValue("Brasa", B); MatCeu->SetVectorParameterValue("CorBrasa", Agora.Cor); }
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

void ADKArena::LuzDoPalco(float X) { if (X >= 0.f) { Agora.Brasa = 0.f; Acender(); ClaraoCeu(X / 1.5f); } else Acender(true); }

void ADKArena::Luz(const dk::Cena* C, float Breu, const dk::V* Lava, const FDKOrbita* O)
{
	const dk::Espaco E = C ? C->espaco : dk::Espaco::nenhum; const bool bAstro = E == dk::Espaco::terra || E == dk::Espaco::lua || E == dk::Espaco::sol; if (C) O = nullptr; const bool bFora = bAstro || O;
	Agora.bOrbita = O != nullptr; Agora.Rumo = O ? O->Sol : FVector::ZeroVector; Agora.Carga = O ? O->Carga : 0.f; Agora.Altura = O ? O->Altura : 1.f;
	Agora.Escuro = C ? C->nublado : Breu; Agora.bNoite = E == dk::Espaco::noite; Agora.bPropria = C && C->luzPropria;
	if (E != dk::Espaco::nenhum || O) Lava = nullptr; Agora.bFim = Lava != nullptr;
	if (Agora.bPropria) { Agora.Sol = C->sol / 2.6; Agora.Ceu = C->luzCeu / 1.5; }
	const float DaCena = C && !bFora ? FMath::Clamp(float(C->brasa.forca), 0.f, 1.f) : 0.f, Alvo = FMath::Max(DaCena, Lava ? 0.3f : 0.f); const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
	if (Alvo > 0.f) { const bool bCena = DaCena >= Alvo; Agora.Cor = DK::Cor(bCena ? C->brasa.cor : "#ff3a0a"); Agora.Onde = DK::Lugar(bCena ? C->brasa.onde : *Lava); Agora.Onde.Z = FMath::Max(Agora.Onde.Z, 0.0); }
	Agora.Brasa += (Alvo - Agora.Brasa) * (1 - FMath::Exp(-Dt / (Alvo > Agora.Brasa ? 0.12f : 0.35f))); // acende depressa e esfria devagar, mesmo se a força pular
	if (bFora || FMath::Abs(Alvo - Agora.Brasa) < 0.004f) Agora.Brasa = Alvo;
	Acender();
	if (Agora.Brasa > 0.f) { const float T = GetWorld()->GetTimeSeconds(); LuzBrasa->SetIntensity(90.f * Agora.Brasa * (0.92f + 0.05f * FMath::Sin(T * 11.f) + 0.03f * FMath::Sin(T * 27.f + 1.f))); } // treme como fogo
	if (bFora) Ceu->SetWorldLocation(O ? O->Centro : DK::Lugar(C->centro)); // fica escondido atrás das estrelas, mas continua iluminando quem está no espaço
	const bool bIlha = !(C && C->cratera.ativa); if (Chao->IsVisible() != bIlha) for (UPrimitiveComponent* X : std::initializer_list<UPrimitiveComponent*>{ Chao, Mar, Montanhas, Capim }) X->SetVisibility(bIlha && !(bFim && X == Capim)); // a cratera de DKCena toma o lugar de tudo
	const bool bReflexo = bIlha && !bFora && !bFim; if (ReflexoMar && ReflexoMar->IsVisible() != bReflexo) ReflexoMar->SetVisibility(bReflexo);
	const bool bNevoa = !bFora; if (Nevoa->IsVisible() != bNevoa) { Nevoa->SetVisibility(bNevoa); Bruma->SetVisibility(bNevoa); } // no espaço não há névoa
}
