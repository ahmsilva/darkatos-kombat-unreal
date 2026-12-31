#include "DKEstruturas.h"
#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "DKTombo.h"
#include "DKVisao.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Physics/Experimental/PhysScene_Chaos.h"
#include "PhysicsEngine/BodySetup.h"
#include "Regras/Acaso.h"

namespace
{
	using V3 = FVector3f; using E_ = dk::Estrutura;
	constexpr int32 LARGO = 1024, ALTO = 28, POR_LINHA = LARGO / 4, PREDIO = POR_LINHA * ALTO - 1; // a imagem dos lugares; PREDIO: a peça que é o prédio inteiro. O mesmo em quebra_antes.hlsl
	constexpr float CELA = 6.5f;
	enum : uint8 { Inteiro, Solto, Sumiu };
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	FVector Qualquer() { return FVector(Ale(-1, 1), Ale(-1, 1), Ale(-1, 1)); }
	/** quanto cada qualidade aguenta: corpos na física ao mesmo tempo, quantos nascem por quadro, quantas peças caem na conta simples, os que já pararam e ainda seguram os outros e em quantos blocos a fachada se abre num desabamento */
	struct FTeto { int32 Corpos, Nascem, Leves, Seguram, Blocos; };
	const FTeto& Teto() { static const FTeto T[] = { { 36, 6, 220, 40, 4 }, { 84, 12, 600, 90, 8 }, { 150, 20, 1300, 160, 13 }, { 220, 28, 2200, 240, 18 } }; const int32 Q = DKQualidade::Atual(); return T[FMath::Clamp(DKQualidade::Leve() ? FMath::Min(Q, 1) : Q, 0, 3)]; }
	const FLinearColor& Po() { static const FLinearColor C = DK::Cor("#9c978e"); return C; }
	float VolumeDe(const E_::Peca& Q) { return 8 * Q.mx * Q.my * Q.mz; }
	int32 Chave(int32 V, int32 X, int32 Y, int32 N) { return V << 24 | (X & 255) << 16 | (Y & 255) << 8 | (N & 255); }
	/** em que pedaço do desabamento está a peça em P (metros): blocos de Voronoi de tamanho L, outros a cada vez. Sal desloca o desenho inteiro */
	int64 PedacoDe(const FVector& P, const dk::V& Sal, double L)
	{
		const double X = P.X / L + Sal.x, Y = P.Y / L + Sal.y, Z = P.Z / (L * 0.8) + Sal.z; const int32 I = FMath::FloorToInt32(X), J = FMath::FloorToInt32(Y), K = FMath::FloorToInt32(Z); double Perto = 1e9; int64 Qual = 0;
		for (int32 c = K - 1; c <= K + 1; c++) for (int32 b = J - 1; b <= J + 1; b++) for (int32 a = I - 1; a <= I + 1; a++) if (const double D = FMath::Square(a + dk::acasoEm(a, b, c) - X) + FMath::Square(b + dk::acasoEm(b, c, a + 71) - Y) + FMath::Square(c + dk::acasoEm(c, a + 37, b) - Z); D < Perto) { Perto = D; Qual = static_cast<int64>(a & 1023) << 20 | (b & 1023) << 10 | (c & 1023); } return Qual;
	}
	int32 CelaDe(double M) { return FMath::FloorToInt32(M / CELA) + 128; }
}

UDKCorpo::UDKCorpo()
{
	PrimaryComponentTick.bCanEverTick = false; SetMobility(EComponentMobility::Movable); bHiddenInGame = true; SetGenerateOverlapEvents(false); CastShadow = false; SetCanEverAffectNavigation(false);
	BodyInstance.SetCollisionEnabled(ECollisionEnabled::NoCollision); BodyInstance.SetResponseToAllChannels(ECR_Block); BodyInstance.AngularDamping = 0.6f; BodyInstance.LinearDamping = 0.05f;
}
void UDKCorpo::Formar(const TArray<FCaixa>& Caixas, const FTransform& Onde, bool bSolto, UPhysicalMaterial* Feito)
{
	Desfazer(); if (Caixas.IsEmpty()) return;
	if (!Molde) { Molde = NewObject<UBodySetup>(this, NAME_None, RF_Transient); Molde->CollisionTraceFlag = CTF_UseSimpleAsComplex; Molde->bNeverNeedsCookedCollisionData = true; }
	Molde->AggGeom.EmptyElements(); Volta = FBox(ForceInit); for (const FCaixa& Q : Caixas) { FKBoxElem B(Q.Meia.X * 2, Q.Meia.Y * 2, Q.Meia.Z * 2); B.Center = Q.Meio; B.Rotation = FRotator(0, Q.Giro, 0); Molde->AggGeom.BoxElems.Add(B); Volta += FBox::BuildAABB(Q.Meio, FVector(Q.Meia.X + Q.Meia.Y, Q.Meia.X + Q.Meia.Y, Q.Meia.Z)); }
	SetWorldTransform(Onde, false, nullptr, ETeleportType::TeleportPhysics); BodyInstance.SetObjectType(bSolto ? ECC_PhysicsBody : ECC_WorldStatic); BodyInstance.bSimulatePhysics = bSolto; BodyInstance.SetPhysMaterialOverride(Feito);
	SetCollisionEnabled(ECollisionEnabled::PhysicsOnly); if (bSolto) SetMaxDepenetrationVelocity(NAME_None, 160.f); // nasce encostado nos vizinhos: sem o limite, sairia atirado
}
void UDKCorpo::Desfazer() { BodyInstance.bSimulatePhysics = false; if (BodyInstance.GetCollisionEnabled() != ECollisionEnabled::NoCollision) SetCollisionEnabled(ECollisionEnabled::NoCollision); }

ADKEstruturas::ADKEstruturas()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	for (int32 i = 0; i < 2; i++)
	{
		UCapsuleComponent* C = CreateDefaultSubobject<UCapsuleComponent>(*FString::Printf(TEXT("Gente%d"), i)); C->InitCapsuleSize(42.f, 92.f); C->SetCollisionObjectType(ECC_Pawn); C->SetCollisionResponseToAllChannels(ECR_Block); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false); C->SetCanEverAffectNavigation(false); C->SetupAttachment(RootComponent); Gente.Add(C);
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Lampada%d"), i)); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetAttenuationRadius(1100.f); L->SetSourceRadius(40.f); L->SetSpecularScale(0.4f); L->SetVolumetricScatteringIntensity(0.4f); L->SetLightColor(FLinearColor(1.f, 0.84f, 0.62f)); L->SetVisibility(false); Lampadas.Add(L);
	}
}

