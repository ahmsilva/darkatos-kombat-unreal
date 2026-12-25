#include "DKArena.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	constexpr float ForcaSol = 2.6f, ForcaCeu = 1.25f;
	FLinearColor Hex(const char* H) { return DK::Cor(H); }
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
	Capim = CreateDefaultSubobject<UInstancedStaticMeshComponent>("Capim"); Capim->SetupAttachment(RootComponent); Capim->SetCollisionEnabled(ECollisionEnabled::NoCollision); Capim->SetCastShadow(false); Capim->SetReceivesDecals(false); Capim->bAffectDistanceFieldLighting = false; Capim->bAffectDynamicIndirectLighting = false;

	Sol = CreateDefaultSubobject<UDirectionalLightComponent>("Sol"); Sol->SetupAttachment(RootComponent); Sol->SetMobility(EComponentMobility::Movable);
	Sol->SetRelativeRotation(FVector(-45, -35, -60).Rotation()); Sol->SetIntensity(ForcaSol); Sol->SetLightColor(Hex("#fff1d0"));
	LuzCeu = CreateDefaultSubobject<USkyLightComponent>("LuzCeu"); LuzCeu->SetupAttachment(RootComponent); LuzCeu->SetMobility(EComponentMobility::Movable); LuzCeu->bRealTimeCapture = true; LuzCeu->SetIntensity(ForcaCeu);
	LuzCeu->bLowerHemisphereIsBlack = true; LuzCeu->LowerHemisphereColor = Hex("#8a8468"); // a luz que volta do chão
	Nevoa = CreateDefaultSubobject<UExponentialHeightFogComponent>("Nevoa"); Nevoa->SetupAttachment(RootComponent);
	Nevoa->SetFogDensity(0.046f); Nevoa->SetFogHeightFalloff(0.001f); Nevoa->SetStartDistance(14000.f); Nevoa->SetFogCutoffDistance(86000.f); Nevoa->SetFogInscatteringColor(Hex("#a9bccf")); Nevoa->SetDirectionalInscatteringColor(FLinearColor::Black);
	Imagem = CreateDefaultSubobject<UPostProcessComponent>("Imagem"); Imagem->SetupAttachment(RootComponent); Imagem->bUnbound = true;
	FPostProcessSettings& S = Imagem->Settings;
	S.bOverride_AutoExposureMethod = S.bOverride_AutoExposureBias = S.bOverride_AutoExposureApplyPhysicalCameraExposure = true; S.AutoExposureMethod = AEM_Manual; S.AutoExposureBias = 0.f; S.AutoExposureApplyPhysicalCameraExposure = false;
	S.bOverride_BloomMethod = S.bOverride_BloomIntensity = S.bOverride_BloomThreshold = true; S.BloomMethod = BM_SOG; S.BloomIntensity = 0.9f; S.BloomThreshold = 1.05f; // só o que passa do branco vira clarão
}

