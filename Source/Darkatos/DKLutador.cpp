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
		virtual dk::V frente() override { dk::V V = DK::DeLugar(Dono->Rosto() * 100); return V.normaliza(); }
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
	Gelo->SetupAttachment(RootComponent); Gelo->SetCollisionEnabled(ECollisionEnabled::NoCollision); Gelo->SetCastShadow(false); Gelo->SetVisibility(false); Gelo->SetTranslucentSortPriority(2); // por cima da geada do corpo, por baixo do vapor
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
FVector ADKLutador::Olho(int32 Lado) const
{
	if (bOssoOlhos) return Lado ? Osso(Lado > 0 ? "RightEye" : "LeftEye") : (Osso("RightEye") + Osso("LeftEye")) * 0.5;
	return Malha->GetSocketLocation("Head") + Malha->GetSocketQuaternion("Head").RotateVector(GiroCabeca.UnrotateVector(Lado ? LugarOlho[Lado > 0 ? 0 : 1] : (LugarOlho[0] + LugarOlho[1]) * 0.5)); // os olhos vão com a cabeça
}

FVector ADKLutador::Rosto() const { return Malha->GetSocketQuaternion("Head").RotateVector(GiroCabeca.UnrotateVector(FVector(0, 1, 0))); }

FVector ADKLutador::Lamina(float Longe) const { return Espada->GetComponentTransform().TransformPosition(FVector(0.f, Longe, 0.f)); }

void ADKLutador::Vestir(const dk::Ficha& Qual)
{
	const dk::Ficha* F = &Qual; const FString Id = DK::Texto(F->modelo), Nome = Id.Left(1).ToUpper() + Id.Mid(1);
	Pasta = TEXT("/Game/") + Nome; Anims.Reset(); Escala = F->altura / 1.8; // os modelos têm todos 1,80 m
	if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Camadas.Reset();
	Mov.Vestir(Id); if (FDKAcervo::Pegar().Faltando) AnimsFaltando += FDKAcervo::Pegar().Faltando;
	AnimsFaltando += FDKMao::Faltando();
	if (USkeletalMesh* Modelo = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%s/SK_%s.SK_%s"), *Pasta, *Nome, *Nome)))
	{
		Malha->SetSkeletalMeshAsset(Modelo);
		Malha->SetAnimInstanceClass(UDKAnim::StaticClass());
		if (UDKAnim* A = Cast<UDKAnim>(Malha->GetAnimInstance())) A->Ler(Modelo);
		const FReferenceSkeleton& R = Modelo->GetRefSkeleton(); GiroCabeca = FQuat::Identity; for (int32 i = R.FindBoneIndex("Head"); i != INDEX_NONE; i = R.GetParentIndex(i)) GiroCabeca = R.GetRefBonePose()[i].GetRotation() * GiroCabeca;
		if (const int32 i = R.FindBoneIndex("EspadaMao"); i != INDEX_NONE) CaboReto = R.GetRefBonePose()[i].GetRotation();
		bOssoOlhos = R.FindBoneIndex("LeftEye") != INDEX_NONE && R.FindBoneIndex("RightEye") != INDEX_NONE;
		Malha->EmptyOverrideMaterials(); MatPele = F->olhos ? Malha->CreateDynamicMaterialInstance(0) : nullptr;
		LugarOlho[0] = FVector(-3.1, 8, 9); LugarOlho[1] = FVector(3.1, 8, 9); if (Nome == TEXT("Boris")) { LugarOlho[0] = FVector(-3.58, 10, 9.35); LugarOlho[1] = FVector(2.7, 10, 9.3); } // medidos no modelo: a câmera chega a um palmo deles
		MatOlho = nullptr; if (!F->transforma.empty()) if (UMaterialInterface* M = DK::Material(*(TEXT("M_") + Nome))) MatOlho = Malha->CreateDynamicMaterialInstance(0, M);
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
	MatGelo = Mat(TEXT("M_Bloco_Gelo")); MatGeada = Mat(TEXT("M_Geada")); MatCapaGeada = F->capa ? Mat(TEXT("M_Capa_Geada")) : nullptr;
	Gelo->SetStaticMesh(DK::Forma(TEXT("SM_Bloco_Gelo"))); Gelo->SetMaterial(0, MatGelo); Gelo->SetRelativeScale3D(FVector(Escala)); // o bloco é feito para 1,80 m, com os pés em zero
	Reiniciar();
}

void ADKLutador::Reiniciar() { PoderOlho = Sangue = FogoVisto = 0.f; if (MatOlho) for (const TCHAR* N : { TEXT("Poder"), TEXT("FechaD"), TEXT("FechaE"), TEXT("Sangue") }) MatOlho->SetScalarParameterValue(N, 0.f); Gelado = 0.f; Gelar(0.f); Calor = 0.f; if (MatPele) MatPele->SetScalarParameterValue("Calor", 0.f); Puxa = V3::ZeroVector; Inclina = AuraAgora = TParado = TFora = Carga = Tremeu = 0.f; TPouso = 9.f; Rastro->Limpar(); Capa->Reiniciar(); Queda = Voou = YAntes = 0.0; GolpeVisto = nullptr; Descansa = AltGuarda = 0.f; TDor = TGuarda = TMao = 9.f; Mov.Reiniciar(); Dedos[0] = Dedos[1] = FDKMaoViva(); Aperto[0] = Aperto[1] = 0.f; if (L) { ReacaoVista = L->nReacao; GuardaVista = L->nGuarda; } }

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
	if (DtLuta <= 0.f && E(L->estado, { dk::Est::atingido, dk::Est::arremessado })) Treme.X = FMath::Sin(GetWorld()->GetRealTimeSeconds() * 170.f) * FMath::Clamp(static_cast<float>(L->jogo.gelo) * 42.f, 1.5f, 8.f); // quanto mais forte, mais sacode
	Malha->SetRelativeScale3D(FVector(Escala));
	Malha->SetRelativeLocation(Treme);
	Gelar(DtLuta); if (L->cfg.capa) Capa->Agendar(Malha, L->estado == dk::Est::congelado && T > 0.25 ? 0.f : DtLuta); // a capa endurece junto
	if (L->cfg.espada) Rastro->Passo(Lamina(BaseDaLamina), Lamina(PontaDaLamina), bFora && bRisca, DtLuta);
	if (Efeitos) Energia(Dt, DtLuta);
}

void ADKLutador::Gelar(float DtLuta)
{
	const bool bPreso = L && L->estado == dk::Est::congelado; Gelado = FMath::Clamp(Gelado + (bPreso ? DtLuta / 0.4f : -DtLuta / 1.7f), 0.f, 1.f);
	if (Gelo->IsVisible() != bPreso) Gelo->SetVisibility(bPreso);
	if (bPreso && MatGelo) MatGelo->SetScalarParameterValue("Nasce", FMath::SmoothStep(0.03f, 0.36f, static_cast<float>(T)));
	if (const bool bTem = Gelado > 0.f; bTem != bGeada)
	{
		bGeada = bTem; UMaterialInterface* M = bTem ? MatGeada.Get() : nullptr; Malha->SetOverlayMaterial(M); Espada->SetOverlayMaterial(M); Bainha->SetOverlayMaterial(M);
		if (MatCapaGeada) Capa->SetMaterial(0, bTem ? static_cast<UMaterialInterface*>(MatCapaGeada) : DK::Material(TEXT("M_Capa")));
	}
	if (bGeada) for (UMaterialInstanceDynamic* M : { MatGeada.Get(), MatCapaGeada.Get() }) if (M) M->SetScalarParameterValue("Cobre", Gelado);
}

void ADKLutador::Energia(float Dt, float DtLuta)
{
	using dk::Est;
	const V3 Pes = Metros(GetActorLocation()), Meio = Pes + V3(0, 0, L->cfg.altura * 0.6); const FLinearColor Cor = DK::Cor(L->cfg.cor), CorR = DK::Cor(L->cfg.corRaio); ADKEfeitos& Fx = *Efeitos;
	Raio(DtLuta); CalorDosOlhos(DtLuta); if (!L->cfg.transforma.empty()) Tempestade(Pes, DtLuta); if (L->fogoNegro > 0) Queimando(DtLuta); else FogoVisto = 0.f;
	if (const dk::Cena* C = L->jogo.cena.get())
	{
		if (!C->visivel[L->lado]) { AuraAgora = 0.f; return; }
		if (C->olhos.ativo && &C->a == L) FeixeDosOlhos(V3(DK::Dir(C->olhos.orig)) + V3(DK::Dir(C->olhos.dir)) * FMath::Max(C->olhos.comp, 1.0), C->olhos.comp, C->olhos.larg, C->olhos.t);
		if (C->brilhoOlhos.quem == L->lado) for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; Fx.Ponto(O + D * FMath::Min(0.3f, 0.09f / FMath::Max(D.Size(), 0.01f)), CorR, C->brilhoOlhos.tam * (MatPele ? FMath::Clamp(D.Size() / 8.f, 0.12f, 1.f) : 1.f)); } // um pouco à frente do rosto
	}

	AuraAgora += (static_cast<float>(L->aura) - AuraAgora) * DK::Amort(12.f, DtLuta);
	if (DtLuta > 0.f) { const V3 V = V3::Dist(Antes, Pes) < 5.f ? ((Antes - Pes) / DtLuta).GetClampedToMaxSize(34.f) * 0.055f : V3::ZeroVector; Puxa += (V - Puxa) * DK::Amort(10.f, DtLuta); Antes = Pes; }
	if (!L->cfg.usaKi) Campo(Pes, AuraAgora, DtLuta); else if (AuraAgora > 0.02f) Fx.Aura(Pes, Escala, Relogio, AuraAgora, Puxa, L->transformado() ? DK::Cor("#b79cff") : Cor);

	if (L->estado == Est::especial && T < 0.8 && !L->noAr()) for (int32 i = Vezes(0.6f, DtLuta); i > 0; i--) { Fx.Po(Pes, 0.5f); Fx.Pedra(Pes, 1, 1.4f, 5.f); }
	if (L->cfg.furia && L->estado != Est::cine)
	{
		const V3 V(DK::Dir(L->vel)); const float R = V.Size();
		if (L->dashing && R > 20.f) // voando depressa, a energia verde se solta do corpo e fica pelo caminho
			for (int32 i = Vezes(L->dragao > 0 || L->rompeu ? 2.2f : 1.1f, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.G = -0.4f; O.Turb = 2.f; Fx.Brilho(Meio + Solto() * 0.75f - V / R * 0.4f, V * 0.12f + Solto() * 1.6f, i % 3 ? CorR : Cor, Ale(0.05f, 0.16f), Ale(0.3f, 0.75f), O); }
		if (L->furioso && !L->derrotado()) // enfurecido: raios verdes correm pelo corpo e as pedrinhas sobem em volta
		{
			for (int32 i = Vezes(0.16f, DtLuta); i > 0; i--) { const V3 P = Pes + V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(0.2f, 1.f) * L->cfg.altura), Q = P + Solto() * 0.9f; Fx.Soltar(dk::Fx::Relampago, FVector(P) * 100.0, FVector(Q) * 100.0, CorR, 0.022f, 0.11f); }
			for (int32 i = Vezes(0.5f, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.G = -0.8f; O.Turb = 1.5f; const float G = Ale(0, UE_TWO_PI); Fx.Brilho(Pes + V3(FMath::Cos(G), FMath::Sin(G), 0) * Ale(0.3f, 1.1f) + V3(0, 0, Ale(0, 1.4f)), V3(0, 0, Ale(1.5f, 4.f)), CorR, Ale(0.03f, 0.09f), Ale(0.4f, 0.9f), O); }
			if (!L->noAr() && R < 3.f) Fx.Levitar(L->lado, Pes, 0.35f, DtLuta);
		}
		if (L->estado == Est::ki && !L->noAr() && T > 0.27) { Fx.Levitar(L->lado, Pes, 0.7f, DtLuta); if (FMath::FRand() < 0.05f * DtLuta * 60.f) Fx.Pedra(Pes, 1, 1.f, 4.f); }
	}
	if (L->estado == Est::bola)
	{
		const V3 O = Metros(DK::Lugar(L->bocaKi())); const float C = FMath::Min(1.f, static_cast<float>(T) / 0.7f);
		if (L->cfg.fogo) // bola de fogo gigante crescendo acima da cabeça; o tamanho é o mesmo do projétil
		{
			const float R = 0.3f + (0.5f + C) * 0.5f * FMath::Min(1.f, static_cast<float>(T) / 0.18f); static const FLinearColor Claro = DK::Cor("#ffc23d");
			const bool bNegro = L->transformado(); if (bNegro) Fx.BolaNegra(O, R, V3::ZeroVector, Vezes(3.5f, DtLuta)); else { Fx.Bola(O, R * (1.f + FMath::Sin(T * 40) * 0.025f)); Fx.Labareda(O, R, V3::ZeroVector, Vezes(3.f, DtLuta)); }
			for (int32 i = bNegro ? 0 : Vezes(0.5f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.6f); Fx.Brilho(O + D, D * -3.4f, Claro, 0.3f, 0.3f); }
			if (C > 0.95f) L->jogo.tremor = FMath::Max(L->jogo.tremor, 0.1);
		}
		else if (L->cfg.esfera) // cresce em cima da palma; o tamanho é o mesmo do projétil (bocaKi, em Lutador.cpp)
		{
			const float R = 0.42f * (0.5f + 1.1f * FMath::Min(1.f, static_cast<float>(T) / 1.25f)) * FMath::Min(1.f, static_cast<float>(T) / 0.22f);
			Fx.Esfera(O, R, CorR); for (int32 i = Vezes(0.9f, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal() * (R + 1.2f); Fx.Brilho(O + D, D * -3.6f, CorR, 0.12f, 0.27f); }
			if (FMath::FRand() < 0.12f * DtLuta * 60.f) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); Fx.Soltar(dk::Fx::Relampago, FVector(O + D * R) * 100.0, FVector(O + D * (R + 0.7f) + Solto() * 0.4f) * 100.0, CorR, 0.02f, 0.1f); }
		}
		else for (int32 i = Vezes(1.f, DtLuta); i > 0; i--) Fx.Brilho(O, V3::ZeroVector, CorR, 0.5f + C * 1.6f, 0.06f);
	}
	if (L->estado == Est::sopro && L->sopro)
	{
		const V3 Rumo = V3(DK::Dir(T > 0.32 ? L->sopro->dir : L->d3)).GetSafeNormal(1e-6f, V3(GetActorForwardVector())), Boca = Metros(Olho(0)) - V3(0, 0, 0.09f) + Rumo * 0.06f;
		if (T > 0.32) Fx.Sopro(L->lado, Boca, Rumo, static_cast<float>(T) - 0.32f, DtLuta); else if (T > 0.05) Fx.Inspirar(Boca, Rumo, DtLuta);
	}
	if (Gelado > 0.f) Fx.Frio(L->lado, Pes, L->cfg.altura, L->estado == Est::congelado ? Gelado : Gelado * 0.6f, DtLuta);
	if (L->estado == Est::arremessado && L->vel.tam() > 14) { ADKEfeitos::FPontoOp O; O.Alfa = 0.5f; O.Cresce = 0.8f; for (int32 i = Vezes(0.8f, DtLuta); i > 0; i--) Fx.Poeira(Meio, V3(0, 0, 0.4f), Branco, 0.3f, 0.35f, O); }
}

