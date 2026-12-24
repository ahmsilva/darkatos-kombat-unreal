#include "DKLutador.h"
#include "DKAnim.h"
#include "DKCapa.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKSom.h"
#include "Animation/AnimSequence.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	/** as regras perguntam onde estão as mãos: a resposta vem do esqueleto desenhado no quadro anterior */
	struct FPontos : dk::Corpo
	{
		explicit FPontos(ADKLutador* A) : Dono(A) {}
		ADKLutador* Dono;
		dk::V Ponto(const FVector& P) const { return Dono->L->pos + DK::DeLugar(P - Dono->GetActorLocation()); }
		virtual dk::V mao(bool bDireita) override { return Ponto(Dono->Osso(bDireita ? "RightHand" : "LeftHand")); }
		virtual dk::V rosto(int Lado) override { return Ponto(Lado ? Dono->Olho(Lado) : (Dono->Olho(1) + Dono->Olho(-1)) * 0.5); }
		virtual dk::V ponta() override { return mao(true); }
	};
	bool E(dk::Est X, std::initializer_list<dk::Est> Lista) { for (dk::Est Y : Lista) if (X == Y) return true; return false; }
	float Graus(double Seno) { return FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Seno, -1.0, 1.0))); }
}

ADKLutador::ADKLutador()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Pes");
	Malha = CreateDefaultSubobject<USkeletalMeshComponent>("Malha");
	Malha->SetupAttachment(RootComponent);
	Malha->SetRelativeRotation(FRotator(0.f, -90.f, 0.f)); // o modelo olha para +Y, o ator para +X
	Malha->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Malha->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Malha->BoundsScale = 2.f;
	Capa = CreateDefaultSubobject<UDKCapa>("Capa");
	Capa->SetupAttachment(RootComponent);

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
	Aura = Efeito(TEXT("Aura"), Esfera.Object);
	Gelo = Efeito(TEXT("Gelo"), Esfera.Object);
	LuzRaio = CreateDefaultSubobject<UPointLightComponent>("LuzRaio");
	LuzRaio->SetupAttachment(RootComponent);
	LuzRaio->SetUsingAbsoluteLocation(true);
	LuzRaio->SetAttenuationRadius(1400.f);
	LuzRaio->SetCastShadows(false);
	LuzRaio->SetVisibility(false);
	Pontos = MakeShared<FPontos>(this);
}

dk::Corpo* ADKLutador::Corpo() { return Pontos.Get(); }
FVector ADKLutador::Osso(FName Nome) const { return Malha->GetSocketLocation(Nome); }
FVector ADKLutador::Olho(int32 Lado) const { return Malha->GetSocketLocation("Head") + GetActorForwardVector() * 8.f + GetActorRightVector() * 3.1f * Lado + FVector(0, 0, 9.f); }

