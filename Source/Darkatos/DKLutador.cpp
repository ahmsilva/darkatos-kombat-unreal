#include "DKLutador.h"
#include "DKAnim.h"
#include "DKCapa.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RaioArena = 8500.f, Teto = 4200.f, Perto = 95.f, M = 100.f; // M: metros para centímetros
	const FLinearColor CorRaio(1.f, 0.05f, 0.02f);
	float Amort(float K, float Dt) { return 1.f - FMath::Exp(-K * Dt); }
}

ADKLutador::ADKLutador()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>("Pes");
	Malha = CreateDefaultSubobject<USkeletalMeshComponent>("Malha");
	Malha->SetupAttachment(RootComponent);
	Malha->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // o modelo olha para +Y, o ator para +X
	Malha->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malha->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Malha->BoundsScale = 2.f;
	Capa = CreateDefaultSubobject<UDKCapa>("Capa");
	Capa->SetupAttachment(RootComponent);
	Cam = CreateDefaultSubobject<UCameraComponent>("Camera");
	Cam->SetupAttachment(RootComponent);
	Cam->SetUsingAbsoluteLocation(true); Cam->SetUsingAbsoluteRotation(true);
	Cam->SetFieldOfView(80.f);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cilindro(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Esfera(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	auto Efeito = [this](const TCHAR* Nome, UStaticMesh* Forma)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nome);
		C->SetupAttachment(RootComponent);
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true);
		C->SetStaticMesh(Forma);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetVisibility(false);
		return C;
	};
	Feixes.Add(Efeito(TEXT("FeixeE"), Cilindro.Object));
	Feixes.Add(Efeito(TEXT("FeixeD"), Cilindro.Object));
	Brilho = Efeito(TEXT("Brilho"), Esfera.Object);
	LuzRaio = CreateDefaultSubobject<UPointLightComponent>("LuzRaio");
	LuzRaio->SetupAttachment(RootComponent);
	LuzRaio->SetUsingAbsoluteLocation(true);
	LuzRaio->SetLightColor(CorRaio);
	LuzRaio->SetAttenuationRadius(1400.f);
	LuzRaio->SetCastShadows(false);
	LuzRaio->SetVisibility(false);
}

void ADKLutador::BeginPlay()
{
	Super::BeginPlay();
	D.Carregar(TEXT("dedos.json"));
	if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Dedos/SK_Dedos.SK_Dedos")))
	{
		Malha->SetSkeletalMeshAsset(Modelo);
		Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
	}
	else UE_LOG(LogTemp, Error, TEXT("Falta importar o Dedos: rode Ferramentas/importar.py no editor"));
	if (UMaterialInterface* Pano = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Capa.M_Capa"))) Capa->SetMaterial(0, Pano);
	if (UMaterialInterface* Energia = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Energia.M_Energia")))
	{
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Energia, this);
		Mat->SetVectorParameterValue("Cor", CorRaio);
		Brilho->SetMaterial(0, Mat);
		for (UStaticMeshComponent* F : Feixes) F->SetMaterial(0, Mat);
	}
}

void ADKLutador::Reiniciar(const FVector& Onde)
{
	SetActorLocation(Onde);
	Vel = Mexe = FVector::ZeroVector;
	Vida = D.Lutador.Vida; Ki = D.Lutador.KiInicial;
	Gelo = Invencivel = TempoCombo = Aproxima = Inclina = 0.f; GolpesSeguidos = 0; Passo = 0;
	bGuardou = bQuicou = bLevantando = bCameraPronta = false;
	CustomTimeDilation = 1.f;
	Atual.Reset(); EsconderRaio(); Mudar(EDKEstado::Livre);
	if (Alvo) Virar(1.f, 99.f);
}

/* ---------- comandos ---------- */
void ADKLutador::LerJogador(FDKEntrada& E)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;
	auto Tem = [PC](const FKey& A, const FKey& B) { return PC->IsInputKeyDown(A) || PC->IsInputKeyDown(B); };
	auto Bateu = [PC](const FKey& A, const FKey& B) { return PC->WasInputKeyJustPressed(A) || PC->WasInputKeyJustPressed(B); };
	auto Eixo = [PC](const FKey& Mais, const FKey& Menos, const FKey& Alavanca)
	{
		const float V = PC->GetInputAnalogKeyState(Alavanca);
		return FMath::Clamp((PC->IsInputKeyDown(Mais) ? 1.f : 0.f) - (PC->IsInputKeyDown(Menos) ? 1.f : 0.f) + (FMath::Abs(V) > 0.2f ? V : 0.f), -1.f, 1.f);
	};
	E.Frente = Eixo(EKeys::W, EKeys::S, EKeys::Gamepad_LeftY);
	E.Lado = Eixo(EKeys::D, EKeys::A, EKeys::Gamepad_LeftX);
	E.Sobe = (Tem(EKeys::SpaceBar, EKeys::Gamepad_LeftShoulder) ? 1.f : 0.f) - (Tem(EKeys::C, EKeys::Gamepad_LeftTrigger) ? 1.f : 0.f);
	E.bRapido = Tem(EKeys::LeftShift, EKeys::Gamepad_FaceButton_Bottom);
	E.bDefesa = Tem(EKeys::L, EKeys::Gamepad_RightShoulder);
	E.bCarrega = Tem(EKeys::U, EKeys::Gamepad_RightTrigger);
	E.bSoco = Bateu(EKeys::J, EKeys::Gamepad_FaceButton_Left);
	E.bChute = Bateu(EKeys::N, EKeys::Gamepad_FaceButton_Right);
	E.bRaio = Bateu(EKeys::I, EKeys::Gamepad_FaceButton_Top);
}

