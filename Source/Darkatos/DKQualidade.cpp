#include "DKQualidade.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "PipelineStateCache.h"
#include "ShaderPipelineCache.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
	const TCHAR* Secao = TEXT("Darkatos");
	int32 Escolhido = 3;

	/** de que tamanho o jogo desenha, em porcentagem da tela. O TSR junta os quadros anteriores e completa o resto: em 2K, 77% são 1972 x 1109 pontos, quase metade do trabalho, e a imagem que chega à tela é 2560 x 1440. Em 1080p não vale a pena: há pontos de menos para ele completar */
	float Escala(int32 Nivel, int32 Altura)
	{
		static const float Em2K[] = { 62.f, 70.f, 77.f, 88.f }, EmHD[] = { 80.f, 100.f, 100.f, 100.f };
		return (Altura >= 1300 ? Em2K : EmHD)[Nivel];
	}
}

const TCHAR* DKQualidade::Nome(int32 Nivel)
{
	static const TCHAR* Nomes[] = { TEXT("baixa"), TEXT("média"), TEXT("alta"), TEXT("épica") };
	return Nomes[FMath::Clamp(Nivel, 0, 3)];
}

int32 DKQualidade::Faltam()
{
	int32 N = static_cast<int32>(PipelineStateCache::NumActivePrecacheRequests() + FShaderPipelineCache::NumPrecompilesRemaining());
#if WITH_EDITOR
	if (GShaderCompilingManager) N += GShaderCompilingManager->GetNumRemainingJobs(); // enquanto um material compila, o Unreal desenha outro, cinza, no lugar dele
#endif
	return N;
}

int32 DKQualidade::Atual() { return Escolhido; }

void DKQualidade::Usar(int32 Nivel, bool bGuardar)
{
	Escolhido = FMath::Clamp(Nivel, 0, 3);
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings();
	if (!G) return;
	G->SetOverallScalabilityLevel(Escolhido);
	G->SetResolutionScaleValueEx(Escala(Escolhido, G->GetScreenResolution().Y));
	G->ApplyNonResolutionSettings();
	if (!bGuardar) return;
	GConfig->SetInt(Secao, TEXT("Qualidade"), Escolhido, GGameUserSettingsIni);
	G->SaveSettings();
	GConfig->Flush(false, GGameUserSettingsIni);
}

void DKQualidade::Iniciar()
{
	int32 Nivel = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("DKNivel="), Nivel)) { Usar(Nivel, false); return; } // só nesta vez, para testes
	if (GConfig->GetInt(Secao, TEXT("Qualidade"), Nivel, GGameUserSettingsIni)) { Usar(Nivel, false); return; }
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings();
	if (!G) return;
	G->RunHardwareBenchmark();
	const float Placa = G->GetLastGPUBenchmarkResult(), Processador = G->GetLastCPUBenchmarkResult();
	// iluminação e reflexos são o que mais pesa: a nota do Unreal para eles decide o conjunto
	// a épica fica só para quem escolher: numa RX 7600 em 1440p ela dá 57 quadros por segundo e a alta, 88
	Nivel = FMath::Min3(G->ScalabilityQuality.GlobalIlluminationQuality, G->ScalabilityQuality.ShadowQuality, 2);
	UE_LOG(LogTemp, Display, TEXT("QUALIDADE: placa %.0f, processador %.0f, escolhi %s"), Placa, Processador, Nome(Nivel));
	Usar(Nivel, true);
}