void ADKEstruturas::BeginPlay()
{
	Super::BeginPlay(); const dk::Dados* D = DK::Dados(); UMaterialInterface* M = DK::Material(TEXT("M_Praca_Quebra")); Faltando += !M; if (!D) return;
	Concreto = NewObject<UPhysicalMaterial>(this); Concreto->Friction = 0.85f; Concreto->Restitution = 0.04f; Concreto->SleepLinearVelocityThreshold = 7.f; Concreto->SleepAngularVelocityThreshold = 0.16f; Concreto->SleepCounterThreshold = 5; Muros.SetNum(D->predios.size());
	for (const E_& E : D->estruturas)
	{
		FVivo& V = Vivos.AddDefaulted_GetRef(); V.Predio = E.predio; V.E = &E; V.Pe = FVector(D->predios[E.predio].x, D->predios[E.predio].z, 0) * 100; V.Sujas.Init(false, ALTO); if (E.pecas.size() > PREDIO) { Faltando++; UE_LOG(LogTemp, Error, TEXT("O prédio %d tem peças demais para a imagem dos lugares"), E.predio); }
		UTexture2D* T = UTexture2D::CreateTransient(LARGO, ALTO, PF_A32B32G32R32F); T->SRGB = false; T->Filter = TF_Nearest; T->NeverStream = true; T->UpdateResource(); Imagens.Add(T);
		UMaterialInstanceDynamic* X = M ? UMaterialInstanceDynamic::Create(M, this) : nullptr; if (X) { X->SetTextureParameterValue("tD", T); X->SetScalarParameterValue("Semente", FMath::Frac(E.predio * 0.6180340f)); } Mats.Add(X);
		for (int32 k = 0; k < 2; k++)
		{
			UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); UStaticMesh* F = DK::Forma(*FString::Printf(TEXT("SM_Quebra_%02d_%s"), E.predio, k ? TEXT("D") : TEXT("F"))); Faltando += !F; C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetRelativeLocation(V.Pe); C->SetBoundsScale(2.f); // os pedaços voam para fora da caixa dele
			C->SetVisibility(false); C->SetStaticMesh(F); C->SetMaterial(0, X); C->RegisterComponent(); (k ? Miolos : Cascas).Add(C);
		}
	}
	if (Arena) { Arena->MatsQuebra.SetNum(D->predios.size()); for (int32 i = 0; i < Vivos.Num(); i++) Arena->MatsQuebra[Vivos[i].Predio] = Mats[i]; }
}

UDKCorpo* ADKEstruturas::Novo()
{
	if (Livres.Num()) return Livres.Pop(EAllowShrinking::No); UDKCorpo* C = NewObject<UDKCorpo>(this); C->RegisterComponent(); Todos.Add(C); return C;
}
void ADKEstruturas::Guardar(UDKCorpo* C) { if (!C) return; C->Desfazer(); Livres.Add(C); }

/** o prédio inteiro sai de cena e entra o pré-quebrado, no mesmo lugar e com a mesma cara */
void ADKEstruturas::Abrir(int32 i, const dk::Partida& P)
{
	FVivo& V = Vivos[i]; if (V.bAberto) return; V.bAberto = true; V.bCaindo = false; V.Lascou = 0.f; V.Blocos = 0; V.Queda = FTransform::Identity; V.Estado.Init(Inteiro, V.E->pecas.size()); V.Some.Init(0, V.E->pecas.size()); V.Oculta.Init(false, V.E->pecas.size()); V.Agora.Reset();
	V.Dados.Init(FVector4f(0, 0, 0, 0), LARGO * ALTO); for (int32 k = 0; k < LARGO * ALTO; k += 2) V.Dados[k + 1] = FVector4f(0, 0, 0, 1); V.Sujas.SetRange(0, ALTO, true);
	if (V.Celas.IsEmpty()) for (int32 k = 0; k < static_cast<int32>(V.E->pecas.size()); k++) if (const E_::Peca& Q = V.E->pecas[k]; !Q.vazia && Q.tipo != E_::movel) V.Celas.FindOrAdd(Chave(i, CelaDe(Q.x), CelaDe(Q.z), FMath::FloorToInt32(Q.y / 3.3f))).Add(static_cast<uint16>(k));
	if (Arena) Arena->Trocar(V.Predio, true); if (UDKCorpo* C = Muros[V.Predio]) { Guardar(C); Muros[V.Predio] = nullptr; }
	if (UMaterialInstanceDynamic* M = Mats[i]) M->SetScalarParameterValue("Ruina", FMath::Clamp(P.predios[V.Predio].dano / DK::Dados()->predios[V.Predio].aguenta(), 0.0, 1.0));
}

void ADKEstruturas::Fechar(int32 i)
{
	FVivo& V = Vivos[i]; if (!V.bAberto) return; V.bAberto = false; V.Dados.Empty(); V.Estado.Empty(); if (Arena) Arena->Trocar(V.Predio, false); if (Muros[V.Predio]) { Guardar(Muros[V.Predio]); Muros[V.Predio] = nullptr; } Cascas[i]->SetVisibility(false); Miolos[i]->SetVisibility(false);
	for (int32 k = Corpos.Num() - 1; k >= 0; k--) if (Corpos[k].V == i) { Guardar(Corpos[k].C); Corpos.RemoveAtSwap(k); } for (int32 k = Assentes.Num() - 1; k >= 0; k--) if (Assentes[k].V == i) { Guardar(Assentes[k].C); Assentes.RemoveAtSwap(k); }
	Leves.RemoveAll([i](const FLeve& Q) { return Q.V == i; }); Fila.RemoveAll([i](const FNovo& Q) { return Q.V == i; }); for (auto It = Celas.CreateIterator(); It; ++It) if (It.Key() >> 24 == i) { Guardar(It.Value().C); It.RemoveCurrent(); }
}

void ADKEstruturas::Limpar()
{
	for (int32 i = 0; i < Vivos.Num(); i++) Fechar(i); for (TObjectPtr<UDKCorpo>& C : Muros) if (C) { Guardar(C); C = nullptr; } MuroVisto = -1; Folego = 0.f; bAlgum = false;
	for (UPointLightComponent* L : Lampadas) L->SetVisibility(false); if (UWorld* W = GetWorld()) { W->bShouldSimulatePhysics = true; if (FPhysScene* S = W->GetPhysicsScene()) S->SetNetworkDeltaTimeScale(1.f); }
}

/** Q e T levam a peça de onde ela estava inteira até onde está agora; T em cm, contado do pé do prédio */
void ADKEstruturas::Mover(int32 i, uint16 k, const FQuat& Q, const FVector& T)
{
	FVivo& V = Vivos[i]; FVector4f* X = &V.Dados[k * 4]; if (V.Estado[k] == Sumiu) return; if (V.Estado[k] == Inteiro) { V.Estado[k] = Solto; X[2] = FVector4f(0, 0, 0, V.Oculta[k] ? 2 : 1); X[3] = FVector4f(0, 0, 0, 1); }
	X[0] = FVector4f(V3(T / 100), V.Oculta[k] ? 2 : 1); X[1] = FVector4f(Q.X, Q.Y, Q.Z, Q.W); V.Agora.Add(k); V.Sujas[k / POR_LINHA] = true;
}
void ADKEstruturas::Sumir(int32 i, uint16 k) { FVivo& V = Vivos[i]; V.Estado[k] = Sumiu; FVector4f* X = &V.Dados[k * 4]; X[0].W = X[2].W = 2.f; V.Sujas[k / POR_LINHA] = true; V.Mexeu = 0.4f; }

