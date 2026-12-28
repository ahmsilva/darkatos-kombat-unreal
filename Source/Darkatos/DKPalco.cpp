#include "DKPalco.h"
#include "DKArena.h"
#include "DKCapa.h"
#include "DKPonte.h"
#include "Animation/AnimSequence.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "DKQualidade.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FVector Base(0, 0, 60000); // bem acima da arena
	float Lim(float X) { return FMath::Clamp(X, 0.f, 1.f); }
	float Suave(float X) { X = Lim(X); return X * X * (3 - 2 * X); }
	/** posição das regras (metros, Y para cima) no palco */
	FVector No(double X, double Y, double Z) { return Base + FVector(X, Z, Y) * 100.0; }
	FVector Vai(double X, double Y, double Z) { return FVector(X, Z, Y) * 100.0; }
	const dk::Ficha* Ficha(int32 i) { const dk::Dados* D = DK::Dados(); return D && i >= 0 && i < int32(D->fichas.size()) ? &D->fichas[i] : nullptr; }
	void Virar(AActor* A, double X, double Z) { A->SetActorRotation(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Z, X)), 0.f)); }
}

/* ===== boneco ===== */
ADKBoneco::ADKBoneco()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Pes");
	Malha = CreateDefaultSubobject<USkeletalMeshComponent>("Malha"); Malha->SetupAttachment(RootComponent); Malha->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Malha->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; Malha->BoundsScale = 2.f; Malha->bForceMipStreaming = true;
	Capa = CreateDefaultSubobject<UDKCapa>("Capa"); Capa->SetupAttachment(RootComponent);
	Bainha = CreateDefaultSubobject<UStaticMeshComponent>("Bainha"); Bainha->SetupAttachment(Malha, "Bainha");
	Espada = CreateDefaultSubobject<UStaticMeshComponent>("Espada"); Espada->SetupAttachment(Malha, "Bainha");
	for (UPrimitiveComponent* P : Pecas()) { P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->LightingChannels.bChannel0 = false; P->LightingChannels.bChannel1 = true; P->SetReceivesDecals(false); }
}
TArray<UPrimitiveComponent*> ADKBoneco::Pecas() const { return { Malha.Get(), Capa.Get(), Bainha.Get(), Espada.Get() }; }

void ADKBoneco::EnsombrarLutador(const AActor* Quem, USkeletalMeshComponent* M, bool bLiga)
{
	UStaticMeshComponent* P[2] = { nullptr, nullptr }; TInlineComponentArray<UStaticMeshComponent*> L(Quem); for (UStaticMeshComponent* C : L) if (C->GetFName() == "Espada") P[0] = C; else if (C->GetFName() == "Bainha") P[1] = C;
	if (UDKCapa* C = Quem->FindComponentByClass<UDKCapa>(); C && P[0] && P[1]) Ensombrar(bLiga, M, C, P[0], P[1]);
}
void ADKBoneco::Ensombrar(bool bLiga, USkeletalMeshComponent* Malha, UDKCapa* Capa, UStaticMeshComponent* Espada, UStaticMeshComponent* Bainha)
{
	UMaterialInterface* M = bLiga ? DK::Material(TEXT("M_Sombra")) : nullptr;
	Malha->SetOverlayMaterial(M); Espada->SetOverlayMaterial(M); Bainha->SetOverlayMaterial(M); Capa->SetMaterial(0, DK::Material(bLiga ? TEXT("M_Capa_Sombra") : Capa->Mario() ? TEXT("M_Capa_Mario") : TEXT("M_Capa")));
}

void ADKBoneco::EspadaNaMao(bool bSim)
{
	if (bEspadaNaMao == bSim) return;
	bEspadaNaMao = bSim;
	Espada->AttachToComponent(Malha, FAttachmentTransformRules::SnapToTargetNotIncludingScale, bSim ? "EspadaMao" : "Bainha");
}

