#include "DKTeste.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

ADKTeste::ADKTeste() { PrimaryActorTick.bCanEverTick = true; }

/** no log e em arquivo: o pacote final não tem log */
void ADKTeste::Anotar(const FString& Linha)
{
	UE_LOG(LogTemp, Display, TEXT("TESTE: %s"), *Linha);
	Relatorio += Linha + TEXT("\r\n");
	FFileHelper::SaveStringToFile(Relatorio, *(FPaths::ProjectSavedDir() / TEXT("Teste/teste.txt")), FFileHelper::EEncodingOptions::ForceUTF8);
}

void ADKTeste::Montar()
{
	ADKLutador* J = Modo->Jogador; ADKLutador* R = Modo->Rival;
	auto Aperta = [](float T, float Dt) { return FMath::Fmod(T, 0.12f) < Dt; };
	auto Perto = [J, R](float Dist, float Alt) { J->Reiniciar(FVector(-Dist * 0.5f, 0, Alt)); R->Reiniciar(FVector(Dist * 0.5f, 0, Alt)); R->Treino = EDKTreino::Parado; };

	Passos.Add({ TEXT("Guarda"), 1.5f, { 1.2f }, [=] { Perto(400.f, 0.f); }, nullptr, [=]() -> FString { return J->Estado == EDKEstado::Livre ? TEXT("") : TEXT("saiu do estado livre sozinho"); } });
	Passos.Add({ TEXT("Andar"), 1.0f, { 0.7f }, [=] { Perto(3000.f, 0.f); }, [](FDKEntrada& E, float) { E.Frente = 1.f; },
		[=, this]() -> FString { const float D = J->GetActorLocation().X - PosAntes.X; return D > 700.f && D < 1500.f ? FString() : FString::Printf(TEXT("andou %.0f cm"), D); } });
	Passos.Add({ TEXT("Combo"), 3.2f, { 0.15f, 0.5f, 0.85f, 1.25f, 1.7f, 2.1f }, [=] { Perto(400.f, 0.f); }, [=, this](FDKEntrada& E, float Dt) { E.bSoco = Aperta(T, Dt); },
		[=, this]() -> FString { return MaxSeguidos >= 5 && bArremessou && bReagiu && R->Vida < VidaAntes ? FString() : FString::Printf(TEXT("%d golpes, arremesso %d, reacao %d, vida do rival %.0f"), MaxSeguidos, bArremessou, bReagiu, R->Vida); } });
	Passos.Add({ TEXT("Chutes_No_Ar"), 2.8f, { 0.2f, 0.6f, 1.1f }, [=] { Perto(400.f, 900.f); }, [=, this](FDKEntrada& E, float Dt) { E.bChute = Aperta(T, Dt); },
		[=, this]() -> FString { return MaxSeguidos >= 4 && bArremessou ? FString() : FString::Printf(TEXT("%d golpes, arremesso %d"), MaxSeguidos, bArremessou); } });
	Passos.Add({ TEXT("Voo_Rapido"), 2.2f, { 0.5f, 0.8f, 1.1f, 1.6f }, [=] { Perto(9000.f, 0.f); J->Ki = 100.f; }, [=, this](FDKEntrada& E, float) { if (T < 0.6f) E.Sobe = 1.f; else { E.bRapido = true; E.Frente = 1.f; } },
		[=, this]() -> FString { return MaxAltura > 400.f && MaxVel > 3000.f ? FString() : FString::Printf(TEXT("altura %.0f, velocidade %.0f"), MaxAltura, MaxVel); } });
	Passos.Add({ TEXT("Raio"), 3.0f, { 0.5f, 1.1f, 1.6f, 2.3f }, [=] { Perto(2200.f, 0.f); J->Ki = 100.f; }, [=, this](FDKEntrada& E, float Dt) { E.bRaio = T <= Dt * 2.f; },
		[=, this]() -> FString { return J->Ki < 50.f && R->Vida < VidaAntes - 100.f ? FString() : FString::Printf(TEXT("ki %.0f, dano %.0f"), J->Ki, VidaAntes - R->Vida); } });
	Passos.Add({ TEXT("Defesa"), 2.0f, { 0.5f }, [=] { Perto(300.f, 0.f); R->Treino = EDKTreino::Defende; }, [=, this](FDKEntrada& E, float Dt) { E.bSoco = T > 0.2f && Aperta(T, Dt); },
		[=, this]() -> FString { const float D = VidaAntes - R->Vida; return D > 0.f && D < 40.f && !bReagiu ? FString() : FString::Printf(TEXT("dano na defesa %.0f, reagiu %d"), D, bReagiu); } });
	Passos.Add({ TEXT("Rival_Luta"), 8.0f, { 2.f, 5.f }, [=] { Perto(1200.f, 0.f); R->Treino = EDKTreino::Luta; }, nullptr,
		[=]() -> FString { return J->Vida < J->D.Lutador.Vida ? FString() : FString(TEXT("o rival nao acertou nada em 8 s")); } });
	Passos.Add({ TEXT("Nocaute"), 7.0f, { 0.6f, 3.f }, [=] { Perto(300.f, 0.f); R->Vida = 5.f; }, [=, this](FDKEntrada& E, float Dt) { E.bSoco = T < 1.f && Aperta(T, Dt); },
		[=, this]() -> FString { return bArremessou && R->Vida == R->D.Lutador.Vida ? FString() : FString::Printf(TEXT("arremesso %d, vida depois %.0f"), bArremessou, R->Vida); } });
}