void ADKLutador::LerRival(FDKEntrada& E, float Dt)
{
	if (Treino == EDKTreino::Parado) return;
	if (Treino == EDKTreino::Defende) { E.bDefesa = true; return; }
	const float Dist = FVector::Dist(Alvo->GetActorLocation(), GetActorLocation());
	PlanoIA.bSoco = PlanoIA.bChute = PlanoIA.bRaio = false;
	if ((TempoIA -= Dt) <= 0.f) // pensa algumas vezes por segundo, não a cada quadro
	{
		TempoIA = FMath::FRandRange(0.18f, 0.4f);
		PlanoIA = FDKEntrada();
		PlanoIA.bDefesa = Dist < 300.f && Alvo->Estado == EDKEstado::Ataque && FMath::FRand() < 0.4f;
		if (Dist < 350.f) { PlanoIA.bSoco = FMath::FRand() < 0.65f; PlanoIA.bChute = !PlanoIA.bSoco && FMath::FRand() < 0.6f; PlanoIA.Lado = FMath::FRandRange(-1.f, 1.f); }
		else
		{
			PlanoIA.Frente = 1.f; PlanoIA.Lado = FMath::FRandRange(-0.5f, 0.5f);
			PlanoIA.bRapido = Dist > 1500.f && FMath::FRand() < 0.6f;
			PlanoIA.bCarrega = Dist > 1800.f && Ki < 60.f && FMath::FRand() < 0.6f;
			PlanoIA.bRaio = Dist > 900.f && Ki >= D.Raio.Custo && FMath::FRand() < 0.35f;
			const float Dz = Alvo->GetActorLocation().Z - GetActorLocation().Z;
			PlanoIA.Sobe = FMath::Abs(Dz) > 80.f ? FMath::Sign(Dz) : 0.f;
		}
	}
	E = PlanoIA;
}

