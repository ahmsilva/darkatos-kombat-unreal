#include "DKMedir.h"
#include "DKModo.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DynamicResolutionState.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "UnrealClient.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "UObject/UObjectIterator.h"

namespace
{
	struct FCaso { const TCHAR* Nome; int32 Nivel; float Resolucao; };
	const FCaso Casos[] = { { TEXT("Epica"), 3, 100.f }, { TEXT("Alta"), 2, 100.f }, { TEXT("Media"), 1, 100.f }, { TEXT("Media_67"), 1, 67.f }, { TEXT("Baixa"), 0, 100.f }, { TEXT("Baixa_67"), 0, 67.f } };
#if !UE_BUILD_SHIPPING
	/** no log, os modelos que estão na tela, do que tem mais triângulos para o que tem menos */
	void Pesar(UWorld* W)
	{
		TArray<TPair<int64, FString>> Lista; int64 Total = 0;
		for (TObjectIterator<UMeshComponent> It; It; ++It)
		{
			if (It->GetWorld() != W || !It->IsVisible() || !It->WasRecentlyRendered(0.2f)) continue; int64 N = 0; FString Nome;
			if (const UStaticMeshComponent* C = Cast<UStaticMeshComponent>(*It)) { if (!C->GetStaticMesh()) continue; const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C); const int32 V = I ? I->GetInstanceCount() : 1; N = int64(C->GetStaticMesh()->GetNumTriangles(0)) * V; Nome = FString::Printf(TEXT("%s x%d, %d versoes"), *C->GetStaticMesh()->GetName(), V, C->GetStaticMesh()->GetNumLODs()); }
			else if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(*It)) { const FSkeletalMeshRenderData* R = S->GetSkeletalMeshRenderData(); if (!R || !R->LODRenderData.Num()) continue; const int32 L = FMath::Clamp(S->GetPredictedLODLevel(), 0, R->LODRenderData.Num() - 1); N = R->LODRenderData[L].GetTotalFaces(); Nome = FString::Printf(TEXT("%s versao %d de %d"), S->GetSkeletalMeshAsset() ? *S->GetSkeletalMeshAsset()->GetName() : TEXT("?"), L, R->LODRenderData.Num()); }
			else Nome = It->GetClass()->GetName() + TEXT(" ") + It->GetName();
			Total += N; Lista.Add({ N, Nome + (It->CastShadow ? TEXT(", com sombra") : TEXT("")) });
		}
		Lista.Sort([](const TPair<int64, FString>& A, const TPair<int64, FString>& B) { return A.Key > B.Key; }); UE_LOG(LogTemp, Display, TEXT("PESO: %lld mil triangulos em %d modelos"), Total / 1000, Lista.Num());
		for (int32 i = 0; i < FMath::Min(Lista.Num(), 25); i++) UE_LOG(LogTemp, Display, TEXT("PESO: %6lld mil  %s"), Lista[i].Key / 1000, *Lista[i].Value);
	}
#endif
	constexpr float Assenta = 3.f, Mede = 7.f; // os primeiros segundos depois da troca não contam
}

ADKMedir::ADKMedir() { PrimaryActorTick.bCanEverTick = true; }

void ADKMedir::Aplicar()
{
	DKQualidade::Usar(Casos[Atual].Nivel, false); // a mesma qualidade que o jogador escolhe no menu
	if (Casos[Atual].Resolucao < 100.f) { Scalability::FQualityLevels N = Scalability::GetQualityLevels(); N.ResolutionQuality = Casos[Atual].Resolucao; Scalability::SetQualityLevels(N, true); DKQualidade::Adaptar(Casos[Atual].Resolucao); }
	T = 0.f; SomaGpu = SomaPontos = 0.0; Tempos.Reset();
	Modo->MudarNivel(TEXT("normal"));
	Modo->Preparar(); // cada qualidade usa efeitos diferentes: espera ficarem prontos antes de medir
}

