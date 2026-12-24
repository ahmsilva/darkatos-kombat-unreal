#include "DKLutador.h"
#include "DKAnim.h"
#include "DKCapa.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKRastro.h"
#include "DKSom.h"
#include "Regras/Cena.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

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
		virtual dk::V cabo() override { return Dono->L->cfg.espada ? Ponto(Dono->Lamina(0.f)) : mao(true); }
		virtual bool espadaFora() override { return Dono->EspadaFora(); }
		virtual dk::V ponta() override { return Dono->L->cfg.espada ? Ponto(Dono->Lamina(ADKLutador::PontaDaLamina)) : mao(true); }
	};
	bool E(dk::Est X, std::initializer_list<dk::Est> Lista) { for (dk::Est Y : Lista) if (X == Y) return true; return false; }
	using V3 = FVector3f; V3 Metros(const FVector& P) { return V3(P * 0.01); }
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	V3 Solto() { return V3(Ale(-1, 1), Ale(-1, 1), Ale(-1, 1)); }
	/** quantas vezes neste quadro acontece algo que o original sorteia a cada passo de 1/60 s */
	int32 Vezes(float PorPasso, float Dt) { const float N = PorPasso * Dt * 60.f; return FMath::FloorToInt32(N) + (FMath::FRand() < FMath::Frac(N)); }
	const FLinearColor Branco = FLinearColor::White;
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
	Malha->BoundsScale = 2.f; Malha->SetReceivesDecals(false);
	Capa = CreateDefaultSubobject<UDKCapa>("Capa");
	Capa->SetupAttachment(RootComponent);

	Gelo = CreateDefaultSubobject<UStaticMeshComponent>("Gelo");
	Gelo->SetupAttachment(RootComponent); Gelo->SetCollisionEnabled(ECollisionEnabled::NoCollision); Gelo->SetCastShadow(false); Gelo->SetVisibility(false); Gelo->SetRelativeRotation(FRotator(0.f, -23.f, 0.f));
	auto Ferro = [this](const TCHAR* Nome, FName OssoDono)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Nome);
		C->SetupAttachment(Malha, OssoDono); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetVisibility(false);
		return C;
	};
	Bainha = Ferro(TEXT("Bainha"), "Bainha");
	Espada = Ferro(TEXT("Espada"), "Bainha");
	Rastro = CreateDefaultSubobject<UDKRastro>("Rastro");
	Rastro->SetupAttachment(RootComponent);
	Pontos = MakeShared<FPontos>(this);
}

dk::Corpo* ADKLutador::Corpo() { return Pontos.Get(); }
FVector ADKLutador::Osso(FName Nome) const { return Malha->GetSocketLocation(Nome); }
FVector ADKLutador::Olho(int32 Lado) const { return Malha->GetSocketLocation("Head") + GetActorForwardVector() * 8.f + GetActorRightVector() * 3.1f * Lado + FVector(0, 0, 9.f); }

FVector ADKLutador::Lamina(float Longe) const { return Espada->GetComponentTransform().TransformPosition(FVector(0.f, Longe, 0.f)); }

void ADKLutador::Vestir(const dk::Ficha& Qual)
{
	const dk::Ficha* F = &Qual; const FString Id = DK::Texto(F->modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1);
	Pasta = TEXT("/Game/") + Nome; Anims.Reset(); Escala = F->altura / 1.8; // os modelos têm todos 1,80 m
	if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Camadas.Reset();
	if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome)))
	{
		Malha->SetSkeletalMeshAsset(Modelo);
		Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
	}
	else UE_LOG(LogTemp, Error, TEXT("Falta importar %s: rode Ferramentas/montar.ps1"), *Nome);
	Capa->SetVisibility(F->capa);
	auto Forma = [this](const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("%s/%s.%s"), *Pasta, N, N)); };
	for (UStaticMeshComponent* X : { Espada.Get(), Bainha.Get() }) { X->SetVisibility(F->espada); X->EmptyOverrideMaterials(); }
	Bainha->SetStaticMesh(F->espada ? Forma(TEXT("SM_Bainha")) : nullptr); Espada->SetStaticMesh(F->espada ? Forma(TEXT("SM_Espada")) : nullptr); MatAco = nullptr;
	auto Mat = [this](const TCHAR* N) -> UMaterialInstanceDynamic* { UMaterialInterface* M = DK::Material(N); return M ? UMaterialInstanceDynamic::Create(M, this) : nullptr; };
	if (F->capa) Capa->SetMaterial(0, DK::Material(TEXT("M_Capa")));
	if (F->espada)
	{
		const FLinearColor Luz = DK::CorLuz(F->corRaio); Rastro->Cor = Luz; Rastro->SetMaterial(0, Mat(TEXT("M_Rastro")));
		MatAco = Mat(TEXT("M_Aco")); if (MatAco) { MatAco->SetVectorParameterValue("Cor", Luz); Espada->SetMaterial(FMath::Max(0, Espada->GetMaterialIndex("M_Espada_Aco")), MatAco); }
	}
	Gelo->SetStaticMesh(DK::Forma(TEXT("SM_Gelo"))); Gelo->SetMaterial(0, DK::Material(TEXT("M_Gelo"))); Gelo->SetRelativeScale3D(FVector(0.72, 0.62, 1.12) * Escala); Gelo->SetRelativeLocation(FVector(0, 0, F->altura * 52));
	Reiniciar();
}