void ADKLutador::Campo(const V3& Pes, float F, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const float Alt = L->cfg.altura, Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f), t = Relogio; const V3 Meio = Pes + V3(0, 0, Alt * 0.5f); const FLinearColor Cor = DK::Cor(L->cfg.cor);
	static const FLinearColor Ar(0.72f, 0.8f, 0.9f), Terra = DK::Cor("#a98663"), TerraFunda = DK::Cor("#6b4d36"); const bool bJunta = L->estado == Est::ki, bRaiva = L->estado == Est::especial && T < 0.8, bAr = L->noAr();
	if (F > 0.02f) Fx.Luz(Meio + V3(0, 0, 0.3f), V3(Cor.R, Cor.G, Cor.B), F * (2.f + 2.5f * Cheio) * (0.85f + 0.15f * FMath::Sin(t * 23.f)), 11);
	if ((bJunta || bRaiva) && !bAr)
	{
		const float K = F * (bRaiva ? 1.f : (0.45f + 0.55f * Cheio) * FMath::SmoothStep(0.1f, 0.5f, static_cast<float>(T))); if (K < 0.02f) return; // só depois de a mão encostar
		Fx.Vibra(Meio, 3.f, K, false, Cor, 0.13f); Fx.Vibra(Meio + V3(0, 0, 0.1f), 1.7f, K * 0.8f, false, Cor, 0.61f); Fx.Levitar(L->lado, Pes, K, DtLuta);
		{ const float A = FMath::Frac(t * 0.6f); Fx.Entorta(Meio, 0.7f + 2.6f * A, 0.45f * K * FMath::Sin(UE_PI * A)); } // o campo respira para fora
		for (int32 i = Vezes(5.5f * K, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), R = Ale(0.4f, 4.2f); ADKEfeitos::FPontoOp O; O.G = -0.5f; O.Alfa = 0.9f; Fx.Poeira(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.05f), V3(0, 0, Ale(0.1f, 0.7f)), i % 3 ? TerraFunda : Terra, Ale(0.02f, 0.065f), Ale(0.9f, 2.f), O); } // grãos
		for (int32 i = Vezes(1.1f * K, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), R = Ale(0.3f, 2.8f); ADKEfeitos::FPontoOp O; O.G = -0.35f; O.Alfa = 0.5f; O.Turb = 1.3f; Fx.Brilho(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, Ale(0.05f, 0.5f)), V3(0, 0, Ale(0.2f, 0.7f)), Cor, Ale(0.018f, 0.045f), Ale(1.f, 2.2f), O); } // ciscos que pegam luz
		for (int32 i = Vezes(0.6f * K, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), R = Ale(0.6f, 3.6f); ADKEfeitos::FPontoOp O; O.Cresce = 1.4f; O.Alfa = 0.16f; O.Freio = 0.6f; Fx.Poeira(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.15f), V3(-FMath::Sin(A) * 0.5f, FMath::Cos(A) * 0.5f, 0.35f), Terra, Ale(0.4f, 0.8f), Ale(0.9f, 1.5f), O); }
		return;
	}
	if (bJunta) // no ar: tudo em volta é puxado para o corpo
	{
		const float K = F * (0.5f + 0.5f * Cheio); const V3 C = Pes + V3(0, 0, Alt * 0.6f); Fx.Vibra(C, 3.8f, K * 1.25f, true, Cor, 0.13f); Fx.Vibra(C, 2.1f, K, true, Cor, 0.61f);
		for (int32 i = 0; i < 3; i++) { const float A = FMath::Frac(t * 0.95f + i / 3.f); Fx.Entorta(C, 3.6f - 3.f * A * A, -0.8f * K * FMath::Sin(UE_PI * A)); }
		for (int32 i = Vezes(0.9f * K, DtLuta); i > 0; i--)
		{
			const V3 D = Solto().GetSafeNormal(1e-6f, V3(1, 0, 0)), P = C + D * Ale(2.f, 4.f), Lado = V3(-D.Y, D.X, 0) * 0.5f; const float Vida = Ale(0.28f, 0.5f); const V3 V = (C + (D + Lado) * 0.45f - P) / Vida; // chega torcendo, como água no ralo
			ADKEfeitos::FPontoOp O; O.Alfa = 0.2f; Fx.Poeira(P, V, Ar, Ale(0.35f, 0.8f), Vida, O);
		}
		for (int32 i = Vezes(0.35f * K, DtLuta); i > 0; i--) { const V3 D = Solto().GetSafeNormal(1e-6f, V3(1, 0, 0)); ADKEfeitos::FPontoOp O; O.Alfa = 0.22f; O.Cresce = 0.4f; Fx.Poeira(C + V3(D.X * 0.45f, D.Y * 0.45f, D.Z * 0.9f), D * -0.4f, Ar, Ale(0.3f, 0.5f), 0.3f, O); } // o ar espremido vira névoa na pele
		return;
	}
	if (const V3 V(DK::Dir(L->vel)); L->dashing && V.Size() > 24.f) // depressa, o ar se amontoa na frente e o corpo deixa riscos de vapor
	{
		const V3 D = V.GetSafeNormal(); const float K = L->rompeu ? 1.f : 0.45f; V3 A, B; D.FindBestAxisVectors(A, B); const V3 C = Pes + V3(0, 0, Alt * 0.55f);
		Fx.Entorta(C + D * 0.9f, 1.15f + 0.08f * FMath::Sin(t * 61.f), 1.5f * K); if (L->rompeu) Fx.Entorta(C - D * 1.4f, 2.f + 0.12f * FMath::Sin(t * 47.f), 0.9f);
		for (int32 i = Vezes(1.6f * K, DtLuta); i > 0; i--)
		{
			const float G = Ale(0, UE_TWO_PI); const V3 L2 = A * FMath::Cos(G) + B * FMath::Sin(G), P = C + L2 * Ale(0.35f, 0.8f) + D * Ale(-0.4f, 0.9f);
			if (i % 2) { ADKEfeitos::FPontoOp O; O.Alfa = 0.3f * K; O.Cresce = 1.6f; Fx.Poeira(P, V * 0.12f + L2 * 1.6f, Ar, Ale(0.22f, 0.45f), Ale(0.22f, 0.45f), O); } else { ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.15f, 0.3f); O.Larg = Ale(0.004f, 0.009f); O.G = 0; O.Brilho = 1.4f * K; Fx.Fagulha(P, V * 0.2f, Branco, O); }
		}
		return;
	}
	if (F > 0.02f) Fx.Vibra(Meio, 2.f, F * 0.6f, false, Cor, 0.13f); // raio, laser e cenas
}

