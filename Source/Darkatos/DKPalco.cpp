#include "DKPalco.h"
#include "DKArena.h"
#include "DKCapa.h"
#include "DKGuarda.h"
#include "DKPonte.h"
#include "DKVisual.h"
#include "Animation/AnimSequence.h"
#include "DKAnim.h"
#include "DKMovimento.h"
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
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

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
	if (const int32 i = FMath::Max3(Malha->GetMaterialIndex("M_Cabelo"), Malha->GetMaterialIndex("M_Cabelo_Soberano"), Malha->GetMaterialIndex("M_Cabelo_Boris")); i != INDEX_NONE) // o cabelo de fitas escurece no próprio material
	{
		Malha->SetOverlayMaterial(bLiga ? DK::Material(TEXT("M_Nada")) : nullptr, true, i); UMaterialInstanceDynamic* Mc = Cast<UMaterialInstanceDynamic>(Malha->GetMaterial(i)); if (!Mc && bLiga) Mc = Malha->CreateDynamicMaterialInstance(i); if (Mc) Mc->SetScalarParameterValue("Sombra", bLiga ? 1.f : 0.f);
	}
	for (const FName SlotMask : { FName("M_Marcao_Sobrancelha_Studio"), FName("M_Marcao_Cilios_Studio"), FName("M_Marcao_Cornea_Studio") })
		if (const int32 i = Malha->GetMaterialIndex(SlotMask); i != INDEX_NONE) Malha->SetOverlayMaterial(bLiga ? DK::Material(TEXT("M_Nada")) : nullptr, true, i);
	Malha->SetOverlayMaterial(M); Espada->SetOverlayMaterial(M); Bainha->SetOverlayMaterial(M); Capa->SetMaterial(0, DK::Material(bLiga ? TEXT("M_Capa_Sombra") : Capa->Mario() ? TEXT("M_Capa_Mario") : Capa->Roveda() ? TEXT("M_Capa_Roveda") : TEXT("M_Capa")));
}

void ADKBoneco::LuzDosOlhos(float Quanto) { if (MatGlobo) MatGlobo->SetScalarParameterValue("Luz", bSombra ? 0.f : Quanto); }

void ADKBoneco::AtualizarQualidade()
{
	if (!Malha) return;
	if (!(bRosto || bRostoARKit)) { Malha->SetForcedLOD(Pasta.StartsWith(TEXT("/Game/Lee")) ? 1 : 0); return; }
	const int32 iD = Malha->GetMaterialIndex("M_Cabelo"), iS = Malha->GetMaterialIndex("M_Cabelo_Soberano"), iB = Malha->GetMaterialIndex("M_Cabelo_Boris");
	if (const int32 i = iS != INDEX_NONE ? iS : iB != INDEX_NONE ? iB : iD; i != INDEX_NONE)
	{
		const TCHAR* BaseNome = iS != INDEX_NONE ? TEXT("M_Cabelo_Soberano") : iB != INDEX_NONE ? TEXT("M_Cabelo_Boris") : TEXT("M_Cabelo");
		const TCHAR* Nome = DKQualidade::CabeloLeve()
			? (iS != INDEX_NONE ? TEXT("M_Cabelo_Soberano_Leve") : iB != INDEX_NONE ? TEXT("M_Cabelo_Boris_Leve") : TEXT("M_Cabelo_Leve"))
			: BaseNome;
		UMaterialInterface* Base = DK::Material(Nome); if (!Base) Base = DK::Material(BaseNome);
		if (Base) if (UMaterialInstanceDynamic* Mc = Malha->CreateDynamicMaterialInstance(i, Base)) { Mc->SetScalarParameterValue("Sombra", bSombra ? 1.f : 0.f); if (Pasta == TEXT("/Game/Raff")) Mc->SetScalarParameterValue("Louro", 1.f); if (Pasta == TEXT("/Game/Mario") || Pasta == TEXT("/Game/Roveda")) Mc->SetScalarParameterValue("Castanho", 1.f); }
	}
	Malha->SetForcedLOD(1); // nos retratos/menu (1 ou 2 bonecos sem arena), garante LOD0 para manter cílios, bigode e olhos lisos mesmo com LODBias=1; PCs fracos ainda usam M_Cabelo*_Leve
}

void ADKBoneco::EspadaNaMao(bool bSim)
{
	if (bEspadaNaMao == bSim) return;
	bEspadaNaMao = bSim;
	Espada->AttachToComponent(Malha, FAttachmentTransformRules::SnapToTargetNotIncludingScale, bSim ? "EspadaMao" : "Bainha"); Espada->SetRelativeRotation(bSim ? FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(28.f)) * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-8.f)) * FDKGuarda::Vira(FDKGuarda::Punho) : FQuat::Identity); // na mão, o gume para a frente; e aberta para fora, que no clipe do menu (Repouso) ela entrava na coxa
}

void ADKBoneco::Vestir(const dk::Ficha& F)
{
	const FString Id = DK::Texto(F.modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1); Pasta = TEXT("/Game/") + Nome; Quem = DK::Texto(F.id) + TEXT("_") + Id; Altura = F.altura; bSombra = !F.sombra.empty(); TempoVivo = 0.f;
	USkeletalMesh* Modelo = nullptr;
	// Usa diretamente /Game/Lee/SK_Lee com a cabeca 3D real do Hyper3D (M_Rosto_Marco no slot 1)
	if (!Modelo) Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome));
	if (Modelo) Malha->SetSkeletalMeshAsset(Modelo);
	Malha->EmptyOverrideMaterials(); MatPele = nullptr;
	if (Pasta != TEXT("/Game/Marcao_V2"))
		if (UMaterialInterface* Mp = DK::Material(*(TEXT("M_") + Nome))) MatPele = Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex(*(TEXT("M_") + Nome))), Mp);
	Malha->ClearMorphTargets();
	bRosto = Malha->GetSkeletalMeshAsset() && Malha->GetSkeletalMeshAsset()->FindMorphTarget(TEXT("Abre")) != nullptr;
	bRostoARKit = !bRosto && Malha->GetSkeletalMeshAsset() && Malha->GetSkeletalMeshAsset()->FindMorphTarget(TEXT("jawOpen")) != nullptr && Malha->GetSkeletalMeshAsset()->FindMorphTarget(TEXT("mouthSmileLeft")) != nullptr;
	const int32 iGlobo = (bRosto || bRostoARKit) ? FMath::Max(FMath::Max3(Malha->GetMaterialIndex("M_Olho"), Malha->GetMaterialIndex("M_Olho_Boris"), Malha->GetMaterialIndex("M_Marcao_Olho_Studio")), Malha->GetMaterialIndex("M_Olho_Lee")) : INDEX_NONE; MatGlobo = iGlobo == INDEX_NONE ? nullptr : Malha->CreateDynamicMaterialInstance(iGlobo);
	const int32 iBoca = (bRosto || bRostoARKit) ? Malha->GetMaterialIndex("M_Boca") : INDEX_NONE; MatBoca = iBoca == INDEX_NONE ? nullptr : Malha->CreateDynamicMaterialInstance(iBoca);
	const int32 iRosto = bRostoARKit ? Malha->GetMaterialIndex("M_Rosto_Marco") : INDEX_NONE; MatRosto = iRosto == INDEX_NONE ? nullptr : Malha->CreateDynamicMaterialInstance(iRosto);
	if (Nome == TEXT("Boris")) for (UMaterialInstanceDynamic* Mx : { MatPele.Get(), MatGlobo.Get() }) if (Mx) { Mx->SetScalarParameterValue("Poder", 1.f); Mx->SetScalarParameterValue("FechaD", 0.f); Mx->SetScalarParameterValue("FechaE", 0.f); Mx->SetScalarParameterValue("Sangue", 0.f); }
	Malha->SetRelativeScale3D(FVector(Altura / 1.8f)); Capa->SetVisibility(F.capa); Capa->Vestir(Nome == TEXT("Mario") ? 2 : Nome == TEXT("Roveda") ? 3 : Nome == TEXT("Soberano") ? 1 : 0); Capa->Bainha = F.espada ? Bainha.Get() : nullptr; Capa->Reiniciar();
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
	{ FDKGuarda G; if (Nome == TEXT("Mario")) { G.Ler(Malha->GetSkeletalMeshAsset(), true); G.Cai = FDKGuarda::CaiMario; } const FTransform C = G.Caida(); Bainha->SetRelativeLocationAndRotation(C.GetLocation(), C.GetRotation()); } // a bainha vazia pende embaixo da capa, como na luta
	AtualizarQualidade();
	Ensombrar(bSombra, Malha, Capa, Espada, Bainha);