/** nas cenas, tira da imagem o que está entre a câmera e quem luta: o bloco solto sai inteiro, e do que está de pé saem as peças no caminho */
void ADKEstruturas::Desimpedir(const FDKVisao& Visao, bool bVe)
{
	const bool bVale = bVe && Visao.bAtiva; if (!bVale && !bOcultas) return;
	if (bVale)
	{
		/* X leva a peça de onde ela estava inteira, em cm contados do pé do prédio, ao mundo */
		auto Olha = [&](int32 i, TArrayView<const uint16> Pecas, const FTransform& X)
		{
			FVivo& V = Vivos[i]; const FVector Z = X.GetRotation().UnrotateVector(FVector::UpVector).GetAbs(); bool bTampa = false; for (const uint16 k : Pecas) if (V.Some[k] == Visao.Tomada) { bTampa = true; break; }
			for (int32 n = 0; n < Pecas.Num() && !bTampa; n++)
			{
				const uint16 k = Pecas[n]; if (V.Estado[k] == Sumiu) continue; const E_::Peca& Q = V.E->pecas[k]; const FVector P = X.TransformPosition(MeioDe(i, k)) / 100; const double Lado = FMath::Max(Q.mx, Q.mz);
				bTampa = Visao.TampaSolto(P, FMath::Sqrt(Q.mx * Q.mx + Q.my * Q.my + Q.mz * Q.mz) * 0.85, P.Z + (Z.X + Z.Y) * Lado + Z.Z * Q.my) || (Arena && Arena->SemMonte(P.X, P.Y));
			}
			if (bTampa) for (const uint16 k : Pecas) V.Some[k] = Visao.Tomada;
		};
		for (const FCorpo& Q : Corpos) { const FTransform T = Q.C->GetComponentTransform(); Olha(Q.V, Q.Pecas, FTransform(T.GetRotation(), T.TransformPosition(-Q.Meio))); }
		for (const FAssente& Q : Assentes) Olha(Q.V, Q.Pecas, FTransform(Q.Onde.GetRotation(), Q.Onde.TransformPosition(-Q.Meio)));
		for (const FLeve& Q : Leves) Olha(Q.V, MakeArrayView(&Q.Peca, 1), FTransform(Q.Q, Q.P - Q.Q.RotateVector(MeioDe(Q.V, Q.Peca))));
		if (Visao.bForte && !Visao.bAcao) for (int32 i = 0; i < Vivos.Num(); i++) // o prédio aberto, com a câmera dentro ou atrás dele, e o que vem caindo na direção dela
		{
			FVivo& V = Vivos[i]; if (!V.bAberto) continue; const double Raio = DK::Dados()->predios[V.Predio].raio + 6; bool bPerto = false;
			for (const FDKVisao::FGente& Q : Visao.Gente) bPerto |= FMath::PointDistToSegment(FVector(V.Pe.X / 100, V.Pe.Y / 100, 0), FVector(Visao.De.X, Visao.De.Y, 0), FVector(Q.Meio.X, Q.Meio.Y, 0)) < Raio + 14; if (!bPerto) continue;
			for (int32 k = 0; k < V.Estado.Num(); k++) if (V.Estado[k] == Inteiro && V.Some[k] != Visao.Tomada) { const E_::Peca& Q = V.E->pecas[k]; const FVector P = (V.Queda.TransformPosition(MeioDe(i, static_cast<uint16>(k))) + V.Pe) / 100; if (P.Z + Q.my > 0.4 && Visao.TampaDePe(P, FMath::Sqrt(Q.mx * Q.mx + Q.my * Q.my + Q.mz * Q.mz))) V.Some[k] = Visao.Tomada; }
		}
	}
	bOcultas = false; for (FVivo& V : Vivos) if (V.bAberto) for (int32 k = 0; k < V.Estado.Num(); k++)
	{
		const bool b = bVale && V.Some[k] == Visao.Tomada; bOcultas |= b; if (V.Oculta[k] == b) continue; V.Oculta[k] = b; if (V.Estado[k] == Sumiu) continue;
		FVector4f* X = &V.Dados[k * 4]; X[0].W = X[2].W = b ? 2.f : V.Estado[k] == Solto ? 1.f : 0.f; V.Sujas[k / POR_LINHA] = true; V.Mexeu = 0.4f;
	}
}

/** manda para a placa de vídeo só as linhas em que alguma peça se mexeu */
void ADKEstruturas::Enviar()
{
	for (int32 i = 0; i < Vivos.Num(); i++)
	{
		FVivo& V = Vivos[i]; if (!V.bAberto) continue; if (V.Agora.Num()) V.Mexeu = 0.4f; int32 N = 0; for (int32 k = 0; k < ALTO; k++) N += V.Sujas[k];
		if (N)
		{
			FUpdateTextureRegion2D* R = new FUpdateTextureRegion2D[N]; uint8* B = static_cast<uint8*>(FMemory::Malloc(N * LARGO * sizeof(FVector4f))); int32 n = 0;
			for (int32 k = 0; k < ALTO; k++) if (V.Sujas[k]) { FMemory::Memcpy(B + n * LARGO * sizeof(FVector4f), &V.Dados[k * LARGO], LARGO * sizeof(FVector4f)); R[n] = FUpdateTextureRegion2D(0, k, 0, n, LARGO, 1); n++; }
			Imagens[i]->UpdateTextureRegions(0, N, R, LARGO * sizeof(FVector4f), sizeof(FVector4f), B, [](uint8* Q, const FUpdateTextureRegion2D* X) { FMemory::Free(Q); delete[] X; });
		}
		V.Sujas.SetRange(0, ALTO, false);
		/* no próximo quadro, o lugar de antes é o de agora */
		for (const uint16 k : V.Agora) { FVector4f* X = &V.Dados[k * 4]; X[2] = X[0]; X[3] = X[1]; V.Sujas[k / POR_LINHA] = true; } V.Agora.Reset();
	}
}

/** as caixas das peças, cada uma um pouco menor do que é, para o corpo não nascer preso nos vizinhos; além de Max, valem só as maiores */
void ADKEstruturas::Caixas(int32 i, const FPecas& Pecas, const FVector& Meio, float Encolhe, int32 Max, TArray<UDKCorpo::FCaixa>& Sai) const
{
	const E_& E = *Vivos[i].E; const FPecas* L = &Pecas; FPecas Grandes; if (Pecas.Num() > Max) { Grandes = Pecas; Grandes.Sort([&E](uint16 A, uint16 B) { return VolumeDe(E.pecas[A]) > VolumeDe(E.pecas[B]); }); Grandes.SetNum(Max); L = &Grandes; }
	Sai.Reset(); for (const uint16 k : *L) { const E_::Peca& Q = E.pecas[k]; UDKCorpo::FCaixa& B = Sai.AddDefaulted_GetRef(); B.Meio = MeioDe(i, k) - Meio; B.Meia = (FVector(Q.mx, Q.mz, Q.my) * 100 * Encolhe).ComponentMax(FVector(4)); B.Giro = FMath::RadiansToDegrees(Q.giro); }
}

void ADKEstruturas::Entulho(const FVector& Onde, double Raio, int32 Max, TArray<FDKTijolo>& Sai) const
{
	TArray<UDKCorpo::FCaixa> L; const int32 Ate = Sai.Num() + Max;
	auto Olha = [&](int32 V, const FPecas& Pecas, const FVector& Meio, const FTransform& X, const UDKCorpo* C)
	{
		if (Sai.Num() >= Ate || FVector::DistSquared(X.GetLocation(), Onde) > FMath::Square(Raio + 900) || (C && C->Volta.IsValid && C->Volta.ComputeSquaredDistanceToPoint(X.InverseTransformPosition(Onde)) > Raio * Raio)) return;
		Caixas(V, Pecas, Meio, 0.94f, 26, L);
		for (const UDKCorpo::FCaixa& B : L)
		{
			FDKTijolo T; T.C = X.TransformPosition(B.Meio); const FQuat Q = X.GetRotation() * FRotator(0, B.Giro, 0).Quaternion(); T.A[0] = Q.GetAxisX(); T.A[1] = Q.GetAxisY(); T.A[2] = Q.GetAxisZ(); for (int32 i = 0; i < 3; i++) T.M[i] = B.Meia[i];
			if (FVector N; T.Longe(Onde, N) < Raio && Sai.Num() < Ate) Sai.Add(T);
		}
	};
	for (const FAssente& A : Assentes) Olha(A.V, A.Pecas, A.Meio, A.Onde, A.C);
	for (const FCorpo& Q : Corpos) if (Q.C) Olha(Q.V, Q.Pecas, Q.Meio, Q.C->GetComponentTransform(), Q.C);
}