void ADKLutador::Reiniciar() { Puxa = V3::ZeroVector; Inclina = AuraAgora = TParado = TFora = Carga = Tremeu = 0.f; TPouso = 9.f; Rastro->Limpar(); Queda = Voou = YAntes = 0.0; GolpeVisto = nullptr; bCorrendo = false; if (L) { ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; } }

/* ---------- quadro a quadro ---------- */
void ADKLutador::Mostrar(float Dt, float DtLuta, float Agora)
{
	if (!L) return;
	Entre = Agora; const dk::Cena* C = L->jogo.cena.get(); if (const bool bSome = C && !C->visivel[L->lado]; IsHidden() != bSome) SetActorHiddenInGame(bSome);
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
	if (L->cfg.espada) UsarEspada(DtLuta);

	// o corpo aponta para cima ou para baixo quando voa rápido ou ataca alguém em outra altura
	float Quer = 0.f; const float Cima = Graus(L->d3.y);
	const double Rapidez = L->mexe.tam();
	if (L->estado == dk::Est::livre && (L->dashing || Rapidez > 24) && Rapidez > 0) Quer = 55.f * L->mexe.y / Rapidez;
	else if (L->estado == dk::Est::especial && T >= 0.8) Quer = Cima * 0.9f;
	else if (L->estado == dk::Est::ataque) Quer = FMath::Abs(Cima) > 12.f ? Cima * 0.8f : 0.f;
	else if (L->estado == dk::Est::metralha) Quer = Cima * 0.8f;
	else if (L->estado == dk::Est::trovao && L->golpeT && L->golpeT->fase == 1) Quer = Graus(L->golpeT->dir.y) * 0.7f;
	else if (L->raio && !L->cfg.olhos) Quer = L->raio->fogo ? Graus(L->raio->dir.y) * 0.85f : 0.f;
	else if (L->estado == dk::Est::sopro) Quer = Cima * 0.7f;
	else if (L->raio || L->laser) Quer = Graus((L->laser ? L->laser : L->raio)->dir.y) * 0.5f;
	Inclina += (Quer - Inclina) * DK::Amort(14.f, DtLuta);
	Tremeu *= FMath::Exp(-DtLuta * 9.f); // cada soco de quem está segurando sacode o corpo
	const FQuat Giro = FRotator(Inclina - Tremeu * 22.f, 0.f, Tremeu * 14.f).Quaternion();
	const FVector Centro(0.f, 0.f, 95.f * Escala);
	FVector Treme = FVector::ZeroVector; // estremece enquanto a imagem segura o impacto
	if (DtLuta <= 0.f && E(L->estado, { dk::Est::atingido, dk::Est::arremessado })) Treme.X = FMath::Sin(GetWorld()->GetRealTimeSeconds() * 170.f) * 2.f;
	Malha->SetRelativeScale3D(FVector(Escala));
	Malha->SetRelativeLocationAndRotation(Centro - Giro.RotateVector(Centro) + Treme, Giro * FRotator(0.f, -90.f, 0.f).Quaternion());
	if (L->cfg.capa) Capa->Atualizar(Malha, DtLuta);
	if (L->cfg.espada) Rastro->Passo(Lamina(BaseDaLamina), Lamina(PontaDaLamina), bFora && bRisca, DtLuta);
	Gelo->SetVisibility(L->estado == dk::Est::congelado);
	if (Efeitos) Energia(Dt, DtLuta);
}