void ADKBoneco::Vestir(const dk::Ficha& F)
{
	const FString Id = DK::Texto(F.modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1); Pasta = TEXT("/Game/") + Nome; Quem = DK::Texto(F.id) + TEXT("_") + Id; Altura = F.altura; bSombra = !F.sombra.empty(); TempoVivo = 0.f;
	if (USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome))) Malha->SetSkeletalMeshAsset(M);
	Malha->EmptyOverrideMaterials(); MatPele = nullptr;
	if (UMaterialInterface* Mp = DK::Material(*(TEXT("M_") + Nome))) MatPele = Malha->CreateDynamicMaterialInstance(0, Mp);
	if (MatPele && Nome == TEXT("Boris")) { MatPele->SetScalarParameterValue("Poder", 1.f); MatPele->SetScalarParameterValue("FechaD", 0.f); MatPele->SetScalarParameterValue("FechaE", 0.f); MatPele->SetScalarParameterValue("Sangue", 0.f); }
	Malha->SetRelativeScale3D(FVector(Altura / 1.8f)); Capa->SetVisibility(F.capa); Capa->Vestir(Nome == TEXT("Mario") ? 2 : 0); Capa->Reiniciar();
	auto Forma = [&](const TCHAR* N) { return F.espada ? LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Pasta, N, N)) : nullptr; };
	Bainha->EmptyOverrideMaterials(); Espada->EmptyOverrideMaterials(); Bainha->SetStaticMesh(Forma(TEXT("SM_Bainha"))); Espada->SetStaticMesh(Forma(TEXT("SM_Espada")));
	MatAco = nullptr;
	if (F.espada)
	{
		if (Nome == TEXT("Mario")) // a espada dele acende no próprio desenho
		{
			if (UMaterialInterface* Me = DK::Material(TEXT("M_Espada_Mario"))) { MatAco = UMaterialInstanceDynamic::Create(Me, this); MatAco->SetScalarParameterValue("Forca", 0.75f); for (int32 i = 0; i < Espada->GetNumMaterials(); i++) Espada->SetMaterial(i, MatAco); }
		}
		else if (UMaterialInterface* Ma = DK::Material(TEXT("M_Aco")))
		{
			MatAco = UMaterialInstanceDynamic::Create(Ma, this);
			MatAco->SetVectorParameterValue("Cor", DK::CorLuz(F.corRaio));
			MatAco->SetScalarParameterValue("Forca", 3.2f);
			Espada->SetMaterial(FMath::Max(0, Espada->GetMaterialIndex("M_Espada_Aco")), MatAco);
		}
	}
	EspadaNaMao(Nome == TEXT("Mario")); // ele nunca a guarda antes de vencer
	Ensombrar(bSombra, Malha, Capa, Espada, Bainha);
#if WITH_EDITOR
	for (const UPrimitiveComponent* P : Pecas()) for (int32 i = 0; i < P->GetNumMaterials(); i++) if (UMaterialInterface* M = P->GetMaterial(i)) M->EnsureIsComplete(); // o retrato é uma foto só: tirada antes de o material compilar, o lutador ficava cinza para sempre
#endif
}