/** abre lugar para mais um corpo: sai o que dorme há mais tempo ou, sem nenhum parado, ninguém */
bool ADKEstruturas::Vaga()
{
	if (Corpos.Num() < Teto().Corpos) return true; int32 Qual = -1; float Mais = 0.25f; for (int32 k = 0; k < Corpos.Num(); k++) if (Corpos[k].Parado > Mais) { Mais = Corpos[k].Parado; Qual = k; } if (Qual < 0) return false; Assentar(Qual); return true;
}
/** parou: fica onde está, sem custar mais nada à física */
void ADKEstruturas::Assentar(int32 i)
{
	FCorpo Q = MoveTemp(Corpos[i]); Corpos.RemoveAtSwap(i); FAssente& A = Assentes.AddDefaulted_GetRef(); A.V = Q.V; A.Pecas = MoveTemp(Q.Pecas); A.Meio = Q.Meio; A.Onde = Q.C->GetComponentTransform(); A.C = Q.C; Q.C->SetSimulatePhysics(false);
	int32 Tem = 0, Velho = -1; for (int32 k = 0; k < Assentes.Num(); k++) if (Assentes[k].C) { Tem++; if (Velho < 0) Velho = k; } if (Tem > Teto().Seguram) { Guardar(Assentes[Velho].C); Assentes[Velho].C = nullptr; }
}

bool ADKEstruturas::Corpo(int32 i, FPecas&& Pecas, const FTransform* Onde, const FVector& Vel, const FVector& Giro)
{
	if (Pecas.IsEmpty() || !Vaga()) return false; const FVivo& V = Vivos[i]; const E_& E = *V.E; FCorpo& Q = Corpos.AddDefaulted_GetRef(); double Peso = 0; for (const uint16 k : Pecas) { const double W = VolumeDe(E.pecas[k]) + 1e-3; Peso += W; Q.Meio += MeioDe(i, k) * W; } Q.Meio /= Peso; Q.Volume = Peso; Q.V = i; Q.Pecas = MoveTemp(Pecas); Q.Era = Vel;
	TArray<UDKCorpo::FCaixa> L; Caixas(i, Q.Pecas, Q.Meio, 0.84f, 26, L); Q.C = Novo(); const FTransform X = Onde ? FTransform(Onde->GetRotation(), Onde->TransformPosition(Q.Meio)) : FTransform(V.Pe + Q.Meio); Q.C->Formar(L, X, true, Concreto); Q.C->SetPhysicsLinearVelocity(Vel.GetClampedToMaxSize(4200.f)); Q.C->SetPhysicsAngularVelocityInRadians(Giro); Cerca(Q); return true;
} // Onde leva do lugar de quando estava inteiro, contado do pé do prédio, ao mundo

/** a conta simples de quem não coube na física: cai, gira e deita no piso de baixo */
void ADKEstruturas::Leve(const dk::Partida& P, int32 i, uint16 k, const FTransform& Onde, const FVector& Meio, const FVector& Vel)
{
	if (Leves.Num() >= Teto().Leves) { Sumir(i, k); return; } FLeve& Q = Leves.AddDefaulted_GetRef(); Q.V = i; Q.Peca = k; Q.P = Onde.TransformPosition(MeioDe(i, k)); Q.Q = Onde.GetRotation(); Q.Vel = Vel + (Q.P - Meio) * 0.25; Q.W = Qualquer() * 3.f;
	const FVector Ate = Q.P + FVector(Q.Vel.X, Q.Vel.Y, 0) * FMath::Sqrt(FMath::Max(0.0, Q.P.Z) / 490.0) * 0.8; dk::V D = DK::DeLugar(Ate); Q.Solo = FMath::Max3(0.0, P.monteEm(D.x, D.z), P.pisoDoPredio(D)) * 100;
}

/** as peças que as regras soltaram desde o quadro passado. A que levou o golpe sai sozinha; as que ficaram sem apoio caem juntas, em blocos grandes que se separam cada vez num lugar */
void ADKEstruturas::Soltar(dk::Partida& P)
{
	if (P.soltas.empty()) return; TMap<int64, int32> Blocos; const dk::V Sal = dk::sorteiaLugar(); const double Largo = FMath::FRandRange(8.0, 15.0);
	for (const dk::Partida::Solta& S : P.soltas)
	{
		const int32 i = Vivos.IndexOfByPredicate([&S](const FVivo& V) { return V.Predio == S.predio; }); if (i < 0) continue; Abrir(i, P); FVivo& V = Vivos[i]; if (V.Estado[S.peca] != Inteiro) continue; const E_::Peca& Q = V.E->pecas[S.peca]; const FVector Vel = DK::Dir(S.vel) * 100;
		if (Q.tipo == E_::laje || Q.tipo == E_::parede || Q.tipo == E_::pilar) Acordar(P, V.Pe + MeioDe(i, S.peca), FMath::Max(Q.mx, Q.mz) * 100 + 60);
		if (!S.caiu || Q.tipo == E_::movel) { Fila.Add({ i, { S.peca }, Vel }); continue; }
		const int64 B = static_cast<int64>(i) << 32 | PedacoDe(MeioDe(i, S.peca) / 100, Sal, Largo) << 1 | (Q.tipo == E_::fachada); if (const int32* k = Blocos.Find(B)) { Fila[*k].Pecas.Add(S.peca); continue; } Blocos.Add(B, Fila.Num()); Fila.Add({ i, { S.peca }, Vel });
	}
	P.soltas.clear();
}

/** põe na física os maiores; os que passam do limite do quadro vão para a conta simples */
void ADKEstruturas::Nascer(const dk::Partida& P)
{
	if (Fila.IsEmpty()) return; const FTeto& Lim = Teto(); int32 Feitos = 0; auto Base = [this](int32 i) { const FVivo& V = Vivos[i]; return V.bCaindo ? V.Queda * FTransform(V.Pe) : FTransform(V.Pe); };
	for (FNovo& N : Fila) { FVivo& V = Vivos[N.V]; if (!V.bAberto) { N.Pecas.Reset(); continue; } N.Pecas.RemoveAll([&V](uint16 k) { return V.Estado[k] != Inteiro; }); const FTransform B = Base(N.V); for (const uint16 k : N.Pecas) { Mover(N.V, k, B.GetRotation(), B.GetLocation() - V.Pe); const E_::Peca& Q = V.E->pecas[k]; if (FCela* C = Celas.Find(Chave(N.V, CelaDe(Q.x), CelaDe(Q.z), FMath::FloorToInt32(Q.y / 3.3f)))) { Guardar(C->C); C->C = nullptr; } } } // todas saem da parede antes: a colisão dela já nasce com o buraco
	Fila.StableSort([](const FNovo& A, const FNovo& B) { return A.Pecas.Num() > B.Pecas.Num(); });
	for (FNovo& N : Fila)
	{
		if (N.Pecas.IsEmpty()) continue; const bool bMiudo = N.Pecas.Num() == 1 && VolumeDe(Vivos[N.V].E->pecas[N.Pecas[0]]) < 0.012f; const FTransform B = Base(N.V);
		const FPecas Eram = N.Pecas; if (!bMiudo && Feitos < Lim.Nascem) if (Corpo(N.V, MoveTemp(N.Pecas), &B, N.Vel, Qualquer() * (Eram.Num() > 1 ? 0.25f : 2.5f))) { Feitos++; continue; }
		const FVector M = B.TransformPosition(MeioDe(N.V, Eram[0])); for (const uint16 k : Eram) Leve(P, N.V, k, B, M, N.Vel * Ale(0.8f, 1.1f));
	}
	Fila.Reset();
}

