#include "DKArena.h"
#include "DKPonte.h"
#include "DKVento.h"
#include "Regras/Cena.h"
#include "Components/AudioComponent.h"
#include "Components/DecalComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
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
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"

namespace
{
	constexpr float ForcaSol = 2.6f, ForcaCeu = 1.25f;
	FLinearColor Hex(const char* H) { return DK::Cor(H); }
	const char* const CorDoChao = "#8a8468"; // a luz que volta do chão

	/** gera árvores estilizadas/realistas ao redor da borda da ilha (raio 44–66 m), sem atrapalhar a câmera nem o combate no centro */
	void FazerArvores(UProceduralMeshComponent* Comp)
	{
		TArray<FVector> Pos, Norm; TArray<FVector2D> UVs; TArray<FLinearColor> Cores; TArray<int32> Tris;
		FRandomStream Sorte(4207);
		constexpr int32 TotalArvores = 32;
		Pos.Reserve(TotalArvores * 220); Norm.Reserve(TotalArvores * 220); UVs.Reserve(TotalArvores * 220); Cores.Reserve(TotalArvores * 220); Tris.Reserve(TotalArvores * 960);

		for (int32 a = 0; a < TotalArvores; a++)
		{
			const float Ang = (a + Sorte.FRandRange(-0.30f, 0.30f)) * (UE_TWO_PI / TotalArvores);
			const float RaioIlha = Sorte.FRandRange(44.f, 66.f);
			const FVector Base(FMath::Cos(Ang) * RaioIlha, FMath::Sin(Ang) * RaioIlha, -0.35f); // metros; raiz levemente enterrada
			const float H = Sorte.FRandRange(7.8f, 13.6f); // altura total em metros
			const float HTronco = H * Sorte.FRandRange(0.56f, 0.66f);
			const FVector2D Inclina(Sorte.FRandRange(-0.35f, 0.35f), Sorte.FRandRange(-0.35f, 0.35f));

			// variação de casca (marrom) e folhagem (verdes naturais em espaço linear)
			const float TomCasca = Sorte.FRandRange(0.82f, 1.18f);
			const FLinearColor CascaBase(0.085f * TomCasca, 0.050f * TomCasca, 0.028f * TomCasca, 1.f);
			const FLinearColor CascaTopo(0.135f * TomCasca, 0.084f * TomCasca, 0.048f * TomCasca, 1.f);
			const float TomFolha = Sorte.FRandRange(0.78f, 1.24f);
			const float Quente = Sorte.FRandRange(-0.015f, 0.020f);
			const FLinearColor FolhaEscura(FMath::Max(0.015f, (0.026f + Quente) * TomFolha), 0.072f * TomFolha, 0.016f * TomFolha, 1.f);
			const FLinearColor FolhaClara(FMath::Max(0.025f, (0.070f + Quente) * TomFolha), 0.175f * TomFolha, 0.028f * TomFolha, 1.f);

			// 1) Tronco afunilado com leve curvatura orgânica (UV.x = 0, UV.y = altura normalizada 0..1)
			constexpr int32 SegT = 7, AneisT = 4;
			const float FracZ[AneisT] = { 0.f, 0.22f, 0.62f, 1.f };
			const float FracR[AneisT] = { 0.050f, 0.032f, 0.023f, 0.012f };
			const int32 T0 = Pos.Num();
			for (int32 r = 0; r < AneisT; r++)
			{
				const float S = FracZ[r], Z = S * HTronco, Raio = H * FracR[r];
				const FVector Centro = Base + FVector(Inclina.X * S * S, Inclina.Y * S * S, Z);
				const FLinearColor Cor = FMath::Lerp(CascaBase, CascaTopo, S);
				const float Uy = FMath::Clamp(Z / H, 0.f, 1.f);
				for (int32 s = 0; s <= SegT; s++)
				{
					const float Th = s * (UE_TWO_PI / SegT);
					const FVector Dir(FMath::Cos(Th), FMath::Sin(Th), 0.f);
					Pos.Add((Centro + Dir * Raio) * 100.0);
					Norm.Add(Dir);
					UVs.Add(FVector2D(0.f, Uy));
					Cores.Add(Cor);
				}
			}
			for (int32 r = 0; r + 1 < AneisT; r++) for (int32 s = 0; s < SegT; s++)
			{
				const int32 A = T0 + r * (SegT + 1) + s, B = A + (SegT + 1);
				Tris.Append({ A, B, A + 1, B, B + 1, A + 1 });
			}

			// 2) Copa em camadas orgânicas (4 a 5 blocos de folhagem irregulares, UV.x = 1, UV.y = altura 0..1)
			const FVector TopoTronco = Base + FVector(Inclina.X, Inclina.Y, HTronco);
			const int32 Camadas = Sorte.RandRange(4, 5);
			for (int32 c = 0; c < Camadas; c++)
			{
				const bool bTopo = (c == Camadas - 1);
				const float AngC = c * 2.39996f + Sorte.FRandRange(-0.35f, 0.35f);
				const float OffR = bTopo ? Sorte.FRandRange(0.f, H * 0.05f) : Sorte.FRandRange(H * 0.08f, H * 0.21f);
				const float OffZ = bTopo ? H * Sorte.FRandRange(0.24f, 0.30f) : H * Sorte.FRandRange(0.02f, 0.22f);
				const FVector CentroC = TopoTronco + FVector(FMath::Cos(AngC) * OffR, FMath::Sin(AngC) * OffR, OffZ);
				const float RX = H * Sorte.FRandRange(bTopo ? 0.19f : 0.21f, bTopo ? 0.28f : 0.33f);
				const float RY = RX * Sorte.FRandRange(0.86f, 1.14f);
				const float RZ = RX * Sorte.FRandRange(0.56f, 0.78f);

				constexpr int32 SegC = 8, AneisC = 4;
				const int32 C0 = Pos.Num();
				for (int32 r = 0; r <= AneisC; r++)
				{
					const float V = float(r) / AneisC; // 0 = fundo da copa, 1 = topo
					const float Phi = (V - 0.5f) * UE_PI;
					const float CosP = FMath::Cos(Phi), SinP = FMath::Sin(Phi);
					for (int32 s = 0; s <= SegC; s++)
					{
						const int32 sMod = s % SegC;
						const float Th = sMod * (UE_TWO_PI / SegC);
						const float Ruido = 0.84f + 0.30f * FMath::Abs(FMath::Sin(Th * 3.f + c * 1.7f + a * 0.9f + V * 4.1f));
						const FVector DirLocal(CosP * FMath::Cos(Th), CosP * FMath::Sin(Th), SinP);
						const FVector P = CentroC + FVector(DirLocal.X * RX * Ruido, DirLocal.Y * RY * Ruido, DirLocal.Z * RZ * Ruido);
						const float Uy = FMath::Clamp((P.Z - Base.Z) / H, 0.f, 1.f);
						Pos.Add(P * 100.0);
						Norm.Add((DirLocal + FVector(0.f, 0.f, 0.35f)).GetSafeNormal());
						UVs.Add(FVector2D(1.f, Uy));
						Cores.Add(FMath::Lerp(FolhaEscura, FolhaClara, FMath::Clamp(V * 0.85f + 0.15f * Uy, 0.f, 1.f)));
					}
				}
				for (int32 r = 0; r < AneisC; r++) for (int32 s = 0; s < SegC; s++)
				{
					const int32 A = C0 + r * (SegC + 1) + s, B = A + (SegC + 1);
					Tris.Append({ A, B, A + 1, B, B + 1, A + 1 });
				}
			}
		}

		Comp->CreateMeshSection_LinearColor(0, Pos, Tris, Norm, UVs, Cores, TArray<FProcMeshTangent>(), false);
	}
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
	Arvores = CreateDefaultSubobject<UProceduralMeshComponent>("Arvores"); Arvores->SetupAttachment(RootComponent); Arvores->SetCollisionEnabled(ECollisionEnabled::NoCollision); Arvores->SetCastShadow(true); Arvores->SetReceivesDecals(false); Arvores->bAffectDistanceFieldLighting = false; Arvores->bAffectDynamicIndirectLighting = false; Arvores->SetBoundsScale(1.25f);
	SomVento = CreateDefaultSubobject<UAudioComponent>("SomVento"); SomVento->SetupAttachment(RootComponent); SomVento->bAutoActivate = false; SomVento->bIsUISound = true; SomVento->bAllowSpatialization = false;