void ADKBoneco::Pose(const FString& Nome, float Parada)
{
	UAnimSequence* A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/Anim/%s.%s"), *Pasta, *Nome, *Nome));
	if (!A) { UE_LOG(LogTemp, Error, TEXT("Falta a animação %s/%s"), *Pasta, *Nome); return; }
	Malha->PlayAnimation(A, true); if (Parada >= 0.f) { Malha->SetPosition(Parada, false); Malha->Stop(); }
	Malha->TickAnimation(0.f, false); Malha->RefreshBoneTransforms();
}
void ADKBoneco::Mostrar(float Dt)
{
	TempoVivo += Dt;
	if (Capa->IsVisible()) Capa->Atualizar(Malha, Dt);
	if (MatPele)
	{
		// Vento suave oscilando Norte/Sul + respiração visual
		const float Onda = FMath::Sin(TempoVivo * 0.55f) * 0.55f + FMath::Sin(TempoVivo * 1.45f) * 0.35f;
		const float S = FMath::Sign(Onda), A = FMath::Clamp(FMath::Abs(Onda), 0.f, 1.f), Curva = S * A * A * (3.f - 2.f * A);
		MatPele->SetVectorParameterValue("Vento", FLinearColor(0.32f * Curva, 0.18f * Curva, 0.04f, 1.f));
		if (Quem.Contains(TEXT("boris")))
		{
			// Sharingan + Rinnegan acesos + piscada natural a cada ~4.2s
			const float Ciclo = FMath::Fmod(TempoVivo, 4.2f);
			const float Pisca = Ciclo < 0.16f ? FMath::Sin((Ciclo / 0.16f) * UE_PI) : 0.f;
			MatPele->SetScalarParameterValue("Poder", 1.f);
			MatPele->SetScalarParameterValue("FechaD", Pisca);
			MatPele->SetScalarParameterValue("FechaE", Pisca);
			MatPele->SetScalarParameterValue("VentoF", 0.22f);
			if (MatAco) MatAco->SetScalarParameterValue("Forca", 2.8f + 1.4f * (0.5f + 0.5f * FMath::Sin(TempoVivo * 11.f)));
		}
		else if (Quem.Contains(TEXT("raff")))
		{
			MatPele->SetScalarParameterValue("VentoF", 0.58f + 0.18f * FMath::Sin(TempoVivo * 3.2f));
		}
		else if (Quem.Contains(TEXT("mario")))
		{
			const float Sopro = 0.5f + 0.5f * FMath::Sin(TempoVivo * 2.3f + FMath::Sin(TempoVivo * 5.1f)); // as chamas da lâmina e os olhos respiram juntos
			MatPele->SetScalarParameterValue("VentoF", 0.2f); MatPele->SetScalarParameterValue("Olhos", 0.35f + 0.35f * Sopro); MatPele->SetScalarParameterValue("Chama", 0.12f);
			if (MatAco) MatAco->SetScalarParameterValue("Forca", 0.7f + 0.45f * Sopro);
		}
	}
}
bool ADKBoneco::Nitido(bool& bChegando) const
{
	TSet<UStreamableRenderAsset*> Tudo; Tudo.Add(Malha->GetSkeletalMeshAsset()); Tudo.Add(Espada->GetStaticMesh()); Tudo.Add(Bainha->GetStaticMesh());
	for (const UPrimitiveComponent* P : Pecas()) for (int32 i = 0; i < P->GetNumMaterials(); i++) if (const UMaterialInterface* M = P->GetMaterial(i)) { TArray<UTexture*> T; M->GetUsedTextures(T); for (UTexture* X : T) Tudo.Add(X); }
	bool bInteiro = true; bChegando = false;
	for (UStreamableRenderAsset* A : Tudo) if (A && A->IsStreamable()) { A->SetForceMipLevelsToBeResident(30.f); bInteiro &= A->IsFullyStreamedIn(); bChegando |= A->HasPendingInitOrStreaming(); }
	return bInteiro;
}
FVector ADKBoneco::Cabeca() const { return Malha->GetSocketLocation("Head"); }

/* ===== palco ===== */
ADKPalco::ADKPalco()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	Camera = CreateDefaultSubobject<USceneCaptureComponent2D>("Camera"); Camera->SetupAttachment(RootComponent);
	Camera->bCaptureEveryFrame = Camera->bCaptureOnMovement = false; Camera->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR; Camera->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList; Camera->bUseCustomProjectionMatrix = true;
	Sol = CreateDefaultSubobject<UDirectionalLightComponent>("Sol"); Sol->SetupAttachment(RootComponent); Sol->SetMobility(EComponentMobility::Movable); Sol->SetVisibility(false); Sol->SetCastShadows(true);
	Sol->LightSourceAngle = 3.2f; Sol->ContactShadowLength = 8.f; Sol->ContactShadowLengthInWS = true; Sol->ContactShadowCastingIntensity = 0.65f;
	Contraluz = CreateDefaultSubobject<UPointLightComponent>("Contraluz"); Contraluz->SetupAttachment(RootComponent); Contraluz->SetMobility(EComponentMobility::Movable); Contraluz->SetVisibility(false);
	Contraluz->IntensityUnits = ELightUnits::Candelas; Contraluz->SetAttenuationRadius(1200.f); Contraluz->SetCastShadows(false);
	for (ULightComponent* L : { static_cast<ULightComponent*>(Sol.Get()), static_cast<ULightComponent*>(Contraluz.Get()) }) { L->LightingChannels.bChannel0 = false; L->LightingChannels.bChannel1 = true; }
}