void ADKLutador::Energia(float Dt, float DtLuta)
{
	using dk::Est;
	const V3 Pes = Metros(GetActorLocation()), Meio = Pes + V3(0, 0, L->cfg.altura * 0.6); const FLinearColor Cor = DK::Cor(L->cfg.cor), CorR = DK::Cor(L->cfg.corRaio); ADKEfeitos& Fx = *Efeitos;
	Raio(DtLuta);
	if (const dk::Cena* C = L->jogo.cena.get())
	{
		if (!C->visivel[L->lado]) { AuraAgora = 0.f; return; }
		if (C->olhos.ativo && &C->a == L) FeixeDosOlhos(V3(DK::Dir(C->olhos.orig)) + V3(DK::Dir(C->olhos.dir)) * FMath::Max(C->olhos.comp, 1.0), C->olhos.comp, C->olhos.larg, C->olhos.t);
		if (C->brilhoOlhos.quem == L->lado) for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; Fx.Ponto(O + D * FMath::Min(0.3f, 0.09f / FMath::Max(D.Size(), 0.01f)), CorR, C->brilhoOlhos.tam); } // um pouco à frente do rosto
	}

	AuraAgora += (static_cast<float>(L->aura) - AuraAgora) * DK::Amort(12.f, DtLuta);
	if (DtLuta > 0.f) { const V3 V = V3::Dist(Antes, Pes) < 5.f ? ((Antes - Pes) / DtLuta).GetClampedToMaxSize(34.f) * 0.055f : V3::ZeroVector; Puxa += (V - Puxa) * DK::Amort(10.f, DtLuta); Antes = Pes; }
	if (AuraAgora > 0.02f) Fx.Aura(Pes, Escala, Relogio, AuraAgora, Puxa, Cor);

	if (L->estado == Est::especial && T < 0.8 && !L->noAr()) for (int32 i = Vezes(0.6f, DtLuta); i > 0; i--) { Fx.Po(Pes, 0.5f); Fx.Pedra(Pes, 1, 1.4f, 5.f); }
	if (L->estado == Est::bola)
	{
		const V3 O = Metros(DK::Lugar(L->bocaKi())); const float C = FMath::Min(1.f, static_cast<float>(T) / 0.7f);
		if (L->cfg.fogo) // bola de fogo gigante crescendo acima da cabeça; o tamanho é o mesmo do projétil
		{
			const float R = 0.3f + (0.5f + C) * 0.5f * FMath::Min(1.f, static_cast<float>(T) / 0.18f); static const FLinearColor Claro = DK::Cor("#ffc23d");
			Fx.Bola(O, R * (1.f + FMath::Sin(T * 40) * 0.025f)); Fx.Labareda(O, R, V3::ZeroVector, Vezes(3.f, DtLuta));
			for (int32 i = Vezes(0.5f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.6f); Fx.Brilho(O + D, D * -3.4f, Claro, 0.3f, 0.3f); }
			if (C > 0.95f) L->jogo.tremor = FMath::Max(L->jogo.tremor, 0.1);
		}
		else for (int32 i = Vezes(1.f, DtLuta); i > 0; i--) Fx.Brilho(O, V3::ZeroVector, CorR, 0.5f + C * 1.6f, 0.06f);
	}
	if (L->estado == Est::sopro && T > 0.32 && L->sopro)
	{
		static const FLinearColor Claro = DK::Cor("#e9fbff"), Azul = DK::Cor("#a9e4ff"); const V3 Boca = Metros(Olho(0)) - V3(0, 0, 0.09f), D(DK::Dir(L->sopro->dir)); ADKEfeitos::FPontoOp O; O.Cresce = 3; O.Alfa = 0.55f; O.Freio = 1;
		for (int32 i = Vezes(7.f, DtLuta); i > 0; i--)
		{
			const V3 V = (Solto() * 0.275f + D).GetSafeNormal() * Ale(18, 32); const FLinearColor& C = i % 2 ? Claro : Azul; const float Tam = Ale(0.16f, 0.36f), Vida = Ale(0.34f, 0.59f);
			if (i % 3) Fx.Poeira(Boca, V, C, Tam, Vida, O); else Fx.Brilho(Boca, V, C, Tam, Vida, O);
		}
	}
	if (L->estado == Est::arremessado && L->vel.tam() > 14) { ADKEfeitos::FPontoOp O; O.Alfa = 0.5f; O.Cresce = 0.8f; for (int32 i = Vezes(0.8f, DtLuta); i > 0; i--) Fx.Poeira(Meio, V3(0, 0, 0.4f), Branco, 0.3f, 0.35f, O); }
}