void ADKArena::BeginPlay()
{
	Super::BeginPlay();
	auto Vestir = [this](UStaticMeshComponent* C, UStaticMesh* M, const TCHAR* Mat) { UMaterialInterface* X = DK::Material(Mat); Faltando += !M + !X; C->SetStaticMesh(M); C->SetMaterial(0, X); };
	Vestir(Ceu, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")), TEXT("M_Ceu")); MatCeu = Ceu->CreateDynamicMaterialInstance(0);
	Vestir(Mar, LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), TEXT("M_Mar"));
	Vestir(Chao, DK::Forma(TEXT("SM_Chao")), TEXT("M_Chao")); Vestir(Montanhas, DK::Forma(TEXT("SM_Montanhas")), TEXT("M_Montanhas")); Vestir(Capim, DK::Forma(TEXT("SM_Tufo")), TEXT("M_Capim"));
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

void ADKArena::Reiniciar() { Tempestade(0.f); for (UDecalComponent* D : Marcas) D->SetVisibility(false); VezMarca = 0; }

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
	const bool bDuas = Vistas.Num() > 1; const FVector Foco = bDuas ? (Vistas[0].Foco + Vistas[1].Foco) / 2 : Vistas[0].Foco; for (const FVista& V : Vistas) if (V.PC) V.PC->HiddenPrimitiveComponents.Reset();
	if (Nevoa->IsVisible()) Ceu->SetWorldLocation(FVector(Foco.X, Foco.Y, 0));
	for (int32 i = 0; i < Pedras.Num(); i++)
	{
		const dk::Pedra& Q = P.pedras[i]; bool bVe = Q.viva;
		if (bVe)
		{
			const FVector2D M(Q.x * 100, Q.z * 100); bVe = !(P.cena && P.cena->tampa(Q));
			for (const FVista& V : Vistas) // o que fica entre a câmera e o lutador some; na tela dividida, só na metade dele
			{
				const FVector2D C(V.Camera), D = FVector2D(V.Foco) - C; const double T = FMath::Clamp(FVector2D::DotProduct(M - C, D) / FMath::Max(D.SizeSquared(), 1.0), 0.0, 1.0);
				if (FVector2D::Distance(C + D * T, M) < Q.r * 115 + 50 && FMath::Lerp(V.Camera.Z, V.Foco.Z, T) < Q.h * 100 + 80) { if (bDuas && V.PC) V.PC->HiddenPrimitiveComponents.Add(Pedras[i]); else bVe = false; }
			}
			if (const FVector L = Pedras[i]->GetRelativeLocation(); FVector2D::Distance(FVector2D(L), M) > 0.1) Pedras[i]->SetRelativeLocation(FVector(M, L.Z)); // as cenas trocam pedras de lugar
		}
		if (Pedras[i]->IsVisible() != bVe) Pedras[i]->SetVisibility(bVe);
	}
}

void ADKArena::Tempestade(float K)
{
	if (K == Escuro) return; Escuro = K;
	if (MatCeu) MatCeu->SetScalarParameterValue("Tempestade", K);
	Sol->SetIntensity(ForcaSol * (1 - 0.654f * K)); ClaraoCeu(1 - 0.467f * K); Sol->SetLightColor(FMath::Lerp(Hex("#fff1d0"), Hex("#b9a0ff"), K)); Nevoa->SetFogInscatteringColor(FMath::Lerp(Hex("#a9bccf"), Hex("#2a1c46"), K));
}

/** a luz que vem do céu; a cor dela não muda na tempestade (M_Ceu mostra o céu de dia para quem mede a luz) */
void ADKArena::ClaraoCeu(float X) { LuzCeu->SetIntensity(ForcaCeu * X); }

void ADKArena::LuzDoPalco(float X) { if (X >= 0.f) ClaraoCeu(X / 1.5f); else { const float K = Escuro; Escuro = -1.f; Tempestade(K); } }

void ADKArena::Luz(const dk::Cena* C)
{
	if (bLuzPropria && !(C && C->luzPropria)) { bLuzPropria = false; Escuro = -1.f; }
	Tempestade(C ? C->nublado : 0.f);
	if (C && C->luzPropria) { bLuzPropria = true; Sol->SetIntensity(ForcaSol * C->sol / 2.6); ClaraoCeu(C->luzCeu / 1.5); }
	const dk::Espaco E = C ? C->espaco : dk::Espaco::nenhum;
	if (E == dk::Espaco::noite) Nevoa->SetFogInscatteringColor(Hex("#07040f"));
	const bool bFora = E == dk::Espaco::terra || E == dk::Espaco::lua || E == dk::Espaco::sol; if (bFora) Ceu->SetWorldLocation(DK::Lugar(C->centro)); // fica escondido atrás das estrelas, mas continua iluminando quem está no espaço
	const bool bNevoa = !bFora; if (Nevoa->IsVisible() != bNevoa) Nevoa->SetVisibility(bNevoa); // no espaço não há névoa
}