/** o que descansava onde o piso acabou de sumir volta a cair */
void ADKEstruturas::Acordar(const dk::Partida& P, const FVector& Onde, float Lado)
{
	for (FCorpo& Q : Corpos) if (FVector::DistXY(Q.C->GetComponentLocation(), Onde) < Lado + 150 && Q.C->GetComponentLocation().Z > Onde.Z - 60) { Q.C->WakeAllRigidBodies(); Q.Parado = 0.f; }
	for (int32 k = Assentes.Num() - 1; k >= 0; k--)
	{
		FAssente& A = Assentes[k]; const FVector L = A.Onde.GetLocation(); if (FVector::DistXY(L, Onde) > Lado + 40 || L.Z < Onde.Z - 40 || L.Z > Onde.Z + 330) continue; FAssente Q = MoveTemp(A); Assentes.RemoveAt(k); Guardar(Q.C); const FTransform X(Q.Onde.GetRotation(), Q.Onde.TransformPosition(-Q.Meio)); const FPecas Eram = Q.Pecas;
		if (!Corpo(Q.V, MoveTemp(Q.Pecas), &X, FVector(0, 0, -50), FVector::ZeroVector)) for (const uint16 p : Eram) Leve(P, Q.V, p, X, L, FVector(0, 0, -50)); k = FMath::Min(k, Assentes.Num());
	}
}

/** a pancada forte parte o bloco: ele vira alguns menores e, no fim, as peças soltas */
void ADKEstruturas::Partir(const dk::Partida& P, int32 i, const FVector& Batida)
{
	FCorpo Q = MoveTemp(Corpos[i]); Corpos.RemoveAtSwap(i); const FTransform T = Q.C->GetComponentTransform(), X(T.GetRotation(), T.TransformPosition(-Q.Meio)); const FVector Vel = Q.C->GetPhysicsLinearVelocity(), W = Q.C->GetPhysicsAngularVelocityInRadians(); Guardar(Q.C); const int32 N = Q.Pecas.Num(), K = N <= 4 ? N : FMath::Clamp(N / 5, 3, 9);
	TArray<FVector> Sementes; for (int32 k = 0; k < K; k++) Sementes.Add(MeioDe(Q.V, Q.Pecas[N <= 4 ? k : FMath::RandHelper(N)])); TArray<FPecas> Partes; Partes.SetNum(K); for (const uint16 p : Q.Pecas) { int32 Q_ = 0; double Perto = 1e18; for (int32 k = 0; k < K; k++) if (const double D = FVector::DistSquared(MeioDe(Q.V, p), Sementes[k]); D < Perto) { Perto = D; Q_ = k; } Partes[Q_].Add(p); }
	const float Forca = FMath::Min(260.f, Batida.Size() * 0.16f); int32 Feitos = 0; for (int32 k = 0; k < K; k++)
	{
		if (Partes[k].IsEmpty()) continue; const FVector M = X.TransformPosition(MeioDe(Q.V, Partes[k][0])), R = M - T.GetLocation(), V = Vel + FVector::CrossProduct(W, R) + (R.GetSafeNormal() + Qualquer() * 0.5f) * Forca; const FPecas Eram = Partes[k]; const bool bMiudo = Eram.Num() == 1 && VolumeDe(Vivos[Q.V].E->pecas[Eram[0]]) < 0.03f;
		if (!bMiudo && Feitos < 10 && Corpo(Q.V, MoveTemp(Partes[k]), &X, V, W + Qualquer() * 1.2f)) { Feitos++; continue; } for (const uint16 p : Eram) Leve(P, Q.V, p, X, M, V);
	}
}

void ADKEstruturas::FazerCela(int32 Qual, FCela& F)
{
	const int32 i = Qual >> 24; const FVivo& V = Vivos[i]; FPecas EmPe; for (const uint16 k : V.Celas[Qual]) if (V.Estado[k] == Inteiro) EmPe.Add(k); TArray<UDKCorpo::FCaixa> L; Caixas(i, EmPe, FVector::ZeroVector, 0.96f, 60, L); F.C = Novo(); F.C->Formar(L, FTransform(V.Pe), false, Concreto);
}
/** colisão só onde há pedaço caindo: as peças em pé das celas que ele alcança */
void ADKEstruturas::Cerca(const FCorpo& Q)
{
	const FBox B = Q.C->Bounds.GetBox().ExpandBy(90 + Q.Era.Size() * 0.12); const float T = GetWorld()->GetTimeSeconds();
	for (int32 i = 0; i < Vivos.Num(); i++)
	{
		FVivo& V = Vivos[i]; if (!V.bAberto || V.bCaindo) continue; const float R = DK::Dados()->predios[V.Predio].raio * 100; if (B.ComputeSquaredDistanceToPoint(FVector(V.Pe.X, V.Pe.Y, B.GetCenter().Z)) > R * R) continue; const FVector A = (B.Min - V.Pe) / 100, Z = (B.Max - V.Pe) / 100;
		for (int32 x = CelaDe(A.X - 1.5); x <= CelaDe(Z.X + 1.5); x++) for (int32 y = CelaDe(A.Y - 1.5); y <= CelaDe(Z.Y + 1.5); y++) for (int32 n = FMath::Max(0, FMath::FloorToInt32((A.Z - 1.7) / 3.3)); n <= FMath::FloorToInt32((Z.Z + 1.7) / 3.3); n++)
		{
			const int32 C = Chave(i, x, y, n); if (!V.Celas.Contains(C)) continue; FCela& F = Celas.FindOrAdd(C); F.Usada = T; if (!F.C) FazerCela(C, F);
		}
	}
}
void ADKEstruturas::Cercar(const dk::Partida& P)
{
	const float T = GetWorld()->GetTimeSeconds(); for (int32 k = 0; k < Corpos.Num(); k++) if ((GFrameCounter + k) % 4 == 0 && Corpos[k].Parado <= 0.f) Cerca(Corpos[k]); // cada um confere de quatro em quatro quadros; a caixa já conta o quanto ele anda nesse tempo
	for (const FCorpo& Q : Corpos) if (Q.Parado > 0.f && GFrameCounter % 30 == 0) Cerca(Q); for (auto It = Celas.CreateIterator(); It; ++It) if (T - It.Value().Usada > 2.5f || Vivos[It.Key() >> 24].bCaindo) { Guardar(It.Value().C); It.RemoveCurrent(); } else if (!It.Value().C) FazerCela(It.Key(), It.Value());
}