void ADKLutador::Vestir(const FString& Id)
{
	const dk::Dados* D = DK::Dados(); const dk::Ficha* F = D ? D->ficha(DK::Simples(Id)) : nullptr;
	if (!F) return;
	const FString Nome = Id.Left(1).ToUpper() + Id.Mid(1);
	Pasta = TEXT("/Game/") + Nome;
	if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome)))
	{
		Malha->SetSkeletalMeshAsset(Modelo);
		Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
	}
	else UE_LOG(LogTemp, Error, TEXT("Falta importar %s: rode Ferramentas/montar.ps1"), *Nome);
	auto Mat = [this](const TCHAR* N) -> UMaterialInstanceDynamic* { UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materiais/%s.%s"), N, N)); return M ? UMaterialInstanceDynamic::Create(M, this) : nullptr; };
	if (UMaterialInterface* Pano = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Capa.M_Capa"))) Capa->SetMaterial(0, Pano);
	if (UMaterialInstanceDynamic* M = Mat(TEXT("M_Energia"))) { M->SetVectorParameterValue("Cor", DK::Cor(F->corRaio)); Brilho->SetMaterial(0, M); for (UStaticMeshComponent* X : Feixes) X->SetMaterial(0, M); }
	MatAura = Mat(TEXT("M_Casca"));
	if (MatAura) { MatAura->SetVectorParameterValue("Cor", DK::Cor(F->cor)); Aura->SetMaterial(0, MatAura); }
	if (UMaterialInstanceDynamic* M = Mat(TEXT("M_Poeira"))) { M->SetVectorParameterValue("Cor", FLinearColor(0.45f, 0.8f, 1.f)); M->SetScalarParameterValue("Forca", 0.42f); Gelo->SetMaterial(0, M); }
	LuzRaio->SetLightColor(DK::Cor(F->corRaio));
}

void ADKLutador::Reiniciar() { Inclina = AuraAgora = 0.f; TPouso = 9.f; Queda = Voou = YAntes = 0.0; GolpeVisto = nullptr; bCorrendo = false; if (L) { ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; } }

/* ---------- quadro a quadro ---------- */
void ADKLutador::Mostrar(float Dt, float DtLuta, float Entre)
{
	if (!L) return;
	// entre dois passos das regras mostra o meio do caminho; teletransporte não tem meio
	dk::V P = L->pos, Olhar = L->dir; T = L->t;
	if ((L->pos - L->posAntes).tam() < 1.8) { P = L->posAntes; P.rumo(L->pos, Entre); }
	Olhar = L->dirAntes; Olhar.rumo(L->dir, Entre); if (Olhar.tam2() < 0.01) Olhar = L->dir;
	if (L->estadoAntes == L->estado && L->tAntes <= L->t) T = L->tAntes + (L->t - L->tAntes) * Entre;
	Relogio += DtLuta; TPouso += DtLuta;
	SetActorLocationAndRotation(DK::Lugar(P), FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(Olhar.z, Olhar.x)), 0.f));
	Pouso(DtLuta);
	Malha->GlobalAnimRateScale = L->estado == dk::Est::congelado || Dt <= 0.f ? 0.0001f : FMath::Max(DtLuta / Dt, 0.0001f); // zero faria o Unreal nem trocar a pose
	Pose(DtLuta);

	// o corpo aponta para cima ou para baixo quando voa rápido ou ataca alguém em outra altura
	float Quer = 0.f; const float Cima = Graus(L->d3.y);
	const double Rapidez = L->mexe.tam();
	if (L->estado == dk::Est::livre && (L->dashing || Rapidez > 24) && Rapidez > 0) Quer = 55.f * L->mexe.y / Rapidez;
	else if (L->estado == dk::Est::especial && T >= 0.8) Quer = Cima * 0.9f;
	else if (E(L->estado, { dk::Est::ataque, dk::Est::metralha })) Quer = FMath::Abs(Cima) > 12.f ? Cima * 0.8f : 0.f;
	else if (L->estado == dk::Est::sopro) Quer = Cima * 0.7f;
	else if (L->raio || L->laser) Quer = Graus((L->laser ? L->laser : L->raio)->dir.y) * 0.5f;
	Inclina += (Quer - Inclina) * DK::Amort(14.f, DtLuta);
	const FQuat Giro = FRotator(Inclina, 0.f, 0.f).Quaternion();
	const FVector Centro(0.f, 0.f, 95.f);
	FVector Treme = FVector::ZeroVector; // estremece enquanto a imagem segura o impacto
	if (DtLuta <= 0.f && E(L->estado, { dk::Est::atingido, dk::Est::arremessado })) Treme.X = FMath::Sin(GetWorld()->GetRealTimeSeconds() * 170.f) * 2.f;
	Malha->SetRelativeLocationAndRotation(Centro - Giro.RotateVector(Centro) + Treme, Giro * FRotator(0.f, -90.f, 0.f).Quaternion());
	Capa->Atualizar(Malha, DtLuta);
	Raio();

	AuraAgora += (static_cast<float>(L->aura) - AuraAgora) * DK::Amort(10.f, Dt);
	Aura->SetVisibility(AuraAgora > 0.05f);
	if (AuraAgora > 0.05f)
	{
		const float Pulsa = 1.f + FMath::Sin(Relogio * 38.f) * 0.05f;
		Aura->SetWorldLocation(GetActorLocation() + FVector(0, 0, 95)); Aura->SetWorldScale3D(FVector(1.15f, 1.15f, 2.35f) * Pulsa);
		if (MatAura) MatAura->SetScalarParameterValue("Forca", AuraAgora * 2.8f);
	}
	Gelo->SetVisibility(L->estado == dk::Est::congelado);
	if (L->estado == dk::Est::congelado) { Gelo->SetWorldLocation(GetActorLocation() + FVector(0, 0, 92)); Gelo->SetWorldScale3D(FVector(1.25f, 1.25f, 2.2f)); }
	if (L->estado == dk::Est::sopro && T > 0.32 && L->sopro && Efeitos && DtLuta > 0.f)
		if (FMath::FRand() < 0.6f) Efeitos->Puff(Olho(0), (DK::Dir(L->sopro->dir) + FMath::VRand() * 0.16f) * 1500.f, FLinearColor(0.75f, 0.93f, 1.f), 0.12f, 1.0f, 0.35f, 0.25f);
}