/** som de pousar pela altura; teletransporte (rápido demais) e tombo não contam */
void ADKLutador::Pouso(float DtLuta)
{
	if (DtLuta <= 0.f) return;
	const double Y = GetActorLocation().Z / 100.0, Q = (YAntes - Y) / DtLuta; YAntes = Y;
	if (Y > 0.06) { Voou = FMath::Max(Voou, Y); if (Q < 120) Queda = FMath::Max(Q, Queda * FMath::Exp(-DtLuta * 2.5)); return; }
	if (Voou <= 0) return;
	const double V = Q < 120 ? FMath::Max(Q, Queda) : 0.0;
	if (Voou > 0.35 && V > 1 && !E(L->estado, { dk::Est::caido, dk::Est::arremessado, dk::Est::preso }) && !(L->estado == dk::Est::cine && L->jogo.cena && &L->jogo.cena->a != L)) { if (Som) Som->Tocar(V > 20 ? TEXT("pouso_forte") : TEXT("pouso")); if (V > 7) TPouso = 0.f; }
	Voou = Queda = 0.0;
}

/* ---------- escolha da animação, conforme desenhar() de src/lutador.js ---------- */
void ADKLutador::Pose(float DtLuta)
{
	using dk::Est;
	const bool bAr = L->noAr(); const dk::V& M = L->mexe; const bool bReagiu = L->nReacao != ReacaoVista, bGuardou = L->nGuarda != GuardaVista;
	ReacaoVista = L->nReacao; GuardaVista = L->nGuarda;
	const bool bCorria = bCorrendo; bCorrendo = false;
	const FString Rapido = L->cfg.heroi || bAr ? TEXT("Voo_Rapido") : TEXT("Chao_Rapido"); // só o Dedos levanta voo deitado; os outros disparam rente ao chão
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
		const double H = FMath::Sqrt(M.x * M.x + M.z * M.z), Tudo = FMath::Max(M.tam(), 0.001); const bool bMove = L->estado == Est::livre; bool bParado = false;
		if (L->tRajada < 0.22 && !L->cfg.olhos) Tocar((bAr ? TEXT("Ar_") : TEXT("")) + FString(L->cfg.fogo && L->grande ? TEXT("Lanca_Fogo") : L->maoAlt ? TEXT("Rajada_D") : TEXT("Rajada_E")), 0.06f);
		else if (bMove && (L->dashing || H > 24))
		{
			bRecua = M.z / Tudo < (bRecua ? -0.15 : -0.4);
			Tocar(Rapido + (bRecua ? TEXT("_Tras") : FMath::Abs(M.x) / Tudo > 0.7 ? (M.x > 0 ? TEXT("_Direita") : TEXT("_Esquerda")) : TEXT("")), 0.12f);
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
		else
		{
			bParado = L->dist > 8; // longe e sem mexer, Boris descansa a mão na espada e Marcão cruza os braços
			if (bParado && ((!L->cfg.repouso.empty() && TParado > 1.f) || (!L->cfg.postura.empty() && TParado > 1.2f))) Tocar(TEXT("Repouso"), 0.35f);
			else Tocar(L->cfg.heroi && L->dist > 6 ? TEXT("Pose_Heroi") : TEXT("Guarda"), 0.2f);
		}
		TParado = bParado ? TParado + DtLuta : 0.f;
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (L->aprox > 0.05 && T < 0.05) { Tocar(Rapido, 0.08f); GolpeVisto = nullptr; break; } // ainda chegando perto
		const dk::Golpe& G = *L->golpe; const std::string& Id = G.id; const auto Dados = DK::Dados(); double B = G.bate, D = G.dur;
		const auto It = Dados->golpes.find(Id); if (It != Dados->golpes.end()) { B = It->second.bate; D = It->second.dur; } else { B = Dados->investida.bate; D = Dados->investida.dur; }
		// golpe carregado ou de perseguição tem outro tempo: a animação estica para o impacto cair na mesma hora
		const double Q = T < G.bate ? T / FMath::Max(G.bate, 0.001) * B : B + (T - G.bate) / FMath::Max(G.dur - G.bate, 0.001) * (D - B);
		const bool bNovo = L->golpeNovo || !GolpeVisto; L->golpeNovo = false; GolpeVisto = &G;
		Marcar((bAr ? TEXT("Ar_") : TEXT("Golpe_")) + (It != Dados->golpes.end() ? DK::Texto(Id) : FString(TEXT("investida"))), Q, 0.05f, bNovo);
		break;
	}
	case Est::segurando: Tocar(TEXT("Segura"), 0.08f); break;
	case Est::defesa:
		if (bGuardou) Marcar(TEXT("Bloqueia"), 0.03f, 0.f, true);
		else if (L->brilhoHit <= 0 && (T > 0.35 || T < 0.05 || L->altGuarda)) Tocar(L->altGuarda > 0 ? TEXT("Defesa_Alta") : L->altGuarda < 0 ? TEXT("Defesa_Baixa") : TEXT("Defesa"), 0.08f);
		break;
	case Est::percepcao: Tocar(TEXT("Percepcao"), 0.1f); break;
	case Est::ki: case Est::onda: Tocar(TEXT("Carrega_Ki"), 0.12f); break;
	case Est::bola: Tocar(L->cfg.fogo ? TEXT("Junta_Fogo") : TEXT("Raio_Carga"), 0.1f); break;
	case Est::metralha: Tocar((bAr ? TEXT("Ar_") : TEXT("")) + FString(L->maoAlt ? TEXT("Rajada_D") : TEXT("Rajada_E")), 0.04f); break;
	case Est::trovao:
		if (!L->golpeT || L->golpeT->fase == 0) Marcar(TEXT("Trovao_Prepara"), T, 0.08f);
		else if (L->golpeT->fase == 1) Tocar(TEXT("Trovao_Corre"), 0.04f);
		else Marcar(TEXT("Trovao_Corta"), L->golpeT->t, 0.f);
		break;
	case Est::agarrar: Marcar(TEXT("Agarra"), T, 0.06f); break;
	case Est::agarrando: Marcar(TEXT("Agarrando"), T, 0.04f); break;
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
	case Est::preso:
		if (L->alvo->nBate != SocoVisto) { SocoVisto = L->alvo->nBate; if (SocoVisto) Tremeu = 1.f; }
		Tocar(L->alvo->estado == Est::agarrando && L->alvo->t > 1.0 ? TEXT("Arremessado_Laco") : TEXT("Preso"), 0.12f);
		break;
	case Est::vitoria:
		if (!L->cfg.repouso.empty()) { if (T < 1.9) Marcar(TEXT("Vitoria"), T, 0.25f); else Tocar(TEXT("Repouso"), 0.25f); }
		else if (!L->cfg.postura.empty()) Tocar(TEXT("Repouso"), 0.35f);
		else Tocar(bAr ? TEXT("Voo_Parado") : TEXT("Pose_Heroi"), 0.35f); break;
	case Est::cine: // a cena inteira é uma animação só, gravada com cada um no seu papel
		if (const dk::Cena* C = L->jogo.cena.get()) Marcar(FString(&C->a == L ? TEXT("Cena_") : TEXT("Cena_Vitima_")) + UTF8_TO_TCHAR(C->nomeCena()) + (C->final ? TEXT("_Final") : TEXT("")), C->mostrador(Entre), 0.06f);
		break;
	default: break;
	}
}