#if WITH_EDITOR
	for (const UPrimitiveComponent* P : Pecas()) for (int32 i = 0; i < P->GetNumMaterials(); i++) if (UMaterialInterface* M = P->GetMaterial(i)) M->EnsureIsComplete(); // o retrato é uma foto só: tirada antes de o material compilar, o lutador ficava cinza para sempre
#endif
}

void ADKBoneco::Pose(const FString& Nome, float Parada)
{
	UAnimSequence* A = nullptr;
	if (Pasta == TEXT("/Game/Marcao_V2"))
	{
		A = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Marcao_V2/Animations/AS_Idle_Expressions.AS_Idle_Expressions"));
	}
	else
	{
		A = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/Anim/%s.%s"), *Pasta, *Nome, *Nome));
	}
	bImpoe = false; if (!A) { UE_LOG(LogTemp, Error, TEXT("Falta a animação %s/%s"), *Pasta, *Nome); return; }
	if (FDKMusculo M; M.Ler(Malha->GetSkeletalMeshAsset()), M.Tem()) // com musculatura, quem toca o clipe é o mesmo UDKAnim da luta: ele gira o deltoide e põe as formas
	{
		Malha->SetAnimationMode(EAnimationMode::AnimationBlueprint); Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
		if (UDKAnim* T = Cast<UDKAnim>(Malha->GetAnimInstance()))
		{
			bImpoe = Parada < 0.f && Pasta == TEXT("/Game/Roveda"); T->bMaos = false; T->bSeco = true; // o retrato do placar, parado, continua no clipe
			if (bImpoe) { T->LerCorpo(Malha->GetSkeletalMeshAsset()); Impor(); } else { T->LerMusculo(Malha->GetSkeletalMeshAsset()); T->Camadas.Reset(); if (Parada >= 0.f) T->Marcar(A, Parada, 0.f, true); else T->Tocar(A, true, 0.f); }
		}
	}
	else { Malha->PlayAnimation(A, true); if (Parada >= 0.f) { Malha->SetPosition(Parada, false); Malha->Stop(); } }
	Malha->TickAnimation(0.f, false); Malha->RefreshBoneTransforms();
}
void ADKBoneco::Impor()
{
	UDKAnim* const T = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!T) return;
	FDKPose P = FDKAcervo::Pegar().Pose(TEXT("rov_impoe")); FDKMao Ergue = FDKMao::Pegar(TEXT("garra")); const float R = FMath::Sin(TempoVivo * 1.5f), R2 = FMath::Sin(TempoVivo * 1.5f - 0.8f), B = FMath::Sin(TempoVivo * 0.55f); // respira fundo e devagar; a mão que segura o metal no ar sobe e desce um pouco depois do peito
	P[dkp::TroncoFrente] -= 1.3f * R; P[dkp::CabecaFrente] += 1.1f * R2; P[dkp::TroncoGira] += 1.1f * B; P[dkp::CabecaGira] -= 1.1f * B; P[dkp::QuadrilZ] += 0.35f * R;
	P[dkp::D(dkp::OmbroSobe)] += 1.2f * R; P[dkp::E(dkp::OmbroSobe)] += 1.2f * R; P[dkp::D(dkp::BracoFrente)] += 2.2f * R2; P[dkp::D(dkp::Cotovelo)] += 1.8f * R2; P[dkp::E(dkp::BracoAbre)] += 0.8f * R;
	for (int32 i = 0; i < 4; i++) { const float F = 4.f * FMath::Sin(TempoVivo * 1.1f - 0.45f * i); Ergue.Dobra(i, 0.5f * F, F, 0.6f * F); }
	T->Mostrar(P, 0.f); T->MostrarMaos(Ergue, FDKMao::Pegar(TEXT("punho")));
}
void ADKBoneco::Mostrar(float Dt)
{
	TempoVivo += Dt; if (bImpoe) Impor();
	if (Capa->IsVisible()) Capa->Atualizar(Malha, Dt);
	float BateMenu = 0.f;
	if (bRosto) // no menu ele encara a tela: sobrancelha um pouco baixa, pisca de vez em quando
	{
		const float Ciclo = FMath::Fmod(TempoVivo + 1.3f, 3.7f); BateMenu = Ciclo < 0.18f ? FMath::Sin(Ciclo / 0.18f * UE_PI) : 0.f;
		Malha->SetMorphTarget("Pisca", BateMenu); Malha->SetMorphTarget("Franze", 0.32f + 0.08f * FMath::Sin(TempoVivo * 0.7f)); Malha->SetMorphTarget("Aperta", 0.18f * (1.f - BateMenu)); Malha->SetMorphTarget("Sorri", 0.14f + 0.08f * FMath::Sin(TempoVivo * 0.43f));
	}
	else if (bRostoARKit) // novo Marcao no menu/selecao: olhar vivo, piscada natural e sorriso confiante sutil! O Raff encara sério, de testa mais fechada
	{
		const bool bMario = Pasta == TEXT("/Game/Mario"), bRoveda = Pasta == TEXT("/Game/Roveda"), bRaff = bMario || bRoveda || Pasta == TEXT("/Game/Raff"); /* nos três o rosto é do mesmo material do corpo */ UMaterialInstanceDynamic* const Rugas = bRaff ? MatPele.Get() : MatRosto.Get();
		const float Ciclo = FMath::Fmod(TempoVivo + 1.1f, 3.9f), Bate = Ciclo < 0.17f ? FMath::Sin(Ciclo / 0.17f * UE_PI) : 0.f;
		const float Sorri = bRoveda ? 0.f : bMario ? 0.20f + 0.07f * FMath::Sin(TempoVivo * 0.43f) : bRaff ? 0.09f + 0.05f * FMath::Sin(TempoVivo * 0.43f) : 0.24f + 0.08f * FMath::Sin(TempoVivo * 0.55f), Testa = (bRoveda ? 0.94f : bRaff ? 0.32f : 0.14f) + 0.06f * FMath::Sin(TempoVivo * 0.7f);
		Malha->SetMorphTarget("eyeBlinkLeft", Bate); Malha->SetMorphTarget("eyeBlinkRight", Bate);
		Malha->SetMorphTarget("eyeSquintLeft", 0.18f * (1.f - Bate)); Malha->SetMorphTarget("eyeSquintRight", 0.18f * (1.f - Bate));
		if (bRoveda) for (const TCHAR* L : { TEXT("Left"), TEXT("Right") }) { Malha->SetMorphTarget(*(FString(TEXT("eyeSquint")) + L), 0.38f * (1.f - Bate)); Malha->SetMorphTarget(*(FString(TEXT("noseSneer")) + L), 0.28f); Malha->SetMorphTarget(*(FString(TEXT("mouthFrown")) + L), 0.16f); } // severo: aperta os olhos e não sorri
		Malha->SetMorphTarget("browDownLeft", Testa); Malha->SetMorphTarget("browDownRight", Testa);
		Malha->SetMorphTarget("mouthSmileLeft", Sorri); Malha->SetMorphTarget("mouthSmileRight", Sorri * 0.78f);
		Malha->SetMorphTarget("cheekSquintLeft", Sorri * 0.45f); Malha->SetMorphTarget("cheekSquintRight", Sorri * 0.38f);
		if (Rugas) { Rugas->SetScalarParameterValue(bRaff ? "Franze" : "Raiva", Testa); Rugas->SetScalarParameterValue("Riso", Sorri); Rugas->SetScalarParameterValue("Fecha", 0.6f * Sorri); if (MatGlobo) { MatGlobo->SetScalarParameterValue("FechaD", Bate); MatGlobo->SetScalarParameterValue("FechaE", Bate); } }
	}
	if (MatPele)
	{
		// Vento suave oscilando Norte/Sul + respiração visual
		const float Onda = FMath::Sin(TempoVivo * 0.55f) * 0.55f + FMath::Sin(TempoVivo * 1.45f) * 0.35f;
		const float S = FMath::Sign(Onda), A = FMath::Clamp(FMath::Abs(Onda), 0.f, 1.f), Curva = S * A * A * (3.f - 2.f * A);
		MatPele->SetVectorParameterValue("Vento", FLinearColor(0.32f * Curva, 0.18f * Curva, 0.04f, 1.f));
		if (Quem.Contains(TEXT("boris")))
		{
			// Sharingan + Rinnegan acesos + piscada natural (no rosto novo, em sincronia com as pálpebras 3D)
			const float Ciclo = FMath::Fmod(TempoVivo, 4.2f);
			const float Pisca = bRosto ? BateMenu : (Ciclo < 0.16f ? FMath::Sin((Ciclo / 0.16f) * UE_PI) : 0.f);
			for (UMaterialInstanceDynamic* Mx : { MatPele.Get(), MatGlobo.Get() }) if (Mx)
			{
				Mx->SetScalarParameterValue("Poder", 1.f);
				Mx->SetScalarParameterValue("FechaD", Pisca);
				Mx->SetScalarParameterValue("FechaE", Pisca);
			}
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
			MatPele->SetScalarParameterValue("VentoF", 0.2f); if (MatGlobo) MatGlobo->SetScalarParameterValue("Olhos", 0.35f + 0.35f * Sopro); MatPele->SetScalarParameterValue("Chama", 0.12f);
			if (MatAco) MatAco->SetScalarParameterValue("Forca", 0.7f + 0.45f * Sopro);
		}
	}
}
void ADKBoneco::Careta(const FCareta& C)
{
	// gente com raiva não escancara: o lábio fica tenso e colado no dente, o canto vai para dentro (AU 22 e 23) e quem trabalha é a testa, o nariz e a pálpebra
	const float Junta = 1.f - C.Fecha, Pisca = 0.72f * C.Dor, Abre = FMath::Clamp(0.52f * C.Grito + 0.07f * C.Dor, 0.f, 0.55f) * Junta, Franze = FMath::Max3(C.Raiva, C.Grito, 0.8f * C.Dor), Dentes = FMath::Max(FMath::Lerp(0.46f * C.Raiva, 0.20f, FMath::Min(1.f, C.Grito)), FMath::Max(0.55f * C.Dor, 0.42f * C.Riso)) * Junta, Aperta = FMath::Max(0.30f * C.Raiva, 0.42f * C.Grito) * (1.f - C.Dor) * (1.f - C.Arregala), Bico = (0.42f * C.Grito + 0.16f * C.Raiva) * (1.f - C.Riso) * Junta;
	auto Poe = [this](const TCHAR* N, float V) { Malha->SetMorphTarget(N, FMath::Clamp(V, -0.5f, 1.9f)); }; // acima de 1 exagera a forma, abaixo de zero abre mais o olho
	if (bRosto)
	{
		Poe(TEXT("Abre"), Abre); Poe(TEXT("Dentes"), Dentes); Poe(TEXT("Franze"), 1.75f * Franze); Poe(TEXT("Ergue"), 0.25f * C.Dor); Poe(TEXT("Pisca"), C.Dor > 0.05f ? 0.85f * C.Dor : -0.10f * C.Grito - 0.42f * C.Arregala); Poe(TEXT("Aperta"), Aperta); Poe(TEXT("Sorri"), 0.8f * C.Riso); Poe(TEXT("Bico"), Bico);
	}
	else if (bRostoARKit)
	{
		for (const TCHAR* L : { TEXT("Left"), TEXT("Right") })
		{
			auto Um = [&](const TCHAR* N, float V) { Poe(*(FString(N) + L), V); }; const float Lado = L[0] == TEXT('L') ? 1.f : 0.72f; // nenhuma cara de raiva é igual dos dois lados
			Um(TEXT("browDown"), Franze); Um(TEXT("browOuterUp"), 0.35f * C.Raiva * Lado); Um(TEXT("eyeBlink"), C.Dor * (Lado == 1.f ? 1.f : 0.45f)); Um(TEXT("eyeSquint"), FMath::Max(Aperta, 0.6f * C.Riso)); Um(TEXT("eyeWide"), FMath::Max(0.25f * C.Grito, 0.9f * C.Arregala)); Um(TEXT("noseSneer"), FMath::Max(C.Raiva, C.Grito) * Lado);
			Um(TEXT("mouthUpperUp"), 0.95f * Dentes * Lado); Um(TEXT("mouthLowerDown"), 0.6f * Dentes); Um(TEXT("mouthStretch"), 0.5f * Dentes); Um(TEXT("mouthSmile"), 0.65f * C.Riso); Um(TEXT("mouthFrown"), 0.35f * C.Raiva * (1.f - C.Riso)); Um(TEXT("cheekSquint"), 0.6f * Dentes);
		}
		if (UMaterialInstanceDynamic* const Rugas = MatRosto ? MatRosto.Get() : Pasta == TEXT("/Game/Raff") || Pasta == TEXT("/Game/Mario") || Pasta == TEXT("/Game/Roveda") ? MatPele.Get() : nullptr) // no Raff, no Mario e no Roveda o rosto é do mesmo material do corpo
		{
			Rugas->SetScalarParameterValue(MatRosto ? "Raiva" : "Franze", FMath::Clamp(Franze, 0.f, 1.f)); Rugas->SetScalarParameterValue("Dor", C.Dor); Rugas->SetScalarParameterValue("Dano", C.Dano); Rugas->SetScalarParameterValue("Ergue", 0.25f * C.Dor); Rugas->SetScalarParameterValue("Fecha", FMath::Clamp(FMath::Max3(Aperta, 0.8f * C.Dor, 0.7f * C.Riso), 0.f, 1.f)); Rugas->SetScalarParameterValue("Nariz", FMath::Clamp(FMath::Max(C.Raiva, C.Grito), 0.f, 1.f)); Rugas->SetScalarParameterValue("Riso", C.Riso);
			if (MatGlobo) { MatGlobo->SetScalarParameterValue("FechaE", FMath::Clamp(C.Dor, 0.f, 1.f)); MatGlobo->SetScalarParameterValue("FechaD", FMath::Clamp(0.45f * C.Dor, 0.f, 1.f)); MatGlobo->SetScalarParameterValue("Arregala", FMath::Clamp(FMath::Max(0.25f * C.Grito, 0.9f * C.Arregala), 0.f, 1.f)); }
		}
		Poe(TEXT("jawOpen"), 0.72f * Abre); Poe(TEXT("mouthClose"), 0.f); Poe(TEXT("mouthFunnel"), 0.35f * Bico); Poe(TEXT("browInnerUp"), 0.25f * C.Dor);
	}
	for (UMaterialInstanceDynamic* X : { MatPele.Get(), MatGlobo.Get() }) if (X) { X->SetScalarParameterValue("Raiva", Franze); X->SetScalarParameterValue("Boca", Abre); X->SetScalarParameterValue("Dor", C.Dor); X->SetScalarParameterValue("Dano", C.Dano); if (Quem.Contains(TEXT("boris"))) { X->SetScalarParameterValue("FechaD", Pisca); X->SetScalarParameterValue("FechaE", Pisca); } }
	if (MatGlobo) { MatGlobo->SetVectorParameterValue("Mira", FLinearColor(C.OlhaX, C.OlhaY, 0.f, 0.f)); MatGlobo->SetScalarParameterValue("Pupila", 1.f - 0.2f * C.Raiva); MatGlobo->SetScalarParameterValue("Sangue", 0.25f + 0.6f * C.Dano); }
	if (MatBoca) MatBoca->SetScalarParameterValue("Abre", FMath::Max(Abre, 0.3f * Dentes));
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
	Noite = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Noite")), this); Frente = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Noite")), this); Frente->SetScalarParameterValue("Frente", 1.f);
}
void ADKPalco::EndPlay(const EEndPlayReason::Type M) { if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->bDisableWorldRendering = false; Super::EndPlay(M); }