/* ---------- quadro a quadro ---------- */
void ADKLutador::Tick(float Dt)
{
	Super::Tick(Dt);
	if (!Alvo) return;
	Dt = FMath::Min(Dt, 0.05f); // se o PC engasgar, a luta atrasa em vez de pular o instante do golpe
	const float Real = Dt / FMath::Max(CustomTimeDilation, 0.001f);
	// pausa curta no impacto: o corpo quase para, a câmera continua
	Gelo -= Real;
	CustomTimeDilation = Gelo > 0.f ? 0.03f : 1.f;

	T += Dt; Invencivel -= Dt; TempoFala -= Dt; TempoCombo -= Dt; Pousando -= Dt;
	if (TempoCombo <= 0.f) GolpesSeguidos = 0;
	if (Vida > 0.f) Ki = FMath::Min(D.Lutador.KiMax, Ki + D.Lutador.KiNatural * Dt);

	FDKEntrada E;
	if (Vida > 0.f && Estado != EDKEstado::Vitoria) { if (bRival) LerRival(E, Real); else if (bRoteiro) E = Roteiro; else LerJogador(E); }
	bRapido = false; Mexe = FVector::ZeroVector;
	const float Freia = 1.f - Amort(9.f, Dt);

	switch (Estado)
	{
	case EDKEstado::Livre:
		Virar(Dt, 14.f);
		if (Alvo->Vida <= 0.f) { Vel *= Freia; if (Alvo->Estado == EDKEstado::Caido) Mudar(EDKEstado::Vitoria); break; }
		if (E.bRaio && Ki >= D.Raio.Custo)
		{
			Ki -= D.Raio.Custo; CompRaio = TickRaio = 0.f; Mudar(EDKEstado::Raio);
			Som(TEXT("carga"), 1); TempoFala = 0.f; Falar(TEXT("raio_carga"), 0, 1.f);
		}
		else if (E.bSoco || E.bChute) { Passo = 0; Atacar(ProximoGolpe(E.bChute, 0.f)); }
		else if (E.bDefesa) Mudar(EDKEstado::Defesa);
		else if (E.bCarrega && Ki < D.Lutador.KiMax) { Mudar(EDKEstado::Ki); Falar(TEXT("ki"), 0, 0.5f); }
		else Mover(E, Dt);
		break;
	case EDKEstado::Ataque: Virar(Dt, 14.f); AtualizarAtaque(E, Dt); break;
	case EDKEstado::Defesa: Virar(Dt, 14.f); Vel *= Freia; if (!E.bDefesa && T > 0.12f) Mudar(EDKEstado::Livre); break;
	case EDKEstado::Ki:
		Virar(Dt, 14.f); Vel *= Freia;
		Ki = FMath::Min(D.Lutador.KiMax, Ki + D.Lutador.KiCarga * D.Lutador.Energia * Dt);
		if (!E.bCarrega || E.bDefesa || Ki >= D.Lutador.KiMax) Mudar(EDKEstado::Livre);
		break;
	case EDKEstado::Raio: AtualizarRaio(Dt); break;
	case EDKEstado::Atingido: Vel *= 1.f - Amort(6.f, Dt); if (T > Atordoado) Mudar(EDKEstado::Livre); break;
	case EDKEstado::Arremessado: Voar(Dt); break;
	case EDKEstado::Caido:
		Vel *= Freia;
		if (Vida > 0.f && T > 0.35f && !bLevantando) { bLevantando = true; Tocar(TEXT("Levanta"), false, 0.1f); }
		if (Vida > 0.f && T > 0.95f) { bLevantando = false; Invencivel = 0.6f; Mudar(EDKEstado::Livre); }
		break;
	case EDKEstado::Vitoria: Vel *= Freia; if (NoAr()) Vel.Z = -600.f; if (Alvo->Vida > 0.f) Mudar(EDKEstado::Livre); break;
	}

	AddActorWorldOffset(Vel * Dt);
	Limites();
	EscolherPose();
	// o corpo aponta para cima ou para baixo quando voa rápido ou ataca alguém em outra altura
	float Quer = 0.f;
	if (bRapido && !Vel.IsNearlyZero()) Quer = FMath::RadiansToDegrees(FMath::Asin(Vel.GetSafeNormal().Z)) * 0.8f;
	else if (Estado == EDKEstado::Ataque || Estado == EDKEstado::Raio) Quer = FMath::RadiansToDegrees(FMath::Asin((Alvo->Meio() - Meio()).GetSafeNormal().Z)) * 0.6f;
	Inclina += (Quer - Inclina) * Amort(12.f, Dt);
	const FQuat Giro = FRotator(Inclina, 0.f, 0.f).Quaternion();
	const FVector Centro(0.f, 0.f, 95.f);
	Malha->SetRelativeLocationAndRotation(Centro - Giro.RotateVector(Centro), Giro * FRotator(0.f, -90.f, 0.f).Quaternion());
	Capa->Atualizar(Malha, Dt);
	if (!bRival) Camera(Real);
}

void ADKLutador::Virar(float Dt, float Rapidez)
{
	const FVector Ate = (Alvo->GetActorLocation() - GetActorLocation()) * FVector(1, 1, 0);
	if (Ate.Size() < 70.f) return;
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Ate.Rotation(), Dt, Rapidez));
}

