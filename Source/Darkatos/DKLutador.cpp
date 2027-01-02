#include "DKLutador.h"
#include "DKAnim.h"
#include "DKCapa.h"
#include "DKEfeitos.h"
#include "DKFogo.h"
#include "DKEstruturas.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKRastro.h"
#include "DKSom.h"
#include "DKVento.h"
#include "Regras/Cena.h"
#include "Animation/AnimSequence.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** as regras perguntam onde estão as mãos: a resposta vem do esqueleto desenhado no quadro anterior */
	struct FPontos : dk::Corpo
	{
		explicit FPontos(ADKLutador* A) : Dono(A) {}
		ADKLutador* Dono;
		dk::V Ponto(const FVector& P) const { return Dono->L->pos + DK::DeLugar(P - Dono->GetActorLocation()); }
		virtual dk::V mao(bool bDireita) override { return Ponto(Dono->Osso(bDireita ? "RightHand" : "LeftHand")); }
		virtual dk::V rosto(int Lado) override { return Ponto(Lado ? Dono->Olho(Lado) : (Dono->Olho(1) + Dono->Olho(-1)) * 0.5); }
		virtual dk::V cabo() override { return Dono->L->cfg.espada ? Ponto(Dono->Lamina(0.f)) : mao(true); }
		virtual dk::V frente() override { dk::V V = DK::DeLugar(Dono->Rosto() * 100); return V.normaliza(); }
		virtual bool espadaFora() override { return Dono->EspadaFora(); }
		virtual bool juntas(dk::V* P) override
		{
			static const FName NOMES[JUNTAS] = { "Hips", "Neck", "RightArm", "RightForeArm", "RightHand", "LeftArm", "LeftForeArm", "LeftHand", "RightUpLeg", "RightLeg", "RightFoot", "LeftUpLeg", "LeftLeg", "LeftFoot" };
			for (int32 i = 0; i < JUNTAS; i++) P[i] = DK::DeLugar(Dono->Osso(NOMES[i])); return true;
		}
		virtual dk::V ponta() override { return Dono->L->cfg.espada ? Ponto(Dono->Lamina(ADKLutador::PontaDaLamina)) : mao(true); }
	};
	bool E(dk::Est X, std::initializer_list<dk::Est> Lista) { for (dk::Est Y : Lista) if (X == Y) return true; return false; }
	using V3 = FVector3f; V3 Metros(const FVector& P) { return V3(P * 0.01); }
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	V3 Solto() { return V3(Ale(-1, 1), Ale(-1, 1), Ale(-1, 1)); }
	/** quantas vezes neste quadro acontece algo que o original sorteia a cada passo de 1/60 s */
	int32 Vezes(float PorPasso, float Dt) { const float N = PorPasso * Dt * 60.f; return FMath::FloorToInt32(N) + (FMath::FRand() < FMath::Frac(N)); }
	const FLinearColor Branco = FLinearColor::White;
	float Graus(double Seno) { return FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Seno, -1.0, 1.0))); }
}

ADKLutador::ADKLutador()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Pes");
	Malha = CreateDefaultSubobject<USkeletalMeshComponent>("Malha");
	Malha->SetupAttachment(RootComponent);
	Malha->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // o modelo olha para +Y, o ator para +X
	Malha->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malha->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Malha->BoundsScale = 2.f; Malha->SetReceivesDecals(false);
	auto Segue = [this](const TCHAR* Nome) // outro corpo no mesmo lugar, com a pose deste
	{
		USkeletalMeshComponent* C = CreateDefaultSubobject<USkeletalMeshComponent>(Nome); C->SetupAttachment(Malha); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetVisibility(false); C->BoundsScale = 2.f;
		return C;
	};
	MalhaBaixo = Segue(TEXT("Baixo"));
	Capa = CreateDefaultSubobject<UDKCapa>("Capa");
	Capa->SetupAttachment(RootComponent);

	Gelo = CreateDefaultSubobject<UStaticMeshComponent>("Gelo");
	Gelo->SetupAttachment(RootComponent); Gelo->SetCollisionEnabled(ECollisionEnabled::NoCollision); Gelo->SetCastShadow(false); Gelo->SetVisibility(false); Gelo->SetTranslucentSortPriority(2); // por cima da geada do corpo, por baixo do vapor
	auto Ferro = [this](const TCHAR* Nome, FName OssoDono)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nome);
		C->SetupAttachment(Malha, OssoDono); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetVisibility(false);
		return C;
	};
	Bainha = Ferro(TEXT("Bainha"), "Bainha");
	Espada = Ferro(TEXT("Espada"), "Bainha");
	Rastro = CreateDefaultSubobject<UDKRastro>("Rastro");
	Rastro->SetupAttachment(RootComponent);
	Pontos = MakeShared<FPontos>(this);
}

dk::Corpo* ADKLutador::Corpo() { return Pontos.Get(); }
FVector ADKLutador::Osso(FName Nome) const { return Malha->GetSocketLocation(Nome); }
FVector ADKLutador::Olho(int32 Lado) const
{
	if (bOssoOlhos) return Lado ? Osso(Lado > 0 ? "RightEye" : "LeftEye") : (Osso("RightEye") + Osso("LeftEye")) * 0.5;
	if (bOssoOlhosFAC) return Lado ? Osso(Lado > 0 ? "FAC_Eye_R" : "FAC_Eye_L") : (Osso("FAC_Eye_R") + Osso("FAC_Eye_L")) * 0.5;
	return Malha->GetSocketLocation("Head") + Malha->GetSocketQuaternion("Head").RotateVector(GiroCabeca.UnrotateVector(Lado ? LugarOlho[Lado > 0 ? 0 : 1] : (LugarOlho[0] + LugarOlho[1]) * 0.5)); // os olhos vão com a cabeça
}

FVector ADKLutador::Rosto() const { return Malha->GetSocketQuaternion("Head").RotateVector(GiroCabeca.UnrotateVector(FVector(0, 1, 0))); }

FVector ADKLutador::Lamina(float Longe) const { return Espada->GetComponentTransform().TransformPosition(FVector(0.f, Longe, 0.f)); }

/** o Dedos olhando as próprias mãos: a hora em que ele passa de uma para a outra. 1 a direita, -1 a esquerda, 0 as duas; t é o relógio de pEstrondo */
static float QualMao(float t) { return FMath::SmoothStep(1.7f, 2.15f, t) - 2.f * FMath::SmoothStep(2.7f, 3.15f, t) + FMath::SmoothStep(3.75f, 4.2f, t); }

void ADKLutador::VestirCorpo(const FString& Nome)
{
	Pasta = TEXT("/Game/") + Nome; Anims.Reset(); MatsMarcaoV2.Reset(); MatsLee.Reset(); AnimVitoriaMarcao = AnimChuteGiratorioMarcao = nullptr;
	if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Camadas.Reset();
	USkeletalMesh* Modelo = nullptr;
	// Usa diretamente /Game/Lee/SK_Lee (+ Lee6/Lee8) com a cabeca 3D real do Hyper3D (M_Rosto_Marco no slot 1)
	if (!Modelo) Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome));
	if (!Modelo) { UE_LOG(LogTemp, Error, TEXT("Falta importar %s: rode Ferramentas/montar.ps1"), *Nome); return; }
	Malha->SetSkeletalMeshAsset(Modelo); Malha->SetAnimInstanceClass(UDKAnim::StaticClass()); if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Ler(Modelo);
	const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); GiroCabeca = FQuat::Identity; for (int32 i = R.FindBoneIndex("Head"); i != INDEX_NONE; i = R.GetParentIndex(i)) GiroCabeca = R.GetRefBonePose()[i].GetRotation() * GiroCabeca;
	if (const int32 i = R.FindBoneIndex("EspadaMao"); i != INDEX_NONE) CaboReto = R.GetRefBonePose()[i].GetRotation();
	Guarda.Ler(Modelo, Nome == TEXT("Mario")); ModoGuarda = FDKGuarda::Nada; bGuardaNova = true;
	bOssoOlhos = R.FindBoneIndex("LeftEye") != INDEX_NONE && R.FindBoneIndex("RightEye") != INDEX_NONE;
	bOssoOlhosFAC = R.FindBoneIndex("FAC_Eye_L") != INDEX_NONE && R.FindBoneIndex("FAC_Eye_R") != INDEX_NONE; Malha->EmptyOverrideMaterials();
	bRosto = Modelo->FindMorphTarget(TEXT("Abre")) != nullptr; bRostoARKit = !bRosto && Modelo->FindMorphTarget(TEXT("jawOpen")) != nullptr && Modelo->FindMorphTarget(TEXT("mouthSmileLeft")) != nullptr; bRostoAtivo = false; bPiscaPar = Modelo->FindMorphTarget(TEXT("PiscaD")) != nullptr; Malha->SetForcedLOD(0); Malha->ClearMorphTargets(); if (Nome != TEXT("Lee6") && Nome != TEXT("Lee8")) FMemory::Memzero(Rosto8); /* abrir um portão troca o corpo, mas não a cara que ele fazia */ FMemory::Memzero(RostoEnviado); FechaDAgora = FechaEAgora = FechaDEnviado = FechaEEnviado = 0.f;
	auto Peca = [&](const TCHAR* N) -> UMaterialInstanceDynamic* { const int32 i = (bRosto || bRostoARKit) ? Malha->GetMaterialIndex(N) : INDEX_NONE; return i == INDEX_NONE ? nullptr : Malha->CreateDynamicMaterialInstance(i); }; MatGlobo = Peca(TEXT("M_Olho")); if (!MatGlobo) MatGlobo = Peca(TEXT("M_Olho_Boris")); if (!MatGlobo) MatGlobo = Peca(TEXT("M_Olho_Lendario")); if (!MatGlobo) MatGlobo = Peca(TEXT("M_Olho_Lee")); if (!MatGlobo) MatGlobo = Peca(TEXT("M_Marcao_Olho_Studio")); MatBoca = Peca(TEXT("M_Boca")); MatCabelo = nullptr;
	AtualizarQualidade();
	Malha->EmptyMaterialSlotsOverlayMaterial(); if (Malha->GetOverlayMaterial()) Cobrir(Malha->GetOverlayMaterial());
	if (Pasta == TEXT("/Game/Marcao_V2"))
	{
		// Mantem os materiais PBR de corpo/roupa/cabeca com GateLevel (0..2), preservando MatGlobo e MatCabelo (M_Cabelo_Boris)!
		const int32 iOlhoV2 = FMath::Max(Malha->GetMaterialIndex("M_Olho"), Malha->GetMaterialIndex("M_Marcao_Olho_Studio")), iCabV2 = Malha->GetMaterialIndex("M_Cabelo_Boris"), iPeloV2 = Malha->GetMaterialIndex("M_Pelo_Boris");
		for (int32 i = 0; i < Malha->GetNumMaterials(); i++)
		{
			if (i == iOlhoV2 || i == iCabV2 || i == iPeloV2) continue;
			if (UMaterialInstanceDynamic* M = Malha->CreateDynamicMaterialInstance(i)) { M->SetScalarParameterValue("GateLevel", PortaoSuave); MatsMarcaoV2.Add(M); }
		}
		MatMarcao = nullptr;
		AnimVitoriaMarcao = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Marcao_V2/Animations/AS_Intro_Confident.AS_Intro_Confident"));
		AnimChuteGiratorioMarcao = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Marcao_V2/Animations/AS_UniMate_KonohaSenpu.AS_UniMate_KonohaSenpu"));
	}
	else if (Nome.StartsWith(TEXT("Lee")))
	{
		Malha->SetBoundsScale(2.0f);
		Malha->StreamingDistanceMultiplier = 5.0f;
		if (UMaterialInterface* M = DK::Material(*(TEXT("M_") + Nome))) { Malha->SetMaterial(0, M); MatMarcao = Malha->CreateDynamicMaterialInstance(0, M); }
		for (const TCHAR* N : { TEXT("M_Rosto_Marco"), TEXT("M_Mao_Lee"), TEXT("M_Cabelo_Lee") }) if (UMaterialInstanceDynamic* M = Peca(N)) MatsLee.Add(M);
		if (MatGlobo) MatGlobo->SetScalarParameterValue("Brasa", PoderOlho); // o corpo troca no meio do clarão: o olho novo já nasce aceso
	}
}

void ADKLutador::AtualizarQualidade()
{
	if (!(bRosto || bRostoARKit) || !Malha || Vestia.Num() > 0) return;
	const int32 iD = Malha->GetMaterialIndex("M_Cabelo"), iS = Malha->GetMaterialIndex("M_Cabelo_Soberano"), iB = Malha->GetMaterialIndex("M_Cabelo_Boris");
	const int32 i = iS != INDEX_NONE ? iS : iB != INDEX_NONE ? iB : iD; if (i == INDEX_NONE) return;
	const TCHAR* BaseNome = iS != INDEX_NONE ? TEXT("M_Cabelo_Soberano") : iB != INDEX_NONE ? TEXT("M_Cabelo_Boris") : TEXT("M_Cabelo");
	const TCHAR* Nome = DKQualidade::CabeloLeve()
		? (iS != INDEX_NONE ? TEXT("M_Cabelo_Soberano_Leve") : iB != INDEX_NONE ? TEXT("M_Cabelo_Boris_Leve") : TEXT("M_Cabelo_Leve"))
		: BaseNome;
	UMaterialInterface* Base = DK::Material(Nome); if (!Base) Base = DK::Material(BaseNome);
	if (!Base) return;
	MatCabelo = Malha->CreateDynamicMaterialInstance(i, Base);
	if (MatCabelo) { if (Pasta == TEXT("/Game/Raff")) MatCabelo->SetScalarParameterValue("Louro", 1.f); /* as mechas do Boris, em louro escuro */ if (Pasta == TEXT("/Game/Mario") || Pasta == TEXT("/Game/Roveda")) MatCabelo->SetScalarParameterValue("Castanho", 1.f); /* e em castanho */ MatCabelo->SetScalarParameterValue("Cobre", Gelado); MatCabelo->SetScalarParameterValue("Sombra", L && !L->cfg.sombra.empty() ? 1.f : 0.f); }
}

UMaterialInterface* ADKLutador::PanoDaCapa() const { return L && !L->cfg.sombra.empty() ? DK::Material(TEXT("M_Capa_Sombra")) : MatCapaMario ? static_cast<UMaterialInterface*>(MatCapaMario) : bForma && MatManto ? static_cast<UMaterialInterface*>(MatManto) : DK::Material(TEXT("M_Capa")); }

void ADKLutador::Cobrir(UMaterialInterface* M)
{
	Malha->SetOverlayMaterial(M); for (UStaticMeshComponent* C : Placas) C->SetOverlayMaterial(M); if (!MatCabelo) return;
	const int32 i = FMath::Max3(Malha->GetMaterialIndex("M_Cabelo"), Malha->GetMaterialIndex("M_Cabelo_Soberano"), Malha->GetMaterialIndex("M_Cabelo_Boris")); if (i != INDEX_NONE) Malha->SetOverlayMaterial(M ? DK::Material(TEXT("M_Nada")) : nullptr, true, i);
	MatCabelo->SetScalarParameterValue("Sombra", L && !L->cfg.sombra.empty() ? 1.f : 0.f);
}

/** a cara que ele faz. Boca, Raiva e Dor já dizem o que está acontecendo; aqui isso vira músculo: cada forma vem de Ferramentas/animar/corpo/dedos/13_rosto.py e boris/13_rosto.py */
void ADKLutador::Expressao(float Dt, float Fala)
{
	if (!L || Dt <= 0.f) return; // com a imagem parada no impacto, a cara também para
	enum { Abre, Dentes, Franze, Ergue, Pisca, Aperta, Sorri, Bico }; static const FName FORMAS[8] = { "Abre", "Dentes", "Franze", "Ergue", "Pisca", "Aperta", "Sorri", "Bico" };
	const dk::Cena* C = L->jogo.cena.get();
	const int32 AlvoLod = (C != nullptr || L->jogo.fase != dk::Fase::luta || L->estado == dk::Est::transformando) ? 1 : 0; // em cenas/intro/vitória/transformação garante LOD0 sem derreter malha para LOD1/LOD2
	if (Malha->GetForcedLOD() != AlvoLod) Malha->SetForcedLOD(AlvoLod);
	bool bPerto = AlvoLod != 0 || Calor > 0.01f || FechaDAgora > 0.01f || FechaEAgora > 0.01f;
	if (!bPerto) // longe da câmera, desliga os 8 morph targets para zerar o custo de GPU fora de close-ups
	{
		const float Lim = DKQualidade::AlcanceRosto() + (bRostoAtivo ? 150.f : 0.f);
		const double Lim2 = static_cast<double>(Lim) * Lim;
		const FVector Cabe = Malha->GetSocketLocation("Head");
		if (const UWorld* W = GetWorld())
		{
			for (FConstPlayerControllerIterator It = W->GetPlayerControllerIterator(); It; ++It)
				if (const APlayerController* PC = It->Get(); PC && PC->PlayerCameraManager)
					if (FVector::DistSquared(Cabe, PC->PlayerCameraManager->GetCameraLocation()) <= Lim2) { bPerto = true; break; }
		}
	}
	if (!bPerto)
	{
		if (bRostoAtivo) { Malha->ClearMorphTargets(); FMemory::Memzero(Rosto8); FMemory::Memzero(RostoEnviado); FechaDEnviado = FechaEEnviado = 0.f; bRostoAtivo = false; if (MatBoca) MatBoca->SetScalarParameterValue("Abre", 0.f); if (MatPele) MatPele->SetScalarParameterValue("Pena", 0.f); if (MatOlho) MatOlho->SetScalarParameterValue("Pena", 0.f); const bool bLee = MatsLee.Num() > 0; if (UMaterialInstanceDynamic* M = bLee ? MatsLee[0].Get() : MatRaff ? MatRaff.Get() : MatMario.Get()) for (const TCHAR* N : { bLee ? TEXT("Raiva") : TEXT("Franze"), TEXT("Ergue"), TEXT("Fecha"), TEXT("Nariz"), TEXT("Riso") }) M->SetScalarParameterValue(N, 0.f); if ((bLee || MatRaff || MatMario) && MatGlobo) for (const TCHAR* N : { TEXT("FechaD"), TEXT("FechaE"), TEXT("Arregala") }) MatGlobo->SetScalarParameterValue(N, 0.f); }
		return;
	}
	bRostoAtivo = true;
	const bool bGelo = L->estado == dk::Est::congelado, bVence = L->estado == dk::Est::vitoria; if (bGelo && Gelado > 0.6f) return; // congelado, fica com a cara de quando o gelo fechou
	const bool bPesa = C && C->qual == dk::Cena::pescoco && &C->a == L && L->estado == dk::Est::cine && (C->final || C->i >= dk::Cena::pEstrondo); // depois de matar: pena, não raiva
	const bool bMorto = L->derrotado() && (L->estado == dk::Est::caido || !Morte.IsEmpty());
	TRosto += Dt; const float Bo = BocaAgora, Ra = RaivaAgora * (1.f - 0.75f * DorAgora), Do = DorAgora, Grita = FMath::Max(0.f, Bo - Fala), Vivo = 0.5f + 0.5f * FMath::Sin(TRosto * 1.7f); float Q[8] = {};
	// a fala abre e fecha, e a boca muda de forma entre uma sílaba e outra; o grito escancara
	const float Silaba = 0.5f + 0.5f * FMath::Sin(TRosto * 9.3f + 1.4f * FMath::Sin(TRosto * 3.1f));
	Q[Abre] = 0.46f * FMath::Min(Fala, Bo) + 0.95f * FMath::Max(0.f, Grita - 0.12f) * (1.f - 0.45f * Do); Q[Bico] = Fala * 0.65f * FMath::Square(Silaba) * (1.f - Ra * 0.6f); Q[Dentes] = 0.16f * Fala * (1.f - Silaba);
	Q[Franze] = 0.95f * Ra; Q[Dentes] += 0.62f * FMath::Max(0.f, Ra - 0.45f) / 0.55f * (0.45f + 0.55f * FMath::Min(1.f, Bo * 1.4f)); Q[Aperta] = 0.42f * Ra;
	if (bPesa) { Q[Ergue] = 0.95f * Do; Q[Franze] *= 0.45f; Q[Aperta] = 0.35f * Do; Q[Dentes] += 0.25f * Do; }
	else { Q[Franze] = FMath::Max(Q[Franze], 0.75f * Do); Q[Dentes] += 0.75f * Do; Q[Pisca] = 0.80f * Do * (TDor < 0.55f || L->estado != dk::Est::atingido ? 1.f : 0.45f); Q[Aperta] = FMath::Max(Q[Aperta], 0.7f * Do); } // apanhando, aperta os olhos e cerra os dentes
	const bool bAvisa = C && C->qual == dk::Cena::aviso && L->estado == dk::Est::cine; // o Último Aviso
	// dentes rangendo: a cara de quem faz força. Na Ultimate do Soberano do começo ao fim, menos quando ele paira depois de explodir a Terra; também no aperto do mata-leão, na carga do raio, no laser e no agarrão
	float Range = 0.f;
	if (C && &C->a == L && C->qual == dk::Cena::aco) Range = C->final && C->i >= dk::Cena::dPaira ? 0.f : 1.f;
	else if (C && &C->a == L && C->qual == dk::Cena::pescoco && !C->final && C->i >= dk::Cena::pCarga && C->i <= dk::Cena::pQuebra) Range = 0.9f;
	else if (bAvisa && &C->a == L) Range = C->i == dk::Cena::aFura ? 0.5f * (1.f - FMath::SmoothStep(0.8f, 1.6f, static_cast<float>(C->t))) : C->i >= dk::Cena::aBorda && C->i != dk::Cena::aDesce && C->i != dk::Cena::aImpacto ? 0.f : 0.9f;
	else if (!C && (bForma || bLenda) && L->estado == dk::Est::especial) Range = 1.f;
	else if (!C && bLenda && L->estado == dk::Est::livre && L->jogo.fase == dk::Fase::luta) Range = 0.35f; // a raiva nunca passa: ele anda de dentes à mostra
	else if (!C && L->raio && !L->raio->fogo && !L->raio->choque) Range = 0.8f;
	else if (!C && (L->estado == dk::Est::laser || L->estado == dk::Est::agarrando)) Range = 0.8f;
	else if (L->jogo.troca.ativo) Range = 0.95f * (1.f - FMath::SmoothStep(0.3f, 0.8f, Bo));
	else if (!C && L->estado == dk::Est::ataque) Range = 0.55f;
	else if (!C && L->estado == dk::Est::defesa) Range = 0.45f;
	const bool bTroca = L->jogo.troca.ativo;
	Range *= (1.f - 0.6f * FMath::Min(1.f, Fala * 1.5f)) * (1.f - Do); // falando, a boca precisa abrir; apanhando, manda a dor
	if (Range > 0.f) { Q[Abre] *= 1.f - Range; Q[Bico] *= 1.f - Range; Q[Ergue] *= 1.f - Range; Q[Dentes] = FMath::Max(Q[Dentes], Range); Q[Franze] = FMath::Max(Q[Franze], Range); Q[Aperta] = FMath::Max(Q[Aperta], 0.6f * Range); }
	if (bTroca) { Q[Bico] = FMath::Max(Q[Bico], 0.30f * FMath::Min(1.f, Q[Abre] + Q[Dentes])); Q[Abre] = FMath::Min(Q[Abre], 0.5f); Q[Dentes] = FMath::Min(Q[Dentes], 0.55f); } // raiva de verdade: lábio tenso e colado no dente, com o canto puxado para dentro
	if (bVence) // cada um vence com a sua cara: o Marcão e o Mario abrem o sorriso, o Raff gargalha, o Dedos mal sorri e o Boris nem isso
	{
		const float t = static_cast<float>(T), Solta_ = 1.f - 0.6f * FMath::Min(1.f, Fala * 1.5f); // falando, a boca fica livre para a fala
		if (L->cfg.lendario && bLenda) { const float K = FMath::SmoothStep(0.7f, 0.95f, t) * (1.f - FMath::SmoothStep(2.5f, 2.9f, t)) * Solta_; Q[Abre] = FMath::Max(Q[Abre], 0.9f * K); Q[Dentes] = FMath::Max(Q[Dentes], 0.7f * K); Q[Franze] = FMath::Max(Q[Franze], 0.8f); Q[Aperta] = FMath::Max(Q[Aperta], 0.35f); }
		else if (L->cfg.portoes) { Q[Sorri] = FMath::Lerp(0.35f, 1.f, FMath::SmoothStep(1.3f, 1.7f, t)); Q[Dentes] = FMath::Max(Q[Dentes], 0.45f * Solta_ * FMath::SmoothStep(1.3f, 1.7f, t)); Q[Aperta] = FMath::Max(Q[Aperta], 0.3f); Q[Franze] *= 0.2f; }
		else if (L->cfg.chamas) { Q[Sorri] = 0.9f; Q[Aperta] = FMath::Max(Q[Aperta], 0.2f); Q[Franze] *= 0.3f; }
		else if (L->cfg.metal) { Q[Sorri] = 0.26f * FMath::SmoothStep(1.6f, 2.4f, t); Q[Franze] = FMath::Max(Q[Franze] * 0.3f, 0.22f); Q[Aperta] = FMath::Max(Q[Aperta], 0.18f); } // desprezo, com um canto da boca
		else if (L->cfg.espada) { Q[Franze] = FMath::Max(Q[Franze] * 0.35f, 0.18f); Q[Aperta] = FMath::Max(Q[Aperta], 0.15f); }
		else if (L->cfg.explode) { const float Ri = FMath::SmoothStep(0.45f, 0.65f, t) * (1.f - FMath::SmoothStep(2.5f, 2.8f, t)) * Solta_; Q[Abre] = FMath::Max(Q[Abre], Ri * (0.5f + 0.2f * FMath::Sin(TRosto * 31.f))); Q[Sorri] = 0.75f; Q[Dentes] = FMath::Max(Q[Dentes], 0.4f * Ri); Q[Aperta] = FMath::Max(Q[Aperta], 0.25f); Q[Franze] = FMath::Max(Q[Franze] * 0.35f, 0.3f); }
		else { Q[Sorri] = 0.38f; Q[Aperta] = FMath::Max(Q[Aperta], 0.15f); Q[Franze] *= 0.35f; }
	}
	if (const float Te = Entrada(); Te >= 0.f) // e cada um chega com a sua
	{
		const float Cala = 1.f - FMath::Min(1.f, Fala * 1.5f);
		if (L->cfg.heroi) Q[Sorri] = 0.15f * FMath::SmoothStep(1.6f, 2.4f, Te);
		else if (L->cfg.portoes) { const float Chegou = FMath::SmoothStep(1.3f, 1.75f, Te); Q[Franze] = FMath::Max(Q[Franze], FMath::Lerp(0.6f, 0.2f, Chegou)); Q[Dentes] = FMath::Max(Q[Dentes], 0.5f * (1.f - Chegou)); Q[Sorri] = 0.5f * Chegou; }
		else if (L->cfg.explode) { Q[Franze] = FMath::Max(Q[Franze], 0.9f); Q[Dentes] = FMath::Max(Q[Dentes], 0.6f * Cala); Q[Aperta] = FMath::Max(Q[Aperta], 0.35f); }
		else if (L->cfg.chamas) { Q[Pisca] = FMath::Max(Q[Pisca], 0.93f * (1.f - FMath::SmoothStep(0.85f, 1.02f, Te))); const float Corta = FMath::SmoothStep(1.3f, 1.55f, Te) * (1.f - FMath::SmoothStep(2.f, 2.4f, Te)); Q[Franze] = FMath::Max(Q[Franze], 0.7f * Corta); Q[Dentes] = FMath::Max(Q[Dentes], 0.5f * Corta); Q[Sorri] = 0.7f * FMath::SmoothStep(2.2f, 2.8f, Te); } // de olhos fechados até resolver sacar
		else if (L->cfg.metal) { const float Abre_ = FMath::SmoothStep(3.5f, 3.8f, Te); if (Te < 3.8f) EsperaPisca = FMath::Max(EsperaPisca, 1.2f); Q[Pisca] = 1.f - Abre_; Q[Franze] = FMath::Lerp(0.05f, 0.35f, Abre_); Q[Aperta] = 0.2f * Abre_; Q[Sorri] = 0.2f * FMath::SmoothStep(4.3f, 4.9f, Te); } // desce de olhos fechados, como quem reza, e só os abre já no chão
		else if (L->cfg.espada) { Q[Pisca] = FMath::Max(Q[Pisca], 0.25f * (1.f - FMath::SmoothStep(2.2f, 2.5f, Te))); Q[Franze] = FMath::Max(Q[Franze], 0.35f); Q[Aperta] = FMath::Max(Q[Aperta], 0.25f); } // anda de olhos apertados no rival e só os abre quando para
	}
	if (L->vida < L->cfg.vida * 0.25 && !L->derrotado() && !bVence) { Q[Abre] += (0.10f + 0.09f * Vivo) * (1.f - Range); Q[Ergue] += 0.22f * (1.f - Range); } // no fim das forças, respira pela boca
	// a visão de calor dói em quem usa: enquanto carrega, a testa fecha e as pálpebras apertam e tremem; no disparo os olhos se abrem de vez
	const float Queima = FMath::Clamp((Calor - 0.32f) / 0.6f, 0.f, 1.f), Solta = FMath::SmoothStep(1.f, 1.12f, Calor), Treme = 0.5f + 0.5f * FMath::Sin(TRosto * 43.f) * FMath::Sin(TRosto * 17.f);
	if (Queima > 0.f && !bVence) { Q[Franze] = FMath::Max(Q[Franze], 0.85f * Queima); Q[Aperta] = FMath::Max(Q[Aperta] * (1.f - Solta), Queima * (0.42f + 0.22f * Treme) * (1.f - 0.8f * Solta)); Q[Pisca] *= 1.f - Queima; Q[Dentes] = FMath::Max(Q[Dentes], 0.30f * Queima); }
	const dk::Regras& R = L->jogo.R; const bool bNoSol = L->naOrbita() && L->t >= R.soberOrbita - 0.5 && L->t < R.soberDesce;
	if (bNoSol) // recebendo o sol: fala baixo, fecha a boca, fecha os olhos num suspiro e os abre devagar, já acesos. Nada de testa franzida nem de dentes
	{
		const float t = static_cast<float>(L->t), Olhar = static_cast<float>(R.soberOlhar), Cheio = FMath::SmoothStep(static_cast<float>(R.soberCarga), Olhar, t), Suspira = FMath::SmoothStep(Olhar - 0.5f, Olhar - 0.12f, t) * (1.f - FMath::SmoothStep(Olhar + 0.12f, Olhar + 0.62f, t));
		for (float& X : Q) X = 0.f; Q[Abre] = 0.42f * Fala; Q[Bico] = 0.55f * Fala * FMath::Square(Silaba); Q[Dentes] = 0.12f * Fala * (1.f - Silaba);
		Q[Pisca] = Suspira; Q[Ergue] = 0.22f * Cheio; Q[Aperta] = 0.14f * Cheio; Q[Sorri] = 0.12f * Cheio * (1.f - Fala);
	}
	if (bMorto) { for (float& X : Q) X = 0.f; Q[Pisca] = Morte == TEXT("pescoco_morto") ? 0.38f : 0.93f; Q[Abre] = 0.24f; }
	if (C && &C->a == L && C->qual == dk::Cena::dragao)
	{
		if (C->i == 1 && C->t >= 0.45 && C->t < 1.05) { Q[Abre] = 0.78f; Q[Franze] = 1.f; Q[Dentes] = 0.65f; Q[Aperta] = 0.4f; }
		else if (C->i == 1 || C->i == 2) { Q[Franze] = 0.95f; Q[Aperta] = 0.45f; Q[Dentes] = 0.55f; }
		else if (C->i == 4 || C->i == 5) { Q[Abre] = 0.85f; Q[Franze] = 1.f; Q[Dentes] = 0.7f; }
		else if (C->i == 6 && C->t >= 1.95) { Q[Sorri] = 0.58f; Q[Franze] = 0.25f; Q[Aperta] = 0.22f; }
	}
	if (!bLenda && L->cfg.lendario && L->estado == dk::Est::transformando && L->t >= R.lendaGrito) // o berro de fúria: a boca escancara para baixo, com os cantos para dentro, a testa fecha e os olhos apertam. Sem isso parece riso
	{
		const float Vibra = 0.5f + 0.5f * FMath::Sin(TRosto * 31.f) * FMath::Sin(TRosto * 13.f); for (float& X : Q) X = 0.f; Q[Abre] = 0.90f + 0.10f * Vibra; Q[Bico] = 0.42f; Q[Dentes] = 0.30f + 0.12f * Vibra; Q[Franze] = 1.f; Q[Aperta] = 0.55f + 0.15f * Vibra; EsperaPisca = 2.f;
	}
	if (bLenda && L->estado == dk::Est::transformando && L->t < R.lendaEstouro) // a forma nova surge de dentes cerrados, só branco nos olhos
	{
		for (float& X : Q) X = 0.f; Q[Franze] = 1.f; Q[Aperta] = 0.45f; Q[Dentes] = 0.95f; EsperaPisca = 2.f;
	}
	if (L->estado == dk::Est::transformando && L->cfg.metal) // de olhos fechados enquanto o capacete se fecha em volta dele; abrem já acesos, e a testa fecha
	{
		const float t = static_cast<float>(L->t), Olhos_ = static_cast<float>(R.ferroOlhos), Abre_ = static_cast<float>(R.ferroAbre), Acorda = FMath::SmoothStep(Olhos_, Olhos_ + 0.22f, t);
		for (float& X : Q) X = 0.f; Q[Pisca] = FMath::SmoothStep(0.15f, 0.5f, t) * (1.f - Acorda); Q[Franze] = 0.12f + 0.68f * Acorda; Q[Aperta] = 0.25f * Acorda; Q[Dentes] = 0.3f * FMath::SmoothStep(Abre_ - 0.15f, Abre_, t) * (1.f - FMath::SmoothStep(Abre_ + 0.4f, Abre_ + 0.9f, t)); Q[Abre] = 0.4f * Fala; Q[Bico] = 0.4f * Fala * FMath::Square(Silaba); EsperaPisca = FMath::Max(EsperaPisca, 1.5f);
	}
	else if (L->estado == dk::Est::transformando && !L->cfg.lendario && !L->cfg.soberano && !L->cfg.portoes && !L->cfg.chamas) // o Boris desperta de boca fechada: a testa vai fechando com a força chegando e, só no raio, ele cerra os dentes. A câmera está a um palmo do rosto
	{
		const float t = static_cast<float>(L->t), Raio = static_cast<float>(R.transRaio), Junta = FMath::SmoothStep(static_cast<float>(R.transDois), Raio, t), Solto = t < Raio ? 0.f : 1.f - FMath::SmoothStep(Raio + 0.7f, Raio + 1.3f, t), Quieta = 1.f - 0.7f * FMath::Min(1.f, Fala * 1.5f);
		for (float& X : Q) X = 0.f; Q[Franze] = FMath::Max(0.40f + 0.45f * Junta, Solto); Q[Aperta] = 0.20f + 0.20f * Junta; Q[Dentes] = 0.55f * Solto * Quieta;
		Q[Abre] = 0.40f * Fala; Q[Bico] = 0.40f * Fala * FMath::Square(Silaba);
	}
	// piscar: a cada poucos segundos, nunca no meio de um golpe
	TPisca += Dt; EsperaPisca -= Dt; if (EsperaPisca <= 0.f && !bMorto && Queima < 0.3f && L->estado != dk::Est::ataque) { TPisca = 0.f; EsperaPisca = Ale(0.f, 1.f) < 0.15f ? 0.28f : Ale(1.8f, 5.2f); }
	const float Bate = TPisca < 0.06f ? TPisca / 0.06f : FMath::Clamp(1.f - (TPisca - 0.08f) / 0.11f, 0.f, 1.f);
	static const float PRESSA[8] = { 24.f, 15.f, 12.f, 8.f, 20.f, 12.f, 5.f, 16.f }; const float Lento = bMorto ? 0.18f : 1.f;
	const bool bFechaSep = bPiscaPar && (FechaDAgora > 0.004f || FechaEAgora > 0.004f);
	float PiscaPar = 0.f;
	for (int32 i = 0; i < 8; i++)
	{
		Rosto8[i] += (FMath::Clamp(Q[i], 0.f, 1.f) - Rosto8[i]) * DK::Amort(PRESSA[i] * Lento, Dt); float V = Rosto8[i];
		if (i == Pisca) { V = FMath::Max(V, bMorto ? 0.f : Bate); PiscaPar = V; if (bFechaSep) V = 0.f; }
		if (i == Aperta) V *= 1.f - (bFechaSep ? FMath::Max(FechaDAgora, FechaEAgora) : FMath::Max(Rosto8[Pisca], Bate)); // as duas juntas passariam da pálpebra de baixo
		const float Envia = V < 0.004f ? 0.f : V;
		if (bRosto && (FMath::Abs(Envia - RostoEnviado[i]) > 0.001f || (Envia == 0.f && RostoEnviado[i] != 0.f))) { RostoEnviado[i] = Envia; Malha->SetMorphTarget(FORMAS[i], Envia); }
	}
	if (bPiscaPar)
	{
		const float FD = bFechaSep ? FMath::Max(FechaDAgora, PiscaPar) : 0.f, FE = bFechaSep ? FMath::Max(FechaEAgora, PiscaPar) : 0.f;
		if (FMath::Abs(FD - FechaDEnviado) > 0.001f || (FD == 0.f && FechaDEnviado != 0.f)) { FechaDEnviado = FD; Malha->SetMorphTarget("PiscaD", FD); }
		if (FMath::Abs(FE - FechaEEnviado) > 0.001f || (FE == 0.f && FechaEEnviado != 0.f)) { FechaEEnviado = FE; Malha->SetMorphTarget("PiscaE", FE); }
	}
	// os olhos procuram o rival, com os saltinhos que todo olho dá
	TMira -= Dt; if (TMira <= 0.f) { TMira = Ale(0.5f, 1.9f); MiraSolta = FVector2f(Ale(-0.13f, 0.13f), Ale(-0.06f, 0.06f)); }
	FVector2f Quer = MiraSolta;
	if (bNoSol || (L->cfg.lendario && L->estado == dk::Est::transformando)) Quer = MiraSolta * 0.12f; // só o sol na frente dele; e o Raff berra encarando a câmera
	else if (L->alvo && !bMorto && !bPesa && !bVence)
	{
		const FVector Vai = (DK::Lugar(L->alvo->meio()) + FVector(0, 0, 45) - Olho(0)).GetSafeNormal(), Aqui = GiroCabeca.RotateVector(Malha->GetSocketQuaternion("Head").UnrotateVector(Vai)); // na cabeça parada: X para a esquerda dele, Y para a frente, Z para cima
		if (Aqui.Y > 0.25f) Quer += FVector2f(FMath::Clamp(static_cast<float>(Aqui.X / Aqui.Y) * 1.9f, -0.95f, 0.95f), FMath::Clamp(static_cast<float>(Aqui.Z / Aqui.Y) * 1.5f, -0.45f, 0.45f));
	}
	if (bPesa && !C->final && C->i == dk::Cena::pEstrondo && C->t > 1.0) Quer = MiraSolta * 0.4f + FVector2f(-0.35f * QualMao(static_cast<float>(C->t)), -0.3f); // os olhos nas próprias mãos
	if (Morte == TEXT("pescoco_morto")) Quer = FVector2f(0.25f, 0.35f);
	Mira += (Quer - Mira) * DK::Amort(bMorto ? 2.f : 28.f, Dt);
	if (bRostoARKit)
	{
		auto SetM = [&](FName N, float Val) { Malha->SetMorphTarget(N, Val < 0.004f ? 0.f : FMath::Clamp(Val, 0.f, 1.f)); };
		const float Vabre = Rosto8[Abre], Vdentes = Rosto8[Dentes], Vfranze = Rosto8[Franze], Vergue = Rosto8[Ergue], Vsorri = Rosto8[Sorri], Vbico = Rosto8[Bico], Vbate = bMorto ? 0.f : Bate;
		// cara nenhuma é igual dos dois lados: um olho fecha mais com a dor, um canto da boca sobe antes do outro, e isso muda devagar
		const float Pende = 0.5f + 0.5f * FMath::Sin(TRosto * 0.41f + 1.3f * FMath::Sin(TRosto * 0.17f)), DorEsq = ReacaoVista % 2 ? 1.f : 0.62f; const bool bLee = MatsLee.Num() > 0;
		float Fecha[2] = {}, NarizMeio = 0.f, Aberto = 0.f; // Fecha: 0 o direito, 1 o esquerdo
		for (int32 l = 0; l < 2; l++)
		{
			static const FName NOMES[2][16] = {
				{ "eyeBlinkRight", "eyeSquintRight", "eyeWideRight", "eyeLookUpRight", "eyeLookDownRight", "browDownRight", "browOuterUpRight", "cheekSquintRight", "noseSneerRight", "mouthSmileRight", "mouthFrownRight", "mouthUpperUpRight", "mouthLowerDownRight", "mouthStretchRight", "mouthPressRight", "jawRight" },
				{ "eyeBlinkLeft", "eyeSquintLeft", "eyeWideLeft", "eyeLookUpLeft", "eyeLookDownLeft", "browDownLeft", "browOuterUpLeft", "cheekSquintLeft", "noseSneerLeft", "mouthSmileLeft", "mouthFrownLeft", "mouthUpperUpLeft", "mouthLowerDownLeft", "mouthStretchLeft", "mouthPressLeft", "jawLeft" } };
			const FName* N = NOMES[l]; const float Mais = l ? Pende : 1.f - Pende, Lado = 0.84f + 0.16f * Mais, Doi = l ? DorEsq : 1.62f - DorEsq;
			const float Pis = FMath::Max(Rosto8[Pisca] * (bMorto ? 1.f : FMath::Lerp(1.f, Doi, FMath::Clamp(Do, 0.f, 1.f))), Vbate) /* só a dor fecha um olho mais que o outro: quem os fecha por querer fecha os dois */, Aper = Rosto8[Aperta] * (1.f - Pis), Arr = FMath::Max(0.45f * Vabre * Vfranze, 0.30f * Vergue) * (1.f - Pis) * (1.f - Do); Fecha[l] = Pis; Aberto = FMath::Max(Aberto, Arr);
			const float Sneer = FMath::Min(1.f, 0.42f * Vfranze + 0.34f * Vdentes) * Lado * (1.f - 0.7f * Vsorri); NarizMeio += Sneer * 0.5f;
			SetM(N[0], Pis); SetM(N[1], 0.85f * Aper + 0.30f * Vsorri * (1.f - Pis)); SetM(N[2], Arr);
			SetM(N[3], FMath::Clamp(Mira.Y * 1.2f, 0.f, 1.f) * (1.f - Pis)); SetM(N[4], FMath::Clamp(-Mira.Y * 1.2f, 0.f, 1.f) * (1.f - Pis)); // a pálpebra acompanha o olho
			SetM(N[5], Vfranze * (0.90f + 0.10f * Mais)); SetM(N[6], (0.30f * Vsorri + 0.45f * Vergue) * Lado); SetM(N[7], 0.50f * Vsorri + 0.35f * Aper + 0.25f * Vdentes); SetM(N[8], Sneer);
			SetM(N[9], Vsorri * Lado); SetM(N[10], (0.45f * Do + 0.18f * Vfranze * (1.f - Vdentes)) * (1.f - Vsorri)); SetM(N[11], (0.62f * Vdentes + 0.22f * Vabre) * Lado); SetM(N[12], 0.52f * Vdentes + 0.32f * Vabre); SetM(N[13], 0.40f * Vdentes);
			SetM(N[14], 0.55f * Vfranze * (1.f - FMath::Min(1.f, 1.6f * (Vabre + Vdentes + Vbico)))); // com raiva e de boca fechada, os lábios se apertam
			SetM(N[15], 0.16f * Vdentes * (1.f - FMath::Min(1.f, 2.f * Vabre)) * FMath::Max(0.f, FMath::Sin(TRosto * 5.2f + l * UE_PI))); // range
		}
		SetM("browInnerUp", FMath::Max(Vergue, 0.45f * Do)); SetM("jawOpen", 0.78f * Vabre + (bVence ? 0.14f * Vsorri : 0.f)); SetM("mouthFunnel", 0.62f * Vbico); SetM("mouthPucker", 0.40f * Vbico);
		if (bLee || MatRaff || MatMario)
		{
			if (UMaterialInstanceDynamic* M = bLee ? MatsLee[0].Get() : MatRaff ? MatRaff.Get() : MatMario.Get()) // as rugas seguem o mesmo músculo que mexe a malha. No Raff e no Mario o rosto é do mesmo material do corpo, em que Raiva já é outra coisa
			{
				M->SetScalarParameterValue(bLee ? "Raiva" : "Franze", Vfranze); M->SetScalarParameterValue("Ergue", FMath::Max(Vergue, 0.35f * Do)); M->SetScalarParameterValue("Fecha", FMath::Clamp(FMath::Max3(Rosto8[Aperta], bMorto ? 0.f : Rosto8[Pisca], 0.75f * Vsorri), 0.f, 1.f)); M->SetScalarParameterValue("Nariz", NarizMeio); M->SetScalarParameterValue("Riso", Vsorri);
			}
			if (MatGlobo) { MatGlobo->SetScalarParameterValue("FechaD", FMath::Max(Fecha[0], 0.22f * Rosto8[Aperta])); MatGlobo->SetScalarParameterValue("FechaE", FMath::Max(Fecha[1], 0.22f * Rosto8[Aperta])); MatGlobo->SetScalarParameterValue("Arregala", Aberto); }
		}
	}
	if (MatGlobo) { MatGlobo->SetVectorParameterValue("Mira", FLinearColor(Mira.X, Mira.Y, 0.f, 0.f)); MatGlobo->SetScalarParameterValue("Pupila", bMorto ? 1.45f : 1.f - 0.18f * Ra + 0.12f * Do); MatGlobo->SetScalarParameterValue("Sangue", FMath::Clamp(FMath::Max(Sangue, DanoVisual * 0.75f + 0.15f * Do), 0.f, 1.f)); }
	if (MatBoca) MatBoca->SetScalarParameterValue("Abre", FMath::Max(Rosto8[Abre], 0.55f * Rosto8[Dentes]));
	if (MatPele) MatPele->SetScalarParameterValue("Pena", Rosto8[Ergue]);
	if (MatOlho) MatOlho->SetScalarParameterValue("Pena", Rosto8[Ergue]);
}

void ADKLutador::QueimarTraje(bool bQueima)
{
	if (bQueima != bQueimando)
	{
		const int32 Slot = Malha->GetMaterialIndex("M_Dedos"); UMaterialInterface *De = DK::Material(bQueima ? TEXT("M_Dedos_Sol") : TEXT("M_Dedos")), *Por = bQueima ? DK::Material(TEXT("M_Soberano_Sol")) : nullptr;
		if (bQueima && (Slot == INDEX_NONE || !OutroCorpo || !De || !Por || !MatPele)) return; // falta importar: a roupa troca só no clarão
		bQueimando = bQueima;
		if (Slot != INDEX_NONE && De && MatPele) // o mesmo corpo, com tudo o que a luta já marcou nele
		{
			UMaterialInstanceDynamic* const Era = MatPele; MatPele = UMaterialInstanceDynamic::Create(De, this); MatPele->CopyParameterOverrides(Era); Malha->SetMaterial(Slot, MatPele);
		}
		if (bQueima)
		{
			MalhaBaixo->EmptyOverrideMaterials(); MalhaBaixo->SetSkeletalMeshAsset(OutroCorpo); MalhaBaixo->SetLeaderPoseComponent(Malha, true); MatBaixo = UMaterialInstanceDynamic::Create(Por, this); UMaterialInterface* const Nada = DK::Material(TEXT("M_Nada")); const int32 Corpo_ = MalhaBaixo->GetMaterialIndex("M_Soberano");
			for (int32 i = 0; i < MalhaBaixo->GetNumMaterials(); i++) MalhaBaixo->SetMaterial(i, i == Corpo_ ? static_cast<UMaterialInterface*>(MatBaixo) : Nada); // a cabeça e o cabelo são os dele mesmo
			MatBaixo->SetScalarParameterValue("Dano", DanoVisual); MatBaixo->SetScalarParameterValue("Queimado", QueimadoVisual); MatBaixo->SetScalarParameterValue("Corte", CorteVisual);
		}
		else MatBaixo = nullptr;
		MalhaBaixo->SetVisibility(bQueima); Capa->DefinirSol(0.f);
		if (UMaterialInterface* Pano = bQueima ? DK::Material(TEXT("M_Capa_Sol")) : bGeada && MatCapaGeada ? static_cast<UMaterialInterface*>(MatCapaGeada) : PanoDaCapa()) Capa->SetMaterial(0, Pano); // DefinirDano faz dele um só desta capa
	}
	if (!bQueimando) return;
	const float Sol = SolNoTraje(); MatPele->SetScalarParameterValue("Sol", Sol); MatBaixo->SetScalarParameterValue("Sol", Sol); Capa->DefinirSol(Sol);
}

float ADKLutador::SolNoTraje() const // de peito para o sol, ele desbota e começa a abrir; nos olhos de perto, quase para; quando a câmera recua, o resto queima até o clarão
{
	const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T), Carga_ = static_cast<float>(R.soberCarga), Olhar = static_cast<float>(R.soberOlhar), Pleno = static_cast<float>(R.soberPleno), Vira = static_cast<float>(R.soberTroca);
	return 0.52f * FMath::SmoothStep(Carga_, Olhar + 0.1f, t) + 0.08f * FMath::SmoothStep(Olhar, Pleno, t) + 0.40f * FMath::SmoothStep(Pleno - 0.1f, Vira - 0.1f, t);
}

V3 ADKLutador::PontoDoCorpo() const
{
	static const FName De[] = { "Hips", "Spine1", "LeftArm", "LeftForeArm", "RightArm", "RightForeArm", "LeftUpLeg", "LeftLeg", "RightUpLeg", "RightLeg" }, Ate[] = { "Spine2", "Neck", "LeftForeArm", "LeftHand", "RightForeArm", "RightHand", "LeftLeg", "LeftFoot", "RightLeg", "RightFoot" };
	const int32 i = FMath::RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(De)) - 1); return Metros(FMath::Lerp(Osso(De[i]), Osso(Ate[i]), static_cast<double>(FMath::FRand())));
}

void ADKLutador::Trocar(bool bSoberano)
{
	if (bSoberano == bForma || !L || (bSoberano && !OutroCorpo)) return;
	QueimarTraje(false);
	bForma = bSoberano; const FString Id = DK::Texto(L->cfg.modelo); VestirCorpo(bForma ? FString(TEXT("Soberano")) : Id.Left(1).ToUpper() + Id.Mid(1));
	const int32 SlotRosto = FMath::Max(0, Malha->GetMaterialIndex(bForma ? "M_Rosto_Soberano" : "M_Dedos"));
	MatPele = Malha->CreateDynamicMaterialInstance(SlotRosto); // no Soberano a cabeça é uma peça à parte, com material próprio
	MatSoberano = nullptr;
	if (bForma)
	{
		const int32 SlotCorpo = Malha->GetMaterialIndex("M_Soberano");
		if (SlotCorpo != INDEX_NONE && SlotCorpo != SlotRosto) MatSoberano = Malha->CreateDynamicMaterialInstance(SlotCorpo);
	}
	if (MatPele) MatPele->SetScalarParameterValue("Calor", Calor);
	for (UMaterialInstanceDynamic* M : { MatPele.Get(), MatSoberano.Get(), MatManto.Get() })
	{
		if (!M) continue;
		M->SetScalarParameterValue("Boca", BocaAgora);
		M->SetScalarParameterValue("Raiva", RaivaAgora);
		M->SetScalarParameterValue("Dor", DorAgora);
		M->SetScalarParameterValue("Dano", DanoVisual);
		M->SetScalarParameterValue("Queimado", QueimadoVisual);
		M->SetScalarParameterValue("Corte", CorteVisual);
	}
	if (MatGlobo) MatGlobo->SetScalarParameterValue("Calor", Calor);
	Capa->Vestir(bForma); Capa->SetMaterial(0, bGeada && !bForma && MatCapaGeada ? static_cast<UMaterialInterface*>(MatCapaGeada) : PanoDaCapa());
	if (L->cfg.capa) Capa->DefinirDano(DanoVisual, QueimadoVisual, CorteVisual);
}

/** medidos nos dois modelos do Raff, a partir do osso da cabeça: o de óculos e o de olhos brancos */
static const FVector OLHOS_RAFF[2] = { FVector(-3.06, 11.1, 6.5), FVector(3.12, 11.1, 6.5) }, OLHOS_LENDA[2] = { FVector(-3.55, 7.3, 5.6), FVector(3.35, 7.3, 5.6) };

void ADKLutador::TrocarLenda(bool bVira)
{
	if (bVira == bLenda || !L || (bVira && !OutroCorpo)) return;
	bLenda = bVira; VestirCorpo(bVira ? TEXT("Lendario") : TEXT("Raff")); for (int32 i = 0; i < 2; i++) LugarOlho[i] = (bVira ? OLHOS_LENDA : OLHOS_RAFF)[i];
	Escala = L->cfg.altura / 1.8 * (bVira ? 1.05 : 1.0); // ele cresce
	UMaterialInterface* const M = DK::Material(bVira ? TEXT("M_Lendario") : TEXT("M_Raff")); UMaterialInstanceDynamic* const Novo = M ? Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex(bVira ? "M_Marcao" : "M_Raff")), M) : nullptr; // no modelo novo o corpo ficou com o nome de peça M_Marcao
	MatLenda = bVira ? Novo : nullptr; MatRaff = bVira ? nullptr : Novo;
	if (Novo)
	{
		for (const TPair<const TCHAR*, float>& X : { TPair<const TCHAR*, float>(TEXT("Boca"), BocaAgora), TPair<const TCHAR*, float>(TEXT("Raiva"), RaivaAgora), TPair<const TCHAR*, float>(TEXT("Dor"), DorAgora), TPair<const TCHAR*, float>(TEXT("Dano"), DanoVisual), TPair<const TCHAR*, float>(TEXT("Queimado"), QueimadoVisual), TPair<const TCHAR*, float>(TEXT("Corte"), CorteVisual) }) Novo->SetScalarParameterValue(X.Key, X.Value);
		Novo->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, DKVento::Forca())); Novo->SetScalarParameterValue("VentoF", FMath::Clamp(VentoForca, 0.f, 2.2f));
	}
	Mov.Mudar(bVira ? TEXT("lendario") : TEXT("raff"));
}

void ADKLutador::SoprarCapa()
{
	using dk::Est; if (Capa->Mario()) // a do Mario já vive do vento e do movimento; aqui entra só o ar quente que ele mesmo levanta
	{
		const FVector Frente = GetActorForwardVector(), Cima(0, 0, 1); FVector Vento = FVector::ZeroVector; const dk::Cena* C = L->jogo.cena.get();
		if (E(L->estado, { Est::congelado, Est::preso, Est::caido, Est::arremessado })) {}
		else if (L->estado == Est::cine) { if (C && &C->a == L) Vento = (Cima * 0.55 - Frente * 0.75) * FMath::Clamp(Chama * 0.8f, 0.25f, 1.3f); }
		else if (L->estado == Est::transformando) Vento = L->t < L->jogo.R.solErgue ? Cima * 0.05 : Cima * 1.1 - Frente * 0.5;
		else if (L->raio) Vento = L->raio->fogo ? Cima * 0.4 - Frente * 1.4 : Cima * 0.45 - Frente * 0.35;
		else if (E(L->estado, { Est::roda, Est::mare, Est::especial })) Vento = Cima * 0.6 - Frente * 0.5;
		else if (L->estado == Est::vitoria) Vento = Cima * 0.05 - Frente * 0.3;
		else if (const float Te = Entrada(); Te >= 0.f) Vento = FMath::Lerp(GetActorRightVector() * 0.85 + Cima * 0.25, Cima * 0.1 - Frente * 0.35, static_cast<double>(FMath::SmoothStep(1.4f, 2.2f, Te))); // de braços cruzados, o vento a leva para o lado
		else if (L->solar()) Vento = Cima * 0.6 - Frente * 0.35;
		else if (L->furioso) Vento = Cima * 0.4 - Frente * 0.22;
		Capa->Engrandecer(0.f, Vento); return;
	}
	if (!bForma && L->estado != Est::transformando) // a do Dedos só cresce na cena em que ele vira o Soberano; no Último Aviso, o ar da viagem a puxa
	{
		FVector Ar = FVector::ZeroVector; if (const dk::Cena* C = L->jogo.cena.get(); C && &C->a == L && C->qual == dk::Cena::aviso)
		{
			const FVector Frente = GetActorForwardVector(), Cima(0, 0, 1); const float s = static_cast<float>(C->t);
			if (C->i == dk::Cena::aDecola && s > dk::Cena::PULA) Ar = Cima * -1.6; else if (C->i == dk::Cena::aFura) Ar = Cima * (-1.6 * (1.f - FMath::SmoothStep(0.9f, 1.9f, s))); // no vácuo o pano para de bater
			else if (C->i == dk::Cena::aBorda || C->i == dk::Cena::aSolta) Ar = Cima * 0.12 - Frente * 0.18; else if (C->i == dk::Cena::aDesce || (C->i == dk::Cena::aImpacto && s < dk::Cena::CHEGA)) Ar = Cima * 1.6; else if (C->i >= dk::Cena::aImpacto) Ar = Cima * 0.15 - Frente * 0.3;
		}
		if (const float Te = Entrada(); Te >= 0.f) Ar = FMath::Lerp(FVector(0, 0, 0.75) - GetActorForwardVector() * 0.2, GetActorRightVector() * 0.3 - GetActorForwardVector() * 0.3, static_cast<double>(FMath::SmoothStep(1.1f, 2.f, Te))); // desce com a capa aberta em cima dele, e ela assenta depois
		else if (L->estado == Est::vitoria) Ar = GetActorRightVector() * (0.55 + 0.12 * FMath::Sin(Relogio * 0.9f)) - GetActorForwardVector() * 0.35 + FVector(0, 0, 0.1);
		Capa->Engrandecer(0.f, Ar); return;
	}
	const float t = static_cast<float>(T); const FVector Frente = GetActorForwardVector(), Lado = GetActorRightVector(), V = DK::Dir(L->vel); const float Vai = FMath::Clamp(static_cast<float>(V.Size()) / 14.f, 0.f, 1.f), Vira = L->lado ? -1.f : 1.f;
	float Quanto = 0.6f, Envolve = 0.7f * (1.f - Vai); FVector Vento = -Frente * 0.25; // no comum ela fica aberta em volta dele, sem ir para lado nenhum
	if (L->estado == Est::transformando) // contra o sol, a capa corre para a esquerda de quem filma de trás; no salto e na queda, fica para trás dele
	{
		const dk::Regras& R = L->jogo.R; const FVector Cima(0, 0, 1); Envolve = 0.f;
		if (t < R.soberPunho) { const double K = FMath::SmoothStep(0.2f, 1.3f, t); Quanto = 0.25f; Vento = (Cima * 0.55 - Frente * 0.35) * K; } // o ar sobe em volta da raiva
		else if (t < R.soberEspaco) { Quanto = 0.3f; Vento = Cima * -1.6; }
		else if (t < R.soberDesce)
		{
			const float Virou = t - static_cast<float>(R.soberTroca), Abre = FMath::SmoothStep(static_cast<float>(R.soberOrbita), static_cast<float>(R.soberCarga), t); Quanto = Virou > 0.f ? 1.f : 0.35f + 0.3f * Abre;
			Vento = (Lado * -1.05 - Frente * 0.25 + Cima * (-0.12 + 0.10 * FMath::Sin(Relogio * 0.9f))) * (0.35 + 0.65 * Abre); if (Virou > 0.f) Vento -= Frente * (1.3 * FMath::Exp(-Virou * 1.8f)); // o clarão a empurra para trás, e ela volta a correr para o lado
			if (t < R.soberOrbita) { const float Chega = FMath::SmoothStep(static_cast<float>(R.soberEspaco) + 1.2f, static_cast<float>(R.soberOrbita), t); Quanto = FMath::Lerp(0.3f, Quanto, Chega); Vento = FMath::Lerp(Cima * -1.6, Vento, static_cast<double>(Chega)); } // na subida ela ainda vem esticada para baixo
		}
		else if (t < R.soberCai) { Quanto = 0.9f; Vento = Cima * 1.3 - Frente * 0.8; }
		else if (t < R.soberRaio) { Quanto = 0.9f; Vento = Cima * 1.5 - Frente * 0.8; }
		else { const float Bateu = t - static_cast<float>(R.soberRaio); Quanto = 0.75f; Vento = Cima * (1.5 * FMath::Exp(-Bateu * 2.4f)) - Frente * 0.3; Envolve = 0.6f * FMath::SmoothStep(0.7f, 1.4f, Bateu); }
	}
	else if (const dk::Cena* C = L->jogo.cena.get(); C && &C->a == L && C->olhos.ativo && C->olhos.comp > 0) { Quanto = 1.f; Envolve = 0.f; Vento = -Frente * 1.6 + FVector(0, 0, 0.45); } // e no Ultimate também
	else if (L->estado == Est::vitoria) { Quanto = 0.95f; Envolve = 1.f; Vento = -Frente * 0.35 + FVector(0, 0, 0.05); }
	else if (L->raio) { const bool bFogo = L->raio->fogo; Envolve = 0.f; Quanto = bFogo ? 1.f : 0.7f; Vento = -Frente * (bFogo ? 1.6 : 0.6) + FVector(0, 0, bFogo ? 0.45 : 0.1); } // a força do feixe joga tudo para trás
	else if (L->estado == Est::palma && L->palma) { const bool bBateu = L->palma->solta; Envolve = 0.f; Quanto = bBateu ? 1.f : 0.6f; Vento = -Frente * (bBateu ? 1.7 * FMath::Exp(-FMath::Max(0.f, t - 0.34f) * 3.f) : 0.3) + FVector(0, 0, bBateu ? 0.35 : 0.1); } // o estouro da palma a joga toda para trás
	else if (L->estado == Est::volta && L->golpeT) { Envolve = 0.f; Quanto = 0.9f; Vento = L->golpeT->fase ? -Frente * 1.5 + FVector(0, 0, 0.2) : FVector(0, 0, 0.25); }
	else if (L->estado == Est::sopro || L->laser) { Envolve = 0.25f; Quanto = 0.65f; Vento = -Frente * 0.85 + FVector(0, 0, 0.12); }
	else if (L->estado == Est::ki) { Envolve = 0.f; Quanto = 0.9f; Vento = Lado * (0.3 * FMath::Sin(Relogio * 1.1f)) - Frente * 0.25; } // quem a ergue e a balança é o campo que ele carrega: UDKCapa::Passo
	else if (E(L->estado, { Est::livre, Est::espera })) { Quanto = FMath::Lerp(0.72f, 0.9f, Altivo); Envolve = 1.f - Vai; Vento = Vento * (1.0 - 0.75 * Vai); } // voando, quem puxa o pano é o próprio voo
	else if (E(L->estado, { Est::congelado, Est::preso, Est::caido })) { Envolve = 0.f; Quanto = 0.2f; Vento = FVector::ZeroVector; }
	Capa->Engrandecer(Quanto, Vento, Envolve); if (MatManto) MatManto->SetScalarParameterValue("Poder", FMath::Clamp(Calor * 0.8f + (L->estado == Est::transformando && !L->naOrbita() ? 0.45f : 0.08f), 0.f, 1.f));
}

void ADKLutador::Vestir(const dk::Ficha& Qual)
{
	QueimarTraje(false); Desfazer(0.f); const dk::Ficha* F = &Qual; const FString Id = DK::Texto(F->modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1);
	Escala = F->altura / 1.8; bForma = bLenda = false; MatLenda = nullptr; Altivo = 0.f; MatCapaMario = nullptr; Capa->Vestir(Nome == TEXT("Mario") ? 2 : Nome == TEXT("Roveda") ? 3 : 0); VestirCorpo(Nome); // os modelos têm todos 1,80 m
	OutroCorpo = F->soberano ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Soberano/SK_Soberano.SK_Soberano")) : F->lendario ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Lendario/SK_Lendario.SK_Lendario")) : nullptr; if ((F->soberano || F->lendario) && !OutroCorpo) UE_LOG(LogTemp, Error, TEXT("Falta importar o corpo da transformação: rode Ferramentas/importar.py %s"), F->soberano ? TEXT("soberano") : TEXT("lendario"));
	if (F->lendario) DK::Material(TEXT("M_Lendario")); // já fica na memória
	if (F->soberano) for (const TCHAR* N : { TEXT("M_Dedos_Sol"), TEXT("M_Soberano_Sol"), TEXT("M_Capa_Sol"), TEXT("M_Nada") }) DK::Material(N);
	CorpoPortao6 = (F->portoes && Pasta != TEXT("/Game/Marcao_V2")) ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Lee6/SK_Lee6.SK_Lee6")) : nullptr;
	CorpoPortao8 = (F->portoes && Pasta != TEXT("/Game/Marcao_V2")) ? LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Lee8/SK_Lee8.SK_Lee8")) : nullptr;
	PortaoVisto = 0; PortaoSuave = 0.f;
	Mov.Vestir(Id); if (FDKAcervo::Pegar().Faltando) AnimsFaltando += FDKAcervo::Pegar().Faltando;
	AnimsFaltando += FDKMao::Faltando();
	{
		MatPele = F->olhos ? Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex(*(TEXT("M_") + Nome)))) : nullptr;
		LugarOlho[0] = FVector(-3.1, 8, 9); LugarOlho[1] = FVector(3.1, 8, 9); if (Nome == TEXT("Boris")) { LugarOlho[0] = FVector(-3.58, 10, 9.35); LugarOlho[1] = FVector(2.7, 10, 9.3); } if (Nome == TEXT("Mario")) { LugarOlho[0] = FVector(-4.02, 11.2, 7.1); LugarOlho[1] = FVector(2.73, 11.2, 7.1); } if (Nome == TEXT("Roveda")) { LugarOlho[0] = FVector(-2.95, 11.4, 8.05); LugarOlho[1] = FVector(3.42, 11.5, 8.05); } // medidos no modelo: a câmera chega a um palmo deles
		MatOlho = nullptr; if (!F->transforma.empty() && !F->soberano && !F->lendario && !F->chamas && !F->metal) if (UMaterialInterface* M = DK::Material(*(TEXT("M_") + Nome))) MatOlho = Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex(*(TEXT("M_") + Nome))), M);
		MatRaff = nullptr; if (Nome == TEXT("Raff")) if (UMaterialInterface* M = DK::Material(TEXT("M_Raff"))) { MatRaff = Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex("M_Raff")), M); LugarOlho[0] = OLHOS_RAFF[0]; LugarOlho[1] = OLHOS_RAFF[1]; }
		if (!Nome.StartsWith(TEXT("Lee"))) MatMarcao = nullptr; if (Nome == TEXT("Marcao")) if (UMaterialInterface* M = DK::Material(TEXT("M_Marcao"))) MatMarcao = Malha->CreateDynamicMaterialInstance(0, M);
		MatMario = nullptr; if (Nome == TEXT("Mario") || Nome == TEXT("Roveda")) if (const FString Qm = TEXT("M_") + Nome; UMaterialInterface* M = DK::Material(*Qm)) MatMario = Malha->CreateDynamicMaterialInstance(FMath::Max(0, Malha->GetMaterialIndex(*Qm)), M);
		MatSoberano = nullptr;
	}
	Capa->SetVisibility(F->capa); Capa->Bainha = F->espada ? Bainha.Get() : nullptr;
	auto Forma = [this](const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Pasta, N, N)); };
	for (UStaticMeshComponent* X : { Espada.Get(), Bainha.Get() }) { X->SetVisibility(F->espada); X->EmptyOverrideMaterials(); }
	MatEspada = nullptr; Bainha->SetStaticMesh(F->espada ? Forma(TEXT("SM_Bainha")) : nullptr); Espada->SetStaticMesh(F->espada ? Forma(TEXT("SM_Espada")) : nullptr); MatAco = nullptr;
	auto Mat = [this](const TCHAR* N) -> UMaterialInstanceDynamic* { UMaterialInterface* M = DK::Material(N); return M ? UMaterialInstanceDynamic::Create(M, this) : nullptr; };
	MatManto = F->soberano ? Mat(TEXT("M_Capa_Soberano")) : nullptr; if (MatMario) MatCapaMario = Mat(F->metal ? TEXT("M_Capa_Roveda") : TEXT("M_Capa_Mario")); if (F->capa) Capa->SetMaterial(0, PanoDaCapa());
	if (F->espada)
	{
		const FLinearColor Luz = DK::CorLuz(F->corRaio); Rastro->Cor = Luz; Rastro->SetMaterial(0, Mat(TEXT("M_Rastro")));
		MatEspada = MatMario ? Mat(TEXT("M_Espada_Mario")) : nullptr; if (MatEspada) for (int32 i = 0; i < Espada->GetNumMaterials(); i++) Espada->SetMaterial(i, MatEspada); // a dele acende no próprio desenho da lâmina
		MatAco = MatEspada ? nullptr : Mat(TEXT("M_Aco")); if (MatAco) { MatAco->SetVectorParameterValue("Cor", Luz); Espada->SetMaterial(FMath::Max(0, Espada->GetMaterialIndex("M_Espada_Aco")), MatAco); }
	}
	if (bSemCabelo) for (int32 Lod = 0; Lod < Malha->GetNumLODs(); Lod++) Malha->ShowAllMaterialSections(Lod); bSemCabelo = false; TSemCapacete = 9.f; if (F->metal && Malha->GetSkeletalMeshAsset()) // as placas seguem o osso da cabeça
	{
		const FReferenceSkeleton& R = Malha->GetSkeletalMeshAsset()->GetRefSkeleton(); FTransform Ref = FTransform::Identity; for (int32 i = R.FindBoneIndex("Head"); i != INDEX_NONE; i = R.GetParentIndex(i)) Ref = Ref * R.GetRefBonePose()[i]; DaCabeca = Ref.Inverse();
		if (!MatCapacete) MatCapacete = Mat(TEXT("M_Capacete_Roveda")); while (Placas.Num() < 20)
		{
			UStaticMeshComponent* const C = NewObject<UStaticMeshComponent>(this); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetupAttachment(Malha, "Head"); C->RegisterComponent();
			UStaticMesh* const X = DK::Forma(*FString::Printf(TEXT("SM_Capacete_Roveda_%02d"), Placas.Num())); C->SetStaticMesh(X); if (!X) AnimsFaltando++; if (MatCapacete) C->SetMaterial(0, MatCapacete); C->SetVisibility(false); Placas.Add(C);
		}
	}
	for (UStaticMeshComponent* C : Placas) C->SetVisibility(false); bPlacas = false;
	MatGelo = Mat(TEXT("M_Bloco_Gelo")); MatGeada = Mat(TEXT("M_Geada")); MatCapaGeada = F->capa && !MatCapaMario ? Mat(TEXT("M_Capa_Geada")) : nullptr; // a do Mario gela no próprio material
	Gelo->SetStaticMesh(DK::Forma(TEXT("SM_Bloco_Gelo"))); Gelo->SetMaterial(0, MatGelo); Gelo->SetRelativeScale3D(FVector(Escala)); // o bloco é feito para 1,80 m, com os pés em zero
	Reiniciar();
}

void ADKLutador::Reiniciar() { TSemCapacete = 9.f; QueimarTraje(false); ModoGuarda = FDKGuarda::Nada; bGuardaNova = true; TVence = 0.f; Desfazer(0.f); Fisica.Parar(); Tombo.Parar(); Par.Reset(); bCola = false; Aperta = ParGira = 0.f; CascaVista = 0; Morte.Reset(); Desvio = FVector::ZeroVector; Prende = PrendeMao = NoPiso = 0.f; bPego = bLevou = bAgarrava = false; TSolta = TErgue = TFreia = 9.f; VelPico = 0.f; PoderOlho = Sangue = FechaDAgora = FechaEAgora = FechaDEnviado = FechaEEnviado = FogoVisto = Altivo = SolAgora = 0.f; TSol = 9.f; PortaoVisto = 0; PortaoSuave = 0.f; for (UMaterialInstanceDynamic* M : MatsMarcaoV2) if (M) M->SetScalarParameterValue("GateLevel", 0.f); if (bRosto || bRostoARKit) { Malha->ClearMorphTargets(); FMemory::Memzero(Rosto8); FMemory::Memzero(RostoEnviado); } Trocar(L && L->soberano()); TrocarLenda(L && L->lendario()); if (MatLenda) MatLenda->SetScalarParameterValue("Poder", 0.f); DanoVisual = QueimadoVisual = CorteVisual = 0.f; BocaAgora = RaivaAgora = DorAgora = 0.f; VentoAgora = DKVento::Vetor(); VentoForca = 0.25f; auto ZerarRostoEDano = [](UMaterialInstanceDynamic* M) { if (!M) return; for (const TCHAR* N : { TEXT("Boca"), TEXT("Raiva"), TEXT("Dor"), TEXT("Dano"), TEXT("Queimado"), TEXT("Corte") }) M->SetScalarParameterValue(N, 0.f); }; if (MatOlho) { for (const TCHAR* N : { TEXT("Poder"), TEXT("FechaD"), TEXT("FechaE"), TEXT("Sangue") }) MatOlho->SetScalarParameterValue(N, 0.f); MatOlho->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, DKVento::Forca())); MatOlho->SetScalarParameterValue("VentoF", VentoForca); } if (MatGlobo) { for (const TCHAR* N : { TEXT("Poder"), TEXT("FechaD"), TEXT("FechaE"), TEXT("Sangue") }) MatGlobo->SetScalarParameterValue(N, 0.f); } if (MatRaff) { MatRaff->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, DKVento::Forca())); MatRaff->SetScalarParameterValue("VentoF", 0.f); } if (MatMario) { MatMario->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, DKVento::Forca())); MatMario->SetScalarParameterValue("VentoF", 0.f); MatMario->SetScalarParameterValue("Olhos", 0.f); MatMario->SetScalarParameterValue("Chama", 0.f); } if (MatCapaMario) { MatCapaMario->SetScalarParameterValue("Chama", 0.f); MatCapaMario->SetScalarParameterValue("Cobre", 0.f); } if (MatEspada) MatEspada->SetScalarParameterValue("Forca", 0.f); Chama = 0.f; TFuria = 9.f; bFuriaVista = false; Gelado = 0.f; Gelar(0.f); Calor = 0.f; if (MatPele) MatPele->SetScalarParameterValue("Calor", 0.f); for (UMaterialInstanceDynamic* M : { MatPele.Get(), MatOlho.Get(), MatRaff.Get(), MatLenda.Get(), MatMario.Get(), MatMarcao.Get(), MatSoberano.Get(), MatManto.Get() }) ZerarRostoEDano(M); Puxa = V3::ZeroVector; Inclina = AuraAgora = SolAgora = TParado = TFora = Carga = Tremeu = 0.f; TPouso = 9.f; Rastro->Limpar(); Capa->Reiniciar(); Queda = Voou = YAntes = 0.0; GolpeVisto = nullptr; Descansa = TParado = Impoe() ? 1.f : 0.f; AltGuarda = 0.f; TDor = TGuarda = TMao = 9.f; Mov.Reiniciar(); Dedos[0] = Dedos[1] = FDKMaoViva(); Aperto[0] = Aperto[1] = 0.f; if (L) { ReacaoVista = ReacaoDanoVista = L->nReacao; GuardaVista = L->nGuarda; VidaVista = L->vida; } }

/* ---------- quadro a quadro ---------- */
void ADKLutador::Mostrar(float Dt, float DtLuta, float Agora)
{
	if (!L) return;
	Entre = Agora; const dk::Cena* C = L->jogo.cena.get(); if (const bool bSome = (C && !C->visivel[L->lado]) || L->noPlaneta() || L->jogo.naEntrada(L->lado) < -1.5; IsHidden() != bSome) SetActorHiddenInGame(bSome);
	// entre dois passos das regras mostra o meio do caminho; teletransporte não tem meio
	dk::V P = L->pos, Olhar = L->dir; T = L->t;
	if (!L->pulou()) { P = L->posAntes; P.rumo(L->pos, Entre); }
	if (L->estado == dk::Est::volta) { const dk::V De = L->posAntes + L->vooAntes; P = L->pos + L->voo; if ((P - De).tam() < 20) { dk::V Q = De; Q.rumo(P, Entre); P = Q; } } // na Volta ao Mundo só a imagem viaja
	Olhar = L->dirAntes; Olhar.rumo(L->dir, Entre); if (Olhar.tam2() < 0.01) Olhar = L->dir;
	if (L->estadoAntes == L->estado && L->tAntes <= L->t && !L->pulou()) T = L->tAntes + (L->t - L->tAntes) * Entre;
	if (L->soberano() != bForma) Trocar(L->soberano()); // no clarão da cena, ou quando o round recomeça
	QueimarTraje(L->cfg.soberano && L->cfg.sombra.empty() && !bForma && L->estado == dk::Est::transformando && T >= L->jogo.R.soberCarga);
	if (L->lendario() != bLenda) TrocarLenda(L->lendario());
	if (L->cfg.portoes)
	{
		if (Pasta == TEXT("/Game/Marcao_V2")) // um corpo só, com os portões no material
		{
			PortaoVisto = L->portao;
			float AlvoGate = static_cast<float>(FMath::Clamp(L->portao, 0, 2));
			if (C && C->qual == dk::Cena::dragao && &C->a == L)
				AlvoGate = FMath::Max(AlvoGate, C->i == 0 ? 1.35f * FMath::Clamp(static_cast<float>(C->t) / 1.8f, 0.f, 1.f) : 2.0f);
			PortaoSuave += (AlvoGate - PortaoSuave) * DK::Amort(AlvoGate > PortaoSuave ? 12.f : 8.f, FMath::Max(Dt, 0.016f));
			for (UMaterialInstanceDynamic* M : MatsMarcaoV2) if (M) M->SetScalarParameterValue("GateLevel", PortaoSuave);
		}
		else if (L->portao != PortaoVisto)
		{
			PortaoVisto = L->portao;
			VestirCorpo(PortaoVisto == 2 && CorpoPortao8 ? TEXT("Lee8") : PortaoVisto == 1 && CorpoPortao6 ? TEXT("Lee6") : TEXT("Lee"));
		}
	}
	Relogio += DtLuta; TPouso += DtLuta; TSolta += DtLuta; TErgue += DtLuta; TFreia += DtLuta;
	if (const bool bAgarra = L->estado == dk::Est::agarrando; bAgarra != bAgarrava) { if (!bAgarra && L->estado == dk::Est::livre) TSolta = 0.f; bAgarrava = bAgarra; }
	if (!bPego) { Prende = PrendeMao = NoPiso = 0.f; bLevou = false; Desvio *= FMath::Exp(-DtLuta * 13.f); } bPego = false; // solto, volta aos poucos ao lugar das regras
	if (L->estado != dk::Est::arremessado) Par.Reset(); // solto de um agarrão ou jogado por um poder, não repete o par do golpe de antes
	if (L->nReacao != ReacaoVista && L->estado == dk::Est::arremessado && T < 0.06) // golpe forte: os dois passam a fazer o mesmo movimento, cada um a sua parte
	{
		Par = QualPar(); bParE = L->torce > 0; bParAr = L->noAr(); Aperta = ParGira = 0.f; bCola = !Par.IsEmpty() && Par != TEXT("par_estouro"); Colado = DK::Lugar(P);
		if (bCola && Par != TEXT("par_costas")) { const FVector Vem = GetActorRotation().UnrotateVector(-DK::Dir(L->alvo->d3)); ParGira = FMath::Clamp(static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Vem.Y, Vem.X))), -70.f, 70.f); } // apanha de frente para quem bate
	}
	else if (Dt > 0.f && DtLuta <= 0.f && L->estado == dk::Est::arremessado && T < 0.06) Aperta = FMath::Min(Aperta + Dt * 0.3f, 0.05f); // com a imagem parada o corpo ainda cede devagar em volta do punho
	if (bCola && L->estado == dk::Est::arremessado && T < 0.16) Desvio = (Colado - DK::Lugar(P)) * (1.0 - FMath::SmoothStep(0.02, 0.16, T)); else bCola = false; // e sai do lugar empurrado por ele, não de uma vez. Só a imagem: as regras já o levaram
	if (L->estado == dk::Est::cine || L->pulou()) Desvio = FVector::ZeroVector; // nas cenas os cortes não deixam resto
	if (L->estado == dk::Est::cine) Fisica.Parar();
	SetActorLocationAndRotation(DK::Lugar(P), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Olhar.z, Olhar.x)), 0.f));
	Pouso(DtLuta);
	Malha->GlobalAnimRateScale = L->estado == dk::Est::congelado || Dt <= 0.f ? 0.0001f : FMath::Max(DtLuta / Dt, 0.0001f); // zero faria o Unreal nem trocar a pose

	// quanto o corpo aponta para cima ou para baixo para atacar alguém em outra altura; no voo quem decide é DKMovimento
	float Quer = 0.f; const float Cima = Graus(L->d3.y);
	if (L->estado == dk::Est::livre) Quer = L->tRajada < 0.4 ? Cima * 0.7f : 0.f;
	else if (L->estado == dk::Est::ataque) Quer = FMath::Abs(Cima) > 12.f ? Cima * 0.8f : 0.f;
	else if (L->estado == dk::Est::metralha) Quer = Cima * 0.8f;
	else if (L->estado == dk::Est::trovao && L->golpeT && L->golpeT->fase == 1) Quer = Graus(L->golpeT->dir.y) * 0.7f;
	else if (L->estado == dk::Est::chidori && L->golpeT && L->golpeT->fase) Quer = Graus(L->golpeT->dir.y) * 0.7f;
	else if (L->raio && !L->cfg.olhos) Quer = L->raio->fogo ? Graus(L->raio->dir.y) * 0.85f : 0.f;
	else if (E(L->estado, { dk::Est::sopro, dk::Est::palma })) Quer = Cima * 0.7f;
	else if (L->raio || L->laser) Quer = Graus((L->laser ? L->laser : L->raio)->dir.y) * 0.5f;
	Inclina += (Quer - Inclina) * DK::Amort(14.f, DtLuta);
	Tremeu *= FMath::Exp(-DtLuta * 9.f); // cada soco de quem está segurando sacode o corpo
	Pose(DtLuta);
	if (UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); Tela && Tela->bMao) // arremessado e caído, a pose vira força e o corpo bate no que houver em volta
	{
		FDKTombo::FAgora A; A.L = L; A.Estruturas = Estruturas; A.Modelo = Malha->GetSkeletalMeshAsset(); A.T = static_cast<float>(T);
		A.Lugar = FTransform(GetActorQuat() * Malha->GetRelativeRotation().Quaternion(), GetActorLocation() + Desvio, FVector(Escala)); Tombo.Passo(Tela->Esqueleto, Tela->Mao, Tela->Piso, A, DtLuta, Tela->Molde);
	}
	else Tombo.Parar();
	if (L->cfg.espada) UsarEspada(DtLuta);
	FVector Treme = FVector::ZeroVector; // estremece enquanto a imagem segura o impacto
	if (DtLuta <= 0.f && E(L->estado, { dk::Est::atingido, dk::Est::arremessado })) Treme.X = FMath::Sin(GetWorld()->GetRealTimeSeconds() * 170.f) * FMath::Clamp(static_cast<float>(L->jogo.gelo) * 42.f, 1.5f, 8.f); // quanto mais forte, mais sacode
	Malha->SetRelativeScale3D(FVector(Escala));
	Malha->SetRelativeLocation(Treme + GetActorRotation().UnrotateVector(Desvio));
	Capacete(DtLuta); Gelar(DtLuta); Desfazer(C && &C->v == L ? static_cast<float>(C->some) : 0.f);
	{
		// Degradação progressiva em batalha (3 barras de vida: capa + roupas/corpo) e expressões faciais / lip-sync
		const float VidaMax = FMath::Max(1.f, static_cast<float>(L->cfg.vida));
		const float QuerDano = FMath::Pow(FMath::Clamp(1.f - static_cast<float>(L->vida) / VidaMax, 0.f, 1.f), 0.85f);
		const float Perdeu = FMath::Max(0.f, static_cast<float>(VidaVista - L->vida));
		const bool bNovoImpacto = L->nReacao != ReacaoDanoVista;
		ReacaoDanoVista = L->nReacao; VidaVista = L->vida;
		if (bNovoImpacto && Capa && L->alvo && L->estado != dk::Est::cine) Capa->Tranco(DK::Dir(L->alvo->d3) * FMath::Clamp(L->forcaReacao * 460.0, 200.0, 800.0)); // o pano leva a pancada junto e chega depois do corpo
		DanoVisual += (QuerDano - DanoVisual) * DK::Amort(6.f, DtLuta);
		if (L->fogoNegro > 0.0) QueimadoVisual = FMath::Clamp(QueimadoVisual + DtLuta * 0.25f, 0.f, 1.f);
		if (Perdeu > 0.f || bNovoImpacto)
		{
			const dk::Lutador* O = L->alvo;
			const bool bFogoOuRaio = O && (O->raio || O->laser || O->cfg.fogo || O->cfg.chamas || E(O->estado, { dk::Est::bola, dk::Est::raio, dk::Est::laser, dk::Est::trovao, dk::Est::especial, dk::Est::onda, dk::Est::negras, dk::Est::chidori }));
			if (bFogoOuRaio) QueimadoVisual = FMath::Clamp(QueimadoVisual + FMath::Max(Perdeu / VidaMax * 1.9f, bNovoImpacto ? 0.16f : 0.f), 0.f, 1.f);
			if (O && O->cfg.espada && !O->raio && O->estado != dk::Est::negras && O->estado != dk::Est::chidori) CorteVisual = FMath::Clamp(CorteVisual + FMath::Max(Perdeu / VidaMax * 2.3f, bNovoImpacto ? 0.18f : 0.f), 0.f, 1.f);
		}
		if (QuerDano < 0.02f) { const float S = FMath::Exp(-DtLuta * 3.f); QueimadoVisual *= S; CorteVisual *= S; }

		// Lip-sync sincronizado com a fala + gritos de batalha + expressões de raiva e dor
		const float DtRosto = FMath::Max(Dt, 0.f);
		const float Fala = Som ? Som->NivelFala(DK::Texto(L->cfg.id)) : 0.f;
		const bool bGritoForte = E(L->estado, { dk::Est::ki, dk::Est::transformando, dk::Est::especial, dk::Est::raio, dk::Est::sopro, dk::Est::palma });
		const bool bNoSol = L->naOrbita() && L->t >= L->jogo.R.soberOrbita - 0.5 && L->t < L->jogo.R.soberDesce, bNoCeu = L->estado == dk::Est::transformando && L->cfg.soberano && L->t >= L->jogo.R.soberEspaco && L->t < L->jogo.R.soberRaio; // de frente para o sol, em paz; e em toda a viagem ele só abre a boca para falar
		const bool bGritoMedio = E(L->estado, { dk::Est::bola, dk::Est::roda, dk::Est::mare, dk::Est::tigre, dk::Est::atingido, dk::Est::arremessado });
		const dk::Cena* Mata = L->jogo.cena.get(); if (Mata && (Mata->qual != dk::Cena::pescoco || L->estado != dk::Est::cine)) Mata = nullptr; // no mata-leão: a raiva de quem aperta, a dor de quem está preso e, no fim, a angústia
		const bool bMata = Mata && &Mata->a == L, bAngustia = bMata && (Mata->final ? Mata->i == 0 : Mata->i == dk::Cena::pGrito) && Mata->t > 1.1 && Mata->t < 4.1, bPesar = bMata && (Mata->final || Mata->i >= dk::Cena::pEstrondo), bSufoca = Mata && !bMata && !Mata->final && (Mata->i < dk::Cena::pQuebra || (Mata->i == dk::Cena::pQuebra && Mata->t < dk::Cena::ESTALA));
		const dk::Regras& Rg = L->jogo.R; const float BocaLenda = L->estado != dk::Est::transformando || !L->cfg.lendario ? -1.f : T < Rg.lendaVaza ? 0.45f : T < Rg.lendaGrito ? 0.65f : T < Rg.lendaTroca ? 1.f : T < Rg.lendaEstouro - 0.05 ? 0.f : 1.f; // geme, grita, mostra o rosto de boca fechada e ruge
		const bool bDesperta = L->estado == dk::Est::transformando && !L->cfg.lendario && !L->cfg.soberano && !L->cfg.portoes; // o Boris e o Roveda: os olhos é que mudam, e a boca só abre para falar
		float BocaAlvo = BocaLenda >= 0.f ? FMath::Max(Fala, BocaLenda) : bDesperta ? Fala : bAngustia ? 1.f : bSufoca && Mata->i >= dk::Cena::pPrende ? FMath::Max(Fala, 0.55f) : L->estado == dk::Est::congelado ? 0.f : FMath::Max(Fala, bNoCeu ? 0.f : bGritoForte ? 0.85f : bGritoMedio ? 0.65f : 0.f);
		const bool bRaivaForte = L->transformado() || L->furioso || E(L->estado, { dk::Est::ataque, dk::Est::ki, dk::Est::transformando, dk::Est::especial, dk::Est::bola, dk::Est::raio, dk::Est::laser, dk::Est::trovao, dk::Est::chidori, dk::Est::onda, dk::Est::sopro, dk::Est::negras, dk::Est::puxar, dk::Est::agarrando, dk::Est::roda, dk::Est::mare, dk::Est::tigre });
		const bool bDescanso = E(L->estado, { dk::Est::vitoria, dk::Est::espera, dk::Est::caido });
		float RaivaAlvo = bNoSol ? 0.f : bMata ? (bPesar ? 0.25f : 1.f) : bRaivaForte ? 1.f : (bDescanso ? 0.f : (L->jogo.fase == dk::Fase::luta || L->estado == dk::Est::defesa ? 0.35f : 0.f));
		float DorAlvo = bAngustia || bSufoca ? 1.f : bPesar ? 0.7f : E(L->estado, { dk::Est::atingido, dk::Est::arremessado, dk::Est::caido }) ? 1.f : 0.f;
		if (const dk::Cena* Tg = L->jogo.cena.get(); Tg && Tg->qual == dk::Cena::tengai && !Tg->final && L->estado == dk::Est::cine) // o rival faz força e depois agoniza; o Boris, sério, e com raiva só ao acender o fogo
		{
			const int32 i = Tg->i; if (&Tg->a == L) { RaivaAlvo = i == dk::Cena::tFogo ? 1.f : i == dk::Cena::tOlhos && Tg->t > 1.8 ? 0.8f : i == dk::Cena::tContempla ? 0.f : 0.3f; DorAlvo = 0.f; }
			else if (i >= dk::Cena::tSegura && i <= dk::Cena::tOlhos) { RaivaAlvo = 1.f; DorAlvo = 0.5f; BocaAlvo = FMath::Max(BocaAlvo, 0.35f); } else if (i == dk::Cena::tFogo || i == dk::Cena::tBate) { const bool bArde = L->carvao > 0; RaivaAlvo = bArde ? 0.f : 1.f; DorAlvo = bArde ? 1.f : 0.5f; BocaAlvo = bArde ? 1.f : 0.35f; }
		}
		if (const dk::Cena* Fe = L->jogo.cena.get(); Fe && L->estado == dk::Est::cine && (Fe->qual == dk::Cena::sepulcro || Fe->qual == dk::Cena::agulha)) // o Roveda nunca grita: a raiva dele é fria. Quem está preso, sim
		{
			const int32 i = Fe->final ? 5 + Fe->i : Fe->i; if (&Fe->a == L) { RaivaAlvo = i >= 5 ? 0.45f : Fe->qual == dk::Cena::sepulcro && i >= 3 ? 0.9f : 0.55f; DorAlvo = 0.f; BocaAlvo = Fala; }
			else { RaivaAlvo = 0.f; DorAlvo = i >= 1 ? 1.f : 0.6f; BocaAlvo = FMath::Max(Fala, i < 5 ? 0.7f : 0.15f); }
		}
		if (L->cfg.metal && L->estado != dk::Est::cine && !E(L->estado, { dk::Est::atingido, dk::Est::arremessado, dk::Est::caido })) { BocaAlvo = FMath::Max(Fala, bGritoForte ? 0.18f : 0.f); RaivaAlvo *= 0.75f; }
		if (L->cfg.explode && Entrada() >= 0.f) RaivaAlvo = 0.85f; // o Raff já chega com raiva
		if (const dk::Cena* Av = L->jogo.cena.get(); Av && Av->qual == dk::Cena::aviso && L->estado == dk::Est::cine) // no Último Aviso: força na subida, calma na beira do espaço, raiva no mergulho; e o rival sem ar
		{
			const int32 i = Av->i; if (&Av->a == L) { const bool bCalmo = i == dk::Cena::aBorda || i == dk::Cena::aSolta || i == dk::Cena::aPaira; RaivaAlvo = bCalmo ? 0.12f : i == dk::Cena::aFura ? 0.55f : 1.f; if (i == dk::Cena::aDesce || i == dk::Cena::aImpacto) BocaAlvo = FMath::Max(BocaAlvo, 0.75f); }
			else { RaivaAlvo = 0.f; DorAlvo = i == dk::Cena::aFura || i == dk::Cena::aBorda ? 0.6f : 1.f; BocaAlvo = FMath::Max(BocaAlvo, i == dk::Cena::aPaira ? 0.15f : i == dk::Cena::aFura || i == dk::Cena::aBorda ? 0.4f : 0.7f); }
		}
		if (const auto& Tc = L->jogo.troca; Tc.ativo) // no choque de socos: raiva o tempo todo, dor de quem leva e o berro ao armar o soco cruzado
		{
			using dk::Partida; RaivaAlvo = 1.f; const bool bEu = Tc.vence == L->lado;
			if (Tc.etapa == 1) for (int32 n = 0; n < Partida::LANCES; n++)
			{
				const Partida::Lance& Q = Tc.lances[n]; const double J = Tc.t - Partida::LANCE_HORA[n] - Partida::LANCE_BATE; const bool bFim = n == Partida::LANCES - 1; if (bFim && J > -0.5 && J < 0) BocaAlvo = 1.f; if (J < -0.08 || J > (bFim ? 0.55 : 0.36)) continue;
				if (Q.vence == L->lado) BocaAlvo = 0.9f; else if (Q.vence == 1 - L->lado && J >= 0) DorAlvo = 1.f;
			}
			else if (Tc.etapa == 3) { if (bEu) BocaAlvo = Tc.t > Partida::REMATE_SOME ? 1.f : 0.5f; else DorAlvo = 1.f; }
		}
		BocaAgora += (BocaAlvo - BocaAgora) * DK::Amort(26.f, DtRosto);
		RaivaAgora += (RaivaAlvo - RaivaAgora) * DK::Amort(12.f, DtRosto);
		DorAgora += (DorAlvo - DorAgora) * DK::Amort(18.f, DtRosto);
		if (bRosto || bRostoARKit) Expressao(DtRosto, Fala);

		for (UMaterialInstanceDynamic* M : { MatPele.Get(), MatOlho.Get(), MatRaff.Get(), MatLenda.Get(), MatMario.Get(), MatMarcao.Get(), MatSoberano.Get(), MatManto.Get() })
		{
			if (!M) continue;
			M->SetScalarParameterValue("Boca", BocaAgora);
			M->SetScalarParameterValue("Raiva", RaivaAgora);
			M->SetScalarParameterValue("Dor", DorAgora);
			M->SetScalarParameterValue("Dano", DanoVisual);
			M->SetScalarParameterValue("Queimado", QueimadoVisual);
			M->SetScalarParameterValue("Corte", CorteVisual);
		}
		for (UMaterialInstanceDynamic* M : MatsLee) if (M) { M->SetScalarParameterValue("Dor", DorAgora); M->SetScalarParameterValue("Dano", DanoVisual); M->SetScalarParameterValue("Queimado", QueimadoVisual); M->SetScalarParameterValue("Corte", CorteVisual); }
	}
	Carbonizar(DtLuta);
	if (L->cfg.capa)
	{
		const bool bCongeladoCapa = L->estado == dk::Est::congelado;
		const dk::Cena* Junta = L->jogo.cena.get(); const bool bCargaCena = Junta && &Junta->a == L && Junta->qual == dk::Cena::pescoco && !Junta->final && Junta->i == dk::Cena::pCarga;
		const bool bKiCapa = L->estado == dk::Est::ki || bCargaCena;
		const bool bEspecialCapa = E(L->estado, { dk::Est::especial, dk::Est::bola, dk::Est::raio, dk::Est::onda, dk::Est::trovao });
		const float CampoCapa = bKiCapa ? 0.7f + 0.3f * FMath::Clamp(static_cast<float>(bCargaCena ? Junta->t / 2.0 : L->ki / L->jogo.R.ki), 0.f, 1.f) : 0.f; // concentrando: o campo gravitacional, mais forte quanto mais cheia a barra
		const float CargaCapa = bCongeladoCapa || bKiCapa ? 0.f : FMath::Clamp(AuraAgora * 1.15f + (bEspecialCapa ? 0.75f : 0.f), 0.f, 2.f);
		Capa->DefinirDano(DanoVisual, QueimadoVisual, CorteVisual);
		SoprarCapa(); Capa->Agendar(Malha, bCongeladoCapa && T > 0.25 ? 0.f : DtLuta, CargaCapa, CampoCapa); // a capa endurece junto
	}
	if (MatOlho) // vento realista na roupa do Boris: vento global da arena (N/S/L/O) + arrasto do movimento/voo + energia de Ki de baixo para cima
	{
		const V3 VelW(DK::Dir(L->vel)); const float Vel = VelW.Size();
		const V3 Brisa = DKVento::Vetor();
		const float ForcaVento = DKVento::Forca();
		const bool bKi = L->estado == dk::Est::ki || L->estado == dk::Est::transformando;
		const bool bPoder = bKi || E(L->estado, { dk::Est::bola, dk::Est::raio, dk::Est::trovao, dk::Est::especial, dk::Est::onda });
		const bool bCongelado = L->estado == dk::Est::congelado;
		const V3 QuerV = bCongelado ? V3::ZeroVector : (Brisa - VelW * 0.085f);
		const float QuerF = bCongelado ? 0.f : (ForcaVento * 0.28f + AuraAgora * 0.72f + (L->transformado() ? 0.55f : 0.f) + (bPoder ? 0.65f : 0.f) + (bKi ? 0.55f : 0.f) + FMath::Clamp(Vel / 28.f, 0.f, 0.9f));
		const float KV = DK::Amort(8.f, DtLuta);
		const float KF = DK::Amort(QuerF > VentoForca ? 16.f : 8.f, DtLuta);
		VentoAgora += (QuerV - VentoAgora) * KV; VentoForca += (QuerF - VentoForca) * KF;
		MatOlho->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, bCongelado ? 0.f : ForcaVento));
		MatOlho->SetScalarParameterValue("VentoF", FMath::Clamp(VentoForca, 0.f, 2.2f));
	}
	if (UMaterialInstanceDynamic* const Pano = bLenda ? MatLenda.Get() : MatRaff.Get()) // vento global N/S/L/O + carga de Ki / fúria na roupa do Raff (M_Raff) e na do Lendário (M_Lendario)
	{
		const V3 VelW(DK::Dir(L->vel)); const float Vel = VelW.Size();
		const V3 Brisa = DKVento::Vetor();
		const float ForcaVento = DKVento::Forca();
		const bool bCongelado = L->estado == dk::Est::congelado;
		const bool bKi = L->estado == dk::Est::ki || L->estado == dk::Est::transformando;
		const bool bPoder = E(L->estado, { dk::Est::especial, dk::Est::bola, dk::Est::raio });
		const V3 QuerV = bCongelado ? V3::ZeroVector : (Brisa - VelW * 0.085f);
		const float QuerF = bCongelado ? 0.f : (AuraAgora * 0.85f + (bKi ? 1.15f : 0.f) + (L->furioso || bLenda ? 0.65f : 0.f) + (bPoder ? 0.75f : 0.f) + FMath::Clamp(Vel / 32.f, 0.f, 0.55f));
		const float KV = DK::Amort(8.f, DtLuta);
		const float KF = DK::Amort(QuerF > VentoForca ? 18.f : 8.f, DtLuta);
		VentoAgora += (QuerV - VentoAgora) * KV; VentoForca += (QuerF - VentoForca) * KF;
		Pano->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, bCongelado ? 0.f : ForcaVento));
		Pano->SetScalarParameterValue("VentoF", FMath::Clamp(VentoForca, 0.f, 2.2f));
	}
	if (MatMario) // a calça, o casaco e as mangas do Mario: o mesmo vento da arena, mais o ar quente das chamas dele
	{
		const V3 VelW(DK::Dir(L->vel)); const bool bCongelado = L->estado == dk::Est::congelado; const V3 QuerV = bCongelado ? V3::ZeroVector : V3(DKVento::Vetor()) - VelW * 0.085f;
		const float QuerF = bCongelado ? 0.f : DKVento::Forca() * 0.28f + AuraAgora * 0.7f + Chama * 0.45f + (L->estado == dk::Est::ki ? 0.6f : 0.f) + FMath::Clamp(static_cast<float>(VelW.Size()) / 30.f, 0.f, 0.7f);
		VentoAgora += (QuerV - VentoAgora) * DK::Amort(8.f, DtLuta); VentoForca += (QuerF - VentoForca) * DK::Amort(QuerF > VentoForca ? 16.f : 8.f, DtLuta);
		MatMario->SetVectorParameterValue("Vento", FLinearColor(VentoAgora.X, VentoAgora.Y, VentoAgora.Z, bCongelado ? 0.f : DKVento::Forca())); MatMario->SetScalarParameterValue("VentoF", FMath::Clamp(VentoForca, 0.f, 2.2f));
	}
	if (L->cfg.espada) Rastro->Passo(Lamina(BaseDaLamina), Lamina(PontaDaLamina), bFora && bRisca && !L->cfg.chamas, DtLuta); // o do Mario é de fogo (ADKFogo::Lamina)
	if (Efeitos) Energia(Dt, DtLuta);
}

void ADKLutador::Desfazer(float Quanto)
{
	const bool bQuer = Quanto > 0.f, bEsta = Vestia.Num() > 0; if (!bQuer && !bEsta) return;
	UMeshComponent* Partes[] = { Malha, Espada, Bainha };
	if (bQuer && !bEsta)
	{
		if (!MatCinza) if (UMaterialInterface* M = DK::Material(TEXT("M_Desintegra"))) MatCinza = UMaterialInstanceDynamic::Create(M, this);
		if (!MatCinza) return;
		for (UMeshComponent* X : Partes) for (int32 i = 0; i < X->GetNumMaterials(); i++) { Vestia.Add(X->GetMaterial(i)); if (MatCabelo && X->GetMaterial(i) == MatCabelo) X->SetMaterial(i, DK::Material(TEXT("M_Nada"))); else X->SetMaterial(i, MatCinza); } // o cabelo queima primeiro
		Capa->SetVisibility(false);
	}
	if (bQuer) { MatCinza->SetScalarParameterValue("some", Quanto); for (UMeshComponent* X : Partes) X->SetOverlayMaterial(nullptr); Cobrir(nullptr); return; }
	int32 k = 0; for (UMeshComponent* X : Partes) for (int32 i = 0; i < X->GetNumMaterials(); i++, k++) if (Vestia.IsValidIndex(k)) X->SetMaterial(i, Vestia[k]);
	Vestia.Reset(); Capa->SetVisibility(L && L->cfg.capa); UMaterialInterface* M = bGeada ? static_cast<UMaterialInterface*>(MatGeada) : L && !L->cfg.sombra.empty() ? DK::Material(TEXT("M_Sombra")) : nullptr; for (UMeshComponent* X : Partes) X->SetOverlayMaterial(M); Cobrir(M);
}

/** o Amaterasu do Tengai Shinsei: manda a hora do incêndio a tudo o que ele veste, da pele ao cabelo (materiais/carvao.hlsl). O carvão fica até o round acabar, e as rachaduras esfriam aos poucos */
void ADKLutador::Carbonizar(float DtLuta)
{
	const float Quer = L ? static_cast<float>(L->carvao) : 0.f; if ((Quer <= 0.f && CarvaoVisto <= 0.f) || Vestia.Num() > 0) return;
	const dk::Cena* C = L->jogo.cena.get(); Brasa = Quer <= 0.f || Quer < CarvaoVisto || (C && C->qual == dk::Cena::tengai && C->i < dk::Cena::tContempla && !C->final) ? 1.f : FMath::Max(0.10f, Brasa - DtLuta * (Brasa > 0.4f ? 0.16f : 0.02f)); CarvaoVisto = Quer;
	for (UMeshComponent* X : { static_cast<UMeshComponent*>(Malha), static_cast<UMeshComponent*>(Capa) }) for (int32 i = 0; i < X->GetNumMaterials(); i++)
	{
		UMaterialInterface* const De = X->GetMaterial(i); if (!De) continue; UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(De); if (!M) M = X->CreateDynamicMaterialInstance(i, De);
		if (M) { M->SetScalarParameterValue("Carvao", Quer); M->SetScalarParameterValue("Brasa", Brasa); }
	}
}

/** quanto do caminho cada placa já andou sai só da hora da transformação; nada fica guardado além de há quanto tempo ele está sem o capacete */
void ADKLutador::Capacete(float DtLuta)
{
	static constexpr int32 ESTALO[20] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 8, 9, 9, 8, 7, 7, 6, 6 }; // em qual dos dez estalos cada placa encaixa: o casco, a borda, as faces, a testa e, por fim, as pontas
	const bool bMeu = L->cfg.metal && Placas.Num() == 20, bVira = bMeu && L->estado == dk::Est::transformando, bTem = bMeu && (bVira || L->transformado()); if (bTem) TSemCapacete = 0.f; else TSemCapacete += DtLuta;
	const dk::Regras& R = L->jogo.R; const float t = bVira ? static_cast<float>(T) : 99.f, Cada = static_cast<float>(R.ferroFecha - R.ferroJunta) / 10.f, Casco = static_cast<float>(R.ferroJunta) + Cada * 6.f, Cai = bTem ? -1.f : TSemCapacete; const bool bMostra = bMeu && Vestia.Num() == 0 && (bTem ? t > R.ferroErgue : Cai < 0.6f && bPlacas);
	if (const bool bSem = bMostra && bTem && t >= Casco + 0.03f; bMeu && bSem != bSemCabelo) { bSemCabelo = bSem; for (const TCHAR* N : { TEXT("M_Cabelo_Boris"), TEXT("M_Couro") }) if (const int32 i = Malha->GetMaterialIndex(N); i != INDEX_NONE) for (int32 Lod = 0; Lod < Malha->GetNumLODs(); Lod++) Malha->ShowMaterialSection(i, INDEX_NONE, !bSem, Lod); } // o casco é mais justo que o cabelo
	if (bMostra != bPlacas) { bPlacas = bMostra; for (UStaticMeshComponent* C : Placas) C->SetVisibility(bMostra); } if (!bMostra) return;
	const FVector Cabeca = DaCabeca.Inverse().TransformPosition(FVector::ZeroVector) + FVector(0, 1, 12); const double Folga = 5.0 * (1.0 - FMath::SmoothStep(Casco - 0.02f, Casco + 0.06f, t));
	for (int32 k = 0; k < 20; k++)
	{
		UStaticMeshComponent* const C = Placas[k]; if (!C->GetStaticMesh()) continue; const FVector Meio = C->GetStaticMesh()->GetBounds().Origin, Fora = (Meio - Cabeca).GetSafeNormal(); FVector Sai = Fora * Folga; FQuat Gira = FQuat::Identity; double Tam = 1.0; const float S = FMath::Frac(k * 0.618034f);
		if (bVira)
		{
			const float Parte = static_cast<float>(R.ferroErgue) + 0.03f * k, Chega = static_cast<float>(R.ferroJunta) + Cada * (ESTALO[k] + 1), Sobe = FMath::SmoothStep(Parte, Parte + 0.85f, t), Entra = FMath::Clamp((t - Chega + 0.26f) / 0.26f, 0.f, 1.f); const double Solto = 1.0 - static_cast<double>(Entra * Entra * Entra);
			const float A = S * UE_TWO_PI + t * 0.9f; const FVector Chao_ = FVector(FMath::Cos(A) * 95.0, FMath::Sin(A) * 95.0, 6.0) - Meio, Roda = (Fora + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 0.35) * (34.0 + 22.0 * S) + FVector(0, 0, 4.0 * FMath::Sin(t * 2.1f + k)); // primeiro do chão até em volta da cabeça; depois, de uma vez, para o lugar
			Sai = FMath::Lerp(Sai, FMath::Lerp(Chao_, Roda, static_cast<double>(Sobe)), Solto); Gira = FQuat(FVector(S - 0.5f, 0.7f - S, 0.4f).GetSafeNormal(), Solto * (1.1 + 2.2 * (1.0 - Sobe) + 0.3 * FMath::Sin(t * 1.7f + k))); Tam = FMath::Clamp((t - Parte) / 0.2f, 0.001f, 1.f);
		}
		else if (Cai >= 0.f) { Sai = Fora * (85.0 * Cai) - FVector(0, 0, 420.0 * Cai * Cai); Gira = FQuat(FVector(S - 0.5f, 0.7f - S, 0.4f).GetSafeNormal(), Cai * (5.0 + 5.0 * S)); Tam = FMath::Max(0.001, 1.0 - FMath::SmoothStep(0.35, 0.6, static_cast<double>(Cai))); }
		C->SetRelativeTransform(FTransform(FQuat::Identity, -Meio) * FTransform(Gira, Meio + Sai, FVector(Tam)) * DaCabeca);
	}
	if (MatCapacete) { MatCapacete->SetScalarParameterValue("Dano", DanoVisual); MatCapacete->SetScalarParameterValue("Carvao", CarvaoVisto); }
}

void ADKLutador::Magnetismo(const V3& Pes, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const dk::Cena* C = L->jogo.cena.get(); const float t = static_cast<float>(T), Alt = L->cfg.altura; const V3 Meio = Pes + V3(0, 0, Alt * 0.55f); float Olhar = L->transformado() ? 0.5f : 0.f; const FLinearColor Tom = DK::Cor(L->cfg.corRaio);
	if (L->estado == Est::transformando)
	{
		const float Ergue = static_cast<float>(R.ferroErgue), Abre = static_cast<float>(R.ferroAbre), Olhos_ = static_cast<float>(R.ferroOlhos); Olhar = t < Olhos_ ? 0.f : FMath::SmoothStep(Olhos_, Olhos_ + 0.25f, t) * (1.f + 0.5f * FMath::Exp(-FMath::Abs(t - Abre) * 4.f));
		if (t > Ergue && t < Abre) { const float K = FMath::SmoothStep(Ergue, Ergue + 0.8f, t) * 0.55f; Fx.Vibra(Pes + V3(0, 0, 0.1f), 3.4f, K, false, Tom, 0.13f); } // o campo no chão, longe do corpo
		if (const float s = t - Abre; s > 0.f && s < 0.6f) Fx.Entorta(Meio, 1.5f + 15.f * s, 1.6f * (1.f - s / 0.6f));
	}
	else if (E(L->estado, { Est::lanca, Est::algema, Est::enxame }) && !L->soltou) { const float A = FMath::Frac(Relogio * 1.3f); Fx.Entorta(Meio, 0.8f + 1.8f * A, 0.35f * FMath::Sin(UE_PI * A)); } // o ar treme enquanto ele puxa o ferro
	if (C && &C->a == L && C->qual == dk::Cena::agulha) Olhar = !C->final && C->i == 3 ? 1.f + 0.2f * FMath::Sin(Relogio * 9.f) : 0.7f;
	if (const float Te = Entrada(); Te >= 0.f)
	{
		Olhar = FMath::SmoothStep(3.5f, 3.75f, Te) * (0.35f + 0.9f * FMath::Exp(-FMath::Max(0.f, Te - 3.75f) * 1.8f));
		if (const float K = FMath::SmoothStep(static_cast<float>(dk::Partida::ROVEDA_POUSA) - 1.3f, static_cast<float>(dk::Partida::ROVEDA_POUSA) - 0.3f, Te) * (1.f - FMath::SmoothStep(static_cast<float>(dk::Partida::ROVEDA_LARGA), static_cast<float>(dk::Partida::ROVEDA_LARGA) + 0.3f, Te)); K > 0.02f) Fx.Vibra(V3(Pes.X, Pes.Y, static_cast<float>(L->piso) + 0.1f), 3.2f, 0.5f * K, false, Tom, 0.37f); // é o campo que o segura: ele não cai, é posto no chão
	}
	PoderOlho += (Olhar - PoderOlho) * DK::Amort(10.f, DtLuta); if (MatGlobo) MatGlobo->SetScalarParameterValue("Olhos", PoderOlho);
}

void ADKLutador::Gelar(float DtLuta)
{
	const bool bPreso = L && L->estado == dk::Est::congelado; Gelado = FMath::Clamp(Gelado + (bPreso ? DtLuta / 0.4f : -DtLuta / 1.7f), 0.f, 1.f);
	if (Gelo->IsVisible() != bPreso) Gelo->SetVisibility(bPreso);
	if (bPreso && MatGelo) MatGelo->SetScalarParameterValue("Nasce", FMath::SmoothStep(0.03f, 0.36f, static_cast<float>(T)));
	if (const bool bTem = Gelado > 0.f; bTem != bGeada)
	{
		bGeada = bTem; UMaterialInterface* M = bTem ? static_cast<UMaterialInterface*>(MatGeada) : L && !L->cfg.sombra.empty() ? DK::Material(TEXT("M_Sombra")) : nullptr; Cobrir(M); Espada->SetOverlayMaterial(M); Bainha->SetOverlayMaterial(M);
		if (MatCapaGeada) Capa->SetMaterial(0, bTem && !bForma ? static_cast<UMaterialInterface*>(MatCapaGeada) : PanoDaCapa()); if (MatManto) MatManto->SetScalarParameterValue("Cobre", 0.f);
	}
	if (MatCabelo) MatCabelo->SetScalarParameterValue("Cobre", Gelado);
	if (MatCapaMario && !bGeada) MatCapaMario->SetScalarParameterValue("Cobre", 0.f);
	if (bGeada) for (UMaterialInstanceDynamic* M : { MatGeada.Get(), MatCapaGeada.Get(), MatManto.Get(), MatCapaMario.Get() }) if (M) M->SetScalarParameterValue("Cobre", Gelado);
}

void ADKLutador::Energia(float Dt, float DtLuta)
{
	using dk::Est;
	const V3 Pes = Metros(GetActorLocation()), Meio = Pes + V3(0, 0, L->cfg.altura * 0.6); const FLinearColor Cor = DK::Cor(L->cfg.cor), CorR = DK::Cor(L->cfg.corRaio); ADKEfeitos& Fx = *Efeitos;
	if (L->palma && L->palma->solta) OndaDaPalma(DtLuta);
	if (const dk::Cena* Mata = L->jogo.cena.get(); Mata && &Mata->a == L && Mata->doEstalo() >= 0) OndaDoEstalo(V3(DK::Lugar(Mata->v.pos) / 100.0) + V3(0, 0, Mata->v.cfg.altura * 0.84f), static_cast<float>(Mata->doEstalo()));
	if (L->noPlaneta()) { AuraAgora = 0.f; return; } // está do outro lado do mundo
	if (L->ausente() && L->golpeT) // voando depressa demais: o ar se amontoa na frente dele e se fecha atrás
	{
		const V3 D = V3(DK::Dir(L->golpeT->dir)).GetSafeNormal(1e-6f, V3(1, 0, 0)); Fx.Entorta(Meio + D * 1.2f, 1.7f, 1.7f); Fx.Entorta(Meio - D * 2.f, 2.8f, 1.1f); Fx.Luz(Meio, V3(1.f, 0.95f, 0.88f), 26.f, 22.f);
		ADKEfeitos::FPontoOp O; O.Alfa = 0.5f; O.Cresce = 1.6f; for (int32 i = Vezes(1.6f, DtLuta); i > 0; i--) Fx.Poeira(Meio - D * Ale(0.5f, 5.f) + Solto() * 0.4f, Solto(), Branco, 0.6f, 0.45f, O);
	}
	Raio(DtLuta); Chidori(DtLuta); MaosProprias(); CalorDosOlhos(DtLuta); if (L->cfg.soberano) { AuraDoSol(DtLuta); Majestade(Pes, DtLuta); } else if (L->cfg.lendario) Furor(Pes, DtLuta); else if (L->cfg.chamas) Chamas(Pes, DtLuta); else if (L->cfg.metal) Magnetismo(Pes, DtLuta); else if (!L->cfg.transforma.empty()) Tempestade(Pes, DtLuta); if (L->fogoNegro > 0) Queimando(DtLuta); else FogoVisto = 0.f;
	const dk::Cena* C = L->jogo.cena.get();
	if (C)
	{
		if (!C->visivel[L->lado]) { AuraAgora = 0.f; return; }
		if (C->olhos.ativo && &C->a == L) // o raio do Ultimate sai com raiva: um feixe só, aberto, com pedaços escapando para todo lado
		{
			const V3 Fim = V3(DK::Dir(C->olhos.orig)) + V3(DK::Dir(C->olhos.dir)) * FMath::Max(C->olhos.comp, 1.0); const float Larg = static_cast<float>(C->olhos.larg);
			if (C->olhos.comp > 0) FeixeSoberano(Metros(BocaDoRaio()), Fim, FMath::Clamp(Larg * 0.16f, 0.05f, C->final ? 12.f : 1.3f), C->olhos.t, DtLuta); else FeixeDosOlhos(Fim, 0.f, Larg, C->olhos.t);
		}
		if (C->brilhoOlhos.quem == L->lado) for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; Fx.Ponto(O + D * FMath::Min(0.3f, 0.09f / FMath::Max(D.Size(), 0.01f)), CorR, C->brilhoOlhos.tam * (MatPele ? FMath::Clamp(D.Size() / 8.f, 0.12f, 1.f) : 1.f)); } // um pouco à frente do rosto
	}

	AuraAgora += (static_cast<float>(L->aura) - AuraAgora) * DK::Amort(12.f, DtLuta);
	if (DtLuta > 0.f) { const V3 V = V3::Dist(Antes, Pes) < 5.f ? ((Antes - Pes) / DtLuta).GetClampedToMaxSize(34.f) * 0.055f : V3::ZeroVector; Puxa += (V - Puxa) * DK::Amort(10.f, DtLuta); Antes = Pes; }
	Rasante(Pes, DtLuta);
	if (!L->cfg.usaKi) Campo(Pes, AuraAgora, DtLuta); else if (!L->cfg.chamas && AuraAgora > 0.02f) // a do Mario são as línguas de fogo de Chamas
	{
		float Cresce = 1.f; if (L->cfg.explode && L->estado == Est::ki && T > 0.26) Cresce = 1.05f + 0.15f * FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f) + 0.18f * FMath::Exp(-(static_cast<float>(T) - 0.26f) * 4.5f); // na carga do Raff a chama cresce com a barra
		const bool bDragao8 = L->cfg.portoes && (L->portao >= 2 || (C && C->qual == dk::Cena::dragao && &C->a == L));
		const bool bCloseRosto8 = C && C->qual == dk::Cena::dragao && &C->a == L && ((C->i == 1 && C->t >= 1.05) || (C->i == 2 && C->t >= 0.85) || (C->i == 6 && C->t >= 1.85));
		const bool bCloseRosto = bCloseRosto8 || (L->cfg.portoes && L->estado == Est::transformando && T < L->jogo.R.transRaio);
		const float AuraVis = bCloseRosto ? AuraAgora * 0.28f : AuraAgora * (L->cfg.lendario ? 0.42f : 0.7f); // a chama contorna o corpo, não o esconde
		Fx.Aura(Pes, Escala * Cresce, Relogio, AuraVis, Puxa, bDragao8 ? DK::Cor("#ff1e0a") : L->transformado() ? (L->cfg.portoes ? DK::Cor("#1e90ff") : L->cfg.lendario ? L->cfg.sombra.empty() ? DK::Cor("#8dff4a") : DK::Cor("#ff5a1e") : DK::Cor("#b79cff")) : Cor, !bCloseRosto);
		if (bCloseRosto) // luz de retrato no lugar da luz da aura: a principal, quase sem cor, de frente e de lado; por trás, o contorno na cor do portão
		{
			const V3 Rosto_ = (Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f, F(GetActorForwardVector()), S(F.Y, -F.X, 0.f);
			Fx.Luz(Rosto_ + F * 1.1f - S * 0.62f + V3(0, 0, 0.35f), V3(1.f, 0.90f, 0.82f), 3.2f, 7.f);
			Fx.Luz(Rosto_ - F * 0.95f + S * 0.65f + V3(0, 0, 0.35f), bDragao8 ? V3(1.f, 0.14f, 0.06f) : V3(0.30f, 0.58f, 1.f), 6.f, 6.f);
		}
		if (bDragao8 && !bCloseRosto8) Fx.Aura(Pes, Escala * Cresce * 1.15f, Relogio * 1.4f + 2.f, AuraAgora * 0.65f, Puxa, DK::Cor("#ff4510")); // 8º Portão: vapor carmesim intenso sem esconder o rosto!
	}

	if (L->estado == Est::especial && T < 0.8 && !L->noAr()) for (int32 i = Vezes(0.6f, DtLuta); i > 0; i--) Fx.Pedra(Pes, 1, 1.4f, 5.f);
	if (L->cfg.espada && !L->cfg.chamas && L->estado == Est::ki && T > 0.16 && L->estado != Est::cine) // Chidori na mão esquerda do Boris carregando ki
	{
		const V3 Mao = Metros(Osso("LeftHand")); const float K = FMath::SmoothStep(0.16f, 0.42f, static_cast<float>(T));
		const FLinearColor CorC = L->transformado() ? DK::Cor("#b79cff") : DK::Cor("#5ec2ff"), CorC2 = L->transformado() ? DK::Cor("#7a2bff") : CorR;
		Fx.Ponto(Mao, CorC, (0.28f + 0.16f * FMath::Sin(Relogio * 47.f)) * K);
		Fx.Luz(Mao, V3(CorC.R, CorC.G, CorC.B), (8.f + 10.f * K) * (0.85f + 0.15f * FMath::Sin(Relogio * 53.f)), 8.f);
		for (int32 i = Vezes(0.75f * K, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); Fx.Relampago(Mao, Mao + D * Ale(0.28f, 0.72f) + V3(0, 0, Ale(0.05f, 0.35f)), i % 2 ? CorC : CorC2, Ale(0.012f, 0.024f), Ale(0.06f, 0.11f), 0.2f); }
	}
	if (L->cfg.explode && L->estado != Est::cine)
	{
		if (L->estado == Est::ki && T >= 0.26)
		{
			const float Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f), F = 0.5f + 0.5f * Cheio, Pulso = FMath::Exp(-(static_cast<float>(T) - 0.26f) * 4.5f), Alt = L->cfg.altura; const bool bChao = !L->noAr(); // Pulso: só o do estouro, no começo; depois tudo corre sem parar
			Fx.Luz(Meio, V3(CorR.R, CorR.G, CorR.B), F * (3.5f + 8.f * Pulso) * (0.85f + 0.15f * FMath::Sin(Relogio * 41.f)), 15.f);
			for (int32 i = Vezes(0.05f * F + 0.25f * Pulso, DtLuta); i > 0; i--) // um raio ou outro corre pelo corpo; alguns descem e lambem o chão
			{
				const V3 P = Pes + V3(Ale(-0.4f, 0.4f), Ale(-0.4f, 0.4f), Ale(0.35f, 1.05f) * Alt); const float G = Ale(0, UE_TWO_PI), R = Ale(1.2f, 3.f); const V3 Q = bChao && i % 2 ? Pes + V3(FMath::Cos(G) * R, FMath::Sin(G) * R, 0.04f) : P + Solto() * 1.1f;
				Fx.Relampago(P, Q, CorR, Ale(0.012f, 0.022f), 0.1f, 0.16f);
			}
			if (bChao)
			{
				Fx.Levitar(L->lado, Pes, 0.15f + 0.3f * Cheio, DtLuta);
			}
		}
	}
	if (L->estado == Est::bola)
	{
		const V3 O = Metros(DK::Lugar(L->bocaKi())); const float C = FMath::Min(1.f, static_cast<float>(T) / 0.7f);
		if (L->cfg.fogo) // bola de fogo gigante crescendo acima da cabeça; o tamanho é o mesmo do projétil
		{
			const float R = 0.3f + (0.5f + C) * 0.5f * FMath::Min(1.f, static_cast<float>(T) / 0.18f); static const FLinearColor Claro = DK::Cor("#ffc23d"), Brasa = DK::Cor("#ff6a14");
			const bool bNegro = L->transformado();
			if (bNegro) Fx.BolaNegra(O, R, V3::ZeroVector, Vezes(3.5f, DtLuta));
			else
			{
				Fx.Bola(O, R * (1.f + FMath::Sin(T * 40) * 0.03f)); Fx.Labareda(O, R, V3::ZeroVector, Vezes(4.5f, DtLuta));
				Fx.Luz(O, V3(1.f, 0.44f, 0.12f), (16.f + 24.f * C) * (0.9f + 0.1f * FMath::Sin(Relogio * 37.f)), 14.f + 8.f * C);
				Fx.Entorta(O, R * 1.7f, 0.6f * (0.45f + 0.55f * C));
				for (int32 i = Vezes(0.75f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.6f); Fx.Brilho(O + D, D * -3.6f, Claro, 0.28f, 0.28f); }
				for (int32 i = Vezes(0.6f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); ADKEfeitos::FFagulhaOp Q; Q.Vida = Ale(0.25f, 0.65f); Q.Larg = Ale(0.01f, 0.024f); Q.G = -2.5f; Q.Brilho = 11.f; Fx.Fagulha(O + D * R * Ale(0.6f, 1.15f), D * Ale(2.f, 6.f) + V3(0, 0, Ale(1.5f, 4.5f)), i % 2 ? Claro : Brasa, Q); }
			}
			if (C > 0.95f) L->jogo.tremor = FMath::Max(L->jogo.tremor, 0.1);
		}
		else if (L->cfg.esfera) // cresce em cima da palma; o tamanho é o mesmo do projétil (bocaKi, em Lutador.cpp)
		{
			const float R = 0.42f * (0.5f + (bLenda ? 1.9f : 1.1f) * FMath::Min(1.f, static_cast<float>(T) / 1.25f)) * FMath::Min(1.f, static_cast<float>(T) / 0.22f);
			Fx.Esfera(O, R, CorR); for (int32 i = Vezes(0.9f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.2f); Fx.Brilho(O + D, D * -3.6f, CorR, 0.12f, 0.27f); }
			if (FMath::FRand() < 0.12f * DtLuta * 60.f) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); Fx.Soltar(dk::Fx::Relampago, FVector(O + D * R) * 100.0, FVector(O + D * (R + 0.7f) + Solto() * 0.4f) * 100.0, CorR, 0.02f, 0.1f); }
		}
		else // Marcão: bola de chi carregada com uma mão erguida para o alto
		{
			const float R = 0.3f + (0.5f + C) * 0.45f * FMath::Min(1.f, static_cast<float>(T) / 0.18f);
			Fx.Esfera(O, R, CorR); Fx.Entorta(O, R * 1.5f, 0.55f * (0.4f + 0.6f * C));
			for (int32 i = Vezes(0.85f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.3f); Fx.Brilho(O + D, D * -3.6f, CorR, 0.14f, 0.26f); }
			if (FMath::FRand() < 0.14f * DtLuta * 60.f) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); Fx.Soltar(dk::Fx::Relampago, FVector(O + D * R) * 100.0, FVector(O + D * (R + 0.65f) + Solto() * 0.35f) * 100.0, CorR, 0.02f, 0.1f); }
		}
	}
	if (L->estado == Est::sopro && L->sopro)
	{
		const V3 Rumo = V3(DK::Dir(T > 0.32 ? L->sopro->dir : L->d3)).GetSafeNormal(1e-6f, V3(GetActorForwardVector())), Boca = Metros(Olho(0)) - V3(0, 0, 0.09f) + Rumo * 0.06f;
		if (T > 0.32) Fx.Sopro(L->lado, Boca, Rumo, static_cast<float>(T) - 0.32f, DtLuta, bForma ? 2.f : 1.f); else if (T > 0.05) Fx.Inspirar(Boca, Rumo, DtLuta);
	}
	if (Gelado > 0.f) Fx.Frio(L->lado, Pes, L->cfg.altura, L->estado == Est::congelado ? Gelado : Gelado * 0.6f, DtLuta);
	if (L->estado == Est::arremessado && L->vel.tam() > 14) { ADKEfeitos::FPontoOp O; O.Alfa = 0.5f; O.Cresce = 0.8f; for (int32 i = Vezes(0.8f, DtLuta); i > 0; i--) Fx.Poeira(Meio, V3(0, 0, 0.4f), Branco, 0.3f, 0.35f, O); }
}

/** a Palma Sônica: o som quase não tem cor, o que se vê é o espaço entortando. Uma fila de anéis sai das mãos, cada um maior que o de trás, com um véu branco na frente e o ar estremecendo por dentro */
void ADKLutador::OndaDaPalma(float DtLuta)
{
	ADKEfeitos& Fx = *Efeitos; const dk::PalmaE& S = *L->palma; const dk::Regras& R = L->jogo.R;
	const float Alcance = static_cast<float>(R.soberPalmaAlcance), Frente = FMath::Max(0.f, static_cast<float>(S.frente - (L->pulou() ? 0.0 : R.soberPalmaVel * (1.0 - Entre) / 60.0))), Vive = 1.f - FMath::Square(FMath::Clamp(Frente / Alcance, 0.f, 1.f)); const V3 O(DK::Lugar(S.orig) / 100.0), D = V3(DK::Dir(S.dir)).GetSafeNormal(1e-6f, V3(1, 0, 0));
	auto Raio = [](float x) { return 0.9f + x * 0.46f; };
	for (int32 i = 0; i < 7; i++)
	{
		const float x = Frente - i * 1.9f; if (x < 0.f) break;
		const float K = Vive * (1.f - i / 8.f); Fx.Entorta(O + D * x, Raio(x), (i % 2 ? -1.5f : 2.4f) * K); // empurra e puxa: o fundo ondula
		if (i < 4) Fx.Vibra(O + D * x, Raio(x) * 0.9f, K * 1.3f, i % 2 != 0, Branco, 0.17f * i + 0.1f);
	}
	Fx.Luz(O + D * Frente, V3(0.9f, 0.95f, 1.f), 16.f * Vive, 18.f);
	V3 A, B; D.FindBestAxisVectors(A, B); ADKEfeitos::FPontoOp Q; Q.Alfa = 0.4f * Vive; Q.Cresce = 1.5f; Q.Freio = 3.f;
	for (int32 i = Vezes(9.f, DtLuta); i > 0; i--) { const float g = Ale(0.f, UE_TWO_PI), x = Frente - Ale(0.f, 1.2f); if (x < 0.f) continue; const V3 l = A * FMath::Cos(g) + B * FMath::Sin(g), P = O + D * x + l * Raio(x); if (P.Z > 0.05f) Fx.Poeira(P, l * 7.f + D * 14.f, Branco, 0.35f + x * 0.035f, 0.32f, Q); } // o vapor que se forma na beira do anel
}

void ADKLutador::OndaDoEstalo(const V3& Meio, float Ha)
{
	const float Frente = 0.6f + 62.f * (1.f - FMath::Exp(-Ha * 1.6f)), Vive = 1.f - FMath::SmoothStep(0.5f, 1.5f, Ha); if (Vive <= 0.f) return; ADKEfeitos& Fx = *Efeitos;
	for (int32 i = 0; i < 6; i++) { const float x = Frente - i * (0.5f + Frente * 0.09f); if (x < 0.3f) break; Fx.Entorta(Meio, x, (i % 2 ? -1.5f : 2.4f) * Vive * (1.f - i / 7.f)); } // empurra e puxa: o fundo ondula
	Fx.Vibra(Meio, FMath::Min(Frente, 14.f), Vive * FMath::Exp(-Ha * 2.f) * 1.4f, false, Branco, 0.31f); Fx.Luz(Meio, V3(0.92f, 0.96f, 1.f), 14.f * FMath::Exp(-Ha * 5.f), 16.f);
}

void ADKLutador::Campo(const V3& Pes, float F, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Cena* C = L->jogo.cena.get(); const bool bCena = C && &C->a == L && C->qual == dk::Cena::pescoco && !C->final && C->i == dk::Cena::pCarga; // no Ultimate dele a concentração é a mesma da luta
	const float Alt = L->cfg.altura, Cheio = FMath::Clamp(static_cast<float>(bCena ? C->t / 2.0 : L->ki / L->jogo.R.ki), 0.f, 1.f), t = Relogio; const V3 Meio = Pes + V3(0, 0, Alt * 0.5f); const FLinearColor Cor = DK::Cor(L->cfg.cor);
	const bool bJunta = L->estado == Est::ki || bCena, bRaiva = L->estado == Est::especial && T < 0.8, bAr = L->noAr();
	// aqui não vai luz: ela nascia dentro do peito e, sem sombra, atravessava o corpo e virava uma mancha azul nas costas dele em pleno voo
	if ((bJunta || bRaiva) && !bAr)
	{
		const float K = F * (bRaiva ? 1.f : (0.45f + 0.55f * Cheio) * FMath::SmoothStep(0.1f, 0.5f, static_cast<float>(bCena ? C->t : T))); if (K < 0.02f) return; // só depois de a mão encostar
		Fx.Vibra(Meio, 3.f, K, false, Cor, 0.13f); Fx.Vibra(Meio + V3(0, 0, 0.1f), 1.7f, K * 0.8f, false, Cor, 0.61f); Fx.Levitar(L->lado, Pes, K, DtLuta);
		{ const float A = FMath::Frac(t * 0.6f); Fx.Entorta(Meio, 0.7f + 2.6f * A, 0.45f * K * FMath::Sin(UE_PI * A)); } // o campo respira para fora
		return;
	}
	if (bJunta) // no ar: o espaço em volta se dobra para dentro do corpo
	{
		const float K = F * (0.5f + 0.5f * Cheio); const V3 C = Pes + V3(0, 0, Alt * 0.6f); Fx.Vibra(C, 3.8f, K * 1.25f, true, Cor, 0.13f); Fx.Vibra(C, 2.1f, K, true, Cor, 0.61f);
		for (int32 i = 0; i < 3; i++) { const float A = FMath::Frac(t * 0.95f + i / 3.f); Fx.Entorta(C, 3.6f - 3.f * A * A, -0.8f * K * FMath::Sin(UE_PI * A)); }
		return;
	}
	if (const V3 V(DK::Dir(L->vel)); L->dashing && V.Size() > 24.f) // depressa, o ar se amontoa na frente
	{
		const V3 D = V.GetSafeNormal(); const float K = L->rompeu ? 1.f : 0.45f; const V3 C = Pes + V3(0, 0, Alt * 0.55f);
		Fx.Entorta(C + D * 0.9f, 1.15f + 0.08f * FMath::Sin(t * 61.f), 1.5f * K); if (L->rompeu) Fx.Entorta(C - D * 1.4f, 2.f + 0.12f * FMath::Sin(t * 47.f), 0.9f);
		return;
	}
	if (F > 0.02f) Fx.Vibra(Meio, 2.f, F * 0.6f, false, Cor, 0.13f); // raio, laser e cenas
}

void ADKLutador::Rasante(const V3& Pes, float DtLuta)
{
	const V3 De = RasoAntes; RasoAntes = Pes; if (DtLuta <= 0.f || !Efeitos || !L->dashing || L->jogo.cena || L->estado == dk::Est::cine || L->pulou() || L->noPlaneta()) return;
	ADKEfeitos& Fx = *Efeitos; const V3 V(DK::Dir(L->vel)); const float Vh = V.Size2D(), Andou = V3::Dist2D(De, Pes); const bool bRocha = L->chao() > 0.5; const float Base = bRocha || L->chao() < 0 ? static_cast<float>(L->chao()) : Fx.Chao(Pes), H = Pes.Z - Base;
	const float F = FMath::SmoothStep(14.f, 36.f, Vh) * (1.f - FMath::SmoothStep(1.f, 5.f, H)); if (F < 0.04f || Andou < 0.01f || Andou > 6.f) return; // acima de 5 m o ar já não alcança o chão
	static const FLinearColor Terra = DK::Cor("#a98663"), Torrao = DK::Cor("#6b4d36"), Rocha = DK::Cor("#8f877c"); const FLinearColor& Cor = bRocha ? Rocha : Terra;
	const V3 D(V.X / Vh, V.Y / Vh, 0), S(-D.Y, D.X, 0), Z(0, 0, 1); const float Abre = L->rompeu ? 1.5f : 1.f; float s = 1.f;
	auto Quantos = [Andou](float PorMetro) { const float N = Andou * PorMetro; return FMath::Min(FMath::FloorToInt32(N) + (FMath::FRand() < FMath::Frac(N)), 12); };
	auto Nasce = [&](float Longe) { s = FMath::RandBool() ? 1.f : -1.f; const V3 M = FMath::Lerp(De, Pes, FMath::FRand()); return V3(M.X, M.Y, Base) + S * (s * Longe); };
	for (int32 i = Quantos(2.6f * (0.4f + 0.6f * F)); i > 0; i--) // duas cortinas baixas, que se abrem para os lados: no meio fica limpo, porque a câmera vem logo atrás
	{
		const float T = Ale(0.35f, 0.75f) * (0.7f + 0.5f * F); ADKEfeitos::FPontoOp O; O.Freio = 2.6f; O.Cresce = 1.9f; O.Alfa = 0.5f * F; O.Turb = 0.8f;
		const V3 P = Nasce(Ale(0.4f, 1.f)) + Z * T * 0.3f; Fx.Poeira(P, S * (s * Ale(2.5f, 6.5f) * Abre * F) + D * (Vh * Ale(0.04f, 0.14f)) + Z * (Ale(0.4f, 1.6f) * F * Abre), Cor, T, Ale(0.7f, 1.4f), O);
	}
	for (int32 i = Quantos(0.7f * F); i > 0; i--) // nuvens com volume, por baixo da poeira fina
	{
		const float T = Ale(0.5f, 0.9f) * Abre; ADKEfeitos::FFilmeOp O; const V3 P = Nasce(Ale(0.8f, 1.4f)) + Z * T * 0.28f; O.Vel = S * (s * Ale(3.f, 5.5f) * Abre) + D * (Vh * 0.08f) + Z * Ale(0.2f, 0.7f);
		O.Freio = 2.4f; O.Tam = T; O.Cresce = 2.1f; O.Vida = Ale(0.9f, 1.5f); O.Alfa = 0.45f * F; O.Gira = Ale(-0.4f, 0.4f); O.Luz = Cor; Fx.Filme(ADKEfeitos::Nuvem, P, Cor, O);
	}
	if (H > 2.5f) return; // mais alto que isso só a poeira se mexe
	for (int32 i = Quantos(1.5f * F); i > 0; i--) // torrões miúdos que saltam e caem
	{
		ADKEfeitos::FPontoOp O; O.G = 14.f; O.Freio = 0.4f; O.Alfa = 0.9f; const V3 P = Nasce(Ale(0.3f, 0.8f)) + Z * 0.08f; Fx.Poeira(P, S * (s * Ale(1.5f, 4.5f) * Abre) + D * (Vh * Ale(0.08f, 0.25f)) + Z * Ale(1.8f, 4.8f), bRocha ? Rocha : Torrao, Ale(0.03f, 0.08f), Ale(0.5f, 0.9f), O);
	}
	if (F > 0.6f && !bRocha && FMath::FRand() < Andou * 0.12f) Fx.Pedra(Nasce(0.6f), 1, 0.2f, 3.5f);
}

float ADKLutador::Piso() const { const double Z = GetActorLocation().Z, Chao = FMath::Min(Z, L ? L->chao() * 100.0 : 0.0); return static_cast<float>((Chao - Z - Desvio.Z) / Escala); }

/** som de pousar pela altura; teletransporte (rápido demais) e tombo não contam */
void ADKLutador::Pouso(float DtLuta)
{
	if (DtLuta <= 0.f) return;
	const double Z = GetActorLocation().Z / 100.0, Y = Z - L->chao(), Q = (YAntes - Z) / DtLuta; YAntes = Z;
	if (Y > 0.06) { TPassoSom = 0.25f; Voou = FMath::Max(Voou, Y); if (Q < 120) Queda = FMath::Max(Q, Queda * FMath::Exp(-DtLuta * 2.5)); return; }
	if (Som && L && (L->estado == dk::Est::livre || (L->estado == dk::Est::espera && L->passeia)) && !L->dashing && Mov.Andando() > 0.15f) // passos realistas na grama/terra ao andar ou correr no chão
	{
		const float Vel = static_cast<float>(L->vel.tam()), Cad = L->passeia && Vel < 4.f ? FMath::Clamp(0.5f / FMath::Max(Mov.Cadencia(), 0.1f), 0.35f, 0.8f) : FMath::Clamp(0.48f - Vel * 0.022f, 0.22f, 0.46f);
		if ((TPassoSom += DtLuta) >= Cad) { TPassoSom = 0.f; Som->Tocar(TEXT("passo")); }
	}
	else TPassoSom = 0.25f;
	if (Voou <= 0) return;
	const double V = Q < 120 ? FMath::Max(Q, Queda) : 0.0;
	if (Voou > 0.35 && V > 1 && !E(L->estado, { dk::Est::caido, dk::Est::arremessado, dk::Est::preso }) && !(L->estado == dk::Est::cine && L->jogo.cena && &L->jogo.cena->a != L)) { if (Som) Som->Tocar(V > (L->cfg.pesado ? 11 : 20) ? TEXT("pouso_forte") : TEXT("pouso")); if (V > 4) { TPouso = 0.f; PousoForca = FMath::GetMappedRangeValueClamped(FVector2f(4.f, 18.f), FVector2f(0.55f, 1.f), static_cast<float>(V)); bPousoForte = (V > (L->cfg.pesado ? 11 : 20) && (L->cfg.heroi || L->cfg.pesado)) || L->tQueda < 0.2; // quem caiu com força crava o joelho no chão
		const bool bPesado = V > 10; const FVector2D H(-L->vel.x * L->dir.z + L->vel.z * L->dir.x, L->vel.ponto(L->dir)); Pousada = TEXT("Aterrissa"); // caiu quase reto: o pouso comum. Vindo para algum lado, as pernas travam esse lado
		if (H.Size() > 2.5) Pousada = FString::Printf(TEXT("Pousa_%s_%s"), FMath::Abs(H.X) > FMath::Abs(H.Y) ? (H.X > 0 ? TEXT("RR") : TEXT("LL")) : H.Y > 0 ? TEXT("F") : TEXT("B"), bPesado ? TEXT("pesado_R") : FMath::RandBool() ? TEXT("leve_L") : TEXT("leve_R"));
		Mov.Pousar(bPesado, PousoForca); // e, se continua andando, entra correndo
		if (L->cfg.pesado && bPousoForte && Efeitos) { const V3 P = Metros(GetActorLocation()); Efeitos->Po(P, 2.f); Efeitos->Pedra(P, 8, 0.8f, 7.f); Efeitos->PoRasteiro(P, DK::Cor("#a98663"), 5.f, 0.8f); L->jogo.tremor = FMath::Max(L->jogo.tremor, 0.45); } } }
	Voou = Queda = 0.0;
}

/** gargalhada: o peito sacode em salvas, com um respiro entre elas. t: desde que começou; Dura: quanto dura */
void ADKLutador::Risada(FDKPose& P, float t, float Dura)
{
	using namespace dkp; if (t < 0.f || t > Dura) return;
	const float K = FMath::Clamp(t * 5.f, 0.f, 1.f) * FMath::Clamp((Dura - t) * 5.f, 0.f, 1.f) * FMath::Clamp(1.6f + 2.2f * FMath::Sin(t * 3.4f), 0.f, 1.f), S = FMath::Sin(t * 31.f) * K;
	P[TroncoFrente] += S * 2.6f; P[CabecaFrente] -= S * 3.4f; P[QuadrilZ] += S * 0.5f; for (int32 l = 0; l < 2; l++) { P[OmbroSobe + l * PorLado] += FMath::Max(0.f, S) * 5.f; P[BracoFrente + l * PorLado] += S * 2.2f; P[Cotovelo + l * PorLado] -= S * 2.6f; }
}

/* ---------- escolha do movimento de cada estado. O corpo é feito à mão (DKMovimento); só as cenas tocam clipe gravado ---------- */
void ADKLutador::Pose(float DtLuta)
{
	using dk::Est; using namespace dkp;
	UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!Tela) return;
	const FDKAcervo& A = FDKAcervo::Pegar(); FDKMovimento& X = Mov; const bool bAr = L->noAr(), bReagiu = L->nReacao != ReacaoVista, bGuardou = L->nGuarda != GuardaVista;
	ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; TDor += DtLuta; TGuarda += DtLuta; TMao += DtLuta; if (!E(L->estado, { Est::livre, Est::espera, Est::transformando, Est::vitoria })) Altivo *= FMath::Exp(-9.f * DtLuta);
	if (L->estado == Est::cine) // a cena inteira é uma animação só, gravada com cada um no seu papel
	{
		const dk::Cena* C = L->jogo.cena.get(); const bool bAtaca = C && &C->a == L;
		const bool bAco = C && !C->final && C->qual == dk::Cena::aco, bArrastando = bAco && (C->i == 1 || C->i == 2), bColossal = C && C->final && C->qual == dk::Cena::aco && C->i == dk::Cena::dRaio;
		Tela->bSeco = (C && !C->final && C->relogioAntes <= 0.0) || (bAco && C->i >= 1 && C->i <= 3 && C->t < 0.1) || (bAco && bAtaca && (C->i == 5 || C->i == 6) && C->t < 0.1) || (bColossal && C->t < 0.1); // a cena abre num golpe com a imagem parada: ele já aparece encaixado
		if (bAtaca && !C->final && C->i == 0 && C->qual == dk::Cena::aco) // o soco no estômago: no clipe o braço cruza o próprio peito e some para a câmera, que está do lado dele
		{
			if (Tela->bSeco) X.Esquece();
			X.Mostra(TEXT("cena_soco"), A.Seq(TEXT("cena_soco"))->Em(C->mostrador(Entre)), 0.03f); FDKPose P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
		}
		if (bArrastando) // leva o rival pelo pescoço através das montanhas e esfrega as costas dele no chão; a mão e o corpo são presos em Pegar
		{
			const bool bChao = C->i == 2; const float t = Relogio, Muda = bChao ? 0.05f : 0.03f; if (C->i == 1 && C->t < 0.03) X.Esquece();
			FDKPose P = X.Pose(bAtaca ? (bChao ? TEXT("aco_arrasta") : TEXT("aco_voa")) : (bChao ? TEXT("preso_arrastado") : TEXT("preso_voa")));
			P[QuadrilX] += FMath::Sin(t * 71.f) * 0.6f; P[QuadrilZ] += FMath::Sin(t * 59.f) * 0.7f; P[TroncoFrente] += FMath::Sin(t * 43.f) * (bAtaca ? 1.f : 3.f);
			for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; const float Q = bAtaca ? 0.25f : 1.f; P[CoxaFrente + o] += FMath::Sin(t * 19.f + l * 2.6f) * 14.f * Q; P[Joelho + o] += FMath::Sin(t * 19.f - 1.f + l * 2.6f) * 16.f * Q; }
			X.Mostra(bChao ? TEXT("aco2") : TEXT("aco1"), P, Muda); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
		}
		if (bColossal && !bAtaca) // o rival diante do raio colossal: vê ele chegando e, quando encosta, é aberto por ele
		{
			if (C->t < 0.03) X.Esquece(); const bool bPegou = C->t >= 0.35; FDKPose P = X.Pose(bPegou ? TEXT("grudado") : TEXT("apavora")); const float t = Relogio, K = bPegou ? 2.6f : 0.8f; X.PernasNoAr(P);
			P[QuadrilX] += FMath::Sin(t * 71.f) * 0.7f * K; P[QuadrilZ] += FMath::Sin(t * 59.f) * 0.6f * K; P[TroncoFrente] += FMath::Sin(t * 43.f) * 1.4f * K; P[CabecaFrente] += FMath::Sin(t * 53.f) * 2.f * K; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * 37.f + l * 2) * 3.f * K; P[Cotovelo + l * PorLado] += FMath::Sin(t * 47.f + l) * 3.f * K; }
			X.Mostra(bPegou ? TEXT("colossal1") : TEXT("colossal0"), P, 0.05f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
		}
		if (bAtaca && ((bAco && C->i == 5) || bColossal)) // o raio solto: peito aberto, braços jogados para trás, o corpo inteiro apontado para o rival lá embaixo
		{
			if (C->t < 0.03) X.Esquece();
			FDKPose P = X.Pose(TEXT("soberano_fogo")); const float t = Relogio, Desce = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(-C->olhos.dir.y), -1.f, 1.f)));
			P[QuadrilFrente] += Desce * 0.7f; P[CabecaFrente] += Desce * 0.25f; P[QuadrilX] += FMath::Sin(t * 71.f) * 0.8f; P[QuadrilZ] += FMath::Sin(t * 59.f) * 0.8f; P[TroncoFrente] += FMath::Sin(t * 43.f) * 1.6f;
			for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * 67.f + l * 2) * 2.f; P[Cotovelo + l * PorLado] += FMath::Sin(t * 79.f + l) * 2.4f; }
			X.Mostra(TEXT("aco5"), P, 0.03f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
		}
		if (C && C->qual == dk::Cena::olhar_) // também feita à mão: ele transforma e olha; o rival queima, ajoelha e cai
		{
			const FString N = bAtaca ? TEXT("cena_olhar") : TEXT("cena_vitima_olhar"); const double Hora = C->mostrador(Entre); const FDKSequencia* Q = A.Seq(N);
			if (!Q) { X.Esquece(); Maos(DtLuta, nullptr); return; }
			FDKPose P = Q->Em(Hora); const float t = Relogio; P[TroncoFrente] += FMath::Sin(t * 1.7f) * 0.8f;
			const float K = bAtaca ? (C->i == 0 ? 1.f : C->i == 2 ? 0.7f : 0.f) : L->fogoNegro > 0 && Hora < 7.2 ? 1.8f : 0.f; // força ou desespero: treme inteiro
			if (K > 0.f) { P[QuadrilX] += FMath::Sin(t * 71.f) * 0.4f * K; P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * (bAtaca ? 67.f : 19.f) + l * 2) * (bAtaca ? 1.2f : 6.f) * K; P[Cotovelo + l * PorLado] += FMath::Sin(t * (bAtaca ? 79.f : 23.f) + l) * (bAtaca ? 1.4f : 6.f) * K; } }
			X.Mostra(N, P, 0.03f, C->t < 0.03); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, 0.f); return;
		}
		if (C && (C->qual == dk::Cena::meteoro || C->qual == dk::Cena::tengai || C->qual == dk::Cena::purgatorio || C->qual == dk::Cena::pescoco || C->qual == dk::Cena::dragao || C->qual == dk::Cena::aviso || C->qual == dk::Cena::alvorada || C->qual == dk::Cena::sepulcro || C->qual == dk::Cena::agulha)) // estas cenas são todas feitas à mão, para os dois
		{
			if (Tela->bSeco) X.Esquece();
			const FString N = FString(bAtaca ? TEXT("cena_") : TEXT("cena_vitima_")) + UTF8_TO_TCHAR(C->nomeCena()) + (C->final ? TEXT("_final") : TEXT("")); const double Hora = C->mostrador(Entre); const FDKSequencia* Q = A.Seq(N);
			if (!Q) { X.Esquece(); Maos(DtLuta, nullptr); return; } // conferir.py e o teste avisam se faltar
			FDKPose P = Q->Em(Hora); const float t = Relogio; P[TroncoFrente] += FMath::Sin(t * 1.7f) * 1.6f; P[CabecaFrente] -= FMath::Sin(t * 1.7f - 0.4f) * 1.2f; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[BracoFrente + o] += FMath::Sin(t * 1.7f - 0.6f + l) * 1.8f; P[CoxaFrente + o] += FMath::Sin(t * 1.3f + l * 1.9f) * 2.f; P[Joelho + o] += FMath::Sin(t * 1.3f - 0.7f + l * 1.9f) * 2.5f; }
			const float tC = static_cast<float>(C->t); float K = 0.f; const bool bPurga = C->qual == dk::Cena::purgatorio, bPescoco = C->qual == dk::Cena::pescoco, bDragao = C->qual == dk::Cena::dragao, bAviso = C->qual == dk::Cena::aviso, bAlvorada = C->qual == dk::Cena::alvorada, bFerro = C->qual == dk::Cena::sepulcro || C->qual == dk::Cena::agulha, bTengai = bFerro || bAviso || bPurga || bPescoco || bDragao || bAlvorada || C->qual == dk::Cena::tengai;
			if (bFerro) { const int32 i = C->final ? 5 : C->i; const bool bSep = C->qual == dk::Cena::sepulcro; K = bAtaca ? (bSep ? (i == 4 && tC < 0.85f ? 1.1f : i == 3 ? 0.3f : 0.f) : i == 0 || i == 1 ? 0.35f : i == 4 ? 0.7f : 0.f) : i >= 5 ? 0.f : bSep ? (i <= 1 ? 1.5f : 0.8f) : i == 2 || i == 4 ? 1.7f : i == 1 ? 0.5f : 0.f; } // ele quase não se mexe: quem faz força é o rival
			else if (bDragao) K = bAtaca ? (C->i == 0 ? 0.35f + 0.8f * FMath::SmoothStep(0.2f, 1.8f, tC) : C->i == 1 ? (tC < 1.05f ? 1.5f : 0.2f) : C->i == 2 ? 0.8f + 0.9f * FMath::SmoothStep(0.0f, 1.5f, tC) : C->i == 3 || C->i == 4 ? 1.1f : C->i == 5 ? 1.6f : 0.15f) : (C->i == 5 && tC >= 0.8f ? 2.2f : C->i == 6 && tC < 1.2f ? 1.4f : 0.25f);
			else if (bAviso) K = bAtaca ? (C->i == dk::Cena::aDecola && tC < dk::Cena::PULA ? 0.8f : C->i == dk::Cena::aFura ? 0.7f * (1.f - FMath::SmoothStep(0.5f, 1.6f, tC)) : C->i == dk::Cena::aDesce ? 0.7f : 0.f) : (C->i == dk::Cena::aFura ? 1.2f * (1.f - 0.6f * FMath::SmoothStep(0.8f, 1.8f, tC)) : C->i == dk::Cena::aDesce && tC > dk::Cena::PEGA ? 1.4f : 0.f);
			else if (bPescoco)
			{
				const bool bGrito = C->final ? C->i == 0 : C->i == dk::Cena::pGrito;
				if (bAtaca) K = bGrito ? 0.5f * FMath::SmoothStep(0.6f, 1.1f, tC) * (1.f - FMath::SmoothStep(1.1f, 1.25f, tC)) + 1.7f * FMath::SmoothStep(1.2f, 1.3f, tC) * (1.f - FMath::SmoothStep(3.6f, 4.2f, tC)) + 0.35f * FMath::SmoothStep(4.f, 4.4f, tC) : C->final ? 0.2f : C->i == dk::Cena::pCarga ? 0.2f + 1.1f * FMath::SmoothStep(0.3f, 2.f, tC) : C->i == dk::Cena::pPrende ? 0.7f + 0.5f * tC / 2.6f : C->i == dk::Cena::pQuebra ? (tC < dk::Cena::ESTALA ? 1.4f : 0.f) : C->i == dk::Cena::pEstrondo && tC > 1.2f ? 0.55f : 0.f;
				else { K = !C->final && C->i == dk::Cena::pPrende ? 1.7f * (1.f - 0.75f * FMath::SmoothStep(1.8f, 2.5f, tC)) : 0.f; if (C->final || C->i >= dk::Cena::pEstrondo || (C->i == dk::Cena::pQuebra && tC > dk::Cena::ESTALA)) P = Q->Em(Hora); if (C->final || C->i >= dk::Cena::pEstrondo) { Morte = TEXT("pescoco_morto"); bMorteE = false; } } // o corpo sem vida não respira, e fica como caiu depois da cena
			}
			else if (bAlvorada) K = C->final && C->i ? 0.f : bAtaca ? (!C->final && C->i == 1 && tC < 0.55f ? 0.9f : !C->final && C->i >= 3 && C->i <= 5 ? 0.7f : 0.f) : !C->final && C->i == 5 && tC > 0.4f ? 1.6f : 0.f;
			else if (bPurga) K = bAtaca ? !C->final && C->i == 3 ? 0.8f * FMath::SmoothStep(0.1f, 1.1f, tC) : !C->final && C->i == 4 ? 0.35f : 0.f : C->final ? (C->i == 0 ? 1.4f : 0.f) : C->i == 3 || C->i == 4 ? 0.7f : C->i == 6 && tC < 0.6f ? 1.6f : 0.f; else if (bTengai) K = C->final ? 0.f : bAtaca ? (C->i == dk::Cena::tOlhos && tC > 0.5f && tC < 2.4f ? 0.5f : C->i == dk::Cena::tFogo ? 0.4f : 0.f) : (C->i == dk::Cena::tSegura && tC > 0.6f) || C->i == dk::Cena::tOlhos ? 2.2f : C->i == dk::Cena::tFogo ? 3.f : 0.f; else if (!C->final) K = bAtaca ? C->i == 3 ? 0.4f + 0.5f * FMath::SmoothStep(1.f, 4.f, tC) : C->i == 4 ? 0.8f : 0.f : C->i == 1 ? 0.8f : C->i == 4 ? 0.7f : C->i == 5 ? 2.2f : 0.f; else K = C->i == dk::Cena::fSai ? (tC > 1.9f ? 1.1f : 0.f) : C->i == dk::Cena::fLua ? (tC < 3.3f ? 1.3f : 0.f) : C->i == dk::Cena::fChao ? (tC > 1.5f ? 0.6f + 1.8f * FMath::SmoothStep(2.f, 4.f, tC) : 0.f) : C->i >= dk::Cena::fConsome && C->i <= dk::Cena::fSol ? 0.6f : C->i == dk::Cena::fVazio && tC > 3.3f ? (tC < 5.f ? 1.6f : 0.5f) : 0.f; // força: treme inteiro
			if (!bTengai && C->final && C->i == dk::Cena::fVazio) { const float F = FMath::Sin(t * 6.4f) * (tC < 3.3f ? 1.f : tC < 5.f ? 0.f : 0.55f); P[TroncoFrente] += F * 3.4f; P[CabecaFrente] -= F * 2.f; for (int32 l = 0; l < 2; l++) { P[OmbroSobe + l * PorLado] += F * 4.f; P[BracoAbre + l * PorLado] += F * 2.f; } } // ofegante
			if (C->qual == dk::Cena::tengai && !bAtaca && (C->final || C->i == dk::Cena::tContempla)) P = Q->Em(Hora); // em carvão no chão, nem respira
			if (K > 0.f) { P[QuadrilX] += FMath::Sin(t * 71.f) * 0.5f * K; P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * 67.f + l * 2) * 1.2f * K; P[Cotovelo + l * PorLado] += FMath::Sin(t * 79.f + l) * 1.4f * K; } }
			if (bAtaca && !bTengai) Risada(P, static_cast<float>(C->final ? -1.0 : Hora - 20.5), 1e9f);
			// longe do chão os pés se soltam; dentro do buraco o chão é onde ele está, e não o de cima
			const float Alto = static_cast<float>(GetActorLocation().Z * 0.01 - C->piso); if (const float Solta = FMath::SmoothStep(0.15f, 1.2f, Alto); Solta > 0.f) { FDKPose No = P; X.PernasNoAr(No); P.Rumo(No, Solta); }
			if (bPescoco && bAtaca && !C->final && C->i == dk::Cena::pEstrondo) { const float Q_ = QualMao(tC); P[CabecaGira] += 11.f * Q_; P[TroncoGira] += 4.f * Q_; P[CabecaLado] += 3.f * Q_; } // olha uma mão e depois a outra; no grito e de joelhos a pose fica firme
			X.Mostra(N, P, 0.03f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, FMath::Min(0.f, -Alto * 100.f / Escala)); return;
		}
		// os clipes começam na pose de repouso e só nos primeiros quadros chegam à da cena
		const double Hora = C ? (C->final ? C->mostrador(Entre) : FMath::Max(C->mostrador(Entre), bAtaca && C->qual == dk::Cena::tempestade ? 0.034 : 0.067)) : 0.0;
		if (C)
		{
			if (UAnimSequence* Clipe = Anim(FString(bAtaca ? TEXT("Cena_") : TEXT("Cena_Vitima_")) + UTF8_TO_TCHAR(C->nomeCena()) + (C->final ? TEXT("_Final") : TEXT(""))))
			{
				Tela->Marcar(Clipe, Hora, 0.06f);
				X.Esquece(); Maos(DtLuta, nullptr); return;
			}
			// Fallback procedural limpo quando o novo esqueleto SK_Marcao_Final e vitima de uma cena legada baseada em clipe
			const FDKSequencia* Q = A.Seq(TEXT("arremessado")); FDKPose P = Q ? Q->Em(static_cast<float>(Hora)) : X.Minha(TEXT("repouso"));
			X.Mostra(TEXT("arremessado"), P, 0.06f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
		}
		X.Esquece(); Maos(DtLuta, nullptr); return;
	}

	Tela->bSeco = false;

	// o movimento de verdade, venha do jogador ou de um empurrão
	FDKSituacao S; const dk::V& D = L->dir; const double Vx = -L->vel.x * D.z + L->vel.z * D.x, Vf = L->vel.ponto(D);
	S.Vel = FVector(Vx, Vf, L->vel.y).GetClampedToMaxSize(90.0); S.RumoMundo = FMath::RadiansToDegrees(FMath::Atan2(L->vel.z, L->vel.x));
	const bool bInvestindo = L->estado == Est::especial && T >= 0.8, bLivre = E(L->estado, { Est::livre, Est::espera }), bPerto = L->estado == Est::ataque && L->aprox > 0.05 && T < 0.05; TChega = bPerto ? TChega + DtLuta : 0.f;
	const bool bChega = bPerto && (bAr || TChega > 0.12f); // de perto, chega já armando o golpe; de longe, dispara
	S.bAr = bAr; S.bPasseio = L->passeia; S.bMarcha = L->cfg.espada && !L->cfg.chamas && Entrada() >= 0.f; S.bHeroi = L->cfg.heroi; S.bEsquiva = bLivre && L->passo > 0; S.bSalta = bAr && L->semAsas(); S.bQueda = S.bSalta && L->mergulha; S.bRapido = !S.bQueda && (bInvestindo || bChega || (L->estado == Est::livre && (L->dashing || (S.bSalta ? FVector2D(S.Vel).Size() : S.Vel.Size()) > 24.0))); S.bTurbo = bInvestindo || L->dragao > 0;
	S.Altura = GetActorLocation().Z / 100.0 - L->chao(); S.Ator = FTransform(GetActorRotation(), GetActorLocation()); S.Escala = Escala; if (Tela->Esqueleto.Valido()) { S.Perna = Tela->Esqueleto.Perna(); S.Anca = Tela->Esqueleto.Anca(); }
	if (!bAr && L->estado != Est::cine) // o relevo que as regras usam para o corpo, agora debaixo de cada pé
	{
		S.Solo = FMath::Min(GetActorLocation().Z, L->chao() * 100.0); const dk::Partida* J = &L->jogo; const double Y = S.Solo / 100.0;
		S.Relevo = [J, Y](double Px, double Py) { return J->pisoEm(dk::V(Px / 100.0, Y, Py / 100.0)) * 100.0; };
	}
	X.Passo(DtLuta, S);

	const bool bAmostrava = bAmostra; bAmostra = Amostra >= 0 && L->jogo.treino && bLivre && !bAr && !S.bRapido && !S.bEsquiva && !L->jogo.troca.ativo && S.Vel.Size() < 0.6 && L->tRajada > 0.4 && FDKAcervo::Mostruario().IsValidIndex(Amostra);
	if (bAmostra) // o mostruário: o corpo é todo da animação, sem passagem nem conserto por cima. Andou ou bateu, a luta volta; parou, ela recomeça
	{
		const FDKAmostra& M = FDKAcervo::Mostruario()[Amostra]; const float Dura = (M.Corpo.Quadros.Num() - 1) / 30.f; TAmostra = bAmostrava ? TAmostra + DtLuta : 0.f;
		const float t = FMath::Fmod(TAmostra, Dura + 0.7f); FDKPose P = M.bCiclo ? M.Corpo.Ciclo(TAmostra) : M.Corpo.Em(FMath::Min(t, Dura - 0.001f)); // a que não é ciclo descansa um instante no fim
		X.Esquece(); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
	}

	bool bNoChao = !bAr; float Mira = 0.f; // Mira: o corpo acompanha o alvo mais alto ou mais baixo
	auto Seq = [&A](const FString& N, float t) { const FDKSequencia* Q = A.Seq(N); return Q ? Q->Em(t) : FDKPose(); };
	auto Treme = [this](FDKPose& P, float K) { const float t = Relogio; P[QuadrilX] += FMath::Sin(t * 71.f) * 0.5f * K; P[QuadrilZ] += FMath::Sin(t * 83.f) * 0.4f * K; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[BracoFrente + o] += FMath::Sin(t * 67.f + l * 2) * 1.3f * K; P[Cotovelo + o] += FMath::Sin(t * 79.f + l) * 1.6f * K; } P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; P[CabecaLado] += FMath::Sin(t * 47.f) * 0.6f * K; };
	auto Poe = [&](const FString& Chave, FDKPose P, float Meia, bool bNovo = false, float Vivo = 0.f)
	{
		if (Vivo > 0.f) X.Vida(P, Vivo);
		if (bAr) X.PernasNoAr(P);
		X.Mostra(Chave, P, Meia, bNovo);
	};
	/** quem atira ou solta raio andando: pernas da passada, tronco da pose */
	auto Andando = [&](FDKPose P) { if (bAr || X.Andando() < 0.02f) return P; FDKPose Q = X.Chao(P); FDKMovimento::Tronco(Q, P, 1.f); return Q; };
	if (L->maoAlt != bMaoVista) { bMaoVista = L->maoAlt; TMao = 0.f; }
	if (L->estado != Est::ataque) GolpeVisto = nullptr;
	if (!L->derrotado()) Morte.Reset();
	if (L->estado != Est::livre) { VelPico = 0.f; TFreia = 9.f; if (L->estado != Est::caido) TErgue = 9.f; }
	/** de costas no chão até ficar em pé, apoiado no joelho; o que a captura não tem (mão e espada) é da guarda */
	auto Ergue = [&](const FDKReacao& R)
	{
		FDKPose P = X.Minha(TEXT("guarda")), Q = R.Em(FMath::Min(0.1f + TErgue * 2.2f, (R.Quadros.Num() - 1.01f) / 30.f)); if (L->torce < 0) Q = Q.Espelho(); // para o lado de onde veio o golpe
		for (int32 i = 0; i < Total; i++) { const int32 k = i < OmbroSobe ? i : OmbroSobe + (i - OmbroSobe) % PorLado; if (k != Fio && k != MaoTorce && k != MaoVira && k != MaoDobra) P[i] = Q[i]; }
		P.Limita(); return P;
	};

	if (const auto& Tc = L->jogo.troca; Tc.ativo && (Tc.etapa == 1 || Tc.etapa == 3)) // o choque de socos: quem encaixa bate, quem errou leva. A partitura se monta com o resultado de cada lance
	{
		using dk::Partida; const float Hora = static_cast<float>(FMath::Max(0.0, Tc.t - (1.0 - Entre) * Partida::PASSO)); const int32 Eu = L->lado; FDKSequencia S; auto Em = [&](double t, const TCHAR* N, bool bVira = false) { if (S.Chaves.Num() && t < S.Chaves.Last().T + 0.02f) return; S.Chaves.Add({ static_cast<float>(t), X.Pose(bVira ? *(FString(N) + TEXT("_m")) : N) }); };
		static const TCHAR* Arma[] = { TEXT("tr_arma"), TEXT("tr_arma_gancho"), TEXT("tr_arma_corpo"), TEXT("tr_arma_upper"), TEXT("tr_arma_chute"), TEXT("tr_arma_joelho"), TEXT("tr_arma_cotovelo"), TEXT("tr_arma_lado"), TEXT("tr_arma_cabeca"), TEXT("tr_arma_marreta") }; // na ordem de Partida::GOLPE_TROCA
		static const TCHAR* Bate[] = { TEXT("tr_direto"), TEXT("tr_gancho"), TEXT("tr_corpo"), TEXT("tr_upper"), TEXT("tr_chute"), TEXT("tr_joelho"), TEXT("tr_cotovelo"), TEXT("tr_lado"), TEXT("tr_cabeca"), TEXT("tr_marreta") };
		static const TCHAR* Dor[] = { TEXT("tr_leva"), TEXT("tr_dor_lado"), TEXT("tr_dor_corpo"), TEXT("tr_dor_cima"), TEXT("tr_leva"), TEXT("tr_dor_corpo"), TEXT("tr_dor_lado"), TEXT("tr_dor_corpo"), TEXT("tr_dor_cima"), TEXT("tr_dor_baixo") };
		static const TCHAR* Murro[2][4] = { { TEXT("tr_d"), TEXT("tr_e_alto"), TEXT("tr_d_baixo"), TEXT("tr_e") }, { TEXT("tr_e"), TEXT("tr_d_alto"), TEXT("tr_e_baixo"), TEXT("tr_d") } };
		if (Tc.etapa == 1)
		{
			Em(0, TEXT("tr_g")); for (int32 n = 0; n < Partida::LANCES; n++)
			{
				const Partida::Lance& Q = Tc.lances[n]; const double H = Partida::LANCE_HORA[n], C = H + Partida::LANCE_BATE; const int32 G = Q.golpe[Eu], O = Q.golpe[1 - Eu]; const bool bFim = n == Partida::LANCES - 1; double M[6]; const int32 Ms = Partida::murros(n, M);
				for (int32 i = 0; i < Ms; i++) Em(M[i], Murro[Eu][(i + n) % 4]);
				if (bFim) { Em(H - 0.52, TEXT("tr_g")); Em(H - 0.24, TEXT("tr_carrega"), Eu == 0); Em(H + 0.12, TEXT("tr_carrega"), Eu == 0); } else { Em(H - 0.34, TEXT("tr_g")); Em(H - 0.15, Arma[G]); Em(H + 0.12, Arma[G]); }
				if (Q.vence == Eu) { if (bFim) { Em(C, TEXT("tr_cruz_cima"), Eu == 0); Em(C + 0.16, TEXT("tr_cruz_cima_empurra"), Eu == 0); Em(C + 0.5, TEXT("tr_cruz_cima_empurra"), Eu == 0); } else { Em(C, Bate[G]); Em(C + 0.15, Bate[G]); Em(C + 0.40, TEXT("tr_g")); } }
				else if (Q.vence == 1 - Eu) { if (bFim) { Em(C, TEXT("tr_carrega"), Eu == 0); Em(C + 0.05, TEXT("tr_leva"), Eu == 0); Em(C + 0.5, TEXT("tr_leva"), Eu == 0); } else { Em(C, Arma[G]); Em(C + 0.05, Dor[O]); Em(C + 0.22, Dor[O]); Em(C + 0.44, TEXT("tr_g")); } }
				else if (Q.vence == -1 && bFim) { Em(C, Eu ? TEXT("tr_cruz") : TEXT("tr_cruz_cima"), Eu == 0); Em(C + 0.16, Eu ? TEXT("tr_cruz_empurra") : TEXT("tr_cruz_cima_empurra"), Eu == 0); Em(C + 0.5, Eu ? TEXT("tr_cruz_empurra") : TEXT("tr_cruz_cima_empurra"), Eu == 0); }
				else if (Q.vence == -1 && Q.nota[0] > 0) { Em(C, Murro[Eu][n % 2 * 3]); Em(C + 0.10, Murro[Eu][n % 2 * 3]); Em(C + 0.24, TEXT("tr_bloqueou")); Em(C + 0.42, TEXT("tr_g")); } // punho contra punho, e os dois são jogados para trás
				else if (Q.vence == -1) { if (n % 2 == Eu) { Em(C, Bate[G]); Em(C + 0.14, Bate[G]); } else { Em(C - 0.02, n % 4 < 2 ? TEXT("tr_abaixa") : TEXT("tr_tras")); Em(C + 0.16, n % 4 < 2 ? TEXT("tr_abaixa") : TEXT("tr_tras")); } Em(C + 0.40, TEXT("tr_g")); } // um bate no vazio, o outro escapa
				else { Em(C, bFim ? TEXT("tr_carrega") : Arma[G], bFim && Eu == 0); break; } // daqui para a frente ainda não aconteceu
			}
		}
		else if (const dk::Remate* Rm = Tc.vence >= 0 ? dk::Remate::de(L->jogo.l[Tc.vence]->cfg) : nullptr) // o golpe final próprio de quem venceu
		{
			for (const dk::Remate::Pose& K : Tc.vence == Eu ? Rm->eu : Rm->ele) { FDKPose Q = X.Pose(*DK::Texto(K.nome)); if (bAr && Q[dkp::Planta] + Q[dkp::Planta + dkp::PorLado] > 0.5f) X.PernasNoAr(Q); Q[dkp::QuadrilGira] += K.gira; Q[dkp::QuadrilFrente] += K.tomba; S.Chaves.Add({ static_cast<float>(K.t), Q }); }
		}
		else if (Tc.vence == Eu)
		{
			Em(0, TEXT("tr_arma_corpo")); Em(Partida::REMATE_CORPO - 0.08, TEXT("tr_arma_corpo")); Em(Partida::REMATE_CORPO, TEXT("tr_corpo")); Em(Partida::REMATE_CORPO + 0.12, TEXT("tr_corpo")); Em(Partida::REMATE_SOBE - 0.09, TEXT("tr_arma_upper")); Em(Partida::REMATE_SOBE, TEXT("tr_upper")); Em(Partida::REMATE_SOME - 0.02, TEXT("tr_upper"));
			Em(Partida::REMATE_SOME, TEXT("tr_arma_marreta")); Em(Partida::REMATE_DESCE - 0.07, TEXT("tr_arma_marreta")); Em(Partida::REMATE_DESCE, TEXT("tr_crava")); Em(Partida::REMATE_CHAO, TEXT("tr_crava")); Em(Partida::TROCA_REMATE, TEXT("tr_g"));
		}
		else
		{
			Em(0, TEXT("tr_grogue")); Em(Partida::REMATE_CORPO, TEXT("tr_grogue")); Em(Partida::REMATE_CORPO + 0.05, TEXT("tr_dor_corpo")); Em(Partida::REMATE_SOBE, TEXT("tr_dor_corpo")); Em(Partida::REMATE_SOBE + 0.06, TEXT("tr_dor_cima")); Em(Partida::REMATE_SOBE + 0.3, TEXT("tr_voa_alto")); Em(Partida::REMATE_DESCE, TEXT("tr_voa_alto"));
			Em(Partida::REMATE_DESCE + 0.05, TEXT("arremesso")); Em(Partida::REMATE_CHAO, TEXT("arremesso")); Em(Partida::REMATE_CHAO + 0.05, TEXT("caido_bate")); Em(Partida::TROCA_REMATE, TEXT("caido_bate"));
		}
		S.Fechar(); FDKPose P = S.Em(Hora); const float Arme = static_cast<float>(Partida::LANCE_HORA[Partida::LANCES - 1]); Treme(P, Tc.etapa == 1 && Hora > Arme - 0.3f && Hora < Arme + 0.7f ? 1.2f : 0.35f); P.Limita(); Fisica.Parar(); VelVista = DK::Dir(L->vel); /* o choque tem o próprio movimento: a sacudida de antes não volta no fim dele */ X.Mostra(TEXT("troca"), P, 0.012f, Hora < 0.02f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, Piso()); return;
	}

	switch (L->estado)
	{
	case Est::livre: case Est::espera:
	{
		if (const float Te = Entrada(); Te >= 0.f && (L->cfg.heroi || L->cfg.portoes || L->cfg.explode || L->cfg.espada || L->cfg.metal)) // a cena com que ele entra na luta; o lugar dele vem de Partida::encenar
		{
			using dk::Partida; if (Te < 0.04f) X.Esquece(); FDKPose P; TParado = 2.f; Descansa = L->cfg.portoes ? 0.f : 1.f; TFreia = 9.f; VelPico = 0.f; // depois dela, cada um fica na pose em que terminou
			if (L->cfg.heroi) { P = Seq(TEXT("entra_dedos"), Te); X.Vida(P, 0.5f); bNoChao = Te >= Partida::DEDOS_POUSA - 0.04; }
			else if (L->cfg.portoes) { P = Seq(TEXT("entra_marcao"), Te); bNoChao = Te >= Partida::MARCAO_POUSA; if (!bNoChao) P[QuadrilFrente] += 360.f * FMath::SmoothStep(0.25f, 0.88f, Te); else { X.Vida(P, 0.4f * FMath::SmoothStep(1.6f, 2.2f, Te)); P[Cotovelo] += 7.f * Chamando(Te); } }
			else if (L->cfg.explode) { P = Seq(TEXT("entra_raff"), Te); bNoChao = Te >= Partida::RAFF_BATE; if (bNoChao) { Treme(P, 3.5f * FMath::Exp(-(Te - static_cast<float>(Partida::RAFF_BATE)) * 5.f)); X.Vida(P, 0.8f * FMath::SmoothStep(1.1f, 2.f, Te)); } }
			else if (L->cfg.metal) { P = Seq(TEXT("entra_roveda"), Te); X.Vida(P, 0.5f); bNoChao = Te >= Partida::ROVEDA_POUSA - 0.04; }
			else if (L->cfg.chamas) { P = Seq(TEXT("entra_mario"), Te); X.Vida(P, 0.5f, Te < 1.f ? 1.f : 0.f); }
			else { const float Vai = X.Andando(); P = X.Chao(X.Descanso(1.f), 0.f); P[CabecaFrente] += 7.f * Vai; /* o queixo um pouco baixo, olhando o rival por baixo da testa */ FDKPose Q = Seq(TEXT("entra_boris"), Te); X.Vida(Q, 0.5f); P.Rumo(Q, 1.f - Vai); }
			X.Mostra(TEXT("entrada"), P, 0.09f); break;
		}
		const bool bVoa = bAr || S.bRapido || S.bEsquiva; const float Anda = FVector2D(S.Vel).Size();
		if (bAr) { VelPico = 0.f; TFreia = 9.f; }
		else // vinha correndo e soltou: a passada que trava, conforme o lado para onde ia
		{
			VelPico = FMath::Max(Anda, VelPico * FMath::Exp(-3.f * DtLuta)); if (Anda > 3.f) RumoFreia = FVector2D(S.Vel) / Anda;
			if (!bVoa && VelPico > 5.f && Anda < VelPico * 0.6f && TFreia > 0.6f)
			{
				const TCHAR* Lado = FMath::Abs(RumoFreia.X) > FMath::Abs(RumoFreia.Y) ? (RumoFreia.X > 0 ? TEXT("RR") : TEXT("LL")) : RumoFreia.Y > 0 ? TEXT("F") : TEXT("B");
				if (VelPico > 22.f && Lado[0] == TEXT('F')) Lado = TEXT("V"); // vinha na corrida rápida: senta mais o quadril e joga a perna longe
				Freada = FString::Printf(TEXT("Freia_%s_%s"), Lado, FMath::RandBool() ? TEXT("L") : TEXT("R")); FreiaForca = FMath::GetMappedRangeValueClamped(FVector2f(5.f, 14.f), FVector2f(0.5f, 1.f), VelPico); TFreia = VelPico = 0.f;
				if (TPouso > 0.35f) TPouso = 9.f; else TFreia = 9.f; // acabou de pousar: quem trava é o pouso, e não os dois
			}
		}
		const bool bLonge = !bVoa && X.Andando() < 0.05f && (Impoe() || L->dist > (L->cfg.heroi ? 6 : 8));
		TParado = bLonge ? TParado + DtLuta : 0.f; const float Quer = TParado > (Impoe() ? 0.12f : L->cfg.heroi ? 0.35f : 1.1f) ? 1.f : 0.f; Descansa += (Quer - Descansa) * DK::Amort(Quer > Descansa ? 5.f : 12.f, DtLuta);
		FDKPose P;
		if (L->nPulo != PuloVisto) { PuloVisto = L->nPulo; TMortal = 0.f; LadoMortal = S.Vel.Y < -4.0 ? -1.f : 1.f; } else TMortal += DtLuta; // o pulo dado no ar é um mortal, para o lado em que ele vai
		if (bVoa) { P = X.Voo(); if (S.bSalta && !S.bQueda && TMortal < 0.46f) { const float K = FMath::SmoothStep(0.f, 0.46f, TMortal); P.Rumo(X.Pose(TEXT("recolhe")), FMath::Sin(PI * K) * 0.85f); P[QuadrilFrente] += 360.f * K * LadoMortal; } if (bAr && TSolta < 0.45f) FDKMovimento::Tronco(P, Seq(L->joga.ativo ? TEXT("jogada_solta") : bLenda ? TEXT("martelo_solta") : L->cfg.arrasta ? TEXT("pegada_rosto_solta") : TEXT("pegada_solta"), TSolta), 1.f - FMath::SmoothStep(0.15f, 0.45f, TSolta)); }
		else
		{
			P = X.Chao(X.Descanso(Descansa), X.CruzaBracos() ? Descansa : 0.f);
			if (bPousoForte) { if (const float K = TPouso < 0.62f ? (1.f - X.Andando()) * (1.f - FMath::SmoothStep(0.34f, 0.62f, TPouso)) : 0.f; K > 0.f) P.Rumo(Seq(TEXT("pousa_forte"), TPouso), K); }
			else if (TPouso < 1.15f) if (const FDKReacao* R = A.Reacao(Pousada)) { P.Soma(R->Em(TPouso * 1.15f), PousoForca * (1.f - (Pousada == TEXT("Aterrissa") ? 0.7f : 1.f) * X.Andando())); P.Limita(); } // as pernas engolem a queda e os braços chegam depois; correndo, só um pouco
			if (TFreia < 1.2f && TPouso > 0.6f) if (const FDKReacao* R = A.Reacao(Freada)) { P.Soma(R->Em(TFreia * 1.15f), FreiaForca * FMath::SmoothStep(0.f, 0.08f, TFreia) * (1.f - 0.9f * X.Andando())); P.Limita(); } // voltou a andar: a passada manda
			if (TErgue < 0.9f) if (const FDKReacao* R = A.Reacao(Erguer)) P.Rumo(Ergue(*R), (1.f - X.Andando()) * (1.f - FMath::SmoothStep(0.62f, 0.9f, TErgue)));
			if (TSolta < 0.5f) P.Rumo(Seq(L->joga.ativo ? TEXT("jogada_solta") : bLenda ? TEXT("martelo_solta") : L->cfg.arrasta ? TEXT("pegada_rosto_solta") : TEXT("pegada_solta"), TSolta), (1.f - 0.7f * X.Andando()) * (1.f - FMath::SmoothStep(0.3f, 0.5f, TSolta))); // o braço que cravou o rival fica um instante no lugar
		}
		// o Soberano, quando nada o apressa, para no ar de peito aberto e punhos fechados, olhando de cima; no chão, os pés se soltam da terra
		const float QuerAltivo = bForma && !L->derrotado() && !S.bRapido && !S.bEsquiva && TSolta > 0.45f && L->tRajada > 0.4 && !L->semAsas() ? (bAr ? 1.f - FMath::SmoothStep(2.5f, 9.f, static_cast<float>(S.Vel.Size())) : (1.f - X.Andando()) * Descansa) : 0.f; Altivo += (QuerAltivo - Altivo) * DK::Amort(QuerAltivo > Altivo ? 3.2f : 9.f, DtLuta);
		const bool bLevita = !bVoa && Altivo > 0.25f; if (Altivo > 0.01f) { FDKPose Q = X.Pose(TEXT("imponente")); X.Vida(Q, 0.7f); Q[QuadrilZ] += FMath::Sin(Relogio * 1.15f) * 3.f + (bAr ? 0.f : 26.f); P.Rumo(Q, bLevita ? FMath::SmoothStep(0.25f, 0.8f, Altivo) : bVoa ? Altivo : 0.f); if (bLevita) bNoChao = false; }
		const bool bPousoNovo = !bVoa && TPouso < PousoVisto; PousoVisto = TPouso; // o tombo do pouso entra suave mesmo se o voo acabou um quadro antes
		const bool bTiroNovo = L->tRajada < TiroVisto && L->tRajada < 0.4; TiroVisto = static_cast<float>(L->tRajada); // cada tiro troca de braço: sai do braço anterior sem pulo
		if (L->tRajada < 0.4) // tiro solto: só o tronco, as pernas seguem no que estavam fazendo; Boris cospe fogo pela boca e Marcão arremessa bola de chi com a direita
		{
			const float K = 1.f - FMath::SmoothStep(0.2f, 0.4f, static_cast<float>(L->tRajada));
			const bool bChamas = L->cfg.chamas, bFerro = L->cfg.metal, bLancaMarcao = !bFerro && !bChamas && !L->cfg.olhos && !L->cfg.fogo && !L->cfg.esfera && L->grande;
			FDKPose Q = bFerro ? Seq(TEXT("tiro_roveda"), L->tRajada) : bChamas ? Seq(L->grande ? TEXT("solta_fenix") : L->maoAlt ? TEXT("tiro_mario") : TEXT("tiro_mario_volta"), L->tRajada) : L->cfg.olhos ? X.Pose(TEXT("olhos_fogo")) : L->cfg.fogo ? Seq(TEXT("sopra_fogo"), L->tRajada) : bLancaMarcao ? Seq(TEXT("lanca_marcao"), L->tRajada) : Seq(L->cfg.esfera && L->grande ? TEXT("lanca_esfera") : bLenda ? TEXT("leque") : TEXT("tiro"), L->tRajada);
			if (!bChamas && !L->cfg.olhos && !L->cfg.fogo && !bLancaMarcao && !L->maoAlt && !(L->cfg.esfera && L->grande)) Q = Q.Espelho(); FDKMovimento::Tronco(P, Q, L->cfg.olhos ? K * 0.6f : K); Mira = K;
		}
		if (L->cfg.chamas && TFuria < 1.f) FDKMovimento::Tronco(P, X.Pose(TEXT("coracao")), FMath::SmoothStep(0.f, 0.08f, TFuria) * (1.f - FMath::SmoothStep(0.55f, 1.f, TFuria))); // o coração incendeia: peito aberto e braços para trás, sem tirar o controle dele
		X.Mostra(bVoa ? TEXT("voo") : bLevita ? TEXT("levita") : TEXT("chao"), P, bLevita ? 0.12f : bTiroNovo ? 0.022f : bVoa ? (S.bEsquiva ? 0.03f : 0.055f) : 0.06f, bTiroNovo || bPousoNovo);
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (bChega) { X.Mostra(TEXT("voo"), X.Voo(), 0.05f); GolpeVisto = nullptr; break; } // ainda chegando perto
		const dk::Golpe& G = *L->golpe; const std::string& Id = G.id; const auto Dados = DK::Dados(); const auto It = Dados->golpes.find(Id); const dk::Golpe& Base = It != Dados->golpes.end() ? It->second : Dados->investida; const double B = Base.bateAnim, Dur = Base.durAnim;
		// golpe carregado ou de perseguição tem outro tempo: o movimento estica para o impacto cair na mesma hora
		// arma devagar, solta de uma vez e demora a sair do impacto
		const double Q = T < G.bate && L->toque <= 0 ? FMath::Pow(FMath::Max(T, 0.0) / FMath::Max(G.bate, 0.001), 1.5) * B : B + FMath::Pow(FMath::Clamp((T - G.bate) / FMath::Max(G.dur - G.bate, 0.001), 0.0, 1.0), 1.25) * (Dur - B);
		const bool bNovo = L->golpeNovo || !GolpeVisto; L->golpeNovo = bPerto; GolpeVisto = &G; // enquanto chega perto ainda não começou
		const FString Nome = It != Dados->golpes.end() ? DK::Texto(Id) : FString(TEXT("investida"));
		if (L->cfg.portoes && !bAr && AnimChuteGiratorioMarcao && (Nome == TEXT("giratorio") || Nome == TEXT("girado")))
		{
			// Chute giratorio Konoha Senpu (UniMate + Blender 4.5 a 60 FPS): sincroniza o pico do impacto (frame 38 = 0.633s) exatamente com G.bate!
			const float Len = FMath::Max(0.2f, AnimChuteGiratorioMarcao->GetPlayLength());
			const float Pico = FMath::Min(0.633f, Len * 0.46f);
			const float Bate = FMath::Max(0.05f, static_cast<float>(G.bate));
			const float DurG = FMath::Max(Bate + 0.05f, static_cast<float>(G.dur));
			const float Tf = static_cast<float>(T);
			const float TClipe = Tf < Bate ? (Tf / Bate) * Pico : Pico + FMath::Clamp((Tf - Bate) / (DurG - Bate), 0.f, 1.f) * (Len - Pico);
			Tela->Marcar(AnimChuteGiratorioMarcao, FMath::Clamp(TClipe, 0.f, Len - 0.01f), 0.045f);
			X.Esquece(); return;
		}
		const double Tg = L->toque > 0 ? FMath::Max(static_cast<double>(T), G.bate) : T; // já bateu: a imagem que congela é a do impacto, e não a de um instante antes
		// cada um pode ter as próprias capturas (@dedos, @boris, @marcao, @raff): o jeito dele de bater. O que não houver é o golpe de todos. O Raff usa as dele nas duas formas
		const bool bPesado = L->cfg.explode; const FString Dele = TEXT("@") + (bPesado ? FString(TEXT("raff")) : DK::Texto(L->cfg.id)); const FDKGolpeCaptura* Cap = A.GolpeCap(Nome.EndsWith(TEXT("_m")) ? Nome.LeftChop(2) + Dele + TEXT("_m") : Nome + Dele); if (!Cap) Cap = A.GolpeCap(Nome);
		if (Cap)
		{
			Poe(TEXT("golpe_") + Nome, Cap->Em(static_cast<float>(Tg), static_cast<float>(G.bate), static_cast<float>(G.dur), G.vezes <= 1), bPesado ? FMath::Clamp(static_cast<float>(G.bate) * 0.24f, 0.02f, 0.05f) : FMath::Clamp(static_cast<float>(G.bate) * 0.18f, 0.014f, 0.028f), bNovo && !(bPerto && TChega > DtLuta * 1.5f)); Mira = 1.f;
			break;
		}
		const FDKSequencia* Sq = A.Golpe(Nome);
		if (!Sq) { if (bNovo) { AnimsFaltando++; UE_LOG(LogTemp, Error, TEXT("Falta o golpe %s em movimentos.json"), *Nome); } break; }
		Poe(TEXT("golpe_") + Nome, Sq->Em(Q), FMath::Clamp(static_cast<float>(G.bate) * 0.2f, 0.018f, 0.032f), bNovo && !(bPerto && TChega > DtLuta * 1.5f)); Mira = 1.f;
		break;
	}
	case Est::segurando: { FDKPose P = X.Pose(TEXT("segura")); if (L->pe) P = X.Pose(TEXT("pre_sola")); else if (L->cfg.chamas) P = X.Pose(TEXT("m_lado_arma")); Treme(P, FMath::Min(2.2f, 0.6f + T * 1.6f)); Poe(TEXT("segura"), P, 0.05f); break; }
	case Est::defesa:
	{
		AltGuarda += (L->altGuarda - AltGuarda) * DK::Amort(16.f, DtLuta); if (bGuardou) TGuarda = 0.f;
		if (L->cfg.chamas) // a lâmina atravessada na frente, nas duas mãos: sobe, desce e recua com a pancada
		{
			FDKPose P = X.Pose(TEXT("defesa_mario")); const float Bateu = TGuarda < 0.38f ? FMath::Exp(-TGuarda * 11.f) : 0.f; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += AltGuarda * 24.f - Bateu * 12.f; P[Cotovelo + l * PorLado] += Bateu * 16.f; }
			P[TroncoFrente] -= Bateu * 9.f; P[CabecaFrente] -= AltGuarda * 8.f; P[QuadrilZ] -= FMath::Max(0.f, -AltGuarda) * 9.f; P.Limita(); Poe(TEXT("defesa"), P, bGuardou ? 0.012f : 0.04f, bGuardou, 0.8f); break;
		}
		FDKPose P = X.Pose(TEXT("defesa")); if (TGuarda < 0.38f) P = Seq(TEXT("bloqueio"), TGuarda); P.Rumo(X.Pose(AltGuarda > 0 ? TEXT("defesa_alta") : TEXT("defesa_baixa")), FMath::Abs(AltGuarda) * (TGuarda < 0.38f ? 0.6f : 1.f));
		Poe(TEXT("defesa"), P, bGuardou ? 0.012f : 0.04f, bGuardou, 0.8f); break;
	}
	case Est::percepcao: { FDKPose P = X.Pose(TEXT("percepcao")); P[QuadrilX] += FMath::Sin(Relogio * 1.7f) * 5.f; P[QuadrilLado] += FMath::Sin(Relogio * 1.7f + 0.5f) * 3.f; P[TroncoGira] += FMath::Sin(Relogio * 1.1f) * 7.f; P[TroncoLado] -= FMath::Sin(Relogio * 1.7f) * 5.f;
		if (const float K = FMath::Exp(-FMath::Max(0.f, static_cast<float>(L->tDesvio) - 0.08f) * 7.f); K > 0.02f) { const int32 B = L->ladoDesvio > 0 ? PorLado : 0; P[BracoFrente + B] += 48.f * K; P[BracoAbre + B] += 46.f * K; P[Cotovelo + B] -= 8.f * K; } // o braço varre o poder para fora
		Poe(TEXT("percepcao"), P, 0.07f, false, 1.4f); break; }
	case Est::ki: if (L->cfg.metal) // de pé, as palmas para cima: o ferro é que sobe em volta dele
	{
		const float Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f); FDKPose P = Seq(TEXT("ki_roveda"), T); for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += 10.f * Cheio; P[BracoAbre + l * PorLado] += 6.f * Cheio; } P[CabecaFrente] -= 6.f * Cheio; Treme(P, 0.15f + 0.25f * Cheio); P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * (bAr ? 2.f : 0.f); Poe(TEXT("ki_roveda"), P, 0.07f, false, 0.5f); break;
	}
	if (!L->cfg.usaKi) // sem ki: um joelho e o punho no chão, a cabeça sobe com a barra; no ar, peito aberto e punhos fechados
	{
		const float Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f), Ergue = FMath::SmoothStep(0.f, 1.f, Cheio) * FMath::SmoothStep(0.3f, 1.f, static_cast<float>(T)); FDKPose P = X.Pose(bAr ? TEXT("concentra_ar") : TEXT("concentra_chao"));
		P[CabecaFrente] -= Ergue * (bAr ? 26.f : 44.f); P[TroncoFrente] -= Ergue * (bAr ? 8.f : 0.f); Treme(P, (bAr ? 0.5f : 0.25f) + 0.5f * Cheio); if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(bAr ? TEXT("concentra_ar") : TEXT("concentra_chao"), P, bAr ? 0.07f : 0.05f, false, bAr ? 0.6f : 0.f); break;
	}
	if (L->cfg.explode) // um movimento só: encolhe, abre e fica. Daí em diante o corpo só se abre mais, junto com a barra, e quem se mexe é a energia (Energia, acima)
	{
		const float t = static_cast<float>(T), Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f); FDKPose P = Seq(TEXT("ki_raff_abre"), t);
		P.Rumo(X.Pose(TEXT("ki_raff_berra")), 0.55f * FMath::SmoothStep(0.f, 1.f, Cheio) * FMath::SmoothStep(0.5f, 1.1f, t));
		Treme(P, 0.45f + 0.35f * Cheio); if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(TEXT("ki_raff"), P, 0.045f); break;
	}
	if (L->cfg.chamas) // a espada de pé, nas duas mãos, diante do rosto; o fogo sobe em volta dele (Chamas)
	{
		const float t = static_cast<float>(T), Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f); FDKPose P = Seq(TEXT("ki_mario"), t);
		Treme(P, 0.2f + 0.5f * FMath::SmoothStep(0.2f, 0.5f, t) + 0.4f * Cheio); P[TroncoFrente] += FMath::Sin(Relogio * 4.4f) * 1.3f; if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(TEXT("ki_mario"), P, 0.06f); break;
	}
	if (L->cfg.espada) // pose do Sasuke (Chidori): monta a base devagar, agacha aberto com a mão direita à frente e a esquerda recuada carregando raios
	{
		const float t = static_cast<float>(T), Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f);
		FDKPose P = Seq(TEXT("ki_boris"), t);
		Treme(P, 0.25f + 0.65f * FMath::SmoothStep(0.18f, 0.45f, t) + 0.45f * Cheio);
		P[TroncoFrente] += FMath::Sin(Relogio * 5.5f) * 1.4f;
		if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(TEXT("ki_boris"), P, 0.085f); break;
	}
	if (L->cfg.usaKi) // Marcão (Vegeta): base larga, cotovelos abertos e punhos erguidos carregando ki
	{
		const float t = static_cast<float>(T), Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f);
		FDKPose P = Seq(TEXT("ki_marcao"), t);
		Treme(P, 0.35f + 0.85f * FMath::SmoothStep(0.15f, 0.4f, t) + 0.45f * Cheio);
		P[TroncoFrente] += FMath::Sin(Relogio * 6.5f) * 1.8f;
		if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(TEXT("ki_marcao"), P, 0.06f); break;
	}
	[[fallthrough]];
	case Est::onda: { FDKPose P = Seq(TEXT("ki"), T); Treme(P, T < 0.27 ? 0.6f : 1.4f + 0.7f * FMath::Sin(Relogio * 7.f)); P[TroncoFrente] += FMath::Sin(Relogio * 6.f) * 2.f; Poe(TEXT("ki"), P, 0.045f); break; }
	case Est::transformando: if (L->cfg.lendario) // de cabeça nas mãos, a energia vazando, o grito de braços abertos, o rosto erguido e o rugido; os tempos são os lenda... de regras.json
	{
		// uma peça só, do primeiro gemido à pose de depois do rugido (Ferramentas/animar/cmu/montar.py); no clarão da troca o corpo já é outro e a passagem é seca
		const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T), Grito = static_cast<float>(R.lendaGrito), Vira = static_cast<float>(R.lendaTroca), Bate = static_cast<float>(R.lendaEstouro); const bool bNova = t >= Vira;
		if (t >= Vira && t < Vira + 0.03f) X.Esquece();
		// cada plano da câmera tem a sua pose, parada e forte como um quadro desenhado; por cima, só a respiração e o tremor de quem faz força. A captura (Lenda_Transforma) abre a cena e a fecha, no rugido
		const FDKReacao* C = A.Reacao(TEXT("Lenda_Transforma")); if (!C) break; const float Cai = FMath::Clamp(t / FMath::Max(Grito, 0.01f), 0.f, 1.f), Fim = (C->Quadros.Num() - 1.01f) / 30.f; FDKPose P = C->Em(t < Grito ? 1.25f * Cai : FMath::Min(10.9f + FMath::Max(0.f, t - Bate), Fim));
		if (t >= Grito && t < Bate + 0.35f)
		{
			const float Plano = static_cast<float>(t < R.lendaPilar ? R.lendaGrito : t < R.lendaRosto ? R.lendaPilar : t < R.lendaLado ? R.lendaRosto : t < R.lendaColuna ? R.lendaLado : t < Vira ? R.lendaColuna : R.lendaTroca), Ja = t - Plano; if (Ja < 0.03f) X.Esquece(); // a imagem corta
			FDKPose Dele = X.Pose(t < R.lendaPilar ? TEXT("lenda_berro") : t < R.lendaRosto ? TEXT("lenda_pilar") : t < R.lendaLado ? TEXT("lenda_berro") : t < Vira ? TEXT("lenda_leque") : TEXT("lenda_novo"));
			const float Cresce = 1.f - FMath::Exp(-Ja * 2.2f), Ar = FMath::Sin(Relogio * 5.f); Dele[TroncoFrente] -= 4.f * Cresce + 0.8f * Ar; Dele[CabecaFrente] -= bNova ? 0.f : 3.f * Cresce; for (int32 l = 0; l < 2; l++) { Dele[OmbroSobe + l * PorLado] += 3.f * Cresce + Ar; Dele[BracoAbre + l * PorLado] += 5.f * Cresce; }
			P.Rumo(Dele, 1.f - FMath::SmoothStep(Bate, Bate + 0.35f, t));
		}
		Treme(P, t < Grito ? 0.25f + 0.4f * Cai : !bNova ? 0.7f : t < Bate ? 0.45f : 1.1f * FMath::Exp(-(t - Bate) * 0.9f));
		if (t >= Bate) // a captura não traz o giro do pulso: na forma nova os punhos se fecham de palmas para cima, e assim ficam
		{
			const FDKPose& Dele = X.Pose(TEXT("repouso_lendario")); const float K = FMath::SmoothStep(Bate, Bate + 0.35f, t); Descansa = 1.f; for (int32 l = 0; l < 2; l++) for (int32 i = MaoTorce; i <= MaoDobra; i++) P[i + l * PorLado] = Dele[i + l * PorLado] * K;
		}
		Poe(bNova ? TEXT("lenda1") : TEXT("lenda0"), P, 0.07f);
		break;
	}
	else if (L->cfg.soberano) // a raiva, o salto, os braços abertos para o sol, o mergulho e o pouso de meteoro; os tempos são os sober... de regras.json
	{
		const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T), Punho = static_cast<float>(R.soberPunho), Espaco = static_cast<float>(R.soberEspaco), Carga = static_cast<float>(R.soberCarga), Olhar = static_cast<float>(R.soberOlhar), Vira = static_cast<float>(R.soberTroca), Desce = static_cast<float>(R.soberDesce), Cai = static_cast<float>(R.soberCai), Bate = static_cast<float>(R.soberRaio);
		bNoChao = !bAr; if ((t >= Espaco && t < Espaco + 0.03f) || (t >= Cai && t < Cai + 0.03f) || (t >= Bate && t < Bate + 0.03f)) X.Esquece(); // a imagem corta: nada do corpo de antes
		if (t < Punho) // de cabeça baixa, punhos cerrados, os ombros subindo; ergue o rosto já com os olhos acesos
		{
			const float K = FMath::SmoothStep(0.1f, 1.1f, t), Ergue = FMath::SmoothStep(0.3f, 0.85f, t); FDKPose P = X.Minha(TEXT("repouso")); for (int32 i = BracoFrente; i <= MaoDobra; i++) P[dkp::E(i)] = P[dkp::D(i)] = X.Pose(TEXT("imponente"))[dkp::D(i)];
			P[CabecaFrente] += 24.f * (1.f - Ergue) + 7.f * Ergue; P[TroncoFrente] += 9.f * K; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[OmbroSobe + o] += 9.f * K; P[BracoAbre + o] += 7.f * K; P[Cotovelo + o] += 22.f * K; P[Joelho + o] += 6.f * K; }
			Treme(P, 0.1f + 0.7f * K * K); Poe(TEXT("soberano0"), P, 0.08f); break;
		}
		if (t < Punho + 0.28f) { FDKPose P = X.Pose(TEXT("solar_agacha")); Treme(P, 0.8f); X.Mostra(TEXT("soberano1"), P, 0.05f); break; }
		if (t < Espaco) { FDKPose P = X.Pose(TEXT("cruzeiro_dedos")); Treme(P, 0.6f); X.Mostra(TEXT("soberano2"), P, 0.035f); break; } // de punho para cima
		if (t < Desce) // sobe de punhos erguidos, freia, os braços descem num arco só pela frente do rosto e do peito e se abrem devagar, cada parte um pouco depois da outra (orbita_dedos, em movimentos.json); com a carga o peito estufa e a cabeça cai para trás; com o olhar aceso, ela volta e encara o sol. Aqui nada treme: ele flutua, respira fundo e a força aparece no corpo que se abre
		{
			FDKPose P = Seq(TEXT("orbita_dedos"), t - Espaco); const float Cheio = FMath::SmoothStep(Carga, Olhar - 0.3f, t), Encara = FMath::SmoothStep(Olhar - 0.35f, Olhar + 0.75f, t), Virou = t - Vira, Forca = FMath::SmoothStep(Olhar + 0.3f, Vira, t);
			P[TroncoFrente] -= 7.f * Cheio; P[CabecaFrente] += -10.f * Cheio * (1.f - Encara) + 12.f * Encara; for (int32 l = 0; l < 2; l++) P[OmbroFrente + l * PorLado] -= 5.f * Cheio;
			X.Vida(P, 0.4f); P[QuadrilZ] += FMath::Sin(Relogio * 1.1f) * 2.5f; P[QuadrilFrente] += FMath::Sin(Relogio * 0.7f + 0.6f) * 1.4f;
			const float Ar = Relogio * 1.5f, Golpe = Virou > 0.f ? FMath::SmoothStep(0.f, 0.14f, Virou) * FMath::Exp(-Virou * 1.7f) : 0.f; // Ar: a respiração funda, que sai do peito e chega às mãos por último; Golpe: no clarão o corpo se abre de uma vez e volta devagar
			P[TroncoFrente] -= FMath::Sin(Ar) * (0.8f + 1.5f * Cheio) + 4.f * Forca * (Virou < 0.f ? 1.f : FMath::Exp(-Virou * 1.4f)) + 9.f * Golpe; P[CabecaFrente] += FMath::Sin(Ar - 0.5f) * (0.7f + 0.9f * Cheio) - 7.f * Golpe;
			for (int32 l = 0; l < 2; l++)
			{
				const int32 o = l * PorLado; P[OmbroSobe + o] += FMath::Sin(Ar - 0.25f) * (0.8f + 1.6f * Cheio) + 3.f * Golpe; P[BracoAbre + o] += FMath::Sin(Ar - 0.6f) * (0.8f + 1.4f * Cheio) + 5.f * Forca * (Virou < 0.f ? 1.f : FMath::Exp(-Virou * 1.4f)); P[BracoFrente + o] -= 9.f * Golpe; P[Cotovelo + o] += FMath::Sin(Ar - 0.95f) * 1.8f; P[MaoDobra + o] += FMath::Sin(Ar - 1.3f) * 2.2f;
				P[CoxaFrente + o] += FMath::Sin(Relogio * 0.9f + l * 1.9f) * 2.f; P[Joelho + o] += FMath::Sin(Relogio * 0.9f - 0.7f + l * 1.9f) * 2.6f; // as pernas soltas, uma fora do tempo da outra
			}
			X.Mostra(TEXT("soberano3"), P, 0.09f); break;
		}
		if (t < Bate) // de punho à frente: tomba na direção da Terra e depois já vem em brasa, 65 graus para baixo
		{
			FDKPose P = X.Pose(TEXT("cruzeiro_dedos")); P[QuadrilFrente] += t < Cai ? 150.f * FMath::SmoothStep(Desce, Desce + 0.32f, t) : 155.f; Treme(P, t < Cai ? 0.6f : 1.3f); X.Mostra(TEXT("soberano4"), P, 0.05f); break;
		}
		FDKPose P = X.Pose(TEXT("pouso_heroi")), Q = X.Minha(TEXT("repouso")); const float K = FMath::SmoothStep(0.6f, 1.3f, t - Bate); X.Vida(Q, 0.6f); Treme(P, 1.6f * FMath::Exp(-(t - Bate) * 5.f)); P.Rumo(Q, K); Altivo = K; // crava no chão, segura e se levanta
		X.Mostra(TEXT("soberano5"), P, 0.045f); break;
	}
	else if (L->cfg.metal) // os olhos se fecham, as mãos se abrem e erguem o ferro; o capacete se monta; a cabeça sobe com os olhos acesos e os braços se abrem. Os tempos são os ferro... de regras.json
	{
		const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T); for (const double Corta : { R.ferroErgue, R.ferroJunta, R.ferroOlhos }) if (t >= Corta && t < Corta + 0.03) X.Esquece(); // a imagem corta
		FDKPose P = Seq(TEXT("ferro_roveda"), t); Treme(P, t < R.ferroErgue ? 0.05f : t < R.ferroOlhos ? 0.15f : t < R.ferroAbre ? 0.2f + 0.7f * (t - static_cast<float>(R.ferroOlhos)) : 1.3f * FMath::Exp(-(t - static_cast<float>(R.ferroAbre)) * 2.4f)); Poe(t < R.ferroErgue ? TEXT("ferro0") : t < R.ferroJunta ? TEXT("ferro1") : t < R.ferroOlhos ? TEXT("ferro2") : TEXT("ferro3"), P, 0.06f); break;
	}
	else if (L->cfg.chamas) // a mão no peito, os dois batimentos, o rosto erguido e a espada subindo; os tempos são os sol... de regras.json
	{
		const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T); for (const double Corta : { R.solOlhos, R.solErgue }) if (t >= Corta && t < Corta + 0.03) X.Esquece(); // a imagem corta
		FDKPose P = Seq(TEXT("sol_mario"), t); Treme(P, t < R.solErgue ? 0.08f : t < R.solAcende ? 0.3f + 0.9f * (t - static_cast<float>(R.solErgue)) : 1.6f * FMath::Exp(-(t - static_cast<float>(R.solAcende)) * 2.f)); Poe(t < R.solOlhos ? TEXT("sol0") : t < R.solErgue ? TEXT("sol1") : TEXT("sol2"), P, 0.05f); break;
	}
	// de cabeça baixa enquanto junta; ergue o rosto com o olho aceso e abre o peito quando o raio cai
	{
		const float t = static_cast<float>(T), Raio = static_cast<float>(L->jogo.R.transRaio); FDKPose P;
		if (t < Raio) { P = X.Minha(TEXT("repouso")); for (int32 i = BracoFrente; i <= MaoDobra; i++) P[dkp::E(i)] = P[dkp::D(i)]; P[TroncoFrente] -= 5.f * FMath::SmoothStep(Raio - 1.5f, Raio, t); } // braços soltos ao lado do corpo: nada tampa o rosto
		else P = Seq(TEXT("ki"), 0.27f + (t - Raio));
		Treme(P, t < Raio ? 0.1f + 0.3f * FMath::Max(0.f, t - static_cast<float>(L->jogo.R.transDois)) : 1.6f); // a câmera está a um palmo do rosto: treme pouco
		P[CabecaFrente] += 14.f * (1.f - FMath::SmoothStep(0.5f, 1.5f, t)); Poe(t < Raio ? TEXT("transforma0") : TEXT("transforma1"), P, 0.05f); break;
	}
	case Est::puxar: // estende a palma, segura a força e fecha a mão quando o rival vem
	{
		const float Pr = static_cast<float>(L->jogo.R.puxaPrep); FDKPose P = Seq(T < Pr ? TEXT("raio_carga") : TEXT("raio_fogo"), T < Pr ? T * 1.8f : T - Pr); Treme(P, T < Pr ? 0.4f : 1.4f); Mira = T < Pr ? 0.f : 1.f; Poe(T < Pr ? TEXT("puxa0") : TEXT("puxa1"), P, 0.035f); break;
	}
	case Est::negras: { const bool bFogo = T > L->jogo.R.negrasPrep; FDKPose P = Seq(bFogo ? TEXT("olhos_fogo") : TEXT("olhos_carga"), bFogo ? T - L->jogo.R.negrasPrep : T); Treme(P, bFogo ? 1.4f : 0.6f); Mira = 0.6f; Poe(bFogo ? TEXT("negras1") : TEXT("negras0"), P, 0.04f); break; }
	case Est::enxame: // a mão rege as lâminas; soltas, cada uma sai com um empurrão de uma das mãos
	{
		if (!L->soltou) { FDKPose P = Seq(TEXT("enxame_roveda"), T); P[BracoFrente] += FMath::Sin(Relogio * 3.4f) * 5.f; P[BracoAbre] += FMath::Cos(Relogio * 3.4f) * 6.f; Poe(TEXT("enxame0"), Andando(P), 0.06f); break; }
		FDKPose P = Seq(TEXT("tiro_roveda"), FMath::Min(static_cast<float>(L->tRajada), 0.3f)); if (!L->maoAlt) P = P.Espelho(); Mira = 1.f; Poe(TEXT("enxame1"), Andando(P), 0.02f); break;
	}
	case Est::lanca: { const bool bBloco = L->transformado(); const float Sai = static_cast<float>(bBloco ? dk::Lutador::PREPARA_BLOCO : dk::Lutador::PREPARA_LANCA); FDKPose P = Seq(bBloco ? TEXT("bloco_roveda") : TEXT("lanca_roveda"), T); Treme(P, T < Sai ? (bBloco ? 0.3f + 1.3f * T : 0.2f + 0.6f * T) : 1.2f * FMath::Exp(-(T - Sai) * 9.f)); Mira = T < Sai ? 0.f : 0.7f; Poe(bBloco ? TEXT("bloco") : TEXT("lanca"), P, 0.03f); break; }
	case Est::algema:
	{
		if (L->transformado()) { FDKPose P = Seq(TEXT("espinho_roveda"), T); if (T > dk::Lutador::PREPARA_ALGEMA) Treme(P, 1.1f * FMath::Exp(-(T - static_cast<float>(dk::Lutador::PREPARA_ALGEMA)) * 5.f)); Poe(TEXT("espinho"), P, 0.025f); break; }
		if (!L->puxando) { Mira = 0.7f; Poe(TEXT("algema0"), Seq(TEXT("algema_roveda"), T), 0.03f); break; }
		const float Ta = static_cast<float>(L->tAlgema), Fim = static_cast<float>(dk::Lutador::ERGUE_ALGEMA); FDKPose P = Seq(TEXT("algema_ergue_roveda"), FMath::Min(Ta, Fim)); if (Ta > Fim && L->puxaFerro) P.Rumo(Seq(TEXT("algema_puxa_roveda"), Ta - Fim), FMath::SmoothStep(0.f, 0.1f, Ta - Fim)); Treme(P, 0.5f); Mira = 0.4f; Poe(TEXT("algema1"), P, 0.05f); break; // a mão que sobe é a que o ergue
	}
	case Est::roda: { FDKPose P = Seq(TEXT("roda_mario"), T); Treme(P, 0.5f); Mira = 0.8f; Poe(TEXT("roda"), Andando(P), 0.04f); break; } // o braço da espada estendido para o rival; quem gira é a lâmina (UsarEspada)
	case Est::mare: { FDKPose P = Seq(TEXT("mare_mario"), T); if (T < dk::Lutador::PREPARA_MARE) Treme(P, 0.4f + 2.f * T); Poe(TEXT("mare"), P, 0.02f); break; }
	case Est::tigre: { FDKPose P = Seq(TEXT("tigre_mario"), T); if (T < dk::Lutador::PREPARA_TIGRE) Treme(P, 0.4f + 2.f * T); Poe(TEXT("tigre"), P, 0.02f); break; }
	case Est::bola: if (L->cfg.esfera) { const FDKReacao* Ca = bAr ? A.Reacao(TEXT("Carga_Esfera_Ar")) : nullptr; FDKPose P = Ca ? Ca->Ciclo(static_cast<float>(T)) : Seq(TEXT("esfera"), T); Treme(P, 0.4f + 0.7f * FMath::Min(1.f, static_cast<float>(T) / 1.25f)); Poe(TEXT("esfera"), Andando(P), 0.05f); break; }
	if (L->cfg.fogo) { FDKPose P = Seq(TEXT("bola_fogo"), T); Treme(P, 0.4f + 0.7f * FMath::Min(1.f, static_cast<float>(T) / 0.7f)); Mira = 0.85f; Poe(TEXT("bola_fogo"), P, 0.05f); break; }
	{ const FDKReacao* Ca = bAr ? A.Reacao(TEXT("Carga_Esfera_Ar")) : nullptr; FDKPose P = Ca ? Ca->Ciclo(static_cast<float>(T)) : Seq(TEXT("bola_marcao"), T); Treme(P, 0.4f + 0.7f * FMath::Min(1.f, static_cast<float>(T) / 0.7f)); Poe(TEXT("bola_marcao"), P, 0.05f); break; }
	case Est::metralha: { FDKPose P = Seq(TEXT("tiro"), 0.03f + TMao); if (!L->maoAlt) P = P.Espelho(); for (int32 l : { 0, PorLado }) if ((l == 0) != L->maoAlt) { P[BracoFrente + l] = 66.f; P[BracoAbre + l] = 26.f; P[Cotovelo + l] = 72.f; P[MaoTorce + l] = -20.f; P[MaoDobra + l] = 55.f; } P[QuadrilGira] *= 0.35f; P[TroncoGira] *= 0.7f; P[CabecaGira] = -(P[QuadrilGira] + P[TroncoGira]); Mira = 1.f; Poe(TEXT("metralha"), P, 0.02f); break; }
	case Est::trovao:
		Mira = 0.5f;
		if (!L->golpeT || L->golpeT->fase == 0) { FDKPose P = X.Pose(TEXT("trovao_prepara")); Treme(P, 1.f); Poe(TEXT("trovao0"), P, 0.06f); }
		else if (L->golpeT->fase == 1) { bNoChao = false; X.Mostra(TEXT("trovao1"), X.Pose(TEXT("trovao_corre")), 0.02f); }
		else Poe(TEXT("trovao2"), Seq(TEXT("trovao_corta"), L->golpeT->t), 0.015f);
		break;
	case Est::chidori:
	{
		const dk::TrovaoE* G = L->golpeT.get(); const int32 Fase = G ? G->fase : 0; if (G && G->choque) { FDKPose P = X.Pose(TEXT("chidori_fura")); Treme(P, 2.f); Mira = 0.6f; TFogo = 0.f; Poe(TEXT("chidori3"), P, 0.03f); break; } // a mão segura o raio
		if (Fase == 1) TFogo += DtLuta; else TFogo = 0.f;
		if (Fase == 0) { FDKPose P = Seq(TEXT("chidori_carga"), T); Treme(P, 0.5f + 1.3f * T); Poe(TEXT("chidori0"), P, 0.05f); }
		else if (Fase == 1) { FDKPose P = Seq(TEXT("chidori_corre"), TFogo); Treme(P, 0.8f); bNoChao = false; X.Mostra(TEXT("chidori1"), P, 0.03f); }
		else { FDKPose P = Seq(TEXT("chidori_fura"), G->t); if (G->t < 0.35) Treme(P, 1.3f); Mira = 0.6f; Poe(TEXT("chidori2"), P, 0.012f); }
		break;
	}
	case Est::agarrar: Poe(TEXT("agarra"), Seq(L->cfg.arrasta ? TEXT("bote_agarra_rosto") : TEXT("bote_agarra"), T), 0.035f); break;
	case Est::agarrando: // o corpo do rival vai junto da mão esquerda (Pegar)
	{
		const float Soco = SocoPreso(); auto Bate = [Soco](FDKPose& P) { P[TroncoGira] -= 18.f * Soco; P[OmbroFrente] += 20.f * Soco; };
		if (L->joga.ativo) { FDKPose P = Seq(TEXT("jogada"), T); if (T > 0.6 && T < 0.74) Treme(P, 1.2f); Poe(TEXT("jogada"), P, 0.03f); break; } // o arremesso no fim do combo
		if (L->arrasto > 0) { bNoChao = false; FDKPose P = X.Pose(TEXT("raff_arrasta")); Treme(P, 2.f); P[QuadrilZ] += FMath::Sin(Relogio * 23.f) * 1.5f; Bate(P); X.Mostra(TEXT("arrasta1"), P, 0.05f); break; }
		if (bLenda) { FDKPose P = Seq(TEXT("martelo"), T); if (T > dk::Lutador::MART_SOBE - 0.1) Treme(P, 1.8f); Poe(TEXT("martelo"), P, 0.03f); break; }
		if (L->cfg.arrasta && T > 0.38 && GetActorLocation().Z - L->chao() * 100.0 > 140.0) { bNoChao = false; X.Mostra(TEXT("arrasta2"), X.Pose(TEXT("raff_mergulha")), 0.045f); break; }
		Poe(TEXT("agarrando"), Seq(L->cfg.arrasta ? TEXT("pegada_rosto") : TEXT("pegada"), T), 0.03f); break;
	}
	case Est::laser: { FDKPose P = Seq(TEXT("olhos_fogo"), T); if (bForma && bAr) { P = X.Pose(TEXT("imponente")); P[CabecaFrente] -= 8.f; } Treme(P, 0.9f); Mira = 0.8f; Poe(TEXT("laser"), Andando(P), 0.035f); break; }
	case Est::raio:
	{
		const TCHAR* Jeito = L->cfg.olhos ? TEXT("olhos") : L->cfg.chamas ? TEXT("dragao") : L->cfg.espada ? TEXT("espada") : L->cfg.peito ? TEXT("peito") : TEXT("raio"); const bool bFogo = L->raio && L->raio->fogo; if (!bFogo) TFogo = 0.f; else TFogo += DtLuta;
		FDKPose P = bForma && bFogo ? X.Pose(bAr ? TEXT("soberano_fogo") : TEXT("soberano_grito")) : Seq(FString(Jeito) + (bFogo ? TEXT("_fogo") : TEXT("_carga")), bFogo ? TFogo : T); Treme(P, bFogo ? (bForma || bLenda ? 3.f : 1.5f) : 0.5f + T * 1.2f); if (bFogo) P[QuadrilY] -= FMath::Min(8.f, TFogo * 7.f); // o raio empurra quem solta
		Mira = bFogo ? 1.f : 0.f; Poe(bFogo ? TEXT("raio1") : TEXT("raio0"), P, bFogo ? 0.025f : 0.06f); break;
	}
	case Est::sopro: { FDKPose P = T < 0.32 ? Seq(TEXT("inspira"), T) : X.Pose(TEXT("sopra")); if (T >= 0.32) Treme(P, 0.8f); Mira = T < 0.32 ? 0.f : 0.8f; Poe(T < 0.32 ? TEXT("sopro0") : TEXT("sopro1"), P, 0.035f); break; }
	case Est::palma: { FDKPose P = Seq(TEXT("palma_sonica"), T); if (T < 0.5) Treme(P, T < 0.34 ? 0.4f + T * 2.f : 2.2f * (0.5f - T) / 0.16f); Mira = 0.8f; Poe(TEXT("palma"), P, 0.014f); break; }
	case Est::volta:
	{
		const dk::TrovaoE* G = L->golpeT.get(); const int32 Fase = G ? G->fase : 0; const float t = G ? static_cast<float>(G->t) : 0.f;
		if (Fase == 0) { FDKPose P = X.Pose(TEXT("solar_agacha")); Treme(P, 0.6f + t * 5.f); Poe(TEXT("volta0"), P, 0.04f); break; }
		if (Fase < 4) // deitado no ar, de punho na frente; quase chegando, puxa o braço para trás
		{
			bNoChao = false; FDKPose P = X.Pose(TEXT("cruzeiro_dedos")); P[QuadrilFrente] += Fase == 1 ? 72.f : 92.f; Treme(P, 1.2f);
			if (const float Arma = Fase == 3 ? FMath::SmoothStep(0.26f, 0.4f, t) : 0.f; Arma > 0.f) { FDKPose Q = X.Pose(TEXT("pre_direto")); X.PernasNoAr(Q); Q[QuadrilFrente] += 24.f; P.Rumo(Q, Arma); }
			X.Mostra(Fase == 3 ? TEXT("volta3") : TEXT("volta1"), P, 0.02f); break;
		}
		FDKPose P = Seq(TEXT("volta_soco"), t); if (t < 0.25f) Treme(P, 1.6f); Mira = 0.5f; Poe(TEXT("volta4"), P, 0.01f); break;
	}
	case Est::especial: if (bInvestindo) X.Mostra(TEXT("voo"), X.Voo(), 0.05f); else { FDKPose P = Seq(L->cfg.chamas ? TEXT("ergue_mario") : TEXT("especial"), T); Treme(P, 1.f + T * 1.5f); Poe(TEXT("especial"), P, 0.06f); } break;
	case Est::congelado: if (bReagiu || T < 0.05) X.Mostra(TEXT("gelo"), [&] { FDKPose P = X.Pose(TEXT("dor_corpo")); if (bAr) X.PernasNoAr(P); return P; }(), 0.01f); break;
	case Est::atingido:
	{
		if (L->noFerro()) // as barras do Roveda o prendem: de pé no ar, braços colados no corpo e pernas juntas. Ele força, e não cede; quando é levado, o corpo vai atrás do ferro
		{
			if (bReagiu) TDor = 0.f; bNoChao = false; const float t = Relogio, Soco = FMath::Exp(-TDor * 7.f), Luta = 0.5f + 0.5f * FMath::Sin(t * 5.3f + 1.2f * FMath::Sin(t * 2.1f)); FDKPose P = X.Pose(TEXT("preso_ferro")); P.Rumo(X.Pose(TEXT("preso_ferro_luta")), 0.75f * Luta * (1.f - Soco)); P.Rumo(X.Pose(TEXT("preso_ferro_bate")), 0.9f * Soco);
			const dk::V De(L->dir.z, 0, -L->dir.x); const float Fr = static_cast<float>(L->vel.ponto(L->dir)), La = static_cast<float>(L->vel.ponto(De)); P[QuadrilFrente] += 34.f * FMath::Tanh(Fr / 22.f); P[QuadrilLado] += 32.f * FMath::Tanh(La / 22.f); P[CabecaFrente] -= 14.f * FMath::Tanh(Fr / 22.f);
			P[QuadrilX] += FMath::Sin(t * 61.f) * 0.35f; P[TroncoFrente] += FMath::Sin(t * 53.f) * 0.9f; P[CabecaLado] += FMath::Sin(t * 41.f) * 1.1f; X.Mostra(TEXT("ferro"), P, 0.028f); break;
		}
		if (L->cravo > 0) { bNoChao = false; TDor = 9.f; X.Mostra(TEXT("cravado"), Seq(TEXT("cravado"), T), 0.014f, bReagiu); break; } // de costas na pedra, braços abertos; depois o corpo cede
		if (bReagiu)
		{
			TDor = 0.f; Dor = L->zona == "perna" ? TEXT("dor_perna") : L->zona == "cabeca" ? (L->varre ? TEXT("dor_rosto") : TEXT("dor_cabeca")) : TEXT("dor_corpo"); bDorE = L->torce > 0; /* as poses de dor viram para a direita de quem apanha; o golpe que vem da direita de quem bate empurra para lá */
			DorForca = FMath::Clamp(0.66f + 0.46f * static_cast<float>(L->forcaReacao), 0.7f, 1.22f) * Ale(0.92f, 1.08f); DorGira = Ale(-7.f, 7.f);
			bCostas = L->vel.ponto(L->dir) > 1.0; // empurrado para a frente: levou por trás
			if (const TArray<FString>* Quais = A.Dores(bCostas ? FString(TEXT("costas")) : Dor); Quais && Quais->Num()) { int32 i = FMath::Min(Quais->Num() - 1, FMath::FloorToInt32(Ale(0.f, static_cast<float>(Quais->Num())))); if ((*Quais)[i] == Captura) i = (i + 1) % Quais->Num(); Captura = (*Quais)[i]; } // nunca a mesma duas vezes seguidas, se houver outra
			else Captura.Reset();
		}
		// a pose dura é só o instante do impacto; quem leva o corpo dali até a guarda é a captura. As duas entram como diferença sobre a guarda de cada um: ninguém troca de base nem solta a bainha
		const float Tonto = FMath::Max(0.3f, static_cast<float>(L->atordoado)), Preso = 1.f - FMath::SmoothStep(0.05f, 0.34f, TDor * 0.5f / Tonto);
		FDKPose P = X.Minha(TEXT("guarda")), Q; Q.Soma(X.Pose(*Dor), Preso * (bCostas ? 0.35f : 1.f)); Q.Soma(X.Pose(TEXT("g")), -Preso * (bCostas ? 0.35f : 1.f));
		if (const FDKReacao* R = A.Reacao(Captura)) Q.Soma(R->Em(0.03f + TDor * FMath::Clamp(0.72f / Tonto, 0.9f, 1.6f)), 1.f - 0.6f * Preso);
		P.Soma(bDorE ? Q.Espelho() : Q, DorForca); P[QuadrilGira] += DorGira; P[CabecaGira] = 62.f * FMath::Tanh(P[CabecaGira] / 62.f); P.Limita(); // o pescoço não passa do ombro
		Poe(TEXT("dor"), P, 0.012f, bReagiu, 1.f - Preso); break;
	}
	case Est::arremessado:
	{
		bNoChao = false; FDKPose P = Seq(Par.IsEmpty() ? FString(TEXT("arremesso")) : Par, static_cast<float>(T) + Aperta); if (!Par.IsEmpty()) { if (bParE) P = P.Espelho(); if (bParAr) P[QuadrilZ] *= 0.25f; P[QuadrilGira] += ParGira * (1.f - FMath::SmoothStep(0.12f, 0.3f, static_cast<float>(T))); }
		const float K = FMath::Clamp((static_cast<float>(T) - 0.2f) * 3.f, 0.f, 1.f), t = Relogio; // voa mole, os braços e as pernas batendo com o vento
		P[QuadrilFrente] += FMath::Sin(T * 5.f) * -20.f * K; P[QuadrilTorce] += FMath::Sin(T * 3.3f) * 32.f * K * (L->torce > 0 ? 1.f : -1.f);
		if (const FDKReacao* R = A.Reacao(TEXT("Voa_Mole"))) { P.Soma(R->Em(FMath::Fmod(t * 1.5f + L->lado * 1.3f, 3.f)), K); P.Limita(); } // captado de gente: cada braço e cada perna no seu tempo
		else for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; const float d = l * 2.1f; P[BracoFrente + o] += FMath::Sin(t * 12.f + d) * 20.f * K; P[Cotovelo + o] += FMath::Sin(t * 12.f - 1.f + d) * 16.f * K; P[CoxaFrente + o] += FMath::Sin(t * 10.f + d) * 15.f * K; P[Joelho + o] += FMath::Sin(t * 10.f - 1.2f + d) * 20.f * K; }
		X.Mostra(TEXT("arremessado"), P, 0.014f, bReagiu); break;
	}
	case Est::caido:
	{
		// inteiro ainda, salta de costas para os pés; machucado, levanta pelo joelho; nas últimas, custa mais: senta, apoia a mão e sobe zonzo
		if (TErgue > 8.f) Erguer = L->vida < L->cfg.vida * 0.35 && A.Reacao(TEXT("Levanta_Zonzo")) ? TEXT("Levanta_Zonzo") : TEXT("Levanta");
		const FDKReacao* R = L->derrotado() || L->vida > L->cfg.vida * 0.65 ? nullptr : A.Reacao(Erguer); TErgue = R ? static_cast<float>(T) - 0.3f : 9.f;
		if (R && TErgue >= 0.f) { bNoChao = !bAr; X.Mostra(TEXT("ergue"), Ergue(*R), 0.05f); break; }
		if (L->derrotado()) // o corpo assenta numa das poses sem vida: sentado na pedra em que bateu, como a cena o deixou ou, na queda comum, uma sorteada
		{
			const bool bDaCena = Morte == TEXT("pescoco_morto");
			if (const int32 Deitou = L->naPedra ? 0 : Tombo.Deitou(); Morte.IsEmpty() && (!Deitou || T >= 0.28)) // solto na física, a pose combina com o jeito em que ele caiu
			{
				const float Sorte = Deitou == 1 ? 0.f : Deitou == 2 ? 1.f : Deitou == 3 ? 0.6f : Ale(0.f, 1.f); const TArray<FString>* Quais = A.Dores(L->naPedra ? TEXT("morto_pedra") : Sorte < 0.55f ? TEXT("morto_costas") : Sorte < 0.82f ? TEXT("morto_lado") : TEXT("morto_brucos"));
				if (Quais && Quais->Num()) { Morte = (*Quais)[FMath::Min(Quais->Num() - 1, FMath::FloorToInt32(Ale(0.f, static_cast<float>(Quais->Num()))))]; bMorteE = Ale(0.f, 1.f) < 0.5f; }
			}
			if (!Morte.IsEmpty() && (bDaCena || T >= (L->naPedra ? 0.12 : 0.3))) { bNoChao = false; const FDKPose& M = X.Pose(*Morte); X.Mostra(TEXT("morto"), bMorteE ? M.Espelho() : M, bDaCena ? 0.05f : L->naPedra ? 0.12f : 0.16f); break; }
			if (L->naPedra) { bNoChao = false; X.Mostra(TEXT("cravado"), Seq(TEXT("cravado"), T), 0.014f); break; }
		}
		const bool bFica = L->derrotado() || T < 0.35; FDKPose P = Seq(bFica ? TEXT("caido") : TEXT("levanta"), T); bNoChao = !bAr && !bFica; if (L->derrotado()) P[TroncoFrente] += FMath::Sin(Relogio * 1.6f) * 1.2f; X.Mostra(bFica ? TEXT("caido") : TEXT("levanta"), P, bFica ? 0.03f : 0.04f); break;
	}
	case Est::preso: // pendurado ou esfregado; quem o põe na mão do outro, com peso, é Pegar
	{
		const dk::Lutador& Q = *L->alvo; const float t = Relogio, Ta = static_cast<float>(Q.estadoAntes == Q.estado && Q.tAntes <= Q.t ? Q.tAntes + (Q.t - Q.tAntes) * Entre : Q.t); bNoChao = false;
		if (Q.nBate != SocoVisto) { SocoVisto = Q.nBate; if (SocoVisto) { Tremeu = 1.f; bLevou = true; } }
		if (Q.joga.ativo && Q.estado == Est::agarrando) // pendurado pelo pescoço, esperneando, até ser arremessado
		{
			FDKPose P = Seq(TEXT("preso_jogada"), Ta); const float Luta_ = FMath::SmoothStep(0.15f, 0.35f, Ta);
			for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 10.f + l * 2.6f) * 15.f * Luta_; P[Joelho + o] += FMath::Sin(t * 10.f - 1.f + l * 2.6f) * 18.f * Luta_; }
			X.Mostra(TEXT("preso2"), P, 0.035f); break;
		}
		if (Q.cfg.arrasta && Q.estado == Est::agarrando && Q.arrasto > 0) // de costas no chão, esfregado
		{
			FDKPose P = X.Pose(TEXT("preso_arrastado")); P[QuadrilZ] += FMath::Abs(FMath::Sin(t * 27.f)) * 3.f; P[QuadrilGira] += FMath::Sin(t * 11.f) * 4.f; P[TroncoFrente] += FMath::Sin(t * 31.f) * 3.f + Tremeu * 14.f;
			for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 19.f + l * 2.6f) * 14.f + Tremeu * 22.f; P[Joelho + o] += FMath::Sin(t * 19.f - 1.f + l * 2.6f) * 16.f; }
			X.Mostra(TEXT("arrastado"), P, 0.035f); break;
		}
		if (Q.lendario() && Q.estado == Est::agarrando) // usado de martelo: mole, sem tempo de espernear
		{
			FDKPose P = Seq(TEXT("preso_martelo"), Ta); P[TroncoFrente] += Tremeu * 26.f; P[CabecaFrente] += Tremeu * 20.f; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += Tremeu * 30.f; P[BracoFrente + o] += Tremeu * 26.f; }
			X.Mostra(TEXT("martelado"), P, 0.03f); break;
		}
		const bool bMergulha = Q.cfg.arrasta && Ta > 0.38f && GetActorLocation().Z - L->chao() * 100.0 > 140.0; FDKPose P = bMergulha ? X.Pose(TEXT("preso_mergulha")) : Seq(Q.cfg.arrasta ? TEXT("preso_pegada_rosto") : TEXT("preso_pegada"), Ta);
		P[TroncoFrente] += Tremeu * 22.f; P[TroncoLado] += Tremeu * 10.f; P[CabecaFrente] += Tremeu * 16.f;
		const float Luta_ = FMath::SmoothStep(0.15f, 0.35f, Ta) * (Q.cfg.arrasta ? 1.f : 1.f - FMath::SmoothStep(1.05f, 1.2f, Ta)); // esperneia enquanto está pendurado
		for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 10.f + l * 2.6f) * 15.f * Luta_ + Tremeu * 20.f; P[Joelho + o] += FMath::Sin(t * 10.f - 1.f + l * 2.6f) * 18.f * Luta_; }
		X.Mostra(bMergulha ? TEXT("preso1") : TEXT("preso0"), P, 0.035f); break;
	}
	case Est::vitoria:
		if (bForma) { Altivo += (1.f - Altivo) * DK::Amort(3.f, DtLuta); FDKPose P = X.Pose(TEXT("imponente")); X.Vida(P, 0.7f); P[QuadrilZ] += FMath::Sin(Relogio * 1.15f) * 3.f; bNoChao = false; X.Mostra(TEXT("levita"), P, 0.16f); }
		else if (L->cfg.heroi && (!bAr || T > 1.5)) // olha o rival caído, estufa o peito e, de punhos na cintura, sai do chão devagar (Lutador::atualizar)
		{
			const bool bSobe = !L->semAsas(); const float Ja = bSobe ? FMath::SmoothStep(1.5f, 3.f, static_cast<float>(T)) : 0.f; FDKPose P = Seq(TEXT("vitoria_dedos"), bSobe ? static_cast<float>(T) : 0.f); X.Vida(P, 0.7f); P[QuadrilZ] += FMath::Sin(Relogio * 1.15f) * 2.5f * Ja; if (bSobe && T > 1.5) bNoChao = false; X.Mostra(TEXT("vitoria"), P, 0.14f);
		}
		else if (L->cfg.metal) { FDKPose P = Seq(TEXT("vitoria_roveda"), T); X.Vida(P, 0.6f); if (bAr) X.PernasNoAr(P); X.Mostra(TEXT("vitoria"), P, 0.14f); }
		else if (bAr) X.Mostra(TEXT("voo"), X.Voo(), 0.1f);
		else if (L->cfg.portoes && AnimVitoriaMarcao)
		{
			// Vitoria autoral do novo Marcao (AS_Intro_Confident: polegar apontando para o peito + sorriso + Lip-Sync ARKit!)
			const float TClipe = FMath::Clamp(static_cast<float>(T) * 1.12f, 0.f, FMath::Max(0.1f, AnimVitoriaMarcao->GetPlayLength() - 0.05f));
			Tela->Marcar(AnimVitoriaMarcao, TClipe, 0.16f); X.Esquece(); return;
		}
		else if (bLenda) { FDKPose P = Seq(TEXT("vitoria_lendario"), T); if (T > 0.8 && T < 2.7) Treme(P, 2.f); X.Vida(P, 1.2f); X.Mostra(TEXT("vitoria"), P, 0.12f); }
		else { const bool bRi = L->cfg.explode && T < 3.5; FDKPose P = bRi ? Seq(TEXT("vitoria_raff"), T) : L->cfg.chamas ? Seq(TEXT("vitoria_mario"), TVence) : L->cfg.portoes ? Seq(TEXT("vitoria_marcao"), T) : L->cfg.espada ? Seq(TEXT("vitoria_boris"), TVence) : X.Minha(TEXT("repouso")); if (bRi) Risada(P, T - 0.45f, 2.3f); X.Vida(P, L->cfg.portoes ? 0.5f : 1.f); X.Mostra(TEXT("vitoria"), P, 0.14f); }
		break;
	default: break;
	}

	FDKPose P = X.Fim(DtLuta, bNoChao);
	if (const float K = Inclina * Mira; K != 0.f)
	{
		if (bAr) { P[QuadrilFrente] -= K; }
		else { P[QuadrilFrente] -= K * 0.15f; P[TroncoFrente] -= K * 0.5f; P[CabecaFrente] -= K * 0.3f; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += K * 0.35f; if (P[Planta + l * PorLado] < 0.5f) P[CoxaFrente + l * PorLado] += K * 0.6f; } }
	}
	Sacode(P, DtLuta, bReagiu, bGuardou);
	Maos(DtLuta, &P);
	Tela->Mostrar(P, Piso());
}

/* ---------- agarrão ---------- */
float ADKLutador::SocoPreso() const
{
	if (!L || L->estado != dk::Est::agarrando || L->joga.ativo) return 0.f;
	const bool bArrasta = L->cfg.arrasta; if (bArrasta && L->arrasto <= 0) return 0.f;
	const float t = static_cast<float>(bArrasta ? L->arrasto : T), De = bArrasta ? 0.1f : 0.44f, Cada = bArrasta ? 0.2f : 0.19f; float K = 0.f; // as horas de atualizarAgarrao e atualizarArrasto
	for (int32 i = 0; i < 3; i++) { const float x = t - De - i * Cada; K = FMath::Max(K, FMath::SmoothStep(-0.075f, -0.005f, x) * (1.f - FMath::SmoothStep(0.05f, 0.12f, x))); }
	return K;
}

FString ADKLutador::QualPar() const
{
	const dk::Lutador* O = L->alvo; if (!O || O->estado != dk::Est::ataque || !O->golpe || !O->conectou) return FString();
	const dk::Golpe& G = *O->golpe; const bool bCabeca = G.zona == "cabeca", bPe = G.membro.rfind("foot", 0) == 0, bCostas_ = O->d3.x * L->dir.x + O->d3.z * L->dir.z > 0.3; const TCHAR* Q;
	if (G.altura < 0) Q = TEXT("par_chao"); // martelado para baixo
	else if (bCostas_) Q = TEXT("par_costas");
	else if (G.altura > 0) Q = bCabeca ? TEXT("par_queixo") : TEXT("par_sobe"); // gancho no queixo; joelho na barriga, que o ergue dobrado
	else if (!G.esp && !bPe && (G.efeito == "ki" || G.efeito == "fogo" || G.efeito == "olhos" || G.efeito == "raio" || G.efeito == "palmada" || (G.efeito == "metal" && !G.altura))) Q = TEXT("par_estouro"); // não é o punho que o leva, é o estouro
	else if (G.gira != 0 || (bCabeca && G.varre)) Q = TEXT("par_gira"); // pegou de lado: sai rodando
	else if (G.esp) Q = TEXT("par_talho");
	else if (G.zona == "perna") Q = TEXT("par_perna");
	else Q = bCabeca ? TEXT("par_rosto") : TEXT("par_dobra");
	return FDKAcervo::Pegar().Seq(Q) ? FString(Q) : FString();
}

void ADKLutador::Sacode(FDKPose& P, float DtLuta, bool bReagiu, bool bGuardou)
{
	using dk::Est; using namespace dkp; using Es = FDKEsqueleto; UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance());
	const FVector VelAgora = DK::Dir(L->vel), Muda = VelAgora - VelVista; VelVista = VelAgora; const bool bCasca = L->casca < CascaVista && L->brilhoHit > 0; CascaVista = L->casca; // bCasca: aguentou a pancada sem parar o que fazia
	if (!Tela || !Tela->Esqueleto.Valido() || E(L->estado, { Est::preso, Est::congelado }) || L->noFerro()) { Fisica.Parar(); return; }
	const FTransform MV = Malha->GetComponentTransform();
	if (bReagiu || bGuardou || bCasca)
	{
		const dk::Lutador* O = L->alvo; const dk::Golpe* G = O && O->estado == Est::ataque && O->golpe && !O->golpe->membro.empty() ? O->golpe : nullptr;
		FVector W = O && (G || !bReagiu || L->vel.tam2() < 0.25) ? DK::Dir(O->d3) : VelAgora; W = W.GetSafeNormal(KINDA_SMALL_NUMBER, -GetActorForwardVector());
		const bool bTras = (W | GetActorForwardVector()) > 0.3; const float S = bReagiu ? (L->torce > 0 ? -1.f : 1.f) : G ? static_cast<float>(G->lado) : 0.f; // S: para que lado de quem apanha o golpe empurra; 1, para a direita
		W += GetActorRightVector() * (S * ((bReagiu ? L->varre : G && G->varre) ? 0.85 : 0.3)); if (G && G->altura) W.Z += G->altura > 0 ? 1.0 : -1.1;
		const float F = (bReagiu ? static_cast<float>(L->forcaReacao) : bGuardou ? (G && G->lanca ? 1.2f : 0.75f) : 0.6f) * (L->cfg.pesado ? 0.8f : 1.f);
		const int32 Onde = bGuardou && !bReagiu ? 3 : L->zona == "cabeca" ? 0 : L->zona == "perna" ? 2 : 1; const double Y = bTras ? -1.0 : 1.0;
		Fisica.Bater(Tela->Esqueleto, P, Piso(), [Onde, Y, S](const Es::FCorpo& C) -> FVector // o ponto do corpo em que pegou, do lado de onde o golpe veio (X do modelo é a esquerda)
		{
			if (Onde == 0) return C.L[Es::Cabeca] + C.G[Es::Cabeca].RotateVector(FVector(5.0 * S, 11.0 * Y, 7.0));
			if (Onde == 1) return C.L[Es::Coluna1] + C.G[Es::Coluna1].RotateVector(FVector(6.0 * S, 13.0 * Y, 4.0));
			if (Onde == 2) return C.L[S > 0.f ? Es::PernaE : Es::PernaD];
			return (C.L[Es::AnteD] + C.L[Es::MaoD] + C.L[Es::AnteE] + C.L[Es::MaoE]) * 0.25;
		}, MV.InverseTransformVectorNoScale(W.GetSafeNormal()) * F);
	}
	else if (DtLuta > 0.f && E(L->estado, { Est::arremessado, Est::caido }) && Muda.SizeSquared() > 12.0) Fisica.Tranco(Tela->Esqueleto, P, Piso(), MV.InverseTransformVectorNoScale(Muda)); // quicou no chão ou numa parede: braços, pernas e cabeça continuam indo
	Fisica.Passo(P, DtLuta, E(L->estado, { Est::atingido, Est::arremessado }) ? 1.f : L->estado == Est::caido ? 0.5f : 0.75f);
}

void ADKLutador::Encostar(ADKLutador& V)
{
	using namespace dkp; using Est = dk::Est; if (!L || !V.L || L->estado != Est::ataque || !L->golpe || L->jogo.cena || L->alvo != V.L) return;
	const dk::Golpe& G = *L->golpe; if (G.esp || G.membro.empty() || (L->toque > 0 ? FVector::Dist(Malha->GetComponentLocation(), V.Malha->GetComponentLocation()) > 240.0 * Escala : L->dist > 2.5) || (L->acertou && !L->conectou) || (G.membro == "head" && !G.efeito.empty())) return; // espada, olhar e sopro não encostam o corpo
	if (E(V.L->estado, { Est::cine, Est::preso, Est::caido, Est::vitoria, Est::transformando, Est::percepcao })) return;
	const double t = L->toque > 0 ? FMath::Max(static_cast<double>(T), G.bate) : T; const float Solta = G.lanca ? 0.2f : FMath::Clamp(static_cast<float>(L->cfg.emenda * (G.dur - G.bate)), 0.07f, 0.2f); float K = 0.f; // Solta: larga antes de o próximo golpe do combo poder entrar, senão o corpo pula
	for (int32 i = 0; i < FMath::Max(1, G.vezes); i++) { const bool bUltimo = i + 1 >= G.vezes; const float x = static_cast<float>(t - G.bate - i * G.passo * (G.dur - G.bate)); K = FMath::Max(K, FMath::SmoothStep(-0.075f, -0.012f, x) * (1.f - FMath::SmoothStep(bUltimo ? Solta * 0.25f : 0.03f, bUltimo ? Solta : 0.1f, x))); }
	if (K <= 0.f) return;
	UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); UDKAnim* TV = Cast<UDKAnim>(V.Malha->GetAnimInstance());
	if (!TA || !TV || !TA->bMao || !TV->bMao || !TA->Esqueleto.Valido() || !TV->Esqueleto.Valido()) return;

	using Es = FDKEsqueleto; Es::FCorpo A, B; const FTransform MA = Malha->GetComponentTransform(), MV = V.Malha->GetComponentTransform(); TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); TV->Esqueleto.Resolver(TV->Mao, TV->Piso, B);
	const int32 l = G.membro.back() == 'L' ? 1 : 0; const bool bMao = G.membro.rfind("hand", 0) == 0, bCotovelo = G.membro.rfind("fore", 0) == 0, bPe = G.membro.rfind("foot", 0) == 0, bJoelho = G.membro.rfind("shin", 0) == 0;
	/** o que bate, no espaço do modelo: os nós dos dedos, o cotovelo, a sola, o joelho ou a testa */
	auto Bate = [&](const Es::FCorpo& C, int32 m) -> FVector
	{
		const int32 M = m ? Es::MaoE : Es::MaoD, P = m ? Es::PeE : Es::PeD;
		if (bMao) return C.L[M] + (TA->Dedos.Tem() ? C.G[M].RotateVector(TA->Dedos.Ponta(m) * TA->Dedos.Nos(m)) : (C.L[M] - C.L[M - 1]).GetSafeNormal() * 9.0);
		return bCotovelo ? C.L[M - 1] : bPe ? FMath::Lerp(C.L[P], C.L[P + 1], 0.5) : bJoelho ? C.L[P - 1] : C.L[Es::Cabeca] + C.G[Es::Cabeca].RotateVector(FVector(0, 11, 8));
	};
	// onde pega: na guarda, nos antebraços; senão no rosto, no peito ou na perna que estiver mais perto. Raio: do meio dessa parte até a pele
	FVector Meio; double Raio;
	if (V.L->estado == Est::defesa) { Meio = (B.L[Es::AnteD] + B.L[Es::MaoD] + B.L[Es::AnteE] + B.L[Es::MaoE]) * 0.25; Raio = 7; }
	else if (G.zona == "cabeca") { Meio = B.L[Es::Cabeca] + B.G[Es::Cabeca].RotateVector(FVector(0, 3, 7)); Raio = 11; }
	else if (G.zona == "perna") { const FVector D = FMath::Lerp(B.L[Es::CoxaD], B.L[Es::PernaD], 0.75), Q = FMath::Lerp(B.L[Es::CoxaE], B.L[Es::PernaE], 0.75); const FVector Eu = MV.InverseTransformPosition(GetActorLocation()); Meio = FVector::DistSquared2D(D, Eu) < FVector::DistSquared2D(Q, Eu) ? D : Q; Raio = 8; }
	else { Meio = FMath::Lerp(B.L[Es::Coluna1], B.L[Es::Coluna2], 0.4) + B.G[Es::Coluna1].RotateVector(FVector(0, 3, 0)); Raio = 14; }
	Meio = MV.TransformPosition(Meio); Raio = Raio * V.Escala + (bPe || bCotovelo || bJoelho ? 4.0 * Escala : 0.0);
	const FVector Membro = MA.TransformPosition(Bate(A, l)), Vem = (GetActorLocation() - V.GetActorLocation()).GetSafeNormal(KINDA_SMALL_NUMBER, -GetActorForwardVector());
	const FVector Pele = Meio + ((Membro - Meio).GetSafeNormal() + Vem * 1.3).GetSafeNormal(KINDA_SMALL_NUMBER, Vem) * Raio; // do lado de onde o golpe vem, e nunca por dentro
	K *= 1.f - FMath::SmoothStep(65.f, 110.f, static_cast<float>((Pele - Membro).Size())); if (K <= 0.f) return; // passou muito longe: não vale esticar

	// o corpo entra no golpe: o quadril vai na frente com os pés no lugar, o calcanhar de trás sobe e, para bater baixo, ele se abaixa
	const FVector D = MA.InverseTransformVector(Pele - Membro); const bool bAr = L->noAr(); const float Vai = FMath::Clamp(static_cast<float>(D.Y) * (bMao ? 0.65f : 1.f), -14.f, bAr ? 45.f : 26.f), Desce = bAr ? 0.f : FMath::Clamp(static_cast<float>(-D.Z) - 8.f, 0.f, 30.f);
	FDKPose Q = TA->Mao; Q[QuadrilY] += Vai * K; Q[QuadrilX] -= FMath::Clamp(static_cast<float>(D.X) * 0.45f, -8.f, 8.f) * K; // X do modelo é a esquerda
	if (bAr) Q[QuadrilZ] += FMath::Clamp(static_cast<float>(D.Z) * 0.6f, -20.f, 20.f) * K;
	else
	{
		Q[QuadrilZ] -= (FMath::Max(0.f, Vai) * 0.15f + (bMao ? Desce * 0.35f : 0.f)) * K;
		for (int32 m = 0; m < 2; m++) if (const int32 o = m * PorLado; Q[Planta + o] > 0.5f && Q[PlantaY + o] < Q[QuadrilY] - 8.f) Q[PlantaPonta + o] = FMath::Max(Q[PlantaPonta + o], FMath::Clamp(Vai * 1.5f, 0.f, 38.f) * K);
	}
	if (bMao || G.membro == "head") Q[TroncoFrente] += (FMath::Clamp(Vai * 0.25f, -3.f, 7.f) + Desce * 0.3f) * K;
	if ((bPe || bJoelho) && Q[Planta + l * PorLado] < 0.5f) Q[CoxaFrente + l * PorLado] += FMath::Clamp(Graus(D.Z / (bPe ? 85.0 : 45.0)), -15.f, 15.f) * K; // a perna sobe ou desce até a altura dele
	Q.Limita(); const FDKAlvo Antes[2] = { TA->Alvos[0], TA->Alvos[1] }; TA->Mostrar(Q, TA->Piso); for (int32 m = 0; m < 2; m++) if (Antes[m].Peso > 0.f) TA->Alcancar(m, Antes[m]);
	if (!bMao) return;

	// e o braço fecha a conta. Nos golpes de duas mãos juntas, a outra vai com ela
	TA->Esqueleto.Resolver(Q, TA->Piso, A); const FVector Ponto = MA.InverseTransformPosition(Pele); const int32 M = l ? Es::MaoE : Es::MaoD, N = l ? Es::MaoD : Es::MaoE; const bool bJuntas = FVector::Dist(A.L[M], A.L[N]) < 24.0;
	FDKAlvo Z; Z.Punho = A.L[M] + (Ponto - Bate(A, l)).GetClampedToMaxSize(45.0); Z.Peso = 1.f; const FVector Cheio = Z.Punho; for (int32 i = 0; i < 2; i++) { Es::FCorpo X = A; Es::Braco(X, l, Z); Z.Punho += ((Cheio - A.L[M]).Size() < 44.9 ? (Ponto - Bate(X, l)) * 0.8 : FVector::ZeroVector); }
	Z.Peso = K; TA->Alcancar(l, Z); if (bJuntas) { FDKAlvo W; W.Punho = A.L[N] + (Z.Punho - A.L[M]); W.Peso = K; TA->Alcancar(1 - l, W); }
}

/** no especial do Raff: as duas mãos dele nos pulsos do rival, que fica esticado enquanto os dois giram */
void ADKLutador::Girar(ADKLutador& V, float t)
{
	using E = FDKEsqueleto; UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); UDKAnim* TV = Cast<UDKAnim>(V.Malha->GetAnimInstance());
	if (!TA || !TV || !TA->bMao || !TV->bMao || !TA->Esqueleto.Valido() || !TV->Esqueleto.Valido() || !TA->Dedos.Tem()) return;
	const float K = FMath::SmoothStep(0.03f, 0.2f, t); const FTransform MA = Malha->GetComponentTransform(); FTransform MV = V.Malha->GetComponentTransform(); MV.AddToTranslation(-V.Desvio);
	E::FCorpo A, B; TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); TV->Esqueleto.Resolver(TV->Mao, TV->Piso, B); FVector Palma[2], Pulso[2], D = FVector::ZeroVector;
	for (int32 l = 0; l < 2; l++)
	{
		const int32 M = l ? E::MaoE : E::MaoD, N = l ? E::MaoD : E::MaoE; Palma[l] = A.G[M].RotateVector(TA->Dedos.Ponta(l) * (TA->Dedos.Nos(l) * 0.8f) + TA->Dedos.Palma(l) * 4.f); // de frente um para o outro: a direita dele pega o pulso esquerdo do rival
		Pulso[l] = FMath::Lerp(B.L[N], B.L[N - 1], 0.12); D += (MA.TransformPosition(A.L[M] + Palma[l]) - MV.TransformPosition(Pulso[l])) * 0.5;
	}
	D *= K; double Fundo = 1e9; for (int32 i : { int32(E::Quadril), int32(E::CoxaD) + 1, int32(E::PeD), int32(E::CoxaE) + 1, int32(E::PeE) }) Fundo = FMath::Min(Fundo, MV.TransformPosition(B.L[i]).Z + D.Z - 9.0); D.Z += FMath::Max(0.0, -Fundo); // puxado do chão, o corpo não passa por dentro dele
	V.bPego = true; V.Desvio = D; MV.AddToTranslation(V.Desvio); V.Malha->SetWorldLocation(MV.GetLocation());
	for (int32 l = 0; l < 2; l++) { FDKAlvo X; X.Punho = MA.InverseTransformPosition(MV.TransformPosition(Pulso[l])) - Palma[l]; X.Peso = K; TA->Alcancar(l, X); }
}

/** o volume de cada modelo, medido na malha em cm de um corpo de 1,80 m: da nuca à frente da garganta, da nuca às costas, e do meio da cabeça ao lado dela e ao queixo */
struct FVolume { const TCHAR* Nome; float Garganta, Costas, Lado, Queixo; };
static const FVolume& VolumeDe(const FString& Pasta)
{
	static const FVolume Todos[] = { { TEXT("Marcao_V2"), 9, 16, 13, 11.3f }, { TEXT("Lee"), 9, 16, 13, 11.3f }, { TEXT("Soberano"), 10, 12, 9, 11.3f }, { TEXT("Marcao"), 7, 13, 11, 11 }, { TEXT("Boris"), 6, 11, 9, 9.8f }, { TEXT("Raff"), 8, 13, 10, 10.8f }, { TEXT("Lendario"), 9, 16, 11, 11.6f }, { TEXT("Mario"), 10, 13, 11, 12.4f }, { TEXT("Roveda"), 9, 13, 10, 11.6f }, { TEXT("Dedos"), 8, 13, 9, 11.9f } };
	for (const FVolume& M : Todos) if (Pasta.StartsWith(FString(TEXT("/Game/")) + M.Nome)) return M; // Lee6 e Lee8 têm o corpo do Lee
	return Todos[UE_ARRAY_COUNT(Todos) - 1];
}

/** no Ultimate do Dedos: o antebraço direito dele cruza a garganta do rival, a mão esquerda pega o queixo e torce a cabeça para a esquerda do rival, com os dois braços indo junto; ele se agarra ao braço que o sufoca */
void ADKLutador::MataLeao(ADKLutador& V, const dk::Cena& C)
{
	using namespace dkp; using E = FDKEsqueleto; const float t = static_cast<float>(C.t), Quebrou = static_cast<float>(dk::Cena::ESTALA);
	const float Pega = C.i == dk::Cena::pQuebra ? FMath::SmoothStep(0.02f, 0.28f, t) : C.i > dk::Cena::pQuebra ? 1.f : 0.f, Torce = C.i == dk::Cena::pQuebra ? FMath::SmoothStep(Quebrou - 0.05f, Quebrou - 0.01f, t) : C.i > dk::Cena::pQuebra ? 1.f : 0.f; // Pega: a mão sai da nuca e passa pela frente até o queixo
	const float K = C.i == dk::Cena::pAvanca ? FMath::SmoothStep(0.45f, 0.72f, t) : C.i == dk::Cena::pPrende || C.i == dk::Cena::pQuebra ? 1.f : C.i == dk::Cena::pEstrondo ? 1.f - FMath::SmoothStep(0.08f, 0.35f, t) : 0.f; if (K <= 0.f) return;
	UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); UDKAnim* TV = Cast<UDKAnim>(V.Malha->GetAnimInstance());
	if (!TA || !TV || !TA->bMao || !TV->bMao || !TA->Esqueleto.Valido() || !TV->Esqueleto.Valido()) return;
	E::FCorpo A, B; const FTransform MA = Malha->GetComponentTransform(); FTransform MV = V.Malha->GetComponentTransform(); MV.AddToTranslation(-V.Desvio);
	TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); TV->Esqueleto.Resolver(TV->Mao, TV->Piso, B);

	// cada corpo no seu tamanho: a garganta do rival tem de ficar logo acima dos ombros dele. Ele se estica ou se abaixa um pouco, e o rival mais alto é puxado para trás e para baixo, com os joelhos dobrados
	const FVolume& Vol = VolumeDe(V.Pasta); const double EA = Escala, EV = V.Escala; auto EmA = [&](const FVector& P) { return MA.InverseTransformPosition(MV.TransformPosition(P)); };
	auto Falta = [&]() { return (EmA(FMath::Lerp(B.L[E::Pescoco], B.L[E::Cabeca], 0.4)).Z - (A.L[E::BracoD].Z + A.L[E::BracoE].Z) * 0.5) * EA - 2.0; };
	FDKPose PA = TA->Mao, PV = TV->Mao; PA[QuadrilZ] += FMath::Clamp(Falta() * 0.35, -6.0, 6.0) / EA * K; TA->Mostrar(PA, TA->Piso); TA->Esqueleto.Resolver(PA, TA->Piso, A);
	const float Desce = static_cast<float>(FMath::Clamp(Falta(), -3.0, 30.0)) * K; PV[QuadrilZ] -= Desce / V.Escala; PV[QuadrilY] += Desce * 0.25f / V.Escala; PV[QuadrilFrente] -= Desce * 0.35f; PV[CabecaFrente] += Desce * 0.21f;
	TV->Mostrar(PV, TV->Piso); TV->Esqueleto.Resolver(PV, TV->Piso, B);

	// o rival encosta as costas no peito dele: aqui o corpo só anda no chão
	FVector D = MA.TransformPosition(A.L[E::Pescoco] + FVector(4, 14 + Vol.Costas * EV, 0) / EA) - MV.TransformPosition(B.L[E::Pescoco]); D.Z = 0.0; D = D.GetClampedToMaxSize(45.0) * K;
	V.bPego = true; V.Desvio = D; MV.AddToTranslation(D); V.Malha->SetWorldLocation(MV.GetLocation());

	// o antebraço direito passa rente à garganta
	const double Rente = Vol.Garganta * EV + 5.0; FDKAlvo X; X.Peso = K; X.Polo = FVector(-0.7, 0.6, -0.1);
	X.Punho = EmA(FMath::Lerp(B.L[E::Pescoco], B.L[E::Cabeca], 0.4)) + FMath::Lerp(FVector(8, Rente + 1, 0), FVector(13, Rente - 1, 0), Torce) / EA; TA->Alcancar(0, X); E::Braco(A, 0, X);

	// a mão esquerda sai da nuca, dá a volta no rosto e fecha no queixo, com a palma sempre encostada nele. Tudo é medido na cabeça do rival: quando ela gira, a mão vai junto
	auto NaCabeca = [&](const FVector& Q) { return MA.InverseTransformVectorNoScale(MV.TransformVectorNoScale(B.G[E::Cabeca].RotateVector(Q))); };
	const double Onde = FMath::DegreesToRadians(FMath::Lerp(-60.0, 98.0, static_cast<double>(Pega))), Sobe = FMath::DegreesToRadians(FMath::Lerp(165.0, 45.0, static_cast<double>(Pega))), Raio = FMath::Lerp(FMath::Lerp(Vol.Lado, Vol.Lado + 3.f, Pega), FMath::Lerp(Vol.Lado + 3.f, Vol.Queixo, Pega), Pega); // Onde: 0 é o lado esquerdo do rosto e 90 a frente; Sobe: 0 com os dedos na volta do rosto e 90 com eles para cima
	const FVector Fora(FMath::Cos(Onde), FMath::Sin(Onde), 0), Dentro = NaCabeca(-Fora), Rumo = NaCabeca(FVector(-Fora.Y, Fora.X, 0) * FMath::Cos(Sobe) + FVector(0, 0, FMath::Sin(Sobe)));
	FDKAlvo Y; Y.Peso = K; Y.Polo = FMath::Lerp(FVector(1, 0.3, -0.45), FVector(1, -0.2, -0.3), Torce); Y.Punho = EmA(B.L[E::Cabeca] + B.G[E::Cabeca].RotateVector(Fora * Raio + FVector(0, 0, 7.f * (1.f - Pega)))) - Rumo * (TA->Dedos.Nos(1) * 0.85) - Dentro * 2.5;
	Y.bMao = TA->Dedos.Tem(); if (Y.bMao) Y.Mao = FRotationMatrix::MakeFromXZ(Rumo, Dentro).ToQuat() * FRotationMatrix::MakeFromXZ(TA->Dedos.Ponta(1), TA->Dedos.Palma(1)).ToQuat().Inverse();
	TA->Alcancar(1, Y); E::Braco(A, 1, Y);

	const float Segura = K * (C.i == dk::Cena::pEstrondo ? 0.f : C.i == dk::Cena::pQuebra ? 1.f - FMath::SmoothStep(Quebrou, Quebrou + 0.09f, t) : 1.f); // as mãos dele caem com o estalo
	if (Segura > 0.01f) for (int32 l = 0; l < 2; l++) // a direita puxa perto do cotovelo e a esquerda perto do punho, com os cotovelos dele para baixo e para fora do peito; quando a mão chega ao rosto, a esquerda larga o antebraço e tenta arrancar a mão
	{
		const double S = l ? 1.0 : -1.0; FDKAlvo Z; Z.Peso = Segura; Z.Polo = FVector(S * 0.6, 0.3, -1);
		FVector Q = FMath::Lerp(A.L[E::MaoD], A.L[E::AnteD], l ? 0.05 : 0.85) + FVector(S * 3, 7, -8) / EA; if (l) Q = FMath::Lerp(Q, FMath::Lerp(A.L[E::MaoE], A.L[E::AnteE], 0.4) + FVector(2, 8, -9) / EA, static_cast<double>(Pega));
		Z.Punho = MV.InverseTransformPosition(MA.TransformPosition(Q)); TV->Alcancar(l, Z);
	}
}

void ADKLutador::Pegar(ADKLutador& V, float Dt, float DtLuta)
{
	using dk::Est; using namespace dkp; using E = FDKEsqueleto; if (!L || !V.L) return;
	const dk::Cena* C = L->jogo.cena.get(); const bool bCine = C && &C->a == L && !C->final && L->estado == Est::cine; if (bCine && C->qual == dk::Cena::meteoro && C->i == 2) { if (C->t < dk::Cena::SOLTA_GIRO) Girar(V, static_cast<float>(C->t)); return; }
	if (bCine && C->qual == dk::Cena::pescoco) { MataLeao(V, *C); return; }
	const bool bCena = bCine && C->qual == dk::Cena::meteoro && C->i == 1, bAlto = bCine && C->qual == dk::Cena::aviso && (C->i == dk::Cena::aFura || C->i == dk::Cena::aBorda), bAco = bAlto || (bCine && C->qual == dk::Cena::aco && (C->i == 1 || C->i == 2)); // bAlto: pendurado na mão dele na beira do espaço
	if (!bCena && !bAco && !(L->estado == Est::agarrando && V.L->estado == Est::preso && L->alvo == V.L)) return;
	UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); UDKAnim* TV = Cast<UDKAnim>(V.Malha->GetAnimInstance());
	if (!TA || !TV || !TA->bMao || !TV->bMao || !TA->Esqueleto.Valido() || !TV->Esqueleto.Valido() || !TA->Dedos.Tem()) return;

	const bool bJoga = !bCine && L->joga.ativo, bRosto = L->cfg.arrasta && !bJoga, bArrasta = !bCine && bRosto && L->arrasto > 0; const float t = bCena ? static_cast<float>(C->mostrador(Entre)) - 0.75f : static_cast<float>(T); // a cena começa por outro trecho, de 0,75 s
	if (bCena && t < 0.16f) return;
	// a hora em que o corpo chega ao chão e a em que as mãos do rival seguram e largam o braço
	const float Bate = bJoga ? 99.f : bCena ? 0.86f : bRosto ? static_cast<float>(L->jogo.R.arrastaErgue) : 1.29f, Segura = bCena ? 0.26f : bRosto ? 0.1f : 0.14f, Perto = 1.f - FMath::Clamp(static_cast<float>(GetActorLocation().Z / 100.0 - L->chao()), 0.f, 1.f), Soco = SocoPreso();
	const bool bMart = bLenda && !bCine && !bJoga; float Crava = 0.f; if (bMart) for (int32 i = 0; i < 3; i++) { const float x = t - static_cast<float>(dk::Lutador::MART_BATE + i * dk::Lutador::MART_CADA); Crava = FMath::Max(Crava, FMath::SmoothStep(-0.07f, -0.01f, x) * (1.f - FMath::SmoothStep(0.09f, 0.17f, x))); } // o Martelo: no chão só nas três pancadas
	const float QuerPiso = bMart ? Crava * Perto : bArrasta ? 1.f : bAlto ? 0.f : bAco ? (C->i == 2 ? FMath::SmoothStep(0.12f, 0.3f, static_cast<float>(C->t)) : 0.f) : FMath::SmoothStep(Bate - 0.09f, Bate - 0.01f, t) * Perto; V.NoPiso += (QuerPiso - V.NoPiso) * DK::Amort(45.f, DtLuta); const float Chao = V.NoPiso, Solto_ = 1.f - Chao;
	const float Agarra = bMart ? 0.85f * FMath::SmoothStep(Segura, Segura + 0.15f, t) * (1.f - Crava) : bArrasta || bAco ? 0.85f : FMath::SmoothStep(Segura, Segura + 0.15f, t) * (1.f - FMath::SmoothStep(Bate - 0.2f, Bate - 0.09f, t) * Perto) * (1.f - 0.5f * Soco);
	const bool bPrimeiro = V.Prende <= 0.f && V.PrendeMao <= 0.f; V.bPego = true; if (bAco && bPrimeiro) V.Prende = V.PrendeMao = 1.f; // a cena já abre com ele na mão
	V.Prende = FMath::Min(1.f, V.Prende + DtLuta / 0.1f); V.PrendeMao = FMath::Min(1.f, V.PrendeMao + Dt / 0.05f); const float K = FMath::SmoothStep(0.f, 1.f, V.Prende);

	E::FCorpo A, B; const FTransform MA = Malha->GetComponentTransform(); FTransform MV = V.Malha->GetComponentTransform(); MV.AddToTranslation(-V.Desvio);
	const float Nos = TA->Dedos.Nos(1); const FVector NaPalma = TA->Dedos.Ponta(1) * (Nos * 0.85f) + TA->Dedos.Palma(1) * (bRosto ? 3.f : 8.5f); // o meio da mão fechada
	auto Palma = [&NaPalma](const E::FCorpo& X) { return X.L[E::MaoE] + X.G[E::MaoE].RotateVector(NaPalma); };
	auto Onde = [bRosto](const E::FCorpo& X) { return bRosto ? X.L[E::Cabeca] + X.G[E::Cabeca].RotateVector(FVector(0, 10.5, 6.5)) : FMath::Lerp(X.L[E::Pescoco], X.L[E::Cabeca], 0.45); };
	TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); const FVector Mao = MA.TransformPosition(Palma(A));

	// o corpo pende da mão: um peso na ponta de uma haste, que atrasa quando a mão arranca, passa do ponto quando ela para e balança com os socos
	const FVector Rel = Mao - GetActorLocation(); const double Haste = 95.0 * V.Escala;
	if (bPrimeiro) { V.Massa = Rel - FVector(0, 0, Haste); V.MassaVel = FVector::ZeroVector; V.MaoAntes = Rel; }
	if (V.bLevou) { V.bLevou = false; V.MassaVel += GetActorForwardVector() * 330.0; }
	if (DtLuta > 0.f)
	{
		const int32 N = FMath::Clamp(FMath::CeilToInt32(DtLuta / 0.008f), 1, 12); const double H = DtLuta / N;
		for (int32 i = 1; i <= N; i++)
		{
			const FVector R = FMath::Lerp(V.MaoAntes, Rel, static_cast<double>(i) / N); V.MassaVel.Z -= 980.0 * H; V.MassaVel *= FMath::Exp(-3.0 * H);
			const FVector Novo = R + (V.Massa + V.MassaVel * H - R).GetSafeNormal(KINDA_SMALL_NUMBER, FVector(0, 0, -1)) * Haste; V.MassaVel = ((Novo - V.Massa) / H).GetClampedToMaxSize(900.0); V.Massa = Novo;
		}
		V.MaoAntes = Rel;
	}
	const FVector Pende = V.Massa - Rel; const double Baixo = FMath::Max(-Pende.Z, 20.0);
	const float Vai = FMath::Clamp(Graus(-FVector::DotProduct(Pende, V.GetActorForwardVector()) / FMath::Sqrt(Baixo * Baixo + Pende.SizeSquared2D())), -34.f, 34.f) * Solto_, Lado = FMath::Clamp(Graus(-FVector::DotProduct(Pende, V.GetActorRightVector()) / FMath::Sqrt(Baixo * Baixo + Pende.SizeSquared2D())), -26.f, 26.f) * Solto_;
	FDKPose Q = TV->Mao; Q[QuadrilFrente] += Vai; Q[TroncoFrente] -= Vai * 0.3f; Q[CabecaFrente] -= Vai * 0.35f; Q[QuadrilLado] += Lado; Q[TroncoLado] -= Lado * 0.4f; for (int32 l = 0; l < 2; l++) { Q[CoxaFrente + l * PorLado] -= Vai * 0.25f; Q[Joelho + l * PorLado] += FMath::Abs(Vai) * 0.4f; }

	// o lugar do corpo é aquele em que o pescoço, ou o rosto, cai na palma. Se sobra perna, ela dobra
	auto Falta = [&](const FDKPose& X) { TV->Esqueleto.Resolver(X, 0.f, B, true); return Mao - MV.TransformPosition(Onde(B)); };
	auto Dobrada = [&Q](float F) { FDKPose X = Q; for (int32 l = 0; l < 2; l++) { X[Joelho + l * PorLado] += 92.f * F; X[CoxaFrente + l * PorLado] += 30.f * F; } X.Limita(); return X; };
	auto Folga = [&](const FDKPose& X) { const FVector D = Falta(X); double Z = 1e9; for (int32 i : { int32(E::PeD), int32(E::PeE) }) Z = FMath::Min3(Z, MV.TransformPosition(B.L[i]).Z + D.Z - 8.0 * V.Escala, MV.TransformPosition(B.L[i + 1]).Z + D.Z - 3.0 * V.Escala); return Z; };
	if (Chao < 0.98f && Folga(Q) < 0.0) { float De = 0.f, Ate = 1.f; for (int32 i = 0; i < 6; i++) { const float M = (De + Ate) * 0.5f; if (Folga(Dobrada(M)) < 0.0) De = M; else Ate = M; } Q = Dobrada(Ate * Solto_); }
	FVector D = Falta(Q); D.Z = FMath::Lerp(D.Z, L->chao() * 100.0 - V.GetActorLocation().Z, static_cast<double>(Chao)); // no chão quem manda na altura é o chão, e a mão vai até ele
	V.Desvio = D * K; MV.AddToTranslation(V.Desvio); V.Malha->SetWorldLocation(MV.GetLocation()); TV->Mostrar(Q, V.Piso()); TV->Esqueleto.Resolver(Q, V.Piso(), B);

	// os braços fecham a conta: a mão não solta o corpo, o punho livre entra na barriga e o rival segura o braço que o prende
	const FVector Contato = MA.InverseTransformPosition(MV.TransformPosition(Onde(B))); FDKAlvo Prega; Prega.Punho = Contato - (Palma(A) - A.L[E::MaoE]); Prega.Peso = 1.f;
	for (int32 i = 0; i < 3; i++) { E::FCorpo X = A; E::Braco(X, 1, Prega); Prega.Punho += (Contato - Palma(X)) * 0.9; }
	Prega.Peso = FMath::SmoothStep(0.f, 1.f, V.PrendeMao); E::Braco(A, 1, Prega); TA->Alcancar(1, Prega);
	if (Soco > 0.f)
	{
		const FVector Barriga = MA.InverseTransformPosition(MV.TransformPosition(FMath::Lerp(B.L[E::Coluna], B.L[E::Coluna1], 0.6) + B.G[E::Coluna].RotateVector(FVector(0, 9, 0)))); FDKAlvo Bate_; Bate_.Punho = Barriga - (Barriga - A.L[E::BracoD]).GetSafeNormal() * (Nos * 1.1f); Bate_.Peso = Soco; TA->Alcancar(0, Bate_);
	}
	if (bJoga) // a outra mão pega pela cintura e empurra junto: são os dois braços que jogam. Onde o braço não alcança, vale a pose
	{
		const FVector Cintura = MA.InverseTransformPosition(MV.TransformPosition(FMath::Lerp(B.L[E::Quadril], B.L[E::Coluna1], 0.5) + B.G[E::Quadril].RotateVector(FVector(0, 11, 0)))), Ombro = A.L[E::BracoD];
		FDKAlvo Leva; Leva.Punho = Cintura - (Cintura - Ombro).GetSafeNormal() * (Nos * 0.8f); const double Sobra = (Leva.Punho - Ombro).Size() - (A.L[E::AnteD] - Ombro).Size() - (A.L[E::MaoD] - A.L[E::AnteD]).Size();
		Leva.Peso = FMath::SmoothStep(0.28f, 0.44f, t) * (1.f - FMath::SmoothStep(0.f, 12.f, static_cast<float>(Sobra))); if (Leva.Peso > 0.01f) TA->Alcancar(0, Leva);
	}
	if (Agarra * K > 0.01f) for (int32 l = 0; l < 2; l++)
	{
		const FVector Ponto = FMath::Lerp(A.L[E::MaoE], A.L[E::AnteE], l ? 0.42 : 0.2) + FVector(l ? -5 : 5, 2, -5); FDKAlvo X; X.Punho = MV.InverseTransformPosition(MA.TransformPosition(Ponto)); X.Peso = Agarra * K; TV->Alcancar(l, X);
	}
}

bool ADKLutador::Impoe() const { return L && !bForma && (L->cfg.heroi || L->cfg.lendario || L->cfg.metal); }

/** a mão conta a mesma história do corpo: solta quando ele descansa, fechada com força quando bate ou junta energia, viva no vento quando voa */
void ADKLutador::Maos(float DtLuta, FDKPose* P)
{
	using dk::Est; using namespace dkp;
	UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!Tela || !Tela->Dedos.Tem()) return;
	auto M = [](const TCHAR* N) -> const FDKMao& { return FDKMao::Pegar(N); };
	auto Mistura = [&M](const TCHAR* De, const TCHAR* Para, float K) { FDKMao R = M(De); R.Rumo(M(Para), FMath::Clamp(K, 0.f, 1.f)); return R; };
	const float t = Relogio, tE = static_cast<float>(T);
	struct { FDKMao Forma; float Pressa, Forca, Dobra, Torce; } Q[2] = { { M(TEXT("punho")), 34.f, 0.f, 0.f, 0.f }, { M(TEXT("punho")), 34.f, 0.f, 0.f, 0.f } }; // Forca: aperta e treme
	auto Duas = [&Q](const FDKMao& F, float Pressa, float Forca = 0.f) { for (auto& X : Q) { X.Forma = F; X.Pressa = Pressa; X.Forca = Forca; } };
	auto Uma = [&Q](int32 l, const FDKMao& F, float Pressa, float Forca = 0.f) { Q[l].Forma = F; Q[l].Pressa = Pressa; Q[l].Forca = Forca; };
	/** respira: os dedos abrem e fecham devagar, um depois do outro */
	auto Respira = [&](float K, float Ritmo) { for (int32 l = 0; l < 2; l++) for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * Ritmo - k * 0.55f + l * 1.9f) + 0.4f * FMath::Sin(t * Ritmo * 0.43f + k * 1.3f + l); Q[l].Forma.Dobra(k, S * 3.f * K, S * 4.5f * K, S * 3.f * K); if (!k) Q[l].Forma.DobraPolegar((FMath::Sin(t * Ritmo + 0.5f + l * 1.9f) + 0.4f * FMath::Sin(t * Ritmo * 0.37f + l)) * 5.f * K); } };
	auto Voando = [&]()
	{
		const FVector V = Mov.VelDoVoo(), A = Mov.Acel; const float R = V.Size(), C = Mov.Rapido(), Tb = Mov.NoTurbo(), U = FMath::SmoothStep(1.f, 12.f, R);
		const FVector D = R > 1.f ? V / R : FVector(0, 1, 0), Dir = FVector(D.Y, -D.X, 0).GetSafeNormal();
		const float Vai = FVector::DotProduct(A, D), Curva = FMath::Clamp(static_cast<float>(FVector::DotProduct(A, Dir)) / 90.f, -1.f, 1.f), Arranca = FMath::SmoothStep(35.f, 130.f, Vai), Freia = FMath::Clamp(-Vai / 80.f, 0.f, 1.f);
		for (int32 l = 0; l < 2; l++)
		{
			const float Dentro = FMath::Clamp(Curva * (l ? -1.f : 1.f), -1.f, 1.f); // 1: a mão do lado de dentro da curva
			FDKMao F = M(TEXT("relaxa")); F.Rumo(M(TEXT("palma")), U * 0.4f * (1.f - C)); // devagar, a mão solta sente o ar
			const float Calmo = Impoe() ? (1.f - U) * (1.f - C) : 0.f, Fecha = L->cfg.heroi ? Calmo : 0.f; if (Calmo > 0.f) F.Rumo(M(L->cfg.heroi ? TEXT("punho") : TEXT("aberta")), Calmo * (L->cfg.heroi ? 1.f : 0.8f)); // parado no ar: o Dedos de punhos fechados, o Raff de mãos abertas
			F.Rumo(Mistura(TEXT("faca"), TEXT("punho"), L->cfg.pesado ? 1.f : FMath::SmoothStep(0.3f, 0.9f, Tb)), C * 0.92f); F.Rumo(M(TEXT("punho")), Arranca * 0.9f); // depressa ela afina; na arrancada e no turbo fecha
			F.Rumo(M(TEXT("aberta")), FMath::Max(Freia, FMath::Max(0.f, Dentro) * 0.9f)); // freio e leme: abre contra o vento
			F.Rumo(M(TEXT("pronta")), FMath::Max(0.f, -Dentro) * 0.6f);
			if (L->cfg.metal) F = Mistura(TEXT("relaxa"), TEXT("aberta"), 0.35f + 0.4f * U); // o Roveda voa sempre de mãos abertas: é com elas que ele se segura no campo
			for (int32 k = 0; k < 4; k++)
			{
				const float Onda = FMath::Sin(t * 1.5f - k * 0.6f + l * 2.1f) * (1.f - C) * (1.f - 0.9f * Fecha), Vento = (FMath::Sin(t * 27.f - k * 1.7f + l) + 0.6f * FMath::Sin(t * 43.f + k * 2.3f)) * U * (1.f - 0.75f * Tb), Sobe = FMath::Clamp(static_cast<float>(A.Z) * 0.12f, -9.f, 12.f);
				F.Dobra(k, Onda * 6.f + Vento * 1.3f + Sobe, Onda * 8.f + Vento * 2.4f + Sobe, Onda * 5.f + Vento * 3.f);
				if (!k) F.DobraPolegar((FMath::Sin(t * 1.5f + 0.5f + l * 2.1f) * 7.f * (1.f - C)) * (1.f - 0.9f * Fecha) + Vento * 1.8f + Sobe * 0.6f);
			}
			Q[l].Forma = F; Q[l].Pressa = FMath::Lerp(9.f, 17.f, C); Q[l].Forca = Tb * C * 0.5f;
			Q[l].Dobra = FMath::Clamp(Vai * 0.16f, -22.f, 16.f) - FMath::Max(0.f, Dentro) * 20.f + FMath::Sin(t * 1.5f + l * 2.1f - 0.7f) * 6.f * (1.f - C); Q[l].Torce = Curva * (l ? -1.f : 1.f) * 16.f;
		}
	};
	const bool bBainha = L->cfg.espada && (!bFora || (ModoGuarda != FDKGuarda::Nada && ModoGuarda != FDKGuarda::Curta)); const float Larga = L->cfg.chamas ? 1.f - FMath::SmoothStep(2.3f, 2.75f, HoraDaGuarda()) : 1.f; // Larga: depois de guardar, a esquerda do Mario sai da bainha para ele cruzar os braços

	/** a esquerda descansa na boca da bainha: segura firme, solta um pouco quando ele relaxa */
	auto NaBainha = [&](float K) { if (!bBainha || K <= 0.f) return; FDKMao F = M(TEXT("bainha")); for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * 1.3f - k * 0.7f) * (0.5f + Descansa); F.Dobra(k, S * 1.5f - Descansa * 3.f, S * 3.f - Descansa * 4.f, S * 3.f); } Q[1].Forma.Rumo(F, K); Q[1].Dobra *= 1.f - K; Q[1].Torce *= 1.f - K; };

	switch (L->estado)
	{
	case Est::livre: case Est::espera:
	{
		if (const float Te = Entrada(); Te >= 0.f) // a entrada na luta
		{
			if (L->cfg.heroi) { Duas(M(TEXT("punho")), 12.f, 0.3f); break; }
			if (L->cfg.metal) { const float Solta_ = FMath::SmoothStep(2.3f, 2.5f, Te); Duas(Mistura(TEXT("relaxa"), TEXT("aberta"), 0.55f * (1.f - Solta_)), 12.f, 0.25f); Respira(0.8f, 1.5f); break; }
			if (L->cfg.explode) { Duas(M(TEXT("punho")), 26.f, Te < 1.5f ? 1.2f : 0.5f); break; }
			if (L->cfg.portoes) { Uma(1, M(TEXT("punho")), 20.f, 0.3f); if (Te < 1.3f) Uma(0, M(Te < 0.95f ? TEXT("punho") : TEXT("aberta")), 22.f); else Uma(0, Mistura(TEXT("palma"), TEXT("punho"), 0.75f * Chamando(Te)), 30.f); break; } // os quatro dedos dobram duas vezes: vem
			if (L->cfg.chamas && Te < 1.7f) { if (Te < 1.15f) { Duas(M(TEXT("relaxa")), 12.f); Uma(1, M(TEXT("punho")), 12.f); } else Duas(M(TEXT("pega")), 26.f, 0.4f); break; }
			if (!L->cfg.chamas && L->cfg.espada && Te > 2.9f) { Duas(M(TEXT("relaxa")), 9.f); Uma(0, M(TEXT("pega")), 14.f, 0.3f); NaBainha(1.f); break; }
		}
		const bool bVoa = L->noAr() || Mov.Rapido() > 0.15f || (L->passo > 0 && L->estado == Est::livre); if (Altivo > 0.6f || L->jogo.troca.ativo) { Duas(M(TEXT("punho")), 10.f, 0.35f); break; }
		if (bVoa) { Voando(); NaBainha((1.f - FMath::SmoothStep(3.f, 14.f, static_cast<float>(Mov.VelDoVoo().Size()))) * (1.f - Mov.Rapido())); }
		else
		{
			const float Corre = Mov.Andando(); const bool bCintura = !L->cfg.metal && (L->cfg.heroi || Impoe()); // o herói descansa de punhos na cintura, e o Raff de punhos cerrados
			Duas(L->cfg.metal ? Mistura(TEXT("aberta"), TEXT("relaxa"), 0.4f + 0.6f * Descansa) : Mistura(TEXT("pronta"), bCintura ? TEXT("punho") : TEXT("relaxa"), Descansa), 9.f, bCintura ? 0.3f * Descansa : 0.f); Respira((1.f - 0.5f * Corre) * (bCintura ? 1.f - 0.8f * Descansa : 1.f), 1.7f);
			if (Mov.CruzaBracos()) Q[1].Forma.Rumo(M(TEXT("punho")), Descansa); // de braços cruzados, a esquerda se fecha embaixo do braço
			if (const float Ninja = Mov.CorridaNinja(); Ninja > 0.02f)
			{
				const FDKMao MaoNinja = Mistura(TEXT("pronta"), TEXT("punho"), 0.58f); // mão firme e natural (sem dedos abertos/borrados ou pulso torto!)
				for (int32 l = 0; l < 2; l++)
				{
					Q[l].Forma.Rumo(MaoNinja, Ninja);
					Q[l].Pressa = FMath::Lerp(Q[l].Pressa, 24.f, Ninja);
					Q[l].Dobra = 0.f;
					Q[l].Torce = 0.f;
				}
			}
			else if (Corre > 0.02f) for (auto& X : Q) X.Forma.Rumo(M(TEXT("punho")), Corre * 0.45f);
			NaBainha(1.f - Corre);
			if (TPouso < 0.35f) Uma(0, Mistura(TEXT("punho"), TEXT("aberta"), bPousoForte ? 0.f : 0.7f), 24.f);
		}
		if (L->tRajada < 0.4 && !L->cfg.olhos)
		{
			if (L->cfg.chamas) {} // as duas ficam no cabo
			else if (L->cfg.fogo) { Uma(0, M(TEXT("faca")), 42.f, 0.6f); Uma(1, M(TEXT("pronta")), 28.f); } // mão direita em concha/selo na boca cuspindo fogo
			else { const int32 l = L->maoAlt || (L->cfg.esfera && L->grande) ? 0 : 1; const float K = static_cast<float>(L->tRajada); Uma(l, Mistura(TEXT("aberta"), TEXT("palma"), K * 5.f), 45.f, 0.6f * (1.f - K * 2.5f)); Uma(1 - l, M(L->cfg.metal ? TEXT("relaxa") : TEXT("punho")), 26.f); if (L->cfg.metal) Q[l].Forma = M(TEXT("aberta")); }
		}
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (L->aprox > 0.05 && T < 0.05) { Voando(); break; }
		const dk::Golpe& G = *L->golpe; const float Bate = G.bate, Pico = FMath::Exp(-FMath::Square((tE - Bate) / 0.09f)); // a força toda na hora do impacto
		Duas(M(TEXT("punho")), 46.f, 0.35f + Pico);
		if (G.id.rfind("mag_", 0) == 0) // a mão é que segura o rival: aberta quando chama o ferro, em garra enquanto o leva, fechada quando aperta
		{
			const float K = FMath::SmoothStep(0.45f, 1.f, tE / FMath::Max(0.02f, Bate)); const bool bSolta = G.id == "mag_repele" || G.id == "mag_martela"; FDKMao F = G.id == "mag_prende" ? Mistura(TEXT("aberta"), TEXT("garra"), K) : G.id == "mag_aperta" ? Mistura(TEXT("garra"), TEXT("punho"), K) : bSolta ? Mistura(TEXT("garra"), TEXT("aberta"), K) : M(TEXT("garra"));
			const int32 l = G.membro == "handL" ? 1 : 0; if (bSolta || G.id == "mag_prensa") Duas(F, 34.f, 0.5f + 0.7f * Pico); else { Uma(l, F, 34.f, 0.6f + 0.7f * Pico); Uma(1 - l, M(TEXT("relaxa")), 18.f, 0.3f); } break;
		}
		const int32 l = G.membro == "handL" ? 1 : 0; const bool bMao = G.membro == "handL" || G.membro == "handR";
		if (bMao && !G.esp && (G.efeito == "fogo" || G.efeito == "metal" || (G.efeito == "ki" && L->cfg.duasMaos))) { const FDKMao F = Mistura(TEXT("garra"), TEXT("aberta"), (tE - Bate * 0.6f) / FMath::Max(0.02f, Bate * 0.4f)); Duas(F, 42.f, 0.4f + Pico); if (G.efeito == "metal" && G.id != "repulsa" && G.id != "estacas") Uma(1 - l, M(TEXT("relaxa")), 20.f, 0.2f); }
		else if (bMao && (G.id == "naCara" || G.id == "mundo")) { const FDKMao F = Mistura(TEXT("garra"), TEXT("aberta"), (tE - Bate * 0.6f) / FMath::Max(0.02f, Bate * 0.4f)); if (G.id == "mundo") Duas(F, 44.f, 0.5f + Pico); else Uma(l, F, 44.f, 0.5f + Pico); } // a bola estoura na palma
		else if (bMao && G.id.rfind("palma", 0) == 0) Uma(l, Mistura(TEXT("pronta"), TEXT("palma"), tE / FMath::Max(0.02f, Bate * 0.7f)), 50.f, 0.2f + Pico);
		if (G.agarra) Uma(l, Mistura(TEXT("aberta"), TEXT("pega"), (tE - Bate * 0.7f) / FMath::Max(0.02f, Bate * 0.3f)), 40.f, 0.5f + 0.5f * Pico); // chega aberta e fecha no pescoço
		if (G.id == "saque" && tE < Bate * 0.55f) Uma(1, M(TEXT("bainha")), 40.f, 0.5f); // segura a bainha para a lâmina sair
		const float Volta = FMath::SmoothStep(Bate + 0.12f, FMath::Max(Bate + 0.2f, static_cast<float>(G.dur)), tE); for (auto& X : Q) { X.Forma.Rumo(M(TEXT("pronta")), Volta * 0.6f); X.Forca *= 1.f - Volta; }
		break;
	}
	case Est::segurando: Duas(M(TEXT("punho")), 30.f, FMath::Min(1.6f, 0.5f + tE * 1.3f)); break;
	case Est::defesa: Duas(M(TEXT("punho")), 30.f, TGuarda < 0.3f ? 1.2f : 0.35f); break;
	case Est::percepcao: Duas(M(TEXT("faca")), 12.f); Respira(1.6f, 2.3f); break;
	case Est::ki: if (L->cfg.metal) { Duas(Mistura(TEXT("relaxa"), TEXT("garra"), 0.45f + 0.15f * FMath::Sin(t * 2.3f)), 14.f, 0.5f); Respira(1.2f, 2.1f); break; }
	if (L->cfg.explode) { Duas(M(TEXT("punho")), 36.f, 1.5f); break; }
	if (L->cfg.espada) { const float K = FMath::SmoothStep(0.1f, 0.36f, tE); Uma(0, Mistura(TEXT("pronta"), TEXT("aberta"), K), 16.f, 0.35f + 0.5f * K); Uma(1, Mistura(TEXT("pronta"), TEXT("garra"), K), 20.f, 0.5f + 1.1f * K); break; }
	[[fallthrough]];
	case Est::onda: case Est::transformando: if (L->estado == Est::transformando && L->cfg.lendario) // os dedos cravam na cabeça, viram punho no chão, crispam no grito; no rosto novo, fecham devagar e não abrem mais
		{
			const dk::Regras& R = L->jogo.R; if (tE < R.lendaVaza) Duas(Mistura(TEXT("rosto"), TEXT("garra"), 0.15f), 20.f, 0.7f + 0.2f * FMath::Sin(t * 5.f)); /* abertas, moldadas na cabeça */ else if (tE < R.lendaTroca) Duas(M(TEXT("garra")), 30.f, 1.5f);
			else if (tE < R.lendaEstouro) Duas(M(TEXT("punho")), 40.f, 1.4f); else Duas(M(TEXT("punho")), 36.f, 1.6f); break;
		}
		if (L->cfg.metal && L->estado == Est::transformando) { const dk::Regras& R = L->jogo.R; if (tE < R.ferroAbre) { Duas(Mistura(TEXT("relaxa"), TEXT("garra"), 0.25f + 0.45f * FMath::SmoothStep(static_cast<float>(R.ferroErgue) - 0.4f, static_cast<float>(R.ferroJunta), tE)), 10.f, 0.4f); Respira(1.f, 1.9f); } else Duas(M(TEXT("aberta")), 30.f, 0.9f); break; }
		if (L->naOrbita() && T < L->jogo.R.soberAbre) { Duas(Mistura(TEXT("punho"), TEXT("relaxa"), FMath::SmoothStep(static_cast<float>(L->jogo.R.soberEspaco) + 1.7f, static_cast<float>(L->jogo.R.soberAbre) - 0.1f, tE)), 12.f, 0.4f); break; } // a subida: os punhos afrouxam enquanto os braços descem
		if (L->naOrbita() && T < L->jogo.R.soberDesce) { Duas(Mistura(TEXT("relaxa"), TEXT("aberta"), FMath::SmoothStep(static_cast<float>(L->jogo.R.soberAbre), static_cast<float>(L->jogo.R.soberAbre) + 1.9f, tE)), 12.f, 0.4f); Respira(0.9f, 1.4f); break; } // de braços abertos, recebendo o sol
		Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.1f) / 0.16f), 30.f, tE < 0.1f ? 0.5f : 1.f + 0.35f * FMath::Sin(t * 7.f)); break;
	case Est::bola: if (L->cfg.fogo) { Uma(0, tE < 0.16f ? M(TEXT("faca")) : M(TEXT("aberta")), 28.f, 0.7f); Uma(1, tE < 0.16f ? M(TEXT("faca")) : M(TEXT("garra")), 26.f, 0.6f); break; }
		Uma(0, Mistura(TEXT("garra"), TEXT("aberta"), tE * 2.f), 22.f, 0.9f); Uma(1, M(TEXT("punho")), 22.f, 0.8f); break;
	case Est::enxame: if (!L->soltou) { Uma(0, Mistura(TEXT("relaxa"), TEXT("garra"), 0.5f + 0.2f * FMath::Sin(t * 3.4f)), 16.f, 0.5f); Uma(1, M(TEXT("relaxa")), 12.f); } else { const int32 l = L->maoAlt ? 0 : 1; Uma(l, M(TEXT("aberta")), 45.f, 0.6f); Uma(1 - l, M(TEXT("garra")), 30.f, 0.3f); } break;
	case Est::lanca: { const float Sai = static_cast<float>(L->transformado() ? dk::Lutador::PREPARA_BLOCO : dk::Lutador::PREPARA_LANCA); const FDKMao F = Mistura(TEXT("garra"), TEXT("aberta"), (tE - Sai) * 12.f); if (L->transformado()) Duas(F, 24.f, 0.8f); else { Uma(0, F, 24.f, 0.7f); Uma(1, M(TEXT("relaxa")), 14.f); } break; }
	case Est::algema: if (L->transformado()) Duas(Mistura(TEXT("garra"), TEXT("aberta"), (tE - 0.3f) * 10.f), 26.f, 0.9f); else { Uma(0, L->puxando ? Mistura(TEXT("garra"), TEXT("punho"), static_cast<float>(L->tAlgema) * 4.f) : M(TEXT("aberta")), 30.f, 0.9f); Uma(1, M(TEXT("relaxa")), 14.f); } break; // a mão se fecha, e as argolas apertam
	case Est::roda: Uma(0, M(TEXT("pronta")), 30.f, 0.6f); Uma(1, M(TEXT("punho")), 26.f, 0.7f); break;
	case Est::mare: case Est::tigre: Duas(M(TEXT("punho")), 36.f, 1.2f); break;
	case Est::puxar: Uma(0, Mistura(TEXT("aberta"), TEXT("garra"), (tE - 0.3f) * 4.f), 34.f, 1.f); Uma(1, M(TEXT("punho")), 26.f, 0.6f); break;
	case Est::negras: Duas(Mistura(TEXT("garra"), TEXT("punho"), tE * 2.f), 26.f, 1.f); break;
	case Est::metralha: { const int32 l = L->maoAlt ? 0 : 1; Uma(l, M(TEXT("aberta")), 55.f, 0.8f); Uma(1 - l, M(TEXT("palma")), 40.f, 0.3f); break; }
	case Est::trovao: Duas(M(TEXT("punho")), 34.f, 0.8f); if (L->cfg.espada && (!L->golpeT || L->golpeT->fase == 0)) { Uma(0, M(TEXT("espada")), 22.f, 0.9f); Uma(1, M(TEXT("bainha")), 22.f, 0.5f); } break; // a direita procura o cabo, a esquerda segura a bainha
	case Est::chidori: Uma(1, Mistura(TEXT("garra"), TEXT("faca"), L->golpeT && L->golpeT->fase == 2 ? 1.f : 0.f), 40.f, 1.2f); Uma(0, M(L->golpeT && L->golpeT->fase == 0 ? TEXT("pega") : TEXT("punho")), 26.f, 0.8f); break; // a direita segura o pulso; no golpe a esquerda vira lança
	case Est::agarrar: Uma(0, M(TEXT("punho")), 30.f, 0.4f); Uma(1, Mistura(TEXT("aberta"), TEXT("garra"), tE * 5.f), 34.f, 0.5f); break;
	case Est::agarrando: if (L->joga.ativo) { Uma(1, M(TEXT("pega")), 44.f, 1.1f); Uma(0, Mistura(TEXT("punho"), TEXT("garra"), (tE - 0.2f) * 6.f), 36.f, 1.f); break; }
		if (bLenda) { Uma(1, M(TEXT("garra")), 44.f, 1.3f); if (tE < dk::Lutador::MART_SOBE - 0.1) Uma(0, M(TEXT("punho")), 30.f, 0.6f); else Uma(0, M(TEXT("garra")), 26.f, 1.4f); break; }
		Uma(0, M(TEXT("punho")), 36.f, 0.7f + SocoPreso()); Uma(1, L->cfg.arrasta ? Mistura(TEXT("garra"), TEXT("pega"), 0.45f) : M(TEXT("pega")), 44.f, 1.f); break;
	case Est::laser: case Est::sopro: Duas(M(TEXT("punho")), 26.f, 0.8f); break;
	case Est::palma: Duas(M(tE < 0.24f ? TEXT("aberta") : TEXT("palma")), 40.f, 1.2f); break;
	case Est::volta: Duas(M(TEXT("punho")), 40.f, 1.4f); break;
	case Est::raio: if (L->cfg.olhos && L->raio && !L->raio->fogo) { Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.12f) / 0.4f), 22.f, 0.5f + 1.4f * FMath::Min(1.f, tE / 0.75f)); break; } // concentra: a mão crispa e vai se fechando com força até o disparo
		if (L->cfg.duasMaos || L->cfg.peito) { if (L->raio && L->raio->fogo) Duas(M(TEXT("aberta")), 48.f, 1.1f); else Duas(M(TEXT("garra")), 24.f, 0.5f + FMath::Min(1.f, tE)); break; } // as duas mãos em concha seguram a energia e se abrem no disparo
		Duas(M(TEXT("punho")), 30.f, L->raio && L->raio->fogo ? 1.3f : 0.4f + FMath::Min(1.f, tE)); break;
	case Est::especial: if (tE >= 0.8f) Duas(M(TEXT("punho")), 34.f, 1.f); else Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.34f) / 0.14f), tE < 0.34f ? 20.f : 36.f, 0.9f + tE * 1.5f); break; // raiva: a mão crispa e esmaga o ar
	case Est::congelado: DtLuta = 0.f; Duas(M(TEXT("garra")), 60.f); break;
	case Est::atingido: Duas(Mistura(TEXT("aberta"), TEXT("pronta"), (TDor - 0.08f) * 3.f), TDor < 0.08f ? 40.f : 14.f); break; // a dor abre a mão num susto
	case Est::arremessado: Duas(M(TEXT("relaxa")), 14.f); Respira(3.f, 11.f); break;
	case Est::caido: if (!L->derrotado() && T > 0.45) Duas(Mistura(TEXT("palma"), TEXT("pronta"), (tE - 0.75f) * 4.f), 16.f); else { Duas(M(TEXT("relaxa")), 7.f); Respira(0.6f, 1.6f); } break;
	case Est::preso: { const bool bSegura = L->alvo->estado == Est::agarrando && L->alvo->t > 0.2; Duas(M(bSegura ? TEXT("pega") : TEXT("aberta")), 24.f, 0.8f); Respira(1.2f, 9.f); break; } // agarra o braço que o prende
	case Est::vitoria: if (L->cfg.metal) { Uma(0, Mistura(TEXT("relaxa"), TEXT("garra"), 0.3f), 10.f, 0.2f); Uma(1, M(TEXT("relaxa")), 8.f); Respira(1.f, 1.6f); } else if (bForma || L->cfg.heroi) Duas(M(TEXT("punho")), 10.f, 0.3f); else if (L->cfg.portoes && !L->noAr()) { Uma(1, M(TEXT("punho")), 18.f, 0.3f); Uma(0, M(T > 1.35 ? TEXT("joinha") : TEXT("punho")), 24.f, T > 1.35 ? 0.15f : 0.6f); } else if (L->noAr()) Voando(); else if (Impoe()) Duas(M(TEXT("punho")), 12.f, 0.3f); else { Duas(M(TEXT("relaxa")), 8.f); Respira(1.f, 1.7f); NaBainha(Larga); } break;
	case Est::cine:
		if (const dk::Cena* C = L->jogo.cena.get(); C && C->qual == dk::Cena::meteoro)
		{
			const int32 i = C->i; const bool bF = C->final;
			if (&C->a != L) { if (bF || i == 4 || i == 5) Duas(M(TEXT("aberta")), 26.f, 1.4f); else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); } }
			else if (!bF && i == 1) { Uma(0, M(TEXT("punho")), 34.f, 0.8f); Uma(1, M(TEXT("garra")), 34.f, 1.f); } // a esquerda segura o rosto
			else if (!bF && i == 2) { const bool bTem = C->t < dk::Cena::SOLTA_GIRO; Duas(M(bTem ? TEXT("pega") : TEXT("aberta")), 34.f, 1.f); } // os pulsos do rival
			else if (bF && i == dk::Cena::fChao) Duas(M(C->t < 1.5 ? TEXT("punho") : TEXT("garra")), 34.f, 1.2f); // os dedos cravados no chão de Marte
			else if (bF && i >= dk::Cena::fConsome && i <= dk::Cena::fSol) Duas(M(TEXT("aberta")), 14.f, 1.3f); // as mãos abertas para o que está sendo engolido
			else if (bF && i == dk::Cena::fVazio) Duas(M(TEXT("punho")), 20.f, C->t < 3.3 ? 0.6f : 1.6f);
			else if (!bF && (i == 3 || i == 4)) { Uma(0, Mistura(TEXT("garra"), TEXT("aberta"), 0.6f), 26.f, 0.9f); Uma(1, M(TEXT("punho")), 24.f, 0.6f); }
			else if (bF && ((i == dk::Cena::fSai && C->t > 1.7) || (i == dk::Cena::fLua && C->t < 3.3))) Duas(M(TEXT("aberta")), 30.f, 1.3f); // empurrando a esfera
			else if (!bF && i == 6) { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.5f), 14.f, 0.4f); Respira(1.f, 1.7f); }
			else Duas(M(TEXT("punho")), 26.f, 0.8f);
		}
		else if (C && C->qual == dk::Cena::aco && !C->final && (C->i == 1 || C->i == 2)) { Duas(M(TEXT("pega")), 34.f, 1.f); if (&C->a == L) Uma(0, M(TEXT("punho")), 30.f, 0.9f); }
		else if (C && C->qual == dk::Cena::aviso)
		{
			const int32 i = C->i; const float s = static_cast<float>(C->t);
			if (&C->a != L) { if (i == dk::Cena::aFura || i == dk::Cena::aBorda) Duas(M(TEXT("pega")), 30.f, 1.2f); else if (i == dk::Cena::aDesce || i == dk::Cena::aImpacto) Duas(M(TEXT("aberta")), 24.f, 1.f); else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); } }
			else if (i == dk::Cena::aFura) { Uma(1, M(TEXT("pega")), 44.f, 1.1f); Uma(0, M(TEXT("punho")), 30.f, 0.7f); }
			else if (i == dk::Cena::aBorda) { Uma(1, M(TEXT("pega")), 44.f, 0.8f); Uma(0, M(TEXT("relaxa")), 9.f); }
			else if (i == dk::Cena::aSolta) { if (s < 0.8f) Uma(1, Mistura(TEXT("pega"), TEXT("aberta"), s * 8.f), 30.f, 0.4f); else Uma(1, M(TEXT("punho")), 20.f, 0.8f); Uma(0, M(s < 0.8f ? TEXT("relaxa") : TEXT("punho")), 14.f, 0.8f); } // é o gesto da cena: a mão se abre
			else if (i == dk::Cena::aPaira) Duas(M(TEXT("punho")), 12.f, 0.3f); else Duas(M(TEXT("punho")), 34.f, 1.f);
		}
		else if (C && (C->qual == dk::Cena::sepulcro || C->qual == dk::Cena::agulha))
		{
			const int32 i = C->final ? 5 + C->i : C->i; const float s = static_cast<float>(C->t); const bool bSep = C->qual == dk::Cena::sepulcro;
			if (&C->a != L) { if (i < 5) Duas(M(TEXT("aberta")), 26.f, 1.3f); else { Duas(M(TEXT("relaxa")), 9.f); Respira(0.8f, 1.8f); } }
			else if (bSep && i >= 5) { const float T = i == 6 ? s + 3.2f : s, K = FMath::SmoothStep(0.55f, 0.85f, T), D = FMath::SmoothStep(1.6f, 3.f, T); Uma(0, Mistura(TEXT("punho"), TEXT("aberta"), K * (1.f - 0.12f * D)), 30.f, 0.9f * (1.f - D) + 0.3f); Uma(1, Mistura(TEXT("relaxa"), TEXT("aberta"), 0.85f * D), 10.f); if (D > 0.5f) Respira(0.9f, 1.6f); } // ele segura a esfera fechada no punho; a mão se abre, e ela cai
			else if (bSep && (i == 3 || i == 4)) { const float K = i == 4 ? FMath::SmoothStep(0.f, 0.85f, s) : 0.f; Uma(0, Mistura(TEXT("garra"), TEXT("punho"), K), 30.f, 0.9f + K); Uma(1, M(TEXT("relaxa")), 10.f); } // é o gesto da cena: a mão fecha, e a esfera fecha com ela
			else if (i == 0) { Uma(0, M(TEXT("aberta")), 30.f, 0.8f); Uma(1, M(bSep ? TEXT("relaxa") : TEXT("aberta")), 20.f, 0.4f); }
			else if (i >= 5) { Duas(Mistura(TEXT("aberta"), TEXT("relaxa"), FMath::SmoothStep(0.3f, 1.2f, s)), 14.f, 0.3f); Respira(0.9f, 1.6f); }
			else if (!bSep && i == 4) Duas(M(TEXT("punho")), 32.f, 1.2f);
			else { Duas(M(TEXT("garra")), 18.f, 0.8f); Respira(1.f, 3.f); }
		}
		else if (C && C->qual == dk::Cena::alvorada)
		{
			if (&C->a != L) { if (!C->final && C->i < 6) Duas(M(TEXT("aberta")), 26.f, 1.f); else Duas(M(TEXT("relaxa")), 9.f); }
			else if (C->final && C->i == 1) { Duas(M(TEXT("relaxa")), 8.f); Respira(1.f, 1.7f); NaBainha(Larga); }
			else Uma(1, M(TEXT("punho")), 26.f, 0.9f); // a direita é da espada
		}
		else if (C && C->qual == dk::Cena::purgatorio)
		{
			if (&C->a != L) { if (C->final || C->i == 0) Duas(M(TEXT("aberta")), 26.f, 1.2f); else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); } }
			else if (C->final && C->i == 1) { Duas(M(TEXT("relaxa")), 8.f); Respira(1.f, 1.7f); NaBainha(Larga); }
			else if (!C->final && (C->i == 1 || C->i == 2)) { Uma(1, M(TEXT("relaxa")), 14.f); Respira(0.8f, 1.6f); } // a esquerda solta ao lado do corpo
			else if (C->doSaque() < FDKGuarda::FimSaque) { Uma(0, M(TEXT("espada")), 48.f, 0.5f); Uma(1, M(TEXT("relaxa")), 48.f, 0.3f); NaBainha(1.f); } // prestes a sacar: a direita no cabo, a esquerda na boca da bainha
			else Uma(1, M(TEXT("punho")), 24.f, 0.8f); // a direita é da espada
		}
		else if (C && C->qual == dk::Cena::pescoco)
		{
			const int32 i = C->final ? int32(dk::Cena::pGrito) : C->i; const float s = static_cast<float>(C->t);
			if (&C->a != L)
			{
				const bool bVivo = i < dk::Cena::pQuebra || (i == dk::Cena::pQuebra && s < dk::Cena::ESTALA);
				if (!bVivo) Duas(M(TEXT("relaxa")), 9.f); else if (i >= dk::Cena::pPrende) Duas(M(TEXT("pega")), 30.f, 1.4f); // agarrado ao braço que o prende
				else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); }
			}
			else if (i == dk::Cena::pAvanca && s > 0.34f) Duas(M(TEXT("aberta")), 30.f, 0.6f);
			else if (i == dk::Cena::pPrende || i == dk::Cena::pQuebra) { Uma(0, M(TEXT("punho")), 34.f, 1.2f); Uma(1, M(TEXT("rosto")), 30.f, 1.f); } // a direita fecha o golpe, a esquerda segura a cabeça
			else if (i == dk::Cena::pEstrondo) // sobem fechadas e se abrem devagar diante dos olhos dele, uma depois da outra, tremendo
			{
				if (s < 0.8f) Duas(Mistura(TEXT("garra"), TEXT("punho"), s), 12.f, 0.5f); else for (int32 l = 0; l < 2; l++) Uma(l, Mistura(TEXT("punho"), TEXT("aberta"), 0.88f * FMath::SmoothStep(1.6f + l * 0.35f, 2.7f + l * 0.35f, s)), 11.f, 0.5f);
				Respira(0.9f, 4.6f);
			}
			else if (i == dk::Cena::pGrito && s < 0.3f) { Duas(Mistura(TEXT("punho"), TEXT("aberta"), 0.88f), 11.f, 0.5f); Respira(0.9f, 4.6f); }
			else if (i == dk::Cena::pGrito && (s < 0.9f || s > 4.1f || (C->final && C->i))) { Duas(M(TEXT("relaxa")), 9.f, 0.5f); Respira(0.8f, 1.6f); }
			else if (i == dk::Cena::pGrito) Duas(M(TEXT("punho")), 34.f, 1.6f); // fecha com força e fica assim o grito inteiro
			else Duas(M(TEXT("punho")), 34.f, i == dk::Cena::pCarga ? 1.2f : 0.8f);
		}
		else if (C && C->qual == dk::Cena::tengai)
		{
			if (&C->a != L) { if (!C->final && C->i >= dk::Cena::tSegura && C->i <= dk::Cena::tFogo) Duas(M(TEXT("aberta")), 26.f, 1.4f); else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); } }
			else if (C->i == 0 && C->t < 0.4 && !C->final) Duas(M(TEXT("palma")), 40.f, 0.6f);
			else if (!C->final && ((C->i == dk::Cena::tOlhos && C->t > 2.9) || C->i == dk::Cena::tFogo)) Duas(Mistura(TEXT("garra"), TEXT("punho"), 0.55f), 24.f, 1.2f); // o esforço de acender o fogo
			else { Duas(M(TEXT("relaxa")), 10.f); Respira(0.6f, 1.4f); if (!C->final && C->i <= dk::Cena::tOlhos) { FDKMao F = M(TEXT("faca")); for (int32 k = 2; k < 4; k++) F.Dobra(k, 72.f, 88.f, 50.f); Uma(0, F, 16.f); } } // o selo: dois dedos para cima, os outros dois fechados
		}
		else if (C && C->qual == dk::Cena::dragao)
		{
			if (&C->a != L) { if (C->i == 5 || C->i == 6) Duas(M(TEXT("aberta")), 26.f, 1.4f); else { Duas(M(TEXT("pronta")), 16.f, 0.5f); Respira(1.2f, 4.f); } }
			else if (C->i == 6) { Duas(M(TEXT("punho")), 14.f, 0.45f); Respira(0.8f, 1.8f); }
			else if (C->i == 1 || C->i == 4 || C->i == 5) Duas(M(TEXT("punho")), 44.f, 1.7f);
			else Duas(Mistura(TEXT("garra"), TEXT("punho"), 0.7f), 32.f, 1.2f);
		}
		else if (C && &C->a != L) { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); }
		else if (C && C->qual == dk::Cena::flash && (C->final ? C->i < 2 : C->i >= 2 && C->i <= 4)) Duas(Mistura(TEXT("garra"), TEXT("aberta"), C->final || C->i == 4 ? 1.f : 0.6f), 30.f, 1.2f); // uma esfera em cada mão, junta as duas e solta o raio
		else if (C && C->qual == dk::Cena::flash && C->final) { Uma(0, M(TEXT("relaxa")), 20.f); Uma(1, M(TEXT("punho")), 20.f); } // desce de braços cruzados
		else Duas(M(TEXT("punho")), 26.f, 0.8f);
		break;
	default: break;
	}
	if (bFora && L->estado != Est::congelado) { const bool bCorta = L->estado != Est::livre; const float Deita = FMath::RadiansToDegrees(Malha->GetSocketTransform("EspadaMao", RTS_ParentBoneSpace).GetRotation().AngularDistance(CaboReto)) / 36.f; Uma(0, Mistura(TEXT("espada"), TEXT("espada_fio"), Deita), 48.f, FMath::Max(bCorta ? 0.7f : 0.2f, Q[0].Forca)); Q[0].Dobra = Q[0].Torce = 0.f; } // o cabo não escapa da mão
	if (const float K = bFora && P && L->estado != Est::congelado ? FMath::SmoothStep(0.1f, 0.7f, (*P)[dkp::Duas]) : 0.f; K > 0.f) { Q[1].Forma.Rumo(M(TEXT("espada")), K); Q[1].Pressa = FMath::Max(Q[1].Pressa, 40.f); Q[1].Forca = FMath::Max(Q[1].Forca, 0.6f * K); Q[1].Dobra *= 1.f - K; Q[1].Torce *= 1.f - K; } // a esquerda fecha no cabo, embaixo da direita
	if (bBainha && L->estado == Est::ataque && L->golpe && L->golpe->esp) Uma(0, M(TEXT("espada")), 48.f, 0.5f);

	for (int32 l = 0; l < 2; l++)
	{
		if (DtLuta > 0.f || !Dedos[l].bTemPose) Dedos[l].Passo(DtLuta, Q[l].Forma, Q[l].Pressa, Q[l].Dobra, Q[l].Torce);
		if (!P) continue;
		float &Dobra = (*P)[MaoDobra + l * PorLado], &Torce = (*P)[MaoTorce + l * PorLado]; Dobra += Dedos[l].Dobra; Torce += Dedos[l].Torce;
		float& Vira = (*P)[MaoVira + l * PorLado]; Vira = FMath::Clamp(Vira, -62.f, 80.f);
		Dedos[l].Agora.LimitaPulso(Torce, Dobra, l ? 1.f - FMath::Clamp((*P)[dkp::Duas], 0.f, 1.f) : bFora ? 0.f : 1.f); // a mão que leva a espada tem o pulso acertado pela lâmina
	}
	// a força aparece por cima da mola: aperta mais um pouco e treme leve, cada dedo no seu ritmo
	FDKMao Fim[2] = { Dedos[0].Agora, Dedos[1].Agora };
	for (int32 l = 0; l < 2; l++)
	{
		Aperto[l] += (Q[l].Forca - Aperto[l]) * DK::Amort(18.f, DtLuta); const float K = FMath::Clamp(Aperto[l], 0.f, 2.2f);
		for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * 73.f + k * 2.1f + l * 1.3f) + 0.7f * FMath::Sin(t * 97.f + k * 3.7f + l * 2.9f), Fecha = FMath::Clamp(Fim[l].V[k * 4 + 1] / 90.f, 0.f, 1.f); Fim[l].Dobra(k, K * (Fecha * 1.5f + S * 0.8f), K * (Fecha * 1.f + S * 1.1f), K * S * 0.9f); }
		Fim[l].DobraPolegar(K * (0.8f + 0.9f * (FMath::Sin(t * 81.f + l * 1.7f) + 0.7f * FMath::Sin(t * 61.f + l * 2.3f)))); // o polegar faz força junto
	}
	Tela->MostrarMaos(Fim[0], Fim[1]);
}

/** em que segundo da guarda solene ele está: na vitória e no fim das cenas do Mario. Negativo: não é hora dela */
float ADKLutador::HoraDaGuarda() const
{
	if (!L->cfg.espada) return -1.f; if (L->estado == dk::Est::vitoria) return L->noAr() ? -1.f : TVence / 0.85f; // na vitória ela anda um pouco mais depressa: as chaves de vitoria_boris e vitoria_mario já contam com isso
	const dk::Cena* C = L->jogo.cena.get(); if (L->estado != dk::Est::cine || !C || !C->final || &C->a != L || C->i != 1) return -1.f;
	return C->qual == dk::Cena::purgatorio ? static_cast<float>(C->t - dk::Cena::GUARDA_PURGATORIO) : C->qual == dk::Cena::alvorada ? static_cast<float>(C->t - dk::Cena::GUARDA_ALVORADA) : -1.f;
}

float ADKLutador::Entrada() const { return L && L->estado == dk::Est::espera ? static_cast<float>(L->jogo.naEntrada(L->lado, true)) : -1.f; }
/** o Marcão chama o rival com a mão, duas vezes: de 0, aberta, a 1, dobrada */
float ADKLutador::Chamando(float Te) { const float h = (Te - 2.05f) / 0.42f; return h > 0.f && h < 2.f ? FMath::Square(FMath::Sin(UE_PI * h)) : 0.f; }

/** decide se a espada está na mão ou na bainha, como usarEspada() de src/lutador.js, e a leva de uma para a outra (DKGuarda) */
void ADKLutador::UsarEspada(float DtLuta)
{
	using dk::Est;
	using G_ = FDKGuarda; bool bQuer = false; float Forca = 0.f; bRisca = false; if (L->estado != Est::vitoria || L->noAr()) TVence = 0.f; else TVence += DtLuta; const float Hora = HoraDaGuarda(); const bool bCine = L->estado == Est::cine;
	if (L->estado == Est::ataque && L->golpe && L->golpe->esp && !(L->aprox > 0.05 && T < 0.05)) { bQuer = true; bRisca = T > L->golpe->bate * 0.45 && T < L->golpe->bate + 0.14; Forca = L->golpe->lanca > 0 ? 0.8f : 0.3f; }
	else if (L->estado == Est::raio) { bQuer = true; Forca = 1.f; }
	else if (L->estado == Est::trovao && L->golpeT) { bQuer = L->golpeT->fase > 0 && !(L->golpeT->fase == 2 && L->golpeT->t > 0.38); bRisca = bQuer && L->golpeT->fase == 2 && L->golpeT->t < 0.12; Forca = 1.f; }
	else if (const auto& Tc = L->jogo.troca; Tc.ativo && Tc.etapa == 3 && Tc.vence == L->lado) { if (const dk::Remate* Rm = dk::Remate::de(L->cfg)) { bQuer = Tc.t < Rm->espada; Forca = bQuer ? 1.f : 0.f; for (const dk::Remate::Risco& K : Rm->risca) bRisca |= Tc.t > K.de && Tc.t < K.ate; } }
	else if (L->estado == Est::cine && L->jogo.cena) { const auto& S = L->jogo.cena->espada[L->lado]; bQuer = S.fora; bRisca = S.risca; Forca = S.carga; }
	else if (bAmostra && FDKAcervo::Mostruario()[Amostra].bEspada) bQuer = true;
	if (L->cfg.chamas) // a do Mario passa a luta inteira na mão: só volta para a bainha depois de vencer
	{
		if (!(bCine && L->jogo.cena && &L->jogo.cena->a == L)) bQuer = true;
		if (const float Te = Entrada(); Te >= 0.f) { using dk::Partida; bQuer = Te >= Partida::MARIO_SACA; bRisca = Te > Partida::MARIO_SACA + 0.04 && Te < Partida::MARIO_SACA + 0.27; if (!bQuer) { bFora = false; ModoGuarda = G_::Nada; } } // entra com ela na bainha e saca num corte em brasa
		if (L->estado == Est::livre && L->tRajada < 0.14) bRisca = true; else if (L->estado == Est::mare) bRisca = T > 0.26 && T < 0.5; else if (L->estado == Est::tigre) bRisca = T > 0.31 && T < 0.52; else if (L->estado == Est::transformando) bRisca = T > L->jogo.R.solAcende - 0.1 && T < L->jogo.R.solAcende + 0.12;
	}
	else if (bFora && !E(L->estado, { Est::livre, Est::vitoria, Est::cine }) && (ModoGuarda != G_::Rapida || (L->estado == Est::ataque && TModo < 0.24f))) bQuer = true; // batendo, apanhando ou se defendendo com a espada na mão, fica com ela: só guarda quando tem as mãos livres
	if (Hora >= 0.f) { bQuer = Hora < G_::Clique; TFora = 0.f; }
	if (bQuer) TFora = 0.22f; else if ((TFora -= DtLuta) > 0.f && E(L->estado, { Est::livre, Est::ataque })) bQuer = true; // demora um instante para guardar
	UDKAnim* const Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); const bool bPose = Tela && Tela->bMao && Tela->Esqueleto.Valido() && Guarda.Valida(); auto Fecha = [&] { if (bFora && Som && !bCine) Som->Tocar(L->cfg.chamas ? TEXT("brasa_guarda") : TEXT("clique")); bFora = false; }; // nas cenas, quem toca o clique é o roteiro
	const dk::Cena* const Iai = bCine ? L->jogo.cena.get() : nullptr; const float Saca = Iai && &Iai->a == L ? static_cast<float>(Iai->doSaque()) : 9.f; // o saque do Purgatório: quem conta o tempo é a cena
	if (Saca < G_::FimSaque && bPose) { ModoGuarda = Saca < 0.f ? G_::Pronta : G_::SaqueArmado; TModo = Saca; bFora = Saca >= 0.f; }
	else if (Hora >= 0.15f && Hora < G_::FimSolene && bPose) { ModoGuarda = G_::Solene; TModo = Hora; if (bQuer) bFora = true; else Fecha(); }
	else
	{
		if (ModoGuarda == G_::Solene || (ModoGuarda != G_::Nada && ModoGuarda != G_::Curta && (bCine || !bPose))) { if (ModoGuarda == G_::Rapida) bFora = false; ModoGuarda = G_::Nada; }
		TModo += DtLuta * (ModoGuarda == G_::Rapida && L->estado != Est::livre ? 2.4f : 1.f); // com outra coisa a fazer, guarda depressa
		if (bQuer && (!bFora || ModoGuarda == G_::Rapida || ModoGuarda == G_::Curta)) // para a mão
		{
			const bool bNoMeio = ModoGuarda == G_::Rapida || ModoGuarda == G_::Curta; SacaDe = bNoMeio ? Guarda.Sobra : 11.5f; ModoGuarda = bPose && !bCine && !bGuardaNova && DtLuta > 0.f ? G_::Saque : G_::Nada; TModo = 0.f; bFora = true;
		}
		else if (!bQuer && bFora && (ModoGuarda == G_::Nada || ModoGuarda == G_::Saque)) // para a bainha
		{
			const dk::Cena* C = L->jogo.cena.get(); const bool bCurta = bCine && !bPose && C && &C->a == L && C->qual == dk::Cena::tempestade && !C->final && C->i == 5;
			ModoGuarda = bPose && !bCine ? G_::Rapida : bCurta && Guarda.Valida() ? G_::Curta : G_::Nada; TModo = 0.f; if (ModoGuarda == G_::Nada) bFora = false;
		}
		if (ModoGuarda == G_::Saque && TModo >= G_::FimSaque) ModoGuarda = G_::Nada;
		if (ModoGuarda == G_::Rapida) { if (TModo >= G_::CliqueRapida) Fecha(); if (TModo >= G_::FimRapida) ModoGuarda = G_::Nada; }
		if (ModoGuarda == G_::Curta && TModo >= G_::FimCurta) { bFora = false; ModoGuarda = G_::Nada; }
	}
	if (L->cfg.chamas) { const bool bSolta = ModoGuarda == G_::Nada; Pende = bGuardaNova ? (bSolta ? 1.f : 0.f) : FMath::FInterpConstantTo(Pende, bSolta ? 1.f : 0.f, DtLuta, bSolta ? 2.f : 6.f); Guarda.Cai = G_::CaiMario * FMath::SmoothStep(0.f, 1.f, Pende); } else Guarda.Cai = 0.f; // a mão esquerda a ergue para a lâmina entrar e sair
	bGuardaNova = false;
	{ // o gume vai na frente: no golpe que desce ele já está certo; no que volta ou sobe, o punho vira a espada
		const FQuat Mao = Malha->GetSocketQuaternion("EspadaMao"); const FVector Ponta = Malha->GetSocketLocation("EspadaMao") + Mao.RotateVector(FVector(0, PontaDaLamina, 0)) - GetActorLocation(), Passo = Ponta - PontaEra; PontaEra = Ponta;
		SemRisco = bRisca && bFora ? 0.f : SemRisco + DtLuta; if (SemRisco > 0.12f) GumeVai = 0.f;
		else if (bRisca && DtLuta > 0.f && Passo.Size() > 500.f * DtLuta && Passo.Size() < 250.0) { const double Corta = FVector::DotProduct(Passo.GetSafeNormal(), (Mao * G_::Vira(G_::Punho)).RotateVector(FVector(0, 0, 1))); if (FMath::Abs(Corta) > 0.25) GumeVai = Corta < 0.0 ? 180.f : 0.f; }
		Gume = FMath::FInterpConstantTo(Gume, GumeVai, DtLuta, bRisca ? 3600.f : 1100.f);
	}
	if (const FName Dono = ModoGuarda == G_::Nada && bFora ? "EspadaMao" : "Bainha"; Espada->GetAttachSocketName() != Dono) Espada->AttachToComponent(Malha, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Dono);
	if (ModoGuarda != G_::Nada)
	{
		Guarda.Em(ModoGuarda, TModo, bPose ? &Tela->Esqueleto : nullptr, bPose ? &Tela->Mao : nullptr, bPose ? Tela->Piso : 0.f, Malha->GetSocketTransform("Bainha", RTS_Component), Malha->GetSocketTransform("EspadaMao", RTS_Component), SacaDe, G_::Punho + Gume);
		Espada->SetRelativeLocationAndRotation(Guarda.Espada.GetLocation(), Guarda.Espada.GetRotation()); Bainha->SetRelativeLocationAndRotation(Guarda.Bainha.GetLocation(), Guarda.Bainha.GetRotation()); bBainhaGira = true;
		if (bPose) for (int32 l = 0; l < 2; l++) if (Guarda.Alvos[l].Peso > 0.f) Tela->Alcancar(l, Guarda.Alvos[l]);
	}
	else if (bBainhaGira || Guarda.Cai > 0.f) { bBainhaGira = Guarda.Cai > 0.f; const FTransform C = Guarda.Caida(); Bainha->SetRelativeLocationAndRotation(C.GetLocation(), C.GetRotation()); if (!bFora) Espada->SetRelativeLocationAndRotation(C.GetLocation(), C.GetRotation()); }
	if (ModoGuarda == G_::Nada && bFora && L->estado != Est::roda) Espada->SetRelativeRotation(G_::Vira(G_::Punho + Gume));
	if (Tela) Tela->bLamina = ModoGuarda == G_::Nada && bFora && L->estado != Est::roda;
	Carga += (Forca - Carga) * DK::Amort(10.f, DtLuta);
	if (const bool bGira = L->estado == Est::roda && bFora && ModoGuarda == G_::Nada; bGira || bGiraEspada) // solta do pulso, ela roda no plano que encara o rival; o centro do giro é o cabo
	{
		if (bGira) { const FVector Eixo = DK::Dir(L->d3).GetSafeNormal(1e-6, GetActorForwardVector()); FVector A, B; Eixo.FindBestAxisVectors(A, B); const double G = L->giroRoda; Espada->SetWorldRotation(FRotationMatrix::MakeFromYX(A * FMath::Cos(G) + B * FMath::Sin(G), -Eixo).ToQuat()); }
		else if (!bFora) Espada->SetRelativeRotation(FQuat::Identity); bGiraEspada = bGira;
	}
	if (MatAco) MatAco->SetScalarParameterValue("Forca", FMath::Max(Carga, L->transformado() ? 0.45f : 0.f) * 4.5f);
	if (Efeitos && DtLuta > 0.f && bFora && !L->cfg.chamas && (L->raio || L->estado == Est::trovao || L->transformado())) // o raio mora dentro da lâmina (aco.hlsl): por fora só escapa um fio curto, e só quando há muito ki
	{
		const FLinearColor C = L->transformado() ? DK::Cor("#b79cff") : DK::Cor(L->cfg.corRaio);
		const FVector B = Lamina(BaseDaLamina), P = Lamina(PontaDaLamina);
		const float Prob = L->raio ? 0.24f : (L->estado == Est::trovao ? 0.18f : 0.05f);
		if (FMath::FRand() < Prob) { const float U = FMath::FRand() * 0.7f; Efeitos->Soltar(dk::Fx::Relampago, FMath::Lerp(B, P, U), FMath::Lerp(B, P, U + FMath::FRandRange(0.15f, 0.3f)), C, 0.007f, 0.07f); }
		if (L->raio && L->raio->fogo && L->raio->comp > 3 && FMath::FRand() < 0.65f)
		{
			const FVector D = DK::Dir(L->raio->dir) * FMath::Min(L->raio->comp, 40.0) * 100.0; const double U = FMath::FRand() * 0.78;
			Efeitos->Soltar(dk::Fx::Relampago, P + D * U, P + D * (U + 0.22), C, 0.075f, 0.13f);
		}
	}
}

FVector ADKLutador::BocaDoRaio() const
{
	if (L->cfg.olhos) return (Olho(1) + Olho(-1)) * 0.5;
	if (L->cfg.espada) return Lamina(PontaDaLamina);
	if (L->cfg.peito) return Osso("Spine2") + GetActorForwardVector() * 34.0 * Escala + FVector(0, 0, 4.0);
	return L->cfg.duasMaos ? (Osso("RightHand") + Osso("LeftHand")) * 0.5 : Osso("RightHand");
}

void ADKLutador::FeixeDosOlhos(const V3& Fim, float Comp, float Larg, float Tempo)
{
	if (Comp <= 0.f) // concentrando: quem conta é a pele em brasa (CalorDosOlhos). Esfera ou luz forte em cima do olho lavam o rosto e escondem o calor e as veias
	{
		const V3 O = (Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f; const FLinearColor C = DK::Cor(L->cfg.corRaio); Efeitos->Luz(O + (Fim - O).GetSafeNormal() * 0.6f, V3(C.R, C.G, C.B), 1.2f * Larg, 5.f); return;
	}
	for (int32 i = 0; i < 2; i++) { const V3 O = Metros(Olho(i ? -1 : 1)), D = Fim - O; Efeitos->Raio(O, D, D.Size(), Larg * 0.1f, Tempo + i, DK::Cor(L->cfg.corRaio), L->lado * 0.37f + i * 0.5f, 14.f * Larg / 0.62f); }
}

void ADKLutador::FeixeSoberano(const V3& Meio, const V3& Fim, float Grosso, float Tempo, float DtLuta)
{
	ADKEfeitos& Fx = *Efeitos; const FLinearColor C = DK::Cor(L->cfg.corRaio); const V3 Reto = Fim - Meio, Cv(C.R, C.G, C.B); const float Tam = Reto.Size(), t = Relogio; if (Tam < 0.1f) return;
	V3 A, B; Reto.GetSafeNormal().FindBestAxisVectors(A, B); const bool bForte = Grosso > 0.28f;
	const V3 Rumo = (Reto + (A * FMath::Sin(t * 47.f) + B * FMath::Sin(t * 53.f + 2.f)) * (Tam * 0.003f)).GetSafeNormal(1e-6f, V3(1, 0, 0)); // treme de força, mas não sai do rumo
	for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), P = Meio + Rumo * 0.5f - O; Fx.Raio(O, P, P.Size(), 0.05f, Tempo + l, C, L->lado * 0.37f + l * 0.25f, 0.f); } // sai dos dois olhos e já é um só
	Fx.Raio(Meio, Rumo, Tam, Grosso, Tempo, C, L->lado * 0.37f, 0.f, true);
	// tudo em volta fica vermelho: a luz vem da boca, do meio e do fim
	const float Pisca = 0.85f + 0.15f * FMath::Sin(t * 61.f + 2.f * FMath::Sin(t * 23.f)), Ate = FMath::Min(Tam, 45.f);
	Fx.Luz(Meio + Rumo * 1.2f, Cv, (bForte ? 40.f : 26.f) * Pisca, 22.f); Fx.Luz(Meio + Rumo * (Ate * 0.4f), Cv, 60.f * Pisca, 45.f); Fx.Luz(Fim - Rumo * FMath::Min(1.f, Tam * 0.5f), Cv, 50.f, 40.f);
	if (Grosso > 1.4f) Fx.Luz(Meio + Rumo * (Tam * 0.55f), Cv, 40.f * Grosso * Grosso * Pisca, 40.f + 22.f * Grosso); // o do final é do tamanho de um prédio: acende a ilha inteira
	for (int32 i = 0; i < 5; i++) { const float K = FMath::Frac(t * 1.9f + i / 5.f), Z = 0.8f + K * Ate; Fx.Entorta(Meio + Rumo * Z, FMath::Min(0.3f + Grosso * 1.4f, 5.f), 1.1f * FMath::Sin(UE_PI * FMath::Min(1.f, K * 1.4f + 0.12f))); } // é força, não só luz: o ar se dobra em anéis que correm para fora
	auto Volta = [&] { const float G = Ale(0, UE_TWO_PI); return A * FMath::Cos(G) + B * FMath::Sin(G); };
	for (int32 i = Vezes(bForte ? 1.2f : 0.5f, DtLuta); i > 0; i--) // brasas arrancadas: seguem as estrias e escapam pelas beiradas
	{
		const float Z = Ale(0.6f, FMath::Max(0.7f, Ate)); const V3 S = Volta(); ADKEfeitos::FFagulhaOp Q; Q.Vida = Ale(0.2f, 0.6f); Q.Larg = Ale(0.01f, 0.03f); Q.G = 4.f; Q.Brilho = 12.f;
		Fx.Fagulha(Meio + Rumo * Z + S * Grosso * Ale(0.8f, 1.1f), (Rumo + S * 0.1f) * Ale(14.f, 38.f) + Solto() * 2.f, C, Q);
	}
	for (int32 i = Vezes(0.5f, DtLuta); i > 0; i--) { const float Z = Ale(3.f, FMath::Max(3.1f, Ate)); const V3 S = Volta(); ADKEfeitos::FPontoOp O; O.Alfa = 0.14f; O.Cresce = 2.4f; O.Freio = 1.4f; Fx.Poeira(Meio + Rumo * Z + S * (Grosso + 0.2f), (Rumo + S * 0.1f) * Ale(9.f, 20.f), FLinearColor(0.62f, 0.2f, 0.16f), Ale(0.35f, 0.9f), Ale(0.3f, 0.6f), O); } // o ar que ele arrasta, tingido
	const V3 Pes = Metros(GetActorLocation()); const float Solo = Fx.Chao(Pes);
	if (bForte) for (int32 i = Vezes(1.5f, DtLuta); i > 0; i--) // em volta dele o ar se enche de brasa miúda, que sobe e rodopia
	{
		const float G = Ale(0, UE_TWO_PI), Rd = Ale(0.9f, 6.5f); ADKEfeitos::FPontoOp O; O.G = -1.2f; O.Turb = 2.6f; O.Freio = 0.6f; Fx.Brilho(Pes + V3(FMath::Cos(G) * Rd, FMath::Sin(G) * Rd, Ale(-0.4f, 2.6f)), V3(FMath::Cos(G) * 1.5f, FMath::Sin(G) * 1.5f, Ale(0.6f, 3.f)) - Rumo * Ale(0.f, 2.5f), i % 4 ? C : DK::Cor("#ffb48a"), Ale(0.015f, 0.05f), Ale(0.6f, 1.5f), O);
	}
	if (bForte && Pes.Z - Solo < 3.f) // o chão não aguenta: fumaça vermelha rola para fora e as pedras pulam em volta dos pés
	{
		for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) { const float G = Ale(0, UE_TWO_PI); const V3 S(FMath::Cos(G), FMath::Sin(G), 0); ADKEfeitos::FPontoOp O; O.Alfa = 0.18f; O.Cresce = 2.6f; O.Freio = 1.2f; Fx.Poeira(V3(Pes.X, Pes.Y, Solo + 0.15f) + S * Ale(0.6f, 2.4f), S * Ale(2.f, 6.f) - Rumo * Ale(0.f, 3.f) + V3(0, 0, Ale(0.4f, 1.8f)), FLinearColor(0.5f, 0.13f, 0.1f), Ale(0.5f, 1.2f), Ale(0.8f, 1.6f), O); }
		for (int32 i = Vezes(0.12f, DtLuta); i > 0; i--) Fx.Pedra(V3(Pes.X, Pes.Y, Solo + 0.1f), 2, 1.6f, 6.f, Cv * 0.5f);
	}
	static const FLinearColor Terra = DK::Cor("#a98663");
	for (int32 i = Vezes(1.1f, DtLuta); i > 0; i--) // onde ele raspa o chão, abre a poeira para os dois lados
	{
		const float Z = Ale(1.5f, FMath::Max(1.6f, Ate)); V3 P = Meio + Rumo * Z; const float Piso_ = Fx.Chao(P); if (P.Z - Piso_ > Grosso + 1.6f) continue; const V3 S = V3(-Rumo.Y, Rumo.X, 0).GetSafeNormal(1e-6f, V3(1, 0, 0)) * (FMath::RandBool() ? 1.f : -1.f); P.Z = Piso_ + 0.1f;
		ADKEfeitos::FPontoOp O; O.Alfa = 0.24f; O.Cresce = 2.f; O.Freio = 1.8f; Fx.Poeira(P + S * Ale(0.2f, FMath::Max(1.f, Grosso)), S * Ale(4.f, 10.f) + Rumo * Ale(2.f, 8.f) + V3(0, 0, Ale(0.8f, 3.4f)), Terra, Ale(0.35f, 0.9f), Ale(0.5f, 1.1f), O); if (i % 3 == 0) Fx.Pedra(P, 1, 0.8f, 6.f, Cv * 0.6f);
	}
	const V3 Ver = V3(DK::Dir(L->jogo.camera)) - Meio; Fx.Ponto(Meio + Ver.GetSafeNormal() * 0.12f, C, (bForte ? 0.55f : 0.4f) + 0.06f * FMath::Sin(t * 61.f)); // o clarão nos olhos
}

void ADKLutador::Majestade(const V3& Pes, float DtLuta)
{
	if (const dk::Cena* Av = L->jogo.cena.get(); Av && Av->qual == dk::Cena::aviso && &Av->a == L && Av->subida.ativo) // na beira do espaço quase não há luz em volta: o sol que nasce, do lado direito dele, e o azul da Terra, de baixo, deixam ver os dois rostos
		if (const float Q = FMath::SmoothStep(0.3f, 0.5f, static_cast<float>(Av->subida.altura)); Q > 0.f) { const V3 Fr(GetActorForwardVector()), Lado(GetActorRightVector()), Rosto_ = Pes + V3(0, 0, L->cfg.altura * 0.95f) + Fr * 0.4f; Efeitos->Luz(Rosto_ + Lado * 1.5f + V3(0, 0, 0.3f), V3(1.f, 0.76f, 0.54f), 5.f * Q, 6.f); Efeitos->Luz(Rosto_ - Lado * 1.4f - V3(0, 0, 0.9f), V3(0.42f, 0.62f, 1.f), 2.f * Q, 5.f); }
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const bool bLigando = L->estado == Est::transformando; if ((!bLigando && !bForma) || L->derrotado() || L->estado == Est::cine || L->jogo.cena) return;
	const FLinearColor C = DK::Cor(L->cfg.corRaio); const float t = static_cast<float>(T), Alt = L->cfg.altura; const V3 Meio = Pes + V3(0, 0, Alt * 0.55f); const V3 Solo(Pes.X, Pes.Y, Fx.Chao(Pes)); const float Longe = Pes.Z - Solo.Z;
	if (bLigando && t < R.soberRaio) { Ascensao(Pes, DtLuta); return; }
	const float F = bLigando ? 1.f : 0.3f + 0.5f * Altivo, Estouro = bLigando ? FMath::Exp(-(t - static_cast<float>(R.soberRaio)) * 1.6f) : 0.f;
	for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; const float Dist = D.Size(); if (Dist > 1.8f && FVector3f::DotProduct(D, V3(GetActorForwardVector())) > 0.f) Fx.Ponto(O + D * (0.07f / Dist), C, 0.085f * FMath::Clamp((Dist - 1.8f) / 5.f, 0.f, 1.f) * (1.f + 0.6f * Calor)); } // de longe os olhos dele continuam acesos
	Fx.Vibra(Meio, 2.3f + 1.4f * F, 0.35f * F + Estouro, false, C, 0.61f); if (Estouro > 0.01f) { const V3 Fr(GetActorForwardVector()); Fx.Luz(Meio - Fr * 1.3f + V3(0, 0, 0.6f), V3(1.f, 0.62f, 0.28f), 30.f * Estouro, 12.f); if (bLigando) Fx.Luz(Meio + Fr * 2.2f + V3(0, 0, 1.1f), V3(1.f, 0.84f, 0.70f), 12.f * Estouro, 9.f); } // o fogo do pouso contorna por trás e uma luz clara mostra o rosto; dentro do corpo ela o manchava
	if (Longe < 5.f && !L->dashing) // o chão sente que ele está ali: as pedras ficam suspensas
		Fx.Levitar(L->lado, Solo, (L->raio && L->raio->fogo ? 1.f : 0.22f + 0.4f * Altivo + 0.4f * Estouro) * (1.f - Longe / 5.f), DtLuta);
}

void ADKLutador::AuraDoSol(float DtLuta)
{
	using dk::Est; const dk::Regras& R = L->jogo.R; const dk::Cena* C = L->jogo.cena.get(); const float t = static_cast<float>(T); float Quer = 0.f, Carga = 0.f;
	const bool bAntes = L->estado == Est::transformando && t < R.soberRaio; if (bAntes) TSol = 0.f; else TSol = FMath::Min(TSol + DtLuta, 9.f); // TSol conta a partir do pouso
	if (L->derrotado() || L->estado == Est::congelado) Quer = 0.f;
	else if (bAntes)
	{
		if (t < R.soberTroca) { Carga = FMath::SmoothStep(static_cast<float>(R.soberCarga) - 0.2f, static_cast<float>(R.soberPleno) + 0.4f, t); Quer = 0.30f * Carga; } // nasce no peito, onde as fitas do sol entram (ForcaDoSol), e se espalha com o que ele absorve
		else if (t < R.soberDesce) { Carga = FMath::Exp(-(t - static_cast<float>(R.soberTroca)) * 1.2f); Quer = 0.30f + 0.12f * Carga; }
		else Quer = 0.12f; // na queda quem brilha é o fogo
	}
	else if (bForma && TSol < 2.f) { Carga = FMath::Exp(-TSol * 1.2f); Quer = 0.24f + 0.14f * Carga; } // dois segundos depois do pouso ela some, e só outra transformação a acende de novo
	SolAgora += (Quer - SolAgora) * DK::Amort(Quer > SolAgora ? 5.f : Quer > 0.f ? 2.5f : 7.f, DtLuta); if (Quer <= 0.f && SolAgora < 0.01f) SolAgora = 0.f;
	if (SolAgora <= 0.f || (C && !C->visivel[L->lado])) return;
	const V3 Cabeca = Metros(Osso("Head")), Pe = (Metros(Osso("LeftFoot")) + Metros(Osso("RightFoot"))) * 0.5f; Efeitos->AuraSolar((Cabeca + Pe) * 0.5f, (Cabeca - Pe) * 0.5f, Relogio, SolAgora, Carga, Puxa);
}

float ADKLutador::ForcaDoSol(const V3& Peito, const V3& Sol)
{
	const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T), Abre = static_cast<float>(R.soberAbre), Olhar = static_cast<float>(R.soberOlhar), Pleno = static_cast<float>(R.soberPleno), Vira = static_cast<float>(R.soberTroca);
	const float Perto = FMath::SmoothStep(Olhar - 0.1f, Olhar + 0.3f, t) * (1.f - FMath::SmoothStep(Pleno, Pleno + 0.6f, t)); // com o rosto em close elas quase somem
	const float Forca = FMath::SmoothStep(Abre - 0.5f, Abre + 0.3f, t) * (1.f - FMath::SmoothStep(Vira - 0.5f, Vira - 0.05f, t)) * (1.f - 0.7f * Perto); if (Forca <= 0.01f) return 0.f;
	constexpr int32 N = 16, NP = 33; const V3 Plano = V3(Sol.X, Sol.Y, 0.f).GetSafeNormal(1e-4f, V3(1, 0, 0)), Lado(Plano.Y, -Plano.X, 0.f), Camera = V3(DK::Dir(L->jogo.camera));
	for (int32 k = 0; k < N; k++) // cada fita faz o caminho em pouco mais de dois segundos, na sua vez, e a próxima viagem dela sai por outro lugar
	{
		const float Vez = (t - Abre + 0.5f) / 2.3f + static_cast<float>(k) / N; const int32 Volta = FMath::FloorToInt32(Vez); if (Volta < 1 && k > 0) continue; // no começo sai uma de cada vez, e nenhuma aparece no meio do caminho
		FRandomStream Sorte_(k * 131 + Volta * 17 + 5); const float Ponta = FMath::Frac(Vez) * 1.5f, Abertura = Sorte_.FRandRange(0.5f, 1.7f), Ang = Sorte_.FRandRange(0.f, UE_TWO_PI), Gira = (k % 2 ? 1.f : -1.f) * Sorte_.FRandRange(2.5f, 3.9f), Raio_ = Sorte_.FRandRange(0.36f, 0.48f), Altura_ = Sorte_.FRandRange(-0.28f, 0.10f), Onda_ = Sorte_.FRandRange(0.f, UE_TWO_PI);
		TArray<V3> P; TArray<float> F; P.Reserve(NP); F.Reserve(NP);
		for (int32 i = 0; i < NP; i++)
		{
			const float s = static_cast<float>(i) / (NP - 1), u = FMath::Max(0.f, 1.f - s / 0.78f), Longe = Raio_ + 26.f * FMath::Pow(u, 2.8f), Solta = FMath::SmoothStep(0.4f, 5.f, Longe) * (1.f + 1.3f * FMath::Exp(-FMath::Square((Longe - 7.f) / 5.f))), Enrola = FMath::SmoothStep(0.44f, 1.f, s), A = Gira * Enrola; // sai do sol, abre um arco no caminho e fecha no peito; aí dá a volta no corpo e sobe
			const V3 Rumo = FMath::Lerp(Plano, Sol, FMath::Clamp((Longe - 0.6f) / 3.f, 0.f, 1.f)).GetSafeNormal();
			const V3 Q = Peito + (Rumo * FMath::Cos(A) + Lado * FMath::Sin(A)) * Longe + (Lado * FMath::Cos(Ang) + V3(0, 0, FMath::Sin(Ang) * 0.7f)) * (Abertura * Solta) + V3(0, 0, Altura_ * FMath::Max(0.f, 1.f - Solta) + 0.80f * Enrola * Enrola) + (Lado * FMath::Sin(s * 9.f + Onda_) + V3(0, 0, FMath::Cos(s * 7.f + Onda_))) * (0.10f * Solta);
			const float x = Ponta - s, Faixa = FMath::SmoothStep(0.f, 0.06f, x) * (1.f - FMath::SmoothStep(0.20f, 0.46f, x)); // só um trecho dela está aceso, e anda do sol para ele
			P.Add(Q); F.Add(Faixa * FMath::SmoothStep(0.f, 0.08f, s) * (1.f - FMath::SmoothStep(0.70f, 1.f, s)) * FMath::SmoothStep(0.9f, 2.2f, V3::Dist(Q, Camera)));
		}
		Efeitos->Fita(P, F, V3(1.f, 0.50f, 0.15f), V3(1.f, 0.72f, 0.36f), 0.010f, 0.38f * Forca);
	}
	return Forca;
}

void ADKLutador::Ascensao(const V3& Pes, float DtLuta)
{
	ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const FLinearColor C = DK::Cor(L->cfg.corRaio); static const FLinearColor Ouro = DK::Cor("#ffb45a"), Claro = DK::Cor("#ffe2ae"), Fogo = DK::Cor("#ff7a2a");
	const float t = static_cast<float>(T), Alt = L->cfg.altura; const V3 Meio = Pes + V3(0, 0, Alt * 0.6f), F = V3(DK::Dir(L->rumoSol));
	// luz de retrato: a principal, clara e quase sem cor, de frente e do lado oposto ao da câmera; por trás, um contraluz da cor do raio dele, que cresce com a raiva. O frio, azul, saiu: manchava a capa. As luzes de efeito não fazem sombra: nenhuma pode ficar dentro do corpo nem rente ao rosto, senão a pele mancha
	auto Retrato = [&](float Chave, float Raiva, float Longe)
	{
		const V3 Rosto_ = (Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f, S(F.Y, -F.X, 0.f); // S: a esquerda dele
		Fx.Luz(Rosto_ + F * (1.1f * Longe) - S * (0.62f * Longe) + V3(0, 0, 0.40f * Longe), V3(1.f, 0.84f, 0.72f), Chave * Longe * Longe, 7.f);
		Fx.Luz(Rosto_ - F * 0.95f + S * 0.60f + V3(0, 0, 0.30f), V3(1.f, 0.11f, 0.055f), Raiva, 7.f);
	};
	if (t < R.soberEspaco) // a raiva pesa em volta: as pedras sobem. Do sol, ainda nada
	{
		const float K = FMath::SmoothStep(0.15f, static_cast<float>(R.soberPunho), t); const V3 Solo(Pes.X, Pes.Y, Fx.Chao(Pes)); const float Longe = Pes.Z - Solo.Z;
		if (t < R.soberPunho + 0.28)
		{
			if (Longe < 3.f) Fx.Levitar(L->lado, Solo, 0.35f + 0.65f * K, DtLuta); Fx.Vibra(Meio, 2.6f + K, 0.9f * K, true, C, 0.13f);
			Retrato(5.f, (4.f + 10.f * K) * (0.94f + 0.06f * FMath::Sin(Relogio * 13.f)), t < 0.95f ? 1.f : 1.7f); return; // no corte para o corpo inteiro (FDKCamera), a principal se afasta
		}
		Retrato(3.f, 14.f, 1.7f); return;
	}
	if (t < R.soberOrbita) // a subida: as nuvens ficam para trás, depois só riscos de ar, e no fim o sol acende o peito
	{
		const float H = static_cast<float>(L->altura()), Falta = FMath::Square(1.f - (t - static_cast<float>(R.soberEspaco)) / static_cast<float>(R.soberOrbita - R.soberEspaco)), Nuvem = 1.f - FMath::SmoothStep(0.06f, 0.20f, H), Ar = Falta * (1.f - FMath::SmoothStep(0.25f, 0.6f, H)), Nasce = FMath::SmoothStep(0.45f, 0.75f, H);
		auto Volta = [](float De, float Ate, float Alto) { const float A = Ale(0, UE_TWO_PI), D = Ale(De, Ate); return V3(FMath::Cos(A) * D, FMath::Sin(A) * D, Alto); };
		for (int32 i = Vezes(2.6f * Nuvem, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.Alfa = 0.2f; O.Cresce = 1.5f; Fx.Poeira(Pes + Volta(1.6f, 5.f, Ale(5.f, 13.f)), V3(0, 0, -6.f), L->jogo.praca ? FLinearColor(0.16f, 0.18f, 0.22f) : FLinearColor(0.92f, 0.95f, 1.f), Ale(0.9f, 2.1f), Ale(0.25f, 0.45f), O); }
		for (int32 i = Vezes(4.f * Ar, DtLuta); i > 0; i--) { ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.16f, 0.3f); O.Larg = Ale(0.004f, 0.010f); O.G = 0.f; O.Brilho = 2.6f; Fx.Fagulha(Pes + Volta(1.3f, 4.6f, Ale(4.f, 12.f)), V3(0, 0, -45.f), FLinearColor(0.72f, 0.86f, 1.f), O); }
		// quem filma sobe pela frente dele: sem esta luz, de longe do corpo e do lado oposto ao da câmera, ele sumia no céu escuro. Ela se apaga enquanto a câmera dá a volta e o sol nasce
		const float Frente_ = 1.f - FMath::SmoothStep(static_cast<float>(R.soberEspaco) + 1.4f, static_cast<float>(R.soberOrbita) - 0.05f, t), S_ = Nasce * 0.6f;
		if (Frente_ > 0.f) Fx.Luz(Meio + F * 2.4f + V3(-F.Y, F.X, 0.f) * 1.2f + V3(0, 0, 0.7f), V3(1.f, FMath::Lerp(0.92f, 0.78f, S_), FMath::Lerp(0.88f, 0.58f, S_)), 20.f * Frente_, 8.f);
		Fx.Luz(Meio + F * 1.3f, V3(1.f, 0.62f, 0.28f), 2.5f * Nasce, 6.f); return; // e o sol, quando nasce
	}
	if (t < R.soberDesce) // em órbita: a luz sai do sol em fitas, entra pelo peito e vira a aura; no clarão, tudo volta para fora
	{
		const V3 Sol = V3(DK::Dir(L->solDaCena())).GetSafeNormal(); const float K = t < R.soberTroca ? static_cast<float>(L->cargaSolar()) : 0.f, Virou = t - static_cast<float>(R.soberTroca), Olhar = t - static_cast<float>(R.soberOlhar); const V3 Peito = Pes + V3(0, 0, Alt * 0.74f);
		const float Flui = ForcaDoSol(Peito, Sol); // as fitas chegam enquanto o sol ainda está no quadro, antes de a câmera virar para ele
		for (int32 i = Vezes(2.5f * Flui, DtLuta); i > 0; i--)
		{
			const float Vida = Ale(0.45f, 0.75f); const V3 De = Peito + Sol * Ale(6.f, 11.f) + Solto() * Ale(0.5f, 3.2f), Ate = FMath::FRand() < 0.5f ? PontoDoCorpo() : Peito + Solto() * V3(0.25f, 0.25f, 0.4f); ADKEfeitos::FFagulhaOp O; O.Vida = Vida; O.Larg = Ale(0.004f, 0.011f); O.G = 0.f; O.Brilho = 8.f; Fx.Fagulha(De, (Ate - De) / Vida, i % 4 ? Ouro : Claro, O);
		}
		if (bQueimando) // o pano que queima solta umas poucas brasas miúdas, que o sol leva para trás. Saem de onde a beirada está agora (a conta de queima.hlsl)
		{
			const float Sol_ = SolNoTraje(), Beira = (1.54f * Sol_ - 0.45f) * 2.25f; if (Sol_ > 0.24f && Sol_ < 0.98f) for (int32 i = Vezes(0.45f, DtLuta); i > 0; i--)
				for (int32 v = 0; v < 6; v++) { const V3 De = PontoDoCorpo(); if (FMath::Abs((De - Peito).Size() - Beira) > 0.16f) continue; ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.5f, 1.1f); O.Larg = Ale(0.0025f, 0.005f); O.G = 0.f; O.Brilho = 3.f; Fx.Fagulha(De + Sol * 0.12f, Sol * -Ale(0.2f, 0.7f) + Solto() * 0.35f + V3(0, 0, 0.25f), Fogo, O); break; }
		}
		if (const float Peito_ = FMath::Max(K, 0.4f * Flui); Peito_ > 0.05f) // a luz do sol no peito, respirando com ele. A ondulação do ar fica quase nada: mais do que isso, o corpo parece tremer
		{
			Fx.Vibra(Peito, 1.9f, 0.08f * K, true, Ouro, 0.13f); Fx.Luz(Peito + Sol * 1.3f, V3(1.f, 0.62f, 0.28f), 6.f * Peito_ * (0.9f + 0.1f * FMath::Sin(Relogio * 1.5f)), 6.f);
		}
		if (Olhar > 0.3f && Virou < 0.12f) // cheios de sol, os olhos só brilham, cada vez mais: nada sai deles. De perto o clarão é pequeno, para não lavar o rosto; quando a câmera recua, cresce com a distância
		{
			const float Forte = FMath::SmoothStep(0.25f, 1.1f, Olhar) * (0.94f + 0.06f * FMath::Sin(Relogio * 2.3f)); const V3 Camera = V3(DK::Dir(L->jogo.camera));
			for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = Camera - O; const float Dist = FMath::Max(D.Size(), 0.01f); Fx.Ponto(O + D * (0.05f / Dist), C, (0.028f + 0.085f * FMath::Clamp((Dist - 0.8f) / 2.4f, 0.f, 1.f)) * Forte); }
			Fx.Luz((Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f + F * 0.55f, V3(1.f, 0.30f, 0.18f), 0.7f * Forte, 3.f); // um reflexo do brilho dos olhos: vermelho puro, tingia o rosto inteiro
		}
		if (Virou > 0.f)
		{
			const float Estouro = FMath::Exp(-Virou * 2.4f); Fx.Vibra(Meio, 3.f, Estouro, false, Ouro, 0.61f); Fx.Luz(Meio - F * 1.4f + V3(0, 0, 0.6f), V3(1.f, 0.7f, 0.42f), 26.f * Estouro, 14.f);
		}
		return;
	}
	// a volta: o ar pega fogo na frente dele e fica um rabo de cometa
	const bool bIlha = t >= R.soberCai; const V3 Rumo = (bIlha ? F * 45.f - V3(0, 0, 95.f) : F * 60.f - V3(0, 0, 130.f)).GetSafeNormal(); const float K = bIlha ? 1.f : FMath::SmoothStep(static_cast<float>(R.soberDesce) + 0.12f, static_cast<float>(R.soberCai), t), Anda = bIlha ? 150.f : 580.f * (t - static_cast<float>(R.soberDesce)); const V3 Ponta = Meio + Rumo * 1.2f;
	if (K > 0.02f)
	{
		const float Treme_ = 1.f + 0.12f * FMath::Sin(Relogio * 61.f); Fx.Tiro(Ponta, Rumo, 0.85f * K * Treme_, (bIlha ? -26.f : -11.f) * K, 0.6f, true, Fogo, 0.31f); Fx.Tiro(Ponta, Rumo, 0.45f * K, (bIlha ? -15.f : -7.f) * K, 0.4f, true, Ouro, 0.77f);
		for (int32 i = Vezes(4.f * K, DtLuta); i > 0; i--) Fx.Labareda(Ponta - Rumo * Ale(0.4f, 1.f + Anda * FMath::Min(DtLuta, 0.05f)), Ale(0.5f, 1.f), Rumo * (Anda * 0.25f), 1, Fogo, bIlha); // o fogo nasce ao longo do que ele andou no quadro, e não em montes
		for (int32 i = Vezes(3.f * K, DtLuta); i > 0; i--) { ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.3f, 0.9f); O.Larg = Ale(0.01f, 0.03f); O.G = bIlha ? 6.f : 0.f; O.Brilho = 11.f; Fx.Fagulha(Ponta - Rumo * Ale(0.f, 2.f), Rumo * (Anda * Ale(0.3f, 0.6f)) + Solto() * 9.f, i % 3 ? Fogo : Claro, O); }
		Fx.Vibra(Ponta, 2.4f, 0.8f * K, false, Fogo, 0.47f); Fx.Luz(Ponta, V3(1.f, 0.5f, 0.2f), 60.f * K, bIlha ? 60.f : 14.f); Fx.Ponto(Ponta, Fogo, (bIlha ? 2.6f : 1.2f) * K);
	}
}

void ADKLutador::Queimando(float DtLuta)
{
	const float Resta = static_cast<float>(L->fogoNegro); const bool bPegou = Resta > FogoVisto + 0.05f; FogoVisto = Resta;
	const dk::Cena* Ce = L->jogo.cena.get(); const bool bOlhar = Ce && (Ce->qual == dk::Cena::olhar_ || Ce->qual == dk::Cena::tengai) && &Ce->v == L; if (!bOlhar && (Ce || L->estado == dk::Est::cine)) return; // nas cenas o fogo some, menos no Olhar Negro e no Tengai Shinsei
	static const FName Lugares[] = { "Hips", "Spine1", "Spine2", "Spine2", "Neck", "LeftArm", "RightArm", "LeftForeArm", "RightForeArm", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg" }; ADKEfeitos& Fx = *Efeitos;
	const float F = FMath::Min(1.f, Resta / 1.2f), Alt = L->cfg.altura; const V3 Pes = Metros(GetActorLocation()), Vai(DK::Dir(L->vel)), Meio = Pes + V3(0, 0, Alt * 0.55f), Olhar = (V3(DK::Dir(L->jogo.camera)) - Meio).GetSafeNormal();
	const V3 Leva = Vai * 0.55f; // o fogo acompanha o corpo e fica um pouco para trás
	for (int32 i = Vezes(0.95f * F, DtLuta); i > 0; i--) // no corpo: metade na frente, metade por trás, e o corpo aparece no meio
	{
		const V3 P = Metros(Osso(Lugares[FMath::RandHelper(UE_ARRAY_COUNT(Lugares))])); Fx.Negra(P + Solto() * 0.1f + Olhar * (FMath::RandBool() ? 0.24f : -0.2f) - V3(0, 0, 0.16f), Leva + V3(Ale(-0.25f, 0.25f), Ale(-0.25f, 0.25f), Ale(0.8f, 1.7f)), Ale(0.5f, 0.92f), Ale(0.5f, 0.85f), Ale(0.7f, 1.2f));
	}
	if (L->pos.y < L->chao() + 0.4) for (int32 i = Vezes(0.34f * F, DtLuta); i > 0; i--) // no chão em volta: por onde ele anda fica uma trilha acesa
	{
		const float A = Ale(0, UE_TWO_PI), R = Ale(0.15f, 0.95f); Fx.Negra(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.02f), V3(0, 0, Ale(0.15f, 0.4f)), Ale(0.36f, 0.75f), Ale(1.f, 1.8f));
	}
	for (int32 i = Vezes(0.1f * F, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.Cresce = 2.2f; O.Alfa = 0.4f; O.Freio = 0.6f; O.Turb = 0.6f; Fx.Poeira(Meio + V3(0, 0, Alt * 0.5f) + Solto() * 0.2f, Leva * 0.5f + V3(0, 0, Ale(1.4f, 2.4f)), FLinearColor(0.008f, 0.008f, 0.01f), Ale(0.5f, 0.9f), Ale(0.9f, 1.5f), O); } // fumaça
	for (int32 i = Vezes(0.1f * F, DtLuta); i > 0; i--) { ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.5f, 1.1f); O.Larg = 0.007f; O.G = -2.2f; O.Brilho = 5.f; Fx.Fagulha(Meio + Solto() * 0.45f, Leva + V3(Ale(-0.8f, 0.8f), Ale(-0.8f, 0.8f), Ale(1.f, 2.6f)), FLinearColor(0.9f, 0.09f, 0.02f), O); } // poucas brasas que sobem
	Fx.Luz(Meio + Olhar * 0.7f, V3(0.8f, 0.16f, 0.06f), 1.6f * F * (0.8f + 0.2f * FMath::Sin(Relogio * 23.f) * FMath::Sin(Relogio * 9.f)), 4.f);
	if (bPegou) // acende de uma vez, dos pés à cabeça, e a chama corre pelo chão
	{
		for (int32 i = 0; i < 16; i++) { const float A = i * UE_TWO_PI / 16 + Ale(-0.15f, 0.15f), R = Ale(0.35f, 0.6f); const V3 D(FMath::Cos(A), FMath::Sin(A), 0); Fx.Negra(Pes + D * R + V3(0, 0, Alt * Ale(0.f, 0.55f)), Leva + D * Ale(0.6f, 1.8f) + V3(0, 0, Ale(1.6f, 3.2f)), Ale(0.7f, 1.25f), Ale(0.45f, 0.75f), 1.4f, Ale(0.f, 0.1f)); }
		if (L->pos.y < L->chao() + 1.0) for (int32 i = 0; i < 14; i++) { const float A = Ale(0, UE_TWO_PI), R = Ale(0.8f, 2.3f); Fx.Negra(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.02f), V3(0, 0, Ale(0.2f, 0.5f)), Ale(0.4f, 0.85f), Ale(0.8f, 1.5f), 1.f, R * 0.07f); }
		Fx.Sugar(Meio, 2.2f); Fx.Pisca(Meio, FLinearColor(1.f, 0.2f, 0.08f), 16.f, 7.f, 0.25f);
	}
}

void ADKLutador::Tempestade(const V3& Pes, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const bool bLigando = L->estado == Est::transformando, bTem = L->transformado(); const dk::Cena* C = L->jogo.cena.get();
	const float t = static_cast<float>(T), Raio0 = static_cast<float>(R.transRaio), Direito = static_cast<float>(R.transOlhoD), Esquerdo = static_cast<float>(R.transOlhoE); const bool bCena = bLigando && t < Raio0;
	auto EnviarOlho = [&](float FD, float FE)
	{
		if (L->cfg.portoes) { Sangue = 0.f; if (MatGlobo) MatGlobo->SetScalarParameterValue("Brasa", PoderOlho); return; } // o Marcão do Mal grita de olho aberto, e nos portões o olho fica todo branco e aceso. Das pálpebras dele quem cuida é Expressao: fechadas só no material, o olho ficava preto
		FechaDAgora = FD; FechaEAgora = FE;
		for (UMaterialInstanceDynamic* M : { MatOlho.Get(), MatGlobo.Get() })
		{
			if (!M) continue;
			M->SetScalarParameterValue("FechaD", FD); M->SetScalarParameterValue("FechaE", FE);
			M->SetScalarParameterValue("Poder", PoderOlho);
			M->SetScalarParameterValue("Sangue", M == MatGlobo.Get() ? FMath::Clamp(FMath::Max(Sangue, DanoVisual * 0.75f + 0.15f * DorAgora), 0.f, 1.f) : Sangue);
		}
		if (bPiscaPar && (FD > 0.004f || FE > 0.004f))
		{
			if (RostoEnviado[4] != 0.f) { RostoEnviado[4] = 0.f; Malha->SetMorphTarget("Pisca", 0.f); }
			if (FMath::Abs(FD - FechaDEnviado) > 0.001f) { FechaDEnviado = FD; Malha->SetMorphTarget("PiscaD", FD); }
			if (FMath::Abs(FE - FechaEEnviado) > 0.001f) { FechaEEnviado = FE; Malha->SetMorphTarget("PiscaE", FE); }
		}
	};
	if (C && C->qual == dk::Cena::olhar_ && &C->a == L) // o Ultimate sem transformação: fecha os olhos, abre os dois juntos e eles ficam acesos até o fim
	{
		const float h = static_cast<float>(C->mostrador(Entre)), Abriu = 1.3f, Fecha = FMath::SmoothStep(0.5f, 0.85f, h) * (1.f - FMath::SmoothStep(Abriu, Abriu + 0.26f, h));
		PoderOlho = h < 0.85f ? 0.f : 1.f + (h < Abriu ? 0.f : 0.9f * FMath::Exp(-(h - Abriu) * 2.5f)) + (C->i == 2 ? 0.6f : 0.f); Sangue = FMath::Clamp((h - 1.5f) / 2.2f, 0.f, 1.f);
		EnviarOlho(Fecha, Fecha);
		if (C->i == 0) for (int32 i = Vezes(1.4f, DtLuta); i > 0; i--) // o anel de fogo negro da transformação
		{
			const float A = Ale(0, UE_TWO_PI), Rd = 0.7f + FMath::Min(2.4f, h * 5.f) * Ale(0.7f, 1.f); Fx.Negra(Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 0.02f), V3(FMath::Cos(A) * 0.6f, FMath::Sin(A) * 0.6f, Ale(1.f, 2.4f)), Ale(0.7f, 1.3f), Ale(0.4f, 0.7f), 1.2f);
		}
		return;
	}
	if (C && C->qual == dk::Cena::tengai && &C->a == L && !C->final && (C->i == dk::Cena::tOlhos || C->i == dk::Cena::tFogo)) // fecha os olhos e abre um de cada vez, com um clarão: o esquerdo, roxo, e depois o direito, vermelho. Do vermelho escorre o sangue e sai o fogo negro
	{
		constexpr float Roxo = 1.05f, Rubro_ = 1.85f; const bool bFogo = C->i == dk::Cena::tFogo; const float h = static_cast<float>(C->t) + (bFogo ? 10.f : 0.f); // as mesmas horas de ABRE_RIN e ABRE_SHA, em Cena.cpp
		auto Abre = [&](float Quando) { const float K = FMath::Clamp((h - Quando) / 0.34f, 0.f, 1.f); return 1.f - (K < 0.45f ? 0.35f * FMath::SmoothStep(0.f, 0.45f, K) : FMath::Lerp(0.35f, 1.f, FMath::SmoothStep(0.45f, 1.f, K))); }; auto Brilha = [&](float Quando) { return h < Quando ? 0.f : FMath::Exp(-(h - Quando) * 2.6f); };
		const float Fecha = FMath::SmoothStep(0.22f, 0.6f, h); PoderOlho = 1.f + 1.3f * FMath::Max(Brilha(Roxo), Brilha(Rubro_)) + (bFogo ? 0.7f + 1.1f * FMath::Exp(-FMath::Square((static_cast<float>(C->t) - 0.35f) * 5.f)) : 0.5f * FMath::SmoothStep(2.5f, 3.1f, h)); Sangue = 1.f;
		EnviarOlho(FMath::Min(Fecha, Abre(Rubro_)), FMath::Min(Fecha, Abre(Roxo))); return;
	}
	if (bCena) // de olhos fechados eles já mudaram; cada um abre na sua vez, com um clarão
	{
		auto Abre = [&](float Quando) { const float K = FMath::Clamp((t - Quando) / 0.34f, 0.f, 1.f); return 1.f - (K < 0.45f ? 0.35f * FMath::SmoothStep(0.f, 0.45f, K) : FMath::Lerp(0.35f, 1.f, FMath::SmoothStep(0.45f, 1.f, K))); }; // uma fresta e então de uma vez
		auto Pisca = [&](float Quando) { return t < Quando ? 0.f : FMath::Exp(-(t - Quando) * 3.5f); };
		const float Fecha = FMath::SmoothStep(0.05f, 0.4f, t); PoderOlho = t < 0.45f ? 0.f : 1.f + 0.9f * FMath::Max(Pisca(Direito), Pisca(Esquerdo)) + 0.5f * FMath::SmoothStep(static_cast<float>(R.transDois), Raio0, t);
		Sangue = FMath::Clamp((t - 0.9f) / 3.6f, 0.f, 1.f); EnviarOlho(FMath::Min(Fecha, Abre(Direito)), FMath::Min(Fecha, Abre(Esquerdo)));
	}
	else
	{
		const float Quer = bTem ? (bLigando || L->estado == Est::negras ? 1.7f : L->estado == Est::puxar ? 1.4f : 1.f) : 0.f;
		PoderOlho += (Quer - PoderOlho) * DK::Amort(Quer > PoderOlho ? 12.f : 3.f, DtLuta); if (Quer <= 0.f && PoderOlho < 0.01f) PoderOlho = 0.f;
		Sangue = bTem ? 1.f : FMath::Max(0.f, Sangue - DtLuta * 0.7f); const float Fecha = bTem || PoderOlho <= 0.f ? 0.f : FMath::Sin(FMath::Min(PoderOlho, 1.f) * UE_PI); // acabou: fecha os olhos e abre os de sempre
		EnviarOlho(Fecha, Fecha);
	}
	if (bCena) return; // de perto, só o rosto
	if (L->estado == Est::cine || C) return; // nas cenas só os olhos continuam acesos
	static const FLinearColor Lilas = DK::Cor("#c9b3ff"), Raio = DK::Cor("#8f5cff"), Rubro = DK::Cor("#ff2338"); const float Alt = L->cfg.altura; const V3 Meio = Pes + V3(0, 0, Alt * 0.55f);
	if (PoderOlho > 0.05f) // de longe o desenho do olho some: um ponto de luz o marca, pequeno de perto para não cobrir os anéis
	{
		for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; const float Longe = D.Size(); if (Longe > 2.f) Fx.Ponto(O + D * (0.06f / Longe), L->cfg.portoes ? FLinearColor::White : l > 0 ? Rubro : Raio, 0.07f * FMath::Min(PoderOlho, 1.6f) * FMath::Clamp((Longe - 2.f) / 6.f, 0.f, 1.f)); }
	}
	if (bTem || bLigando)
	{
		const float F = 1.f;
		if (bLigando) for (int32 i = Vezes(1.4f, DtLuta); i > 0; i--) // um anel de fogo negro se abre em volta dele
		{
			const float A = Ale(0, UE_TWO_PI), Rd = 0.7f + FMath::Min(2.4f, (t - Raio0) * 5.f) * Ale(0.7f, 1.f); Fx.Negra(Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 0.02f), V3(FMath::Cos(A) * 0.6f, FMath::Sin(A) * 0.6f, Ale(1.f, 2.4f)), Ale(0.7f, 1.3f), Ale(0.4f, 0.7f), 1.2f);
		}
		if (L->estado == Est::puxar && L->soltou) // a força entre os dois: o ar e as faíscas correm para a mão
		{
			const V3 Mao = Metros(Osso("RightHand")), D = Metros(DK::Lugar(L->alvo->meio())) - Mao; const float Longe = FMath::Max(D.Size(), 0.1f); Fx.Vibra(Mao, 0.9f, 0.8f, true, Raio, 0.3f);
			for (int32 i = Vezes(L->puxando ? 3.f : 1.2f, DtLuta); i > 0; i--) { const float K = Ale(0.1f, 1.f); ADKEfeitos::FPontoOp O; O.Alfa = 0.3f; Fx.Poeira(Mao + D * K + Solto() * 0.7f * K, -D / Longe * Ale(26.f, 46.f), Lilas, Ale(0.15f, 0.4f), FMath::Min(0.3f, K * Longe / 46.f), O); }
			if (L->puxando) for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) Fx.Relampago(Mao, Mao + D, Raio, Ale(0.015f, 0.03f), 0.09f, 0.05f);
		}
		for (int32 i = Vezes(0.45f * F, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), B = A + Ale(0.8f, 2.3f), Z = Ale(0.08f, Alt); Fx.Relampago(Pes + V3(FMath::Cos(A) * 0.45f, FMath::Sin(A) * 0.45f, Z), Pes + V3(FMath::Cos(B) * 0.68f, FMath::Sin(B) * 0.68f, FMath::Clamp(Z + Ale(-0.75f, 0.75f), 0.05f, Alt + 0.25f)), i % 2 ? Lilas : Raio, Ale(0.015f, 0.032f), Ale(0.07f, 0.14f), 0.18f); }
		if (!L->noAr()) for (int32 i = Vezes(0.18f * F, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), Rd = Ale(0.7f, 1.8f); Fx.Relampago(Pes + V3(FMath::Cos(A) * 0.35f, FMath::Sin(A) * 0.35f, Ale(0.4f, 1.3f)), Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 0.02f), Raio, Ale(0.014f, 0.026f), Ale(0.08f, 0.15f), 0.19f); }
		if (!L->noAr()) Fx.Levitar(L->lado, Pes, (L->dashing ? 0.f : 0.3f) * F, DtLuta);
		if (const V3 V(DK::Dir(L->vel)); L->dashing && V.Size() > 12.f) for (int32 i = Vezes(0.7f, DtLuta); i > 0; i--) { const V3 S = Solto() * 0.35f; Fx.Relampago(Meio + S, Meio + S * 1.6f - V * Ale(0.05f, 0.11f), Raio, Ale(0.02f, 0.045f), Ale(0.12f, 0.22f), 0.09f); } // rastro
	}
}

/** o grito do Raff, de perto: quando o rosto se inunda, a luz que sai da boca clareando a pele. Os olhos em branco, o leque, a coluna e o negativo são luz na imagem (ADKModo::Berrar, berro.hlsl) */
void ADKLutador::Berro(float t, float DtLuta, const V3& Tom)
{
	ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const float E = static_cast<float>(Escala), Inunda = FMath::SmoothStep(static_cast<float>(R.lendaInunda), static_cast<float>(R.lendaLado), t), Pulso = 0.86f + 0.14f * FMath::Sin(Relogio * 39.f) * FMath::Sin(Relogio * 17.f);
	if (Inunda > 0.f) Fx.Luz(BocaMundo() + V3(Rosto()).GetSafeNormal() * 0.10f, Tom, 0.4f * Inunda * Pulso, 1.f);
}

/** o meio da boca aberta, em metros */
FVector3f ADKLutador::BocaMundo() const
{
	const FQuat Cab = Malha->GetSocketQuaternion("Head") * GiroCabeca.Inverse(); return Metros(Olho(0)) + (V3(Rosto()).GetSafeNormal() * 0.022f - V3(Cab.RotateVector(FVector(0, 0, 1))) * 0.070f) * static_cast<float>(Escala);
}

/** o Raff Lendário. Os estouros, os anéis e o que quebra vêm das regras (Lutador::despertar); aqui, o que corre sem parar de um quadro para o outro */
void ADKLutador::Furor(const V3& Pes, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const dk::Cena* const Ce = L->jogo.cena.get(); const bool bLigando = L->estado == Est::transformando; const float t = static_cast<float>(T), Alt = L->cfg.altura;
	const float Vaza = static_cast<float>(R.lendaVaza), Grito = static_cast<float>(R.lendaGrito), Coluna = static_cast<float>(R.lendaColuna), Vira = static_cast<float>(R.lendaTroca), Bate = static_cast<float>(R.lendaEstouro);
	// os olhos e o cabelo: apagados até ele erguer o rosto, no máximo no rugido, e daí em diante pulsando conforme a força que ele faz
	float Quer = 0.f; if (bLenda && !L->derrotado() && L->estado != Est::congelado)
		Quer = bLigando ? (t < Bate - 0.1f ? 0.9f : 1.3f) : E(L->estado, { Est::ki, Est::especial, Est::raio, Est::bola }) ? 1.f : E(L->estado, { Est::ataque, Est::segurando, Est::agarrando }) ? 0.6f : Ce && &Ce->a == L ? 0.8f : L->estado == Est::vitoria ? (t < 2.8f ? 1.f : 0.4f) : 0.3f;
	PoderOlho += (Quer - PoderOlho) * DK::Amort(Quer > PoderOlho ? 12.f : 3.f, DtLuta); for (UMaterialInstanceDynamic* M : { MatGlobo.Get(), MatLenda.Get() }) if (M) M->SetScalarParameterValue("Poder", PoderOlho);
	if (Ce || L->estado == Est::cine || L->derrotado() || (!bLigando && !bLenda)) return;
	const bool bVilao = !L->cfg.sombra.empty(); /* o chefão da Torre é a sombra dele: em brasa, não em verde */ const FLinearColor Claro = DK::Cor(bVilao ? "#ffc4a0" : "#d6ffb8"), Verde = DK::Cor(bVilao ? "#ff3414" : "#3dff2e"); const V3 Meio = Pes + V3(0, 0, Alt * 0.55f), Solo(Pes.X, Pes.Y, Fx.Chao(Pes)), Tom = bVilao ? V3(1.f, 0.22f, 0.08f) : V3(0.24f, 1.f, 0.18f); const float Longe = Pes.Z - Solo.Z;
	auto NoCorpo = [&](float K) { return Pes + V3(Ale(-0.45f, 0.45f), Ale(-0.45f, 0.45f), Ale(0.15f, 1.05f) * Alt) * V3(K, K, 1.f); };
	auto Descarga = [&](float Ritmo, float Alcance, float Larg) { for (int32 i = Vezes(Ritmo, DtLuta); i > 0; i--) { const V3 P = NoCorpo(1.f); const float G = Ale(0, UE_TWO_PI), D = Ale(0.4f, 1.f) * Alcance; const V3 Q = i % 2 && Longe < 2.f ? Solo + V3(FMath::Cos(G) * D, FMath::Sin(G) * D, 0.04f) : P + Solto() * (0.7f + Alcance * 0.25f); Fx.Relampago(P, Q, i % 3 ? Verde : Claro, Larg * Ale(0.6f, 1.2f), Ale(0.08f, 0.14f), 0.17f); } };
	auto Sobem = [&](float Ritmo, float Ate, float Pressa) { for (int32 i = Vezes(Ritmo, DtLuta); i > 0; i--) { const float G = Ale(0, UE_TWO_PI), D = Ale(0.3f, Ate); ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.4f, 1.f); O.Larg = Ale(0.008f, 0.022f); O.G = -2.f; O.Brilho = 10.f; Fx.Fagulha(Solo + V3(FMath::Cos(G) * D, FMath::Sin(G) * D, 0.05f), V3(Ale(-0.4f, 0.4f), Ale(-0.4f, 0.4f), Ale(0.5f, 1.f) * Pressa), i % 3 ? Verde : Claro, O); } }; // a energia brota do chão
	auto PontosNosOlhos = [&](float F) { for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; const float Dist = D.Size(); if (Dist > 2.f && V3::DotProduct(D, V3(GetActorForwardVector())) > 0.f) Fx.Ponto(O + D * (0.06f / Dist), Claro, 0.075f * F * FMath::Clamp((Dist - 2.f) / 6.f, 0.f, 1.f)); } }; // de longe o branco some: um ponto de luz o marca
	if (bLigando && t < Vaza) // a dor: a força pulsa lá dentro, no ritmo do coração, cada vez mais depressa
	{
		const float K = t / Vaza, Bate_ = FMath::Pow(0.5f + 0.5f * FMath::Sin(t * (5.f + 5.f * K)), 6.f); Fx.Levitar(L->lado, Solo, 0.1f + 0.4f * K, DtLuta); Fx.Vibra(Meio, 2.2f + K, 0.12f + 0.3f * K * Bate_, true, Verde, 0.21f); Fx.Luz(Meio, Tom, (1.f + 8.f * Bate_) * K, 9.f); Descarga(0.1f * K * K, 1.2f, 0.014f); return;
	}
	if (bLigando && t < Grito) // vaza: ele não consegue mais segurar
	{
		const float K = (t - Vaza) / (Grito - Vaza); Fx.Levitar(L->lado, Solo, 0.6f, DtLuta); Fx.Luz(Meio, Tom, (6.f + 6.f * K) * (0.85f + 0.15f * FMath::Sin(Relogio * 43.f)), 12.f); Fx.Vibra(Meio, 3.f + K, 0.3f + 0.2f * K, false, Verde, 0.37f); Descarga(0.16f + 0.2f * K, 2.4f + 1.6f * K, 0.02f); return;
	}
	if (bLigando && t < Vira)
	{
		// a força é luz, não faísca: de perto nada passa na frente dele; na coluna as pedras flutuam em volta
		const bool bPilar = t >= R.lendaPilar && t < R.lendaRosto, bLonge = t >= Coluna; const V3 Agua = bVilao ? Tom : V3(0.10f, 1.f, 0.85f), Atras = V3(GetActorForwardVector());
		if (bPilar) Fx.Levitar(L->lado, Solo, 0.55f, DtLuta); else if (!bLonge) Fx.LascasSomem(0.02f);
		if (!bLonge) Berro(t, DtLuta, Agua);
		if (t < R.lendaPilar || (t >= R.lendaRosto && t < R.lendaLado)) Fx.Luz(Meio - Atras * 1.1f + V3(0, 0, 0.9f), Agua, 9.f, 9.f); // por trás: contorna o cabelo e os ombros
		else if (bPilar) Fx.Luz(Solo + V3(0, 0, 0.6f) - Atras * 0.4f, Agua, 16.f, 9.f);
		else if (!bLonge) Fx.Luz(BocaMundo() + Atras * 0.9f + V3(0, 0, 0.3f), V3(0.8f, 1.f, 0.96f), 10.f, 5.f); // o corpo aceso no escuro
		else Fx.Luz(Meio, Agua, 60.f, 45.f);
		return;
	}
	if (bLigando && t < Bate) // a forma nova, já em chamas verdes
	{
		Fx.LascasSomem(0.02f); Descarga(0.05f, 1.4f, 0.012f); Fx.Luz(Meio - V3(GetActorForwardVector()) * 0.9f + V3(0, 0, 0.7f), Tom, 9.f + 2.f * FMath::Sin(Relogio * 23.f), 6.f); Fx.Luz(V3(DK::Dir(L->jogo.camera)) + V3(0, 0, 0.6f), V3(0.8f, 1.f, 0.6f), 1.6f, 3.f); Sobem(0.5f, 1.8f, 7.f); PontosNosOlhos(1.f); return;
	}
	// transformado: um raio de vez em quando pelo corpo e um resto de luz verde. Quem aparece é ele
	const float Rugido = bLigando ? FMath::Exp(-(t - Bate) * 1.3f) : 0.f, F = E(L->estado, { Est::ki, Est::raio, Est::especial, Est::bola }) ? 1.f : 0.45f;
	Descarga(0.05f * F + 0.45f * Rugido, 1.5f + 2.f * Rugido, 0.014f + 0.014f * Rugido); Fx.Luz(Meio, Tom, (1.6f + 2.2f * F) * (0.9f + 0.1f * FMath::Sin(Relogio * 31.f)) + 20.f * Rugido, 7.f + 14.f * Rugido);
	if (Rugido > 0.02f || F > 0.9f) Fx.Vibra(Meio, 2.2f + 2.f * Rugido, 0.12f + 0.7f * Rugido, false, Verde, 0.61f); if (Longe < 3.f && !L->dashing && F > 0.9f) Fx.Levitar(L->lado, Solo, 0.35f * (1.f - Longe / 3.f), DtLuta); PontosNosOlhos(0.8f + 0.5f * PoderOlho);
	if (const V3 V(DK::Dir(L->vel)); L->dashing && V.Size() > 12.f) for (int32 i = Vezes(0.25f, DtLuta); i > 0; i--) { const V3 S = Solto() * 0.45f; Fx.Relampago(Meio + S, Meio + S * 1.6f - V * Ale(0.05f, 0.12f), Verde, Ale(0.014f, 0.028f), Ale(0.12f, 0.22f), 0.09f); } // o rastro
}

/** a visão de calor na cena do Soberano: a raiva a acende, o sol a enche e ela brilha no máximo até o clarão, sem disparar */
float ADKLutador::CalorDaCena() const
{
	const dk::Regras& R = L->jogo.R; const float t = static_cast<float>(T), Olhar = static_cast<float>(R.soberOlhar);
	if (t < R.soberOrbita) return 0.9f * FMath::SmoothStep(0.25f, 1.1f, t);
	if (t < R.soberTroca) return FMath::Max(0.3f + 0.3f * static_cast<float>(L->cargaSolar()), 1.2f * FMath::SmoothStep(Olhar, Olhar + 0.62f, t) + 0.2f * FMath::SmoothStep(static_cast<float>(R.soberPleno), static_cast<float>(R.soberTroca), t));
	return t < R.soberRaio ? 1.15f : 0.8f;
}

void ADKLutador::CalorDosOlhos(float DtLuta)
{
	if (!MatPele) return;
	float Quer = 0.f; const dk::Cena* C = L->jogo.cena.get();
	if (C && C->olhos.ativo && &C->a == L) Quer = C->olhos.comp > 0 ? 1.2f : FMath::Clamp(static_cast<float>(C->olhos.larg) / 0.36f, 0.f, 1.f); // no especial os olhos vão acendendo antes do disparo
	else if (C && C->brilhoOlhos.quem == L->lado) Quer = FMath::Min(0.7f, static_cast<float>(C->brilhoOlhos.tam) * 6.f);
	else if (L->laser) Quer = L->laser->t < 0.12 ? 0.8f : 1.1f;
	else if (L->raio) Quer = L->raio->fogo || L->raio->choque ? 1.2f : 1.f - FMath::Square(1.f - FMath::Clamp(static_cast<float>(T / FMath::Max(L->jogo.R.raioCarga, 0.01)), 0.f, 1.f)); // a carga é curta: o calor sobe logo e fica à vista
	else if (L->tRajada < 0.4) Quer = 0.6f * (1.f - static_cast<float>(L->tRajada) / 0.4f); // o tiro rápido só dá um lampejo
	if (L->cfg.soberano && L->estado == dk::Est::transformando) Quer = CalorDaCena(); else if (bForma && !L->derrotado()) Quer = FMath::Max(Quer, 0.3f); // nele os olhos nunca apagam
	if (L->estado == dk::Est::congelado) Quer = 0.f;
	Calor += (Quer - Calor) * DK::Amort(Quer > Calor ? 14.f : 2.4f, DtLuta); if (Quer <= 0.f && Calor < 0.01f) Calor = 0.f; // acende depressa e esfria devagar
	MatPele->SetScalarParameterValue("Calor", Calor); if (MatGlobo) MatGlobo->SetScalarParameterValue("Calor", Calor);
}

/** o raio preso na mão esquerda: miolo branco, galhos azuis que chicoteiam para todo lado e procuram o chão */
/** as mãos que têm lugar certo no próprio corpo: o Raff segurando a cabeça antes de virar Lendário, com as palmas por fora das têmporas, e o Dedos erguendo as dele diante do rosto depois de matar */
void ADKLutador::MaosProprias()
{
	using E = FDKEsqueleto; const float t = static_cast<float>(T); float Segura = 0.f, Olha = 0.f, Qual = 0.f; const dk::Cena* C = L->jogo.cena.get();
	if (L->estado == dk::Est::transformando && L->cfg.lendario) { const float Vaza = static_cast<float>(L->jogo.R.lendaVaza); Segura = FMath::SmoothStep(0.08f, 0.32f, t) * (1.f - FMath::SmoothStep(Vaza - 0.05f, Vaza + 0.2f, t)); }
	else if (L->estado == dk::Est::cine && C && &C->a == L && C->qual == dk::Cena::pescoco)
	{
		const float s = static_cast<float>(C->t); const bool bCai = C->final ? C->i == 0 : C->i == dk::Cena::pGrito;
		if (!C->final && C->i == dk::Cena::pEstrondo) { Olha = FMath::SmoothStep(0.8f, 1.75f, s); Qual = QualMao(s); } else if (bCai) Olha = 1.f - FMath::SmoothStep(0.f, 0.36f, s); // os joelhos cedem e as mãos caem junto
	}
	if (Segura <= 0.f && Olha <= 0.f) return;
	UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!TA || !TA->bMao || !TA->Esqueleto.Valido() || !TA->Dedos.Tem()) return;
	E::FCorpo A; TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); const FQuat& Cab = A.G[E::Cabeca]; const FVector Meio = A.L[E::Cabeca]; const FVolume& Vol = VolumeDe(Pasta);
	for (int32 l = 0; l < 2; l++)
	{
		const double S = l ? 1.0 : -1.0; FVector Rumo, Dentro; FDKAlvo X; X.bMao = true; // Rumo: para onde vão os dedos; Dentro: para onde olha a palma
		if (Segura > 0.f)
		{
			Dentro = Cab.RotateVector(FVector(-S, -0.1, -0.1)).GetSafeNormal(); Rumo = Cab.RotateVector(FVector(-S * 0.1, -0.38, 0.92)); Rumo = (Rumo - Dentro * FVector::DotProduct(Rumo, Dentro)).GetSafeNormal();
			X.Punho = Meio + Cab.RotateVector(FVector(S * (Vol.Lado + 1.2), 4.0, 9.0 + 0.6 * FMath::Sin(Relogio * 5.f + l * 1.7f))) - Rumo * (TA->Dedos.Nos(l) * 0.6) - Dentro * 2.6; X.Polo = FVector(S * 0.8, 0.55, -0.6); X.Peso = Segura;
		}
		else
		{
			const FVector Olhos = Meio + Cab.RotateVector(FVector(0, 9, 8)), Vista(0, 0.72, -0.69); const double Vez = FMath::Max(0.f, l ? -Qual : Qual), Treme = 0.35 * FMath::Sin(Relogio * 33.f + l * 2.f) + 0.25 * FMath::Sin(Relogio * 21.f + l);
			Dentro = (-Vista + FVector(-S * 0.22, 0, 0)).GetSafeNormal(); Rumo = FVector(-S * (0.2 - 0.12 * Vez), 0.5, 0.84); Rumo = (Rumo - Dentro * FVector::DotProduct(Rumo, Dentro)).GetSafeNormal();
			X.Punho = Olhos + Vista * (37.0 - 3.0 * Vez) + FVector(S * (12.5 - 1.5 * Vez), 0, 2.2 * Vez + Treme) - Rumo * TA->Dedos.Nos(l); X.Polo = FVector(S * 0.5, -0.35, -0.8); X.Peso = Olha;
		}
		X.Mao = FRotationMatrix::MakeFromXZ(Rumo, Dentro).ToQuat() * FRotationMatrix::MakeFromXZ(TA->Dedos.Ponta(l), TA->Dedos.Palma(l)).ToQuat().Inverse(); TA->Alcancar(l, X);
	}
}

void ADKLutador::Chidori(float DtLuta)
{
	if (L->estado != dk::Est::chidori || !L->golpeT) { ForcaChidori = 0.f; return; }
	const dk::TrovaoE& G = *L->golpeT; const float Cheio = FMath::SmoothStep(0.12f, static_cast<float>(L->jogo.R.raioCarga), static_cast<float>(T)), Quer = G.fase == 2 ? 1.25f * FMath::Clamp(1.f - (static_cast<float>(G.t) - 0.2f) / 0.3f, 0.f, 1.f) : G.fase == 1 ? 1.f : Cheio;
	if (UDKAnim* TA = Cast<UDKAnim>(Malha->GetAnimInstance()); TA && G.fase == 0 && TA->bMao && TA->Esqueleto.Valido()) // a direita segura o pulso da esquerda
	{
		using E = FDKEsqueleto; E::FCorpo A; TA->Esqueleto.Resolver(TA->Mao, TA->Piso, A); FDKAlvo X; X.Punho = FMath::Lerp(A.L[E::MaoE], A.L[E::AnteE], 0.3) + FVector(-6, 3, 4); X.Peso = FMath::SmoothStep(0.12f, 0.3f, static_cast<float>(T)); TA->Alcancar(0, X);
	}
	ForcaChidori += (Quer - ForcaChidori) * DK::Amort(18.f, DtLuta); const float F = ForcaChidori; if (F < 0.02f) return;
	static const FLinearColor Azul = DK::Cor("#3f94ff"), Claro = DK::Cor("#bfe2ff"); const FVector Mao = Osso("LeftHand") + (Osso("LeftHand") - Osso("LeftForeArm")).GetSafeNormal() * 9.0 * Escala; const V3 P = Metros(Mao); const float Chao = static_cast<float>(L->chao()), Pulsa = Ale(0.75f, 1.15f);
	Efeitos->Ponto(P, Claro, 0.34f * F * Pulsa); Efeitos->Ponto(P, Azul, 1.05f * F * Pulsa); Efeitos->Luz(P, FVector3f(0.32f, 0.62f, 1.f), 26.f * F * Pulsa, 9.f); if (DtLuta <= 0.f) return;
	if (G.choque) if (const dk::Lutador& O = *L->alvo; O.raio) // o raio do rival bate na mão e se abre em volta dele, em línguas que passam pelos lados
	{
		const V3 Vem(DK::Dir(O.raio->dir)); V3 Lado = FVector3f::CrossProduct(Vem, V3(0, 0, 1)).GetSafeNormal(1e-6f, V3(1, 0, 0)); const V3 Sobe = FVector3f::CrossProduct(Lado, Vem); const FLinearColor Dele = DK::Cor(O.cfg.corRaio);
		for (int32 i = 0; i < 6; i++)
		{
			const float An = UE_TWO_PI * i / 6 + 0.35f * FMath::Sin(static_cast<float>(T) * 7.f + i * 2.1f), Abre = 0.75f + 0.18f * FMath::Sin(static_cast<float>(T) * 11.f + i * 1.7f); const V3 R = Lado * FMath::Cos(An) + Sobe * FMath::Sin(An);
			if (R.Z < -0.6f && P.Z - Chao < 1.8f) continue; // a de baixo entraria no chão
			Efeitos->Raio(P + R * 0.12f, (Vem + R * Abre).GetSafeNormal(), 5.f + 2.f * FMath::Sin(static_cast<float>(T) * 9.f + i), 0.15f, static_cast<float>(T), Dele, i * 0.17f, 0.f);
		}
	}
	auto Arco = [&](const V3& Ate, float Larg, float Dura) { Efeitos->Soltar(dk::Fx::Relampago, Mao, FVector(Ate) * 100.0, FMath::FRand() < 0.3f ? Claro : Azul, Larg, Dura); };
	for (int32 i = Vezes(1.5f * F, DtLuta); i > 0; i--) Arco(P + Solto().GetSafeNormal() * Ale(0.25f, 0.85f) * (0.5f + 0.6f * F), Ale(0.012f, 0.028f), Ale(0.05f, 0.09f)); // o ouriço em volta da mão
	if (P.Z - Chao < 1.6f) for (int32 i = Vezes(0.42f * F, DtLuta); i > 0; i--) // descarrega no chão
	{
		const V3 Q(P.X + Ale(-1.5f, 1.5f), P.Y + Ale(-1.5f, 1.5f), Chao + 0.03f); Arco(Q, Ale(0.018f, 0.034f), Ale(0.07f, 0.13f));
	}
	if (G.fase == 0 && Cheio < 0.95f) for (int32 i = Vezes(0.6f, DtLuta); i > 0; i--) { const V3 De = Solto().GetSafeNormal(); Efeitos->Brilho(P + De * 1.3f, De * -5.f, Azul, 0.05f, 0.24f); } // a energia corre para a mão
}

/** raio forte (I) ou laser (K segurado), conforme verRaio() de src/lutador.js. Dos olhos saem dois feixes finos que se encontram na ponta; das mãos e da espada, um só, grosso */
void ADKLutador::Raio(float DtLuta)
{
	const dk::FeixeE* R = L->laser ? L->laser.get() : L->raio.get(); if (!R) return;
	const FLinearColor Cor = DK::Cor(L->cfg.corRaio); const V3 Dir(DK::Dir(R->dir)), Meio = Metros(BocaDoRaio()); float Comp = 0.f, Larg, Tempo = R->t;
	if (L->laser) { if (R->t < 0.12) Larg = 0.35f; else { Comp = R->comp; Larg = 0.5f * FMath::Min(1.0, L->cargaL * 9 + 0.15) * R->larg; } } // afina quando está acabando
	else if (R->choque) { Comp = R->comp; Larg = 0.62f; Tempo += T; }
	else if (R->fogo) { Comp = R->comp; Larg = 0.62f * FMath::Min(1.0, R->t * 9) * FMath::Clamp((R->dur - R->t) * 6, 0.05, 1.0); }
	else
	{
		Larg = 0.05f + 0.3f * FMath::Min(1.0, T / FMath::Max(L->jogo.R.raioCarga, 0.01)); Tempo = T;
		for (int32 i = Vezes(0.7f, DtLuta); i > 0; i--)
		{
			V3 D = Solto().GetSafeNormal(); if (!L->cfg.olhos) { Efeitos->Brilho(Meio + D * 1.6f, D * -6.f, Cor, 0.16f, 0.26f); continue; }
			if (FVector3f::DotProduct(D, Dir) > 0.f) D = -D; Efeitos->Brilho(Meio + D * 1.6f, D * -6.f, Cor, 0.05f, 0.2f); // vêm de trás da cabeça e somem antes do rosto
		}
	}
	const V3 Fim = Metros(DK::Lugar(R->orig)) + Dir * FMath::Max(Comp, 1.f); const float Sorteio = L->lado * 0.37f;
	if (R->negro) // as Chamas Negras na disputa: dele não sai raio nenhum. O fogo queima só no ponto de encontro, segura o raio do rival e anda para um lado ou para o outro conforme os dois apertam
	{
		if (Comp <= 0.f || !R->choque || DtLuta <= 0.f) return;
		const float Pos = static_cast<float>(L->jogo.choque.pos), S = FMath::Clamp(((L->lado ? 1.f - Pos : Pos) - 0.12f) / 0.76f, 0.f, 1.f), F = 0.85f + 0.75f * S, Chao = static_cast<float>(L->chao()); static const FLinearColor Brasa(0.9f, 0.09f, 0.02f); const V3 P = Fim;
		for (int32 i = Vezes(2.6f + 0.8f * S, DtLuta); i > 0; i--) // a fogueira: línguas grandes que sobem e se inclinam para cima do rival
		{
			const float Tam = Ale(0.95f, 1.75f) * F; const V3 O = Solto().GetSafeNormal() * Ale(0.f, 0.75f) * F; Efeitos->Negra(P + O - V3(0, 0, Tam * 0.75f), Dir * Ale(0.4f, 2.2f) + V3(Ale(-0.4f, 0.4f), Ale(-0.4f, 0.4f), Ale(1.2f, 2.8f)), Tam, Ale(0.3f, 0.6f), Ale(0.8f, 1.3f));
		}
		if (P.Z - Chao < 3.f) for (int32 i = Vezes(0.5f, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), Rd = Ale(0.3f, 1.8f) * F; Efeitos->Negra(V3(P.X + FMath::Cos(A) * Rd, P.Y + FMath::Sin(A) * Rd, Chao + 0.02f), V3(0, 0, Ale(0.3f, 0.8f)), Ale(0.5f, 1.f), Ale(0.8f, 1.4f)); } // pinga no chão e deixa um rastro aceso por onde a disputa passou
		for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.Cresce = 2.2f; O.Alfa = 0.45f; O.Freio = 0.6f; O.Turb = 0.6f; Efeitos->Poeira(P + V3(0, 0, 1.1f * F) + Solto() * 0.4f, V3(0, 0, Ale(1.6f, 3.f)), FLinearColor(0.008f, 0.008f, 0.01f), Ale(0.9f, 1.5f), Ale(0.8f, 1.3f), O); }
		for (int32 i = Vezes(1.2f, DtLuta); i > 0; i--) { ADKEfeitos::FFagulhaOp Q; Q.Vida = Ale(0.3f, 0.8f); Q.Larg = Ale(0.01f, 0.022f); Q.G = -1.8f; Q.Brilho = 7.f; Efeitos->Fagulha(P + Solto() * 0.6f * F, Solto() * 3.5f + V3(0, 0, 1.5f), Brasa, Q); }
		Efeitos->Luz(P, V3(0.8f, 0.16f, 0.06f), 6.f + 6.f * S, 7.f); Efeitos->Entorta(P, 1.6f * F, 0.35f); return;
	}
	const bool bCanhao = R->larg > 1 && L->cfg.lendario; if (bCanhao && (R->fogo || R->choque)) Larg *= 1.6f;
	if (R->larg > 1 && Comp > 0.f && !bCanhao) FeixeSoberano(Meio, Fim, L->laser ? Larg * 0.21f : Larg * 0.8f, Tempo, DtLuta); // o mesmo feixe de sempre, cheio e muito mais grosso
	else if (L->cfg.olhos) FeixeDosOlhos(Fim, Comp, Larg, Tempo);
	else { const V3 D = Fim - Meio; Efeitos->Raio(Meio, Comp > 0 ? D : Dir, Comp > 0 ? D.Size() : 0.f, Larg, Tempo, Cor, Sorteio); }
	if (bCanhao && Comp > 0.f) // o canhão do Lendário: um raio ou outro se enrola no feixe, o ar dobra e o chão embaixo se levanta
	{
		const float Ate = FMath::Min(Comp, 40.f); const V3 Peito = Meio + Dir * 0.6f; V3 A, B; Dir.FindBestAxisVectors(A, B); const auto Volta = [&](float Z, float G, float Rd) { return Meio + Dir * Z + (A * FMath::Cos(G) + B * FMath::Sin(G)) * Rd; };
		for (int32 i = Vezes(0.25f, DtLuta); i > 0; i--) { const float Z = Ale(2.f, FMath::Max(2.1f, Ate)), G = Ale(0, UE_TWO_PI), Rd = Larg * 0.9f + 0.4f; Efeitos->Relampago(Volta(Z, G, Rd), Volta(Z + Ale(2.f, 5.f), G + Ale(1.f, 2.4f), Rd * 1.3f), i % 3 ? Cor : FLinearColor::White, Ale(0.03f, 0.06f), Ale(0.08f, 0.14f), 0.16f); }
		for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) { const V3 P = Meio + Dir * Ale(3.f, FMath::Max(3.1f, Ate)); const float Chao = Efeitos->Chao(P); if (P.Z - Chao > 4.f) continue; ADKEfeitos::FPontoOp O; O.Alfa = 0.22f; O.Cresce = 2.4f; O.Freio = 1.8f; Efeitos->Poeira(V3(P.X, P.Y, Chao + 0.1f), Solto() * 5.f + Dir * 5.f + V3(0, 0, 2.f), FLinearColor(0.30f, 0.25f, 0.19f), Ale(0.5f, 1.f), Ale(0.5f, 1.1f), O); if (i % 3 == 0) Efeitos->Pedra(V3(P.X, P.Y, Chao + 0.1f), 1, 0.8f, 7.f); }
		Efeitos->Entorta(Peito, 1.6f + Larg, 0.6f); Efeitos->Luz(Peito, V3(Cor.R, Cor.G, Cor.B), 18.f * (0.9f + 0.1f * FMath::Sin(Relogio * 47.f)), 22.f);
	}
	if (L->cfg.chamas && Comp > 0.f && !L->laser) // o dragão: o feixe é uma língua de fogo que se enrola em si mesma
	{
		const float Ate = FMath::Min(Comp, 42.f); if (Efeitos->FogoMario) Efeitos->FogoMario->Feixe(Meio, Dir, Comp, Larg, L->solar());
		Efeitos->Luz(Meio + Dir * FMath::Min(3.f, Ate * 0.5f), V3(1.f, 0.42f, 0.1f), 30.f, 20.f); Efeitos->Entorta(Meio + Dir * 1.2f, 0.9f, 0.5f);
	}
	if (R->refletiu && Comp > 0) // a percepção do rival dobra o raio para o lado
	{
		const V3 De = Metros(DK::Lugar(R->origR)); Efeitos->Raio(De, V3(DK::Dir(R->dirR)), R->compR, Larg * (L->cfg.olhos ? 0.16f : 0.9f), Tempo, Cor, Sorteio + 0.21f); if (DtLuta > 0.f) Efeitos->Brilho(De, V3::ZeroVector, FLinearColor::White, L->laser ? 0.7f : 1.8f, 0.07f);
	}
	if (L->laser && R->solo && Comp > 0) for (int32 i = Vezes(1.f / 6.f, DtLuta); i > 0; i--) Efeitos->Pedra(Fim, 1, 0.5f, 6.f);
}

/* ---------- o fogo do Mario ---------- */
void ADKLutador::Chamas(const V3& Pes, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Cena* C = L->jogo.cena.get(); const float t = static_cast<float>(T), Alt = L->cfg.altura, Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f); const bool bCine = L->estado == Est::cine, bDele = bCine && C && &C->a == L;
	if (L->furioso && !bFuriaVista) TFuria = 0.f; bFuriaVista = L->furioso; TFuria += DtLuta;
	const dk::Regras& R = L->jogo.R; const bool bSol = L->solar(), bVira = L->estado == Est::transformando;
	float Quer = L->jogo.fase == dk::Fase::luta ? 0.22f : 0.f; const float Te = Entrada(); const bool bSacou = L->estado == Est::espera && bFora && (Te >= dk::Partida::MARIO_SACA || (Te < 0.f && Chama > 0.02f)), bVivo = !L->derrotado() && (bSacou || !E(L->estado, { Est::congelado, Est::vitoria, Est::espera })); // bSacou: na entrada, a espada sai da bainha já em brasa
	if (bCine) Quer = bDele ? static_cast<float>(C->espada[L->lado].carga) : 0.12f;
	else if (!bVivo) Quer = 0.f;
	else if (bSacou) Quer = Te < 0.f ? 0.22f : Te < 2.1f ? 1.4f : 0.45f;
	else if (bVira) Quer = t < R.solErgue ? 0.f : t < R.solAcende ? 0.7f + 1.2f * FMath::SmoothStep(static_cast<float>(R.solErgue), static_cast<float>(R.solAcende), t) : 2.f; // o fogo larga a espada, entra no peito e volta por ela
	else
	{
		if (L->furioso) Quer = 0.85f + 0.12f * FMath::Sin(Relogio * 7.f); if (bSol) Quer = 1.f + 0.1f * FMath::Sin(Relogio * 5.f); if (L->tRajada < 0.3) Quer = FMath::Max(Quer, 1.f);
		if (L->estado == Est::ataque && L->golpe && L->golpe->esp) Quer = FMath::Max(Quer, L->golpe->lanca > 0 ? 1.35f : 0.95f); else if (L->estado == Est::segurando) Quer = FMath::Max(Quer, 0.6f + 0.7f * FMath::Min(1.f, t));
		else if (L->estado == Est::ki) Quer = FMath::Max(Quer, (0.55f + 0.75f * Cheio) * FMath::SmoothStep(0.1f, 0.4f, t)); else if (L->estado == Est::especial) Quer = 0.7f + FMath::Min(0.8f, t); else if (E(L->estado, { Est::raio, Est::roda, Est::mare, Est::tigre })) Quer = 1.5f;
	}
	Chama += (Quer - Chama) * DK::Amort(Quer > Chama ? 14.f : 4.f, DtLuta);
	const float Olhos = !bVivo ? 0.f : bVira ? 1.9f * FMath::SmoothStep(static_cast<float>(R.solOlhos) + 0.3f, static_cast<float>(R.solOlhos) + 0.55f, t) : bDele ? FMath::Min(2.f, Chama * 1.2f) : FMath::Max(bSol ? 1.3f : 0.f, FMath::Max(0.f, Chama - 0.35f) * 1.25f);
	if (MatEspada) MatEspada->SetScalarParameterValue("Forca", FMath::Clamp(Chama * 1.15f, 0.f, 2.f)); if (MatCapaMario) MatCapaMario->SetScalarParameterValue("Chama", FMath::Clamp(bSol ? FMath::Max(1.25f, Chama) : Chama - 0.2f, 0.f, 2.f)); if (MatMario) { if (MatGlobo) MatGlobo->SetScalarParameterValue("Olhos", Olhos); MatMario->SetScalarParameterValue("Chama", bSol ? 0.8f : FMath::Clamp(Chama - 0.45f, 0.f, 1.6f) * 0.7f); }
	ADKFogo* const Fo = Fx.FogoMario; if (!Fo || (C && !C->visivel[L->lado])) return;

	const float Pisca = 0.88f + 0.12f * FMath::Sin(Relogio * 31.f + 2.f * FMath::Sin(Relogio * 13.f)); const V3 Vai = V3(DK::Dir(L->vel)), Frente(GetActorForwardVector()); const float Forte = FMath::SmoothStep(0.3f, 1.2f, Chama); // as línguas são refeitas a cada quadro, também com a imagem parada no golpe
	const float Exposta = (ModoGuarda == FDKGuarda::Solene && TModo > 0.9f) || ModoGuarda == FDKGuarda::SaqueArmado ? FMath::Min(PontaDaLamina, Guarda.Sobra) : PontaDaLamina; // guardando, o fogo recua com a lâmina
	if (bFora && (bVivo || bDele) && Exposta > BaseDaLamina + 5.f) // a lâmina arde da base à ponta; no corte, a faixa de fogo fica no caminho dela
	{
		const V3 B = Metros(Lamina(BaseDaLamina)), P = Metros(Lamina(Exposta)); const bool bPerto = bDele && V3::Dist(P, V3(DK::Dir(L->jogo.camera))) < 1.6f; // com a câmera a um palmo, as línguas são miúdas
		if (L->estado != Est::roda) Fo->Lamina(L->lado, B, P, Vai, bRisca, Chama, DtLuta, bSol, bPerto); Fx.Luz(FMath::Lerp(B, P, 0.65f), V3(1.f, 0.42f, 0.11f), (1.2f + 9.f * Forte * Chama) * Pisca, 3.5f + 5.f * Forte);
		if (bDele && C->lamina > 0.2) Fo->Gigante(FMath::Lerp(B, P, 0.3f), P - B, static_cast<float>(FMath::Lerp(C->laminaAntes, C->lamina, L->jogo.entre)));
	}
	if (bCine ? !bDele : !bVivo) return; // na cena dele, quem manda na aura é o roteiro
	const V3 Rosto_ = (Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f, Peito = Pes + V3(0, 0, Alt * 0.74f) + Frente * 0.17f;
	if (Olhos > 0.5f && !bCine && !bVira) for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; const float Longe = D.Size(); if (Longe > 2.f && V3::DotProduct(D, Frente) > 0.f) Fx.Ponto(O + D * (0.06f / Longe), DK::Cor("#ff6a14"), 0.06f * FMath::Min(Olhos, 1.5f) * FMath::Clamp((Longe - 2.f) / 6.f, 0.f, 1.f)); } // de longe a íris some: um ponto a marca
	const bool bDePe = !E(L->estado, { Est::arremessado, Est::caido, Est::preso });
	if (bVira) // o Sol Carmesim aceso (Lutador::acenderSol conta o tempo)
	{
		const float Pulsa0 = static_cast<float>(R.solPulsa), Ergue = static_cast<float>(R.solErgue), Acende = static_cast<float>(R.solAcende);
		if (t < Pulsa0) { const V3 B = Metros(Lamina(BaseDaLamina)), P = Metros(Lamina(PontaDaLamina)); for (int32 i = 0; i < 9; i++) { const float s = i / 8.f, u = FMath::Clamp((t - 0.1f - 0.045f * (8 - i)) / 0.45f, 0.f, 1.f); if (u >= 1.f) continue; const V3 De = FMath::Lerp(B, P, s), O = FMath::Lerp(De, Peito, u * u) + V3(0, 0, 0.25f * FMath::Sin(UE_PI * u)); Fo->Lingua(O, (Peito - O) * (u > 0.f ? 1.f : 0.f) + V3(0, 0, 0.4f), 0.2f * (1.f - 0.5f * u), 0.045f, 0.3f * i); } } // o fogo da lâmina corre para o coração
		if (t < Ergue) { float Bate = 0.f; for (const float Q : { Pulsa0, Pulsa0 + 0.62f }) if (t >= Q) Bate = FMath::Max(Bate, FMath::Exp(-(t - Q) * 5.f)); const float Tem = FMath::SmoothStep(0.45f, 0.8f, t); if (t < R.solOlhos) Fo->Mancha(Peito, (0.05f + 0.1f * Bate) * Tem, 0.7f, 0.f, true); Fx.Luz(Peito + Frente * 0.35f, V3(1.f, 0.36f, 0.08f), (1.5f + 9.f * Bate) * Tem, 4.f); if (t >= R.solOlhos) Fx.Luz(Rosto_ + Frente * 0.7f - V3(0, 0, 0.3f), V3(1.f, 0.45f, 0.14f), 2.5f * FMath::SmoothStep(static_cast<float>(R.solOlhos) + 0.25f, static_cast<float>(R.solOlhos) + 0.6f, t), 4.f); }
		else if (t < Acende) // duas faixas de fogo sobem em volta dele, abertas o bastante para se ver o corpo
		{
			const float s = (t - Ergue) / (Acende - Ergue), Sobe = 0.2f + 2.6f * FMath::SmoothStep(0.f, 0.9f, s); constexpr int32 N = 24;
			for (int32 k = 0; k < 2; k++) { V3 Q[N]; float W[N]; for (int32 i = 0; i < N; i++) { const float u = static_cast<float>(i) / (N - 1), G = u * 7.5f - t * 6.5f + k * UE_PI, Rd = 1.25f - 0.75f * u * s; Q[i] = Pes + V3(FMath::Cos(G) * Rd, FMath::Sin(G) * Rd, 0.05f + Sobe * u); W[i] = (0.05f + 0.06f * s) * FMath::Sin(UE_PI * FMath::Min(1.f, u + 0.08f)) + 0.003f; } Fo->Tubo(MakeArrayView(Q, N), MakeArrayView(W, N), true); for (int32 i = 3; i < N - 2; i += 3) Fo->Lingua(Q[i], (Q[i] - Q[i - 1]).GetSafeNormal() * -0.4f + V3(0, 0, 1), 0.3f + 0.35f * s, 0.07f, 0.21f * i + k, true); }
			Fo->Aura(Pes, Alt, 0.3f + 0.7f * s, Relogio * 3.4f, Vai, true); Fx.Luz(Peito + Frente * 0.8f, V3(1.f, 0.42f, 0.1f), (6.f + 16.f * s) * Pisca, 14.f);
		}
		else // o sol nasce às costas e se fecha na coroa
		{
			const float a = t - Acende, Abre = 1.f - FMath::Exp(-a * 9.f), Fecha = 1.f - FMath::SmoothStep(0.65f, 1.15f, a); if (Fecha > 0.02f) Fo->Sol(Pes + V3(0, 0, 1.7f) - V3(DK::Dir(L->rumoSol)) * 3.f, 2.7f, Abre * Fecha);
			Fo->Coroa(Rosto_ - Frente * 0.42f - V3(0, 0, 0.12f), Frente, 0.56f * Escala, 1.3f * FMath::SmoothStep(0.55f, 1.f, a), Relogio * 3.f); Fo->Aura(Pes, Alt, 1.f, Relogio * 3.4f, Vai, true); Fx.Luz(Peito + Frente * 1.1f, V3(1.f, 0.45f, 0.13f), 22.f * Pisca, 18.f);
		}
		return;
	}
	if (L->estado == Est::roda) { Fo->Roda(Metros(DK::Lugar(L->meio())) + V3(DK::Dir(L->d3)) * 0.75f, V3(DK::Dir(L->d3)), static_cast<float>(L->raioRoda()), static_cast<float>(L->giroRoda), 1.f, bSol); Fx.Luz(Peito + Frente * 1.2f, V3(1.f, 0.42f, 0.1f), 18.f * Pisca, 14.f); }
	if (bSol && bDePe) Fo->Coroa(Rosto_ - Frente * 0.42f - V3(0, 0, 0.12f) - Vai * 0.008f, Frente, 0.56f * Escala, bDele ? FMath::Min(1.2f, 0.6f + 0.4f * Chama) : 0.9f, Relogio * 3.f);
	const float Junta = bDele ? AuraAgora : L->estado == Est::ki ? FMath::SmoothStep(0.16f, 0.45f, t) * (0.45f + 0.55f * Cheio) : 0.f, Arde = !bCine && bDePe ? bSol ? 0.5f : L->furioso ? 0.42f : 0.f : 0.f, F = FMath::Max(Junta, Arde);
	if (F > 0.02f)
	{
		Fo->Aura(Pes, Alt, F, Relogio * 3.4f, Vai, bSol); const V3 Meio = Pes + V3(0, 0, Alt * 0.6f); Fx.Luz(Meio, V3(1.f, 0.42f, 0.1f), (4.f + 16.f * Junta) * Pisca, 8.f + 7.f * Junta); if (Junta > 0.2f) Fx.Entorta(Meio + V3(0, 0, 0.5f), 1.5f, 0.35f * Junta); // o ar quente treme
	}
}

UAnimSequence* ADKLutador::Anim(const FString& Nome)
{
	TObjectPtr<UAnimSequence>* S = Anims.Find(Nome);
	if (!S)
	{
		UAnimSequence* Carregada = nullptr;
		if (Pasta == TEXT("/Game/Marcao_V2"))
		{
			Carregada = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/Animations/%s.%s"), *Pasta, *Nome, *Nome));
			S = &Anims.Add(Nome, Carregada); // clipes legados de vitima usam fallback procedural limpo sem erro
		}
		else
		{
			S = &Anims.Add(Nome, LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/Anim/%s.%s"), *Pasta, *Nome, *Nome)));
			if (!*S) { AnimsFaltando++; UE_LOG(LogTemp, Error, TEXT("Falta a animação %s em %s"), *Nome, *Pasta); }
		}
	}
	return *S;
}