	Sol = CreateDefaultSubobject<UDirectionalLightComponent>("Sol"); Sol->SetupAttachment(RootComponent); Sol->SetMobility(EComponentMobility::Movable);
	Sol->SetRelativeRotation(FVector(-45, -35, -60).Rotation()); Sol->SetIntensity(ForcaSol); Sol->SetLightColor(Hex("#fff1d0"));
	Sol->LightSourceAngle = 1.5f; // sol um pouco maior que o de verdade: a sombra nasce firme no pé e amacia com a distância (uns 10 cm de borda a 4 m)
	Sol->ContactShadowLength = 12.f; Sol->ContactShadowLengthInWS = true; Sol->ContactShadowCastingIntensity = 0.5f; Sol->ContactShadowNonCastingIntensity = 0.35f; // contato fino sob pés e pedras; o segundo número é do capim, que não projeta sombra comum
	Sol->VolumetricScatteringIntensity = 2.2f; // raios de sol entre as pedras
	LuzCeu = CreateDefaultSubobject<USkyLightComponent>("LuzCeu"); LuzCeu->SetupAttachment(RootComponent); LuzCeu->SetMobility(EComponentMobility::Movable); LuzCeu->bRealTimeCapture = true; LuzCeu->SetIntensity(ForcaCeu);
	LuzCeu->bLowerHemisphereIsBlack = true; LuzCeu->LowerHemisphereColor = Hex(CorDoChao);
	Nevoa = CreateDefaultSubobject<UExponentialHeightFogComponent>("Nevoa"); Nevoa->SetupAttachment(RootComponent);
	Nevoa->SetFogDensity(0.046f); Nevoa->SetFogHeightFalloff(0.001f); Nevoa->SetStartDistance(14000.f); Nevoa->SetFogCutoffDistance(86000.f); Nevoa->SetFogInscatteringColor(Hex("#a9bccf")); Nevoa->SetDirectionalInscatteringColor(FLinearColor::Black);
	// a volumétrica para em 80 m: assim ela nunca passa dos 140 m onde a de cima começa, e o fundo continua como foi calibrado. Quase tudo que se vê dela vem da Bruma
	Nevoa->SetVolumetricFog(true); Nevoa->SetVolumetricFogDistance(8000.f); Nevoa->SetVolumetricFogExtinctionScale(0.1f); Nevoa->SetVolumetricFogScatteringDistribution(0.35f); Nevoa->SetVolumetricFogAlbedo(FColor(222, 230, 240));
	Bruma = Peca(TEXT("Bruma"), false); Bruma->SetReceivesDecals(false); Bruma->bAffectDistanceFieldLighting = false; Bruma->bAffectDynamicIndirectLighting = false;
	Bruma->SetRelativeLocation(FVector(0, 0, 1000)); Bruma->SetRelativeScale3D(FVector(280, 280, 32)); // de 6 m abaixo do chão a 26 m de altura
	LuzBrasa = CreateDefaultSubobject<UPointLightComponent>("LuzBrasa"); LuzBrasa->SetupAttachment(RootComponent); LuzBrasa->SetMobility(EComponentMobility::Movable); LuzBrasa->SetCastShadows(false); LuzBrasa->SetIntensityUnits(ELightUnits::Candelas); LuzBrasa->SetIntensity(0.f);
	LuzBrasa->SetAttenuationRadius(2800.f); LuzBrasa->SetSourceRadius(80.f); LuzBrasa->SetSpecularScale(0.3f); LuzBrasa->SetVolumetricScatteringIntensity(1.5f); LuzBrasa->SetVisibility(false);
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
	Vestir(Chao, DK::Forma(TEXT("SM_Chao")), TEXT("M_Chao")); MatChao = Chao->CreateDynamicMaterialInstance(0); Vestir(Montanhas, DK::Forma(TEXT("SM_Montanhas")), TEXT("M_Montanhas")); Vestir(Capim, DK::Forma(TEXT("SM_Tufo")), TEXT("M_Capim"));
	MatCapim = Capim->CreateDynamicMaterialInstance(0);
	if (MatCapim) { const FVector3f V = DKVento::Vetor(); MatCapim->SetVectorParameterValue("Vento", FLinearColor(V.X, V.Y, V.Z, DKVento::Forca())); }
	FazerArvores(Arvores);
	if (UMaterialInterface* M = DK::Material(TEXT("M_Arvore")))
	{
		Arvores->SetMaterial(0, M);
		MatArvore = Arvores->CreateDynamicMaterialInstance(0);
		if (MatArvore) { const FVector3f V = DKVento::Vetor(); MatArvore->SetVectorParameterValue("Vento", FLinearColor(V.X, V.Y, V.Z, DKVento::Forca())); }
	}
	const FString PacoteVento = TEXT("/Game/Sons/vento_arvores_laco");
	if (FPackageName::DoesPackageExist(PacoteVento))
	{
		if (USoundBase* S = LoadObject<USoundBase>(nullptr, *(PacoteVento + TEXT(".vento_arvores_laco"))))
		{
			if (USoundWave* W = Cast<USoundWave>(S)) W->bLooping = true;
			SomVento->SetSound(S); VolVento = 0.08f; SomVento->SetVolumeMultiplier(VolVento); SomVento->Play();
		}
	}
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
		if (MatArvore) MatArvore->SetVectorParameterValue("Vento", ParamVento);
		if (SomVento && SomVento->Sound)
		{
			const bool bAtivo = Nevoa->IsVisible() && Arvores->IsVisible();
			const float K = FMath::Clamp((F - 0.3f) / 1.7f, 0.f, 1.f);
			const float Alvo = bAtivo ? FMath::Lerp(0.05f, 0.24f, K) : 0.f;
			VolVento += (Alvo - VolVento) * DK::Amort(4.f, FMath::Min(W->GetDeltaSeconds(), 0.1f));
			SomVento->SetVolumeMultiplier(VolVento);
			SomVento->SetPitchMultiplier(FMath::Lerp(0.92f, 1.16f, K));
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
	Nevoa->SetFogInscatteringColor(FMath::Lerp(Agora.bNoite ? Hex("#07040f") : FMath::Lerp(Hex("#a9bccf"), Hex("#2a1c46"), K), Agora.Cor * 0.55f, 0.6f * B));
	if (MatCeu) { MatCeu->SetScalarParameterValue("Tempestade", K); MatCeu->SetScalarParameterValue("Brasa", B); MatCeu->SetVectorParameterValue("CorBrasa", Agora.Cor); }
	if (MatBruma) { MatBruma->SetScalarParameterValue("Tempestade", K); MatBruma->SetScalarParameterValue("Fogo", B); MatBruma->SetVectorParameterValue("CorFogo", Agora.Cor); MatBruma->SetVectorParameterValue("OndeFogo", FLinearColor(Agora.Onde / 100.0)); }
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

void ADKArena::Luz(const dk::Cena* C, float Breu)
{
	const dk::Espaco E = C ? C->espaco : dk::Espaco::nenhum; const bool bFora = E == dk::Espaco::terra || E == dk::Espaco::lua || E == dk::Espaco::sol;
	Agora.Escuro = C ? C->nublado : Breu; Agora.bNoite = E == dk::Espaco::noite; Agora.bPropria = C && C->luzPropria;
	if (Agora.bPropria) { Agora.Sol = C->sol / 2.6; Agora.Ceu = C->luzCeu / 1.5; }
	const float Alvo = C && !bFora ? FMath::Clamp(float(C->brasa.forca), 0.f, 1.f) : 0.f; const float Dt = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.1f);
	if (Alvo > 0.f) { Agora.Cor = DK::Cor(C->brasa.cor); Agora.Onde = DK::Lugar(C->brasa.onde); Agora.Onde.Z = FMath::Max(Agora.Onde.Z, 0.0); }
	Agora.Brasa += (Alvo - Agora.Brasa) * (1 - FMath::Exp(-Dt / (Alvo > Agora.Brasa ? 0.12f : 0.35f))); // acende depressa e esfria devagar, mesmo se a força pular
	if (bFora || FMath::Abs(Alvo - Agora.Brasa) < 0.004f) Agora.Brasa = Alvo;
	Acender();
	if (Agora.Brasa > 0.f) { const float T = GetWorld()->GetTimeSeconds(); LuzBrasa->SetIntensity(90.f * Agora.Brasa * (0.92f + 0.05f * FMath::Sin(T * 11.f) + 0.03f * FMath::Sin(T * 27.f + 1.f))); } // treme como fogo
	if (bFora) Ceu->SetWorldLocation(DK::Lugar(C->centro)); // fica escondido atrás das estrelas, mas continua iluminando quem está no espaço
	const bool bIlha = !(C && C->cratera.ativa); if (Chao->IsVisible() != bIlha) for (UPrimitiveComponent* X : std::initializer_list<UPrimitiveComponent*>{ Chao, Mar, Montanhas, Capim, Arvores }) X->SetVisibility(bIlha); // a cratera de DKCena toma o lugar de tudo
	const bool bNevoa = !bFora; if (Nevoa->IsVisible() != bNevoa) { Nevoa->SetVisibility(bNevoa); Bruma->SetVisibility(bNevoa); } // no espaço não há névoa
	if (SomVento && bFora) { VolVento = 0.f; SomVento->SetVolumeMultiplier(0.f); }
}