/** som de pousar pela altura; teletransporte (rápido demais) e tombo não contam */
void ADKLutador::Pouso(float DtLuta)
{
	if (DtLuta <= 0.f) return;
	const double Y = GetActorLocation().Z / 100.0, Q = (YAntes - Y) / DtLuta; YAntes = Y;
	if (Y > 0.06) { Voou = FMath::Max(Voou, Y); if (Q < 120) Queda = FMath::Max(Q, Queda * FMath::Exp(-DtLuta * 2.5)); return; }
	if (Voou <= 0) return;
	const double V = Q < 120 ? FMath::Max(Q, Queda) : 0.0;
	if (Voou > 0.35 && V > 1 && !E(L->estado, { dk::Est::caido, dk::Est::arremessado, dk::Est::preso, dk::Est::cine })) { if (Som) Som->Tocar(V > 20 ? TEXT("pouso_forte") : TEXT("pouso")); if (V > 7) TPouso = 0.f; }
	Voou = Queda = 0.0;
}

/* ---------- escolha da animação, conforme desenhar() de src/lutador.js ---------- */
void ADKLutador::Pose(float DtLuta)
{
	using dk::Est;
	const bool bAr = L->noAr(); const dk::V& M = L->mexe; const bool bReagiu = L->nReacao != ReacaoVista, bGuardou = L->nGuarda != GuardaVista;
	ReacaoVista = L->nReacao; GuardaVista = L->nGuarda;
	const bool bCorria = bCorrendo; bCorrendo = false;
	if (L->estado != Est::ataque) GolpeVisto = nullptr;
	auto Reage = [&]
	{
		const FString Zona = L->zona == "perna" ? TEXT("Perna") : L->zona == "cabeca" ? (L->varre ? TEXT("Rosto") : TEXT("Cabeca")) : TEXT("Corpo");
		Marcar(TEXT("Apanha_") + Zona + (L->torce > 0 ? TEXT("_E") : TEXT("_D")), 0.05f, 0.f, true); // no instante do impacto já aparece dobrado
	};
	switch (L->estado)
	{
	case Est::livre: case Est::espera:
	{
		const double H = FMath::Sqrt(M.x * M.x + M.z * M.z), Tudo = FMath::Max(M.tam(), 0.001); const bool bMove = L->estado == Est::livre;
		if (bMove && (L->dashing || H > 24))
		{
			bRecua = M.z / Tudo < (bRecua ? -0.15 : -0.4);
			Tocar(bRecua ? TEXT("Voo_Rapido_Tras") : FMath::Abs(M.x) / Tudo > 0.7 ? (M.x > 0 ? TEXT("Voo_Rapido_Direita") : TEXT("Voo_Rapido_Esquerda")) : TEXT("Voo_Rapido"), 0.12f);
		}
		else if (bMove && !bAr && H > (bCorria ? 1.8 : 2.5))
		{
			bCorrendo = true; bRecua = M.z < (bRecua ? -0.1 : -0.35) * H; bPique = !bRecua && H > (bPique ? 6.2 : 7.8);
			const double Tras = bRecua ? -1 : 1, Ang = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(M.x, M.z * Tras)), -80.0, 80.0); const int32 Perto = FMath::RoundToInt32(FMath::Abs(Ang) / 40.0) * 40;
			FString N = bRecua ? TEXT("Trote_Tras") : bPique ? TEXT("Corrida") : TEXT("Trote");
			if (const int32 G = bRecua ? FMath::Min(Perto, 40) : Perto) N += FString::Printf(TEXT("_%s%d"), Ang > 0 ? TEXT("D") : TEXT("E"), G);
			const double Base = bPique ? 13.0 : 7.3;
			Tocar(N, 0.14f, FMath::Max(0.75, H / 9.5) * 9.5 / Base, bCorria);
		}
		else if (bAr)
		{
			const double X = FMath::Abs(M.x), Y = FMath::Abs(M.y), Z = FMath::Abs(M.z);
			if (!bMove || Tudo < 2.5) Tocar(TEXT("Voo_Parado"), 0.25f);
			else if (Y > X && Y > Z) Tocar(M.y > 0 ? TEXT("Voo_Sobe") : TEXT("Voo_Desce"), 0.25f);
			else if (X > Z) Tocar(M.x > 0 ? TEXT("Voo_Direita") : TEXT("Voo_Esquerda"), 0.25f);
			else Tocar(M.z > 0 ? TEXT("Voo_Frente") : TEXT("Voo_Tras"), 0.25f);
		}
		else if (TPouso < 0.45f) Marcar(TEXT("Pousa"), TPouso, 0.05f);
		else Tocar(L->cfg.heroi && L->dist > 6 ? TEXT("Pose_Heroi") : TEXT("Guarda"), 0.2f);
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (L->aprox > 0.05 && T < 0.05) { Tocar(TEXT("Voo_Rapido"), 0.08f); GolpeVisto = nullptr; break; } // ainda chegando perto
		const dk::Golpe& G = *L->golpe; const std::string& Id = G.id; const auto Dados = DK::Dados(); double B = G.bate, D = G.dur;
		const auto It = Dados->golpes.find(Id); if (It != Dados->golpes.end()) { B = It->second.bate; D = It->second.dur; } else { B = Dados->investida.bate; D = Dados->investida.dur; }
		// golpe carregado ou de perseguição tem outro tempo: a animação estica para o impacto cair na mesma hora
		const double Q = T < G.bate ? T / FMath::Max(G.bate, 0.001) * B : B + (T - G.bate) / FMath::Max(G.dur - G.bate, 0.001) * (D - B);
		const bool bNovo = L->golpeNovo || !GolpeVisto; L->golpeNovo = false; GolpeVisto = &G;
		Marcar((bAr ? TEXT("Ar_") : TEXT("Golpe_")) + (It != Dados->golpes.end() ? DK::Texto(Id) : FString(TEXT("investida"))), Q, 0.05f, bNovo);
		break;
	}
	case Est::segurando: Tocar(TEXT("Segura"), 0.08f); break;
	case Est::defesa: case Est::agarrar: case Est::agarrando:
		if (bGuardou) Marcar(TEXT("Bloqueia"), 0.03f, 0.f, true);
		else if (L->brilhoHit <= 0 && (T > 0.35 || T < 0.05 || L->altGuarda)) Tocar(L->altGuarda > 0 ? TEXT("Defesa_Alta") : L->altGuarda < 0 ? TEXT("Defesa_Baixa") : TEXT("Defesa"), 0.08f);
		break;
	case Est::percepcao: Tocar(TEXT("Percepcao"), 0.1f); break;
	case Est::ki: case Est::onda: Tocar(TEXT("Carrega_Ki"), 0.12f); break;
	case Est::bola: case Est::metralha: case Est::trovao: Tocar(TEXT("Raio_Carga"), 0.1f); break;
	case Est::laser: Tocar(TEXT("Raio_Fogo"), 0.06f); break;
	case Est::raio: Tocar(L->raio && L->raio->fogo ? TEXT("Raio_Fogo") : TEXT("Raio_Carga"), 0.1f); break;
	case Est::sopro: if (T < 0.32) Marcar(TEXT("Inspira"), T, 0.08f); else Tocar(TEXT("Sopra"), 0.08f); break;
	case Est::especial: Tocar(T < 0.8 ? (bAr ? TEXT("Carrega_Ki") : TEXT("Especial_Carga")) : TEXT("Voo_Rapido"), 0.1f); break;
	case Est::congelado: if (bReagiu || T < 0.05) Marcar(TEXT("Apanha_Corpo_E"), 0.12f, 0.f); break;
	case Est::atingido:
		if (bReagiu) Reage();
		else if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) if (A->Camadas.Num() && !A->Camadas.Last().bLaco) A->Camadas.Last().Ritmo = 0.5f / FMath::Max(0.3, L->atordoado);
		break;
	case Est::arremessado:
		if (T < 0.5) Marcar(TEXT("Arremessado"), 0.04f + T, 0.f, bReagiu);
		else Tocar(TEXT("Arremessado_Laco"), 0.15f);
		break;
	case Est::caido: if (L->derrotado() || T < 0.35) Tocar(TEXT("Caido"), 0.1f); else Marcar(TEXT("Levanta"), T, 0.1f); break;
	case Est::preso: Tocar(TEXT("Preso"), 0.12f); break;
	case Est::vitoria: Tocar(bAr ? TEXT("Voo_Parado") : TEXT("Pose_Heroi"), 0.35f); break;
	case Est::cine: // cena provisória: um bate, o outro apanha
		if (bReagiu) { Reage(); break; }
		if (L->alvo->nReacao != BatidaCena) { BatidaCena = L->alvo->nReacao; static const TCHAR* Bate[] = { TEXT("direto"), TEXT("jab"), TEXT("cruzado"), TEXT("corpo_m") }; Marcar(FString(bAr ? TEXT("Ar_") : TEXT("Golpe_")) + Bate[BatidaCena & 3], 0.12f, 0.03f, true); }
		if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) if (A->Camadas.Num()) A->Camadas.Last().Ritmo = 1.f;
		break;
	default: break;
	}
}

