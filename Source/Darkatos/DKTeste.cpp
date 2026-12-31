#include "DKTeste.h"
#include "DKArena.h"
#include "DKCena.h"
#include "DKEntrada.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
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

/** pelo mesmo caminho de uma tecla de verdade */
void ADKTeste::Aperta(const char* Codigo, bool bDesce) { Modo->Entrada->Tecla(Codigo, bDesce); }

namespace
{
	/** olha se a cor do corpo e da espada chegaram: sem material próprio o Unreal usa o xadrez cinza */
	bool Vestido(const ADKLutador* Q) { if (!Q->Malha->GetSkeletalMeshAsset()) return false; const FString N = Q->Malha->GetSkeletalMeshAsset()->GetName(); return N == TEXT("SK_") + DK::Texto(Q->L->cfg.id).Left(1).ToUpper() + DK::Texto(Q->L->cfg.id).Mid(1) || (Q->L->cfg.portoes && N == TEXT("SK_Marcao_Final")); }
}

/** golpes que só Marcão e Boris têm */
void ADKTeste::MontarNovos(TFunction<void(double, double)> Perto, TFunction<bool(const TCHAR*, dk::Est)> Viu, TFunction<float()> Tirou, TFunction<FString(bool, const FString&)> Junta)
{
	using dk::Est;
	dk::Partida* P = Modo->Luta.Get(); dk::Lutador *J = &P->a, *R = &P->b; const bool bMarcao = Grupo == 1;
	auto Dano = [=](const TCHAR* Quem) { return FString::Printf(TEXT("%s: dano %.0f "), Quem, Tirou()); };
	auto Seq = [this](const char* S, dk::Comandos& C, bool b) { if (!b) return; const int32 N = std::strlen(S); if (Tecla >= N) return; if (S[Tecla++] == 's') C.socoP = C.soco = true; else C.chuteP = C.chute = true; };

	Passos.Add({ TEXT("Vestidos"), 3.4f, { 0.8f, 3.0f }, [=] { Perto(12, 0); }, nullptr, [=, this] { return Junta(Vestido(Modo->Jogador) && Vestido(Modo->Rival) && J->estado == Est::livre, TEXT("modelo errado ou saiu do lugar")); } });
	Passos.Add({ TEXT("De_Perto"), 0.6f, { 0.4f }, [=] { Perto(2.6, 0); }, nullptr, [=] { return FString(); } });
	Passos.Add({ TEXT("Combo_S"), 2.8f, { 0.2f, 0.5f, 0.75f, 1.0f, 1.3f, 1.6f }, [=] { Perto(2.4, 0); }, [Seq](dk::Comandos& C, bool b) { Seq("sssssssssssssss", C, b); }, [=, this] { return Junta(MaxSeguidos >= 4, FString::Printf(TEXT("%d golpes, %s"), MaxSeguidos, *Vistos)); } });
	Passos.Add({ TEXT("Combo_C"), 2.8f, { 0.3f, 0.7f, 1.1f, 1.5f }, [=] { Perto(2.4, 0); }, [Seq](dk::Comandos& C, bool b) { Seq("ccccccccccccccc", C, b); }, [=, this] { return Junta(MaxSeguidos >= 3, FString::Printf(TEXT("%d golpes, %s"), MaxSeguidos, *Vistos)); } });
	Passos.Add({ TEXT("Combo_No_Ar"), 2.4f, { 0.3f, 0.7f, 1.1f }, [=] { Perto(2.4, 9); }, [Seq](dk::Comandos& C, bool b) { Seq("sssssssssssssss", C, b); }, [=, this] { return Junta(MaxSeguidos >= 3, FString::Printf(TEXT("%d golpes, %s"), MaxSeguidos, *Vistos)); } });
	Passos.Add({ TEXT("Dash_No_Chao"), 1.2f, { 0.3f, 0.6f }, [=] { Perto(60, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.dash = true; C.dashP = bPrimeiro; C.z = 1; }, [=, this] { return Junta(MaxVel > 30, FString::Printf(TEXT("velocidade %.0f m/s"), MaxVel)); } });
	if (bMarcao)
	{
		Passos.Add({ TEXT("Corrida_Ninja"), 1.5f, { 0.25f, 0.45f, 0.65f, 0.85f, 1.05f }, [=] { Perto(34, 0); }, [](dk::Comandos& C, bool) { C.z = 1; }, [=, this] { return Junta(MaxVel > 5, FString::Printf(TEXT("vel %.1f m/s"), MaxVel)); } });
	}
	Passos.Add({ TEXT("Rajadas"), 1.6f, { 0.32f, 0.6f }, [=] { Perto(14, 0); J->ki = 100; }, [](dk::Comandos& C, bool b) { C.kiP = b; }, [=] { return Junta(Tirou() > 20, Dano(TEXT("rajadas"))); } });
	if (bMarcao)
	{
		Passos.Add({ TEXT("Metralha"), 2.6f, { 0.7f, 1.2f }, [=] { Perto(14, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.kiP = bPrimeiro; C.ki = T < 2.f; }, [=, this] { return Junta(Viu(TEXT("J"), Est::metralha) && Tirou() > 40, Dano(TEXT("metralha")) + Vistos); } });
		Passos.Add({ TEXT("Agarrao"), 2.8f, { 0.12f, 0.45f, 0.75f, 1.0f, 1.25f, 1.45f }, [=] { Perto(6, 0); }, [this](dk::Comandos& C, bool) { C.esp2P = bPrimeiro; }, [=, this] { return Junta(Viu(TEXT("J"), Est::agarrando) && Viu(TEXT("R"), Est::preso) && Viu(TEXT("R"), Est::arremessado) && Tirou() > 70, Dano(TEXT("agarrao")) + Vistos); } });
	}
	else
	{
		Passos.Add({ TEXT("Bola_De_Fogo"), 2.6f, { 0.6f, 1.0f, 1.25f, 1.5f }, [=] { Perto(22, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.kiP = bPrimeiro; C.ki = T < 1.1f; }, [=, this] { return Junta(Viu(TEXT("J"), Est::bola) && Viu(TEXT("R"), Est::arremessado) && Tirou() > 50, Dano(TEXT("bola")) + Vistos); } });
		Passos.Add({ TEXT("Passo_Do_Trovao"), 2.6f, { 0.2f, 0.42f, 0.55f, 0.7f, 1.0f }, [=] { Perto(12, 0); }, [this](dk::Comandos& C, bool) { C.esp2P = bPrimeiro; }, [=, this] { return Junta(Viu(TEXT("J"), Est::trovao) && Tirou() > 70, Dano(TEXT("trovao")) + Vistos); } });
		Passos.Add({ TEXT("Estocadas"), 2.4f, { 0.2f, 0.4f, 0.6f, 0.9f, 1.2f }, [=] { Perto(2.4, 0); }, [Seq](dk::Comandos& C, bool b) { if (b && !C.z) C.z = 1; Seq("sssssssssssss", C, b); C.z = 1; }, [=, this] { return Junta(MaxSeguidos >= 3, FString::Printf(TEXT("%d golpes, %s"), MaxSeguidos, *Vistos)); } });
	}
	Passos.Add({ TEXT("Raio"), 3.2f, { 0.6f, 1.1f, 1.5f, 2.2f }, [=] { Perto(20, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.raioP = bPrimeiro; }, [=, this] { return Junta(Viu(TEXT("J"), Est::raio) && Tirou() > 100, Dano(TEXT("raio"))); } });
	Passos.Add({ TEXT("Disputa_De_Raios"), 4.0f, { 1.3f, 2.2f }, [=] { Perto(24, 0); J->ki = R->ki = 100; R->soltarRaio(); }, [this](dk::Comandos& C, bool b) { C.raioP = bPrimeiro; C.socoP = b && T > 1.f; }, [=, this] { return Junta(Vistos.Contains(TEXT("disputa")) && Tirou() > 60, Dano(TEXT("disputa")) + Vistos); } });
	MontarCenas();
	Passos.Add({ TEXT("Luta_De_Verdade"), 14.0f, { 3.f, 6.f, 9.f, 12.f }, [=, this] { Modo->Luta->op.demo = true; Modo->MudarNivel(TEXT("dificil")); }, nullptr, [=, this] { return Junta(J->stats.dano + R->stats.dano > 0 && Viu(TEXT("J"), Est::ataque) && Viu(TEXT("R"), Est::ataque), FString::Printf(TEXT("danos %.0f e %.0f, %s"), J->stats.dano, R->stats.dano, *Vistos)); } });
	Passos.Add({ TEXT("Vitoria"), 8.0f, { 3.0f, 5.0f }, [=, this] { Modo->Luta->op.demo = false; Modo->MudarNivel(TEXT("facil")); P->fase = dk::Fase::luta; Perto(1.6, 0); J->muda(Est::livre); R->muda(Est::atingido); R->atordoado = 1; R->vida = 5; }, [](dk::Comandos& C, bool b) { C.socoP = b; }, [=, this] { return Junta(Viu(TEXT("J"), Est::vitoria) && P->vit[0] == 1, FString::Printf(TEXT("vitorias %d, %s"), P->vit[0], *Vistos)); } });
}

void ADKTeste::MontarCenas()
{
	using dk::Est; dk::Partida* P = Modo->Luta.Get(); dk::Lutador *J = &P->a, *R = &P->b; const std::string Qual = J->cfg.cena;
	auto Lugar = [=](double Vida) { J->reset({ 0, 0, 1 }); R->reset({ 0, 0, -1 }); J->dir.set(0, 0, -1); R->dir.set(0, 0, 1); J->d3 = J->dir; J->guardar(); R->guardar(); R->vida = Vida; };
	auto Achou = [this] { return Vistos.Contains(TEXT("J:cine")) && Vistos.Contains(TEXT("R:cine")); };
	const bool bMata = Qual == "pescoco", bFlash = Qual == "flash"; // o do Dedos com o rival inteiro é o Último Aviso; o Sem Escolha é o do passo Final
	// pelo botão, para conferir também o disparo que leva à cena
	Passos.Add({ TEXT("Especial"), bMata ? 22.f : bFlash ? 19.f : 32.f, bMata ? TArray<float>{ 0.3f, 1.5f, 2.6f, 3.2f, 3.9f, 4.8f, 6.0f, 7.4f, 9.2f, 10.6f, 11.6f, 12.8f, 13.6f, 14.6f, 16.4f } : bFlash ? TArray<float>{ 0.3f, 1.2f, 2.6f, 4.1f, 4.75f, 5.4f, 6.2f, 7.4f, 8.2f, 9.8f } : TArray<float>{ 0.4f, 1.4f, 2.3f, 3.2f, 4.2f, 4.9f, 5.8f, 7.0f, 7.5f, 8.1f, 8.6f, 9.5f, 10.7f, 12.6f },
		[=, this] { Lugar(1000); J->pos.z = 4.5; R->pos.z = -4.5; J->guardar(); R->guardar(); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.ultP = bPrimeiro; },
		[=, this] { const bool bOk = Achou() && !P->cena && J->stats.dano > 300 && (!bMata || R->vida > 1) && J->estado == Est::livre; return bOk ? FString() : FString::Printf(TEXT("dano %.0f %s"), J->stats.dano, *Vistos); }, 1 });
	// o golpe que decide a luta troca o fim do especial pela cena final e a tela de resultado aparece por cima dela
	if (FString So; Grupo == 0 && FParse::Value(FCommandLine::Get(), TEXT("DKPasso="), So) && So.Contains(TEXT("Fim_Do_Mundo"))) // só quando pedido: a cena final do Dedos transformado. -DKFotos=15+18+24 escolhe as horas, no relógio da cena
	{
		TArray<float> Horas; FString Lista = TEXT("15.3+16.4+17.5+19+21+23+27"); FParse::Value(FCommandLine::Get(), TEXT("DKFotos="), Lista); TArray<FString> Pedacos; Lista.ParseIntoArray(Pedacos, TEXT("+")); for (const FString& X : Pedacos) Horas.Add(FCString::Atof(*X));
		Passos.Add({ TEXT("Fim_Do_Mundo"), Horas.Last() + 24.f, Horas, [=, this] { Modo->MudarNivel(TEXT("facil")); P->fase = dk::Fase::luta; Lugar(200); J->tTrans = 60; P->vit[0] = P->vitAlvo - 1; P->iniciarCena(J, R); }, nullptr, [=] { return P->cena && P->cena->final && P->cena->qual == dk::Cena::aco ? FString() : FString(TEXT("nao chegou ao Fim do Mundo")); }, 2 });
	}
	Passos.Add({ TEXT("Final"), bMata ? 34.f : bFlash ? 34.f : 40.f, bMata ? TArray<float>{ 0.5f, 1.4f, 2.4f, 3.6f, 5.0f, 6.2f, 7.6f, 8.6f, 10.0f, 12.5f, 14.5f, 17.0f, 21.0f } : bFlash ? TArray<float>{ 0.6f, 1.4f, 2.4f, 3.0f, 4.4f, 6.2f, 7.6f, 9.0f, 11.5f, 16.5f, 19.0f } : TArray<float>{ 0.5f, 1.4f, 2.6f, 3.6f, 4.3f, 5.0f, 6.4f, 8.0f, 9.5f, 12.0f, 16.5f, 19.0f },
		[=, this] { Modo->MudarNivel(TEXT("facil")); P->fase = dk::Fase::luta; Lugar(200); P->vit[0] = P->vitAlvo - 1; P->iniciarCena(J, R); }, [this, P](dk::Comandos&, bool) { if (P->cena && P->cena->final) MaxTrecho = FMath::Max<float>(MaxTrecho, P->cena->i * 10 + P->cena->cartao); },
		[=, this] { const int32 Ultimo = bMata ? 13 : 23; const bool bOk = P->fase == dk::Fase::fim && P->vencedor == J && MaxTrecho == Ultimo && P->cena; const FString S = FString::Printf(TEXT("parou em %.0f, fase %d"), MaxTrecho, static_cast<int32>(P->fase)); Modo->MudarNivel(TEXT("treino")); P->fase = dk::Fase::luta; return bOk && !P->cena ? FString() : S; }, 2 });
}

void ADKTeste::Montar()
{
	using dk::Est;
	dk::Partida* P = Modo->Luta.Get(); dk::Lutador *J = &P->a, *R = &P->b;
	// põe os dois frente a frente, a Dist metros, no meio da arena
	auto Perto = [=](double Dist, double Alt)
	{
		J->reset({ 0, Alt, Dist * 0.5 }); R->reset({ 0, Alt, -Dist * 0.5 }); J->dir.set(0, 0, -1); R->dir.set(0, 0, 1); J->guardar(); R->guardar(); J->hab = 3;
	};
	auto Viu = [this](const TCHAR* Quem, Est E) { return Vistos.Contains(FString::Printf(TEXT(" %s:%s "), Quem, UTF8_TO_TCHAR(dk::nome(E)))); };
	auto Tirou = [=] { return static_cast<float>(J->stats.dano); }; // pela vida não dá: no treino ela enche de volta
	auto Junta = [](bool bOk, const FString& Se) { return bOk ? FString() : Se; };

	if (Grupo) { MontarNovos(Perto, Viu, Tirou, Junta); return; }
	Passos.Add({ TEXT("Guarda"), 1.2f, { 1.0f }, [=] { Perto(4, 0); }, nullptr, [=] { return Junta(J->estado == Est::livre, TEXT("saiu do estado livre sozinho")); } });
	Passos.Add({ TEXT("Teclado"), 0.8f, {}, [=] { Perto(1.6, 0); }, [this](dk::Comandos&, bool) { if (Tecla == 0) { Modo->Luta->travaEntrada = false; Aperta("KeyJ", true); Tecla = 1; } else if (Tecla == 1 && T > 0.1f) { Aperta("KeyJ", false); Tecla = 2; } },
		[=, this] { return Junta(Viu(TEXT("J"), Est::ataque) && Tirou() > 10, TEXT("a tecla J não virou soco")); } });
	Passos.Add({ TEXT("Andar"), 1.0f, { 0.7f }, [=] { Perto(30, 0); }, [](dk::Comandos& C, bool) { C.z = 1; }, [=] { const double D = 15 - J->pos.z; return Junta(D > 7 && D < 15, FString::Printf(TEXT("andou %.1f m"), D)); } });
	Passos.Add({ TEXT("Andar_De_Lado"), 1.0f, { 0.7f }, [=] { Perto(12, 0); }, [](dk::Comandos& C, bool) { C.x = 1; }, [=] { return Junta(J->pos.x > 5, FString::Printf(TEXT("a direita da tela deu x = %.1f"), J->pos.x)); } });
	Passos.Add({ TEXT("Combo"), 3.0f, { 0.18f, 0.55f, 0.9f, 1.3f, 1.7f }, [=] { Perto(3, 0); }, [](dk::Comandos& C, bool b) { C.socoP = b; C.soco = b; }, [=, this] { return Junta(MaxSeguidos >= 4 && Viu(TEXT("R"), Est::arremessado) && Viu(TEXT("R"), Est::atingido), FString::Printf(TEXT("%d golpes, dano %.0f, %s"), MaxSeguidos, Tirou(), *Vistos)); } });
	Passos.Add({ TEXT("Chutes_No_Ar"), 2.4f, { 0.25f, 0.6f, 1.1f }, [=] { Perto(3, 9); }, [](dk::Comandos& C, bool b) { C.chuteP = b; C.chute = b; }, [=, this] { return Junta(MaxSeguidos >= 3 && Viu(TEXT("R"), Est::arremessado), FString::Printf(TEXT("%d golpes"), MaxSeguidos)); } });
	Passos.Add({ TEXT("Golpe_Segurado"), 2.0f, { 0.6f, 1.1f }, [=] { Perto(2, 0); }, [this](dk::Comandos& C, bool) { C.socoP = bPrimeiro; C.soco = T < 0.9f; }, [=, this] { return Junta(Viu(TEXT("J"), Est::segurando) && Viu(TEXT("R"), Est::arremessado), Vistos); } });
	Passos.Add({ TEXT("Voo_Rapido"), 2.0f, { 0.4f, 0.8f, 1.1f }, [=] { Perto(80, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { if (T < 0.6f) C.subir = true; else { C.dash = true; C.dashP = T < 0.63f; C.z = 1; } }, [=, this] { return Junta(MaxAltura > 4 && MaxVel > 35, FString::Printf(TEXT("altura %.1f m, velocidade %.0f m/s"), MaxAltura, MaxVel)); } });
	Passos.Add({ TEXT("Rajadas"), 1.6f, { 0.35f, 0.6f }, [=] { Perto(18, 0); J->ki = 100; }, [](dk::Comandos& C, bool b) { C.kiP = b; }, [=, this] { return Junta(Tirou() > 20, FString::Printf(TEXT("dano %.0f"), Tirou())); } });
	Passos.Add({ TEXT("Laser"), 2.0f, { 0.7f, 1.2f }, [=] { Perto(16, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.kiP = bPrimeiro; C.ki = T < 1.7f; }, [=, this] { return Junta(Viu(TEXT("J"), Est::laser) && Tirou() > 40, FString::Printf(TEXT("dano %.0f %s"), Tirou(), *Vistos)); } });
	Passos.Add({ TEXT("Raio"), 3.0f, { 0.5f, 1.1f, 1.6f, 2.2f }, [=] { Perto(22, 0); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.raioP = bPrimeiro; }, [=, this] { return Junta(Viu(TEXT("J"), Est::raio) && Tirou() > 100, FString::Printf(TEXT("dano %.0f"), Tirou())); } });
	Passos.Add({ TEXT("Sopro"), 2.2f, { 0.25f, 0.6f, 1.2f }, [=] { Perto(5, 0); }, [this](dk::Comandos& C, bool) { C.esp2P = bPrimeiro; }, [=, this] { return Junta(Viu(TEXT("R"), Est::congelado), Vistos); } });
	Passos.Add({ TEXT("Vinganca"), 1.6f, { 0.5f }, [=] { Perto(1.6, 0); J->muda(Est::atingido); J->atordoado = 0.5; }, [this](dk::Comandos& C, bool) { if (T > 0.2f && !Tecla) { C.vingaP = true; Tecla = 1; } }, [=, this] { return Junta(Viu(TEXT("R"), Est::arremessado), Vistos); } });
	Passos.Add({ TEXT("Disputa_De_Raios"), 4.0f, { 1.3f, 2.2f }, [=] { Perto(24, 0); J->ki = R->ki = 100; R->soltarRaio(); }, [this](dk::Comandos& C, bool b) { C.raioP = bPrimeiro; C.socoP = b && T > 1.f; }, [=, this] { return Junta(Vistos.Contains(TEXT("disputa")) && Tirou() > 60, FString::Printf(TEXT("dano %.0f %s"), Tirou(), *Vistos)); } });
	Passos.Add({ TEXT("Pedra_Quebra"), 2.4f, { 1.0f, 1.3f }, [=] { const dk::Pedra Q = P->pedras[0]; const double D = std::hypot(Q.x, Q.z); Perto(3, 0); J->pos.set(Q.x * (1 - (Q.r + 9) / D), 0, Q.z * (1 - (Q.r + 9) / D)); R->pos.set(Q.x * (1 - (Q.r + 6) / D), 0, Q.z * (1 - (Q.r + 6) / D)); J->guardar(); R->guardar(); J->ki = 100; }, [this](dk::Comandos& C, bool) { C.raioP = bPrimeiro; }, [=] { return Junta(!P->pedras[0].viva, TEXT("a pedra ficou de pé")); } });
	MontarCenas();
	Passos.Add({ TEXT("Luta_De_Verdade"), 14.0f, { 3.f, 6.f, 9.f, 12.f }, [=, this] { Modo->Luta->op.demo = true; Modo->MudarNivel(TEXT("dificil")); }, nullptr, [=, this] { const bool bOk = J->stats.dano + R->stats.dano > 0 && Viu(TEXT("J"), Est::ataque) && Viu(TEXT("R"), Est::ataque); return Junta(bOk, FString::Printf(TEXT("danos %.0f e %.0f, %s"), J->stats.dano, R->stats.dano, *Vistos)); } });
	Passos.Add({ TEXT("Nocaute_E_Round_2"), 9.0f, { 1.0f, 3.2f, 7.f }, [=, this] { Modo->Luta->op.demo = false; Modo->MudarNivel(TEXT("facil")); P->fase = dk::Fase::luta; Perto(1.6, 0); J->muda(Est::livre); R->muda(Est::atingido); R->atordoado = 1; R->vida = 5; }, [](dk::Comandos& C, bool b) { C.socoP = b; }, [=, this] { return Junta(Viu(TEXT("J"), Est::vitoria) && P->round == 2 && P->vit[0] == 1 && R->vida > 900, FString::Printf(TEXT("round %d, vitorias %d, vida %.0f, %s"), P->round, P->vit[0], R->vida, *Vistos)); } });
}

void ADKTeste::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Modo || !Modo->Luta || !Modo->bPronto) return;
	dk::Partida& P = *Modo->Luta;
	if (Atual < 0)
	{
		if (Montado != Grupo) // cada grupo joga com uma dupla
		{
			if (Montado < 0) { FParse::Value(FCommandLine::Get(), TEXT("DKGrupo="), Grupo); if (Grupo > 0 || FParse::Param(FCommandLine::Get(), TEXT("DKSoUm"))) UltimoGrupo = Grupo; }
			Montado = Grupo; static const TCHAR* Dupla[][2] = { { TEXT("dedos"), TEXT("dedos") }, { TEXT("marcao"), TEXT("boris") }, { TEXT("boris"), TEXT("marcao") }, { TEXT("dedos"), TEXT("marcao") } };
			Grupo = FMath::Clamp(Grupo, 0, 3); Modo->Luta->op.demo = false;
			FString ParCli;
			if (FParse::Value(FCommandLine::Get(), TEXT("DKPar="), ParCli))
			{
				TArray<FString> Ids; ParCli.ParseIntoArray(Ids, TEXT("+"));
				if (Ids.Num() >= 2) { Modo->Escalar(Ids[0], Ids[1]); return; }
			}
			Modo->Escalar(Dupla[Grupo][0], Dupla[Grupo][1]); return;
		}
		if ((Espera -= Dt) > 0.f) return; // espera as texturas aparecerem
		Passos.Reset(); if (Grupo == 3) MontarMenus(); else Montar();
		Anotar(FString::Printf(TEXT("preparo %.0f s, %d efeitos"), Modo->TempoPreparo, Modo->MaisFaltam));
		bSemFotos = FParse::Param(FCommandLine::Get(), TEXT("DKSemFotos"));
		Relogio = FPlatformTime::Seconds();
		FString So; // -DKPasso=Combo+Raio roda só esses
		if (FParse::Value(FCommandLine::Get(), TEXT("DKPasso="), So)) { TArray<FString> Nomes; So.ParseIntoArray(Nomes, TEXT("+")); Passos.RemoveAll([&Nomes](const FPasso& X) { return !Nomes.Contains(X.Nome); }); }
		if (Grupo == 3) { Atual = 0; if (FParse::Param(FCommandLine::Get(), TEXT("DKGravar"))) { Relogio = 0; Modo->Som->Gravar(true); } return; }
		FString NivelCli = TEXT("treino"); FParse::Value(FCommandLine::Get(), TEXT("DKNivel="), NivelCli);
		P.op.nivel = DK::Simples(NivelCli); P.op.kiInfinito = (NivelCli == TEXT("treino")); Modo->Comecar(); P.fase = dk::Fase::luta;
	}
	else if (Grupo == 3) { if (!PassoMenus(Dt)) return; if (FParse::Param(FCommandLine::Get(), TEXT("DKGravar"))) Modo->Som->Gravar(false); Atual = Passos.Num(); }
	else
	{
		T += Dt; Quadros++; Ritmo += Dt; bPrimeiro = T <= Dt * 1.5f;
		const double Agora = FPlatformTime::Seconds();
		Soma += Agora - Relogio; PiorQuadro = FMath::Max(PiorQuadro, static_cast<float>(Agora - Relogio)); Relogio = Agora;
		MaxSeguidos = FMath::Max(MaxSeguidos, P.b.comboTomado); MaxAltura = FMath::Max<float>(MaxAltura, P.a.pos.y); MaxVel = FMath::Max<float>(MaxVel, P.a.vel.tam());
		for (const dk::Lutador* L : P.l) { const FString S = FString::Printf(TEXT(" %s:%s "), L->lado ? TEXT("R") : TEXT("J"), UTF8_TO_TCHAR(dk::nome(L->estado))); if (!Vistos.Contains(S)) Vistos += S; }
		if (P.choque.ativo && !Vistos.Contains(TEXT("disputa"))) Vistos += TEXT(" disputa ");
		const FPasso& X = Passos[Atual];
		const float Hora = !X.Cena ? T : P.cena && P.cena->final == (X.Cena == 2) ? static_cast<float>(P.cena->relogio) + 0.001f : -1.f;
		if (!bSemFotos && Foto < X.Fotos.Num() && Hora >= X.Fotos[Foto]) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Teste") / FString::Printf(TEXT("%02d_%s_%d.png"), Grupo * 20 + Atual, *X.Nome, Foto++), true, false);
		if (T < X.Dura)
		{
			const bool bHora = Ritmo >= 0.12f; if (bHora) Ritmo = 0.f;
			const dk::Comandos Antes = P.travado; P.travado = dk::Comandos(); if (X.Joga) X.Joga(P.travado, bHora);
			P.travado.juntaApertos(Antes);
			return;
		}
		const FString Erro = X.Confere();
		Falhas += !Erro.IsEmpty();
		Anotar(FString::Printf(TEXT("%s %s %s"), *X.Nome, Erro.IsEmpty() ? TEXT("ok") : TEXT("FALHOU"), *Erro));
	}
	if (++Atual >= Passos.Num() && Grupo < UltimoGrupo) { Grupo++; Atual = -1; Espera = 0.5f; return; }
	if (Atual >= Passos.Num())
	{
		const int32 SemAnim = Modo->Jogador->AnimsFaltando + Modo->Rival->AnimsFaltando;
		if (SemAnim) { Falhas++; Anotar(FString::Printf(TEXT("FALTAM %d animacoes"), SemAnim)); }
		if (Modo->Arena->Faltando) { Falhas++; Anotar(FString::Printf(TEXT("FALTAM %d pecas do cenario"), Modo->Arena->Faltando)); }
		if (Modo->Palco->Borrados && DKQualidade::Atual() > 0) { Falhas++; Anotar(FString::Printf(TEXT("%d retratos BORRADOS"), Modo->Palco->Borrados)); }
		if (Modo->Cena->Faltando) { Falhas++; Anotar(FString::Printf(TEXT("FALTAM %d pecas das cenas"), Modo->Cena->Faltando)); }
		Anotar(FString::Printf(TEXT("fim, %d falhas, %.0f quadros por segundo, pior quadro %.0f ms"), Falhas, Quadros / FMath::Max(Soma, 0.001), PiorQuadro * 1000.f));
		FPlatformMisc::RequestExit(false);
		SetActorTickEnabled(false);
		return;
	}
	if (Grupo == 3) return;
	T = MaxAltura = MaxVel = MaxTrecho = Ritmo = 0.f; Foto = MaxSeguidos = Tecla = 0; Vistos.Reset(); P.travado = dk::Comandos(); P.travaEntrada = true; P.projeteis.clear(); P.gelo = 0;
	Passos[Atual].Comeca();
	VidaAntes = P.b.vida;
}