/** as paredes dos prédios inteiros em volta de onde há destroços e o monte de quem já caiu, em caixas; refaz quando um prédio cai */
void ADKEstruturas::Paredes(const dk::Partida& P)
{
	if (Corpos.IsEmpty()) return; const dk::Dados* D = DK::Dados(); if (!Chao) { Chao = Novo(); Chao->Formar({ { FVector(0, 0, -200), FVector(40000, 40000, 200), 0.f } }, FTransform::Identity, false, Concreto); }
	if (MuroVisto != P.muroVersao) { MuroVisto = P.muroVersao; for (size_t i = 0; i < P.predios.size(); i++) if (P.predios[i].caiu && Muros[i]) { Guardar(Muros[i]); Muros[i] = nullptr; } }
	for (size_t i = 0; i < D->predios.size() && i < P.predios.size(); i++) // um por quadro
	{
		const dk::Predio& Q = D->predios[i]; if (Muros[i]) continue; const int32 V = Vivos.IndexOfByPredicate([i](const FVivo& X) { return X.Predio == static_cast<int32>(i); }); if (V >= 0 && Vivos[V].bAberto && !P.predios[i].caiu) continue; if (P.predios[i].tCai >= 0 && !P.predios[i].caiu) continue;
		bool bPerto = false; for (const FCorpo& C : Corpos) if (C.Parado <= 0.f && FVector::DistXY(C.C->GetComponentLocation(), FVector(Q.x, Q.z, 0) * 100) < (Q.raio + 14) * 100) { bPerto = true; break; } if (!bPerto) continue; TArray<UDKCorpo::FCaixa> L;
		if (!P.predios[i].caiu) for (size_t k = 0; k < Q.p.size(); k++) { const dk::V &A = Q.p[k], &B = Q.p[(k + 1) % Q.p.size()]; const double T = (B - A).tam(); if (T < 0.4) continue; const FVector U((B.x - A.x) / T, (B.z - A.z) / T, 0); FVector N(U.Y, -U.X, 0); const FVector M((A.x + B.x) / 2, (A.z + B.z) / 2, Q.alto / 2); if (Q.fora(M.X + N.X * 0.3, M.Y + N.Y * 0.3) > 0) N = -N; L.Add({ (M + N * 0.6 - FVector(Q.x, Q.z, 0)) * 100, FVector(T / 2, 0.6, Q.alto / 2) * 100, static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(U.Y, U.X))) }); }
		else if (P.subiuMonte(static_cast<int>(i)) < 1) continue; else { const double S = 3.2; const int32 N = FMath::CeilToInt32((Q.raio + dk::Predio::BEIRA) / S); for (int32 a = -N; a <= N; a++) for (int32 b = -N; b <= N; b++) if (const double H = Q.monte(Q.x + a * S, Q.z + b * S, P.predios[i].sorte); H > 0.5) L.Add({ FVector(a * S, b * S, H / 2 - 0.15) * 100, FVector(S / 2, S / 2, H / 2) * 100, 0.f }); }
		UDKCorpo* C = Novo(); C->Formar(L, FTransform(FVector(Q.x, Q.z, 0) * 100), false, Concreto); Muros[i] = C; return;
	}
}

/** pedaço grande que pega alguém machuca, na conta das regras */
void ADKEstruturas::Bater(dk::Partida& P, FCorpo& Q)
{
	if (Q.Idade < 0.2f || Q.Volume < 0.08f || Q.Era.SizeSquared() < 420 * 420) return; const E_& E = *Vivos[Q.V].E; const FTransform T = Q.C->GetComponentTransform();
	for (dk::Lutador* L : P.l) for (const double A : { 0.25, 0.85 })
	{
		const FVector X = DK::Lugar(L->pos) + FVector(0, 0, L->cfg.altura * A * 100); if (Q.C->Bounds.GetBox().ComputeSquaredDistanceToPoint(X) > 45 * 45) continue; const FVector R = T.InverseTransformPosition(X) + Q.Meio; bool bPega = false;
		for (const uint16 k : Q.Pecas) { const E_::Peca& W = E.pecas[k]; const double DX = R.X / 100 - W.x, DY = R.Y / 100 - W.z; if (FMath::Abs(DX * W.co + DY * W.se) < W.mx + 0.4 && FMath::Abs(-DX * W.se + DY * W.co) < W.mz + 0.4 && FMath::Abs(R.Z / 100 - W.y) < W.my + 0.4) { bPega = true; break; } }
		if (!bPega) continue; if (P.esmagar(*L, DK::DeLugar(T.GetLocation()), dk::V(Q.Era.X / 100, Q.Era.Z / 100, Q.Era.Y / 100), Q.Volume)) Q.C->SetPhysicsLinearVelocity(Q.Era * 0.5); break;
	}
}

/** quem luta empurra os destroços com o corpo, e quem passa correndo levanta os que já tinham parado */
void ADKEstruturas::Pisar(const dk::Partida& P)
{
	for (int32 i = 0; i < 2; i++)
	{
		const dk::Lutador& L = *P.l[i]; UCapsuleComponent* C = Gente[i]; const bool bVale = bAlgum && !P.cena && P.praca; if (const ECollisionEnabled::Type T = bVale ? ECollisionEnabled::PhysicsOnly : ECollisionEnabled::NoCollision; C->GetCollisionEnabled() != T) C->SetCollisionEnabled(T); if (!bVale) continue;
		const FVector X = DK::Lugar(L.pos) + FVector(0, 0, 96); C->SetWorldLocation(X, false, nullptr, FVector::Dist(X, C->GetComponentLocation()) > 260 ? ETeleportType::TeleportPhysics : ETeleportType::None); const FVector Vel = DK::Dir(L.vel) * 100; if (Vel.SizeSquared() < 650 * 650) continue; int32 Feitos = 0;
		for (int32 k = Assentes.Num() - 1; k >= 0 && Feitos < 3; k--)
		{
			if (Assentes[k].Pecas.Num() > 6 || FVector::DistSquared(Assentes[k].Onde.GetLocation(), X) > 135 * 135 || !Vaga()) continue; if (k >= Assentes.Num()) continue; FAssente Q = MoveTemp(Assentes[k]); Assentes.RemoveAt(k); Guardar(Q.C); const FTransform B(Q.Onde.GetRotation(), Q.Onde.TransformPosition(-Q.Meio)); const FPecas Eram = Q.Pecas;
			if (Corpo(Q.V, MoveTemp(Q.Pecas), &B, Vel * 0.45 + FVector(0, 0, 220) + Qualquer() * 120, Qualquer() * 5)) Feitos++; else for (const uint16 p : Eram) Leve(P, Q.V, p, B, X, Vel * 0.4);
		}
	}
}