void ADKPalco::BeginPlay()
{
	Super::BeginPlay();
	FEngineShowFlags& F = Camera->ShowFlags; F.SetFog(false); F.SetAtmosphere(false); F.SetMotionBlur(false); F.SetBloom(false); F.SetLumenGlobalIllumination(false); F.SetLumenReflections(false); F.SetAmbientOcclusion(true); F.SetTemporalAA(false); F.SetDecals(false); F.SetDynamicShadows(true); F.SetVolumetricFog(false);
	for (int32 i = 0; i < 2; i++)
	{
		Bonecos[i] = GetWorld()->SpawnActor<ADKBoneco>(No(i * 12, 0, 0), FRotator::ZeroRotator); Fotos[i] = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Palco")), this);
	}
	Noite = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Noite")), this);
}
void ADKPalco::EndPlay(const EEndPlayReason::Type M) { if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->bDisableWorldRendering = false; Super::EndPlay(M); }

UTextureRenderTarget2D* ADKPalco::Tela(int32 L, int32 A)
{
	UTextureRenderTarget2D* R = NewObject<UTextureRenderTarget2D>(this); R->RenderTargetFormat = RTF_RGBA16f; R->ClearColor = FLinearColor(0, 0, 0, 1); R->bAutoGenerateMips = false; R->InitAutoFormat(L, A); R->UpdateResourceImmediate(true); return R;
}

/** acende as luzes desta foto, enquadra e fotografa na hora. X0 e X1: o que aparece dos lados, em meias alturas da tela */
void ADKPalco::Tirar(ADKBoneco* B, UTextureRenderTarget2D* Alvo, const FTiro& T)
{
	Sol->SetVisibility(true); Sol->SetIntensity(T.Sol); Sol->SetWorldRotation((T.SolAlvo - T.SolDe).Rotation());
	Contraluz->SetVisibility(T.ForcaContra > 0.f); Contraluz->SetIntensity(T.ForcaContra); Contraluz->SetLightColor(T.CorContra, false); Contraluz->SetWorldLocation(T.Contra);
	if (Arena) Arena->LuzDoPalco(T.Ceu);
	Camera->ShowOnlyComponents.Reset(); for (UPrimitiveComponent* P : B->Pecas()) Camera->ShowOnlyComponents.Add(P);
	const double t = FMath::Tan(FMath::DegreesToRadians(T.Fov / 2.0)), L = T.X0 * t, R = T.X1 * t;
	Camera->CustomProjectionMatrix = FMatrix(FPlane(2 / (R - L), 0, 0, 0), FPlane(0, 1 / t, 0, 0), FPlane(-(R + L) / (R - L), 0, 0, 1), FPlane(0, 0, 5, 0));
	Camera->TextureTarget = Alvo; Camera->CaptureScene(); Tirou++; bAceso = true;
}

void ADKPalco::Fechar()
{
	if (!bAceso) return; bAceso = false; Sol->SetVisibility(false); Contraluz->SetVisibility(false); if (Arena) Arena->LuzDoPalco(-1.f);
	for (ADKBoneco* B : Bonecos) B->SetActorHiddenInGame(false);
	Acordar(false);
}
void ADKPalco::Acordar(bool bSim) { for (ADKBoneco* B : Bonecos) if (B && B->Malha->IsComponentTickEnabled() != bSim) B->Malha->SetComponentTickEnabled(bSim); }

/* ===== retratos ===== */
void ADKPalco::PedirRetratos() { for (const dk::Ficha& F : DK::Dados()->fichas) { Fila.Add(DK::Texto(F.id)); Fila.Add(TEXT("darkatos_") + DK::Texto(F.id)); } Espera = 0; }
UMaterialInstanceDynamic* ADKPalco::Retrato(const FString& Chave, bool bApagado) const { const TObjectPtr<UMaterialInstanceDynamic>* M = MatRetratos.Find(bApagado ? Chave + TEXT("!") : Chave); return M ? M->Get() : nullptr; }