/** som de pousar pela altura; teletransporte (rápido demais) e tombo não contam */
void ADKLutador::Pouso(float DtLuta)
{
	if (DtLuta <= 0.f) return;
	const double Z = GetActorLocation().Z / 100.0, Y = Z - L->chao(), Q = (YAntes - Z) / DtLuta; YAntes = Z;
	if (Y > 0.06) { Voou = FMath::Max(Voou, Y); if (Q < 120) Queda = FMath::Max(Q, Queda * FMath::Exp(-DtLuta * 2.5)); return; }
	if (Voou <= 0) return;
	const double V = Q < 120 ? FMath::Max(Q, Queda) : 0.0;
	if (Voou > 0.35 && V > 1 && !E(L->estado, { dk::Est::caido, dk::Est::arremessado, dk::Est::preso }) && !(L->estado == dk::Est::cine && L->jogo.cena && &L->jogo.cena->a != L)) { if (Som) Som->Tocar(V > (L->cfg.pesado ? 11 : 20) ? TEXT("pouso_forte") : TEXT("pouso")); if (V > 4) { TPouso = 0.f; bPousoForte = V > (L->cfg.pesado ? 11 : 20) && (L->cfg.heroi || L->cfg.pesado); if (L->cfg.pesado && bPousoForte && Efeitos) { const V3 P = Metros(GetActorLocation()); Efeitos->Po(P, 2.f); Efeitos->Pedra(P, 8, 0.8f, 7.f); Efeitos->PoRasteiro(P, DK::Cor("#a98663"), 5.f, 0.8f); L->jogo.tremor = FMath::Max(L->jogo.tremor, 0.45); } } }
	Voou = Queda = 0.0;
}