UTextureRenderTarget2D* ADKPalco::Tela(int32 L, int32 A)
{
	UTextureRenderTarget2D* R = NewObject<UTextureRenderTarget2D>(this); R->RenderTargetFormat = RTF_RGBA16f; R->ClearColor = FLinearColor(0, 0, 0, 1); R->bAutoGenerateMips = false; R->InitAutoFormat(L, A); R->UpdateResourceImmediate(true); return R;
}

/** acende as luzes desta foto, enquadra e fotografa na hora. X0 e X1: o que aparece dos lados, em meias alturas da tela */
void ADKPalco::Tirar(const TArray<UPrimitiveComponent*>& Pecas, UTextureRenderTarget2D* Alvo, const FTiro& T)
{
	Sol->SetVisibility(true); Sol->SetIntensity(T.Sol); Sol->SetLightColor(T.CorSol, false); Sol->SetWorldRotation((T.SolAlvo - T.SolDe).Rotation());
	Contraluz->SetVisibility(T.ForcaContra > 0.f); Contraluz->SetIntensity(T.ForcaContra); Contraluz->SetLightColor(T.CorContra, false); Contraluz->SetWorldLocation(T.Contra); if (Contraluz->CastShadows != T.bSombraContra) Contraluz->SetCastShadows(T.bSombraContra);
	if (Arena) Arena->LuzDoPalco(T.Ceu);
	if (Pecas.Num() && Pecas[0]) if (ADKBoneco* B = Cast<ADKBoneco>(Pecas[0]->GetOwner())) B->LuzDosOlhos(T.Sol * 0.055f);
	Camera->ShowOnlyComponents.Reset(); for (UPrimitiveComponent* P : Pecas) Camera->ShowOnlyComponents.Add(P);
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
void ADKPalco::AtualizarQualidade() { for (ADKBoneco* B : Bonecos) if (B) B->AtualizarQualidade(); }
void ADKPalco::Acordar(bool bSim) { for (ADKBoneco* B : Bonecos) if (B && B->Malha->IsComponentTickEnabled() != bSim) B->Malha->SetComponentTickEnabled(bSim); }

/* ===== retratos ===== */
void ADKPalco::PedirRetratos() { for (const dk::Ficha& F : DK::Dados()->fichas) { Fila.Add(DK::Texto(F.id)); Fila.Add(TEXT("darkatos_") + DK::Texto(F.id)); } Espera = 0; }
UMaterialInstanceDynamic* ADKPalco::Retrato(const FString& Chave, bool bApagado) const { const TObjectPtr<UMaterialInstanceDynamic>* M = MatRetratos.Find(bApagado ? Chave + TEXT("!") : Chave); return M ? M->Get() : nullptr; }

UMaterialInstanceDynamic* ADKPalco::Icone(const dk::Ficha& F, int32 Lado, bool bBriga) const { const TObjectPtr<UMaterialInstanceDynamic>* M = MatIcones.Find((F.sombra.empty() ? DK::Texto(F.id) : TEXT("darkatos_") + DK::Texto(F.modelo)) + (Lado ? TEXT("1") : TEXT("0")) + (bBriga ? TEXT("b") : TEXT(""))); return M ? M->Get() : nullptr; }

/** os ícones de um lutador, sério e brigando, para cada lado da tela, prontos numa imagem só: moldura, energia na cor dele, brilho em volta da cabeça e o rosto em ângulo. A folha do ícone tem 300 x 300, começa em (-20, -30) e a moldura vai de 64 a 254 */
void ADKPalco::FazerIcones(const FString& Chave, const dk::Ficha& F, float Tamanho)
{
	constexpr int32 N = 256, K = 3, G = 1080; constexpr float Un = 300.f / N; // N: lado do ícone; K: pontos da foto em cada ponto dele
	ADKBoneco* B = Bonecos[0]; if (!Negativo) Negativo = Tela(G, G);
	const FDKCor Tema(F.corTema.c_str()), Preto("#0a0607"), Escuro("#100a0d"); const bool bPreto = 0.3f * Tema.R + 0.59f * Tema.G + 0.11f * Tema.B < 0.12f; // quem brilha em preto ganha fundo prateado: preto no preto sumiria
	const FDKCor Meio = bPreto ? FDKCor("#c3cad4") : Tema, Canto = bPreto ? FDKCor("#4b515b") : Escuro, Risco = bPreto ? FDKCor("#000000") : Tema.Mistura(FDKCor("#ffffff"), 0.72f);
	for (int32 Lado = 0; Lado < 2; Lado++)
	{
		const double S = Lado ? 1 : -1; double Longe1 = 1; int32 Ex = -52, Ey = -1; // Longe1: afasta a câmera de quem tem a cabeça ou o cabelo grande; Ex e Ey: canto da foto, em pontos do ícone
		for (const bool bBriga : { false, true })
		{
			ADKBoneco::FCareta C; C.OlhaY = 0.05f; if (!bBriga) { C.Raiva = 0.42f; C.Fecha = 1.f; } else if (F.modelo == "boris") { C.Raiva = 1.f; C.Fecha = 0.35f; } else { C.Raiva = 0.9f; C.Grito = 0.6f; } // sério: a testa firme e a boca fechada. Na briga o Boris, que é frio, só mostra os dentes; os outros gritam
			FTiro X; X.Fov = 19.f; X.Sol = 2.8f; X.Ceu = 0.5f; X.bSombraContra = true; X.CorContra = FLinearColor::White; X.ForcaContra = 5.f;
			TArray<FLinearColor> Foto; FReadSurfaceDataFlags Como(RCM_MinMax); Como.SetLinearToGamma(false); bool bFoto = false;
			for (int32 r = 0; r < (bBriga ? 5 : 9); r++) // repete: a luz e a expressão levam uns quadros para assentar; a segunda cara já acha a luz pronta
			{
				B->Mostrar(1.f / 60); B->Careta(C); B->Malha->RefreshBoneTransforms(); GetWorld()->SendAllEndOfFrameUpdates();
				const FVector H = B->Cabeca() + FVector(0, 0, 5 * Tamanho); X.Olho = H + Vai(0.45 * S, -0.12, 1.22) * Tamanho * Longe1; X.SolAlvo = H; X.SolDe = H + Vai(-1.8 * S, 2.4, 2.2) * Tamanho; X.Contra = H + Vai(0.55 * S, 0.45, -0.75) * Tamanho;
				Camera->SetWorldLocationAndRotation(X.Olho, (H - X.Olho).Rotation()); Tirar(B->Pecas(), Negativo, X); FlushRenderingCommands();
				if (bBriga ? r < 4 : r < 2 || r % 2) continue; bFoto = Negativo->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Foto, Como) && Foto.Num() == G * G; if (!bFoto || bBriga) continue; // a de briga fica no enquadramento da séria: na troca só a cara muda
				int32 Topo = G, E0 = G, E1 = 0; for (int32 y = 0; y < FMath::Min(G, Topo + 125 * K); y++) for (int32 x = 0; x < G; x++) if (Foto[y * G + x].A < 0.5f) { Topo = FMath::Min(Topo, y); E0 = FMath::Min(E0, x); E1 = FMath::Max(E1, x); } // a cabeça: do alto do cabelo até a altura dos olhos
				if (E1 <= E0) continue; Ex = FMath::RoundToInt(133 - (E0 + E1) / (2.f * K)); Ey = FMath::RoundToInt(20 - Topo / float(K)); if (r < 8) Longe1 = FMath::Clamp(Longe1 * FMath::Max(Topo < 3 ? 1.12 : 0.0, (E1 - E0) / (170.0 * K)), 1.0, 1.9);
			}
			if (!bFoto) continue;
			/* o rosto no tamanho do ícone, em cor de tela e com mais contraste */
			TArray<FDKCor> Rosto; Rosto.Init(FDKCor(0, 0, 0, 0), N * N); auto Tom = [](float V) { V = Lim(V); V = V <= 0.0031308f ? 12.92f * V : 1.055f * FMath::Pow(V, 1 / 2.4f) - 0.055f; return Lim((V - 0.5f) * 1.22f + 0.5f); };
			for (int32 y = 0; y < N; y++) for (int32 x = 0; x < N; x++)
			{
				FLinearColor Q(0, 0, 0, 0); for (int32 k = 0; k < K * K; k++) { const int32 u = (x - Ex) * K + k % K, v = (y - Ey) * K + k / K; if (u < 0 || v < 0 || u >= G || v >= G) continue; const FLinearColor& P = Foto[v * G + u]; const float a = Lim(1.f - P.A); Q += FLinearColor(P.R, P.G, P.B, a); } // o vazio vem com 1 na transparência
				if (Q.A > 0.f) Rosto[y * N + x] = FDKCor(Tom(Q.R / Q.A), Tom(Q.G / Q.A), Tom(Q.B / Q.A), Q.A / (K * K));
			}
			/* a silhueta borrada: de perto vira contorno, de longe vira brilho */
			auto Borra = [&](int32 R) { TArray<float> A, T; A.SetNum(N * N); T.SetNum(N * N); for (int32 i = 0; i < N * N; i++) A[i] = Rosto[i].A; for (int32 q = 0; q < 6; q++) { const int32 Dx = q % 2 ? N : 1, Dy = q % 2 ? 1 : N; for (int32 l = 0; l < N; l++) { float Soma = 0; for (int32 i = -R; i < N; i++) { if (i + R < N) Soma += A[l * Dy + (i + R) * Dx]; if (i - R - 1 >= 0) Soma -= A[l * Dy + (i - R - 1) * Dx]; if (i >= 0) T[l * Dy + i * Dx] = Soma / (2 * R + 1); } } Swap(A, T); } return A; };
			const TArray<float> Perto = Borra(1), Longe = Borra(6);
			TArray<FFloat16Color> Saida; Saida.SetNum(N * N); const float Tg = FMath::Tan(FMath::DegreesToRadians(12.f));
			for (int32 y = 0; y < N; y++) for (int32 x = 0; x < N; x++)
			{
				const float X0 = (x + 0.5f) * Un - 20, Y0 = (y + 0.5f) * Un - 30, Xi = X0 + Tg * Y0 - 28; auto Dentro = [&](float E) { return Lim((Xi - 6 - E) / Un + 0.5f) * Lim((254 - E - Xi) / Un + 0.5f) * Lim((Y0 - 64 - E) / Un + 0.5f) * Lim((254 - E - Y0) / Un + 0.5f); }; // E: distância da beirada da placa
				FDKCor D(0, 0, 0, 0); auto Poe = [&](const FDKCor& Q, float A) { D.R = FMath::Lerp(D.R, Q.R, A); D.G = FMath::Lerp(D.G, Q.G, A); D.B = FMath::Lerp(D.B, Q.B, A); D.A += (1 - D.A) * A; }; // D já vem multiplicada pela transparência
				const float Vidro = Dentro(12), Cx = X0 - 130, Cy = Y0 - 136, Raio = FMath::Sqrt(Cx * Cx + Cy * Cy), Livre = Lim(Vidro + Lim((76 - Y0) / Un + 0.5f)), i = y * N + x; // Livre: onde a cabeça aparece, dentro da placa e em tudo que fica acima dela
				Poe(Preto, Dentro(0)); Poe(DKVisual::CorLado(Lado), Dentro(7)); Poe(Meio.Mistura(Canto, Lim((Raio - 30) / 110)), Vidro);
				const float Volta = (FMath::Atan2(Cy, Cx) / UE_TWO_PI + 0.5f) * 16, Onde = FMath::Abs(FMath::Frac(Volta) - 0.5f), Fino = 0.10f + 0.08f * FMath::Frac(FMath::FloorToFloat(Volta) * 0.618f); Poe(Risco, Vidro * 0.6f * Lim((Fino - Onde) * Raio * 0.39f / Un + 0.5f) * Lim((Raio - 55) / 25)); // riscos de energia saindo da cabeça
				const int32 j = static_cast<int32>(i); Poe(Tema, Livre * Lim(Longe[j] * 1.9f) * 0.95f); Poe(Preto, Livre * Lim(Perto[j] * 2.2f) * 0.9f); Poe(Rosto[j], Livre * Rosto[j].A);
				const FLinearColor L = D.A > 0.f ? FDKCor(D.R / D.A, D.G / D.A, D.B / D.A, 1).Linear() : FLinearColor::Black; Saida[j] = FFloat16Color(FLinearColor(L.R * D.A, L.G * D.A, L.B * D.A, 1 - D.A));
			}
			UTexture2D* Imagem = UTexture2D::CreateTransient(N, N, PF_FloatRGBA); if (!Imagem) continue; Imagem->SRGB = false; Imagem->Filter = TF_Bilinear; Imagem->AddressX = Imagem->AddressY = TA_Clamp; Imagem->NeverStream = true;
			FTexture2DMipMap& Mip = Imagem->GetPlatformData()->Mips[0]; FMemory::Memcpy(Mip.BulkData.Lock(LOCK_READ_WRITE), Saida.GetData(), Saida.Num() * sizeof(FFloat16Color)); Mip.BulkData.Unlock(); Imagem->UpdateResource();
			UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Palco")), this); M->SetTextureParameterValue("Foto", Imagem); M->SetScalarParameterValue("Cinza", 0.f); MatIcones.Add(Chave + (Lado ? TEXT("1") : TEXT("0")) + (bBriga ? TEXT("b") : TEXT("")), M);
		}
	}
	B->Careta(ADKBoneco::FCareta());
}

