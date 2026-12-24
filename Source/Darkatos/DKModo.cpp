#include "DKModo.h"
#include "DKCamera.h"
#include "DKEfeitos.h"
#include "DKLutador.h"
#include "DKMedir.h"
#include "DKPlacar.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "DKTeste.h"
#include "AssetCompilingManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameViewportClient.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	struct FTecla { const char* Codigo; FKey Chave; };
	const TArray<FTecla>& Teclas()
	{
		static const TArray<FTecla> L = { { "KeyW", EKeys::W }, { "KeyS", EKeys::S }, { "KeyA", EKeys::A }, { "KeyD", EKeys::D }, { "ArrowUp", EKeys::Up }, { "ArrowDown", EKeys::Down }, { "ArrowLeft", EKeys::Left }, { "ArrowRight", EKeys::Right },
			{ "Space", EKeys::SpaceBar }, { "KeyC", EKeys::C }, { "ShiftLeft", EKeys::LeftShift }, { "ShiftRight", EKeys::RightShift }, { "KeyJ", EKeys::J }, { "KeyN", EKeys::N }, { "KeyK", EKeys::K }, { "KeyL", EKeys::L }, { "KeyU", EKeys::U },
			{ "KeyI", EKeys::I }, { "KeyO", EKeys::O }, { "KeyH", EKeys::H }, { "KeyF", EKeys::F }, { "KeyP", EKeys::P } };
		return L;
	}
	/** botões na numeração que as regras usam, a mesma dos navegadores */
	const FKey* Botoes()
	{
		static const FKey B[16] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger,
			EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right };
		return B;
	}

	/** o que a luta pede vai para os sons, os efeitos e o placar */
	struct FLiga : dk::Saida
	{
		explicit FLiga(ADKModo* M) : Modo(M) {}
		ADKModo* Modo;
		virtual void tocar(const char* N) override { Modo->Som->Tocar(UTF8_TO_TCHAR(N)); }
		virtual void fala(int Quem, const char* Evento) override { if (!Modo->Luta) return; const dk::Lutador& L = *Modo->Luta->l[Quem]; Modo->Som->Falar(DK::Texto(L.cfg.id), DK::Texto(L.alvo->cfg.id), UTF8_TO_TCHAR(Evento)); }
		virtual void narrador(const std::string& E) override { Modo->Som->Narrar(DK::Texto(E)); }
		virtual double duracaoNarrador(const std::string& E) override { return Modo->Som->DuracaoNarrador(DK::Texto(E)); }
		virtual void aviso(int Quem, const std::string& T) override { Modo->Avisos[Quem] = { DK::Texto(T), 1.5f }; }
		virtual void letreiro(const std::string& T, double S) override { Modo->Letreiro = { DK::Texto(T), static_cast<float>(S) }; }
		virtual void efeito(dk::Fx F, const dk::V& Onde, const dk::V& Ate, const std::string& Cor, double Tam, double Outro) override { Modo->Efeitos->Soltar(F, DK::Lugar(Onde), DK::Lugar(Ate), DK::CorLuz(Cor), Tam, Outro); }
	};
}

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

/** as pedras da área de luta, nos lugares e tamanhos das regras; as que quebram somem */
void ADKModo::MontarPedras()
{
	UStaticMesh* Forma = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")); UMaterialInterface* Rocha = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Rocha.M_Rocha"));
	for (const dk::Pedra& P : Luta->pedras)
	{
		AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(P.x, P.z, P.h * 0.5) * 100.0, FRotator(0.f, P.x * 31.f, 0.f));
		A->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(Forma);
		if (Rocha) A->GetStaticMeshComponent()->SetMaterial(0, Rocha);
		A->SetActorScale3D(FVector(P.r * 2, P.r * 2, P.h));
		Rochas.Add(A);
	}
}

