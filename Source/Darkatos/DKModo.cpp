#include "DKModo.h"
#include "DKLutador.h"
#include "DKMedir.h"
#include "DKQualidade.h"
#include "DKTeste.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "AssetCompilingManager.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"

ADKModo::ADKModo()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = ADKPlacar::StaticClass();
	DefaultPawnClass = nullptr;
}

void ADKModo::MontarArena()
{
	UWorld* W = GetWorld();
	ADirectionalLight* Sol = W->SpawnActor<ADirectionalLight>(FVector(0, 0, 1000), FRotator(-38.f, 35.f, 0.f));
	Sol->SetMobility(EComponentMobility::Movable);
	if (UDirectionalLightComponent* L = Cast<UDirectionalLightComponent>(Sol->GetLightComponent())) { L->SetIntensity(5.f); L->SetLightColor(FLinearColor(1.f, 0.93f, 0.8f)); L->SetAtmosphereSunLight(true); }
	W->SpawnActor<ASkyAtmosphere>();
	ASkyLight* Ceu = W->SpawnActor<ASkyLight>();
	Ceu->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	Ceu->GetLightComponent()->SetRealTimeCaptureEnabled(true);
	W->SpawnActor<AExponentialHeightFog>()->GetComponent()->SetFogDensity(0.008f);

	UStaticMesh* Plano = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	UStaticMesh* Pedra = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Chao = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Chao.M_Chao"));
	UMaterialInterface* Rocha = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Rocha.M_Rocha"));
	auto Peca = [W](UStaticMesh* M, UMaterialInterface* Mat, const FVector& Onde, const FRotator& Giro, const FVector& Escala)
	{
		AStaticMeshActor* A = W->SpawnActor<AStaticMeshActor>(Onde, Giro);
		A->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(M);
		if (Mat) A->GetStaticMeshComponent()->SetMaterial(0, Mat);
		A->SetActorScale3D(Escala);
	};
	Peca(Plano, Chao, FVector::ZeroVector, FRotator::ZeroRotator, FVector(1200.f, 1200.f, 1.f));
	FRandomStream R(77); // a arena nasce igual em toda luta
	for (int32 i = 0; i < 26; i++) // rochedos em volta, fora da área de luta
	{
		const float Ang = i / 26.f * UE_TWO_PI + R.FRandRange(-0.08f, 0.08f), Raio = R.FRandRange(9800.f, 17000.f), Alt = R.FRandRange(14.f, 42.f), Larg = R.FRandRange(9.f, 22.f);
		Peca(Pedra, Rocha, FVector(FMath::Cos(Ang) * Raio, FMath::Sin(Ang) * Raio, Alt * 45.f), FRotator(R.FRandRange(-5.f, 5.f), R.FRandRange(0.f, 360.f), R.FRandRange(-5.f, 5.f)), FVector(Larg, Larg * R.FRandRange(0.7f, 1.2f), Alt));
	}
}

void ADKModo::StartPlay()
{
	Super::StartPlay(); // depois disto, quem nasce já recebe BeginPlay na hora
	for (const TCHAR* Pasta : { TEXT("/Game/Dedos/Anim"), TEXT("/Game/Sons") })
	{
		TArray<UObject*> Achados;
		EngineUtils::FindOrLoadAssetsByPath(Pasta, Achados, EngineUtils::ATL_Regular);
		for (UObject* O : Achados) Guardados.Add(O);
	}
	DKQualidade::Iniciar();
	MontarArena();
	Jogador = GetWorld()->SpawnActor<ADKLutador>();
	Rival = GetWorld()->SpawnActor<ADKLutador>();
	Rival->bRival = true; Jogador->Alvo = Rival; Rival->Alvo = Jogador;
	Recomecar();
#if WITH_EDITOR
	FAssetCompilingManager::Get().FinishAllCompilation(); // no editor, espera animações e materiais ficarem prontos
#endif
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->Possess(Jogador); PC->SetViewTarget(Jogador); }
	Preparar();
	if (FParse::Param(FCommandLine::Get(), TEXT("DKTeste"))) GetWorld()->SpawnActor<ADKTeste>()->Modo = this;
	if (FParse::Param(FCommandLine::Get(), TEXT("DKMedir"))) GetWorld()->SpawnActor<ADKMedir>()->Modo = this;
}

void ADKModo::Recomecar()
{
	TempoFim = 0.f;
	Jogador->Reiniciar(FVector(-500.f, 0.f, 0.f));
	Rival->Reiniciar(FVector(500.f, 0.f, 0.f));
}

void ADKModo::Preparar()
{
	bPronto = false; TempoPreparo = Quieto = 0.f; MaisFaltam = 0;
	Jogador->SetActorTickEnabled(false); Rival->SetActorTickEnabled(false);
}