/** um por vez: veste e fotografa a cada quadro, sempre por cima, até a pose, as texturas e a luz assentarem; vale a última foto. Uma foto só não basta: na primeira a placa ainda está preparando a luz e o lutador sai preto. Devolve true enquanto faltar algum */
bool ADKPalco::Retratar()
{
	if (Fila.IsEmpty()) return false; Acordar(true);
	const FString Chave = Fila[0], Id = Chave.StartsWith(TEXT("darkatos_")) ? Chave.Mid(9) : Chave; ADKBoneco* B = Bonecos[0]; const dk::Ficha* F = DK::Dados()->ficha(DK::Simples(Id)); bVitrine = false; Mostrando[0].Reset();
	const double Agora = FPlatformTime::Seconds();
	if (Espera == 0) { Desde = Agitado = Agora; Calmos = 0; B->Vestir(Id == Chave ? *F : dk::chefao(*F)); B->SetActorLocation(No(0, 0, 0)); Virar(B, 0, 1); if (Id == TEXT("dedos")) B->Pose(TEXT("Pose_Heroi")); else B->Pose(TEXT("Repouso"), 0.f); }
	B->Mostrar(1.f / 60); Espera++;
	const FVector H = B->Cabeca() + FVector(0, 0, 7); FTiro T; T.Fov = 20.f; T.X0 = -1.25f; T.X1 = 1.25f; T.Olho = H + Vai(0.35, 0.05, 1.35); T.SolAlvo = H; T.SolDe = H + Vai(2, 3, 4); T.Sol = 2.1f; T.Ceu = 1.f;
	TObjectPtr<UTextureRenderTarget2D>& R = Retratos.FindOrAdd(Chave); if (!R) R = Tela(480, 384); Camera->SetWorldLocationAndRotation(T.Olho, (H - T.Olho).Rotation()); Tirar(B->Pecas(), R, T);
	bool bChegando = false; const bool bNitido = B->Nitido(bChegando); 
	const int32 Vindo = bNitido ? 0 : IStreamingManager::Get().StreamAllResources(0.5f); // com o disco frio o Unreal demora a pedir as texturas: aqui ele pede e espera na hora
	if (bChegando || Vindo > 0 || DKQualidade::Faltam() > 0) { Agitado = Agora; Calmos = 0; } else Calmos++;
	// na qualidade baixa a textura pode nunca chegar inteira: aí vale um tempo sem nada novo. O primeiro espera mais, pela luz
	const bool bPronto = Calmos >= 12 && Agora - Agitado >= (!bNitido ? 1.5 : MatRetratos.IsEmpty() ? 0.6 : 0.0); if (!bPronto && Agora - Desde < (DKQualidade::Faltam() > 0 ? 60.0 : 8.0)) return true;
	Borrados += !bNitido;
	for (bool bApagado : { false, true }) { UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(DK::Material(TEXT("M_Palco")), this); M->SetTextureParameterValue("Foto", R); M->SetScalarParameterValue("Cinza", bApagado); MatRetratos.Add(bApagado ? Chave + TEXT("!") : Chave, M); }
	{ const dk::Ficha Vestido = Id == Chave ? *F : dk::chefao(*F); FazerIcones(Chave, Vestido, float(Vestido.altura / F->altura)); }
	Fila.RemoveAt(0); Espera = 0; if (Fila.IsEmpty()) Negativo = nullptr; return true;
}