/** gargalhada: o peito sacode em salvas, com um respiro entre elas. t: desde que começou; Dura: quanto dura */
void ADKLutador::Risada(FDKPose& P, float t, float Dura)
{
	using namespace dkp; if (t < 0.f || t > Dura) return;
	const float K = FMath::Clamp(t * 5.f, 0.f, 1.f) * FMath::Clamp((Dura - t) * 5.f, 0.f, 1.f) * FMath::Clamp(1.6f + 2.2f * FMath::Sin(t * 3.4f), 0.f, 1.f), S = FMath::Sin(t * 31.f) * K;
	P[TroncoFrente] += S * 2.6f; P[CabecaFrente] -= S * 3.4f; P[QuadrilZ] += S * 0.5f; for (int32 l = 0; l < 2; l++) { P[OmbroSobe + l * PorLado] += FMath::Max(0.f, S) * 5.f; P[BracoFrente + l * PorLado] += S * 2.2f; P[Cotovelo + l * PorLado] -= S * 2.6f; }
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
		const dk::Cena* C = L->jogo.cena.get(); const bool bAtaca = C && &C->a == L;
		Tela->bSeco = C && !C->final && C->relogioAntes <= 0.0; // a cena abre num golpe com a imagem parada: ele já aparece encaixado
		if (bAtaca && !C->final && C->i == 0 && C->qual == dk::Cena::aco) // o soco no estômago: no clipe o braço cruza o próprio peito e some para a câmera, que está do lado dele
		{
			if (Tela->bSeco) X.Esquece();
			X.Mostra(TEXT("cena_soco"), A.Seq(TEXT("cena_soco"))->Em(C->mostrador(Entre)), 0.03f); FDKPose P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, -GetActorLocation().Z / Escala); return;
		}
		if (C && C->qual == dk::Cena::olhar_) // também feita à mão: ele transforma e olha; o rival queima, ajoelha e cai
		{
			const FString N = bAtaca ? TEXT("cena_olhar") : TEXT("cena_vitima_olhar"); const double Hora = C->mostrador(Entre); const FDKSequencia* Q = A.Seq(N);
			if (!Q) { X.Esquece(); Maos(DtLuta, nullptr); return; }
			FDKPose P = Q->Em(Hora); const float t = Relogio; P[TroncoFrente] += FMath::Sin(t * 1.7f) * 0.8f;
			const float K = bAtaca ? (C->i == 0 ? 1.f : C->i == 2 ? 0.7f : 0.f) : L->fogoNegro > 0 && Hora < 7.2 ? 1.8f : 0.f; // força ou desespero: treme inteiro
			if (K > 0.f) { P[QuadrilX] += FMath::Sin(t * 71.f) * 0.4f * K; P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * (bAtaca ? 67.f : 19.f) + l * 2) * (bAtaca ? 1.2f : 6.f) * K; P[Cotovelo + l * PorLado] += FMath::Sin(t * (bAtaca ? 79.f : 23.f) + l) * (bAtaca ? 1.4f : 6.f) * K; } }
			X.Mostra(N, P, 0.03f, C->t < 0.03); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, 0.f); return;
		}
		if (C && C->qual == dk::Cena::meteoro) // esta cena é toda feita à mão, para os dois
		{
			if (Tela->bSeco) X.Esquece();
			const FString N = FString(bAtaca ? TEXT("cena_meteoro") : TEXT("cena_vitima_meteoro")) + (C->final ? TEXT("_final") : TEXT("")); const double Hora = C->mostrador(Entre); const FDKSequencia* Q = A.Seq(N);
			if (!Q) { X.Esquece(); Maos(DtLuta, nullptr); return; } // conferir.py e o teste avisam se faltar
			FDKPose P = Q->Em(Hora); const float t = Relogio; P[TroncoFrente] += FMath::Sin(t * 1.7f) * 1.6f; P[CabecaFrente] -= FMath::Sin(t * 1.7f - 0.4f) * 1.2f; for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[BracoFrente + o] += FMath::Sin(t * 1.7f - 0.6f + l) * 1.8f; P[CoxaFrente + o] += FMath::Sin(t * 1.3f + l * 1.9f) * 2.f; P[Joelho + o] += FMath::Sin(t * 1.3f - 0.7f + l * 1.9f) * 2.5f; }
			float K = 0.f; if (!C->final) K = bAtaca ? C->i == 3 ? 0.4f : C->i == 4 ? 0.8f : C->i == 5 ? 1.3f : 0.f : C->i == 1 ? 0.8f : C->i == 5 ? 2.2f : 0.f; else if (C->i == 0) K = 1.3f; // força: treme inteiro
			if (K > 0.f) { P[QuadrilX] += FMath::Sin(t * 71.f) * 0.5f * K; P[TroncoFrente] += FMath::Sin(t * 59.f) * 0.7f * K; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += FMath::Sin(t * 67.f + l * 2) * 1.2f * K; P[Cotovelo + l * PorLado] += FMath::Sin(t * 79.f + l) * 1.4f * K; } }
			if (bAtaca) Risada(P, static_cast<float>(C->final ? Hora < 1.9 ? Hora - 1.0 : Hora - 7.9 : Hora - 10.6), C->final && Hora < 1.9 ? 0.9f : 1e9f);
			// longe do chão os pés se soltam; dentro do buraco o chão é onde ele está, e não o de cima
			const float Alto = static_cast<float>(GetActorLocation().Z) * 0.01f; if (const float Solta = FMath::SmoothStep(0.15f, 1.2f, Alto); Solta > 0.f) { FDKPose No = P; X.PernasNoAr(No); P.Rumo(No, Solta); }
			X.Mostra(N, P, 0.03f); P = X.Fim(DtLuta, false); Maos(DtLuta, &P); Tela->Mostrar(P, FMath::Min(0.f, -Alto * 100.f / Escala)); return;
		}
		// os clipes começam na pose de repouso e só nos primeiros quadros chegam à da cena
		const double Hora = C ? (C->final ? C->mostrador(Entre) : FMath::Max(C->mostrador(Entre), bAtaca && C->qual == dk::Cena::tempestade ? 0.034 : 0.067)) : 0.0;
		if (C) Tela->Marcar(Anim(FString(bAtaca ? TEXT("Cena_") : TEXT("Cena_Vitima_")) + UTF8_TO_TCHAR(C->nomeCena()) + (C->final ? TEXT("_Final") : TEXT(""))), Hora, 0.06f);
		X.Esquece(); Maos(DtLuta, nullptr); return;
	}

	Tela->bSeco = false;

	// o movimento de verdade, venha do jogador ou de um empurrão
	FDKSituacao S; const dk::V& D = L->dir; const double Vx = -L->vel.x * D.z + L->vel.z * D.x, Vf = L->vel.ponto(D);
	S.Vel = FVector(Vx, Vf, L->vel.y).GetClampedToMaxSize(90.0); S.RumoMundo = FMath::RadiansToDegrees(FMath::Atan2(L->vel.z, L->vel.x));
	const bool bInvestindo = L->estado == Est::especial && T >= 0.8, bLivre = E(L->estado, { Est::livre, Est::espera }), bPerto = L->estado == Est::ataque && L->aprox > 0.05 && T < 0.05; TChega = bPerto ? TChega + DtLuta : 0.f;
	const bool bChega = bPerto && (bAr || TChega > 0.12f); // de perto, chega já armando o golpe; de longe, dispara
	S.bAr = bAr; S.bHeroi = L->cfg.heroi; S.bEsquiva = bLivre && L->passo > 0; S.bRapido = bInvestindo || bChega || (L->estado == Est::livre && (L->dashing || S.Vel.Size() > 24.0)); S.bTurbo = bInvestindo || L->dragao > 0;
	S.Altura = GetActorLocation().Z / 100.0 - L->chao(); S.Ator = FTransform(GetActorRotation(), GetActorLocation()); S.Escala = Escala;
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
			P = X.Chao(X.Descanso(Descansa), X.CruzaBracos() ? Descansa : 0.f);
			if (TPouso < 0.62f) if (const float K = (1.f - X.Andando()) * (1.f - FMath::SmoothStep(bPousoForte ? 0.34f : 0.16f, bPousoForte ? 0.62f : 0.5f, TPouso)); K > 0.f) P.Rumo(Seq(bPousoForte ? TEXT("pousa_forte") : TEXT("pousa"), TPouso), K);
		}
		const bool bPousoNovo = !bVoa && TPouso < PousoVisto; PousoVisto = TPouso; // o tombo do pouso entra suave mesmo se o voo acabou um quadro antes
		const bool bTiroNovo = L->tRajada < TiroVisto && L->tRajada < 0.4; TiroVisto = static_cast<float>(L->tRajada); // cada tiro troca de braço: sai do braço anterior sem pulo
		if (L->tRajada < 0.4) // tiro solto: só o tronco, as pernas seguem no que estavam fazendo
		{
			const float K = 1.f - FMath::SmoothStep(0.2f, 0.4f, static_cast<float>(L->tRajada)); FDKPose Q = L->cfg.olhos ? X.Pose(TEXT("olhos_fogo")) : Seq(L->cfg.fogo && L->grande ? TEXT("lanca") : L->cfg.esfera && L->grande ? TEXT("lanca_esfera") : TEXT("tiro"), L->tRajada);
			if (!L->cfg.olhos && !L->maoAlt && !(L->cfg.esfera && L->grande)) Q = Q.Espelho(); FDKMovimento::Tronco(P, Q, L->cfg.olhos ? K * 0.6f : K); Mira = K; // a esfera sai sempre da direita
		}
		X.Mostra(bVoa ? TEXT("voo") : TEXT("chao"), P, bTiroNovo ? 0.022f : bVoa ? (S.bEsquiva ? 0.03f : 0.055f) : 0.06f, bTiroNovo || bPousoNovo);
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (bChega) { X.Mostra(TEXT("voo"), X.Voo(), 0.05f); GolpeVisto = nullptr; break; } // ainda chegando perto
		const dk::Golpe& G = *L->golpe; const std::string& Id = G.id; const auto Dados = DK::Dados(); const auto It = Dados->golpes.find(Id); const dk::Golpe& Base = It != Dados->golpes.end() ? It->second : Dados->investida; const double B = Base.bateAnim, Dur = Base.durAnim;
		// golpe carregado ou de perseguição tem outro tempo: o movimento estica para o impacto cair na mesma hora
		// arma devagar, solta de uma vez e demora a sair do impacto
		const double Q = T < G.bate ? FMath::Pow(FMath::Max(T, 0.0) / FMath::Max(G.bate, 0.001), 1.5) * B : B + FMath::Pow(FMath::Min((T - G.bate) / FMath::Max(G.dur - G.bate, 0.001), 1.0), 1.25) * (Dur - B);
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
	case Est::ki: if (!L->cfg.usaKi) // sem ki: um joelho e o punho no chão, a cabeça sobe com a barra; no ar, peito aberto e punhos fechados
	{
		const float Cheio = FMath::Clamp(static_cast<float>(L->ki / L->jogo.R.ki), 0.f, 1.f), Ergue = FMath::SmoothStep(0.f, 1.f, Cheio) * FMath::SmoothStep(0.3f, 1.f, static_cast<float>(T)); FDKPose P = X.Pose(bAr ? TEXT("concentra_ar") : TEXT("concentra_chao"));
		P[CabecaFrente] -= Ergue * (bAr ? 26.f : 44.f); P[TroncoFrente] -= Ergue * (bAr ? 8.f : 0.f); Treme(P, (bAr ? 0.5f : 0.25f) + 0.5f * Cheio); if (bAr) P[QuadrilZ] += FMath::Sin(Relogio * 2.2f) * 2.f;
		Poe(bAr ? TEXT("concentra_ar") : TEXT("concentra_chao"), P, bAr ? 0.07f : 0.05f, false, bAr ? 0.6f : 0.f); break;
	}
	[[fallthrough]];
	case Est::onda: { FDKPose P = Seq(TEXT("ki"), T); Treme(P, T < 0.27 ? 0.6f : 1.4f + 0.7f * FMath::Sin(Relogio * 7.f)); P[TroncoFrente] += FMath::Sin(Relogio * 6.f) * 2.f; Poe(TEXT("ki"), P, 0.045f); break; }
	case Est::transformando: // de cabeça baixa enquanto junta; ergue o rosto com o olho aceso e abre o peito quando o raio cai
	{
		const float t = static_cast<float>(T), Raio = static_cast<float>(L->jogo.R.transRaio); FDKPose P;
		if (t < Raio) { P = X.Minha(TEXT("repouso")); for (int32 i = BracoFrente; i <= MaoDobra; i++) P[dkp::E(i)] = P[dkp::D(i)]; P[TroncoFrente] -= 5.f * FMath::SmoothStep(Raio - 1.5f, Raio, t); } // braços soltos ao lado do corpo: nada tampa o rosto
		else P = Seq(TEXT("ki"), 0.27f + (t - Raio));
		Treme(P, t < Raio ? 0.1f + 0.3f * FMath::Max(0.f, t - static_cast<float>(L->jogo.R.transDois)) : 1.6f); // a câmera está a um palmo do rosto: treme pouco
		P[CabecaFrente] += 14.f * (1.f - FMath::SmoothStep(0.5f, 1.5f, t)); Poe(t < Raio ? TEXT("transforma0") : TEXT("transforma1"), P, 0.05f); break;
	}
	case Est::puxar: // estende a palma, segura a força e fecha a mão quando o rival vem
	{
		const float Pr = static_cast<float>(L->jogo.R.puxaPrep); FDKPose P = Seq(T < Pr ? TEXT("raio_carga") : TEXT("raio_fogo"), T < Pr ? T * 1.8f : T - Pr); Treme(P, T < Pr ? 0.4f : 1.4f); Mira = T < Pr ? 0.f : 1.f; Poe(T < Pr ? TEXT("puxa0") : TEXT("puxa1"), P, 0.035f); break;
	}
	case Est::negras: { const bool bFogo = T > L->jogo.R.negrasPrep; FDKPose P = Seq(bFogo ? TEXT("olhos_fogo") : TEXT("olhos_carga"), bFogo ? T - L->jogo.R.negrasPrep : T); Treme(P, bFogo ? 1.4f : 0.6f); Mira = 0.6f; Poe(bFogo ? TEXT("negras1") : TEXT("negras0"), P, 0.04f); break; }
	case Est::bola: if (L->cfg.esfera) { FDKPose P = Seq(TEXT("esfera"), T); Treme(P, 0.4f + 0.7f * FMath::Min(1.f, static_cast<float>(T) / 1.25f)); Poe(TEXT("esfera"), Andando(P), 0.05f); break; }
	{ FDKPose P = Seq(L->cfg.fogo ? TEXT("bola") : TEXT("raio_carga"), T); Treme(P, 0.8f); Poe(TEXT("bola"), P, 0.05f); break; }
	case Est::metralha: { FDKPose P = Seq(TEXT("tiro"), 0.03f + TMao); if (!L->maoAlt) P = P.Espelho(); for (int32 l : { 0, PorLado }) if ((l == 0) != L->maoAlt) { P[BracoFrente + l] = 66.f; P[BracoAbre + l] = 26.f; P[Cotovelo + l] = 72.f; P[MaoTorce + l] = -20.f; P[MaoDobra + l] = 55.f; } P[QuadrilGira] *= 0.35f; P[TroncoGira] *= 0.7f; P[CabecaGira] = -(P[QuadrilGira] + P[TroncoGira]); Mira = 1.f; Poe(TEXT("metralha"), P, 0.02f); break; }
	case Est::trovao:
		Mira = 0.5f;
		if (!L->golpeT || L->golpeT->fase == 0) { FDKPose P = X.Pose(TEXT("trovao_prepara")); Treme(P, 1.f); Poe(TEXT("trovao0"), P, 0.06f); }
		else if (L->golpeT->fase == 1) { bNoChao = false; X.Mostra(TEXT("trovao1"), X.Pose(TEXT("trovao_corre")), 0.02f); }
		else Poe(TEXT("trovao2"), Seq(TEXT("trovao_corta"), L->golpeT->t), 0.015f);
		break;
	case Est::agarrar: Poe(TEXT("agarra"), Seq(TEXT("agarra"), T), 0.035f); break;
	case Est::agarrando: if (L->cfg.arrasta) { bNoChao = false; FDKPose P = L->arrasto > 0 ? X.Pose(TEXT("arrasta")) : Seq(TEXT("arrasta"), T); if (L->arrasto > 0) { Treme(P, 2.f); P[QuadrilZ] += FMath::Sin(Relogio * 23.f) * 1.5f; } X.Mostra(L->arrasto > 0 ? TEXT("arrasta1") : TEXT("arrasta0"), P, 0.03f); break; }
		Poe(TEXT("agarrando"), Seq(TEXT("agarrando"), T), 0.04f); break;
	case Est::laser: { FDKPose P = Seq(TEXT("olhos_fogo"), T); Treme(P, 0.9f); Mira = 0.8f; Poe(TEXT("laser"), Andando(P), 0.035f); break; }
	case Est::raio:
	{
		const TCHAR* Jeito = L->cfg.olhos ? TEXT("olhos") : L->cfg.espada ? TEXT("espada") : L->cfg.peito ? TEXT("peito") : TEXT("raio"); const bool bFogo = L->raio && L->raio->fogo; if (!bFogo) TFogo = 0.f; else TFogo += DtLuta;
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
		if (L->alvo->cfg.arrasta && L->alvo->estado == Est::agarrando && L->alvo->arrasto > 0) // de costas no chão, esfregado
		{
			bNoChao = false; SocoVisto = L->alvo->nBate; FDKPose P = X.Pose(TEXT("arrastado")); const float t = Relogio; P[QuadrilZ] += FMath::Abs(FMath::Sin(t * 27.f)) * 4.f; P[QuadrilGira] += FMath::Sin(t * 11.f) * 4.f; P[TroncoFrente] += FMath::Sin(t * 31.f) * 4.f;
			for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 19.f + l * 2.6f) * 16.f; P[Joelho + o] += FMath::Sin(t * 19.f - 1.f + l * 2.6f) * 18.f; P[BracoFrente + o] += FMath::Sin(t * 23.f + l * 2.f) * 9.f; }
			X.Mostra(TEXT("arrastado"), P, 0.035f); break;
		}
		if (L->alvo->nBate != SocoVisto) { SocoVisto = L->alvo->nBate; if (SocoVisto) Tremeu = 1.f; }
		const bool bGira = L->alvo->estado == Est::agarrando && L->alvo->t > 1.0; bNoChao = false; FDKPose P = X.Pose(bGira ? TEXT("arremesso_voa") : TEXT("preso")); const float t = Relogio;
		P[TroncoFrente] += Tremeu * 26.f; P[QuadrilFrente] -= Tremeu * 12.f; P[TroncoLado] += Tremeu * 14.f; P[CabecaFrente] += Tremeu * 18.f;
		for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; P[CoxaFrente + o] += FMath::Sin(t * 9.f + l * 2.6f) * 17.f + Tremeu * 24.f; P[Joelho + o] += FMath::Sin(t * 9.f - 1.f + l * 2.6f) * 20.f; P[BracoFrente + o] += FMath::Sin(t * 11.f + l) * 4.f; }
		X.Mostra(bGira ? TEXT("preso1") : TEXT("preso0"), P, 0.05f); break;
	}
	case Est::vitoria:
		if (bAr) X.Mostra(TEXT("voo"), X.Voo(), 0.1f);
		else { const bool bRi = L->cfg.furia && T < 3.5; FDKPose P = bRi ? Seq(TEXT("vitoria_raff"), T) : L->cfg.espada && T < 1.9 ? Seq(TEXT("vitoria_boris"), T) : X.Minha(TEXT("repouso")); if (bRi) Risada(P, T - 0.45f, 2.3f); X.Vida(P, 1.f, X.CruzaBracos() ? 1.f : 0.f); X.Mostra(TEXT("vitoria"), P, 0.14f); }
		break;
	default: break;
	}

	FDKPose P = X.Fim(DtLuta, bNoChao);
	if (const float K = Inclina * Mira; K != 0.f)
	{
		if (bAr) { P[QuadrilFrente] -= K; }
		else { P[QuadrilFrente] -= K * 0.15f; P[TroncoFrente] -= K * 0.5f; P[CabecaFrente] -= K * 0.3f; for (int32 l = 0; l < 2; l++) { P[BracoFrente + l * PorLado] += K * 0.35f; if (P[Planta + l * PorLado] < 0.5f) P[CoxaFrente + l * PorLado] += K * 0.6f; } }
	}
	Maos(DtLuta, &P);
	Tela->Mostrar(P, -GetActorLocation().Z / Escala);
}

