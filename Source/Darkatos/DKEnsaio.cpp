#include "DKEnsaio.h"
#include "DKEfeitos.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPonte.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

ADKEnsaio::ADKEnsaio() { PrimaryActorTick.bCanEverTick = true; PrimaryActorTick.TickGroup = TG_PostUpdateWork; }

void ADKEnsaio::Montar()
{
	using dk::Est; using dk::Comandos;
	dk::Partida* P = Modo->Luta.Get(); dk::Lutador *J = &P->a, *R = &P->b;
	auto Perto = [=](double Dist, double Alt) { return [=] { J->reset({ 0, Alt, Dist * 0.5 }); R->reset({ 0, Alt, -Dist * 0.5 }); J->dir.set(0, 0, -1); R->dir.set(0, 0, 1); J->guardar(); R->guardar(); J->ki = R->ki = 100; J->hab = 3; J->vida = R->vida = 1000; }; };
	auto Toca = [this](Comandos& C, const char* S) { static const float Passo = 0.12f; if (Ritmo < Passo) return; Ritmo = 0.f; const int32 N = std::strlen(S); const int32 i = FMath::FloorToInt32(T / Passo); if (i < N && S[i] == 's') C.socoP = C.soco = true; else if (i < N && S[i] == 'c') C.chuteP = C.chute = true; };
	/* voo */
	Trechos.Add({ TEXT("Paira"), 0.6f, 3.0f, 12, 60, 330, Perto(20, 9), nullptr });
	Trechos.Add({ TEXT("Decola"), 0.15f, 1.75f, 18, 70, 500, Perto(90, 0), [this](Comandos& C) { if (T > 0.2f && T < 0.95f) C.subir = true; if (T >= 0.95f) { C.dash = true; C.dashP = T < 0.97f; C.z = 1; } } });
	Trechos.Add({ TEXT("Cruzeiro"), 0.2f, 2.1f, 18, 75, 540, Perto(110, 9), [this](Comandos& C) { if (T > 0.25f && T < 1.35f) { C.dash = true; C.dashP = T < 0.27f; C.z = 1; } } });
	Trechos.Add({ TEXT("Curva"), 0.2f, 2.8f, 18, 180, 540, Perto(26, 9), [this](Comandos& C) { if (T > 0.25f && T < 2.35f) { C.dash = true; C.dashP = T < 0.27f; C.x = T < 1.3f ? 1 : -1; } } });
	Trechos.Add({ TEXT("Ziguezague"), 0.2f, 2.6f, 18, 150, 540, Perto(130, 9), [this](Comandos& C) { if (T > 0.25f && T < 2.3f) { C.dash = true; C.dashP = T < 0.27f; C.z = 0.7; C.x = T < 0.8f ? 0 : T < 1.5f ? 1 : -1; } } });
	Trechos.Add({ TEXT("Lado_No_Ar"), 0.2f, 2.6f, 18, 180, 380, Perto(16, 9), [this](Comandos& C) { if (T > 0.3f && T < 2.f) C.x = T < 1.1f ? 1 : -1; } });
	Trechos.Add({ TEXT("Frente_Tras_No_Ar"), 0.2f, 2.6f, 18, 90, 380, Perto(60, 9), [this](Comandos& C) { if (T > 0.3f && T < 2.f) C.z = T < 1.1f ? 1 : -1; } });
	Trechos.Add({ TEXT("Tras_Rapido"), 0.2f, 1.6f, 12, 80, 420, Perto(16, 9), [this](Comandos& C) { if (T > 0.25f && T < 1.1f) { C.dash = true; C.dashP = T < 0.27f; C.z = -1; } } });
	Trechos.Add({ TEXT("Sobe_Desce"), 0.2f, 2.8f, 18, 75, 420, Perto(40, 9), [this](Comandos& C) { if (T > 0.3f && T < 2.5f) { C.dash = true; C.dashP = T < 0.32f; C.subir = T < 1.2f; C.descer = T >= 1.35f; } } });
	Trechos.Add({ TEXT("Pousa"), 0.3f, 1.8f, 18, 70, 380, Perto(20, 7), [this](Comandos& C) { if (T > 0.3f) C.descer = true; } });
	Trechos.Add({ TEXT("Perseguicao"), 0.1f, 1.3f, 12, 80, 460, Perto(120, 6), [this](Comandos& C) { if (T > 0.15f && T < 0.17f) C.dragaoP = true; } });
	/* a Praça Sete: -DKArena=praca -DKEnsaio=Praca -DKVista=x,y,z,ax,ay,az;...: uma foto parada de cada lugar, em metros, olhando para a */
	Trechos.Add({ TEXT("Praca"), 2.0f, 2.f + 1.5f * 5, 6, 90, 400, Perto(9, 0), nullptr });
	Trechos.Add({ TEXT("Praca_Carros"), 0.4f, 6.4f, 6, 90, 400, [=] { Perto(9, 0)(); P->porCarros(); for (int32 i = 0; i < 4; i++) { dk::Carro& C = P->carros[i * 4 + 3]; P->porCarro(C, 34 + i * 9); C.tipo = i; C.pos.y = C.meia().y; P->jogarCarro(C, dk::V(i % 2 ? 7 : -7, 6 + i, 4), C.pos + dk::V(i % 2 ? -1 : 1, 0.1, -0.7), nullptr, 0.6 + 0.6 * i); } }, nullptr });
	/* chão */
	Trechos.Add({ TEXT("Guarda"), 0.6f, 2.8f, 6, 40, 300, Perto(5, 0), nullptr });
	Trechos.Add({ TEXT("Repouso"), 2.2f, 4.2f, 6, 20, 300, Perto(16, 0), nullptr });
	Trechos.Add({ TEXT("Anda_Frente"), 0.2f, 1.7f, 18, 90, 330, Perto(60, 0), [this](Comandos& C) { if (T > 0.25f && T < 1.2f) C.z = 1; } });
	Trechos.Add({ TEXT("Anda_Tras"), 0.2f, 1.7f, 18, 90, 330, Perto(12, 0), [this](Comandos& C) { if (T > 0.25f && T < 1.2f) C.z = -1; } });
	Trechos.Add({ TEXT("Anda_Lado"), 0.2f, 2.4f, 18, 0, 330, Perto(14, 0), [this](Comandos& C) { if (T > 0.25f && T < 2.f) C.x = T < 1.1f ? 1 : -1; } });
	Trechos.Add({ TEXT("Anda_Diagonal"), 0.2f, 2.4f, 18, 45, 330, Perto(40, 0), [this](Comandos& C) { if (T > 0.25f && T < 2.f) { C.x = T < 1.1f ? 0.7 : -0.7; C.z = T < 1.1f ? 0.7 : -0.7; } } });
	Trechos.Add({ TEXT("Esquiva"), 0.2f, 2.0f, 18, 0, 380, Perto(8, 0), [this](Comandos& C) { C.dashP = (T > 0.25f && T < 0.27f) || (T > 1.1f && T < 1.12f); C.x = T < 0.7f ? 1 : -1; if (T < 0.25f || (T > 0.5f && T < 1.1f) || T > 1.35f) C.x = 0; } });
	Trechos.Add({ TEXT("Arranca_No_Chao"), 0.2f, 1.4f, 12, 80, 420, Perto(80, 0), [this](Comandos& C) { if (T > 0.25f && T < 0.95f) { C.dash = true; C.dashP = T < 0.27f; C.z = 1; } } });
	/* golpes */
	Trechos.Add({ TEXT("Socos"), 0.0f, 1.8f, 24, 90, 410, Perto(2.2, 0), [Toca](Comandos& C) { Toca(C, "sssssssssssss"); } });
	Trechos.Add({ TEXT("Chutes"), 0.0f, 1.8f, 24, 90, 410, Perto(2.2, 0), [Toca](Comandos& C) { Toca(C, "ccccccccccccc"); } });
	Trechos.Add({ TEXT("Mistura"), 0.0f, 1.8f, 24, 90, 410, Perto(2.2, 0), [Toca](Comandos& C) { Toca(C, "ssscccsscc"); } });
	Trechos.Add({ TEXT("Frente_Socos"), 0.0f, 1.8f, 24, 90, 410, Perto(2.2, 0), [Toca](Comandos& C) { C.z = 1; Toca(C, "sssssssssssss"); } });
	Trechos.Add({ TEXT("Socos_No_Ar"), 0.0f, 1.8f, 24, 90, 410, Perto(2.2, 9), [Toca](Comandos& C) { Toca(C, "sscsscsscss"); } });
	Trechos.Add({ TEXT("Segurado"), 0.0f, 1.6f, 18, 90, 410, Perto(2.2, 0), [this](Comandos& C) { C.socoP = T < 0.02f; C.soco = T < 0.8f; } });
	/* quem apanha */
	Trechos.Add({ TEXT("Apanha"), 0.0f, 1.2f, 18, -90, 330, Perto(2.2, 0), [Toca](Comandos& C) { Toca(C, "sssssss"); }, true });
	Trechos.Add({ TEXT("Cai_E_Levanta"), 3.6f, 7.2f, 24, -80, 380, Perto(2.2, 0), [Toca](Comandos& C) { Toca(C, "ssssssssssssssss"); }, true });
	Trechos.Add({ TEXT("Tomba"), 0.05f, 2.0f, 24, -80, 420, [=] { Perto(6, 0)(); R->pos.y = 3; R->muda(dk::Est::arremessado); R->quicou = true; R->vel.set(0, -16, -12); }, nullptr, true });
	Trechos.Add({ TEXT("Bloqueia"), 0.0f, 1.2f, 12, -70, 330, [=] { Perto(2.2, 0)(); R->muda(Est::defesa); }, [=](Comandos& C) { if (R->estado == Est::livre) R->muda(Est::defesa); Toca(C, "sssssss"); }, true });
	/* energia */
	/* o golpe final do choque de socos, do começo ao fim e com a câmera do jogo: -DKEnsaio=Remate -DKEu=boris -DKRival=marcao -DKComEfeitos -UseFixedTimeStep -FPS=30 */
	Trechos.Add({ TEXT("Remate"), 0.0f, 3.6f, 109, 0, 0, [=] { Perto(1.9, 0)(); P->rematarJa(0); }, nullptr }); Trechos.Last().bJogo = true;
	/* os Ultimates inteiros, com a câmera do jogo, 30 fotos por segundo: Ult, com a luta seguindo; UltFim, decidindo a luta. Mais -DKEu, -DKRival, -DKForma (transformado), -DKComEfeitos -UseFixedTimeStep -FPS=30 */
	for (const bool bFim : { false, true }) { Trechos.Add({ bFim ? TEXT("UltFim") : TEXT("Ult"), 0.0f, 24.f, 721, 0, 0, [=] { Perto(4, 0)(); P->decidirLogo(bFim); P->vit[0] = P->vit[1] = 0; if (bFim) R->vida = 60; if (FParse::Param(FCommandLine::Get(), TEXT("DKForma"))) J->tTrans = 25; P->iniciarCena(J, R); }, nullptr }); Trechos.Last().bJogo = true; }
	Trechos.Add({ TEXT("Ki"), 0.1f, 2.0f, 12, 30, 330, [=] { Perto(20, 0)(); J->ki = 0; }, [this](Comandos& C) { if (T > 0.2f && T < 1.6f) C.carregar = true; } });
	Trechos.Add({ TEXT("Raiva"), 0.12f, 0.9f, 12, 30, 330, Perto(24, 0), [this](Comandos& C) { C.ultP = T > 0.1f && T < 0.12f; } });
	Trechos.Add({ TEXT("Raio"), 0.1f, 2.6f, 18, 60, 380, Perto(22, 0), [this](Comandos& C) { C.raioP = T > 0.1f && T < 0.12f; } });
	Trechos.Add({ TEXT("Tiro_Segurado"), 0.1f, 2.2f, 18, 60, 380, Perto(16, 0), [this](Comandos& C) { C.kiP = T > 0.1f && T < 0.12f; C.ki = T > 0.1f && T < 1.7f; } });
	Trechos.Add({ TEXT("Rajadas"), 0.1f, 1.3f, 12, 60, 330, Perto(16, 0), [this](Comandos& C) { if (Ritmo > 0.2f) { Ritmo = 0.f; C.kiP = true; } } });
	Trechos.Add({ TEXT("Habilidade"), 0.1f, 2.2f, 18, 80, 380, Perto(5, 0), [this](Comandos& C) { C.esp2P = T > 0.1f && T < 0.12f; } });
}