/** do peito para cima, com o fundo vazio e o rosto sempre no mesmo lugar (meio da largura, 19% da altura): a fileira da tela de carregamento recorta daqui */
bool ADKPalco::Cartaz()
{
	static const FString So = [] { FString S; FParse::Value(FCommandLine::Get(), TEXT("DKCartazSo="), S); return S; }(); if (!So.IsEmpty()) while (Ficha(iCartaz) && DK::Texto(Ficha(iCartaz)->id) != So) iCartaz++;
	constexpr int32 L = 2000, A = 1600; const dk::Ficha* const F = Ficha(iCartaz); if (!F) return false; ADKBoneco* const B = Bonecos[0]; const double Agora = FPlatformTime::Seconds(); Acordar(true);
	if (Espera == 0) { Desde = Agitado = Agora; Calmos = 0; bVitrine = false; Mostrando[0].Reset(); B->Vestir(*F); PoseDeMenu(B); B->SetActorLocation(No(0, 0, 0)); Virar(B, -0.35, 1); CabecaMenu = B->Cabeca(); }
	B->Mostrar(1.f / 60); Espera++; if (!Recorte) Recorte = Tela(L, A);
	const double e = B->Altura / 1.8; const FVector C = CabecaMenu + FVector(0, 0, 6.0 * e); const double Px = (C.X - Base.X) / 100, Cy = (C.Z - Base.Z) / 100, Pz = (C.Y - Base.Y) / 100; // a luz é a do menu principal: quente de lado e o contorno carmesim por trás
	FTiro T; T.Olho = No(Px, Cy - 0.24 * e, Pz + 2.5 * e); T.SolAlvo = C; T.SolDe = C + Vai(-12, 6.4, 5.2); T.Sol = 3.9f; T.CorSol = DK::Cor("#ffd9b8"); T.Ceu = 0.55f; T.Contra = No(Px + 0.75, Cy + 0.35, Pz - 0.6); T.CorContra = DK::Cor("#ff2a3c"); T.ForcaContra = 6.5f; T.X0 = -1.25f; T.X1 = 1.25f;
	Camera->SetWorldLocationAndRotation(T.Olho, FRotator(0, -90, 0)); Tirar(B->Pecas(), Recorte, T);
	bool bChegando = false; const bool bNitido = B->Nitido(bChegando); if (!bNitido) IStreamingManager::Get().StreamAllResources(0.5f); if (bChegando || DKQualidade::Faltam() > 0) { Agitado = Agora; Calmos = 0; } else Calmos++;
	if (!(Calmos >= 90 && bNitido) && Agora - Desde < 60.0) return true; // um segundo e meio parado: a luz, a capa e o cabelo assentam
	TArray<FLinearColor> Cores; FReadSurfaceDataFlags Como(RCM_MinMax); Como.SetLinearToGamma(false); const FString Id = DK::Texto(F->id), Arquivo = FPaths::ProjectDir() / TEXT("Fonte/Telas/T_Cartaz_") + Id.Left(1).ToUpper() + Id.Mid(1) + TEXT(".png");
	if (Recorte->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Cores, Como))
	{
		TArray<FColor> Saida; Saida.Reserve(Cores.Num()); for (const FLinearColor& Q : Cores) { const float Al = FMath::Clamp(1.f - Q.A, 0.f, 1.f); FLinearColor X = Q / FMath::Max(Al, 0.001f); X.A = Al; Saida.Add(X.ToFColor(true)); } // o vazio vem com 1 na transparência
		TArray64<uint8> Png; FImageUtils::PNGCompressImageArray(L, A, TArrayView64<const FColor>(Saida.GetData(), Saida.Num()), Png); const bool bFoi = FFileHelper::SaveArrayToFile(Png, *Arquivo); UE_LOG(LogTemp, Display, TEXT("CARTAZ: %s %s%s"), *Arquivo, bFoi ? TEXT("pronto") : TEXT("NÃO GRAVOU"), bNitido ? TEXT("") : TEXT(", sem as texturas inteiras"));
	}
	Espera = 0; iCartaz++; return true;
}