/** a mão conta a mesma história do corpo: solta quando ele descansa, fechada com força quando bate ou junta energia, viva no vento quando voa */
void ADKLutador::Maos(float DtLuta, FDKPose* P)
{
	using dk::Est; using namespace dkp;
	UDKAnim* Tela = Cast<UDKAnim>(Malha->GetAnimInstance()); if (!Tela || !Tela->Dedos.Tem()) return;
	auto M = [](const TCHAR* N) -> const FDKMao& { return FDKMao::Pegar(N); };
	auto Mistura = [&M](const TCHAR* De, const TCHAR* Para, float K) { FDKMao R = M(De); R.Rumo(M(Para), FMath::Clamp(K, 0.f, 1.f)); return R; };
	const float t = Relogio, tE = static_cast<float>(T);
	struct { FDKMao Forma; float Pressa, Forca, Dobra, Torce; } Q[2] = { { M(TEXT("punho")), 34.f, 0.f, 0.f, 0.f }, { M(TEXT("punho")), 34.f, 0.f, 0.f, 0.f } }; // Forca: aperta e treme
	auto Duas = [&Q](const FDKMao& F, float Pressa, float Forca = 0.f) { for (auto& X : Q) { X.Forma = F; X.Pressa = Pressa; X.Forca = Forca; } };
	auto Uma = [&Q](int32 l, const FDKMao& F, float Pressa, float Forca = 0.f) { Q[l].Forma = F; Q[l].Pressa = Pressa; Q[l].Forca = Forca; };
	/** respira: os dedos abrem e fecham devagar, um depois do outro */
	auto Respira = [&](float K, float Ritmo) { for (int32 l = 0; l < 2; l++) for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * Ritmo - k * 0.55f + l * 1.9f) + 0.4f * FMath::Sin(t * Ritmo * 0.43f + k * 1.3f + l); Q[l].Forma.Dobra(k, S * 3.f * K, S * 4.5f * K, S * 3.f * K); } };
	auto Voando = [&]()
	{
		const FVector V = Mov.VelDoVoo(), A = Mov.Acel; const float R = V.Size(), C = Mov.Rapido(), Tb = Mov.NoTurbo(), U = FMath::SmoothStep(1.f, 12.f, R);
		const FVector D = R > 1.f ? V / R : FVector(0, 1, 0), Dir = FVector(D.Y, -D.X, 0).GetSafeNormal();
		const float Vai = FVector::DotProduct(A, D), Curva = FMath::Clamp(static_cast<float>(FVector::DotProduct(A, Dir)) / 90.f, -1.f, 1.f), Arranca = FMath::SmoothStep(35.f, 130.f, Vai), Freia = FMath::Clamp(-Vai / 80.f, 0.f, 1.f);
		for (int32 l = 0; l < 2; l++)
		{
			const float Dentro = FMath::Clamp(Curva * (l ? -1.f : 1.f), -1.f, 1.f); // 1: a mão do lado de dentro da curva
			FDKMao F = M(TEXT("relaxa")); F.Rumo(M(TEXT("palma")), U * 0.4f * (1.f - C)); // devagar, a mão solta sente o ar
			F.Rumo(Mistura(TEXT("faca"), TEXT("punho"), L->cfg.pesado ? 1.f : FMath::SmoothStep(0.3f, 0.9f, Tb)), C * 0.92f); F.Rumo(M(TEXT("punho")), Arranca * 0.9f); // depressa ela afina; na arrancada e no turbo fecha
			F.Rumo(M(TEXT("aberta")), FMath::Max(Freia, FMath::Max(0.f, Dentro) * 0.9f)); // freio e leme: abre contra o vento
			F.Rumo(M(TEXT("pronta")), FMath::Max(0.f, -Dentro) * 0.6f);
			for (int32 k = 0; k < 4; k++)
			{
				const float Onda = FMath::Sin(t * 1.5f - k * 0.6f + l * 2.1f) * (1.f - C), Vento = (FMath::Sin(t * 27.f - k * 1.7f + l) + 0.6f * FMath::Sin(t * 43.f + k * 2.3f)) * U * (1.f - 0.75f * Tb), Sobe = FMath::Clamp(static_cast<float>(A.Z) * 0.12f, -9.f, 12.f);
				F.Dobra(k, Onda * 6.f + Vento * 1.3f + Sobe, Onda * 8.f + Vento * 2.4f + Sobe, Onda * 5.f + Vento * 3.f);
			}
			Q[l].Forma = F; Q[l].Pressa = FMath::Lerp(9.f, 17.f, C); Q[l].Forca = Tb * C * 0.5f;
			Q[l].Dobra = FMath::Clamp(Vai * 0.16f, -22.f, 16.f) - FMath::Max(0.f, Dentro) * 20.f + FMath::Sin(t * 1.5f + l * 2.1f - 0.7f) * 6.f * (1.f - C); Q[l].Torce = Curva * (l ? -1.f : 1.f) * 16.f;
		}
	};
	const bool bBainha = L->cfg.espada && !bFora;

	/** a esquerda descansa na boca da bainha: segura firme, solta um pouco quando ele relaxa */
	auto NaBainha = [&](float K) { if (!bBainha || K <= 0.f) return; FDKMao F = M(TEXT("bainha")); for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * 1.3f - k * 0.7f) * (0.5f + Descansa); F.Dobra(k, S * 1.5f - Descansa * 3.f, S * 3.f - Descansa * 4.f, S * 3.f); } Q[1].Forma.Rumo(F, K); Q[1].Dobra *= 1.f - K; Q[1].Torce *= 1.f - K; };

	switch (L->estado)
	{
	case Est::livre: case Est::espera:
	{
		const bool bVoa = L->noAr() || Mov.Rapido() > 0.15f || (L->passo > 0 && L->estado == Est::livre);
		if (bVoa) { Voando(); NaBainha((1.f - FMath::SmoothStep(3.f, 14.f, static_cast<float>(Mov.VelDoVoo().Size()))) * (1.f - Mov.Rapido())); }
		else
		{
			const float Corre = Mov.Andando(); const bool bCintura = L->cfg.heroi; // o herói descansa de punhos na cintura
			Duas(Mistura(TEXT("pronta"), bCintura ? TEXT("punho") : TEXT("relaxa"), Descansa), 9.f, bCintura ? 0.3f * Descansa : 0.f); Respira((1.f - 0.5f * Corre) * (bCintura ? 1.f - 0.8f * Descansa : 1.f), 1.7f);
			if (Mov.CruzaBracos()) Q[1].Forma.Rumo(M(TEXT("punho")), Descansa); // de braços cruzados, a esquerda se fecha embaixo do braço
			if (Corre > 0.02f) for (auto& X : Q) X.Forma.Rumo(M(TEXT("punho")), Corre * 0.45f);
			NaBainha(1.f - Corre);
			if (TPouso < 0.35f) Uma(0, Mistura(TEXT("punho"), TEXT("aberta"), bPousoForte ? 0.f : 0.7f), 24.f);
		}
		if (L->tRajada < 0.4 && !L->cfg.olhos) { const int32 l = L->maoAlt || (L->cfg.esfera && L->grande) ? 0 : 1; const float K = static_cast<float>(L->tRajada); Uma(l, Mistura(TEXT("aberta"), TEXT("palma"), K * 5.f), 45.f, 0.6f * (1.f - K * 2.5f)); if (L->cfg.fogo && L->grande) Q[1 - l] = Q[l]; else Uma(1 - l, M(TEXT("punho")), 26.f); } // o ki sai da palma; a bola grande, das duas
		break;
	}
	case Est::ataque:
	{
		if (!L->golpe) break;
		if (L->aprox > 0.05 && T < 0.05) { Voando(); break; }
		const dk::Golpe& G = *L->golpe; const float Bate = G.bate, Pico = FMath::Exp(-FMath::Square((tE - Bate) / 0.09f)); // a força toda na hora do impacto
		Duas(M(TEXT("punho")), 46.f, 0.35f + Pico);
		const int32 l = G.membro == "handL" ? 1 : 0; const bool bMao = G.membro == "handL" || G.membro == "handR";
		if (bMao && !G.esp && (G.efeito == "fogo" || (G.efeito == "ki" && L->cfg.duasMaos))) { const FDKMao F = Mistura(TEXT("garra"), TEXT("aberta"), (tE - Bate * 0.6f) / FMath::Max(0.02f, Bate * 0.4f)); Duas(F, 42.f, 0.4f + Pico); }
		else if (bMao && G.id.rfind("palma", 0) == 0) Uma(l, Mistura(TEXT("pronta"), TEXT("palma"), tE / FMath::Max(0.02f, Bate * 0.7f)), 50.f, 0.2f + Pico);
		if (G.id == "saque" && tE < Bate * 0.55f) Uma(1, M(TEXT("bainha")), 40.f, 0.5f); // segura a bainha para a lâmina sair
		const float Volta = FMath::SmoothStep(Bate + 0.12f, FMath::Max(Bate + 0.2f, static_cast<float>(G.dur)), tE); for (auto& X : Q) { X.Forma.Rumo(M(TEXT("pronta")), Volta * 0.6f); X.Forca *= 1.f - Volta; }
		break;
	}
	case Est::segurando: Duas(M(TEXT("punho")), 30.f, FMath::Min(1.6f, 0.5f + tE * 1.3f)); break;
	case Est::defesa: Duas(M(TEXT("punho")), 30.f, TGuarda < 0.3f ? 1.2f : 0.35f); break;
	case Est::percepcao: Duas(M(TEXT("faca")), 12.f); Respira(1.6f, 2.3f); break;
	case Est::ki: case Est::onda: case Est::transformando: Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.1f) / 0.16f), 30.f, tE < 0.1f ? 0.5f : 1.f + 0.35f * FMath::Sin(t * 7.f)); break;
	case Est::bola: Duas(M(TEXT("garra")), 22.f, 1.f); if (L->cfg.esfera) { Uma(0, Mistura(TEXT("garra"), TEXT("aberta"), tE * 2.f), 22.f, 0.9f); Uma(1, M(TEXT("punho")), 22.f, 0.8f); } break;
	case Est::puxar: Uma(0, Mistura(TEXT("aberta"), TEXT("garra"), (tE - 0.3f) * 4.f), 34.f, 1.f); Uma(1, M(TEXT("punho")), 26.f, 0.6f); break;
	case Est::negras: Duas(Mistura(TEXT("garra"), TEXT("punho"), tE * 2.f), 26.f, 1.f); break;
	case Est::metralha: { const int32 l = L->maoAlt ? 0 : 1; Uma(l, M(TEXT("aberta")), 55.f, 0.8f); Uma(1 - l, M(TEXT("palma")), 40.f, 0.3f); break; }
	case Est::trovao: Duas(M(TEXT("punho")), 34.f, 0.8f); if (L->cfg.espada && (!L->golpeT || L->golpeT->fase == 0)) { Uma(0, M(TEXT("espada")), 22.f, 0.9f); Uma(1, M(TEXT("bainha")), 22.f, 0.5f); } break; // a direita procura o cabo, a esquerda segura a bainha
	case Est::agarrar: Uma(0, M(TEXT("punho")), 30.f, 0.4f); Uma(1, Mistura(TEXT("aberta"), TEXT("garra"), tE * 5.f), 34.f, 0.5f); break;
	case Est::agarrando: Uma(0, M(TEXT("punho")), 36.f, 0.9f); Uma(1, M(TEXT("bainha")), 36.f, 0.9f); break;
	case Est::laser: case Est::sopro: Duas(M(TEXT("punho")), 26.f, 0.8f); break;
	case Est::raio: if (L->cfg.olhos && L->raio && !L->raio->fogo) { Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.12f) / 0.4f), 22.f, 0.5f + 1.4f * FMath::Min(1.f, tE / 0.75f)); break; } // concentra: a mão crispa e vai se fechando com força até o disparo
		if (L->cfg.duasMaos || L->cfg.peito) { if (L->raio && L->raio->fogo) Duas(M(TEXT("aberta")), 48.f, 1.1f); else Duas(M(TEXT("garra")), 24.f, 0.5f + FMath::Min(1.f, tE)); break; } // as duas mãos em concha seguram a energia e se abrem no disparo
		Duas(M(TEXT("punho")), 30.f, L->raio && L->raio->fogo ? 1.3f : 0.4f + FMath::Min(1.f, tE)); break;
	case Est::especial: if (tE >= 0.8f) Duas(M(TEXT("punho")), 34.f, 1.f); else Duas(Mistura(TEXT("garra"), TEXT("punho"), (tE - 0.34f) / 0.14f), tE < 0.34f ? 20.f : 36.f, 0.9f + tE * 1.5f); break; // raiva: a mão crispa e esmaga o ar
	case Est::congelado: DtLuta = 0.f; Duas(M(TEXT("garra")), 60.f); break;
	case Est::atingido: Duas(Mistura(TEXT("aberta"), TEXT("pronta"), (TDor - 0.08f) * 3.f), TDor < 0.08f ? 40.f : 14.f); break; // a dor abre a mão num susto
	case Est::arremessado: Duas(M(TEXT("relaxa")), 14.f); Respira(3.f, 11.f); break;
	case Est::caido: if (!L->derrotado() && T > 0.45) Duas(Mistura(TEXT("palma"), TEXT("pronta"), (tE - 0.75f) * 4.f), 16.f); else { Duas(M(TEXT("relaxa")), 7.f); Respira(0.6f, 1.6f); } break;
	case Est::preso: Duas(M(TEXT("garra")), 24.f, 0.7f); Respira(2.f, 9.f); break;
	case Est::vitoria: if (L->noAr()) Voando(); else if (L->cfg.heroi) Duas(M(TEXT("punho")), 12.f, 0.3f); else { Duas(M(TEXT("relaxa")), 8.f); Respira(1.f, 1.7f); NaBainha(1.f); } break;
	case Est::cine:
		if (const dk::Cena* C = L->jogo.cena.get(); C && C->qual == dk::Cena::meteoro)
		{
			const int32 i = C->i; const bool bF = C->final;
			if (&C->a != L) { if (!bF && (i == 4 || i == 5)) Duas(M(TEXT("aberta")), 26.f, 1.4f); else { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); } }
			else if (!bF && i == 1) { Uma(0, M(TEXT("punho")), 34.f, 0.8f); Uma(1, M(TEXT("garra")), 34.f, 1.f); } // a esquerda segura o rosto
			else if (bF ? i == 1 : i == 3 || i == 4) { Uma(0, Mistura(TEXT("garra"), TEXT("aberta"), 0.6f), 26.f, 0.9f); Uma(1, M(TEXT("punho")), 24.f, 0.6f); }
			else if (i == 5 || (bF && i == 0)) Duas(M(TEXT("aberta")), 30.f, 1.3f);
			else if (i == 6 || (bF && i > 1)) { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.5f), 14.f, 0.4f); Respira(1.f, 1.7f); }
			else Duas(M(TEXT("punho")), 26.f, 0.8f);
		}
		else if (C && &C->a != L) { Duas(Mistura(TEXT("garra"), TEXT("relaxa"), 0.35f), 16.f, 0.4f); Respira(2.f, 7.f); }
		else if (C && C->qual == dk::Cena::flash && (C->final ? C->i < 2 : C->i >= 2 && C->i <= 4)) Duas(Mistura(TEXT("garra"), TEXT("aberta"), C->final || C->i == 4 ? 1.f : 0.6f), 30.f, 1.2f); // uma esfera em cada mão, junta as duas e solta o raio
		else if (C && C->qual == dk::Cena::flash && C->final) { Uma(0, M(TEXT("relaxa")), 20.f); Uma(1, M(TEXT("punho")), 20.f); } // desce de braços cruzados
		else Duas(M(TEXT("punho")), 26.f, 0.8f);
		break;
	default: break;
	}
	if (bFora && L->estado != Est::congelado) { const bool bCorta = L->estado != Est::livre; const float Deita = FMath::RadiansToDegrees(Malha->GetSocketTransform("EspadaMao", RTS_ParentBoneSpace).GetRotation().AngularDistance(CaboReto)) / 36.f; Uma(0, Mistura(TEXT("espada"), TEXT("espada_fio"), Deita), 48.f, FMath::Max(bCorta ? 0.7f : 0.2f, Q[0].Forca)); Q[0].Dobra = Q[0].Torce = 0.f; } // o cabo não escapa da mão
	else if (bBainha && L->estado == Est::ataque && L->golpe && L->golpe->esp) Uma(0, M(TEXT("espada")), 48.f, 0.5f);

	for (int32 l = 0; l < 2; l++)
	{
		if (DtLuta > 0.f || !Dedos[l].bTemPose) Dedos[l].Passo(DtLuta, Q[l].Forma, Q[l].Pressa, Q[l].Dobra, Q[l].Torce);
		if (P) { (*P)[MaoDobra + l * PorLado] += Dedos[l].Dobra; (*P)[MaoTorce + l * PorLado] += Dedos[l].Torce; }
	}
	// a força aparece por cima da mola: aperta mais um pouco e treme leve, cada dedo no seu ritmo
	FDKMao Fim[2] = { Dedos[0].Agora, Dedos[1].Agora };
	for (int32 l = 0; l < 2; l++)
	{
		Aperto[l] += (Q[l].Forca - Aperto[l]) * DK::Amort(18.f, DtLuta); const float K = FMath::Clamp(Aperto[l], 0.f, 2.2f);
		for (int32 k = 0; k < 4; k++) { const float S = FMath::Sin(t * 73.f + k * 2.1f + l * 1.3f) + 0.7f * FMath::Sin(t * 97.f + k * 3.7f + l * 2.9f), Fecha = FMath::Clamp(Fim[l].V[k * 4 + 1] / 90.f, 0.f, 1.f); Fim[l].Dobra(k, K * (Fecha * 1.5f + S * 0.8f), K * (Fecha * 1.f + S * 1.1f), K * S * 0.9f); }
	}
	Tela->MostrarMaos(Fim[0], Fim[1]);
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
	if (L->cfg.peito) return Osso("Spine2") + GetActorForwardVector() * 34.0 * Escala + FVector(0, 0, 4.0);
	return L->cfg.duasMaos ? (Osso("RightHand") + Osso("LeftHand")) * 0.5 : Osso("RightHand");
}