void ADKLutador::Mover(const FDKEntrada& E, float Dt)
{
	const float V = D.Lutador.Velocidade;
	const FVector Ate = (Alvo->GetActorLocation() - GetActorLocation()).GetSafeNormal(), Lado = GetActorRightVector();
	FVector Quer = (GetActorForwardVector() * E.Frente + Lado * E.Lado).GetClampedToMaxSize(1.f);
	bRapido = E.bRapido && Ki > 1.f;
	float Rapidez = D.Lutador.Andar * V;
	if (bRapido)
	{
		if (T > 0.f && Vel.Size() < 1500.f && !Quer.IsNearlyZero()) Som(TEXT("dash"), 3, 0.35f);
		Ki -= D.Lutador.VooRapidoKi * Dt;
		Rapidez = D.Lutador.VooRapido * V;
		if (Quer.IsNearlyZero() && E.Sobe == 0.f) Quer = Ate;
		else if (E.Frente > 0.3f) Quer = (Ate * E.Frente + Lado * E.Lado).GetSafeNormal(); // para a frente, voa direto no rival
		if (FVector::Dist(Alvo->GetActorLocation(), GetActorLocation()) < 220.f && FVector::DotProduct(Quer, Ate) > 0.5f) Quer *= 0.15f;
	}
	const bool bNoChao = !NoAr();
	Quer *= Rapidez;
	Quer.Z += E.Sobe * D.Lutador.VoarVertical * V * (bRapido ? 1.6f : 1.f);
	if (E.Sobe > 0.f && bNoChao && Vel.Z < 50.f) Som(TEXT("decola"), 1);
	Vel += (Quer - Vel) * Amort(bRapido ? 9.f : 11.f, Dt);
	Mexe = GetActorRotation().UnrotateVector(Vel);
}

void ADKLutador::Limites()
{
	FVector P = GetActorLocation();
	if (P.Z < 0.f)
	{
		if (Estado == EDKEstado::Livre && Vel.Z < -500.f) { Som(Vel.Z < -1800.f ? TEXT("pouso_forte") : TEXT("pouso"), 1); Tocar(TEXT("Pousa"), false, 0.05f); Pousando = 0.3f; }
		P.Z = 0.f;
		if (Estado != EDKEstado::Arremessado) Vel.Z = FMath::Max(Vel.Z, 0.f);
	}
	if (P.Z > Teto) { P.Z = Teto; Vel.Z = FMath::Min(Vel.Z, 0.f); }
	const float H = FVector2D(P).Size();
	if (H > RaioArena) { P.X *= RaioArena / H; P.Y *= RaioArena / H; }
	if (Estado != EDKEstado::Caido && Alvo->Estado != EDKEstado::Caido) // um não atravessa o outro
	{
		FVector Fora = P - Alvo->GetActorLocation();
		const float L = Fora.Size();
		if (L < Perto) { Fora.Z *= 0.3f; P += Fora.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::ForwardVector) * (Perto - L) * 0.5f; P.Z = FMath::Max(P.Z, 0.f); }
	}
	SetActorLocation(P);
}

/* ---------- golpes ---------- */
FString ADKLutador::ProximoGolpe(bool bPe, float Direcao) const
{
	if (Passo >= 2 && Direcao > 0.5f) return bPe ? TEXT("Joelhaco") : TEXT("Ganchao");
	if (Passo >= 2 && Direcao < -0.5f) return bPe ? TEXT("Pisao") : TEXT("Marreta");
	const TArray<FString>& L = bPe ? D.ComboChute : D.Combo;
	return L[FMath::Min(Passo, L.Num() - 1)];
}

void ADKLutador::Atacar(const FString& Nome)
{
	if (!D.Golpes.Contains(Nome)) return;
	Atual = Nome; bAcertou = bConectou = bGuardou = false; Aproxima = 0.f; Mudar(EDKEstado::Ataque);
	Tocar((NoAr() ? TEXT("Ar_") : TEXT("")) + Nome, false, 0.05f);
	Som(TEXT("vento"), 5, 0.5f);
	if (D.Golpes[Nome].Lanca > 0.f) Falar(TEXT("forte"), 2, 0.8f); else Falar(TEXT("ataque"), 3, 0.35f);
}