void ADKTeste::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Modo || !Modo->Jogador || !Modo->Rival || !Modo->bPronto) return;
	ADKLutador* J = Modo->Jogador; ADKLutador* R = Modo->Rival;
	if (Atual < 0) // espera os shaders e as texturas aparecerem
	{
		J->bRoteiro = true;
		if ((Espera -= Dt) > 0.f) return;
		Montar();
		Anotar(FString::Printf(TEXT("preparo %.0f s, %d efeitos"), Modo->TempoPreparo, Modo->MaisFaltam));
		bSemFotos = FParse::Param(FCommandLine::Get(), TEXT("DKSemFotos"));
		Relogio = FPlatformTime::Seconds();
		FString So; // -DKPasso=Combo roda um passo so
		if (FParse::Value(FCommandLine::Get(), TEXT("DKPasso="), So)) Passos.RemoveAll([&So](const FPasso& P) { return P.Nome != So; });
	}
	else
	{
		T += Dt; Quadros++;
		const double Agora = FPlatformTime::Seconds();
		Soma += Agora - Relogio; PiorQuadro = FMath::Max(PiorQuadro, static_cast<float>(Agora - Relogio)); Relogio = Agora;
		MaxSeguidos = FMath::Max(MaxSeguidos, J->GolpesSeguidos);
		MaxAltura = FMath::Max(MaxAltura, J->GetActorLocation().Z);
		MaxVel = FMath::Max(MaxVel, J->Rapidez());
		bArremessou |= R->Estado == EDKEstado::Arremessado; bReagiu |= R->Estado == EDKEstado::Atingido;
		const FPasso& P = Passos[Atual];
		if (!bSemFotos && Foto < P.Fotos.Num() && T >= P.Fotos[Foto])
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Teste") / FString::Printf(TEXT("%d_%s_%d.png"), Atual, *P.Nome, Foto++), true, false);
		if (T < P.Dura) { FDKEntrada E; if (P.Joga) P.Joga(E, Dt); J->Roteiro = E; return; }
		const FString Erro = P.Confere();
		Falhas += !Erro.IsEmpty();
		Anotar(FString::Printf(TEXT("%s %s %s"), *P.Nome, Erro.IsEmpty() ? TEXT("ok") : TEXT("FALHOU"), *Erro));
	}
	if (++Atual >= Passos.Num())
	{
		Anotar(FString::Printf(TEXT("fim, %d falhas, %.0f quadros por segundo, pior quadro %.0f ms"), Falhas, Quadros / FMath::Max(Soma, 0.001), PiorQuadro * 1000.f));
		FPlatformMisc::RequestExit(false);
		SetActorTickEnabled(false);
		return;
	}
	T = MaxAltura = MaxVel = 0.f; Foto = MaxSeguidos = 0; bArremessou = bReagiu = false;
	Passos[Atual].Comeca();
	J->Roteiro = FDKEntrada();
	VidaAntes = R->Vida; PosAntes = J->GetActorLocation();
}