void ADKModo::StartPlay()
{
	Super::StartPlay(); // depois disto, quem nasce já recebe BeginPlay na hora
	const dk::Dados* D = DK::Dados();
	if (!D) return;
	TArray<FString> Pastas = { TEXT("/Game/Sons") };
	for (const dk::Ficha& F : D->fichas) Pastas.Add(TEXT("/Game/") + DK::Texto(F.id).Left(1).ToUpper() + DK::Texto(F.id).Mid(1));
	for (const FString& Pasta : Pastas)
	{
		TArray<UObject*> Achados;
		EngineUtils::FindOrLoadAssetsByPath(Pasta, Achados, EngineUtils::ATL_Regular);
		for (UObject* O : Achados) Guardados.Add(O);
	}
	DKQualidade::Iniciar();
	MontarArena();
	Som = NewObject<UDKSom>(this); Som->Preparar(this);
	Efeitos = GetWorld()->SpawnActor<ADKEfeitos>();
	Jogador = GetWorld()->SpawnActor<ADKLutador>();
	Rival = GetWorld()->SpawnActor<ADKLutador>();
	Olho = GetWorld()->SpawnActor<ACameraActor>();
	Olho->GetCameraComponent()->SetConstraintAspectRatio(false);
	Cam = MakeShared<FDKCamera>(); Liga = MakeShared<FLiga>(this);
	for (ADKLutador* Q : { Jogador.Get(), Rival.Get() }) { Q->Efeitos = Efeitos; Q->Som = Som; Q->Malha->AddTickPrerequisiteActor(this); } // primeiro as regras, depois a animação do mesmo quadro
	FString Eu = TEXT("dedos"), Outro = TEXT("marcao"); FParse::Value(FCommandLine::Get(), TEXT("DKEu="), Eu); FParse::Value(FCommandLine::Get(), TEXT("DKRival="), Outro);
	Escalar(D->ficha(DK::Simples(Eu)) ? Eu : TEXT("dedos"), D->ficha(DK::Simples(Outro)) ? Outro : TEXT("marcao"));
	if (!Luta) return;
	MontarPedras();
#if WITH_EDITOR
	FAssetCompilingManager::Get().FinishAllCompilation(); // no editor, espera animações e materiais ficarem prontos
#endif
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->bAutoManageActiveCameraTarget = false; PC->SetViewTarget(Olho); }
	if (FParse::Param(FCommandLine::Get(), TEXT("DKTeste"))) GetWorld()->SpawnActor<ADKTeste>()->Modo = this;
	if (FParse::Param(FCommandLine::Get(), TEXT("DKMedir"))) GetWorld()->SpawnActor<ADKMedir>()->Modo = this;
}

void ADKModo::EndPlay(const EEndPlayReason::Type Motivo)
{
	if (Jogador) Jogador->L = nullptr;
	if (Rival) Rival->L = nullptr;
	Luta.Reset();
	Super::EndPlay(Motivo);
}

void ADKModo::Comecar()
{
	Avisos[0] = Avisos[1] = Letreiro = FAviso(); Combo[0] = Combo[1] = 0;
	Som->Calar(); Luta->comecar(); RoundVisto = -1;
}

void ADKModo::Escalar(const FString& Eu, const FString& Outro)
{
	const dk::Dados* D = DK::Dados(); dk::Opcoes Op;
	if (!D->ficha(DK::Simples(Eu)) || !D->ficha(DK::Simples(Outro))) return;
	if (Luta) Op = Luta->op;
	else
	{
		FString Nivel; if (FParse::Value(FCommandLine::Get(), TEXT("DKNivel="), Nivel) && D->nivel(DK::Simples(Nivel))) Op.nivel = DK::Simples(Nivel);
		Op.demo = FParse::Param(FCommandLine::Get(), TEXT("DKDemo"));
	}
	Op.p1 = DK::Simples(Eu); Op.p2 = DK::Simples(Outro);
	Som->Calar(); Efeitos->Limpar(); Jogador->L = Rival->L = nullptr; Luta.Reset();
	Luta = MakeShared<dk::Partida>(*D, Op, Jogador->Corpo(), Rival->Corpo(), *Liga);
	Jogador->L = Luta->l[0]; Rival->L = Luta->l[1]; Jogador->Vestir(Eu); Rival->Vestir(Outro);
	Apertadas.Init(false, Teclas().Num());
	Preparar();
}

void ADKModo::MudarNivel(const FString& Qual) { if (DK::Dados()->nivel(DK::Simples(Qual))) { Luta->op.nivel = DK::Simples(Qual); Comecar(); } }

void ADKModo::Preparar() { bPronto = false; TempoPreparo = Quieto = 0.f; MaisFaltam = 0; }

/** teclado e controle entram nas regras do mesmo jeito que no navegador */
void ADKModo::LerComandos()
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); dk::Entrada& E = Luta->entradas[0];
	for (int32 i = 0; i < Teclas().Num(); i++)
	{
		const FTecla& T = Teclas()[i]; const bool bBaixo = PC->IsInputKeyDown(T.Chave), bBateu = PC->WasInputKeyJustPressed(T.Chave);
		if (bBateu || (bBaixo && !Apertadas[i])) E.tecla(T.Codigo, true);
		if (!bBaixo && (Apertadas[i] || bBateu)) E.tecla(T.Codigo, false); // aperto mais curto que um quadro também conta
		Apertadas[i] = bBaixo;
	}
	E.pad.ligado = true;
	for (int32 i = 0; i < 16; i++) E.pad.b[i] = PC->IsInputKeyDown(Botoes()[i]);
	E.pad.eixo[0] = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX); E.pad.eixo[1] = -PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	E.pad.eixo[2] = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX); E.pad.eixo[3] = -PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
}