void ADKLutador::AtualizarAtaque(const FDKEntrada& E, float Dt)
{
	const FDKGolpe G = D.Golpes[Atual];
	if (E.bSoco || E.bChute) { bGuardou = true; bGuardaPe = E.bChute && !E.bSoco; GuardaDirecao = E.Frente; }
	const FVector Ate = Alvo->GetActorLocation() - GetActorLocation();
	const float Dist = Ate.Size();
	// o começo do golpe avança até o rival que estiver por perto
	if (!bAcertou && T < G.Impacto && Dist > 130.f && Dist < 900.f && Aproxima < 0.25f)
	{
		Aproxima += Dt;
		Vel = Ate.GetSafeNormal() * FMath::Min(5000.f, (Dist - 115.f) / FMath::Max(G.Impacto - T, 0.03f));
	}
	else Vel *= 1.f - Amort(T < G.Impacto ? 18.f : 9.f, Dt);

	if (!bAcertou && T >= G.Impacto)
	{
		bAcertou = true;
		if (bRoteiro) UE_LOG(LogTemp, Display, TEXT("GOLPE: %s passo %d, distancia %.0f, T %.3f, avanco %.3f, rival estado %d invencivel %.2f"), *Atual, Passo, Dist, T, Aproxima, static_cast<int32>(Alvo->Estado), Alvo->Invencivel);
		if (Dist < 230.f)
		{
			bConectou = Alvo->Invencivel <= 0.f && Alvo->Vida > 0.f && Alvo->Estado != EDKEstado::Caido;
			Alvo->Receber(this, G.Dano * D.Lutador.Forca, Ate.GetSafeNormal(), &G, G.Lanca);
		}
	}
	// daqui em diante G é cópia: Atacar troca o golpe atual sem estragar a leitura
	if (T < G.Duracao) return;
	if (bGuardou && bConectou && G.Lanca <= 0.f) { Passo++; Atacar(ProximoGolpe(bGuardaPe, GuardaDirecao)); }
	else if (T > G.Duracao + 0.06f || !bConectou) Mudar(EDKEstado::Livre);
}

bool ADKLutador::Receber(ADKLutador* De, float Dano, const FVector& Dir, const FDKGolpe* Golpe, float Lanca)
{
	if (Vida <= 0.f || Invencivel > 0.f || Estado == EDKEstado::Caido) return false;
	if (Estado == EDKEstado::Defesa)
	{
		Vida = FMath::Max(1.f, Vida - Dano * (Golpe ? 0.18f : 0.35f));
		Vel += Dir * (Lanca > 0.f ? 1400.f : Golpe ? 400.f : 150.f);
		if (Golpe) { T = 0.03f; Tocar(TEXT("Bloqueia"), false, 0.03f); Som(TEXT("defesa"), 3); Congelar(0.04f); De->Congelar(0.04f); }
		return false;
	}
	EsconderRaio();
	Vida = FMath::Max(0.f, Vida - Dano);
	De->GolpesSeguidos++; De->TempoCombo = 1.1f;
	const bool bForte = Lanca > 0.f || Vida <= 0.f;
	if (Golpe)
	{
		Som(bForte ? TEXT("punho_forte") : Golpe->Membro.StartsWith(TEXT("foot")) ? TEXT("chute") : TEXT("punho"), bForte ? 11 : Golpe->Membro.StartsWith(TEXT("foot")) ? 4 : 20);
		const float Pausa = bForte ? 0.11f : 0.05f;
		Congelar(Pausa); De->Congelar(Pausa);
	}
	if (bForte)
	{
		const float L = (Lanca > 0.f ? Lanca : 26.f) * M;
		Vel = Dir * L; Vel.Z = FMath::Max(Vel.Z, 0.f) + L * 0.22f;
		if (Golpe && Golpe->Altura > 0) Vel.Z += L * 0.35f;
		else if (Golpe && Golpe->Altura < 0) Vel.Z = NoAr() ? -L * 0.6f : L * 0.12f;
		bQuicou = false; Mudar(EDKEstado::Arremessado);
		Tocar(TEXT("Arremessado"), false, 0.03f);
		Falar(TEXT("dano_forte"), 2, 0.8f);
	}
	else if (Estado != EDKEstado::Arremessado)
	{
		Vel = Dir * (Golpe ? 550.f : 900.f);
		Atordoado = Golpe ? 0.5f : 0.3f;
		// a reação segue o lugar e o lado em que o golpe pegou
		const FString Zona = !Golpe ? TEXT("Corpo") : Golpe->Zona == TEXT("cabeca") ? (Golpe->Varre ? TEXT("Rosto") : TEXT("Cabeca")) : Golpe->Zona == TEXT("perna") ? TEXT("Perna") : TEXT("Corpo");
		const bool bCostas = FVector::DotProduct(Dir, GetActorForwardVector()) > 0.3f;
		const bool bEsquerda = ((Golpe ? -Golpe->Lado : 1) * (bCostas ? -1 : 1)) > 0;
		if (Golpe || Estado != EDKEstado::Atingido) Tocar(TEXT("Apanha_") + Zona + (bEsquerda ? TEXT("_E") : TEXT("_D")), false, 0.03f);
		Mudar(EDKEstado::Atingido);
		if (Golpe) Falar(TEXT("dano"), 3, 0.5f);
	}
	return true;
}