void ADKPalco::Recortar(const AActor* Quem, const FVector& Meio, const FVector& Lado, const FLinearColor& Cor, const FString& Arquivo)
{
	constexpr int32 N = 1600; TArray<UPrimitiveComponent*> Pecas; TInlineComponentArray<UMeshComponent*> Todas(Quem);
	for (UMeshComponent* C : Todas) if (C->IsVisible() && C->GetFName() != "Gelo" && C->GetFName() != "Rastro") { C->SetLightingChannels(false, true, false); Pecas.Add(C); }
	const FVector Cima(0, 0, 1), Dir = FVector::CrossProduct(Cima, Lado).GetSafeNormal(); FTiro T; T.Fov = 20.f; T.Olho = Meio + Lado * 1050.0 + Cima * 25.0; T.SolAlvo = Meio; T.SolDe = Meio + Lado * 300.0 + Dir * 260.0 + Cima * 340.0; T.Sol = 2.5f; T.Ceu = 0.85f;
	T.Contra = Meio - Lado * 110.0 - Dir * 120.0 + Cima * 90.0; T.CorContra = Cor; T.ForcaContra = 7.f;
	if (!Recorte) Recorte = Tela(N, N); Camera->SetWorldLocationAndRotation(T.Olho, (Meio - T.Olho).Rotation()); Tirar(Pecas, Recorte, T);
	TArray<FLinearColor> Cores; FReadSurfaceDataFlags Como(RCM_MinMax); Como.SetLinearToGamma(false); if (!Recorte->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Cores, Como)) return;
	TArray<FColor> Saida; Saida.Reserve(Cores.Num()); for (const FLinearColor& C : Cores) { const float A = FMath::Clamp(1.f - C.A, 0.f, 1.f); FLinearColor X = C / FMath::Max(A, 0.001f); X.A = A; Saida.Add(X.ToFColor(true)); } // o vazio vem com 1 na transparência
	TArray64<uint8> Png; FImageUtils::PNGCompressImageArray(N, N, TArrayView64<const FColor>(Saida.GetData(), Saida.Num()), Png); FFileHelper::SaveArrayToFile(Png, *Arquivo);
}