/** um por vez: veste e fotografa a cada quadro, sempre por cima, até a pose, as texturas e a luz assentarem; vale a última foto. Uma foto só não basta: na primeira a placa ainda está preparando a luz e o lutador sai preto. Devolve true enquanto faltar algum */
bool ADKPalco::Retratar()
{
	if (Fila.IsEmpty()) return false; Acordar(true);
	const FString Chave = Fila[0], Id = Chave.StartsWith(TEXT("darkatos_")) ? Chave.Mid(9) : Chave; ADKBoneco* B = Bonecos[0]; const dk::Ficha* F = DK::Dados()->ficha(DK::Simples(Id)); bVitrine = false; Mostrando[0].Reset();
	const double Agora = FPlatformTime::Seconds();
	if (Espera == 0) { Desde = Agitado = Agora; Calmos = 0; B->Vestir(Id == Chave ? *F : dk::chefao(*F)); B->SetActorLocation(No(0, 0, 0)); Virar(B, 0, 1); if (Id == TEXT("dedos")) B->Pose(TEXT("Pose_Heroi")); else B->Pose(TEXT("Repouso"), 0.f); }
	B->Mostrar(1.f / 60); Espera++;
	const FVector H = B->Cabeca() + FVector(0, 0, 7); FTiro T; T.Fov = 20.f; T.X0 = -1.25f; T.X1 = 1.25f; T.Olho = H + Vai(0.35, 0.05, 1.35); T.SolAlvo = H; T.SolDe = H + Vai(2, 3, 4); T.Sol = 2.1f; T.Ceu = 1.f;
	TObjectPtr<UTextureRenderTarget2D>& R = Retratos.FindOrAdd(Chave); if (!R) R = Tela(480, 384); Camera->SetWorldLocationAndRotation(T.Olho, (H - T.Olho).Rotation()); Tirar(B, R, T);
	bool bChegando = false; const bool bNitido = B->Nitido(bChegando); 
	const int32 Vindo = bNitido ? 0 : IStreamingManager::Get().StreamAllResources(0.5f); // com o disco frio o Unreal demora a pedir as texturas: aqui ele pede e espera na hora
	if (bChegando || Vindo > 0 || DKQualidade::Faltam() > 0) { Agitado = Agora; Calmos = 0; } else Calmos++;
	// na qualidade baixa a textura pode nunca chegar inteira: aí vale um tempo sem nada novo. O primeiro espera mais, pela luz
	const bool bPronto = Calmos >= 12 && Agora - Agitado >= (!bNitido ? 1.5 : MatRetratos.IsEmpty() ? 0.6 : 0.0); if (!bPronto && Agora - Desde < (DKQualidade::Faltam() > 0 ? 60.0 : 8.0)) return true;
	Borrados += !bNitido;
	for (bool bApagado : { false, true }) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Palco")), this); M->SetTextureParameterValue("Foto", R); M->SetScalarParameterValue("Cinza", bApagado); MatRetratos.Add(bApagado ? Chave + TEXT("!") : Chave, M); }
	Fila.RemoveAt(0); Espera = 0; return true;
}

float ADKPalco::Claridade(const FString& Chave) const
{
	const TObjectPtr<UTextureRenderTarget2D>* R = Retratos.Find(Chave); TArray<FLinearColor> Cores; FReadSurfaceDataFlags Como(RCM_MinMax); Como.SetLinearToGamma(false);
	if (!R || !(*R)->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Cores, Como)) return 0.f;
	double Soma = 0; int32 N = 0; for (const FLinearColor& C : Cores) if (C.A < 0.5f) { Soma += FMath::Clamp(C.GetLuminance(), 0.f, 1.f); N++; } // o vazio vem com 1 na transparência
	return N ? Soma / N : 0.f;
}

void ADKPalco::PoseDeMenu(ADKBoneco* B) { B->Pose(B->Quem.EndsWith(TEXT("dedos")) ? TEXT("Pose_Heroi") : TEXT("Repouso")); }