/** depois de um golpe forte: voa longe, quica uma vez e cai */
void ADKLutador::Voar(float Dt)
{
	Vel.Z -= 900.f * Dt;
	Vel *= FMath::Exp(-Dt * 0.75f);
	const FVector Costas = -Vel * FVector(1, 1, 0);
	if (T > 0.15f && Costas.Size() > 200.f) SetActorRotation(FMath::RInterpTo(GetActorRotation(), Costas.Rotation(), Dt, 20.f));
	if (GetActorLocation().Z <= 2.f && Vel.Z < 0.f && T > 0.05f)
	{
		if (!bQuicou && Vel.Size() > 1300.f) { bQuicou = true; Vel.Z = FMath::Min(900.f, -Vel.Z * 0.5f + 250.f); Vel.X *= 0.7f; Vel.Y *= 0.7f; Som(TEXT("explosao"), 4, 0.6f); }
		else { Vel.Z = 0.f; bLevantando = false; Som(TEXT("pouso_forte"), 1); Mudar(EDKEstado::Caido); }
		return;
	}
	if (Vida > 0.f && T > 1.5f) { Vel *= 0.2f; Invencivel = 0.3f; Mudar(EDKEstado::Livre); } // recupera o equilíbrio no ar
}

/* ---------- raio dos olhos ---------- */
void ADKLutador::AtualizarRaio(float Dt)
{
	const FDKRaio& R = D.Raio;
	Vel *= 1.f - Amort(10.f, Dt);
	const FVector Olhos = Malha->GetSocketLocation("Head") + GetActorForwardVector() * 8.f + FVector(0, 0, 9.f), Ate = (Alvo->Meio() - Olhos).GetSafeNormal();
	if (T < R.Carga) { Virar(Dt, 14.f); DirRaio = Ate; MostrarRaio(Olhos, 0.5f + T / R.Carga); return; }
	const float Tf = T - R.Carga;
	if (CompRaio <= 0.f) { Som(TEXT("olhos_abre"), 1); Som(TEXT("explosao"), 4, 0.5f); TempoFala = 0.f; Falar(TEXT("raio_fogo"), 0, 1.f); }
	// acompanha devagar: dá para escapar de lado
	const float Ang = FMath::Acos(FMath::Clamp(FVector::DotProduct(DirRaio, Ate), -1.f, 1.f));
	if (Ang > 0.001f) DirRaio = FMath::Lerp(DirRaio, Ate, FMath::Min(1.f, 0.3f * Dt / Ang)).GetSafeNormal();
	SetActorRotation(FRotator(0.f, DirRaio.Rotation().Yaw, 0.f));

	float Max = FMath::Min(16000.f, CompRaio + R.Velocidade * Dt);
	bool bPegou = false;
	const FVector Rel = Alvo->Meio() - Olhos;
	const float Proj = FVector::DotProduct(Rel, DirRaio), Longe = (Rel - DirRaio * Proj).Size();
	if (Proj > 0.f && Longe < 95.f && Proj < Max && Alvo->Estado != EDKEstado::Caido) { Max = Proj; bPegou = true; }
	if (DirRaio.Z < -0.001f && -Olhos.Z / DirRaio.Z < Max) { Max = -Olhos.Z / DirRaio.Z; bPegou = false; }
	CompRaio = FMath::Max(1.f, Max);
	const FVector Fim = Olhos + DirRaio * CompRaio;
	if ((TickRaio -= Dt) <= 0.f)
	{
		TickRaio = 0.08f;
		if (bPegou) Alvo->Receber(this, R.Dano * D.Lutador.Energia * 0.08f / R.Duracao, DirRaio, nullptr, 0.f);
	}
	if (Tf >= R.Duracao)
	{
		if (bPegou) Alvo->Receber(this, 20.f, DirRaio, nullptr, 34.f);
		Som(TEXT("explosao"), 4);
		EsconderRaio(); Mudar(EDKEstado::Livre);
		return;
	}
	MostrarRaio(Fim, 3.f * FMath::Min(1.f, Tf * 9.f) * FMath::Clamp((R.Duracao - Tf) * 6.f, 0.05f, 1.f));
}

