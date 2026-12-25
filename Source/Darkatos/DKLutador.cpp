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
FVector ADKLutador::Olho(int32 Lado) const { return Malha->GetSocketLocation("Head") + Malha->GetSocketQuaternion("Head").RotateVector(GiroCabeca.UnrotateVector(FVector(-3.1f * Lado, 8.f, 9.f))); } // os olhos vão com a cabeça

FVector ADKLutador::Lamina(float Longe) const { return Espada->GetComponentTransform().TransformPosition(FVector(0.f, Longe, 0.f)); }

void ADKLutador::Vestir(const dk::Ficha& Qual)
{
	const dk::Ficha* F = &Qual; const FString Id = DK::Texto(F->modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1);
	Pasta = TEXT("/Game/") + Nome; Anims.Reset(); Escala = F->altura / 1.8; // os modelos têm todos 1,80 m
	if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Camadas.Reset();
	Mov.Vestir(Id); if (FDKAcervo::Pegar().Faltando) AnimsFaltando += FDKAcervo::Pegar().Faltando;
	if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome)))
	{
		Malha->SetSkeletalMeshAsset(Modelo);
		Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
		if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Ler(Modelo);
		const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); GiroCabeca = FQuat::Identity; for (int32 i = R.FindBoneIndex("Head"); i != INDEX_NONE; i = R.GetParentIndex(i)) GiroCabeca = R.GetRefBonePose()[i].GetRotation() * GiroCabeca;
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

void ADKLutador::Reiniciar() { Puxa = V3::ZeroVector; Inclina = AuraAgora = TParado = TFora = Carga = Tremeu = 0.f; TPouso = 9.f; Rastro->Limpar(); Queda = Voou = YAntes = 0.0; GolpeVisto = nullptr; Descansa = AltGuarda = 0.f; TDor = TGuarda = TMao = 9.f; Mov.Reiniciar(); if (L) { ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; } }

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

	// quanto o corpo aponta para cima ou para baixo para atacar alguém em outra altura; no voo quem decide é DKMovimento
	float Quer = 0.f; const float Cima = Graus(L->d3.y);
	if (L->estado == dk::Est::livre) Quer = L->tRajada < 0.4 ? Cima * 0.7f : 0.f;
	else if (L->estado == dk::Est::ataque) Quer = FMath::Abs(Cima) > 12.f ? Cima * 0.8f : 0.f;
	else if (L->estado == dk::Est::metralha) Quer = Cima * 0.8f;
	else if (L->estado == dk::Est::trovao && L->golpeT && L->golpeT->fase == 1) Quer = Graus(L->golpeT->dir.y) * 0.7f;
	else if (L->raio && !L->cfg.olhos) Quer = L->raio->fogo ? Graus(L->raio->dir.y) * 0.85f : 0.f;
	else if (L->estado == dk::Est::sopro) Quer = Cima * 0.7f;
	else if (L->raio || L->laser) Quer = Graus((L->laser ? L->laser : L->raio)->dir.y) * 0.5f;
	Inclina += (Quer - Inclina) * DK::Amort(14.f, DtLuta);
	Tremeu *= FMath::Exp(-DtLuta * 9.f); // cada soco de quem está segurando sacode o corpo
	Pose(DtLuta);
	if (L->cfg.espada) UsarEspada(DtLuta);
	FVector Treme = FVector::ZeroVector; // estremece enquanto a imagem segura o impacto
	if (DtLuta <= 0.f && E(L->estado, { dk::Est::atingido, dk::Est::arremessado })) Treme.X = FMath::Sin(GetWorld()->GetRealTimeSeconds() * 170.f) * 2.f;
	Malha->SetRelativeScale3D(FVector(Escala));
	Malha->SetRelativeLocation(Treme);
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
	if (Voou > 0.35 && V > 1 && !E(L->estado, { dk::Est::caido, dk::Est::arremessado, dk::Est::preso }) && !(L->estado == dk::Est::cine && L->jogo.cena && &L->jogo.cena->a != L)) { if (Som) Som->Tocar(V > 20 ? TEXT("pouso_forte") : TEXT("pouso")); if (V > 4) { TPouso = 0.f; bPousoForte = V > 20 && L->cfg.heroi; } }
	Voou = Queda = 0.0;
}