/** números que denunciam defeito: osso que pula e pé que desliza encostado no chão (o corpo andando) */
void ADKEnsaio::Medir(float Dt)
{
	const ADKLutador* Q = Trechos[Atual].bRival ? Modo->Rival : Modo->Jogador; USkeletalMeshComponent* M = Q->Malha;
	TArray<FQuat> Agora; TArray<FName> Nomes; M->GetBoneNames(Nomes);
	for (const FName& N : Nomes) Agora.Add(M->GetSocketTransform(N, RTS_ParentBoneSpace).GetRotation());
	const FVector Lugar = Q->GetActorLocation(); const bool bPulou = FVector::Dist(Lugar, Medida.Lugar) > 170.f;
	if (Medida.bTem && !bPulou)
	{
		for (int32 i = 0; i < Agora.Num(); i++) if (const float G = FMath::RadiansToDegrees(Agora[i].AngularDistance(Medida.Antes[i])); G > Medida.Pior) { Medida.Pior = G; Medida.Onde = FString::Printf(TEXT("%s em %.2f s"), *Nomes[i].ToString(), T); }
	}
	for (int32 l = 0; l < 2; l++)
	{
		const FVector Pe = M->GetSocketLocation(l ? "RightToeBase" : "LeftToeBase");
		if (Medida.bTem && !bPulou && Pe.Z < 5.5f && Medida.Pe[l].Z < 5.5f) { Medida.Escorrega += FVector::Dist2D(Pe, Medida.Pe[l]); Medida.Contatos++; }
		Medida.Pe[l] = Pe;
	}
	Medida.Antes = Agora; Medida.Lugar = Lugar; Medida.bTem = true;
}