/** dois feixes finos, um de cada olho, que se encontram em Fim. Raio: grossura em cm */
void ADKLutador::MostrarRaio(const FVector& Fim, float Raio)
{
	const FVector Cabeca = Malha->GetSocketLocation("Head") + GetActorForwardVector() * 8.f + FVector(0, 0, 9.f);
	const float Treme = 1.f + FMath::Sin(T * 90.f) * 0.12f;
	const bool bSaiu = CompRaio > 0.f;
	for (int32 i = 0; i < Feixes.Num(); i++)
	{
		const FVector Olho = Cabeca + GetActorRightVector() * (i ? 3.1f : -3.1f), Ate = Fim - Olho;
		Feixes[i]->SetVisibility(bSaiu);
		Feixes[i]->SetWorldLocationAndRotation(Olho + Ate * 0.5f, FRotationMatrix::MakeFromZ(Ate).ToQuat());
		Feixes[i]->SetWorldScale3D(FVector(Raio * Treme / 50.f, Raio * Treme / 50.f, Ate.Size() / 100.f));
	}
	Brilho->SetVisibility(true);
	Brilho->SetWorldLocation(Fim);
	Brilho->SetWorldScale3D(FVector((bSaiu ? Raio * 7.f : Raio * 3.f) * Treme / 50.f));
	LuzRaio->SetVisibility(true);
	LuzRaio->SetWorldLocation(bSaiu ? Fim - DirRaio * 60.f : Fim + DirRaio * 20.f);
	LuzRaio->SetIntensity(Raio * (bSaiu ? 60000.f : 6000.f));
}

void ADKLutador::EsconderRaio()
{
	for (UStaticMeshComponent* F : Feixes) F->SetVisibility(false);
	Brilho->SetVisibility(false); LuzRaio->SetVisibility(false); CompRaio = 0.f;
}

/* ---------- imagem e som ---------- */
void ADKLutador::EscolherPose()
{
	const float H = FVector2D(Vel).Size();
	switch (Estado)
	{
	case EDKEstado::Livre:
		if (bRapido) { Tocar(Mexe.X < -0.3f * Vel.Size() ? TEXT("Voo_Rapido_Tras") : TEXT("Voo_Rapido"), true, 0.15f); break; }
		if (NoAr())
		{
			const FVector A = Mexe.GetAbs();
			if (Mexe.Size() < 250.f) Tocar(TEXT("Voo_Parado"), true, 0.25f);
			else if (A.Z > A.X && A.Z > A.Y) Tocar(Mexe.Z > 0.f ? TEXT("Voo_Sobe") : TEXT("Voo_Desce"), true, 0.25f);
			else if (A.Y > A.X) Tocar(Mexe.Y > 0.f ? TEXT("Voo_Direita") : TEXT("Voo_Esquerda"), true, 0.25f);
			else Tocar(Mexe.X > 0.f ? TEXT("Voo_Frente") : TEXT("Voo_Tras"), true, 0.25f);
		}
		else if (H > 250.f)
		{
			if (Mexe.X < -0.35f * H) Tocar(TEXT("Trote_Tras"), true, 0.12f, FMath::Max(0.75f, H / 730.f));
			else if (H > 850.f) Tocar(TEXT("Corrida"), true, 0.12f, H / 1300.f);
			else Tocar(TEXT("Trote"), true, 0.12f, FMath::Max(0.75f, H / 730.f));
		}
		else if (Pousando <= 0.f) Tocar(FVector::Dist(Alvo->GetActorLocation(), GetActorLocation()) > 900.f ? TEXT("Pose_Heroi") : TEXT("Guarda"), true, 0.2f);
		break;
	case EDKEstado::Defesa: if (T > 0.3f || T < 0.02f) Tocar(TEXT("Defesa"), true, 0.06f); break;
	case EDKEstado::Ki: Tocar(TEXT("Carrega_Ki"), true, 0.12f); break;
	case EDKEstado::Raio: Tocar(T < D.Raio.Carga ? TEXT("Raio_Carga") : TEXT("Raio_Fogo"), true, 0.1f); break;
	case EDKEstado::Arremessado: if (T > 0.5f) Tocar(TEXT("Arremessado_Laco"), true, 0.15f); break;
	case EDKEstado::Caido: if (!bLevantando) Tocar(TEXT("Caido"), true, 0.1f); break;
	case EDKEstado::Vitoria: Tocar(TEXT("Pose_Heroi"), true, 0.4f); break;
	default: break; // golpes e reações tocam uma vez, no instante em que começam
	}
}