float ADKPalco::Claridade(const FString& Chave) const
{
	const TObjectPtr<UTextureRenderTarget2D>* R = Retratos.Find(Chave); TArray<FLinearColor> Cores; FReadSurfaceDataFlags Como(RCM_MinMax); Como.SetLinearToGamma(false);
	if (!R || !(*R)->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Cores, Como)) return 0.f;
	double Soma = 0; int32 N = 0; for (const FLinearColor& C : Cores) if (C.A < 0.5f) { Soma += FMath::Clamp(C.GetLuminance(), 0.f, 1.f); N++; } // o vazio vem com 1 na transparência
	return N ? Soma / N : 0.f;
}

void ADKPalco::PoseDeMenu(ADKBoneco* B) { B->Pose(B->Quem.EndsWith(TEXT("dedos")) || B->Quem.EndsWith(TEXT("soberano")) ? TEXT("Pose_Heroi") : TEXT("Repouso")); }

/* ===== menu principal ===== */
void ADKPalco::VestirDupla()
{
	for (int32 i = 0; i < 2; i++) { Bonecos[i]->SetActorLocation(No(i * 12, 0, 0)); Mostrando[i].Reset(); }
	const int32 N = DK::Dados() ? int32(DK::Dados()->fichas.size()) : 0; if (!N) return;
	Heroi = Heroi < 0 ? FMath::RandHelper(N) : (Heroi + 1) % N; // começa em qualquer um e segue a fila: todos aparecem
	const dk::Ficha& F = *Ficha(Heroi); Bonecos[0]->Vestir(F); PoseDeMenu(Bonecos[0]); Virar(Bonecos[0], -0.35, 1); CabecaMenu = Bonecos[0]->Cabeca(); TempoDupla = Espera0 = 0.f;
	Adiantar((Heroi + 1) % N);
}
/** traz o próximo do disco enquanto este aparece, para a troca não engasgar */
void ADKPalco::Adiantar(int32 i)
{
	const dk::Ficha* F = Ficha(i); if (!F) return; const FString Id = DK::Texto(F->modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1), Pasta = TEXT("/Game/") + Nome; TArray<FSoftObjectPath> L;
	auto Pede = [&](const FString& Onde, const FString& Que) { const FString Pacote = Onde / Que; if (FPackageName::DoesPackageExist(Pacote)) L.Add(FSoftObjectPath(Pacote + TEXT(".") + Que)); };
	Pede(Pasta, TEXT("SK_") + Nome); Pede(TEXT("/Game/Materiais"), TEXT("M_") + Nome); Pede(Pasta / TEXT("Anim"), Id == TEXT("dedos") ? TEXT("Pose_Heroi") : TEXT("Repouso")); if (F->espada) { Pede(Pasta, TEXT("SM_Bainha")); Pede(Pasta, TEXT("SM_Espada")); }
	static FStreamableManager Carrega; if (L.Num()) Proximo = Carrega.RequestAsyncLoad(L);
}
void ADKPalco::NovaDupla(bool bRaio) { TempoDupla = 0.f; if (bRaio) Raio = 1.f; bVitrine = false; }
void ADKPalco::Preparar(int32 i, float Larg, float Escala)
{
	FVector2D T(1920, 1080); if (const UGameViewportClient* V = GetWorld()->GetGameViewport()) V->GetViewportSize(T);
	// a foto é maior que o lugar dela na tela: encolher alisa as beiradas
	const float K = (DKQualidade::Leve() ? 1.2f : DKQualidade::Atual() == 0 ? 1.5f : T.Y > 1200 ? 1.5f : 2.f) * Escala; const int32 A = FMath::Clamp(FMath::RoundToInt(T.Y * K / 8) * 8, 256, 2880), L = FMath::Clamp(FMath::RoundToInt(A * Larg / 1080 / 8) * 8, 64, 4096);
	if (!Alvos[i]) Alvos[i] = Tela(L, A); else if (Alvos[i]->SizeX != L || Alvos[i]->SizeY != A) Alvos[i]->ResizeTarget(L, A);
	Fotos[i]->SetTextureParameterValue("Foto", Alvos[i]); Fotos[i]->SetScalarParameterValue("Cinza", 0.f); LFoto[i] = Larg;
}
void ADKPalco::Vitrine(float Dt, float Larg)
{
	Acordar(true); Relogio += Dt; TempoDupla += Dt; Raio *= FMath::Exp(-3.2f * Dt);
	constexpr float Dura = 12.f; // cada lutador fica este tempo; some, e o próximo surge com um relâmpago
	if (!bVitrine || TempoDupla >= Dura) { if (bVitrine) Raio = 0.8f; bVitrine = true; VestirDupla(); }
	if (bool bVem; Espera0 < 0.8f && !Bonecos[0]->Nitido(bVem)) { Espera0 += Dt; TempoDupla = 0.f; } // escondido até as texturas chegarem
	const float Luz = Suave((TempoDupla - 0.08f) / 0.55f), Meio = Larg / 1080.f < 1.15f ? 0.62f : 0.71f; const dk::Ficha* F = Ficha(Heroi); if (!F) return;
	for (UMaterialInstanceDynamic* M : { Noite.Get(), Frente.Get() })
	{
		M->SetScalarParameterValue("Tempo", Relogio); M->SetScalarParameterValue("Asp", Larg / 1080.f); M->SetScalarParameterValue("Raio", Raio); M->SetScalarParameterValue("Meio", Meio); M->SetVectorParameterValue("Cor", CorNoite);
	}
	AlfaHeroi = Suave(TempoDupla / 0.45f) * Suave((Dura - TempoDupla) / 0.45f);
	Virar(Bonecos[0], -0.35 + 0.05 * FMath::Sin(Relogio * 0.45f), 1.0); Bonecos[0]->Mostrar(Dt); // quase parado: só respira e vira de leve
	// close do peito para cima: luz quente de lado, metade do rosto na sombra e um contorno carmesim por trás. A câmera fica fixa
	const double e = Bonecos[0]->Altura / 1.8; const FVector C = CabecaMenu; const double Px = (C.X - Base.X) / 100, Cy = (C.Z - Base.Z) / 100, Pz = (C.Y - Base.Y) / 100;
	FTiro T; T.Olho = No(Px, Cy - 0.015 * e, Pz + 1.5 * e); T.SolAlvo = C; T.SolDe = C + Vai(-12, 6.4, 5.2); T.Sol = 3.2f * Luz; T.CorSol = DK::Cor("#ffd9b8"); T.Ceu = 0.04f + 0.2f * Luz + 0.2f * Raio;
	T.Contra = No(Px + 0.75, Cy + 0.35, Pz - 0.6); T.CorContra = DK::Cor("#ff2a3c"); T.ForcaContra = 6.5f * Luz + 4.f * Raio; T.X0 = -650.f / 540; T.X1 = 650.f / 540;
	XFoto[0] = Meio * Larg - 650; LFoto[1] = 0; Preparar(0, 1300, 1.f);
	Camera->SetWorldLocationAndRotation(T.Olho, FRotator(0, -90, 0)); Tirar(Bonecos[0]->Pecas(), Alvos[0], T);
}