void ADKEnsaio::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Modo || !Modo->Luta || !Modo->bPronto) return;
	dk::Partida& P = *Modo->Luta; APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (Atual < 0)
	{
		if ((Espera -= Dt) > 0.f) return;
		FString So; FParse::Value(FCommandLine::Get(), TEXT("DKEnsaio="), So); Montar(); Quem = DK::Texto(P.a.cfg.id);
		if (So != TEXT("Tudo")) { TArray<FString> N; So.ParseIntoArray(N, TEXT("+")); Trechos.RemoveAll([&N](const FTrecho& X) { return !N.Contains(X.Nome); }); }
		Camera = GetWorld()->SpawnActor<ACameraActor>(); Camera->GetCameraComponent()->SetConstraintAspectRatio(false); Camera->GetCameraComponent()->SetFieldOfView(42.f);
		Camera->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount = true; Camera->GetCameraComponent()->PostProcessSettings.MotionBlurAmount = 0.f;
		DoJogo = PC->GetViewTarget(); PC->SetViewTarget(Camera); if (PC->MyHUD) PC->MyHUD->bShowHUD = false;
		if (!FParse::Param(FCommandLine::Get(), TEXT("DKComEfeitos"))) { Modo->Efeitos->SetActorHiddenInGame(true); for (UActorComponent* C : Modo->Efeitos->GetComponents()) if (USceneComponent* Q = Cast<USceneComponent>(C)) Q->SetHiddenInGame(true, true); } // sem energia na frente, dá para ver o corpo
		P.op.nivel = "treino"; P.op.kiInfinito = true; Modo->Comecar(); P.fase = dk::Fase::luta;
	}
	else
	{
		const FTrecho& X = Trechos[Atual]; T += Dt; Ritmo += Dt; Medir(Dt);
		// os comandos de agora valem para o próximo quadro
		P.travado = dk::Comandos(); if (X.Joga) X.Joga(P.travado); if (FParse::Param(FCommandLine::Get(), TEXT("DKForma"))) P.a.tTrans = 25; // -DKForma: o ensaio todo com ele já transformado, sem a cena
		const ADKLutador* Q = X.bRival ? Modo->Rival : Modo->Jogador; const FVector Aqui = Q->GetActorLocation() + FVector(0, 0, 95.f), Anda = (Aqui - Foco).Size() < 170.f ? Aqui - Foco : FVector::ZeroVector, Alvo = Aqui + Anda; // a imagem sai um quadro depois
		const FVector Lado = FRotator(0.f, Olhar + X.Angulo, 0.f).Vector(); Foco = Aqui;
		const FVector De = Alvo + Lado * X.Longe + FVector(0, 0, 25.f); Camera->SetActorLocationAndRotation(De, (Alvo - De).Rotation()); PC->SetViewTarget(X.bJogo && DoJogo.IsValid() ? DoJogo.Get() : Camera.Get());
		if (FString Osso; FParse::Value(FCommandLine::Get(), TEXT("DKPerto="), Osso)) // de perto: a câmera segue um osso, do lado de fora do corpo
		{
			float Longe = 62.f, Gira = 0.f; FParse::Value(FCommandLine::Get(), TEXT("DKLonge="), Longe); FParse::Value(FCommandLine::Get(), TEXT("DKGira="), Gira);
			const FVector O = Q->Osso(*Osso) + Anda, Fora = FRotator(0.f, Olhar + (Osso.StartsWith(TEXT("Left")) ? -70.f : 70.f) + Gira, 0.f).Vector(), Onde = O + Fora * Longe + FVector(0, 0, Longe * 0.25f);
			Camera->SetActorLocationAndRotation(Onde, (O - Onde).Rotation());
		}
		if (FString Vista; FParse::Value(FCommandLine::Get(), TEXT("DKVista="), Vista, false)) // câmera parada, um lugar por foto
		{
			TArray<FString> Ls, Ns; Vista.ParseIntoArray(Ls, TEXT(";")); if (Ls.Num()) { Ls[FMath::Min(Foto, X.Fotos - 1) % Ls.Num()].ParseIntoArray(Ns, TEXT(",")); if (Ns.Num() == 6) { double V[6]; for (int32 i = 0; i < 6; i++) V[i] = FCString::Atod(*Ns[i]) * 100; const FVector Oi(V[0], V[1], V[2]), Ai(V[3], V[4], V[5]); Camera->SetActorLocationAndRotation(Oi, (Ai - Oi).Rotation()); } }
		}
		const float Hora = FMath::Lerp(X.De, X.Ate, Foto / FMath::Max(1.f, X.Fotos - 1.f));
		if (float Gira = 0.f; FParse::Value(FCommandLine::Get(), TEXT("DKRecorte="), Gira)) // só o lutador, sem fundo, com a câmera a tantos graus da frente dele
		{
			if (Foto < X.Fotos && T >= Hora) Modo->Palco->Recortar(Q, Aqui, FRotator(0.f, Olhar + Gira, 0.f).Vector(), DK::Cor(P.a.cfg.corRaio), FPaths::ProjectSavedDir() / TEXT("Ensaio") / FString::Printf(TEXT("%s_%s_%02d.png"), *Quem, *X.Nome, Foto++));
		}
		else if (Foto < X.Fotos && T >= Hora) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Ensaio") / FString::Printf(TEXT("%s_%s_%02d.png"), *Quem, *X.Nome, Foto++), false, false);
		if (T < X.Ate + 0.15f) return;
		UE_LOG(LogTemp, Display, TEXT("ENSAIO: %s %s: maior tranco %.0f graus (%s), pe no chao anda %.1f cm por quadro em %d quadros"), *Quem, *X.Nome, Medida.Pior, *Medida.Onde, Medida.Contatos ? Medida.Escorrega / Medida.Contatos : 0.f, Medida.Contatos);
	}
	if (++Atual >= Trechos.Num()) { UE_LOG(LogTemp, Display, TEXT("ENSAIO: fim")); FPlatformMisc::RequestExit(false); SetActorTickEnabled(false); return; }
	T = Ritmo = 0.f; Foto = 0; Medida = FMedida(); P.travado = dk::Comandos(); P.travaEntrada = true; P.projeteis.clear(); P.gelo = 0; P.fase = dk::Fase::luta;
	Trechos[Atual].Comeca(); const ADKLutador* Q = Trechos[Atual].bRival ? Modo->Rival : Modo->Jogador; Olhar = Q == Modo->Rival ? 90.f : -90.f; // o jogador olha para -Z das regras, que é -Y aqui
}