/* ---------- escolha do movimento de cada estado. O corpo é feito à mão (DKMovimento); só as cenas tocam clipe gravado ---------- */
void ADKLutador::Pose(float DtLuta)
{
	using dk::Est; using namespace dkp;
	UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!Tela) return;
	const FDKAcervo& A = FDKAcervo::Pegar(); FDKMovimento& X = Mov; const bool bAr = L->noAr(), bReagiu = L->nReacao != ReacaoVista, bGuardou = L->nGuarda != GuardaVista;
	ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; TDor += DtLuta; TGuarda += DtLuta; TMao += DtLuta;
	if (L->estado == Est::cine) // a cena inteira é uma animação só, gravada com cada um no seu papel
	{
		if (const dk::Cena* C = L->jogo.cena.get()) Tela->Marcar(Anim(FString(&C->a == L ? TEXT("Cena_") : TEXT("Cena_Vitima_")) + UTF8_TO_TCHAR(C->nomeCena()) + (C->final ? TEXT("_Final") : TEXT(""))), C->mostrador(Entre), 0.06f);
		X.Esquece(); return;
	}

	// o movimento de verdade, venha do jogador ou de um empurrão
	FDKSituacao S; const dk::V& D = L->dir; const double Vx = -L->vel.x * D.z + L->vel.z * D.x, Vf = L->vel.ponto(D);
	S.Vel = FVector(Vx, Vf, L->vel.y).GetClampedToMaxSize(90.0); S.RumoMundo = FMath::RadiansToDegrees(FMath::Atan2(L->vel.z, L->vel.x));
	const bool bInvestindo = L->estado == Est::especial && T >= 0.8, bLivre = E(L->estado, { Est::livre, Est::espera }), bPerto = L->estado == Est::ataque && L->aprox > 0.05 && T < 0.05; TChega = bPerto ? TChega + DtLuta : 0.f;
	const bool bChega = bPerto && (bAr || TChega > 0.12f); // de perto, chega já armando o golpe; de longe, dispara
	S.bAr = bAr; S.bHeroi = L->cfg.heroi; S.bEsquiva = bLivre && L->passo > 0; S.bRapido = bInvestindo || bChega || (L->estado == Est::livre && (L->dashing || S.Vel.Size() > 24.0)); S.bTurbo = bInvestindo || L->dragao > 0;
	S.Altura = GetActorLocation().Z / 100.0; S.Ator = FTransform(GetActorRotation(), GetActorLocation()); S.Escala = Escala;
	X.Passo(DtLuta, S);

	bool bNoChao = !bAr; float Mira = 0.f; // Mira: o corpo acompanha o alvo mais alto ou mais baixo
	auto Seq = [&A](const FString& N, float t) { const FDKSequencia* Q = A.Seq(N); return Q ? Q->Em(t) : FDKPose(); };
	auto Treme = [this](FDKPose& P, float K) { const float t = Relogio; P[QuadrilX] += FMath::Sin(t * 71.f) * 0.5f * K; P[QuadrilZ] += FMath::Sin(t * 83.f) * 0.4f * K; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[BracoFrente + o] += FMath::Sin(t * 67.f + l * 2) * 1.3f * K; P[Cotovelo + o] += FMath::Sin(t * 79.f + l) * 1.6f * K; } P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; P[CabecaLado] += FMath::Sin(t * 47.f) * 0.6f * K; };
	auto Poe = [&](const FString& Chave, FDKPose P, float Meia, bool bNovo = false, float Vivo = 0.f)
	{
		if (Vivo > 0.f) X.Vida(P, Vivo);
		if (bAr) X.PernasNoAr(P);
		X.Mostra(Chave, P, Meia, bNovo);
	};
	/** quem atira ou solta raio andando: pernas da passada, tronco da pose */
	auto Andando = [&](FDKPose P) { if (bAr || X.Andando() < 0.02f) return P; FDKPose Q = X.Chao(P); FDKMovimento::Tronco(Q, P, 1.f); return Q; };
	if (L->maoAlt != bMaoVista) { bMaoVista = L->maoAlt; TMao = 0.f; }
	if (L->estado != Est::ataque) GolpeVisto = nullptr;

	switch (L->estado)
	{
	case Est::livre: case Est::espera:
	{
		const bool bVoa = bAr || S.bRapido || S.bEsquiva; const bool bLonge = !bVoa && X.Andando() < 0.05f && L->dist > (L->cfg.heroi ? 6 : 8);
		TParado = bLonge ? TParado + DtLuta : 0.f; const float Quer = TParado > (L->cfg.heroi ? 0.35f : 1.1f) ? 1.f : 0.f; Descansa += (Quer - Descansa) * DK::Amort(Quer > Descansa ? 5.f : 12.f, DtLuta);
		FDKPose P;
		if (bVoa) P = X.Voo();
		else
		{
			FDKPose Parado = X.Minha(TEXT("guarda")); Parado.Rumo(X.Minha(TEXT("repouso")), Descansa); P = X.Chao(Parado);
			if (TPouso < 0.62f) if (const float K = (1.f - X.Andando()) * (1.f - FMath::SmoothStep(bPousoForte ? 0.34f : 0.16f, bPousoForte ? 0.62f : 0.5f, TPouso)); K > 0.f) P.Rumo(Seq(bPousoForte ? TEXT("pousa_forte") : TEXT("pousa"), TPouso), K);
		}
		const bool bPousoNovo = !bVoa && TPouso < PousoVisto; PousoVisto = TPouso; // o tombo do pouso entra suave mesmo se o voo acabou um quadro antes
		const bool bTiroNovo = L->tRajada < TiroVisto && L->tRajada < 0.4; TiroVisto = static_cast<float>(L->tRajada); // cada tiro troca de braço: sai do braço anterior sem pulo
		if (L->tRajada < 0.4) // tiro solto: só o tronco, as pernas seguem no que estavam fazendo
		{
			const float K = 1.f - FMath::SmoothStep(0.2f, 0.4f, static_cast<float>(L->tRajada)); FDKPose Q = L->cfg.olhos ? X.Pose(TEXT("olhos_fogo")) : Seq(L->cfg.fogo && L->grande ? TEXT("lanca") : TEXT("tiro"), L->tRajada);
			if (!L->cfg.olhos && !L->maoAlt) Q = Q.Espelho(); FDKMovimento::Tronco(P, Q, L->cfg.olhos ? K * 0.6f : K); Mira = K;
		}
		X.Mostra(bVoa ? TEXT("voo") : TEXT("chao"), P, bTiroNovo ? 0.022f : bVoa ? (S.bEsquiva ? 0.03f : 0.055f) : 0.06f, bTiroNovo || bPousoNovo);
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (bChega) { X.Mostra(TEXT("voo"), X.Voo(), 0.05f); GolpeVisto = nullptr; break; } // ainda chegando perto
		const dk::Golpe& G = *L->golpe; const std::string& Id = G.id; const auto Dados = DK::Dados(); const auto It = Dados->golpes.find(Id); const dk::Golpe& Base = It != Dados->golpes.end() ? It->second : Dados->investida; const double B = Base.bate, Dur = Base.dur;
		// golpe carregado ou de perseguição tem outro tempo: o movimento estica para o impacto cair na mesma hora
		const double Q = T < G.bate ? T / FMath::Max(G.bate, 0.001) * B : B + (T - G.bate) / FMath::Max(G.dur - G.bate, 0.001) * (Dur - B);
		const bool bNovo = L->golpeNovo || !GolpeVisto; L->golpeNovo = bPerto; GolpeVisto = &G; // enquanto chega perto ainda não começou
		const FString Nome = It != Dados->golpes.end() ? DK::Texto(Id) : FString(TEXT("investida")); const FDKSequencia* Sq = A.Golpe(Nome);
		if (!Sq) { if (bNovo) { AnimsFaltando++; UE_LOG(LogTemp, Error, TEXT("Falta o golpe %s em movimentos.json"), *Nome); } break; }
		Poe(TEXT("golpe_") + Nome, Sq->Em(Q), FMath::Clamp(static_cast<float>(G.bate) * 0.2f, 0.018f, 0.032f), bNovo && !(bPerto && TChega > DtLuta * 1.5f)); Mira = 1.f;
		break;
	}
	case Est::segurando: { FDKPose P = X.Pose(TEXT("segura")); if (L->pe) P = X.Pose(TEXT("pre_sola")); Treme(P, FMath::Min(2.2f, 0.6f + T * 1.6f)); Poe(TEXT("segura"), P, 0.05f); break; }
	case Est::defesa:
	{
		AltGuarda += (L->altGuarda - AltGuarda) * DK::Amort(16.f, DtLuta); if (bGuardou) TGuarda = 0.f;
		FDKPose P = X.Pose(TEXT("defesa")); if (TGuarda < 0.38f) P = Seq(TEXT("bloqueio"), TGuarda); P.Rumo(X.Pose(AltGuarda > 0 ? TEXT("defesa_alta") : TEXT("defesa_baixa")), FMath::Abs(AltGuarda) * (TGuarda < 0.38f ? 0.6f : 1.f));
		Poe(TEXT("defesa"), P, bGuardou ? 0.012f : 0.04f, bGuardou, 0.8f); break;
	}
	case Est::percepcao: { FDKPose P = X.Pose(TEXT("percepcao")); P[QuadrilX] += FMath::Sin(Relogio * 1.7f) * 5.f; P[QuadrilLado] += FMath::Sin(Relogio * 1.7f + 0.5f) * 3.f; P[TroncoGira] += FMath::Sin(Relogio * 1.1f) * 7.f; P[TroncoLado] -= FMath::Sin(Relogio * 1.7f) * 5.f; Poe(TEXT("percepcao"), P, 0.07f, false, 1.4f); break; }
	case Est::ki: case Est::onda: { FDKPose P = Seq(TEXT("ki"), T); Treme(P, T < 0.27 ? 0.6f : 1.4f + 0.7f * FMath::Sin(Relogio * 7.f)); P[TroncoFrente] += FMath::Sin(Relogio * 6.f) * 2.f; Poe(TEXT("ki"), P, 0.045f); break; }
	case Est::bola: { FDKPose P = Seq(L->cfg.fogo ? TEXT("bola") : TEXT("raio_carga"), T); Treme(P, 0.8f); Poe(TEXT("bola"), P, 0.05f); break; }
	case Est::metralha: { FDKPose P = Seq(TEXT("tiro"), 0.03f + TMao); if (!L->maoAlt) P = P.Espelho(); for (int32 l : { 0, PorLado }) if ((l == 0) != L->maoAlt) { P[BracoFrente + l] = 66.f; P[BracoAbre + l] = 26.f; P[Cotovelo + l] = 72.f; P[MaoDobra + l] = -60.f; } P[QuadrilGira] *= 0.35f; P[TroncoGira] *= 0.7f; P[CabecaGira] = -(P[QuadrilGira] + P[TroncoGira]); Mira = 1.f; Poe(TEXT("metralha"), P, 0.02f); break; }
	case Est::trovao:
		Mira = 0.5f;
		if (!L->golpeT || L->golpeT->fase == 0) { FDKPose P = X.Pose(TEXT("trovao_prepara")); Treme(P, 1.f); Poe(TEXT("trovao0"), P, 0.06f); }
		else if (L->golpeT->fase == 1) { bNoChao = false; X.Mostra(TEXT("trovao1"), X.Pose(TEXT("trovao_corre")), 0.02f); }
		else Poe(TEXT("trovao2"), Seq(TEXT("trovao_corta"), L->golpeT->t), 0.015f);
		break;
	case Est::agarrar: Poe(TEXT("agarra"), Seq(TEXT("agarra"), T), 0.035f); break;
	case Est::agarrando: Poe(TEXT("agarrando"), Seq(TEXT("agarrando"), T), 0.04f); break;
	case Est::laser: { FDKPose P = Seq(TEXT("olhos_fogo"), T); Treme(P, 0.9f); Mira = 0.8f; Poe(TEXT("laser"), Andando(P), 0.035f); break; }
	case Est::raio:
	{
		const TCHAR* Jeito = L->cfg.olhos ? TEXT("olhos") : L->cfg.espada ? TEXT("espada") : TEXT("raio"); const bool bFogo = L->raio && L->raio->fogo; if (!bFogo) TFogo = 0.f; else TFogo += DtLuta;
		FDKPose P = Seq(FString(Jeito) + (bFogo ? TEXT("_fogo") : TEXT("_carga")), bFogo ? TFogo : T); Treme(P, bFogo ? 1.5f : 0.5f + T * 1.2f); if (bFogo) P[QuadrilY] -= FMath::Min(8.f, TFogo * 7.f); // o raio empurra quem solta
		Mira = bFogo ? 1.f : 0.f; Poe(bFogo ? TEXT("raio1") : TEXT("raio0"), P, bFogo ? 0.025f : 0.06f); break;
	}
	case Est::sopro: { FDKPose P = T < 0.32 ? Seq(TEXT("inspira"), T) : X.Pose(TEXT("sopra")); if (T >= 0.32) Treme(P, 0.8f); Mira = T < 0.32 ? 0.f : 0.8f; Poe(T < 0.32 ? TEXT("sopro0") : TEXT("sopro1"), P, 0.035f); break; }
	case Est::especial: if (bInvestindo) X.Mostra(TEXT("voo"), X.Voo(), 0.05f); else { FDKPose P = Seq(TEXT("especial"), T); Treme(P, 1.f + T * 1.5f); Poe(TEXT("especial"), P, 0.06f); } break;
	case Est::congelado: if (bReagiu || T < 0.05) X.Mostra(TEXT("gelo"), [&] { FDKPose P = X.Pose(TEXT("dor_corpo")); if (bAr) X.PernasNoAr(P); return P; }(), 0.01f); break;
	case Est::atingido:
	{
		if (bReagiu)
		{
			TDor = 0.f; Dor = L->zona == "perna" ? TEXT("dor_perna") : L->zona == "cabeca" ? (L->varre ? TEXT("dor_rosto") : TEXT("dor_cabeca")) : TEXT("dor_corpo"); bDorE = L->torce < 0;
			DorForca = FMath::Clamp(0.72f + 0.28f * static_cast<float>(L->forcaReacao), 0.7f, 1.15f) * Ale(0.92f, 1.08f); DorGira = Ale(-7.f, 7.f);
		}
		FDKPose P = X.Pose(TEXT("g")); const FDKPose Q = Seq(Dor, FMath::Min(0.6f, TDor * 0.5f / FMath::Max(0.3f, static_cast<float>(L->atordoado)))); P.Rumo(bDorE ? Q.Espelho() : Q, DorForca); P[QuadrilGira] += DorGira; P.Limita();
		Poe(TEXT("dor"), P, 0.012f, bReagiu); break;
	}
	case Est::arremessado:
	{
		bNoChao = false; FDKPose P = Seq(TEXT("arremesso"), T); const float K = FMath::Clamp((static_cast<float>(T) - 0.2f) * 3.f, 0.f, 1.f), t = Relogio; // voa mole, os braços e as pernas batendo com o vento
		P[QuadrilFrente] += FMath::Sin(T * 5.f) * -20.f * K; P[QuadrilTorce] += FMath::Sin(T * 3.3f) * 32.f * K * (L->torce > 0 ? 1.f : -1.f); P[TroncoLado] += FMath::Sin(t * 8.f) * 7.f * K;
		for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; const float d = l * 2.1f; P[BracoFrente + o] += FMath::Sin(t * 12.f + d) * 20.f * K; P[Cotovelo + o] += FMath::Sin(t * 12.f - 1.f + d) * 16.f * K; P[CoxaFrente + o] += FMath::Sin(t * 10.f + d) * 15.f * K; P[Joelho + o] += FMath::Sin(t * 10.f - 1.2f + d) * 20.f * K; }
		X.Mostra(TEXT("arremessado"), P, 0.014f, bReagiu); break;
	}
	case Est::caido: { const bool bFica = L->derrotado() || T < 0.35; FDKPose P = Seq(bFica ? TEXT("caido") : TEXT("levanta"), T); bNoChao = !bAr && !bFica; if (L->derrotado()) P[TroncoFrente] += FMath::Sin(Relogio * 1.6f) * 1.2f; X.Mostra(bFica ? TEXT("caido") : TEXT("levanta"), P, bFica ? 0.03f : 0.04f); break; }
	case Est::preso:
	{
		if (L->alvo->nBate != SocoVisto) { SocoVisto = L->alvo->nBate; if (SocoVisto) Tremeu = 1.f; }
		const bool bGira = L->alvo->estado == Est::agarrando && L->alvo->t > 1.0; bNoChao = false; FDKPose P = X.Pose(bGira ? TEXT("arremesso_voa") : TEXT("preso")); const float t = Relogio;
		P[TroncoFrente] += Tremeu * 26.f; P[QuadrilFrente] -= Tremeu * 12.f; P[TroncoLado] += Tremeu * 14.f; P[CabecaFrente] += Tremeu * 18.f;
		for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 9.f + l * 2.6f) * 17.f + Tremeu * 24.f; P[Joelho + o] += FMath::Sin(t * 9.f - 1.f + l * 2.6f) * 20.f; P[BracoFrente + o] += FMath::Sin(t * 11.f + l) * 4.f; }
		X.Mostra(bGira ? TEXT("preso1") : TEXT("preso0"), P, 0.05f); break;
	}
	case Est::vitoria:
		if (bAr) X.Mostra(TEXT("voo"), X.Voo(), 0.1f);
		else { FDKPose P = L->cfg.espada && T < 1.9 ? Seq(TEXT("vitoria_boris"), T) : X.Minha(TEXT("repouso")); X.Vida(P, 1.f); X.Mostra(TEXT("vitoria"), P, 0.14f); }
		break;
	default: break;
	}

	FDKPose P = X.Fim(DtLuta, bNoChao);
	if (const float K = Inclina * Mira; K != 0.f)
	{
		if (bAr) { P[QuadrilFrente] -= K; }
		else { P[QuadrilFrente] -= K * 0.15f; P[TroncoFrente] -= K * 0.5f; P[CabecaFrente] -= K * 0.3f; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += K * 0.35f; if (P[Planta + l * PorLado] < 0.5f) P[CoxaFrente + l * PorLado] += K * 0.6f; } }
	}
	Tela->Mostrar(P, -GetActorLocation().Z / Escala);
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