/* ===== choque de socos ===== */
void ADKPalco::VestirCaras(const dk::Partida& L)
{
	for (int32 i = 0; i < 2; i++)
	{
		dk::Ficha F = L.l[i]->cfg; if (L.l[i]->soberano()) F.modelo = "soberano"; const FString Q = TEXT("cara_") + DK::Texto(F.id) + TEXT("_") + DK::Texto(F.modelo) + (F.sombra.empty() ? TEXT("") : TEXT("_sombra")); if (Mostrando[i] == Q) continue;
		const double s = i ? 1 : -1; Mostrando[i] = Q; bVitrine = false; Bonecos[i]->Vestir(F); PoseDeMenu(Bonecos[i]); Bonecos[i]->SetActorLocation(No(4 * s, 0, 0)); Virar(Bonecos[i], -0.4 * s, 1);
	}
	bool bVem; for (ADKBoneco* B : Bonecos) B->Nitido(bVem);
}
void ADKPalco::Caras(float Dt, float T, const dk::Partida& L, int32 Vence)
{
	VestirCaras(L); Acordar(true); auto Vai01 = [T](float A, float B) { return FMath::SmoothStep(A, B, T); };
	for (int32 i = 0; i < 2; i++)
	{
		ADKBoneco::FCareta C; const float s = i ? 1.f : -1.f, Pulsa = 0.5f + 0.5f * FMath::Sin(T * 47.f + i * 2.f); const dk::Lutador& Q = *L.l[i]; const bool bPerdeu = Vence >= 0 && Vence != i, bVenceu = Vence == i;
		C.Dano = FMath::Pow(FMath::Clamp(1.f - static_cast<float>(Q.vida / FMath::Max(1.0, Q.cfg.vida)), 0.f, 1.f), 0.85f); C.OlhaX = -0.35f * s; C.OlhaY = 0.12f;
		const bool bFrio = Q.cfg.id == "boris"; // cada um tem o seu jeito: o Boris é frio, cerra os dentes e sorri de canto; os outros berram
		const float Leva = 1.f - Vai01(0.05f, 0.16f), Solta = Vai01(i ? 0.42f : 0.30f, i ? 0.54f : 0.42f), Volta = 1.f - Vai01(1.05f, 1.25f); // o tranco do impacto, o berro e a boca que torna a cerrar
		if (bPerdeu) { const float Susto = 1.f - Vai01(0.16f, 0.30f); C.Arregala = Susto; C.Grito = 0.55f * Susto; C.Dor = (1.f - Susto) * (0.86f + 0.14f * FMath::Sin(T * 9.f)); C.Raiva = 0.4f; C.OlhaY = -0.15f; } // primeiro não acredita, depois a dor chega
		else if (bVenceu && bFrio) { C.Raiva = 0.85f; C.Riso = 0.62f * Vai01(0.30f, 0.62f); C.Fecha = 0.75f * Vai01(0.10f, 0.30f); }
		else if (bVenceu) { C.Raiva = 1.f; C.Grito = 0.9f * Vai01(0.02f, 0.12f) * (1.f - Vai01(0.55f, 0.75f)); C.Riso = 0.65f * Vai01(0.60f, 0.85f); }
		else if (Vence == -1) { C.Raiva = 1.f; C.Dor = 0.35f * Leva; }
		else if (bFrio) { C.Raiva = 0.8f + 0.2f * Vai01(0.2f, 0.4f); C.Dor = 0.8f * Leva; C.Fecha = 0.9f * (1.f - Leva) * (1.f - Vai01(0.62f, 0.78f)); C.Arregala = 0.35f * Vai01(0.62f, 0.72f) * (1.f - Vai01(0.85f, 1.f)); }
		else { C.Raiva = 1.f; C.Dor = 0.8f * Leva; C.Grito = Solta * Volta; C.Arregala = 0.7f * Vai01(0.14f, 0.2f) * (1.f - Solta); }
		C.Raiva *= 0.94f + 0.06f * Pulsa; C.Grito *= 0.9f + 0.1f * Pulsa; Bonecos[i]->Mostrar(Dt); Bonecos[i]->Careta(C);
		// lente aberta e bem perto, um pouco acima dos olhos e torta: a testa pesa sobre o olhar. Vai chegando, e treme de esforço
		const float Quadro = FMath::FloorToFloat(T * 24.f), Tx = 0.0035f * FMath::Sin(Quadro * 12.9f + i), Ty = 0.0035f * FMath::Sin(Quadro * 7.7f + i * 3.f); const double e = Bonecos[i]->Altura / 1.8, d = (0.60 - 0.07 * FMath::Min(T, 1.6f) + (bPerdeu ? 0.04 : 0)) * e; const FVector H = Bonecos[i]->Cabeca() + Vai(0, 0.055 * e, 0.05);
		FTiro X; X.Fov = 32.f; X.Olho = H + Vai(Tx, (Bonecos[i]->TemRosto() ? 0.07 : -0.20) + Ty, d); // quem não tem formas de rosto descansa de cabeça baixa: a câmera vai buscar o olhar por baixo
		 X.SolAlvo = H; X.SolDe = H + Vai(-1.6 * s, 2.2, 1.7); X.Sol = 3.0f; X.Ceu = 0.35f; X.bSombraContra = true; X.Contra = H + Vai(0.5 * s, 0.45, -0.75); X.CorContra = FMath::Lerp(DK::Cor(Q.cfg.corUI), FLinearColor::White, 0.35f); X.ForcaContra = (bPerdeu ? 2.f : 4.f) + 1.5f * Pulsa; X.X0 = -1.1f; X.X1 = 1.1f;
		Preparar(i, 1188, 0.8f); Fotos[i]->SetScalarParameterValue("Cinza", bPerdeu ? 1.f : 0.f); FRotator G = (H + Vai(Tx, Ty, 0) - X.Olho).Rotation(); G.Roll = (bPerdeu ? 15.f : 8.f) * s; Camera->SetWorldLocationAndRotation(X.Olho, G); Tirar(Bonecos[i]->Pecas(), Alvos[i], X);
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
		T.CorContra = DK::Cor(Bonecos[i]->bSombra ? "#ff2a08" : i ? "#cdd5df" : "#ff2a3c"); T.ForcaContra = B[i].bSorteio ? 1.5f : 5.f * k; const float E = FMath::Max(960.f, Larg * 0.5f); T.X0 = -E / 1080; T.X1 = E / 1080;
		Preparar(i, E, 1.f); Camera->SetWorldLocationAndRotation(T.Olho, (No(x, y0, 0) - T.Olho).Rotation()); Tirar(Bonecos[i]->Pecas(), Alvos[i], T);
	}
}