/* ===== menu principal ===== */
void ADKPalco::VestirDupla()
{
	// Menu principal: Boris (primeiro plano direito, espada normal na mão) + Raff (segundo plano esquerdo, no rochedo)
	Dupla[0] = 2; Dupla[1] = 3;
	for (int32 i = 0; i < 2; i++) { if (const dk::Ficha* F = Ficha(Dupla[i])) Bonecos[i]->Vestir(*F); Bonecos[i]->SetActorLocation(No(i * 12, 0, 0)); Mostrando[i].Reset(); }
	Bonecos[0]->Pose(TEXT("Repouso")); Bonecos[0]->EspadaNaMao(true);
	Bonecos[1]->Pose(TEXT("Carrega_Ki"));
	Virar(Bonecos[0], -0.22, 1); Virar(Bonecos[1], 0.16, 1);
	if (const dk::Ficha* F = Ficha(Dupla[0])) CorNoite = FMath::Lerp(DK::Cor(F->corMenu), DK::Cor("#7a2bff"), 0.45f);
}
void ADKPalco::NovaDupla(bool bRaio)
{
	Dupla[0] = 2; Dupla[1] = 3;
	TempoDupla = 0.f; if (bRaio) Raio = 1.f; bVitrine = false;
}
void ADKPalco::Preparar(int32 i, float Larg, float Escala)
{
	FVector2D T(1920, 1080); if (const UGameViewportClient* V = GetWorld()->GetGameViewport()) V->GetViewportSize(T);
	// a foto é maior que o lugar dela na tela: encolher alisa as beiradas
	const float K = (DKQualidade::Atual() == 0 ? 1.5f : T.Y > 1200 ? 1.5f : 2.f) * Escala; const int32 A = FMath::Clamp(FMath::RoundToInt(T.Y * K / 8) * 8, 256, 2880), L = FMath::Clamp(FMath::RoundToInt(A * Larg / 1080 / 8) * 8, 64, 4096);
	if (!Alvos[i]) Alvos[i] = Tela(L, A); else if (Alvos[i]->SizeX != L || Alvos[i]->SizeY != A) Alvos[i]->ResizeTarget(L, A);
	Fotos[i]->SetTextureParameterValue("Foto", Alvos[i]); LFoto[i] = Larg;
}
void ADKPalco::Vitrine(float Dt, float Larg)
{
	Acordar(true); Relogio += Dt; TempoDupla += Dt; Raio *= FMath::Exp(-3.2f * Dt);
	if (!bVitrine) { bVitrine = true; VestirDupla(); }
	const float t = TempoDupla, Luz = Suave((t - 0.08f) / 0.55f); const bool bEmPe = Larg / 1080.f < 1.15f;
	const dk::Ficha *F0 = Ficha(Dupla[0]), *F1 = Ficha(Dupla[1]); if (!F0 || !F1) return;
	Noite->SetScalarParameterValue("Tempo", Relogio); Noite->SetScalarParameterValue("Asp", Larg / 1080.f); Noite->SetScalarParameterValue("Raio", Raio); Noite->SetVectorParameterValue("Pe", FLinearColor(0.72f, 0.13f, 1, 1)); Noite->SetVectorParameterValue("Cor", CorNoite);
	// Movimento sutil e vivo no menu: Boris olha devagar de um lado pro outro pronto pra batalha
	Virar(Bonecos[0], -0.22 + 0.12 * FMath::Sin(Relogio * 0.65f), 1.0);
	Virar(Bonecos[1], 0.14 + 0.05 * FMath::Sin(Relogio * 0.45f), 1.0);
	for (ADKBoneco* B : Bonecos) B->Mostrar(Dt);
	// 1. BORIS (primeiro plano à direita, sobre o pedestal vulcânico, luz de lava + contraluz violeta)
	{
		FTiro T; const double Alto = 1.8 / 0.72; T.Olho = No(0, 0.44 * Alto, Alto / (2 * FMath::Tan(FMath::DegreesToRadians(11.0)))); T.SolAlvo = No(0, 1.05, 0); T.SolDe = No(-8, 12, 11); T.Sol = 2.6f * Luz; T.Ceu = 0.06f + 0.45f * Luz + 0.2f * Raio;
		T.Contra = No(0.85, F0->altura + 0.15, -0.75); T.CorContra = DK::Cor("#9a55ff"); T.ForcaContra = 5.5f * Luz + 5.f * Raio; T.X0 = -0.95f; T.X1 = 0.95f;
		const float Xc = bEmPe ? 0.62f : 0.76f; XFoto[0] = Xc * Larg - 486; Preparar(0, 972, 1.f);
		Camera->SetWorldLocationAndRotation(T.Olho, FRotator(0, -90, 0)); Tirar(Bonecos[0], Alvos[0], T);
	}
	if (bEmPe) { LFoto[1] = 0; return; }
	// 2. RAFF (segundo plano centro-esquerda, em cima do rochedo flutuante com contraluz verde de Ki)
	{
		FTiro T; const double Alto = F1->altura / 0.42; T.Olho = No(12, 0.36 * Alto, Alto / (2 * FMath::Tan(FMath::DegreesToRadians(11.0)))); T.SolAlvo = No(12, 1.0, 0); T.SolDe = No(4, 11, 12); T.Sol = 2.2f * Luz; T.Ceu = 0.05f + 0.38f * Luz;
		T.Contra = No(12, F1->altura * 0.65, -0.85); T.CorContra = DK::Cor("#3dff4c"); T.ForcaContra = 6.5f * Luz; T.X0 = -0.75f; T.X1 = 0.75f;
		XFoto[1] = 0.435f * Larg - 340.f; Preparar(1, 680.f, 0.85f);
		Camera->SetWorldLocationAndRotation(T.Olho, FRotator(0, -90, 0)); Tirar(Bonecos[1], Alvos[1], T);
	}
}