/** raio dos olhos, forte (I) ou laser (K segurado): dois feixes finos que se encontram na ponta */
void ADKLutador::Raio()
{
	const dk::FeixeE* R = L->laser ? L->laser.get() : L->raio.get();
	const bool bTem = R != nullptr, bSaiu = bTem && R->fogo && R->comp > 0.01;
	for (UStaticMeshComponent* F : Feixes) F->SetVisibility(bSaiu);
	Brilho->SetVisibility(bTem); LuzRaio->SetVisibility(bTem);
	if (!bTem) return;
	const FVector Meio = (Olho(1) + Olho(-1)) * 0.5, Fim = bSaiu ? DK::Lugar(R->orig) + DK::Dir(R->dir) * R->comp * 100.0 : Meio;
	float Raio = L->laser ? 1.3f : 0.5f + static_cast<float>(T);
	if (bSaiu && !L->laser) Raio = 3.f * FMath::Min(1.0, R->t * 9.0) * FMath::Clamp((R->dur - R->t) * 6.0, 0.05, 1.0);
	const float Treme = 1.f + FMath::Sin(Relogio * 90.f) * 0.12f;
	for (int32 i = 0; i < Feixes.Num(); i++)
	{
		const FVector O = Olho(i ? 1 : -1), Ate = Fim - O;
		Feixes[i]->SetWorldLocationAndRotation(O + Ate * 0.5f, FRotationMatrix::MakeFromZ(Ate).ToQuat());
		Feixes[i]->SetWorldScale3D(FVector(Raio * Treme / 50.f, Raio * Treme / 50.f, Ate.Size() / 100.f));
	}
	Brilho->SetWorldLocation(Fim);
	Brilho->SetWorldScale3D(FVector((bSaiu ? Raio * 7.f : Raio * 3.f) * Treme / 50.f));
	LuzRaio->SetWorldLocation(bSaiu ? Fim - DK::Dir(R->dir) * 60.f : Fim + GetActorForwardVector() * 20.f);
	LuzRaio->SetIntensity(Raio * (bSaiu ? 25000.f : 4000.f));
}

UAnimSequence* ADKLutador::Anim(const FString& Nome)
{
	TObjectPtr<UAnimSequence>* S = Anims.Find(Nome);
	if (!S)
	{
		S = &Anims.Add(Nome, LoadObject<UAnimSequence>(nullptr, *FString::Printf(TEXT("%s/Anim/%s.%s"), *Pasta, *Nome, *Nome)));
		if (!*S) { AnimsFaltando++; UE_LOG(LogTemp, Error, TEXT("Falta a animação %s em %s"), *Nome, *Pasta); }
	}
	return *S;
}
void ADKLutador::Tocar(const FString& Nome, float Mistura, float Ritmo, bool bMesmoPasso) { if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Tocar(Anim(Nome), true, Mistura, Ritmo, bMesmoPasso); }
void ADKLutador::Marcar(const FString& Nome, float Tempo, float Mistura, bool bDoZero) { if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Marcar(Anim(Nome), Tempo, Mistura, bDoZero); }