void ADKModo::Atalhos()
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	auto Bateu = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	if (Bateu(EKeys::F1)) bMostraAjuda = !bMostraAjuda;
	if (Bateu(EKeys::F2) || Bateu(EKeys::Gamepad_Special_Left))
	{
		const std::vector<dk::Nivel>& N = DK::Dados()->niveis; size_t i = 0;
		while (i < N.size() && N[i].id != Luta->op.nivel) i++;
		TempoAviso = 3.f; MudarNivel(DK::Texto(N[(i + 1) % N.size()].id));
	}
	if (Bateu(EKeys::F3)) bMostraQuadros = !bMostraQuadros;
	if (Bateu(EKeys::F4)) { DKQualidade::Usar((DKQualidade::Atual() + 1) % 4, true); TempoAviso = 3.f; Preparar(); }
	if (Bateu(EKeys::F5)) Comecar();
	const bool bEu = Bateu(EKeys::F6);
	if (bEu || Bateu(EKeys::F7)) // provisório, até a tela de escolha
	{
		const std::vector<dk::Ficha>& F = DK::Dados()->fichas; std::string Quem[2] = { Luta->op.p1, Luta->op.p2 }; std::string& Q = Quem[bEu ? 0 : 1]; size_t i = 0;
		while (i < F.size() && F[i].id != Q) i++;
		Q = F[(i + 1) % F.size()].id; TempoAviso = 4.f; Escalar(DK::Texto(Quem[0]), DK::Texto(Quem[1])); return;
	}
	if (Luta->fase == dk::Fase::fim && (Bateu(EKeys::Enter) || Bateu(EKeys::Gamepad_FaceButton_Bottom) || Bateu(EKeys::Gamepad_Special_Right))) Comecar();
}

void ADKModo::Pedras()
{
	const FVector C = Cam->Lugar, A = Jogador->GetActorLocation() + FVector(0, 0, 100);
	for (int32 i = 0; i < Rochas.Num(); i++)
	{
		const dk::Pedra& P = Luta->pedras[i]; bool bVe = P.viva;
		if (bVe) // pedra entre a câmera e o lutador some, para não tapar a luta
		{
			const FVector Meio(P.x * 100, P.z * 100, 0), Perto = FMath::ClosestPointOnSegment(Meio, FVector(C.X, C.Y, 0), FVector(A.X, A.Y, 0));
			const double L = FVector::Dist2D(C, A), U = L > 1 ? FVector::Dist2D(C, Perto) / L : 0, Alt = FMath::Lerp(C.Z, A.Z, U);
			bVe = !(FVector::Dist2D(Perto, Meio) < P.r * 100 + 20 && Alt < P.h * 100 + 20 && FVector::Dist2D(A, Meio) > P.r * 100);
		}
		Rochas[i]->SetActorHiddenInGame(!bVe);
	}
}

void ADKModo::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Luta || !GetWorld()->GetFirstPlayerController()) return;
	const float Real = FApp::GetDeltaTime();
	if (!bPronto)
	{
		TempoPreparo += Real;
		const int32 Faltam = DKQualidade::Faltam();
		MaisFaltam = FMath::Max(MaisFaltam, Faltam);
		Quieto = Faltam > 0 ? 0.f : Quieto + Real; // meio segundo sem pedido novo quer dizer que acabou
		if ((Quieto >= 0.5f && TempoPreparo >= 1.f) || TempoPreparo >= 180.f) { bPronto = true; Comecar(); }
		Dt = 0.f;
	}
	else
	{
		Atalhos(); LerComandos();
		if (!bPronto) Dt = 0.f;
	}
	Dt = FMath::Min(Dt, 0.1f);
	const double Antes = Luta->gelo;
	const int32 Era = Luta->round * 10 + Luta->vit[0] + Luta->vit[1];
	if (Dt > 0.f) Luta->quadro(Dt);
	if (RoundVisto != Era || Luta->round * 10 + Luta->vit[0] + Luta->vit[1] < Era) { RoundVisto = Era; if (Luta->fase == dk::Fase::intro) { Cam->Soltar(); Jogador->Reiniciar(); Rival->Reiniciar(); Efeitos->Limpar(); } }
	const float DtLuta = Antes > 0 ? 0.f : Dt * (Luta->fase == dk::Fase::ko && Luta->lento < 1 ? Luta->lento : 1.0);
	Jogador->Mostrar(Dt, DtLuta, Luta->entre); Rival->Mostrar(Dt, DtLuta, Luta->entre);

	FVector2D Tela(1920, 1080); if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->GetViewportSize(Tela);
	Cam->Atualizar(*Luta, Dt, Tela.Y > 0 ? Tela.X / Tela.Y : 16.0 / 9.0);
	Olho->SetActorLocationAndRotation(Cam->Lugar, Cam->Giro); Olho->GetCameraComponent()->SetFieldOfView(Cam->Abertura);
	const float DtFx = Antes > 0 ? Dt * 0.3f : DtLuta;
	Luta->tremor *= FMath::Exp(-DtFx * 6.0); Efeitos->Atualizar(DtFx); Efeitos->Tiros(*Luta); Efeitos->Clarao *= FMath::Exp(-Dt * 5.f);
	Pedras(); Som->Tick();

	TempoAviso -= Dt; Letreiro.Tempo -= Dt;
	for (int32 i = 0; i < 2; i++)
	{
		Avisos[i].Tempo -= Dt; TempoCombo[i] -= Dt;
		const int32 N = Luta->l[i]->alvo->comboTomado;
		if (N >= 2) { Combo[i] = N; TempoCombo[i] = 0.6f; }
	}
	if (Real > 0.f) Quadros += (1.f / Real - Quadros) * 0.05f;
}