void ADKLutador::FeixeDosOlhos(const V3& Fim, float Comp, float Larg, float Tempo)
{
	if (Comp <= 0.f) // concentrando: quem conta é a pele em brasa (CalorDosOlhos). Esfera ou luz forte em cima do olho lavam o rosto e escondem o calor e as veias
	{
		const V3 O = (Metros(Olho(1)) + Metros(Olho(-1))) * 0.5f; const FLinearColor C = DK::Cor(L->cfg.corRaio); Efeitos->Luz(O + (Fim - O).GetSafeNormal() * 0.6f, V3(C.R, C.G, C.B), 1.2f * Larg, 5.f); return;
	}
	for (int32 i = 0; i < 2; i++) { const V3 O = Metros(Olho(i ? -1 : 1)), D = Fim - O; Efeitos->Raio(O, D, D.Size(), Larg * 0.1f, Tempo + i, DK::Cor(L->cfg.corRaio), L->lado * 0.37f + i * 0.5f, 14.f * Larg / 0.62f); }
}

void ADKLutador::Queimando(float DtLuta)
{
	const float Resta = static_cast<float>(L->fogoNegro); const bool bPegou = Resta > FogoVisto + 0.05f; FogoVisto = Resta;
	const dk::Cena* Ce = L->jogo.cena.get(); const bool bOlhar = Ce && Ce->qual == dk::Cena::olhar_ && &Ce->v == L; if (!bOlhar && (Ce || L->estado == dk::Est::cine)) return; // nas cenas o fogo some, menos no Olhar Negro
	static const FName Lugares[] = { "Hips", "Spine1", "Spine2", "Spine2", "Neck", "LeftArm", "RightArm", "LeftForeArm", "RightForeArm", "LeftUpLeg", "RightUpLeg", "LeftLeg", "RightLeg" }; ADKEfeitos& Fx = *Efeitos;
	const float F = FMath::Min(1.f, Resta / 1.2f), Alt = L->cfg.altura; const V3 Pes = Metros(GetActorLocation()), Vai(DK::Dir(L->vel)), Meio = Pes + V3(0, 0, Alt * 0.55f), Olhar = (V3(DK::Dir(L->jogo.camera)) - Meio).GetSafeNormal();
	const V3 Leva = Vai * 0.55f; // o fogo acompanha o corpo e fica um pouco para trás
	for (int32 i = Vezes(0.95f * F, DtLuta); i > 0; i--) // no corpo: metade na frente, metade por trás, e o corpo aparece no meio
	{
		const V3 P = Metros(Osso(Lugares[FMath::RandHelper(UE_ARRAY_COUNT(Lugares))])); Fx.Negra(P + Solto() * 0.1f + Olhar * (FMath::RandBool() ? 0.24f : -0.2f) - V3(0, 0, 0.16f), Leva + V3(Ale(-0.25f, 0.25f), Ale(-0.25f, 0.25f), Ale(0.8f, 1.7f)), Ale(0.5f, 0.92f), Ale(0.5f, 0.85f), Ale(0.7f, 1.2f));
	}
	if (L->pos.y < L->chao() + 0.4) for (int32 i = Vezes(0.34f * F, DtLuta); i > 0; i--) // no chão em volta: por onde ele anda fica uma trilha acesa
	{
		const float A = Ale(0, UE_TWO_PI), R = Ale(0.15f, 0.95f); Fx.Negra(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.02f), V3(0, 0, Ale(0.15f, 0.4f)), Ale(0.36f, 0.75f), Ale(1.f, 1.8f));
	}
	for (int32 i = Vezes(0.1f * F, DtLuta); i > 0; i--) { ADKEfeitos::FPontoOp O; O.Cresce = 2.2f; O.Alfa = 0.4f; O.Freio = 0.6f; O.Turb = 0.6f; Fx.Poeira(Meio + V3(0, 0, Alt * 0.5f) + Solto() * 0.2f, Leva * 0.5f + V3(0, 0, Ale(1.4f, 2.4f)), FLinearColor(0.008f, 0.008f, 0.01f), Ale(0.5f, 0.9f), Ale(0.9f, 1.5f), O); } // fumaça
	for (int32 i = Vezes(0.1f * F, DtLuta); i > 0; i--) { ADKEfeitos::FFagulhaOp O; O.Vida = Ale(0.5f, 1.1f); O.Larg = 0.007f; O.G = -2.2f; O.Brilho = 5.f; Fx.Fagulha(Meio + Solto() * 0.45f, Leva + V3(Ale(-0.8f, 0.8f), Ale(-0.8f, 0.8f), Ale(1.f, 2.6f)), FLinearColor(0.9f, 0.09f, 0.02f), O); } // poucas brasas que sobem
	Fx.Luz(Meio + Olhar * 0.7f, V3(0.8f, 0.16f, 0.06f), 1.6f * F * (0.8f + 0.2f * FMath::Sin(Relogio * 23.f) * FMath::Sin(Relogio * 9.f)), 4.f);
	if (bPegou) // acende de uma vez, dos pés à cabeça, e a chama corre pelo chão
	{
		for (int32 i = 0; i < 16; i++) { const float A = i * UE_TWO_PI / 16 + Ale(-0.15f, 0.15f), R = Ale(0.35f, 0.6f); const V3 D(FMath::Cos(A), FMath::Sin(A), 0); Fx.Negra(Pes + D * R + V3(0, 0, Alt * Ale(0.f, 0.55f)), Leva + D * Ale(0.6f, 1.8f) + V3(0, 0, Ale(1.6f, 3.2f)), Ale(0.7f, 1.25f), Ale(0.45f, 0.75f), 1.4f, Ale(0.f, 0.1f)); }
		if (L->pos.y < L->chao() + 1.0) for (int32 i = 0; i < 14; i++) { const float A = Ale(0, UE_TWO_PI), R = Ale(0.8f, 2.3f); Fx.Negra(Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.02f), V3(0, 0, Ale(0.2f, 0.5f)), Ale(0.4f, 0.85f), Ale(0.8f, 1.5f), 1.f, R * 0.07f); }
		Fx.Sugar(Meio, 2.2f); Fx.Pisca(Meio, FLinearColor(1.f, 0.2f, 0.08f), 16.f, 7.f, 0.25f);
	}
}