void ADKMedir::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Modo || !Modo->Luta || !Modo->bPronto) return;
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
		Modo->Luta->travaEntrada = true;
		Atual = 0; FParse::Value(FCommandLine::Get(), TEXT("DKCaso="), Atual); Atual = FMath::Clamp(Atual, 0, static_cast<int32>(UE_ARRAY_COUNT(Casos)) - 1); Aplicar(); Relogio = Agora; return; // -DKCaso=N começa do caso N
	}
	dk::Partida& P = *Modo->Luta;
	for (dk::Lutador* L : P.l) if (P.fase == dk::Fase::luta) { L->vida = L->cfg.vida; L->ki = P.R.ki; } // luta sem fim, com raios o tempo todo
	P.tempo = 99; const dk::Comandos Pedidos = P.travado; P.travado = dk::Comandos(); P.travado.juntaApertos(Pedidos);
	static const bool bEstrago = FParse::Param(FCommandLine::Get(), TEXT("DKEstrago")); // o pior caso da Praça Sete: um carro explode a cada segundo perto da luta e os prédios apanham sem parar
	if (bEstrago && P.praca && !P.carros.empty() && FMath::Fmod(T, 1.f) < Dt)
	{
		const int32 N = FMath::FloorToInt32(T); dk::Carro& C = P.carros[N % P.carros.size()]; const double An = N * 2.4; P.porCarro(C, C.s); C.tipo = N % 6; C.pos = dk::V(P.a.pos.x + 9 * std::cos(An), C.meia().y, P.a.pos.z + 9 * std::sin(An)); P.jogarCarro(C, dk::V(3, 7, 2), C.pos + dk::V(1, 0, 0), nullptr, 1.6); P.explodirCarro(C);
		for (int32 i = 0; i < 2; i++) { const dk::V De = P.a.pos + dk::V(0, 3 + 4 * i, 0), Vai(std::cos(An + i * 1.7), 0, std::sin(An + i * 1.7)); if (const double L = P.muro.ate(De, Vai, 160, 0); L < 160) { const dk::V M = De + Vai * (L - 0.3); P.baterPredio(M, P.muro.sai(M.x, M.z), 2.0, 0.8); } }
	}
	const float Ciclo = FMath::Fmod(T, 3.5f);
	if (Ciclo < 1.8f) P.travado.socoP = FMath::Fmod(T, 0.12f) < Dt; else P.travado.raioP = Ciclo - 1.8f < Dt * 2.f;
#if !UE_BUILD_SHIPPING
	if (T < 6.f && T + Dt >= 6.f && FParse::Param(FCommandLine::Get(), TEXT("DKPerfil"))) { GEngine->Exec(GetWorld(), TEXT("ProfileGPU")); Pesar(GetWorld()); } // quanto cada etapa do quadro gasta na placa de vídeo, no log
#endif
	if (T < 2.f && T + Dt >= 2.f && FParse::Param(FCommandLine::Get(), TEXT("DKFoto"))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Medir") / Casos[Atual].Nome + TEXT(".png"), false, false);
	T += Dt;
	if (T > Assenta) { Tempos.Add((Agora - Relogio) * 1000.0); SomaGpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()); FDynamicResolutionStateInfos R; GEngine->GetDynamicResolutionCurrentStateInfos(R); SomaPontos += R.Status == EDynamicResolutionStatus::Enabled ? R.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction] * 100.0 : Casos[Atual].Resolucao; }
	if (T > Assenta && (Agora - Relogio) > 0.025) { int32 Abertos = 0; for (const auto& Q : P.predios) Abertos += !Q.foi.empty(); UE_LOG(LogTemp, Display, TEXT("MEDIR lento: %.0f ms aos %.2f s, placa %.1f ms, predios quebrados %d, golpes %d e %d"), (Agora - Relogio) * 1000.0, T, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), Abertos, int32(P.l[0]->estado), int32(P.l[1]->estado)); }
	Relogio = Agora;
	if (T < Assenta + Mede) return;
	Tempos.Sort();
	double Soma = 0.0; for (float V : Tempos) Soma += V;
	UE_LOG(LogTemp, Display, TEXT("MEDIR: %s media %.0f qps, 1%% pior %.0f qps, placa de video %.1f ms, resolucao media %.0f%%, memoria do jogo %.1f GB"), Casos[Atual].Nome,
		1000.0 * Tempos.Num() / Soma, 1000.f / Tempos[FMath::Min(Tempos.Num() - 1, Tempos.Num() * 99 / 100)], SomaGpu / Tempos.Num(), SomaPontos / Tempos.Num(), FPlatformMemory::GetStats().UsedPhysical / 1073741824.0);
	Relatorio += FString::Printf(TEXT("%-10s %4.0f quadros por segundo, nos piores momentos %4.0f\r\n"), Casos[Atual].Nome, 1000.0 * Tempos.Num() / Soma, 1000.f / Tempos[FMath::Min(Tempos.Num() - 1, Tempos.Num() * 99 / 100)]);
	if (++Atual < static_cast<int32>(UE_ARRAY_COUNT(Casos)) && !FParse::Param(FCommandLine::Get(), TEXT("DKSoUm"))) { Aplicar(); return; }
	Scalability::SetQualityLevels(Antes, true);
	const FString Pasta = FPaths::ConvertRelativePathToFull(WITH_EDITOR ? FPaths::ProjectSavedDir() : FPaths::RootDir());
	FFileHelper::SaveStringToFile(Relatorio, *(Pasta / TEXT("resultado.txt")), FFileHelper::EEncodingOptions::ForceUTF8);
	SetActorTickEnabled(false);
	FPlatformMisc::RequestExit(false);
}