/** o desabamento: o prédio desce tombando, o que encosta na rua estoura para os lados e pedaços grandes da fachada se soltam lá do alto */
void ADKEstruturas::Desabar(int32 i, const dk::Partida& P, float Dt)
{
	FVivo& V = Vivos[i]; const dk::Partida::PredioVivo& Q = P.predios[V.Predio]; const dk::Predio& D = DK::Dados()->predios[V.Predio]; if (!V.bCaindo) { V.bCaindo = true; for (FCorpo& C : Corpos) if (C.V == i) { C.C->WakeAllRigidBodies(); C.Parado = 0.f; } for (int32 k = Assentes.Num() - 1; k >= 0; k--) if (Assentes[k].V == i && Assentes[k].Onde.GetLocation().Z > 150) { const FAssente A = MoveTemp(Assentes[k]); Assentes.RemoveAtSwap(k); Guardar(A.C); const FTransform B(A.Onde.GetRotation(), A.Onde.TransformPosition(-A.Meio)); for (const uint16 p : A.Pecas) { const int32 N = Leves.Num(); Leve(P, i, p, B, A.Onde.GetLocation(), FVector::ZeroVector); if (Leves.Num() > N) Leves.Last().Solo = 0.f; } } } const double K = Q.tCai / D.dura(); FVector4f* X = &V.Dados[PREDIO * 4]; X[2] = X[0]; X[3] = X[1];
	if (K >= 1.1) { if (X[0].W != 2.f) { X[0].W = X[2].W = 2.f; V.Sujas[ALTO - 1] = true; V.Mexeu = 0.4f; } return; }
	const FTransform T = Arena->OndeEsta(V.Predio); V.Queda = FTransform(T.GetRotation(), T.GetLocation() - V.Pe); X[0] = FVector4f(V3(V.Queda.GetLocation() / 100), 0); X[1] = FVector4f(V.Queda.GetRotation().X, V.Queda.GetRotation().Y, V.Queda.GetRotation().Z, V.Queda.GetRotation().W); V.Sujas[ALTO - 1] = true; V.Mexeu = 0.4f; if (Dt <= 0.f || Q.tCai < 0.5) return;
	const E_& E = *V.E; const FTeto& Lim = Teto(); int32 Caem = 0; for (const FVivo& O : Vivos) Caem += O.bAberto && O.bCaindo && O.Queda.GetLocation().Z > -DK::Dados()->predios[O.Predio].alto * 100; const float Parte = 1.f / FMath::Max(1, Caem);
	auto Altura = [&](const E_::Peca& W) { return V.Queda.TransformPosition(FVector(W.x, W.z, W.y) * 100).Z / 100; }; auto Fora = [&](const E_::Peca& W) { const E_::Perto N = E.perto(W.x, W.z); return FVector(N.n.x, N.n.z, 0); };
	for (V.Lascou += Dt * Lim.Nascem * 4 * Parte; V.Lascou >= 1.f; V.Lascou -= 1.f) // o pé, moído contra a rua
	{
		int32 Acha = -1; for (int32 t = 0; t < 60 && Acha < 0; t++) { const int32 k = FMath::RandHelper(E.pecas.size()); const E_::Peca& W = E.pecas[k]; if (W.tipo != E_::fachada || W.vazia || V.Estado[k] != Inteiro) continue; if (const double H = Altura(W); H > 0.4 && H < 5) Acha = k; } if (Acha < 0) break;
		Fila.Add({ i, { static_cast<uint16>(Acha) }, Fora(E.pecas[Acha]) * Ale(300, 950) + FVector(0, 0, Ale(50, 420)) });
	}
	if (const int32 Devia = FMath::CeilToInt32(Lim.Blocos * Parte * FMath::Clamp((K - 0.08) / 0.6, 0.0, 1.0)); V.Blocos < Devia) // e um pedaço grande da fachada por vez
	{
		V.Blocos++; int32 Acha = -1; for (int32 t = 0; t < 80 && Acha < 0; t++) { const int32 k = FMath::RandHelper(E.pecas.size()); const E_::Peca& W = E.pecas[k]; if (W.tipo == E_::fachada && !W.vazia && !W.cega && V.Estado[k] == Inteiro && Altura(W) > 8) Acha = k; }
		if (Acha >= 0) { FNovo N; N.V = i; const E_::Peca& W = E.pecas[Acha]; const FVector F = Fora(W); N.Vel = F * Ale(180, 520) + FVector(0, 0, -250 * Q.tCai); const FVector Meio = MeioDe(i, static_cast<uint16>(Acha)) / 100; const dk::V Sal = dk::sorteiaLugar(); const double Ate = Ale(2.5f, 5.5f); for (int32 k = 0; k < static_cast<int32>(E.pecas.size()); k++) { const E_::Peca& Z = E.pecas[k]; if (Z.tipo == E_::fachada && !Z.vazia && V.Estado[k] == Inteiro && FVector::Dist(MeioDe(i, static_cast<uint16>(k)) / 100, Meio) < Ate * (1 + 0.6 * dk::ruido(dk::V(Z.x, Z.y, Z.z) * 0.3 + Sal)) && FVector::DotProduct(Fora(Z), F) > 0.7) N.Pecas.Add(static_cast<uint16>(k)); } if (N.Pecas.Num()) Fila.Add(MoveTemp(N)); }
	}
}

/** dentro de um prédio aberto, uma lâmpada acompanha quem luta: sem ela, lá só entraria a luz da rua */
void ADKEstruturas::Luzes(const dk::Partida& P, bool bVe, float Dt)
{
	for (int32 i = 0; i < 2; i++)
	{
		UPointLightComponent* L = Lampadas[i]; const dk::V& Q = P.l[i]->pos; const int32 B = bVe && !P.cena ? P.predioAberto(Q, -0.5) : -1; const bool bUm = i == 1 && P.predioAberto(P.l[0]->pos, -0.5) >= 0 && (P.l[0]->pos - Q).tam() < 5; // juntos, uma basta
		const float Quer = B >= 0 && P.predios[B].tCai < 0 && !bUm ? 26.f * (Arena ? 1.f - Arena->QuantoFalha() : 1.f) : 0.f, Tem = FMath::Lerp(L->Intensity, Quer, DK::Amort(6.f, FMath::Max(Dt, 0.f))); const bool bAcesa = Tem > 0.3f; if (L->IsVisible() != bAcesa) L->SetVisibility(bAcesa); if (FMath::Abs(Tem - L->Intensity) > 0.05f || !bAcesa) L->SetIntensity(bAcesa || Quer > 0.f ? FMath::Max(Tem, Quer > 0.f ? 0.31f : 0.f) : 0.f); if (B >= 0) L->SetWorldLocation(DK::Lugar(Q) + FVector(0, 0, 255));
	}
}