void ADKLutador::Tempestade(const V3& Pes, float DtLuta)
{
	using dk::Est; ADKEfeitos& Fx = *Efeitos; const dk::Regras& R = L->jogo.R; const bool bLigando = L->estado == Est::transformando, bTem = L->transformado(); const dk::Cena* C = L->jogo.cena.get();
	const float t = static_cast<float>(T), Raio0 = static_cast<float>(R.transRaio), Direito = static_cast<float>(R.transOlhoD), Esquerdo = static_cast<float>(R.transOlhoE); const bool bCena = bLigando && t < Raio0;
	if (C && C->qual == dk::Cena::olhar_ && &C->a == L) // o Ultimate sem transformação: fecha os olhos, abre os dois juntos e eles ficam acesos até o fim
	{
		const float h = static_cast<float>(C->mostrador(Entre)), Abriu = 1.3f, Fecha = FMath::SmoothStep(0.5f, 0.85f, h) * (1.f - FMath::SmoothStep(Abriu, Abriu + 0.26f, h));
		PoderOlho = h < 0.85f ? 0.f : 1.f + (h < Abriu ? 0.f : 0.9f * FMath::Exp(-(h - Abriu) * 2.5f)) + (C->i == 2 ? 0.6f : 0.f); Sangue = FMath::Clamp((h - 1.5f) / 2.2f, 0.f, 1.f);
		if (MatOlho) { MatOlho->SetScalarParameterValue("FechaD", Fecha); MatOlho->SetScalarParameterValue("FechaE", Fecha); MatOlho->SetScalarParameterValue("Poder", PoderOlho); MatOlho->SetScalarParameterValue("Sangue", Sangue); }
		if (C->i == 0) for (int32 i = Vezes(1.4f, DtLuta); i > 0; i--) // o anel de fogo negro da transformação
		{
			const float A = Ale(0, UE_TWO_PI), Rd = 0.7f + FMath::Min(2.4f, h * 5.f) * Ale(0.7f, 1.f); Fx.Negra(Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 0.02f), V3(FMath::Cos(A) * 0.6f, FMath::Sin(A) * 0.6f, Ale(1.f, 2.4f)), Ale(0.7f, 1.3f), Ale(0.4f, 0.7f), 1.2f);
		}
		return;
	}
	if (bCena) // de olhos fechados eles já mudaram; cada um abre na sua vez, com um clarão
	{
		auto Abre = [&](float Quando) { const float K = FMath::Clamp((t - Quando) / 0.34f, 0.f, 1.f); return 1.f - (K < 0.45f ? 0.35f * FMath::SmoothStep(0.f, 0.45f, K) : FMath::Lerp(0.35f, 1.f, FMath::SmoothStep(0.45f, 1.f, K))); }; // uma fresta e então de uma vez
		auto Pisca = [&](float Quando) { return t < Quando ? 0.f : FMath::Exp(-(t - Quando) * 3.5f); };
		const float Fecha = FMath::SmoothStep(0.05f, 0.4f, t); PoderOlho = t < 0.45f ? 0.f : 1.f + 0.9f * FMath::Max(Pisca(Direito), Pisca(Esquerdo)) + 0.5f * FMath::SmoothStep(static_cast<float>(R.transDois), Raio0, t);
		Sangue = FMath::Clamp((t - 0.9f) / 3.6f, 0.f, 1.f); if (MatOlho) { MatOlho->SetScalarParameterValue("FechaD", FMath::Min(Fecha, Abre(Direito))); MatOlho->SetScalarParameterValue("FechaE", FMath::Min(Fecha, Abre(Esquerdo))); }
	}
	else
	{
		const float Quer = bTem ? (bLigando || L->estado == Est::negras ? 1.7f : L->estado == Est::puxar ? 1.4f : 1.f) : 0.f;
		PoderOlho += (Quer - PoderOlho) * DK::Amort(Quer > PoderOlho ? 12.f : 3.f, DtLuta); if (Quer <= 0.f && PoderOlho < 0.01f) PoderOlho = 0.f;
		Sangue = bTem ? 1.f : FMath::Max(0.f, Sangue - DtLuta * 0.7f); const float Fecha = bTem || PoderOlho <= 0.f ? 0.f : FMath::Sin(FMath::Min(PoderOlho, 1.f) * UE_PI); // acabou: fecha os olhos e abre os de sempre
		if (MatOlho) for (const TCHAR* N : { TEXT("FechaD"), TEXT("FechaE") }) MatOlho->SetScalarParameterValue(N, Fecha);
	}
	if (MatOlho) { MatOlho->SetScalarParameterValue("Poder", PoderOlho); MatOlho->SetScalarParameterValue("Sangue", Sangue); }
	if (bCena) return; // de perto, só o rosto
	if (L->estado == Est::cine || C) return; // nas cenas só os olhos continuam acesos
	static const FLinearColor Lilas = DK::Cor("#c9b3ff"), Raio = DK::Cor("#8f5cff"), Rubro = DK::Cor("#ff2338"), Ar(0.62f, 0.56f, 0.8f); const float Alt = L->cfg.altura; const V3 Meio = Pes + V3(0, 0, Alt * 0.55f);
	if (PoderOlho > 0.05f) // de longe o desenho do olho some: um ponto de luz o marca, pequeno de perto para não cobrir os anéis
	{
		for (int32 l : { 1, -1 }) { const V3 O = Metros(Olho(l)), D = V3(DK::Dir(L->jogo.camera)) - O; const float Longe = D.Size(); if (Longe > 2.f) Fx.Ponto(O + D * (0.06f / Longe), l > 0 ? Rubro : Raio, 0.07f * FMath::Min(PoderOlho, 1.6f) * FMath::Clamp((Longe - 2.f) / 6.f, 0.f, 1.f)); }
	}
	if (bTem || bLigando)
	{
		const float F = 1.f;
		if (bLigando) for (int32 i = Vezes(1.4f, DtLuta); i > 0; i--) // um anel de fogo negro se abre em volta dele
		{
			const float A = Ale(0, UE_TWO_PI), Rd = 0.7f + FMath::Min(2.4f, (t - Raio0) * 5.f) * Ale(0.7f, 1.f); Fx.Negra(Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, 0.02f), V3(FMath::Cos(A) * 0.6f, FMath::Sin(A) * 0.6f, Ale(1.f, 2.4f)), Ale(0.7f, 1.3f), Ale(0.4f, 0.7f), 1.2f);
		}
		if (L->estado == Est::puxar && L->soltou) // a força entre os dois: o ar e as faíscas correm para a mão
		{
			const V3 Mao = Metros(Osso("RightHand")), D = Metros(DK::Lugar(L->alvo->meio())) - Mao; const float Longe = FMath::Max(D.Size(), 0.1f); Fx.Vibra(Mao, 0.9f, 0.8f, true, Raio, 0.3f);
			for (int32 i = Vezes(L->puxando ? 3.f : 1.2f, DtLuta); i > 0; i--) { const float K = Ale(0.1f, 1.f); ADKEfeitos::FPontoOp O; O.Alfa = 0.3f; Fx.Poeira(Mao + D * K + Solto() * 0.7f * K, -D / Longe * Ale(26.f, 46.f), Lilas, Ale(0.15f, 0.4f), FMath::Min(0.3f, K * Longe / 46.f), O); }
			if (L->puxando) for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) Fx.Relampago(Mao, Mao + D, Raio, Ale(0.015f, 0.03f), 0.09f, 0.05f);
		}
		for (int32 i = Vezes(0.22f * F, DtLuta); i > 0; i--) { const float A = Ale(0, UE_TWO_PI), B = A + Ale(0.8f, 2.2f), Z = Ale(0.1f, Alt); Fx.Relampago(Pes + V3(FMath::Cos(A) * 0.45f, FMath::Sin(A) * 0.45f, Z), Pes + V3(FMath::Cos(B) * 0.6f, FMath::Sin(B) * 0.6f, FMath::Clamp(Z + Ale(-0.7f, 0.7f), 0.05f, Alt + 0.2f)), i % 2 ? Lilas : Raio, Ale(0.012f, 0.028f), Ale(0.07f, 0.13f), 0.16f); }
		for (int32 i = Vezes(0.9f * F, DtLuta); i > 0; i--) // o vento roda em volta e sobe
		{
			const float A = Ale(0, UE_TWO_PI), Rd = Ale(0.8f, 1.6f), V = Ale(4.f, 7.f); ADKEfeitos::FPontoOp O; O.Alfa = 0.16f; O.Cresce = 1.2f; O.Freio = 1.f;
			Fx.Poeira(Pes + V3(FMath::Cos(A) * Rd, FMath::Sin(A) * Rd, Ale(0.05f, Alt)), V3(-FMath::Sin(A) * V, FMath::Cos(A) * V, Ale(0.8f, 2.4f)), Ar, Ale(0.2f, 0.45f), Ale(0.25f, 0.45f), O);
		}
		if (!L->noAr()) Fx.Levitar(L->lado, Pes, (L->dashing ? 0.f : 0.3f) * F, DtLuta);
		if (const V3 V(DK::Dir(L->vel)); L->dashing && V.Size() > 12.f) for (int32 i = Vezes(0.7f, DtLuta); i > 0; i--) { const V3 S = Solto() * 0.35f; Fx.Relampago(Meio + S, Meio + S * 1.6f - V * Ale(0.05f, 0.11f), Raio, Ale(0.02f, 0.045f), Ale(0.12f, 0.22f), 0.09f); } // rastro
	}
}

