#include "DKMedir.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"

namespace
{
	struct FCaso { const TCHAR* Nome; int32 Nivel; float Resolucao; };
	const FCaso Casos[] = { { TEXT("Epica"), 3, 100.f }, { TEXT("Alta"), 2, 100.f }, { TEXT("Media"), 1, 100.f }, { TEXT("Media_67"), 1, 67.f }, { TEXT("Baixa"), 0, 100.f }, { TEXT("Baixa_67"), 0, 67.f } };
	constexpr float Assenta = 3.f, Mede = 7.f; // os primeiros segundos depois da troca não contam
}

ADKMedir::ADKMedir() { PrimaryActorTick.bCanEverTick = true; }

void ADKMedir::Aplicar()
{
	Scalability::FQualityLevels N;
	N.SetFromSingleQualityLevel(Casos[Atual].Nivel);
	N.ResolutionQuality = Casos[Atual].Resolucao;
	Scalability::SetQualityLevels(N, true);
	T = 0.f; SomaGpu = 0.0; Tempos.Reset();
	Modo->Recomecar();
	Modo->Preparar(); // cada qualidade usa efeitos diferentes: espera ficarem prontos antes de medir
	Modo->Rival->Treino = EDKTreino::Luta;
}

void ADKMedir::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Modo || !Modo->Jogador || !Modo->bPronto) return;
	const double Agora = FPlatformTime::Seconds();
	if (Atual < 0)
	{
		GEngine->bSmoothFrameRate = false;
		Antes = Scalability::GetQualityLevels();
		FVector2D Tela(0, 0); GetWorld()->GetGameViewport()->GetViewportSize(Tela);
		FString Windows, Extra; FPlatformMisc::GetOSVersions(Windows, Extra);
		Relatorio = FString::Printf(TEXT("DARKATOS KOMBAT: desempenho neste PC\r\n\r\nPlaca de vídeo: %s\r\nProcessador: %s\r\nMemória: %d GB\r\nSistema: %s %s\r\nTela: %.0f x %.0f\r\n\r\n"),
			*GRHIAdapterName, *FPlatformMisc::GetCPUBrand().TrimStartAndEnd(), FPlatformMemory::GetPhysicalGBRam(), *Windows, *Extra, Tela.X, Tela.Y);
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) V->Set(0);
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) V->Set(0);
		Modo->Jogador->bRoteiro = true;
		Atual = 0; Aplicar(); Relogio = Agora; return;
	}
	ADKLutador* J = Modo->Jogador;
	J->Vida = J->D.Lutador.Vida; Modo->Rival->Vida = Modo->Rival->D.Lutador.Vida; J->Ki = J->D.Lutador.KiMax;
	const float Ciclo = FMath::Fmod(T, 3.5f);
	J->Roteiro = FDKEntrada();
	if (Ciclo < 1.8f) J->Roteiro.bSoco = FMath::Fmod(T, 0.12f) < Dt; else J->Roteiro.bRaio = true;
	T += Dt;
	if (T > Assenta) { Tempos.Add((Agora - Relogio) * 1000.0); SomaGpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); }
	Relogio = Agora;
	if (T < Assenta + Mede) return;
	Tempos.Sort();
	double Soma = 0.0; for (float V : Tempos) Soma += V;
	UE_LOG(LogTemp, Display, TEXT("MEDIR: %s media %.0f qps, 1%% pior %.0f qps, placa de video %.1f ms, memoria do jogo %.1f GB"), Casos[Atual].Nome,
		1000.0 * Tempos.Num() / Soma, 1000.f / Tempos[FMath::Min(Tempos.Num() - 1, Tempos.Num() * 99 / 100)], SomaGpu / Tempos.Num(), FPlatformMemory::GetStats().UsedPhysical / 1073741824.0);
	Relatorio += FString::Printf(TEXT("%-10s %4.0f quadros por segundo, nos piores momentos %4.0f\r\n"), Casos[Atual].Nome, 1000.0 * Tempos.Num() / Soma, 1000.f / Tempos[FMath::Min(Tempos.Num() - 1, Tempos.Num() * 99 / 100)]);
	if (++Atual < static_cast<int32>(UE_ARRAY_COUNT(Casos))) { Aplicar(); return; }
	Scalability::SetQualityLevels(Antes, true);
	Modo->Rival->Treino = EDKTreino::Parado;
	const FString Pasta = FPaths::ConvertRelativePathToFull(WITH_EDITOR ? FPaths::ProjectSavedDir() : FPaths::RootDir());
	FFileHelper::SaveStringToFile(Relatorio, *(Pasta / TEXT("resultado.txt")), FFileHelper::EEncodingOptions::ForceUTF8);
	SetActorTickEnabled(false);
	FPlatformMisc::RequestExit(false);
}