/* ===== escolha ===== */
void ADKPalco::Bustos(float Dt, float Larg, const FBusto (&B)[2])
{
	bVitrine = false; Acordar(true);
	for (int32 i = 0; i < 2; i++)
	{
		const dk::Ficha* F = B[i].F; const float s = i ? 1.f : -1.f; LFoto[i] = 0.f;
		if (F) { const FString Q = DK::Texto(F->id) + TEXT("_") + DK::Texto(F->modelo); if (Mostrando[i] != Q) { Troca[i] += Dt; if (Mostrando[i].IsEmpty() || Troca[i] >= 0.09f) { Mostrando[i] = Q; Troca[i] = 0.f; Entrada[i] = 1.f; Bonecos[i]->Vestir(*F); PoseDeMenu(Bonecos[i]); Bonecos[i]->SetActorLocation(No(4 * s, 0, 0)); Virar(Bonecos[i], -0.62 * s, 1); } } else Troca[i] = 0.f; }
		if (Mostrando[i].IsEmpty()) continue;
		Entrada[i] *= FMath::Exp(-9.f * Dt); Bonecos[i]->Mostrar(Dt);
		const double e = Bonecos[i]->Altura / 1.8; const FVector C = Bonecos[i]->Cabeca(); const double Px = 4 * s, Cy = (C.Z - Base.Z) / 100, x = Px + s * Entrada[i] * 0.9, y0 = Cy - 0.03 * e, d = 2.15 * e, k = B[i].Luz;
		FTiro T; T.Olho = No(x, y0 - 0.03, d); T.SolAlvo = C; T.SolDe = C + Vai(-14 * s, 11, 13); T.Sol = 2.9f * k; T.Ceu = 0.55f * k + 0.05f; T.Contra = No(Px + 0.75 * s, Cy + 0.35, -0.55);
		T.CorContra = Bonecos[i]->bSombra ? DK::Cor("#ff2a08") : F ? DK::Cor(F->corRaio) : FLinearColor::White; T.ForcaContra = B[i].bSorteio ? 1.5f : 5.f * k; const float E = FMath::Max(960.f, Larg * 0.5f); T.X0 = -E / 1080; T.X1 = E / 1080;
		Preparar(i, E, 1.f); Camera->SetWorldLocationAndRotation(T.Olho, (No(x, y0, 0) - T.Olho).Rotation()); Tirar(Bonecos[i], Alvos[i], T);
	}
}