void ADKEstruturas::Andar(dk::Partida& P, float Dt, bool bVe, float Ritmo, const FDKVisao* Visao)
{
	UWorld* W = GetWorld(); if (bAquece) { bAquece = false; for (int32 i = 0; i < Vivos.Num(); i++) { Cascas[i]->SetRelativeLocation(Vivos[i].Pe); Miolos[i]->SetRelativeLocation(Vivos[i].Pe); Cascas[i]->SetVisibility(false); Miolos[i]->SetVisibility(false); } } if (!P.praca || Vivos.IsEmpty()) { P.soltas.clear(); if (bAlgum || !Muros.IsEmpty()) for (const FVivo& V : Vivos) if (V.bAberto) { Limpar(); break; } return; }
	Dt *= Ritmo; Sossego -= Dt; Soltar(P);
	bAlgum = false; for (int32 i = 0; i < Vivos.Num(); i++)
	{
		FVivo& V = Vivos[i]; const dk::Partida::PredioVivo& Q = P.predios[V.Predio]; if (Q.tCai >= 0 && !V.bAberto) Abrir(i, P); if (!V.bAberto) continue; if (Q.tCai < 0 && Q.foi.empty()) { Fechar(i); continue; } bAlgum = true; if (Q.tCai >= 0) Desabar(i, P, Dt);
	}
	if (!bAlgum) { W->bShouldSimulatePhysics = true; Pisar(P); Luzes(P, bVe, Dt); return; }
	if ((TConfere -= Dt) < 0.f) // nenhuma peça que as regras já tiraram pode continuar na parede
	{
		TConfere = 0.7f; for (int32 i = 0; i < Vivos.Num(); i++) { FVivo& V = Vivos[i]; if (!V.bAberto || P.predios[V.Predio].foi.empty() || V.bCaindo) continue; TSet<uint16> Espera; for (const FNovo& N : Fila) if (N.V == i) for (const uint16 k : N.Pecas) Espera.Add(k); const std::vector<uint8_t>& F = P.predios[V.Predio].foi; for (int32 k = 0; k < V.Estado.Num(); k++) if (F[k] && V.Estado[k] == Inteiro && !Espera.Contains(static_cast<uint16>(k))) Sumir(i, static_cast<uint16>(k)); }
	}
	/* a física anda no passo da luta: para na pausa e desacelera na câmera lenta */
	const float Real = FMath::Max(W->GetDeltaSeconds(), 1e-4f); W->bShouldSimulatePhysics = Dt > 0.f; if (FPhysScene* S = W->GetPhysicsScene()) S->SetNetworkDeltaTimeScale(FMath::Clamp(Dt / Real, 0.05f, 1.f));
	if (Dt > 0.f)
	{
		for (int32 k = Corpos.Num() - 1; k >= 0; k--)
		{
			FCorpo& Q = Corpos[k]; FVector Vel = Q.C->GetPhysicsLinearVelocity(); const FTransform T = Q.C->GetComponentTransform(); Q.Idade += Dt; if (Vel.SizeSquared() > 4500 * 4500) { Vel = Vel.GetClampedToMaxSize(4500); Q.C->SetPhysicsLinearVelocity(Vel); }
			if (T.GetLocation().Z < -500) { for (const uint16 p : Q.Pecas) Sumir(Q.V, p); Guardar(Q.C); Corpos.RemoveAtSwap(k); continue; }
			const bool bDorme = !Q.C->RigidBodyIsAwake() || (Vel.SizeSquared() < 14 * 14 && Q.C->GetPhysicsAngularVelocityInRadians().SizeSquared() < 0.05); if (!bDorme || Q.Parado <= 0.f) { const FQuat R = T.GetRotation(); const FVector D = T.GetLocation() - Vivos[Q.V].Pe - R.RotateVector(Q.Meio); for (const uint16 p : Q.Pecas) Mover(Q.V, p, R, D); } Q.Parado = bDorme ? Q.Parado + Dt : 0.f; if (Som && bVe && Vel.SizeSquared() > 200 * 200) Som->Escombros(FMath::Pow(Q.Volume, 1 / 3.f), T.GetLocation()); Bater(P, Q);
			const FVector Mudou = Vel - Q.Era; Q.Era = Vel; if (Q.Idade < 0.08f || (Mudou.Z < 240 && Mudou.SizeSquared2D() < 420 * 420)) continue; const float Baque = Mudou.Size() / 100, Tam = FMath::Pow(Q.Volume, 1 / 3.f); // bateu
			if (Folego < 3.f && Efeitos && bVe) { const V3 O(FVector(T.GetLocation().X, T.GetLocation().Y, Q.C->Bounds.GetBox().Min.Z + 10) / 100); Folego += 1.f; if (Tam > 0.5f) Efeitos->Po(O, FMath::Min(3.2f, Tam * 0.8f) * FMath::Min(1.f, Baque / 10)); Efeitos->Pedra(O, FMath::Min(5, 1 + FMath::RoundToInt32(Tam * 2)), Tam * 0.4f, 1.5f + Baque * 0.2f); }
			if (Sossego <= 0.f && Som && bVe && Tam > 0.2f) { Sossego = Tam > 1.2f ? 0.12f : 0.04f; Som->Quebra(Tam > 1.9f ? TEXT("laje") : Tam > 0.75f ? TEXT("bloco") : TEXT("entulho"), FMath::Min(1.f, Baque / 16) * FMath::Clamp(0.4f + Tam * 0.4f, 0.5f, 1.f), T.GetLocation()); if (Arena && Tam > 1.2f) Arena->Abalar(T.GetLocation(), 0.2f * Tam); if (Tam > 1.4f) P.tremor = FMath::Max(P.tremor, FMath::Min(0.5, 0.12 * Tam)); }
			if (Q.Pecas.Num() > 1 && Baque > 3.6f) Partir(P, k, Mudou);
		}
		for (int32 k = Leves.Num() - 1; k >= 0; k--)
		{
			FLeve& Q = Leves[k]; const E_::Peca& X = Vivos[Q.V].E->pecas[Q.Peca]; Q.Idade += Dt; if (Som && bVe && Q.Pousou < 0.f) Som->Escombros(0.3f, Q.P); const FQuat Deita = [&] { const FQuat G(FVector::UpVector, X.giro); const FVector Fina = X.my <= X.mx && X.my <= X.mz ? FVector::UpVector : X.mx < X.mz ? G.GetForwardVector() : G.GetRightVector(), N = Q.Q.RotateVector(Fina); return FQuat::FindBetweenNormals(N, N.Z < 0 ? -FVector::UpVector : FVector::UpVector) * Q.Q; }();
			const float Meia = FMath::Min3(X.mx, X.my, X.mz) * 100; if (Q.Pousou < 0.f) { Q.Vel.Z -= 980 * Dt; Q.P += Q.Vel * Dt; if (const float G = Q.W.Size(); G > 1e-3f) Q.Q = FQuat(Q.W / G, G * Dt) * Q.Q; if (Q.P.Z < Q.Solo + Meia + 12 && Q.Vel.Z < 0) Q.Pousou = 0.f; }
			else { Q.Pousou += Dt; const float A = DK::Amort(16.f, Dt); Q.Q = FQuat::Slerp(Q.Q, Deita, A); Q.Vel *= 1 - DK::Amort(9.f, Dt); Q.P += FVector(Q.Vel.X, Q.Vel.Y, 0) * Dt; Q.P.Z = FMath::Lerp(Q.P.Z, Q.Solo + Meia, A); }
			const FVector M = MeioDe(Q.V, Q.Peca); Mover(Q.V, Q.Peca, Q.Q, Q.P - Vivos[Q.V].Pe - Q.Q.RotateVector(M)); if (Q.Pousou > 0.5f) { FAssente A; A.V = Q.V; A.Pecas.Add(Q.Peca); A.Meio = M; A.Onde = FTransform(Q.Q, Q.P); Assentes.Add(MoveTemp(A)); Leves.RemoveAtSwap(k); }
		}
		Folego = FMath::Max(0.f, Folego - Dt * 30.f); Nascer(P); Pisar(P); Cercar(P); Paredes(P);
	}
	if (Visao) Desimpedir(*Visao, bVe); Enviar(); const bool bDentro = DKQualidade::Atual() > 1 && !DKQualidade::Leve();
	for (int32 i = 0; i < Vivos.Num(); i++)
	{
		FVivo& V = Vivos[i]; const bool b = V.bAberto && bVe; for (UStaticMeshComponent* C : { Cascas[i].Get(), Miolos[i].Get() }) if (C->IsVisible() != b) C->SetVisibility(b); if (Miolos[i]->CastShadow != bDentro) Miolos[i]->SetCastShadow(bDentro); if (!b) continue;
		V.Mexeu -= Dt; if (const bool bViva = V.Mexeu > 0.f; bViva != V.bSombraViva) { V.bSombraViva = bViva; for (UStaticMeshComponent* C : { Cascas[i].Get(), Miolos[i].Get() }) { C->ShadowCacheInvalidationBehavior = bViva ? EShadowCacheInvalidationBehavior::Always : EShadowCacheInvalidationBehavior::Rigid; C->MarkRenderStateDirty(); } } // parado, a sombra fica guardada
	}
	Luzes(P, bVe, Dt);
}

void ADKEstruturas::Aquecer(const FVector& Olho, const FVector& Frente)
{
	if (Vivos.IsEmpty()) return; const int32 i = Vivos.Num() - 1; FVivo& V = Vivos[i]; if (V.Dados.IsEmpty()) { V.Dados.Init(FVector4f(0, 0, 0, 0), LARGO * ALTO); for (int32 k = 0; k < LARGO * ALTO; k += 2) V.Dados[k + 1] = FVector4f(0, 0, 0, 1); V.Sujas.SetRange(0, ALTO, true); V.bAberto = true; Enviar(); V.bAberto = false; V.Dados.Empty(); }
	bAquece = true; for (UStaticMeshComponent* C : { Cascas[i].Get(), Miolos[i].Get() }) { C->SetWorldLocation(Olho + Frente * 4500 - FVector(0, 0, 600)); C->SetVisibility(true); }
}