void ADKLutador::Tocar(const FString& Nome, bool bLaco, float Mistura, float Ritmo)
{
	UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance());
	if (!A) return;
	TObjectPtr<UAnimSequence>& S = Anims.FindOrAdd(Nome);
	if (!S) S = LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("/Game/Dedos/Anim/%s.%s"), *Nome, *Nome));
	A->Tocar(S, bLaco, Mistura, Ritmo);
}

void ADKLutador::Som(const TCHAR* Nome, int32 Quantos, float Volume)
{
	const FString N = FString::Printf(TEXT("%s_%d"), Nome, FMath::RandRange(1, FMath::Max(1, Quantos)));
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sons/%s.%s"), *N, *N))) UGameplayStatics::PlaySoundAtLocation(this, S, GetActorLocation(), Volume, FMath::FRandRange(0.95f, 1.05f));
}

/** fala gravada do Dedos; Quantos = 0 é uma gravação só, sem número no nome */
void ADKLutador::Falar(const TCHAR* Evento, int32 Quantos, float Chance)
{
	if (bRival || TempoFala > 0.f || FMath::FRand() > Chance) return;
	const FString N = Quantos ? FString::Printf(TEXT("dedos_%s_%d"), Evento, FMath::RandRange(1, Quantos)) : FString::Printf(TEXT("dedos_%s"), Evento);
	if (USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sons/%s.%s"), *N, *N))) { UGameplayStatics::PlaySound2D(this, S); TempoFala = 1.2f; }
}

/** atrás do jogador de longe, de lado quando os dois se aproximam */
void ADKLutador::Camera(float Dt)
{
	const FVector A = Meio(), B = Alvo->Meio(), Ate = B - A;
	const float Dist = Ate.Size();
	// com um em cima do outro a direção no chão perde o sentido: fica a última que valia
	const FVector NoPlano = Ate * FVector(1, 1, 0);
	if (!bCameraPronta) CamDir = NoPlano.GetSafeNormal(KINDA_SMALL_NUMBER, GetActorForwardVector());
	else if (NoPlano.Size() > 120.f) CamDir = FMath::Lerp(CamDir, NoPlano.GetSafeNormal(), Amort(8.f, Dt)).GetSafeNormal(KINDA_SMALL_NUMBER, NoPlano.GetSafeNormal());
	const FVector Plano = CamDir, Lado = FVector::CrossProduct(FVector::UpVector, Plano);
	const float Longe = FMath::Clamp((Dist - 250.f) / 900.f, 0.f, 1.f);
	FVector Quer = FMath::Lerp(A + Ate * 0.5f + Lado * (330.f + Dist * 0.5f) - Plano * 120.f, A - Plano * 430.f + Lado * 110.f, Longe) + FVector(0, 0, FMath::Lerp(45.f, 95.f, Longe));
	Quer.Z = FMath::Max(Quer.Z, 35.f);
	const FVector Olha = FMath::Lerp(A + Ate * 0.5f, A + Ate.GetClampedToMaxSize(1200.f) * 0.6f, Longe);
	if (!bCameraPronta) { CamPos = Quer; CamOlha = Olha; bCameraPronta = true; }
	const FVector Junto = Vel * Dt * 0.85f * Longe; // no voo rápido a câmera vai junto, sem ficar para trás
	CamPos += Junto + (Quer - CamPos) * Amort(5.f, Dt); CamOlha += Junto + (Olha - CamOlha) * Amort(9.f, Dt);
	const FVector DoCorpo = CamPos - FMath::ClosestPointOnSegment(CamPos, A, Longe < 0.5f ? B : A); // nunca entra nos lutadores
	if (DoCorpo.Size() < 280.f) CamPos += DoCorpo.GetSafeNormal(KINDA_SMALL_NUMBER, Lado) * (280.f - DoCorpo.Size());
	CamPos.Z = FMath::Max(CamPos.Z, 30.f);
	const float Forca = Gelo > 0.f ? 3.5f : (CompRaio > 0.f ? 2.f : 0.f); // tremor no impacto e no raio
	Cam->SetWorldLocationAndRotation(CamPos + FMath::VRand() * Forca, (CamOlha - CamPos).Rotation());
}