/** decide se a espada está na mão ou na bainha, como usarEspada() de src/lutador.js */
void ADKLutador::UsarEspada(float DtLuta)
{
	using dk::Est;
	bool bQuer = false; float Forca = 0.f; bRisca = false;
	if (L->estado == Est::ataque && L->golpe && L->golpe->esp && !(L->aprox > 0.05 && T < 0.05)) { bQuer = true; bRisca = T > L->golpe->bate * 0.45 && T < L->golpe->bate + 0.14; Forca = L->golpe->lanca > 0 ? 0.8f : 0.3f; }
	else if (L->estado == Est::raio) { bQuer = true; Forca = 1.f; }
	else if (L->estado == Est::trovao && L->golpeT) { bQuer = L->golpeT->fase > 0 && !(L->golpeT->fase == 2 && L->golpeT->t > 0.38); bRisca = bQuer && L->golpeT->fase == 2 && L->golpeT->t < 0.12; Forca = 1.f; }
	else if (L->estado == Est::cine && L->jogo.cena) { const auto& S = L->jogo.cena->espada[L->lado]; bQuer = S.fora; bRisca = S.risca; Forca = S.carga; }
	if (bQuer) TFora = 0.22f; else if ((TFora -= DtLuta) > 0.f && E(L->estado, { Est::livre, Est::ataque })) bQuer = true; // demora um instante para guardar
	if (bFora != bQuer)
	{
		if (!bQuer && L->estado == Est::livre && Som) Som->Tocar(TEXT("clique"));
		Espada->AttachToComponent(Malha, FAttachmentTransformRules::SnapToTargetNotIncludingScale, bQuer ? "EspadaMao" : "Bainha"); bFora = bQuer;
	}
	Carga += (Forca - Carga) * DK::Amort(10.f, DtLuta);
	if (MatAco) MatAco->SetScalarParameterValue("Forca", Carga * 4.f);
	if (L->raio && Efeitos && DtLuta > 0.f && FMath::FRand() < 0.35f) // eletricidade na lâmina e ao longo do raio
	{
		const FLinearColor C = DK::Cor(L->cfg.corRaio); const FVector P = Lamina(PontaDaLamina); Efeitos->Soltar(dk::Fx::Relampago, Lamina(BaseDaLamina), P, C, 0.02f, 0.08f);
		if (L->raio->fogo && L->raio->comp > 3) { const FVector D = DK::Dir(L->raio->dir) * FMath::Min(L->raio->comp, 40.0) * 100.0; const double U = FMath::FRand() * 0.8; Efeitos->Soltar(dk::Fx::Relampago, P + D * U, P + D * (U + 0.2), C, 0.06f, 0.12f); }
	}
}

