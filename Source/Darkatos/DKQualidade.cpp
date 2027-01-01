#include "DKQualidade.h"
#include "DKAjustes.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "PipelineStateCache.h"
#include "RHI.h"
#include "ShaderPipelineCache.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
	const TCHAR* Secao = TEXT("Darkatos");
	int32 Escolhido = 3, AlturaVista = 0;
	int32 AlturaTela() { return FMath::Max(360, GSystemResolution.ResY); }
	void Poe(const TCHAR* Qual, int32 V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Qual)) C->Set(V, ECVF_SetByCode); }
	void Quanto(const TCHAR* Qual, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(Qual)) C->Set(V, ECVF_SetByCode); }

	/** de que tamanho o jogo desenha, em porcentagem da tela. O TSR junta os quadros anteriores e completa o resto: em 2K, 77% são 1972 x 1109 pontos, quase metade do trabalho, e a imagem que chega à tela é 2560 x 1440. Em 1080p não vale a pena: há pontos de menos para ele completar */
	float Escala(int32 Nivel, int32 Altura)
	{
		if (DKQualidade::Leve()) { static const float Linhas[] = { 576.f, 648.f, 684.f, 792.f }; return FMath::Clamp(100.f * Linhas[Nivel] / Altura, 45.f, 100.f); } // o custo não depende do tamanho da janela: o jogo desenha sempre este número de linhas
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
bool DKQualidade::Leve() { static const bool b = [] { int32 V = -1; return FParse::Value(FCommandLine::Get(), TEXT("DKLeve="), V) ? V != 0 : bool(GRHIDeviceIsIntegrated); }(); return b; }
bool DKQualidade::Espelha() { return Escolhido > (Leve() ? 2 : 0); }
bool DKQualidade::CabeloLeve() { return Escolhido == 0 || (Leve() && Escolhido < 2); }
float DKQualidade::AlcanceRosto() { return CabeloLeve() ? 550.f : Escolhido == 1 ? 850.f : 1300.f; }
void DKQualidade::Conferir()
{
	if (AlturaTela() == AlturaVista || FDKAjustes::Teste()) return; AlturaVista = AlturaTela();
	if (UGameUserSettings* G = Leve() ? UGameUserSettings::GetGameUserSettings() : nullptr) { G->SetResolutionScaleValueEx(Escala(Escolhido, AlturaVista)); G->ApplyNonResolutionSettings(); }
}

/** para segurar os 60 quadros: quando a placa não dá conta (prédios caindo, vários carros explodindo), o jogo desenha menos pontos por alguns instantes e o TSR completa; assim que alivia, volta ao Cheia, em porcentagem da tela. Na luta comum quase não desce (90 a 98% na Praça Sete, numa RX 7600 em 1080p); com vários prédios caindo juntos, vai a 60%. A épica fica de fora: quem a escolhe quer a imagem inteira. Os testes e as fotos também, para saírem sempre iguais */
void DKQualidade::Adaptar(float Cheia)
{
	const bool bLiga = !Leve() && Escolhido < 3 && (!FDKAjustes::Teste() || FParse::Param(FCommandLine::Get(), TEXT("DKMedir"))) && !FParse::Param(FCommandLine::Get(), TEXT("DKFixa"));
	Quanto(TEXT("r.DynamicRes.MaxScreenPercentage"), Cheia); Quanto(TEXT("r.DynamicRes.MinScreenPercentage"), Cheia * 0.6f);
	Quanto(TEXT("r.DynamicRes.FrameTimeBudget"), 1000.f / 60.f); Quanto(TEXT("r.DynamicRes.TargetedGPUHeadRoomPercentage"), 16.f); // a conta do Unreal não vê uns 2,3 ms de cada quadro (medido numa RX 7600): para fechar em 16,7 ms, ela precisa mirar em 14
	Poe(TEXT("r.DynamicRes.OperationMode"), bLiga ? 2 : 0);
}

void DKQualidade::Usar(int32 Nivel, bool bGuardar)
{
	Escolhido = FMath::Clamp(Nivel, 0, 3);
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings();
	if (!G) return;
	G->SetOverallScalabilityLevel(Escolhido);
	if (Leve())
	{
		/* medido numa Iris Xe com Vulkan: o Lumen custa 9 ms por quadro e ainda estoura a imagem inteira em rosa; sem ele, nenhum nível quebra */
		Scalability::FQualityLevels& Q = G->ScalabilityQuality; AlturaVista = AlturaTela();
		Q.GlobalIlluminationQuality = Q.ReflectionQuality = 0; Q.PostProcessQuality = Q.AntiAliasingQuality = FMath::Min(Escolhido, 1);
		Poe(TEXT("r.Streaming.PoolSize"), 1200); // só os planetas passam de 340 MB: com os 400 da baixa, o resto ficava borrado
		Poe(TEXT("r.AmbientOcclusionLevels"), Escolhido ? -1 : 0); Poe(TEXT("r.DepthOfFieldQuality"), Escolhido < 3 ? 0 : 1); // a lente que borra o fundo levava 2 ms
		if (!FDKAjustes::Teste()) Poe(TEXT("t.MaxFPS"), 60); // o processador e a placa dividem o mesmo calor: quadro que a tela não mostra só esquenta
	}
	else
	{
		Poe(TEXT("r.Streaming.PoolSize"), 3500); // evita que o pool padrão de 1000 MB derrube as texturas 2K ao girar a câmera para a cidade
	}
	Poe(TEXT("r.AntiAliasingMethod"), Leve() || Escolhido == 0 ? 2 : 4); // o TSR sozinho levava 16 dos 43 ms da baixa; o TAA faz o mesmo papel por uma fração
	Poe(TEXT("r.TemporalAA.Upsampling"), Leve() && Escolhido == 0 ? 0 : 1); // na baixa da placa integrada, o acabamento é feito no tamanho em que o jogo desenha e só o fim é ampliado: de 6,4 para 2,8 ms numa Iris Xe
	Poe(TEXT("r.Velocity.EnableVertexDeformation"), Leve() && Escolhido == 0 ? 0 : 2); // os prédios quebrados e as árvores não desenham de novo só para dizer para onde cada ponto foi: com vários prédios abertos eram 7 ms
	Poe(TEXT("r.SkeletalMeshLODBias"), CabeloLeve() ? 1 : 0); // na baixa e em placa integrada (baixa/média), começa no LOD1 para cortar metade do cabelo/rosto e tirar pelos subpixel
	G->SetResolutionScaleValueEx(Escala(Escolhido, Leve() ? AlturaVista : G->GetScreenResolution().Y));
	G->ApplyNonResolutionSettings();
	Adaptar(Escala(Escolhido, Leve() ? AlturaVista : G->GetScreenResolution().Y));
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
	if (Leve()) { UE_LOG(LogTemp, Display, TEXT("QUALIDADE: placa integrada, escolhi baixa")); Usar(0, true); return; } // 66 quadros por segundo numa Iris Xe em 1080p; a média dá 50 e a alta, 37
	G->RunHardwareBenchmark();
	const float Placa = G->GetLastGPUBenchmarkResult(), Processador = G->GetLastCPUBenchmarkResult();
	// iluminação e reflexos são o que mais pesa: a nota do Unreal para eles decide o conjunto
	// a épica fica só para quem escolher: numa RX 7600 em 1440p ela dá 57 quadros por segundo e a alta, 88
	Nivel = FMath::Min3(G->ScalabilityQuality.GlobalIlluminationQuality, G->ScalabilityQuality.ShadowQuality, 2);
	UE_LOG(LogTemp, Display, TEXT("QUALIDADE: placa %.0f, processador %.0f, escolhi %s"), Placa, Processador, Nome(Nivel));
	Usar(Nivel, true);
}