void ADKLutador::CalorDosOlhos(float DtLuta)
{
	if (!MatPele) return;
	float Quer = 0.f; const dk::Cena* C = L->jogo.cena.get();
	if (C && C->olhos.ativo && &C->a == L) Quer = C->olhos.comp > 0 ? 1.2f : FMath::Clamp(static_cast<float>(C->olhos.larg) / 0.36f, 0.f, 1.f); // no especial os olhos vão acendendo antes do disparo
	else if (C && C->brilhoOlhos.quem == L->lado) Quer = FMath::Min(0.7f, static_cast<float>(C->brilhoOlhos.tam) * 6.f);
	else if (L->laser) Quer = L->laser->t < 0.12 ? 0.8f : 1.1f;
	else if (L->raio) Quer = L->raio->fogo || L->raio->choque ? 1.2f : 1.f - FMath::Square(1.f - FMath::Clamp(static_cast<float>(T / FMath::Max(L->jogo.R.raioCarga, 0.01)), 0.f, 1.f)); // a carga é curta: o calor sobe logo e fica à vista
	else if (L->tRajada < 0.4) Quer = 0.6f * (1.f - static_cast<float>(L->tRajada) / 0.4f); // o tiro rápido só dá um lampejo
	if (L->estado == dk::Est::congelado) Quer = 0.f;
	Calor += (Quer - Calor) * DK::Amort(Quer > Calor ? 14.f : 2.4f, DtLuta); if (Quer <= 0.f && Calor < 0.01f) Calor = 0.f; // acende depressa e esfria devagar
	MatPele->SetScalarParameterValue("Calor", Calor);
	if (Calor > 0.8f && Efeitos) for (int32 i = Vezes(0.35f, DtLuta); i > 0; i--) Efeitos->Brilho(Metros(Olho(FMath::RandBool() ? 1 : -1)) + Solto() * 0.02f, V3(0, 0, Ale(0.3f, 0.8f)) + Solto() * 0.25f, DK::Cor(L->cfg.corRaio), Ale(0.01f, 0.018f), Ale(0.2f, 0.4f)); // fagulhas que sobem da pele quente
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
		for (int32 i = Vezes(0.7f, DtLuta); i > 0; i--)
		{
			V3 D = Solto().GetSafeNormal(); if (!L->cfg.olhos) { Efeitos->Brilho(Meio + D * 1.6f, D * -6.f, Cor, 0.16f, 0.26f); continue; }
			if (FVector3f::DotProduct(D, Dir) > 0.f) D = -D; Efeitos->Brilho(Meio + D * 1.6f, D * -6.f, Cor, 0.05f, 0.2f); // vêm de trás da cabeça e somem antes do rosto
		}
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