FVector ADKLutador::BocaDoRaio() const
{
	if (L->cfg.olhos) return (Olho(1) + Olho(-1)) * 0.5;
	if (L->cfg.espada) return Lamina(PontaDaLamina);
	return L->cfg.duasMaos ? (Osso("RightHand") + Osso("LeftHand")) * 0.5 : Osso("RightHand");
}

void ADKLutador::FeixeDosOlhos(const V3& Fim, float Comp, float Larg, float Tempo)
{
	for (int32 i = 0; i < 2; i++) { const V3 O = Metros(Olho(i ? -1 : 1)), D = Fim - O; Efeitos->Raio(O, D, Comp > 0 ? D.Size() : 0.f, Larg * (Comp > 0 ? 0.1f : 0.075f), Tempo + i, DK::Cor(L->cfg.corRaio), L->lado * 0.37f + i * 0.5f, 14.f * Larg / 0.62f); }
}

/** raio forte (I) ou laser (K segurado), conforme verRaio() de src/lutador.js. Dos olhos saem dois feixes finos que se encontram na ponta; das mãos e da espada, um só, grosso */
void ADKLutador::Raio(float DtLuta)
{
	const dk::FeixeE* R = L->laser ? L->laser.get() : L->raio.get(); if (!R) return;
	const FLinearColor Cor = DK::Cor(L->cfg.corRaio); const V3 Dir(DK::Dir(R->dir)), Meio = Metros(BocaDoRaio()); float Comp = 0.f, Larg, Tempo = R->t;
	if (L->laser) { if (R->t < 0.12) Larg = 0.35f; else { Comp = R->comp; Larg = 0.5f * FMath::Min(1.0, L->cargaL * 9 + 0.15); } } // afina quando está acabando
	else if (R->choque) { Comp = R->comp; Larg = 0.62f; Tempo += T; }
	else if (R->fogo) { Comp = R->comp; Larg = 0.62f * FMath::Min(1.0, R->t * 9) * FMath::Clamp((R->dur - R->t) * 6, 0.05, 1.0); }
	else
	{
		Larg = 0.05f + 0.3f * FMath::Min(1.0, T / FMath::Max(L->jogo.R.raioCarga, 0.01)); Tempo = T;
		for (int32 i = Vezes(0.7f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal(); Efeitos->Brilho(Meio + D * 1.6f, D * -6.f, Cor, 0.16f, 0.26f); }
	}
	const V3 Fim = Metros(DK::Lugar(R->orig)) + Dir * FMath::Max(Comp, 1.f); const float Sorteio = L->lado * 0.37f;
	if (L->cfg.olhos) FeixeDosOlhos(Fim, Comp, Larg, Tempo);
	else { const V3 D = Fim - Meio; Efeitos->Raio(Meio, Comp > 0 ? D : Dir, Comp > 0 ? D.Size() : 0.f, Larg, Tempo, Cor, Sorteio); }
	if (L->laser && R->solo && Comp > 0) for (int32 i = Vezes(1.f / 6.f, DtLuta); i > 0; i--) Efeitos->Pedra(Fim, 1, 0.5f, 6.f);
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
