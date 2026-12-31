#include "DKAjustes.h"
#include "DKPonte.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace { const TCHAR* Secao = TEXT("Darkatos"); FString Arquivo() { return FDKAjustes::Teste() ? FConfigCacheIni::NormalizeConfigIniPath(FPaths::ProjectSavedDir() / TEXT("Teste/ajustes.ini")) : GGameUserSettingsIni; } }

bool FDKAjustes::Teste() { static const bool b = FParse::Param(FCommandLine::Get(), TEXT("DKTeste")) || FParse::Param(FCommandLine::Get(), TEXT("DKMedir")) || FCString::Stristr(FCommandLine::Get(), TEXT("-DKEnsaio=")); return b; }

void FDKAjustes::Abrir()
{
	const dk::Dados* D = DK::Dados(); if (!D) return;
	const FString A = Arquivo(); if (Teste() && !GConfig->FindConfigFile(A)) GConfig->Add(A, FConfigFile()); // o Unreal não grava em arquivo que não conhece
	FString S; int32 N = 0; float F = 0.f;
	for (int32 i = 0; i < 2; i++) if (GConfig->GetString(Secao, *FString::Printf(TEXT("Lutador%d"), i + 1), S, A) && D->ficha(DK::Simples(S))) P[i] = S;
	for (int32 i = 0; i < 2; i++) if (GConfig->GetString(Secao, *FString::Printf(TEXT("Parceiro%d"), i + 1), S, A) && D->ficha(DK::Simples(S))) Par[i] = S;
	if (GConfig->GetInt(Secao, TEXT("TempoDupla"), N, A) && DKOpcao::Existe(DKOpcao::Tempo, N)) TempoDupla = N;
	if (GConfig->GetString(Secao, TEXT("Nivel"), S, A) && D->nivel(DK::Simples(S))) Nivel = S;
	if (GConfig->GetString(Secao, TEXT("NivelLuta"), S, A) && D->nivel(DK::Simples(S)) && S != TEXT("treino")) NivelLuta = S;
	static const TCHAR* V[] = { TEXT("VolGeral"), TEXT("VolEfeitos"), TEXT("VolVozes"), TEXT("VolMusica") };
	for (int32 i = 0; i < 4; i++) if (GConfig->GetFloat(Secao, V[i], F, A) && F >= 0.f && F <= 1.f) Vol[i] = F;
	if (GConfig->GetInt(Secao, TEXT("Rounds"), N, A) && DKOpcao::Existe(DKOpcao::Rounds, N)) Rounds = N;
	if (GConfig->GetInt(Secao, TEXT("Tempo"), N, A) && DKOpcao::Existe(DKOpcao::Tempo, N)) Tempo = N;
	if (GConfig->GetInt(Secao, TEXT("MotionBlur"), N, A) && N >= 0 && N <= 3) Borrao = N;
	if (GConfig->GetString(Secao, TEXT("Musica"), S, A)) Musica = S;
	if (GConfig->GetString(Secao, TEXT("Arena"), S, A) && (S == TEXT("ilha") || S == TEXT("praca"))) Arena = S;
	if (GConfig->GetString(Secao, TEXT("Esquema"), S, A)) bClassico = S == TEXT("classico");
	if (GConfig->GetInt(Secao, TEXT("TreinoKiInfinito"), N, A)) bKiInfinito = N != 0;
	if (GConfig->GetInt(Secao, TEXT("CameraLivre"), N, A)) bCamLivre = N != 0;
	if (GConfig->GetInt(Secao, TEXT("VooAutomatico"), N, A)) bVooAuto = N != 0;
	if (GConfig->GetInt(Secao, TEXT("MostrarFPS"), N, A)) bFps = N != 0;
	if (GConfig->GetString(Secao, TEXT("Torre"), S, A)) Torre = S;
}

void FDKAjustes::Guardar() const
{
	const FString A = Arquivo(); auto Poe = [&A](const TCHAR* K, const FString& V) { GConfig->SetString(Secao, K, *V, A); };
	Poe(TEXT("Lutador1"), P[0]); Poe(TEXT("Lutador2"), P[1]); Poe(TEXT("Nivel"), Nivel); Poe(TEXT("NivelLuta"), NivelLuta);
	GConfig->SetFloat(Secao, TEXT("VolGeral"), Vol[0], A); GConfig->SetFloat(Secao, TEXT("VolEfeitos"), Vol[1], A); GConfig->SetFloat(Secao, TEXT("VolVozes"), Vol[2], A); GConfig->SetFloat(Secao, TEXT("VolMusica"), Vol[3], A);
	GConfig->SetInt(Secao, TEXT("Rounds"), Rounds, A); GConfig->SetInt(Secao, TEXT("Tempo"), Tempo, A); GConfig->SetInt(Secao, TEXT("MotionBlur"), Borrao, A); GConfig->SetInt(Secao, TEXT("TreinoKiInfinito"), bKiInfinito, A); Poe(TEXT("Musica"), Musica); Poe(TEXT("Arena"), Arena); Poe(TEXT("Esquema"), bClassico ? TEXT("classico") : TEXT("padrao")); Poe(TEXT("Torre"), Torre);
	GConfig->SetInt(Secao, TEXT("CameraLivre"), bCamLivre, A); GConfig->SetInt(Secao, TEXT("VooAutomatico"), bVooAuto, A); GConfig->SetInt(Secao, TEXT("MostrarFPS"), bFps, A);
	Poe(TEXT("Parceiro1"), Par[0]); Poe(TEXT("Parceiro2"), Par[1]); GConfig->SetInt(Secao, TEXT("TempoDupla"), TempoDupla, A);
	GConfig->Flush(false, A);
}