void ADKModo::Tick(float Dt)
{
	Super::Tick(Dt);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!Jogador || !Rival || !PC) return;
	if (!bPronto)
	{
		const float Passou = FApp::GetDeltaTime();
		TempoPreparo += Passou;
		const int32 Faltam = DKQualidade::Faltam();
		MaisFaltam = FMath::Max(MaisFaltam, Faltam);
		Quieto = Faltam > 0 ? 0.f : Quieto + Passou; // meio segundo sem pedido novo quer dizer que acabou
		if ((Quieto < 0.5f || TempoPreparo < 1.f) && TempoPreparo < 180.f) return;
		bPronto = true;
		Jogador->SetActorTickEnabled(true); Rival->SetActorTickEnabled(true);
		Recomecar();
	}
	if (PC->WasInputKeyJustPressed(EKeys::R) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left)) { Recomecar(); return; }
	if (PC->WasInputKeyJustPressed(EKeys::T) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)) Rival->Treino = static_cast<EDKTreino>((static_cast<uint8>(Rival->Treino) + 1) % static_cast<uint8>(EDKTreino::Total));
	if (PC->WasInputKeyJustPressed(EKeys::G)) { DKQualidade::Usar((DKQualidade::Atual() + 1) % 4, true); TempoAviso = 3.f; Preparar(); return; }
	if (PC->WasInputKeyJustPressed(EKeys::F)) bMostraQuadros = !bMostraQuadros;
	TempoAviso -= Dt;
	const float Real = FApp::GetDeltaTime();
	if (Real > 0.f) Quadros += (1.f / Real - Quadros) * 0.05f;
	if (Jogador->Vida <= 0.f || Rival->Vida <= 0.f) { TempoFim += Dt; if (TempoFim > 4.f) Recomecar(); }
}

void ADKPlacar::DrawHUD()
{
	Super::DrawHUD();
	const ADKModo* M = GetWorld()->GetAuthGameMode<ADKModo>();
	if (!M || !M->Jogador || !M->Rival || !Canvas) return;
	const float L = Canvas->ClipX, A = Canvas->ClipY, E = A / 1080.f, Larg = L * 0.36f;
	UFont* Letra = GEngine->GetMediumFont();
	if (!M->bPronto)
	{
		const float Feito = M->MaisFaltam > 0 ? 1.f - static_cast<float>(DKQualidade::Faltam()) / M->MaisFaltam : 1.f;
		DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 1.f), 0, 0, L, A);
		DrawText(TEXT("DARKATOS KOMBAT"), FLinearColor(1.f, 0.8f, 0.2f), L * 0.32f, A * 0.4f, Letra, 4.f * E);
		DrawText(TEXT("Preparando os efeitos visuais. Demora só na primeira vez em cada PC."), FLinearColor::White, L * 0.32f, A * 0.52f, Letra, 1.4f * E);
		DrawRect(FLinearColor(0.1f, 0.1f, 0.14f, 1.f), L * 0.32f, A * 0.57f, Larg, 10 * E);
		DrawRect(FLinearColor(1.f, 0.8f, 0.2f, 1.f), L * 0.32f, A * 0.57f, Larg * FMath::Clamp(Feito, 0.f, 1.f), 10 * E);
		return;
	}
	auto Barra = [&](float X, float Y, float Alt, float V, const FLinearColor& Cor, bool bDireita)
	{
		V = FMath::Clamp(V, 0.f, 1.f);
		DrawRect(FLinearColor(0.02f, 0.02f, 0.04f, 0.85f), X - 3 * E, Y - 3 * E, Larg + 6 * E, Alt + 6 * E);
		DrawRect(Cor, bDireita ? X + Larg * (1.f - V) : X, Y, Larg * V, Alt);
	};
	const ADKLutador* Ls[] = { M->Jogador, M->Rival };
	for (int32 i = 0; i < 2; i++)
	{
		const ADKLutador* P = Ls[i]; const float X = i ? L - Larg - 40 * E : 40 * E;
		DrawText(i ? FString(TEXT("RIVAL")) : P->D.Lutador.Nome.ToUpper(), FLinearColor::White, X, 22 * E, Letra, 1.6f * E);
		Barra(X, 62 * E, 26 * E, P->Vida / P->D.Lutador.Vida, FLinearColor(0.2f, 0.75f, 0.1f), i == 1);
		Barra(X, 100 * E, 12 * E, P->Ki / P->D.Lutador.KiMax, FLinearColor(0.1f, 0.5f, 1.f), i == 1);
	}
	if (M->Jogador->GolpesSeguidos > 1) DrawText(FString::Printf(TEXT("%d GOLPES"), M->Jogador->GolpesSeguidos), FLinearColor(1.f, 0.8f, 0.1f), 44 * E, 150 * E, Letra, 2.4f * E);
	if (M->TempoFim > 0.f) DrawText(TEXT("K.O."), FLinearColor(1.f, 0.15f, 0.1f), L * 0.45f, A * 0.35f, Letra, 6.f * E);
	if (M->TempoAviso > 0.f) DrawText(FString::Printf(TEXT("Qualidade %s"), DKQualidade::Nome(DKQualidade::Atual())), FLinearColor::White, L * 0.44f, 130 * E, Letra, 2.f * E);
	if (M->bMostraQuadros) DrawText(FString::Printf(TEXT("%.0f quadros por segundo"), M->Quadros), FLinearColor(0.6f, 1.f, 0.6f), L * 0.44f, 30 * E, Letra, 1.3f * E);
	const TCHAR* Modo[] = { TEXT("parado"), TEXT("defende"), TEXT("luta") };
	DrawText(TEXT("WASD mover   Espaço / C subir e descer   Shift voo rápido   J soco   N chute   L defesa   U carregar ki   I raio (3 barras)"), FLinearColor(1, 1, 1, 0.9f), 40 * E, A - 84 * E, Letra, 1.2f * E);
	DrawText(FString::Printf(TEXT("Do 3º golpe em diante: W + ataque joga para cima, S + ataque joga para baixo   T rival: %s   R recomeça   G qualidade   F quadros por segundo"), Modo[static_cast<uint8>(M->Rival->Treino)]), FLinearColor(1.f, 0.85f, 0.3f, 0.95f), 40 * E, A - 52 * E, Letra, 1.2f * E);
}
