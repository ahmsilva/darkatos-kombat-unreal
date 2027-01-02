#include "DKEfeitos.h"
#include "DKFogo.h"
#include "DKArena.h"
#include "DKDestrocos.h"
#include "DKQualidade.h"
#include "DKPacotes.h"
#include "DKPonte.h"
#include "DKVento.h"
#include "DKVisao.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	using V3 = FVector3f; using ETipo = FDKPeca::ETipo;
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	bool Sorte(float P) { return FMath::FRand() < P; }
	V3 Solto() { return V3(Ale(-1, 1), Ale(-1, 1), Ale(-1, 1)); }
	V3 Metros(const FVector& P) { return V3(P * 0.01); }
	V3 Tom(const FLinearColor& C) { return V3(C.R, C.G, C.B); }
	FLinearColor Hex(const char* H) { return DK::Cor(H); }
	const FLinearColor& CorFogo() { static const FLinearColor C = Hex("#ff7a1a"); return C; }
	const FLinearColor& CorFogoClaro() { static const FLinearColor C = Hex("#ffc23d"); return C; }
	bool Escura(const FLinearColor& C) { return C.R + C.G + C.B < 0.03f; }
	/** laranja ou amarelo de fogo, que deixa o chão ardendo; energia de outra cor, e o vermelho do Dedos, não */
	bool DeFogo(const FLinearColor& C) { return C.R > 0.6f && C.G > 0.08f && C.G < C.R * 0.75f && C.B < C.R * 0.4f; }
	/** cor de lava ou de energia, que ilumina o que está em volta; as outras são cor de terra */
	bool Acesa(const FLinearColor& C) { return Escura(C) || FMath::Max3(C.R, C.G, C.B) > 0.75f; }
	bool bCidade = false; // na Praça Sete não há terra: o que levanta é pó de concreto e de asfalto
	const FLinearColor& TerraClara() { static const FLinearColor C = Hex("#a98663"), D = Hex("#99948b"); return bCidade ? D : C; }
	const FLinearColor& TerraFunda() { static const FLinearColor C = Hex("#6b4d36"), D = Hex("#5f5c57"); return bCidade ? D : C; }
	const FLinearColor& Fuligem() { static const FLinearColor C = Hex("#38302b"); return C; }
	const FLinearColor VaporClaro(0.8f, 0.87f, 0.94f), VaporFundo(0.55f, 0.67f, 0.79f), CristalCor(0.8f, 0.93f, 1.f); // o ar gelado e o brilho dos cristais
	/** a cor de terra que as regras pedem, em cinza quando a luta é na cidade */
	FLinearColor DoLugar(const FLinearColor& C) { if (!bCidade || Acesa(C) || C.R <= C.B * 1.15f) return C; const float L = C.R * 0.35f + C.G * 0.5f + C.B * 0.15f; return FLinearColor(L * 1.05f, L, L * 0.93f); }
	/** o mesmo que Quantas, com sorteio em vez de guardar o resto */
	int32 Vezes(float PorSegundo, float Dt) { const float N = PorSegundo * Dt; return FMath::Min(FMath::FloorToInt32(N) + Sorte(FMath::Frac(N)), 40); }
	/** um ponto sorteado num disco deitado */
	V3 Disco(float R) { const float A = Ale(0, UE_TWO_PI), D = R * FMath::Sqrt(FMath::FRand()); return V3(FMath::Cos(A) * D, FMath::Sin(A) * D, 0); }
	/** quantas peças soltar neste quadro, guardando o resto para o próximo */
	int32 Quantas(float& Sobra, float PorSegundo, float Dt) { Sobra += PorSegundo * Dt; const int32 N = FMath::FloorToInt32(Sobra); Sobra -= N; return FMath::Min(N, 12); }
	/** perto de assentar, o bloco tomba para a face larga em vez de parar em pé */
	void Tomba(float& A, float K) { A += (FMath::RoundToFloat(A / 180.f) * 180.f - A) * K; }
	constexpr int32 NR = 33, NG = 7, PG = 9, NT = NR + NG * PG; // pontos do relâmpago: caminho, galhos e pontos de cada galho
	constexpr int32 GR = 65, GG = 13, GP = 17, GT = GR + GG * GP; constexpr float Desce = 0.06f; // o raio de tempestade: sete galhos no caminho e seis nos galhos; Desce: segundos até chegar
	/** quebra um trecho ao meio várias vezes */
	void Parte(TArray<V3>& P, int32 De, int32 N, float Amp) { for (int32 k = N; k > 1; k >>= 1, Amp *= 0.56f) for (int32 q = De; q < De + N; q += k) P[q + k / 2] = (P[q] + P[q + k]) * 0.5f + Solto() * Amp; }
}

FDKPaleta::FDKPaleta(const FLinearColor& C)
{
	if (Escura(C)) { bPreto = true; Cor = V3(0.2f, 0.08f, 0.62f); Quente = V3(0.62f, 0.5f, 1.f); } // preta: miolo escuro com contorno lilás
	else if (C.R > 0.6f && C.B < 0.25f && C.G < 0.7f) { Cor = V3(1.f, FMath::Min(0.2f, C.G * 0.8f + 0.012f), 0.006f); Quente = V3(1.f, 0.34f + C.G * 0.5f, 0.1f + C.B * 0.3f); } // vermelho e laranja esquentam como fogo
	else { Cor = Tom(C) / FMath::Max3(C.R, C.G, C.B); Quente = FMath::Lerp(Cor, V3::OneVector, 0.55f); }
}

ADKEfeitos::ADKEfeitos()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Raiz"); Pacotes = CreateDefaultSubobject<UDKPacotes>("Pacotes");
	for (int32 i = 0; i < NLotes; i++) { UDKLote* L = CreateDefaultSubobject<UDKLote>(*FString::Printf(TEXT("Lote%d"), i)); L->SetupAttachment(RootComponent); Lotes.Add(L); }
	for (int32 i = 0; i < 4; i++) // quatro luzes emprestadas a cada quadro para as fontes mais fortes
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i));
		L->SetupAttachment(RootComponent); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetVisibility(false); L->SetIndirectLightingIntensity(0.f); L->SetSourceRadius(20.f); L->SetSpecularScale(0.35f); L->SetVolumetricScatteringIntensity(1.8f); // o ar em volta do golpe também acende
		Lampadas.Add(L);
	}
	for (int32 i = 0; i < 3; i++)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Lascas%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false);
		Rochas.Add(C);
	}
	for (int32 i = 0; i < 3; i++) // os blocos grandes ficam à parte: poucos, e fazem sombra
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Blocos%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetCastShadow(true); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false);
		Grandes.Add(C);
	}
	for (int32 i = 0; i < 3; i++)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Gelos%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false);
		Gelos.Add(C);
	}
}

void ADKEfeitos::BeginPlay()
{
	Super::BeginPlay(); Pacotes->Ler();
	const TCHAR* Nomes[NLotes] = { TEXT("M_Luz"), TEXT("M_Filme"), TEXT("M_Aura"), TEXT("M_Aura_Sol"), TEXT("M_Bola"), TEXT("M_Raio"), TEXT("M_Luz"), TEXT("M_Torto_Raio"), TEXT("M_Torto_Onda"), TEXT("M_Ar"), TEXT("M_Torto_Ar") };
	for (int32 i = 0; i < NLotes; i++) Lotes[i]->Usar(DK::Material(Nomes[i]), 4 + i);
	Lascas.SetNum(MaxLascas); Blocos.SetNum(MaxBlocos); UMaterialInterface* Rocha = DK::Material(TEXT("M_Lasca"));
	for (FLasca& L : Lascas) L.A = FRotator3f(Ale(0, 360), Ale(0, 360), 0);
	for (int32 i = 0; i < 6; i++)
	{
		const bool bGrande = i >= 3; UInstancedStaticMeshComponent* C = bGrande ? Grandes[i - 3] : Rochas[i]; UStaticMesh* M = bGrande ? DK::Forma(*FString::Printf(TEXT("SM_Bloco%d"), i - 2)) : nullptr;
		C->SetStaticMesh(M ? M : DK::Forma(*FString::Printf(TEXT("SM_Lasca%d"), i % 3 + 1))); C->SetMaterial(0, Rocha); C->SetNumCustomDataFloats(6); // tamanho, sorteio, nada, calor
		TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)), (bGrande ? MaxBlocos : MaxLascas) / 3); C->AddInstances(T, false, true);
	}
	Cacos.SetNum(MaxCacos); for (int32 i = 0; i < 3; i++) // o gelo usa a forma das lascas, com material próprio
	{
		UInstancedStaticMeshComponent* C = Gelos[i]; C->SetStaticMesh(DK::Forma(*FString::Printf(TEXT("SM_Lasca%d"), i + 1))); C->SetMaterial(0, DK::Material(TEXT("M_Caco"))); C->SetNumCustomDataFloats(6);
		TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)), MaxCacos / 3); C->AddInstances(T, false, true);
	}
}

/* ---------- peças soltas ---------- */
void ADKEfeitos::Brilho(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O)
{
	if (Pontos.Num() >= MaxPontos) return;
	const bool bPreto = Escura(Cor); // luz somada não escurece nada, então a energia preta cobre o fundo
	Pontos.Add({ P, Vel, Tom(Cor), Vida, Vida, bPreto ? Tam * 0.8f : Tam, O.G, O.Freio, O.Cresce, O.Alfa, FMath::FRand(), bPreto ? ETipo::Sombra : ETipo::Ponto, O.Turb });
}
void ADKEfeitos::Poeira(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O) { if (Pontos.Num() < MaxPontos) Pontos.Add({ P, Vel, Tom(Cor), Vida, Vida, Tam, O.G, O.Freio, O.Cresce, O.Alfa, FMath::FRand(), ETipo::Poeira, O.Turb }); }

void ADKEfeitos::Filme(EFilme Qual, const V3& P, const FLinearColor& Cor, const FFilmeOp& O)
{
	if (Filmes.Num() >= MaxFilmes) Filmes.RemoveAt(0);
	const bool bPo = Qual >= Fumaca && Qual < ChamaNegra, bLuz = Qual == Terra || Qual == Nuvem; const FDKPaleta C(bLuz ? O.Luz : Cor); FFilme F; F.P = P; F.Vel = O.Vel; F.Tipo = Qual + (C.bPreto && !bPo && Qual != ChamaNegra ? 10 : 0); F.bFixo = Qual <= Estouro || Qual == Terra || Qual == Gasolina; F.Cor = bPo ? Tom(Cor) : C.Cor; F.Quente = bLuz ? FMath::Lerp(C.Cor, C.Quente, C.bPreto ? 0.f : 0.35f) : C.Quente;
	F.Vida = F.Max = O.Vida; F.Espera = O.Espera; F.Tam = O.Tam; F.Cresce = O.Cresce; F.Sobe = O.Sobe; F.Freio = O.Freio; F.Giro = Qual == Gasolina ? 0.f : bLuz ? Ale(-0.4f, 0.4f) : Ale(0, UE_TWO_PI); F.Gira = O.Gira; F.Alfa = O.Alfa; F.Brilho = bLuz ? O.Acende : O.Brilho; F.Fase = FMath::FRand(); F.Vira = (bLuz || Qual >= ChamaNegra) && Sorte(0.5f) ? -1.f : 1.f; F.Estica = O.Estica; Filmes.Add(F); // a terra e a fumaça grossa quase não giram: a luz delas vem de cima
}

void ADKEfeitos::Fagulha(const V3& P, const V3& Vel, const FLinearColor& Cor, const FFagulhaOp& O)
{
	if (Fagulhas.Num() >= MaxFagulhas) Fagulhas.RemoveAtSwap(FMath::RandHelper(Fagulhas.Num()));
	const FDKPaleta C(Cor); const float Vida = O.Vida > 0 ? O.Vida : Ale(0.35f, 1.f); Fagulhas.Add({ P, Vel, C.Cor, C.Quente, Vida, Vida, O.Larg > 0 ? O.Larg : Ale(0.012f, 0.03f), O.G, O.Brilho });
}
void ADKEfeitos::Chuva(const V3& P, const FLinearColor& Cor, int32 N, float Forca, const FFagulhaOp& O)
{
	for (int32 i = 0; i < N; i++) { FFagulhaOp Q = O; Q.Vida = O.Vida * Ale(0.5f, 1.2f); Fagulha(P, V3(Ale(-1, 1), Ale(-1, 1), Ale(-0.35f, 1)).GetSafeNormal() * (Forca * Ale(0.25f, 1)), Cor, Q); }
}

void ADKEfeitos::Relampago(const V3& A, const V3& B, const FLinearColor& Cor, float Larg, float Dura, float Torto)
{
	if (Fios.Num() >= 72) Fios.RemoveAt(0);
	FFio F; F.Pt.SetNumZeroed(NT); F.F.SetNumZeroed(NT); F.A = A; F.B = B; F.Cor = FDKPaleta(Cor); F.Larg = Larg; F.Dura = Dura; F.Torto = Torto; Fios.Add(MoveTemp(F));
}
void ADKEfeitos::Corte(const V3& P, const FLinearColor& Cor, float Ang, float Tam, float Dura) { if (Cortes.Num() >= 10) Cortes.RemoveAt(0); Cortes.Add({ P, Tom(Escura(Cor) ? FLinearColor(FDKPaleta(Cor).Cor) : Cor), Ang, Tam, Dura, 0.f, Escura(Cor) }); }
void ADKEfeitos::Raiao(const V3& A, const V3& B, const FLinearColor& Cor, float Larg, float Dura, float Torto)
{
	if (Fios.Num() >= 72) Fios.RemoveAt(0);
	FFio X; X.A = A; X.B = B; X.Cor = FDKPaleta(Cor); X.Larg = Larg; X.Dura = Dura + Desce; X.Torto = Torto; X.bGrande = true; X.Pt.SetNumZeroed(GT); X.F.SetNumZeroed(GT);
	TArray<V3>& P = X.Pt; const float Comp = V3::Dist(A, B); const V3 Rumo = (B - A).GetSafeNormal(); P[0] = A; P[GR - 1] = B; Parte(P, 0, GR - 1, Comp * Torto * 1.25f);
	for (int32 g = 0; g < GG; g++) // o galho abre para o lado sem deixar de ir na direção do raio; os últimos nascem dos primeiros
	{
		const int32 k = GR + g * GP, Mae = g < 7 ? 0 : GR + FMath::RandHelper(7) * GP, o = g < 7 ? 4 + FMath::RandHelper(GR - 16) : Mae + 3 + FMath::RandHelper(GP - 7); const float L = Comp * (g < 7 ? Ale(0.12f, 0.34f) : Ale(0.05f, 0.14f));
		P[k] = P[o]; P[k + GP - 1] = P[o] + (Rumo + Solto() * 0.75f).GetSafeNormal() * L; Parte(P, k, GP - 1, L * 0.09f);
	}
	X.Veu.SetNumZeroed(NR); for (int32 i = 0; i < NR; i++) { V3 S = V3::ZeroVector; int32 N = 0; for (int32 k = FMath::Max(0, i * 2 - 9); k <= FMath::Min(GR - 1, i * 2 + 9); k++, N++) S += P[k]; X.Veu[i] = S / N; } // o véu acompanha o caminho sem os cotovelos
	X.Golpe[0] = Desce; X.Golpe[1] = Desce + Ale(0.07f, 0.11f); X.Golpe[2] = Desce + Ale(0.15f, 0.24f); Fios.Add(MoveTemp(X));
}

void ADKEfeitos::AndaRaiao(FFio& X, float Dt, TArray<FDKFio>& Saem)
{
	const float T = X.T, U = FMath::Min(1.f, T / Desce); const bool bVeio = T >= Desce; X.T += Dt; float Forca = 0.f, Galhos = 1.f;
	if (!bVeio) Forca = 0.3f; // a ponta desce fraca, procurando o caminho
	else
	{
		for (int32 i = 0; i < 3; i++) if (T >= X.Golpe[i]) Forca += (i ? 0.75f : 1.15f) * FMath::Exp(-(T - X.Golpe[i]) * (i ? 17.f : 13.f)); // estoura e pisca mais duas vezes pelo mesmo caminho
		Forca = FMath::Min(1.3f, Forca + 0.12f) * FMath::Min(1.f, (X.Dura - T) / (X.Dura * 0.35f)); Galhos = 0.12f + 0.88f * FMath::Exp(-(T - Desce) * 9.f); // os galhos morrem antes do tronco
	}
	if (Forca <= 0.f) return;
	if (bVeio && !X.bCaiu)
	{
		X.bCaiu = true; const V3 Pe = X.A.Z < X.B.Z ? X.A : X.B; // os que sobem também queimam o chão de onde saíram
		if (Pe.Z < 200.f) Quedas.Add({ Pe, FLinearColor(X.Cor.Cor.X, X.Cor.Cor.Y, X.Cor.Cor.Z), FMath::Clamp(X.Larg * 2.2f, 0.4f, 2.5f) }); // no espaço ele só risca
	}
	if (const float N = Forca * FMath::Clamp(X.Larg * 2.f, 0.25f, 1.5f); bVeio && X.B.Z < 200.f && N > Luzeiro) { Luzeiro = N; OndeLuzeiro = X.A.Z > X.B.Z ? X.A : X.B; }
	FDKFio Y; Y.Tronco = GR; Y.Galho = GP; Y.Cor = X.Cor.Cor; Y.Quente = X.Cor.Quente; Y.bPreto = X.Cor.bPreto; Y.Larg = X.Larg * 100.f * (bVeio ? 0.7f + 0.3f * FMath::Min(1.f, Forca) : 0.35f); Y.Alfa = Forca; Y.P.Reserve(GT); Y.F.SetNumUninitialized(GT);
	for (const V3& Q : X.Pt) Y.P.Add(Q * 100.f);
	const float Ate = U * (GR - 1), Comp = FMath::Max(V3::DistSquared(X.A, X.B), 0.01f);
	for (int32 k = 0; k < GT; k++)
	{
		if (k < GR) { Y.F[k] = FMath::Clamp(Ate - k + 1.f, 0.f, 1.f); continue; }
		const int32 g = (k - GR) / GP, i = (k - GR) % GP; const float Nasce = V3::DotProduct(X.Pt[k] - X.A, X.B - X.A) / Comp; Y.F[k] = (g < 7 ? 0.75f : 0.45f) * (1.f - 0.85f * i / (GP - 1)) * Galhos * (Nasce < U ? 1.f : 0.f);
	}
	if (bVeio && !Y.bPreto) { FDKFio V; V.bVeu = true; V.Cor = Y.Cor; V.Quente = Y.Quente; V.Larg = X.Larg * 100.f * 5.f; V.Alfa = FMath::Min(1.f, Forca); V.F.Init(1.f, NR); for (const V3& Q : X.Veu) V.P.Add(Q * 100.f); Saem.Add(MoveTemp(V)); }
	Saem.Add(MoveTemp(Y));
}
void ADKEfeitos::Queimar(const FQueda& Q)
{
	const V3& Pe = Q.P; const FLinearColor& C = Q.Cor; const float G = Q.G;
	Pisca(Pe + V3(0, 0, 1.2f), C, 85.f * G, 18.f + 14.f * G, 0.34f); Brilho(Pe, V3::ZeroVector, C, 4.2f * G, 0.18f);
	Onda(Pe + V3(0, 0, 0.15f), C, 2.4f * G, 0.26f);
	if (Pe.Z < Chao(Pe) + 1.f) for (int32 i = FMath::RoundToInt32(4 * G); i > 0; i--) { FPontoOp O; O.Cresce = 1.8f; O.Alfa = 0.22f; O.Freio = 1.8f; const V3 D = Disco(1); Poeira(Pe + D * 0.4f, D * Ale(1.8f, 5.5f) + V3(0, 0, Ale(0.6f, 2.5f)), Fuligem(), Ale(0.85f, 1.6f) * G, Ale(0.75f, 1.5f), O); }
}
void ADKEfeitos::Negra(const V3& Pe, const V3& Vel, float Tam, float Vida, float Brilho_, float Espera)
{
	constexpr float Alto = 1.9f; FFilmeOp O; O.Vel = Vel; O.Tam = Tam; O.Cresce = 1.18f; O.Vida = Vida; O.Sobe = 1.5f; O.Brilho = Brilho_; O.Espera = Espera; O.Estica = Alto; Filme(ChamaNegra, Pe + Vel.GetSafeNormal(1e-4f, V3(0, 0, 1)) * (Tam * Alto * 0.46f), FLinearColor::Black, O);
}
void ADKEfeitos::BolaNegra(const V3& P, float R, const V3& Vel, int32 N)
{
	Ponto(P, FLinearColor::Black, R * 3.2f); const V3 Tras = -Vel.GetSafeNormal(1e-4f, V3::ZeroVector); const bool bVoa = Vel.SizeSquared() > 1.f;
	for (int32 i = 0; i < N; i++)
	{
		const V3 Onde = P + Solto().GetSafeNormal() * R * Ale(0.f, 0.55f) - Vel * (bVoa ? Ale(0.f, 0.016f) : 0.f), V = bVoa ? Tras * Ale(2.f, 4.f) + Solto() * 0.8f + V3(0, 0, Ale(0.2f, 0.9f)) : Solto() * 0.5f + V3(0, 0, Ale(0.8f, 2.f));
		Negra(Onde - (bVoa ? V3::ZeroVector : V3(0, 0, R * 0.6f)), V, R * Ale(1.7f, 2.6f), Ale(0.18f, 0.36f), Ale(0.7f, 1.2f));
		if (Sorte(0.12f)) { FFagulhaOp O; O.Vida = Ale(0.25f, 0.6f); O.Larg = 0.007f; O.G = -1.5f; O.Brilho = 5; Fagulha(Onde, V + Solto() * 2.f, FLinearColor(0.9f, 0.09f, 0.02f), O); }
	}
	Luz(P, V3(0.8f, 0.16f, 0.06f), 2.f + R * 4, 6);
}
void ADKEfeitos::EstouraNegro(const V3& P, float R)
{
	static const FLinearColor Fuligem(0.008f, 0.008f, 0.01f);
	for (int32 i = 0, N = FMath::RoundToInt32(8 + R * 9); i < N; i++) { const V3 D = Solto().GetSafeNormal(1e-4f, V3(0, 0, 1)); Negra(P + D * R * Ale(0.05f, 0.4f), D * R * Ale(1.f, 2.6f) + V3(0, 0, Ale(0.5f, 1.6f)), R * Ale(0.5f, 0.95f), Ale(0.35f, 0.75f), 1.3f, Ale(0.f, 0.05f)); }
	for (int32 i = 0, N = FMath::RoundToInt32(2 + R * 3); i < N; i++) { FPontoOp O; O.Cresce = 2.f; O.Alfa = 0.5f; O.Freio = 1.5f; Poeira(P + Solto() * R * 0.4f, Solto() * R + V3(0, 0, Ale(0.6f, 1.6f)), Fuligem, R * Ale(0.6f, 1.1f), Ale(0.7f, 1.3f), O); }
	FFagulhaOp Q; Q.Vida = 0.5f; Chuva(P, FLinearColor(0.9f, 0.09f, 0.02f), FMath::RoundToInt32(3 + R * 5), 3 + R * 4, Q); Pisca(P, FLinearColor(1.f, 0.2f, 0.08f), 6 + R * 9, 5 + R * 3, 0.2f);
}
void ADKEfeitos::Faiscas(const V3& P, const FLinearColor& Cor, float Raio, int32 N, float Larg) { for (int32 i = 0; i < N; i++) Relampago(P + Solto() * Raio * 0.4f, P + Solto() * Raio, Cor, Larg, 0.1f, 0.16f); }
void ADKEfeitos::Onda(const V3& P, const FLinearColor& Cor, float Raio, float Dura) { if (Ondas.Num() >= 18) Ondas.RemoveAt(0); Ondas.Add({ P, FDKPaleta(Cor).Cor, Raio, Dura, 0.f, FMath::FRand(), FMath::Min3(Cor.R, Cor.G, Cor.B) > 0.55f }); }

void ADKEfeitos::Impacto(const V3& P, const FLinearColor& Cor, float Forca)
{
	const FDKPaleta C(Cor); // sem faísca nenhuma: um clarão curto, um sopro de pó e o anel de ar
	FPontoOp Q; Q.Freio = 5; Q.Cresce = 1.6f; Q.Alfa = 0.2f; for (int32 i = 0; i < 2 + Forca * 3; i++) Poeira(P, Solto().GetSafeNormal() * Ale(1.5f, 3.f + Forca * 3.f), VaporClaro, Ale(0.14f, 0.26f + Forca * 0.12f), Ale(0.16f, 0.32f), Q);
	if (!C.bPreto) Brilho(P, V3::ZeroVector, FLinearColor(C.Quente), 0.5f + Forca * 0.7f, 0.06f);
	if (Forca > 0.6f) Onda(P, Cor, 0.9f + Forca * 1.4f, 0.2f);
	Pisca(P, Cor, 6 + Forca * 14, 14, 0.14f);
}

void ADKEfeitos::Explodir(const V3& P, FLinearColor Cor, float R)
{
	if (FMath::Min3(Cor.R, Cor.G, Cor.B) > 0.45f) Cor = Hex("#ff9a4a"); // branca ou quase: arde como fogo comum
	const FDKPaleta C(Cor); const float Vida = 1.25f + R * 0.09f;
	Onda(P, Cor, R * 2.3f, 0.4f + R * 0.035f); if (!C.bPreto) Brilho(P, V3::ZeroVector, FLinearColor(C.Quente), R * 1.15f, 0.08f);
	Pisca(P + V3(0, 0, R * 0.7f), Cor, 40 + R * 26, 14 + R * 8, 0.7f + R * 0.05f); // no alto, para não queimar um ponto só do chão
	// a bola de fogo principal e estouros menores em volta, um pouco atrasados
	FFilmeOp F; F.Tam = R * 3; F.Cresce = 1.25f; F.Vida = Vida; F.Vel = V3(0, 0, R * 0.12f); F.Gira = Ale(-0.15f, 0.15f); F.Brilho = 1.15f; const float Alto_ = P.Z - Chao(P); if (R >= 1.5f && DeFogo(Cor) && Alto_ > -1.f && Alto_ < R * 0.8f) { Combustivel(V3(P.X, P.Y, P.Z - Alto_ + 0.02f), R * 3.4f, Vida * 1.25f); F.Tam *= 0.7f; F.Vida *= 0.8f; } Filme(Explosao, P, Cor, F); // fogo comum perto do chão: sobe em bola de gasolina
	for (int32 i = 0; i < FMath::Min(5.f, 2 + R * 0.35f); i++)
	{
		const V3 D = V3(Ale(-1, 1), Ale(-1, 1), Ale(-0.15f, 0.9f)).GetSafeNormal(); FFilmeOp E; E.Tam = R * Ale(1.1f, 1.9f); E.Cresce = 1.3f; E.Vida = Vida * Ale(0.65f, 0.95f); E.Espera = Ale(0.02f, 0.05f + R * 0.02f); E.Vel = D * R * 0.55f; E.Freio = 1.6f; E.Gira = Ale(-0.3f, 0.3f);
		Filme(Estouro, P + D * R * Ale(0.45f, 0.8f), Cor, E);
	}
	FFagulhaOp O; O.Vida = 0.9f + R * 0.06f; O.Larg = 0.014f + R * 0.004f; O.Brilho = 12; if (R > 4.5f) Chuva(P, Cor, FMath::CeilToInt32(R * 5), 9 + R * 3.2f, O); // só as enormes soltam estilhaço: nas do tamanho de um golpe vira chuva de faísca
	FPontoOp Q; Q.Freio = 0.6f; for (int32 i = 0; i < R * 1.6f; i++) Brilho(P + V3(Ale(-R, R) * 0.6f, Ale(-R, R) * 0.6f, Ale(0, R)), V3(Ale(-1, 1), Ale(-1, 1), Ale(0.6f, 2.6f)), C.bPreto ? Cor : FLinearColor(C.Cor), Ale(0.05f, 0.13f), Ale(0.7f, 1.8f), Q); // brasas que sobem
	if (P.Z < R) Po(P, R * 0.6f);
	if (const float Piso_ = Chao(P); R >= 2.2f && DeFogo(Cor) && P.Z - Piso_ < R && P.Z > Piso_ - 1.f) Pacotes->Queimar(FVector(P.X, P.Y, Piso_) * 100.0, R, 3.f + R * 0.3f);
	if (P.Z < R && R >= 4.f) { FFilmeOp T; T.Tam = R * 1.9f; T.Cresce = 1.4f; T.Vida = Vida * 0.9f; T.Vel = V3(0, 0, R * 0.7f); T.Freio = 1.2f; T.Alfa = 0.45f; T.Luz = Cor; T.Acende = 1.4f; Filme(Terra, V3(P.X, P.Y, P.Z + R * 0.5f), TerraFunda(), T); } // as grandes levantam o chão
}

/** quanto o quadro do filme da gasolina já abriu, de 0,4 a 1: a mesma conta de JANELA em Ferramentas/arena/explosao_gasolina.py */
static float AbreGasolina(float U) { return (110.f + 245.f * (1.f - FMath::Exp(-(4.f + 96.f * FMath::Pow(U, 1.25f)) / 32.f))) / 344.f; }
void ADKEfeitos::Combustivel(const V3& Pe, float Alto, float Vida, float Espera, float Brilho_)
{
	FFilmeOp O; O.Tam = Alto; O.Vida = Vida; O.Espera = Espera; O.Brilho = Brilho_; Filme(Gasolina, Pe, CorFogo(), O);
}
void ADKEfeitos::AndaRojoes(float Dt)
{
	for (int32 i = Rojoes.Num() - 1; i >= 0; i--)
	{
		FRojao& D = Rojoes[i]; if ((D.Vida -= Dt) <= 0.f) { Rojoes.RemoveAtSwap(i); continue; }
		if (!D.bNoChao)
		{
			D.Vel.Z -= 13.f * Dt; D.Vel *= FMath::Exp(-0.25f * Dt); D.P += D.Vel * Dt;
			if (const float B = Chao(D.P) + 0.1f; D.P.Z < B) { if (D.P.Z < B - 1.2f) { Rojoes.RemoveAtSwap(i); continue; } D.P.Z = B; if (D.Vel.Z < -5.f) { D.Vel *= V3(0.45f, 0.45f, -0.28f); D.P.Z += 0.02f; } else { D.bNoChao = true; D.Vel = V3::ZeroVector; D.Vida = FMath::Min(D.Vida, Ale(1.6f, 3.6f)); } }
		}
		const float Forca = FMath::Min(1.f, D.Vida * 1.2f); D.Fogo += Dt * (D.bNoChao ? 9.f : 26.f); D.Fumo += Dt * (D.bNoChao ? 2.5f : 11.f);
		for (; D.Fogo >= 1.f; D.Fogo -= 1.f) { FFilmeOp O; O.Vel = D.Vel * 0.18f + Solto() * 0.35f; O.Tam = D.R * Ale(1.9f, 3.1f) * (0.5f + 0.5f * Forca); O.Cresce = 1.5f; O.Vida = Ale(0.22f, 0.46f); O.Sobe = 3.4f; O.Gira = Ale(-2.f, 2.f); O.Brilho = Ale(0.7f, 1.1f) * Forca; Filme(Fogo, D.P - D.Vel * (Dt * FMath::FRand()) + V3(0, 0, D.R * 0.5f), CorFogo(), O); }
		for (; D.Fumo >= 1.f; D.Fumo -= 1.f) { FFilmeOp O; O.Vel = D.Vel * 0.06f + V3(0, 0, 0.7f); O.Tam = D.R * Ale(1.8f, 2.8f); O.Cresce = 2.6f; O.Vida = Ale(0.9f, 1.7f); O.Freio = 0.8f; O.Gira = Ale(-0.4f, 0.4f); O.Alfa = 0.42f * Forca; O.Luz = CorFogo(); O.Acende = 0.8f; Filme(Nuvem, D.P, Fuligem(), O); }
	}
}
void ADKEfeitos::ExplodirCarro(const V3& P, float F)
{
	const FLinearColor& Fogo_ = CorFogo(); const int32 Q = DKQualidade::Atual(); const float R = 2.5f * F, Chao_ = Chao(P); const V3 Pe(P.X, P.Y, Chao_ + 0.02f), No = P.Z - Chao_ > 3.f ? V3(P.X, P.Y, P.Z - 1.2f) : Pe; // No: de onde a bola de fogo sai; se o carro estoura no ar, é dele
	// o clarão e a onda de choque: um instante só
	Brilho(P, V3::ZeroVector, CorFogoClaro(), 7.5f * F, 0.09f); Onda(P, CorFogoClaro(), 11.f * F, 0.42f); Entorta(P, 7.f * F, 1.f); Pisca(P + V3(0, 0, 2.6f), Fogo_, 330.f * F, 46.f, 0.45f); Pisca(P + V3(0, 0, 4.f * F), Fogo_, 170.f * F, 40.f, 1.9f);
	// a bola de fogo de combustível, e as que pegam logo depois, cada uma num canto
	Combustivel(No, 12.5f * F, 2.5f, 0.f, 1.15f); Combustivel(No + Disco(1.3f * F), 8.f * F, 2.1f, 0.09f, 1.05f); if (Q) { Combustivel(No + Disco(2.4f * F), 6.f * F, 1.8f, 0.24f); Combustivel(No + Disco(1.6f * F), 5.f * F, 1.6f, Ale(0.75f, 1.1f), 0.95f); }
	for (int32 i = 0, N = Q ? 5 : 2; i < N; i++) { const V3 D = V3(Ale(-1, 1), Ale(-1, 1), Ale(0.1f, 0.8f)).GetSafeNormal(); FFilmeOp O; O.Tam = R * Ale(1.0f, 1.7f); O.Cresce = 1.5f; O.Vida = Ale(0.7f, 1.1f); O.Espera = Ale(0.f, 0.08f); O.Vel = D * Ale(5.f, 9.f) * F; O.Freio = 2.4f; O.Gira = Ale(-0.4f, 0.4f); O.Brilho = 1.1f; Filme(Estouro, P + D * R * 0.35f, Fogo_, O); } // os novelos que saltam para os lados
	// a coluna preta: nasce depois do fogo, por cima dele, e sobe; embaixo fica limpo, para se ver quem luta
	for (int32 i = 0, N = Q ? 9 : 3; i < N; i++)
	{
		FFilmeOp O; O.Tam = R * Ale(1.5f, 2.2f); O.Cresce = 2.8f; O.Vida = Ale(4.f, 6.5f); O.Espera = 0.55f + 0.22f * i; O.Vel = V3(Ale(0.2f, 1.1f), Ale(-0.4f, 0.4f), Ale(3.8f, 5.6f)); O.Freio = 0.32f; O.Gira = Ale(-0.12f, 0.12f); O.Alfa = 0.9f; O.Luz = Fogo_; O.Acende = FMath::Max(0.3f, 2.2f - 0.25f * i); Filme(Nuvem, P + Disco(R * 0.35f) + V3(0, 0, R * 1.1f), Hex("#15130f"), O);
	}
	Fumaceira(P + V3(0, 0, 0.6f), Fogo_, 1.15f * F, Q ? 8.f : 4.f); Brasas(P, Fogo_, 2.2f * F, Q ? 44 : 16); Labareda(P, 1.2f * F, V3::ZeroVector, Q ? 14 : 6);
	// destroços em chamas, que desenham arcos de fogo e fumaça
	for (int32 i = 0, N = Q > 1 ? 8 : Q ? 5 : 3; i < N && Rojoes.Num() < 24; i++) { const float A = UE_TWO_PI * (i + Ale(-0.35f, 0.35f)) / N, V = Ale(5.5f, 12.f); Rojoes.Add({ P + V3(0, 0, 0.5f), V3(FMath::Cos(A) * V, FMath::Sin(A) * V, Ale(6.f, 13.f)), Ale(0.13f, 0.27f) * F, Ale(2.6f, 4.8f) }); }
	FFagulhaOp O; O.Vida = 1.4f; O.Larg = 0.024f; O.Brilho = 14; Chuva(P, CorFogoClaro(), Q ? 60 : 24, 17.f, O); Pedra(P, Q ? 18 : 7, 0.8f * F, 12.f, V3(5.f, 1.1f, 0.12f)); // estilhaços em brasa
	for (int32 i = 0, N = Q ? 40 : 12; i < N; i++) Caco(P + V3(Ale(-1, 1), Ale(-1, 1), Ale(0, 0.7f)) * F, V3(Ale(-1, 1), Ale(-1, 1), Ale(0.2f, 1.1f)) * Ale(5.f, 14.f), Ale(0.03f, 0.08f), Ale(2.f, 4.5f));
	// o anel de pó que corre pelo asfalto e a gasolina que continua queimando no chão
	if (P.Z - Chao_ < 4.f) { PoRasteiro(Pe, TerraClara(), 9.f * F, 1.3f); Pacotes->Queimar(FVector(Pe) * 100.0, R * 1.2f, 9.f); }
	if (Arena) { Arena->Poeirar(FVector(P) * 100, 0.65f * F); Arena->Abalar(FVector(P) * 100, 1.1f * F); } if (Destrocos) Destrocos->Cratera(Pe, 1.25f * F, 0.9f);
}

void ADKEfeitos::VestirPedras()
{
	bPedraDaPraca = bCidade; UMaterialInterface* M = DK::Material(bCidade ? TEXT("M_Lasca_Praca") : TEXT("M_Lasca")); if (M) for (TArray<TObjectPtr<UInstancedStaticMeshComponent>>* Q : { &Rochas, &Grandes }) for (UInstancedStaticMeshComponent* C : *Q) C->SetMaterial(0, M);
}

void ADKEfeitos::Po(const V3& P, float F)
{
	static const FLinearColor DaIlha = Hex("#b0906b"), DaPraca = Hex("#a19c93"); const FLinearColor Cor = bCidade ? DaPraca : DaIlha; FPontoOp O; O.Freio = 3.4f; O.Cresce = 1.2f; O.Alfa = 0.34f; F = FMath::Min(F, 5.f);
	for (int32 i = 0; i < 4 + F * 3; i++) { const float A = Ale(0, UE_TWO_PI), V = Ale(1.5f, 4 + F * 2.6f), S = FMath::Sin(A), C = FMath::Cos(A); Poeira(V3(P.X + C * 0.3f, P.Y + S * 0.3f, 0.25f), V3(C * V, S * V, Ale(0.3f, 1.1f + F * 0.6f)), Cor, Ale(0.35f, 0.6f + F * 0.18f), Ale(0.45f, 0.8f + F * 0.07f), O); }
}

void ADKEfeitos::Pedra(const V3& P, int32 N, float Esp, float Forca, const V3& Calor) // muitas pequenas, poucas grandes
{
	for (int32 i = 0; i < N * 1.5f; i++)
	{
		VezLasca = (VezLasca + 1) % MaxLascas; FLasca& D = Lascas[VezLasca]; D.P = V3(P.X + Ale(-Esp, Esp), P.Y + Ale(-Esp, Esp), FMath::Max(0.3f, P.Z + Ale(-Esp, Esp)));
		D.E = 0.07f + (0.2f + Esp * 0.24f) * FMath::Pow(FMath::FRand(), 2.6f); D.Vel = V3(Ale(-1, 1), Ale(-1, 1), Ale(0.3f, 1.3f)) * Forca * (1.15f - FMath::Min(0.5f, D.E * 0.5f));
		D.R = FRotator3f(Ale(-515, 515), Ale(-515, 515), Ale(-286, 286)); D.F = V3(Ale(0.8f, 1.35f), Ale(0.75f, 1.15f), Ale(0.6f, 1.f)); D.Vida = Ale(2.6f, 5.5f); D.bRastro = D.E > 0.35f && Sorte(0.5f); D.Calor = Calor; D.Paira = -9;
		Dados(D, Rochas, VezLasca);
	}
}

void ADKEfeitos::Dados(const FLasca& D, TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Onde, int32 i)
{
	const float N[6] = { D.E, static_cast<float>(i), bCidade ? static_cast<float>(i % 7 == 0 ? 2 : i % 2) + 0.4f * FMath::Min(1.f, D.Calor.GetMax() * 6.f) : 0.f, D.Calor.X, D.Calor.Y, D.Calor.Z }; Onde[i % 3]->SetCustomData(i / 3, MakeArrayView(N, 6), false);
}

void ADKEfeitos::Labareda(const V3& P, float Raio, const V3& Vel, int32 N) { Labareda(P, Raio, Vel, N, CorFogo(), true); }
void ADKEfeitos::Labareda(const V3& P, float Raio, const V3& Vel, int32 N, const FLinearColor& Cor, bool bFumaca)
{
	for (int32 i = 0; i < N; i++)
	{
		const V3 Onde = P + Solto().GetSafeNormal() * Raio * Ale(0.2f, 0.85f), V = V3(Ale(-1.2f, 1.2f), Ale(-1.2f, 1.2f), Ale(0.8f, 3.1f)) + Vel * 0.12f;
		FFilmeOp F; F.Vel = V; F.Tam = Raio * Ale(1.55f, 2.65f); F.Cresce = 1.6f; F.Vida = Ale(0.22f, 0.46f); F.Sobe = 5.6f; F.Gira = Ale(-2.2f, 2.2f); F.Brilho = Ale(0.45f, 0.85f); Filme(Fogo, Onde, Cor, F);
		if (Sorte(0.14f)) { FFagulhaOp O; O.Vida = Ale(0.32f, 0.85f); O.Larg = Ale(0.01f, 0.024f); O.G = 3.5f; O.Brilho = 10.f; Fagulha(Onde, V * 1.7f + V3(Ale(-3.5f, 3.5f), Ale(-3.5f, 3.5f), Ale(0.5f, 4.5f)), Cor, O); }
	}
	static const FLinearColor Escuro = Hex("#24201d");
	if (bFumaca && Sorte(0.05f * N)) { FFilmeOp F; F.Tam = Raio * 2.f; F.Cresce = 2.6f; F.Vida = Ale(0.45f, 0.85f); F.Sobe = 2.4f; F.Alfa = 0.3f; Filme(Fumaca, P + V3(0, 0, Raio * 0.6f), Escuro, F); }
}

void ADKEfeitos::Sugar(const V3& P, float Raio)
{
	Ondas.Add({ P, V3::OneVector, Raio * 1.1f, 0.34f, 0.f, FMath::FRand(), true, true }); // só a imagem se dobra: o ar não vira fumaça
}

void ADKEfeitos::Voz(const V3& P, const V3& Dir, float Raio, float Dura)
{
	if (Ondas.Num() >= 18) Ondas.RemoveAt(0); FOnda O{ P, V3(0.88f, 0.94f, 1.f), Raio, Dura, 0.f, FMath::FRand(), true }; O.bVoz = true; O.Vai = Dir.GetSafeNormal() * Raio * 0.3f; Ondas.Add(O);
}

void ADKEfeitos::Barreira(const V3& P, const V3& Dir, float Raio)
{
	static const FLinearColor Vapor(0.8f, 0.86f, 0.94f); const V3 D = Dir.GetSafeNormal(1e-6f, V3(1, 0, 0)); V3 A, B; D.FindBestAxisVectors(A, B);
	Onda(P, FLinearColor::White, Raio * 2.4f, 0.38f); Onda(P - D * Raio * 0.4f, FLinearColor::White, Raio * 4.2f, 0.75f); Pisca(P, FLinearColor::White, 14, 16, 0.14f);
	for (int32 i = 0; i < 36; i++) // três anéis, cada um maior e mais para trás: juntos fazem o cone
	{
		const int32 k = i % 3; const float G = UE_TWO_PI * (i + Ale(0, 1)) / 36.f, R = Raio * (0.22f + k * 0.2f), Vida = Ale(0.4f, 0.75f) + k * 0.12f; const V3 L = A * FMath::Cos(G) + B * FMath::Sin(G), O = P + L * R - D * R * 0.55f, V = L * Raio * Ale(2.6f, 3.6f) - D * Ale(1.f, 4.f);
		if (i % 2) { FPontoOp Q; Q.Freio = 4.5f; Q.Cresce = 1.8f; Q.Alfa = 0.28f; Poeira(O, V, Vapor, Raio * Ale(0.2f, 0.36f), Vida, Q); }
		else { FFilmeOp Q; Q.Vel = V; Q.Freio = 4.5f; Q.Tam = Raio * Ale(0.24f, 0.4f); Q.Cresce = 2.f; Q.Vida = Vida; Q.Alfa = 0.28f; Q.Gira = Ale(-0.5f, 0.5f); Filme(Nuvem, O, Vapor, Q); }
	}
}

void ADKEfeitos::Pisca(const V3& P, const FLinearColor& Cor, float Forca, float Alcance, float Dura) { if (Rapidas.Num() >= 24) Rapidas.RemoveAt(0); Rapidas.Add({ P, FDKPaleta(Cor).Quente, Forca, Alcance, Dura }); }

/* ---------- gelo ---------- */
void ADKEfeitos::Caco(const V3& P, const V3& Vel, float Tam, float Vida)
{
	VezCaco = (VezCaco + 1) % MaxCacos; FLasca& D = Cacos[VezCaco]; D = FLasca(); D.P = P; D.Vel = Vel; D.E = Tam; D.Vida = Vida; D.F = V3(Ale(0.5f, 1.f), Ale(0.45f, 0.9f), Ale(0.8f, 1.7f)); // compridos, como lascas de vidro
	D.A = FRotator3f(Ale(0, 360), Ale(0, 360), Ale(0, 360)); D.R = FRotator3f(Ale(-620, 620), Ale(-620, 620), Ale(-400, 400)); Dados(D, Gelos, VezCaco);
}

void ADKEfeitos::Inspirar(const V3& Boca, const V3& Dir, float Dt)
{
	for (int32 n = Vezes(55, Dt); n > 0; n--)
	{
		const V3 O = Boca + (Dir + Solto() * 0.55f).GetSafeNormal(1e-6f, Dir) * Ale(0.5f, 1.3f); const float Vida = Ale(0.12f, 0.24f); FPontoOp Q; Q.Alfa = 0.2f; Poeira(O, (Boca - O) / Vida, VaporClaro, Ale(0.1f, 0.24f), Vida, Q);
	}
}

void ADKEfeitos::Sopro(int32 Quem, const V3& Boca, const V3& Dir, float T, float Dt, float Amplo)
{
	const float F = FMath::SmoothStep(0.f, 0.08f, T) * (1 - FMath::SmoothStep(0.6f, 0.73f, T)), Longe = FMath::Min(15.f, T * 36.f) * Amplo, Lg = 1.f + 0.4f * (Amplo - 1.f), Vz = 1.f + 0.75f * (Amplo - 1.f), Tm = 1.f + 0.6f * (Amplo - 1.f); if (Dt <= 0.f || F <= 0.f) return;
	V3 A, B; Dir.FindBestAxisVectors(A, B); auto Rumo = [&](float Abre) { const float G = Ale(0, UE_TWO_PI), R = Abre * Lg * FMath::Sqrt(FMath::FRand()); return (Dir + (A * FMath::Cos(G) + B * FMath::Sin(G)) * R).GetSafeNormal(); };
	auto Solta = [&](const V3& V) { return Boca + V * Ale(0, Dt); }; // espalha dentro do quadro: em jato rápido, nascer tudo junto faria degraus
	for (int32 n = Vezes(70 * F, Dt); n > 0; n--) { const V3 V = Rumo(0.1f) * Ale(9, 16); FPontoOp O; O.Alfa = 0.5f; O.Cresce = 4; O.Freio = 2; Poeira(Solta(V), V, VaporClaro, Ale(0.06f, 0.11f), Ale(0.1f, 0.18f), O); } // denso logo na boca
	for (int32 n = Vezes(125 * F, Dt); n > 0; n--) // o jato: fios de vapor compridos
	{ FFilmeOp O; O.Vel = Rumo(0.075f) * Ale(26, 37) * Vz; O.Freio = 1.2f; O.Tam = Ale(0.15f, 0.26f) * Tm; O.Cresce = Ale(6, 9); O.Vida = Ale(0.32f, 0.52f); O.Alfa = 0.4f; O.Estica = Ale(1.9f, 2.7f); Filme(Fumaca, Solta(O.Vel), VaporClaro, O); }
	for (int32 n = Vezes(66 * F, Dt); n > 0; n--) // o corpo do sopro: nuvem que rola, abre e desce, porque ar frio pesa
	{ FFilmeOp O; O.Vel = Rumo(0.2f) * Ale(16, 27) * Vz; O.Freio = 1.9f; O.Tam = Ale(0.28f, 0.5f) * Tm; O.Cresce = Ale(4.2f, 6.2f); O.Vida = Ale(0.55f, 1.f); O.Alfa = 0.4f; O.Sobe = -1.3f; O.Gira = Ale(-0.5f, 0.5f); O.Estica = 1.45f; Filme(Nuvem, Solta(O.Vel), Sorte(0.6f) ? VaporClaro : VaporFundo, O); }
	for (int32 n = Vezes(24 * F, Dt); n > 0; n--) // a névoa que fica para trás e assenta
	{
		const float Ao = Ale(0.25f, 0.9f) * Longe; V3 P = Boca + Rumo(0.2f) * Ao; const float Tam = Ale(0.7f, 1.3f) * Tm; P.Z = FMath::Max(P.Z, Chao(P) + Tam * 0.35f);
		FFilmeOp O; O.Vel = Dir * Ale(1.5f, 5) + V3(0, 0, Ale(-0.5f, 0)); O.Freio = 1.3f; O.Tam = Tam; O.Cresce = 2.1f; O.Vida = Ale(1.2f, 2.3f); O.Alfa = 0.2f; O.Sobe = -0.35f; O.Gira = Ale(-0.25f, 0.25f); Filme(Fumaca, P, VaporFundo, O);
	}
	for (int32 n = Vezes(230 * F, Dt); n > 0; n--) { const V3 V = Rumo(0.17f) * Ale(20, 39) * Vz; FFagulhaOp O; O.Vida = Ale(0.3f, 0.65f); O.Larg = Ale(0.0022f, 0.006f); O.G = 5; O.Brilho = Ale(0.8f, 2.2f); Fagulha(Solta(V), V, CristalCor, O); } // agulhas de gelo
	for (int32 n = Vezes(150 * F, Dt); n > 0; n--) { const V3 V = Rumo(0.26f) * Ale(8, 25) * Vz; FPontoOp O; O.Freio = 2.3f; O.G = 0.8f; O.Turb = 4; O.Alfa = Ale(0.2f, 0.5f); Brilho(Solta(V), V, CristalCor, Ale(0.014f, 0.04f), Ale(0.8f, 2.4f), O); } // poeira de diamante, que cintila e cai devagar
	for (int32 n = Vezes(26 * F, Dt); n > 0; n--) { const V3 V = Rumo(0.15f) * Ale(13, 24) * Vz; Caco(Solta(V), V, Ale(0.01f, 0.034f), Ale(1.4f, 2.8f)); }
	for (int32 i = 0; i < 3; i++) { const float K = FMath::Frac(T * 2.6f + i / 3.f); Entorta(Boca + Dir * (0.8f + 9 * K * Amplo), 0.3f + 1.5f * K * Tm, 0.55f * F * FMath::Sin(UE_PI * K)); } // o ar gelado dobra a imagem
	if (Boca.Z + Dir.Z * Longe - Longe * 0.27f < 0.6f) Gear(FMath::Clamp(Quem, 0, 1), Boca, Dir, 0.f, Longe);
}

void ADKEfeitos::Congelar(const V3& P, const V3& Rumo)
{
	const V3 D = Rumo.GetSafeNormal(1e-6f, V3(1, 0, 0)); V3 A, B; D.FindBestAxisVectors(A, B);
	for (int32 i = 0; i < 30; i++) // o vapor espirra em volta do corpo e segue adiante
	{
		const float G = UE_TWO_PI * (i + Ale(0, 1)) / 30; const V3 L = A * FMath::Cos(G) + B * FMath::Sin(G); FFilmeOp O; O.Vel = L * Ale(3, 7.5f) + D * Ale(0.5f, 5); O.Freio = 3.4f; O.Tam = Ale(0.4f, 0.75f); O.Cresce = Ale(2.2f, 3.2f); O.Vida = Ale(0.55f, 1.2f); O.Alfa = 0.42f; O.Sobe = -0.8f; O.Gira = Ale(-0.6f, 0.6f);
		Filme(i % 3 ? Nuvem : Fumaca, P + L * Ale(0.15f, 0.45f) + V3(0, 0, Ale(-0.5f, 0.5f)), i % 2 ? VaporClaro : VaporFundo, O);
	}
	for (int32 i = 0; i < 46; i++) { const V3 L = Solto().GetSafeNormal(1e-6f, D); FFagulhaOp O; O.Vida = Ale(0.25f, 0.7f); O.Larg = Ale(0.0025f, 0.007f); O.G = 7; O.Brilho = Ale(1, 2.6f); Fagulha(P + L * 0.4f, (L + D * 0.5f) * Ale(3, 11), CristalCor, O); }
	for (int32 i = 0; i < 16; i++) { const V3 L = Solto().GetSafeNormal(1e-6f, D); Caco(P + L * 0.4f, L * Ale(2, 6) + V3(0, 0, Ale(0.5f, 3)), Ale(0.012f, 0.04f), Ale(1.2f, 2.4f)); }
	Ondas.Add({ P, V3::OneVector, 2.6f, 0.3f, 0.f, FMath::FRand(), true, true }); Pisca(P, CristalCor, 7, 9, 0.22f);
}

void ADKEfeitos::Frio(int32 Quem, const V3& Pes, float Alt, float F, float Dt)
{
	if (Dt <= 0.f || F < 0.02f) return;
	const float Base = Chao(Pes); auto Volta = [] { const float G = Ale(0, UE_TWO_PI); return V3(FMath::Cos(G), FMath::Sin(G), 0); };
	for (int32 n = Vezes(17 * F, Dt); n > 0; n--) { const V3 L = Volta(); FFilmeOp O; O.Vel = L * Ale(0.15f, 0.5f) - V3(0, 0, Ale(0.4f, 1.1f)); O.Tam = Ale(0.3f, 0.55f); O.Cresce = 2.3f; O.Vida = Ale(0.8f, 1.5f); O.Freio = 0.6f; O.Alfa = 0.26f; O.Gira = Ale(-0.4f, 0.4f); Filme(Fumaca, Pes + L * Ale(0.35f, 0.55f) + V3(0, 0, Ale(0.3f, 1.05f) * Alt), VaporClaro, O); }
	if (Pes.Z - Base < 0.6f) for (int32 n = Vezes(13 * F, Dt); n > 0; n--) { const V3 L = Volta(); FFilmeOp O; O.Vel = L * Ale(0.9f, 2.2f); O.Tam = Ale(0.4f, 0.7f); O.Cresce = 2.6f; O.Vida = Ale(1.f, 1.9f); O.Freio = 1.4f; O.Alfa = 0.3f; O.Gira = Ale(-0.3f, 0.3f); Filme(Nuvem, V3(Pes.X, Pes.Y, Base + 0.18f) + L * 0.45f, VaporClaro, O); } // e corre rente ao chão
	for (int32 n = Vezes(26 * F, Dt); n > 0; n--) { const V3 L = Volta(); FPontoOp O; O.G = 0.35f; O.Turb = 1.2f; O.Alfa = Ale(0.25f, 0.6f); Brilho(Pes + L * Ale(0.4f, 0.85f) + V3(0, 0, Ale(0.1f, 1.1f) * Alt), V3(0, 0, -0.15f), CristalCor, Ale(0.01f, 0.026f), Ale(0.7f, 1.8f), O); }
	if (Pes.Z - Base < 1.2f && F > 0.95f) Gear(2 + FMath::Clamp(Quem, 0, 1), V3(Pes.X, Pes.Y, Base), V3(1, 0, 0), 1.9f, 0.f);
}

void ADKEfeitos::QuebrarGelo(const V3& P)
{
	for (int32 i = 0; i < 95; i++) // o bloco inteiro vira cacos: poucos grandes, muitos miúdos
	{
		const float G = Ale(0, UE_TWO_PI), R = Ale(0.25f, 0.6f); const V3 L(FMath::Cos(G), FMath::Sin(G), 0), O = P + L * R + V3(0, 0, Ale(-0.95f, 0.85f)); const float Tam = 0.016f + 0.15f * FMath::Pow(FMath::FRand(), 3.f);
		Caco(V3(O.X, O.Y, FMath::Max(O.Z, Chao(O) + 0.05f)), L * Ale(1.5f, 7.5f) * (1.2f - Tam * 3) + V3(Ale(-1, 1), Ale(-1, 1), Ale(0.5f, 6)), Tam, Ale(1.8f, 4.2f));
	}
	for (int32 i = 0; i < 22; i++) { const V3 L = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); FFilmeOp O; O.Vel = L * Ale(1.5f, 5.5f); O.Freio = 3; O.Tam = Ale(0.45f, 0.85f); O.Cresce = 2.5f; O.Vida = Ale(0.5f, 1.2f); O.Alfa = 0.4f; O.Sobe = -1.f; O.Gira = Ale(-0.6f, 0.6f); Filme(i % 2 ? Nuvem : Fumaca, P + V3(L.X * 0.3f, L.Y * 0.3f, L.Z * 0.8f), i % 2 ? VaporClaro : VaporFundo, O); } // gelo moído
	for (int32 i = 0; i < 60; i++) { const V3 L = Solto().GetSafeNormal(1e-6f, V3(0, 0, 1)); FFagulhaOp O; O.Vida = Ale(0.3f, 0.9f); O.Larg = Ale(0.0025f, 0.008f); O.G = 13; O.Brilho = Ale(1, 3); Fagulha(P + V3(L.X * 0.4f, L.Y * 0.4f, L.Z * 0.9f), L * Ale(3, 12) + V3(0, 0, 2), CristalCor, O); }
	for (int32 i = 0; i < 50; i++) { FPontoOp O; O.Freio = 2.4f; O.G = 0.9f; O.Turb = 3; O.Alfa = Ale(0.25f, 0.6f); Brilho(P + Solto() * 0.5f, Solto() * 5, CristalCor, Ale(0.012f, 0.036f), Ale(0.8f, 2.2f), O); }
	Pisca(P, CristalCor, 6, 9, 0.16f);
}

void ADKEfeitos::Gear(int32 Qual, const V3& Boca, const V3& Rumo, float Raio, float Avanca)
{
	FGeada& G = Geadas[Qual]; if (!G.bPediu && G.Parada > 0.1f && (V3::Dist(G.Boca, Boca) > 0.5f || V3::DotProduct(G.Rumo, Rumo) < 0.98f)) G = FGeada(); // outro lugar: começa de novo
	G.Boca = Boca; G.Rumo = Rumo; G.Raio = Raio; G.Avanca = FMath::Max(G.Avanca, Avanca); G.bPediu = true; G.Parada = 0;
}
void ADKEfeitos::AndaGeada(float Dt)
{
	for (int32 i = 0; i < 4; i++)
	{
		FGeada& G = Geadas[i]; UDecalComponent* D = ChaoGelado.IsValidIndex(i) ? ChaoGelado[i].Get() : nullptr;
		if (G.bPediu) { G.Cobre = FMath::Min(1.f, G.Cobre + Dt / 0.4f); G.Molha = FMath::Max(G.Molha, G.Cobre); } else { G.Parada += Dt; if (G.Parada > 2.2f) G.Cobre = FMath::Max(0.f, G.Cobre - Dt / 4.f); if (G.Cobre <= 0.f) G.Molha = FMath::Max(0.f, G.Molha - Dt / 5.f); }
		if (Dt > 0.f) G.bPediu = false;
		const bool bVe = G.Cobre > 0.f || G.Molha > 0.f; if (!bVe) { if (D && D->IsVisible()) D->SetVisibility(false); continue; }
		if (!D)
		{
			UMaterialInterface* M = DK::Material(TEXT("M_Geada_Chao")); if (!M) return; if (ChaoGelado.Num() < 4) ChaoGelado.SetNum(4);
			D = NewObject<UDecalComponent>(this); D->SetupAttachment(RootComponent); D->SetDecalMaterial(UMaterialInstanceDynamic::Create(M, this)); D->SetFadeScreenSize(0.f); D->SortOrder = 900 + i; D->DecalSize = i < 2 ? FVector(150, 520, 800) : FVector(120, 230, 230); D->RegisterComponent(); ChaoGelado[i] = D;
		}
		if (!D->IsVisible()) D->SetVisibility(true);
		const V3 Meio = i < 2 ? G.Boca + V3(G.Rumo.X, G.Rumo.Y, 0) * 7.6f : G.Boca; D->SetWorldLocationAndRotation(FVector(Meio.X, Meio.Y, Chao(Meio)) * 100.0, FRotator(-90.f, FMath::RadiansToDegrees(FMath::Atan2(G.Rumo.Y, G.Rumo.X)), 0.f));
		UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(D->GetDecalMaterial()); M->SetVectorParameterValue("Boca", FLinearColor(G.Boca)); M->SetVectorParameterValue("Rumo", FLinearColor(G.Rumo));
		M->SetScalarParameterValue("Raio", G.Raio); M->SetScalarParameterValue("Avanca", G.Avanca); M->SetScalarParameterValue("Cobre", G.Cobre); M->SetScalarParameterValue("Molha", G.Molha);
	}
}

/* ---------- destruição do cenário ---------- */
void ADKEfeitos::PoeFonte(dk::Fx Qual, const V3& P, const FLinearColor& Cor, float A, float B, float Dura)
{
	for (FFonte& F : Fontes) if (F.Qual == Qual && V3::Dist(F.P, P) < 0.5f) { F.Cor = Cor; F.A = A; F.B = B; F.Dura = FMath::Max(F.Dura, F.T + Dura * 0.7f); return; } // pedido de novo no mesmo lugar: continua a que já existe
	if (Fontes.Num() >= MaxFontes) Fontes.RemoveAt(0);
	Fontes.Add({ Qual, P, Cor, A, B, Dura });
}

void ADKEfeitos::Geiser(const V3& P, const FLinearColor& Cor, float Alt, float Raio)
{
	Alt = FMath::Clamp(Alt, 1.f, 40.f); Raio = FMath::Clamp(Raio, 0.3f, 8.f); const FDKPaleta C(Cor); const bool bLuz = Acesa(Cor);
	for (int32 i = 0; i < 3; i++) // o tampão de terra que salta antes do resto
	{
		FFilmeOp F; F.Tam = FMath::Max(Raio * 3.2f, Alt * 0.5f) * (i ? Ale(0.5f, 0.7f) : 1.f); F.Cresce = 1.6f; F.Vida = 1.1f + Alt * 0.05f + i * 0.15f; F.Espera = i * 0.07f; F.Freio = 1.3f; F.Vel = V3(i ? Ale(-1, 1) * Raio : 0, i ? Ale(-1, 1) * Raio : 0, Alt * (0.35f + i * 0.2f)); F.Luz = Cor; F.Acende = bLuz ? 2.2f : 0.f;
		Filme(Terra, P + V3(0, 0, F.Tam * 0.22f) + (i ? Disco(Raio) : V3::ZeroVector), i ? TerraClara() : TerraFunda(), F);
	}
	PoRasteiro(P, TerraClara(), Raio * 2.5f + Alt * 0.3f, 1.1f); Pedra(P, FMath::RoundToInt32(8 + Raio * 4), Raio * 0.6f, FMath::Sqrt(26 * Alt), bLuz ? C.Cor * 5.f : V3::ZeroVector);
	if (bLuz) Pisca(P + V3(0, 0, 1 + Raio), Cor, 40 + Alt * 7, 12 + Alt * 2, 0.6f);
	PoeFonte(dk::Fx::Geiser, P, Cor, Alt, Raio, FMath::Min(0.9f + Alt * 0.08f, 2.4f));
}

void ADKEfeitos::Lava(const V3& P, const FLinearColor& Cor, float Alt, float Raio)
{
	Alt = FMath::Clamp(Alt, 1.f, 70.f); Raio = FMath::Clamp(Raio, 0.2f, 8.f); PoeFonte(dk::Fx::Lava, P, Cor, Alt, Raio, 1.8f + Alt * 0.07f);
}

void ADKEfeitos::Detritos(const V3& P, const V3& Ate, const FLinearColor& Cor, float Lado, int32 N)
{
	N = FMath::Clamp(N, 1, 32); Lado = FMath::Clamp(Lado, 0.15f, 6.f); const bool bLuz = Acesa(Cor), bMira = V3::Dist(P, Ate) > 0.3f; const V3 Calor = bLuz ? FDKPaleta(Cor).Cor * 7.f : V3::ZeroVector;
	for (int32 i = 0; i < N; i++)
	{
		int32 Vez = VezBloco; for (int32 k = 0; k < MaxBlocos; k++) if (Blocos[(VezBloco + k) % MaxBlocos].Vida <= 0) { Vez = (VezBloco + k) % MaxBlocos; break; } // primeiro os que já sumiram
		VezBloco = (Vez + 1) % MaxBlocos; FLasca& D = Blocos[Vez]; D.E = Lado * 0.5f * (0.5f + 1.3f * FMath::Pow(FMath::FRand(), 1.8f)); // poucos bem maiores que os outros
		D.P = P + Disco(Lado * 0.7f + N * 0.05f) + V3(0, 0, Ale(0, Lado * 0.4f)); D.F = V3(Ale(0.85f, 1.25f), Ale(0.85f, 1.15f), Ale(0.8f, 1.2f)); D.A = FRotator3f(Ale(0, 360), Ale(0, 360), Ale(0, 360));
		if (bMira) { const float T = Ale(0.7f, 1.25f); D.Vel = (Ate - P) / T * Ale(0.6f, 1.2f); D.Vel.Z = (Ate.Z - P.Z) / T + 11 * T; D.Vel += V3(Ale(-1, 1), Ale(-1, 1), Ale(-0.4f, 0.8f)) * (1.5f + Lado); } // cai em volta do alvo
		else { const V3 V = Disco(1).GetSafeNormal(1e-6f, V3(1, 0, 0)) * Ale(2.f, 7.5f); D.Vel = V3(V.X, V.Y, Ale(6, 13)); }
		const float Leve = 1 / (0.6f + D.E); D.Vel *= FMath::Clamp(0.75f + 0.35f * Leve, 0.75f, 1.2f); D.R = FRotator3f(Ale(-240, 240), Ale(-120, 120), Ale(-240, 240)) * FMath::Min(1.8f, Leve);
		D.Vida = Ale(6, 9); D.bRastro = true; D.Calor = Calor * Ale(0.5f, 1.3f); Dados(D, Grandes, Vez);
	}
	FFilmeOp F; F.Tam = Lado * 2.6f + 0.5f; F.Cresce = 1.5f; F.Vida = 0.9f; F.Alfa = 0.5f; F.Vel = V3(0, 0, 1.5f); F.Freio = 1; F.Luz = Cor; F.Acende = bLuz ? 1.6f : 0.f; Filme(Terra, P + V3(0, 0, Lado * 0.4f), TerraFunda(), F); Pedra(P, N, Lado * 0.8f, 9, Calor * 0.7f);
}

void ADKEfeitos::Brasas(const V3& P, const FLinearColor& Cor, float Raio, int32 N)
{
	N = FMath::Clamp(N, 1, 400); FFonte F{ dk::Fx::Brasas, P, Cor, FMath::Max(Raio, 0.1f), static_cast<float>(N), 1.6f }; for (int32 i = 0; i < N / 4; i++) Brasa(F); // um quarto já aparece; o resto vai brotando
	PoeFonte(F.Qual, P, Cor, F.A, F.B, F.Dura);
}
void ADKEfeitos::Brasa(const FFonte& F)
{
	static const FLinearColor Cinza(0.007f, 0.006f, 0.006f); const V3 P = F.P + Disco(F.A) + V3(0, 0, Ale(0, 0.5f)); FPontoOp O; O.Freio = 0.5f;
	if (Sorte(0.3f)) { O.Turb = 2.2f; O.Alfa = 0.75f; O.G = -0.25f; Brilho(P, V3(Ale(-0.4f, 0.4f), Ale(-0.4f, 0.4f), Ale(0.5f, 1.3f)), Cinza, Ale(0.04f, 0.09f), Ale(2.5f, 5.f), O); }
	else { O.Turb = 3.2f; O.G = -0.6f; Brilho(P, V3(Ale(-0.6f, 0.6f), Ale(-0.6f, 0.6f), Ale(0.6f, 2.2f)), FLinearColor(FDKPaleta(Acesa(F.Cor) ? F.Cor : CorFogo()).Cor), Ale(0.035f, 0.1f), Ale(1.8f, 4.2f), O); }
}

void ADKEfeitos::Fumaceira(const V3& P, const FLinearColor& Cor, float Raio, float Dura)
{
	FFonte F{ dk::Fx::Fumaceira, P, Cor, FMath::Clamp(Raio, 0.3f, 8.f), 0.f, FMath::Clamp(Dura, 0.3f, 20.f) }; for (int32 i = 0; i < 2; i++) Fumo(F);
	PoeFonte(F.Qual, P, Cor, F.A, F.B, F.Dura);
}
void ADKEfeitos::Fumo(const FFonte& F)
{
	const float R = F.A, K = F.T / F.Dura; FFilmeOp O; O.Tam = R * Ale(1.5f, 2.2f); O.Cresce = 2.2f; O.Vida = Ale(2.6f, 3.8f); O.Freio = 0.25f; O.Gira = Ale(-0.12f, 0.12f); O.Alfa = 0.85f * FMath::Min(1.f, (1 - K) * 3 + 0.25f);
	O.Vel = V3(Ale(0.2f, 0.7f), Ale(-0.25f, 0.25f), 1.5f + R * Ale(0.5f, 0.9f)); O.Luz = F.Cor; O.Acende = Acesa(F.Cor) ? 2.6f * (1 - K) : 0.f; Filme(Nuvem, F.P + Disco(R * 0.4f) + V3(0, 0, R * 0.35f), Acesa(F.Cor) ? Fuligem() : F.Cor, O);
}

void ADKEfeitos::PoRasteiro(const V3& P, const FLinearColor& Cor, float Raio, float Dura)
{
	for (FLasca& D : Lascas) if (D.Vida > 0 && D.Paira > -0.8f && V3::Dist(D.P, P) < Raio) // varre as pedrinhas que estavam no ar
	{ const V3 L = V3(D.P.X - P.X, D.P.Y - P.Y, 0).GetSafeNormal(1e-6f, V3(1, 0, 0)); D.Vel += L * Raio * Ale(0.8f, 1.6f) + V3(0, 0, Raio * Ale(0.1f, 0.5f)); D.R = FRotator3f(Ale(-515, 515), Ale(-515, 515), Ale(-286, 286)); D.Paira = FMath::Min(D.Paira, 0.f); }
	Raio = FMath::Clamp(Raio, 0.5f, 30.f); Dura = FMath::Clamp(Dura, 0.3f, 6.f); const bool bLuz = Acesa(Cor); const FLinearColor Tinta = bLuz ? TerraClara() : Cor;
	const int32 N = FMath::Clamp(FMath::CeilToInt32(Raio * 3), 10, 34); const float Freio = 2.2f / Dura, V = Raio * 0.88f * Freio * 1.125f, Tam = FMath::Clamp(0.4f + Raio * 0.09f, 0.4f, 1.7f), Base = FMath::Max(P.Z, 0.f); // com esse freio a poeira para quase em cima do raio pedido
	for (int32 i = 0; i < N; i++)
	{
		const float A = UE_TWO_PI * (i + Ale(0, 1)) / N, T = Tam * Ale(0.75f, 1.3f), Vai = V * Ale(0.8f, 1.08f), Vida = Dura * Ale(0.6f, 0.95f); const V3 D(FMath::Cos(A), FMath::Sin(A), 0), Q = V3(P.X, P.Y, Base + T * 0.28f) + D * Raio * 0.12f, Vel = D * Vai + V3(0, 0, Ale(0.2f, 0.6f) * Freio * 0.5f);
		if (i % 2) { FPontoOp O; O.Freio = Freio; O.Cresce = 1.5f; O.Alfa = 0.34f; Poeira(Q, Vel, Tinta, T, Vida, O); }
		else { FFilmeOp O; O.Vel = Vel; O.Freio = Freio; O.Tam = T; O.Cresce = 1.8f; O.Vida = Vida; O.Alfa = 0.32f; O.Gira = Ale(-0.4f, 0.4f); O.Luz = Cor; O.Acende = bLuz ? 1.f : 0.f; Filme(Nuvem, Q, Tinta, O); }
	}
	if (bLuz) for (int32 i = 0; i < N / 2; i++) { const float A = Ale(0, UE_TWO_PI); FFagulhaOp O; O.Vida = Ale(0.4f, 0.9f); O.G = 9; Fagulha(V3(P.X, P.Y, Base + 0.15f), V3(FMath::Cos(A) * V * 1.1f, FMath::Sin(A) * V * 1.1f, Ale(0.5f, 2.5f)), Cor, O); }
}

void ADKEfeitos::AndaFontes(float Dt)
{
	for (int32 i = Fontes.Num() - 1; i >= 0; i--)
	{
		Fontes[i].T += Dt; if (Fontes[i].T >= Fontes[i].Dura) { Fontes.RemoveAt(i); continue; }
		FFonte& F = Fontes[i]; const float K = F.T / F.Dura; const bool bLuz = Acesa(F.Cor); const FDKPaleta C(F.Cor); const V3 CorLuz = C.bPreto ? C.Cor : C.Quente;
		if (F.Qual == dk::Fx::Brasas) { for (int32 n = Quantas(F.Sobra[0], F.B * 0.75f / F.Dura, Dt); n > 0; n--) Brasa(F); continue; }
		if (F.Qual == dk::Fx::Fumaceira) { for (int32 n = Quantas(F.Sobra[0], 4.5f, Dt); n > 0; n--) Fumo(F); if (bLuz) Luz(F.P + V3(0, 0, F.A * 0.6f), CorLuz, 9 * F.A * (1 - K) * (0.8f + 0.2f * FMath::Sin(Relogio * 13 + i)), 6 + F.A * 4); continue; }
		if (F.Qual == dk::Fx::Lava)
		{
			const float Alt = F.A, R = F.B, G = 11, Pulso = 0.62f + 0.55f * FMath::PerlinNoise1D(F.T * 2.3f + F.P.X), Forca = FMath::Min(1.f, K * 7 + 0.15f) * FMath::Pow(1 - K, 0.55f) * Pulso, V = FMath::Sqrt(2 * G * Alt) * 1.3f * FMath::Sqrt(FMath::Max(Forca, 0.05f)), Sobe = V / G;
			auto Jato = [&] { const V3 L = Disco(1); return V3(L.X, L.Y, 0) * V * 0.17f + V3(0, 0, V * Ale(0.4f, 1.05f)); };
			for (int32 n = Vezes(FMath::Min(420.f, 150 + Alt * 9) * Forca, Dt); n > 0; n--) // muitas gotas finas e poucas grossas
			{ FFagulhaOp O; O.Vida = Sobe * Ale(1.1f, 2.1f) + 0.3f; O.Larg = (0.018f + Alt * 0.0045f + R * 0.02f) * (0.35f + 1.4f * FMath::Pow(FMath::FRand(), 3.f)); O.G = G; O.Brilho = Ale(3.f, 6.5f); Fagulha(F.P + Disco(R * 0.55f), Jato(), F.Cor, O); }
			for (int32 n = Vezes(12 * Forca, Dt); n > 0; n--) // coágulos que saem em brasa, rodam e escurecem no ar
			{
				VezLasca = (VezLasca + 1) % MaxLascas; FLasca& D = Lascas[VezLasca]; D = FLasca(); D.P = F.P + Disco(R * 0.5f) + V3(0, 0, 0.3f); D.Vel = Jato() * 0.9f; D.E = (0.06f + R * 0.10f + Alt * 0.006f) * (0.5f + 1.5f * FMath::Square(FMath::FRand())); D.F = V3(Ale(0.8f, 1.5f), Ale(0.7f, 1.1f), Ale(0.6f, 1.f));
				D.R = FRotator3f(Ale(-420, 420), Ale(-420, 420), Ale(-240, 240)); D.Vida = Sobe * 2 + Ale(1.2f, 2.8f); D.Calor = C.Cor * Ale(7.f, 12.f); Dados(D, Rochas, VezLasca);
			}
			for (int32 n = Vezes(16 * Forca, Dt); n > 0; n--) // a boca borbulha
			{ FFilmeOp O; O.Tam = R * Ale(1.1f, 1.9f); O.Cresce = 1.5f; O.Vida = Ale(0.25f, 0.5f); O.Vel = V3(0, 0, V * Ale(0.12f, 0.3f)); O.Freio = 1; O.Gira = Ale(-1.5f, 1.5f); O.Brilho = Ale(0.35f, 0.65f); Filme(Fogo, F.P + Disco(R * 0.5f) + V3(0, 0, R * 0.2f), F.Cor, O); }
			for (int32 n = Vezes(3.5f * (1 - K), Dt); n > 0; n--) // fumaça escura, acesa por baixo
			{ FFilmeOp O; O.Tam = R * Ale(1.8f, 2.8f) + Alt * 0.08f; O.Cresce = 2.6f; O.Vida = Ale(2.2f, 3.6f); O.Vel = V3(Ale(0.f, 1.2f), Ale(-0.5f, 0.5f), 1.5f + V * Ale(0.12f, 0.25f)); O.Freio = 0.5f; O.Alfa = 0.5f; O.Gira = Ale(-0.15f, 0.15f); O.Luz = F.Cor; O.Acende = 1.8f * Forca; Filme(Nuvem, F.P + Disco(R * 0.5f) + V3(0, 0, R + Alt * 0.25f), Fuligem(), O); }
			if (Sorte(Dt * 14)) Brasa({ dk::Fx::Brasas, F.P, F.Cor, R * 2 + 0.5f, 0.f, 1.f });
			Luz(F.P + V3(0, 0, R + Alt * 0.25f), CorLuz, (16 + Alt * 4) * Forca, 9 + Alt * 2.2f); continue;
		}
		// geiser: sobe com tudo e vai perdendo a força
		const float Alt = F.A, R = F.B, Forca = FMath::Min(1.f, K * 8 + 0.35f) * FMath::Pow(1 - K, 0.7f), V = FMath::Sqrt(2 * 14 * Alt) * 1.2f * (0.45f + 0.55f * Forca);
		if (bLuz)
		{
			for (int32 n = Quantas(F.Sobra[0], 110 * Forca * FMath::Min(1.6f, 0.6f + R * 0.4f), Dt); n > 0; n--) // gotas que sobem abrindo em arco
			{ const V3 L = Disco(1); FFagulhaOp O; O.Vida = Ale(1.f, 2.2f); O.Larg = Ale(0.02f, 0.045f + R * 0.015f); O.G = 14; O.Brilho = 9; Fagulha(F.P + L * R * 0.6f, V3(L.X, L.Y, 0) * V * 0.3f + V3(0, 0, V * Ale(0.45f, 1.05f)), F.Cor, O); }
			for (int32 n = Quantas(F.Sobra[1], 28 * Forca, Dt); n > 0; n--) // o miolo que arde
			{ FFilmeOp O; O.Tam = R * Ale(1.4f, 2.3f); O.Cresce = 1.5f; O.Vida = Ale(0.3f, 0.55f); O.Vel = V3(0, 0, V * Ale(0.35f, 0.6f)); O.Freio = 1; O.Gira = Ale(-1.5f, 1.5f); O.Brilho = Ale(0.5f, 0.9f); Filme(Fogo, F.P + Disco(R * 0.4f) + V3(0, 0, Ale(0, Alt * 0.25f)), F.Cor, O); }
			Luz(F.P + V3(0, 0, R + Alt * 0.2f), CorLuz, (22 + Alt * 4) * Forca * (0.85f + 0.15f * FMath::Sin(Relogio * 37)), 12 + Alt * 2.5f);
		}
		for (int32 n = Quantas(F.Sobra[2], 20 * Forca, Dt); n > 0; n--) // torrões de terra
		{ const V3 L = Disco(1); FPontoOp O; O.G = 14; O.Cresce = 1.3f; O.Alfa = 0.85f; Poeira(F.P + L * R * 0.7f + V3(0, 0, 0.2f), V3(L.X, L.Y, 0) * V * 0.22f + V3(0, 0, V * Ale(0.4f, 0.9f)), Sorte(0.5f) ? TerraClara() : TerraFunda(), R * Ale(0.35f, 0.9f), Ale(0.7f, 1.3f), O); }
		for (int32 n = Quantas(F.Sobra[3], 3 * Forca, Dt); n > 0; n--)
		{ FFilmeOp O; O.Tam = R * Ale(1.6f, 2.4f); O.Cresce = 2.3f; O.Vida = Ale(1.1f, 1.8f); O.Vel = V3(Ale(-0.5f, 0.8f), Ale(-0.5f, 0.5f), V * Ale(0.2f, 0.4f)); O.Freio = 0.8f; O.Alfa = 0.4f; O.Gira = Ale(-0.2f, 0.2f); O.Luz = F.Cor; O.Acende = bLuz ? 2.4f * Forca : 0.f; Filme(Nuvem, F.P + Disco(R * 0.5f) + V3(0, 0, R * 0.5f), bLuz ? Fuligem() : TerraClara(), O); }
		for (int32 n = Quantas(F.Sobra[4], 7 * Forca, Dt); n > 0; n--) Pedra(F.P, 1, R * 0.5f, V * 0.75f, bLuz ? C.Cor * 5.f : V3::ZeroVector);
	}
}

/* ---------- o que as regras pedem ---------- */
void ADKEfeitos::Soltar(dk::Fx Qual, const FVector& Lugar, const FVector& LugarAte, const FLinearColor& Cor, float Tam, float Outro)
{
	const V3 P = Metros(Lugar), Ate = Metros(LugarAte); const bool bRacha = Destrocos && Arena && Arena->NaPraca();
	switch (Qual)
	{
	case dk::Fx::Impacto: Impacto(P, Cor, Tam); break;
	case dk::Fx::Onda: Onda(P, Cor, Tam, FMath::Max(Outro, 0.05f)); break;
	case dk::Fx::Explosao: Explodir(P, Cor, Tam); if (bRacha) Destrocos->Estouro(P, Tam); break;
	case dk::Fx::ExplodeCarro: ExplodirCarro(P, Tam); break;
	case dk::Fx::Vidros: if (bRacha) Destrocos->Vidros(P, Ate - P, Tam); break;
	case dk::Fx::Desaba: if (bRacha) Destrocos->Desabar(FMath::RoundToInt32(Tam)); break;
	case dk::Fx::Fachada: if (bRacha) Destrocos->Fachada(P, Ate - P, Tam, Outro); break;
	case dk::Fx::Po: Po(P, Tam); break;
	case dk::Fx::Pedra: Pedra(P, FMath::RoundToInt32(Outro), Tam, 9); break;
	case dk::Fx::Quebrar: // Lugar = meio da pedra, Tam = raio, Outro = altura
	{
		const FLinearColor Claro = TerraClara(), Escuro = DoLugar(Hex("#8d6b4d"));
		// os pedaços maiores são da própria pedra e caem em DKPedras
		for (float z = 0.8f; z < Outro; z += 1.7f)
		{
			Pedra(V3(P.X, P.Y, z), 8, Tam * 0.8f, 5 + z * 0.45f); FPontoOp O; O.Cresce = 1.3f; O.Alfa = 0.75f; O.Freio = 1.6f;
			for (int32 i = 0; i < 3; i++) Poeira(V3(P.X + Ale(-Tam, Tam), P.Y + Ale(-Tam, Tam), z), V3(Ale(-3, 3), Ale(-3, 3), Ale(-1, 2)), i ? Claro : Escuro, Tam * Ale(1.3f, 2.2f), Ale(1.4f, 2.6f), O);
		}
		Po(P, 5); break;
	}
	case dk::Fx::Sumico: for (int32 i = 0; i < 26; i++) Brilho(P + V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(0, 1.9f)), V3(0, 0, Ale(-5, 9)), Cor, Ale(0.08f, 0.2f), Ale(0.12f, 0.3f)); break;
	case dk::Fx::Corte: Corte(P, Cor, Outro, Tam, Tam > 3.5f ? 0.3f : 0.2f); break;
	case dk::Fx::Faiscas: Faiscas(P, Cor, Tam, FMath::Max(1, FMath::RoundToInt32(Outro)), 0.03f); break;
	case dk::Fx::Relampago: Relampago(P, Ate, Cor, Tam, Outro, Tam > 0.1f ? 0.06f : 0.15f); break;
	case dk::Fx::Raiao: Raiao(P, Ate, Cor, Tam, Outro); break;
	case dk::Fx::OlhosGolpe: { const V3 D = Ate - P, Lado = V3(-D.Y, D.X, 0).GetSafeNormal() * 0.031f; for (const float S : { 1.f, -1.f }) Relampago(P + Lado * S, Ate, Cor, 0.09f, 0.2f, 0.f); break; }
	case dk::Fx::FogoGolpe: if (static const FLinearColor DoMario = DK::Cor("#ff9a3c"); FogoMario && FogoMario->bDoMario && Cor.Equals(DoMario, 0.01f)) { FogoMario->Golpe(P, Tam, Outro); break; }
		if (Escura(Cor)) EstouraNegro(P, Tam); else if (Tam > 2.f) { Explodir(P, CorFogoClaro(), Tam); Labareda(P, 1.3f, V3::ZeroVector, 18); } else Labareda(P, Tam, V3::ZeroVector, Outro >= 1.f ? FMath::RoundToInt32(Outro) : 18); break; // Outro: quantas línguas
	case dk::Fx::Congela: Congelar(P, Ate - P); break;
	case dk::Fx::GeloQuebra: QuebrarGelo(P); break;
	case dk::Fx::Marca: if (Arena) { static const FLinearColor Terra = Hex("#6e4a2c"), Queimado = Hex("#2a1a12"); Arena->Marcar(Lugar, Tam, FMath::IsNearlyEqual(Tam, 2.4f, 0.01f) ? Queimado : Terra); } if (bRacha && Tam >= 2.2f) Destrocos->Cratera(P, Tam * 0.55f, FMath::IsNearlyEqual(Tam, 2.4f, 0.01f) ? 0.5f : 0.f); break;
	case dk::Fx::Emana: break; // carregando, nada se solta do corpo: nem fumaça nem faísca
	case dk::Fx::Geiser: Geiser(P, Cor, Tam, Outro); break;
	case dk::Fx::Lava: Lava(P, Cor, Tam, Outro); break;
	case dk::Fx::Detritos: Detritos(P, Ate, DoLugar(Cor), Tam, FMath::RoundToInt32(Outro)); break;
	case dk::Fx::Brasas: Brasas(P, Cor, Tam, FMath::RoundToInt32(Outro)); break;
	case dk::Fx::Fumaceira: Fumaceira(P, DoLugar(Cor), Tam, Outro); break;
	case dk::Fx::PoRasteiro: PoRasteiro(P, DoLugar(Cor), Tam, Outro); break;
	case dk::Fx::Suga: Sugar(P, Tam); break;
	case dk::Fx::Barreira: Barreira(P, Ate - P, Tam); break;
	case dk::Fx::Voz: Voz(P, Ate - P, Tam, FMath::Max(Outro, 0.05f)); break;
	case dk::Fx::Clarao: { float& C = TQuadro > 0.f ? ClaraoDepois : Clarao; C = FMath::Max(C, Tam); break; }
	case dk::Fx::Quadro: if (!bQuadro && Pacotes->PodeQuadro(Tam > 0.5f)) { bQuadro = true; OndeQuadro = Lugar; TQuadro = UDKPacotes::DuraQuadro; ClaraoDepois = Clarao; Clarao = 0.f; } break;
	default: break;
	}
}

/* ---------- só neste quadro ---------- */
void ADKEfeitos::Tiro(const V3& P, const V3& Dir, float R, float De, float Ate, bool bCometa, const FLinearColor& Cor, float Sorteio)
{
	const FDKPaleta C(Cor); FDKPeca X; X.Tipo = ETipo::Raio; X.P = P * 100.f; X.Q = Dir.GetSafeNormal(1e-6f, V3(1, 0, 0)); X.Cor = C.Cor; X.Quente = C.Quente;
	const float N[7] = { Relogio, R, De, Ate, 1.f, static_cast<float>(4 + C.bPreto + bCometa * 2), Sorteio }; FMemory::Memcpy(X.N, N, sizeof(N)); Raios.Add(X);
}
void ADKEfeitos::Raio(const V3& P, const V3& Dir, float Comp, float Larg, float T, const FLinearColor& Cor, float Sorteio, float Forca, bool bSolido)
{
	const FDKPaleta C(Cor); const bool bTem = Comp > 0.1f; FDKPeca X; X.Tipo = ETipo::Raio; X.P = P * 100.f; X.Q = Dir.GetSafeNormal(1e-6f, V3(1, 0, 0)); X.Cor = C.Cor; X.Quente = C.Quente;
	const float N[7] = { T, Larg * (1 + FMath::Sin(T * 60) * 0.05f) * (bTem ? 1.f : 1.1f), 0.f, bTem ? Comp : 0.f, 1.f, static_cast<float>(C.bPreto + (bTem && bSolido ? 8 : 0)), Sorteio }; FMemory::Memcpy(X.N, N, sizeof(N)); Raios.Add(X); Tortos.Add(X); // comprimento zero = só a esfera de energia
	if (Forca != 0.f) Luz(P + X.Q * FMath::Min(Comp * 0.5f, 5.f), C.Quente, Forca > 0 ? Forca : (C.bPreto ? 14 : 42) * Larg, 45);
}
void ADKEfeitos::Bola(const V3& P, float R) { Bola(P, R, CorFogo()); }
void ADKEfeitos::Esfera(const V3& P, float R, const FLinearColor& Cor) { Bola(P, R, Cor); Raio(P, V3(0, 0, 1), 0.f, R * 0.5f, Relogio, Cor, 0.37f, 0.f); Luz(P, FDKPaleta(Cor).Quente, 10 + 24 * R, 14 + 7 * R); }
void ADKEfeitos::Bola(const V3& P, float R, const FLinearColor& Cor) { const FDKPaleta C(Cor); FDKPeca X; X.Tipo = ETipo::Bola; X.P = P * 100.f; X.Tam = R * 100.f; X.Cor = C.Cor; X.Quente = C.Quente; X.N[0] = Relogio; Bolas.Add(X); }
void ADKEfeitos::Aura(const V3& Pes, float Escala, float T, float Acende, const V3& Puxa, const FLinearColor& Cor, bool bLuz)
{
	const FDKPaleta C(Cor); FDKPeca X; X.Tipo = ETipo::Aura; X.P = Pes * 100.f; X.Q = Puxa; X.Tam = Escala; X.Cor = C.Cor; X.Quente = C.Quente; X.N[0] = T; X.N[1] = Acende; X.N[2] = C.bPreto; Auras.Add(X);
	if (bLuz) Luz(Pes + V3(0, 0, 1), C.bPreto ? C.Cor : C.Quente, Acende * (C.bPreto ? 4 : 9) * (0.85f + 0.15f * FMath::Sin(T * 31)), 16);
}
void ADKEfeitos::AuraSolar(const V3& Meio, const V3& Eixo, float T, float Acende, float Carga, const V3& Puxa)
{
	FDKPeca X; X.Tipo = ETipo::Solar; X.P = Meio * 100.f; X.Q = Eixo * 100.f; X.Tam = 320.f; X.N[0] = T; X.N[1] = Acende; X.N[2] = Carga; X.N[3] = Puxa.X; X.N[4] = Puxa.Y; X.N[5] = Puxa.Z; Solares.Add(X);
}
void ADKEfeitos::Ponto(const V3& P, const FLinearColor& Cor, float Tam) { FDKPeca X; X.Tipo = Escura(Cor) ? ETipo::Sombra : ETipo::Ponto; X.P = P * 100.f; X.Cor = Tom(Cor); X.Tam = Tam * (Escura(Cor) ? 80.f : 100.f); X.N[0] = 1; Agora.Add(X); }
void ADKEfeitos::Fita(const TArray<V3>& P, const TArray<float>& F, const V3& Cor, const V3& Quente, float Larg, float Alfa) { FDKFio Y; Y.bVeu = true; Y.Tronco = P.Num(); /* a fita inteira é um tronco só, com quantos pontos vierem */ Y.P.Reserve(P.Num()); for (const V3& Q : P) Y.P.Add(Q * 100.f); Y.F = F; Y.Cor = Cor; Y.Quente = Quente; Y.Larg = Larg * 100.f; Y.Alfa = Alfa; Fitas.Add(MoveTemp(Y)); }
void ADKEfeitos::Entorta(const V3& P, float Raio, float Forca) { FDKPeca X; X.Tipo = ETipo::Onda; X.P = P * 100.f; X.Tam = Raio * 100.f; X.N[0] = Forca; Dobras.Add(X); }

void ADKEfeitos::Vibra(const V3& P, float Raio, float F, bool bDentro, const FLinearColor& Cor, float Sorteio)
{
	if (F < 0.02f) return;
	FDKPeca X; X.Tipo = ETipo::Onda; X.P = P * 100.f; X.Tam = Raio * 100.f; X.Cor = FDKPaleta(Cor).Cor; const float N[6] = { F, Relogio, Sorteio, 0.f, bDentro ? -1.f : 1.f, Raio }; FMemory::Memcpy(X.N, N, sizeof(N)); Ares.Add(X); // o mesmo desenho entorta a imagem e deixa um véu de luz quase nenhum
}

void ADKEfeitos::Levitar(int32 Quem, const V3& Pes, float F, float Dt)
{
	constexpr float ALCANCE = 4.7f, DEPRESSA = 3.f; // metros: pouco mais que o lugar mais longe em que uma pedra nasce; e metros por segundo
	Quem = FMath::Clamp(Quem, 0, 1); ForcaLevita[Quem] = F; const float Andou = V3::Dist2D(Pes, PesLevita[Quem]); PesLevita[Quem] = Pes;
	int32 Ha = 0; for (FLasca& D : Lascas) if (D.Vida > 0 && D.Paira > 0 && D.Quem == Quem && V3::Dist2D(D.P, Pes) < ALCANCE) { D.Paira = 0.12f; D.Vida = FMath::Max(D.Vida, 1.6f); Ha++; } // a que ele deixou para trás não é renovada, e cai
	if (Andou > DEPRESSA * Dt) return;
	for (int32 n = FMath::Min(Quantas(SobraLevita[Quem], 90 + 170 * F, Dt), 50 + FMath::RoundToInt32(210 * F) - Ha); n > 0; n--)
	{
		for (int32 k = 0; k < MaxLascas; k++) { VezLasca = (VezLasca + 1) % MaxLascas; if (Lascas[VezLasca].Vida <= 0) break; } // primeiro as que já sumiram
		FLasca& D = Lascas[VezLasca]; const float A = Ale(0, UE_TWO_PI), R = 0.5f + 3.8f * FMath::Pow(FMath::FRand(), 0.8f); const bool bPedra = Sorte(0.07f); D.E = bPedra ? Ale(0.11f, 0.22f) : 0.013f + 0.07f * FMath::Pow(FMath::FRand(), 2.4f); /* quase tudo é miúdo, e uma ou outra é pedra de verdade */ D.P = Pes + V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0); D.P.Z = Chao(D.P) + D.E * 0.4f;
		D.Vel = V3::ZeroVector; D.A = FRotator3f(Ale(0, 360), Ale(0, 360), Ale(0, 360)); D.R = FRotator3f(Ale(-60, 60), Ale(-90, 90), Ale(-60, 60)); D.F = V3(Ale(0.8f, 1.35f), Ale(0.75f, 1.15f), Ale(0.6f, 1.f)); D.Vida = 1.6f; D.bRastro = false; D.Calor = V3::ZeroVector;
		D.Paira = 0.12f; D.Quem = Quem; D.Idade = 0; D.Espera = Ale(0.1f, 0.55f); D.Alto = (0.2f + 2.1f * FMath::Square(FMath::FRand())) * (1.15f - 0.18f * R) * (bPedra ? 0.45f : 1.f); Dados(D, Rochas, VezLasca); // perto dele e leve sobe mais
	}
}

void ADKEfeitos::Luz(const V3& P, const V3& Cor, float Forca, float Alcance) { Fixas.Add({ P, Cor, Forca, Alcance, 1.f }); }

void ADKEfeitos::Tiros(const dk::Partida& P, float Dt)
{
	const float Passos = Dt * 60.f;
	const bool bNegro = (P.a.raio && P.a.raio->negro) || (P.b.raio && P.b.raio->negro); // no fogo negro não há clarão: ele o apagaria
	if (P.choque.ativo && Passos > 0 && P.choque.t > 0 && !bNegro) Brilho(Metros(DK::Lugar(P.choque.p)), V3::ZeroVector, FLinearColor::White, P.a.raio && P.b.raio ? 5.f : 2.6f, 0.08f); // com a mão no meio brilha menos, senão tampa o Boris
	if (!P.cena) for (const dk::Lutador* L : P.l) for (const dk::BrasaE& B : L->brasas) // o fogo que anda sozinho clareia o chão por onde passa; a luz fica acima dele, longe do corpo de quem luta
	{
		if (B.que == dk::BrasaE::coluna && B.t < 0) continue; dk::V Lugar = B.antes; Lugar.rumo(B.pos, P.entre); const V3 Onde = Metros(DK::Lugar(Lugar)); const float Some = B.morre < 0 ? 1.f : 1.f - FMath::Clamp(static_cast<float>(B.morre / dk::BrasaE::SOME), 0.f, 1.f), Pisca_ = 0.86f + 0.14f * FMath::Sin(Relogio * 31.f + 2.f * FMath::Sin(Relogio * 13.f)); const bool bSubiu = B.que != dk::BrasaE::coluna || B.t >= dk::BrasaE::AVISA;
		Luz(Onde + V3(0, 0, B.que == dk::BrasaE::tigre ? 1.9f : bSubiu ? 3.f : 0.8f), V3(1.f, 0.42f, 0.11f), (B.que == dk::BrasaE::tigre ? 9.f : B.que == dk::BrasaE::onda ? 20.f : bSubiu ? 28.f : 4.f) * Pisca_ * Some, B.que == dk::BrasaE::tigre ? 8.f : bSubiu ? 15.f : 6.f);
	}
	for (const dk::Projetil& T : P.projeteis)
	{
		if (T.de->cfg.metal) continue; // quem desenha o ferro é o DKMetal
		dk::V Lugar = T.antes; Lugar.rumo(T.pos, P.entre); const V3 Onde = Metros(DK::Lugar(Lugar)), Vel(DK::Dir(T.vel)); const FLinearColor Cor = T.fogo ? CorFogo() : DK::Cor(T.de->cfg.corRaio); const float Bo = T.bola, Sorteio = FMath::Frac(T.obj * 0.618034);
		if (T.negro) { const float R = Bo ? 0.3f + Bo * 0.5f : 0.24f, N = (Bo ? 4 : 2) * Passos; BolaNegra(Onde, R, Vel, Passos > 0 ? FMath::FloorToInt32(N) + Sorte(FMath::Frac(N)) : 0); continue; }
		if (T.fogo && T.de->cfg.chamas) { if (FogoMario) FogoMario->Crescente(Onde, Vel, Bo ? 0.85f + Bo * 0.95f : 0.62f, static_cast<float>(T.t), Bo ? 0.f : Sorteio < 0.5f ? 0.55f : -0.55f, T.de->solar()); Luz(Onde, V3(1.f, 0.42f, 0.11f), 6.f + 8.f * Bo, 7.f); } // o corte que saiu da lâmina: uma meia-lua de fogo; maior quando é um tiro devolvido pela Roda de Fogo
		else if (T.fogo) { const float R = Bo ? 0.3f + Bo * 0.5f : 0.24f; Bola(Onde, R); if (Passos > 0) { const float N = (Bo ? 3 : 1) * Passos; Labareda(Onde, R, Vel, FMath::FloorToInt32(N) + Sorte(FMath::Frac(N))); } }
		else if (T.esfera) { const float R = 0.42f * Bo; Esfera(Onde, R, Cor); if (Passos > 0) { const float N = 1.6f * Passos; Labareda(Onde, R, Vel, FMath::FloorToInt32(N) + Sorte(FMath::Frac(N)), Cor); } } // o mesmo tamanho que tinha na palma da mão
		else if (Bo > 0.f && !T.laser) { const float R = 0.3f + Bo * 0.45f; Esfera(Onde, R, Cor); if (Passos > 0) { const float N = 1.4f * Passos; Labareda(Onde, R, Vel, FMath::FloorToInt32(N) + Sorte(FMath::Frac(N)), Cor); } } // bola de chi arremessada (Marcão)
		else if (T.laser) { const V3 Lado = V3(-Vel.Y, Vel.X, 0).GetSafeNormal(1e-6f, V3(1, 0, 0)) * 0.055f; const float G = static_cast<float>(T.larg); for (const float S : { 1.f, -1.f }) Tiro(Onde + Lado * S * G, Vel, 0.036f * G, -1.1f * G, 1.1f * G, false, Cor, Sorteio); } // dois riscos paralelos, um de cada olho
		else Tiro(Onde, Vel, Bo ? 0.3f + Bo * 0.35f : 0.16f, Bo ? -3.4f - Bo * 2 : -2.4f, 0.f, true, Cor, Sorteio);
		if (Bo > 0.f && !T.fogo && Sorte(0.12f * Passos)) { FFagulhaOp O; O.Vida = 0.35f; O.Larg = 0.012f; O.G = 6; Fagulha(Onde, Vel * 0.25f + V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(-0.3f, 0.7f)) * 5, Cor, O); }
		if (!T.laser && !T.esfera) Luz(Onde, FDKPaleta(Cor).Quente, 9 + Bo * 22, 16);
		if (T.t < 0.05 && Passos > 0) Ponto(Onde, Cor, 1.2f);
	}
}

/* ---------- quadro a quadro ---------- */
void ADKEfeitos::AndaLascas(TArray<FLasca>& Quais, TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Onde, bool& bTinha, float Dt)
{
	const FLinearColor Claro = TerraClara(), Rasto = DoLugar(Hex("#b39372")); const bool bGrande = &Quais == &Blocos; const int32 Max = Quais.Num(); bool bHa = false;
	for (int32 i = 0; i < Max; i++)
	{
		FLasca& D = Quais[i];
		if (D.Vida > 0)
		{
			bHa = D.bNaTela = true; D.Vida -= Dt; const V3 Era = D.P; if (D.Paira > -9) D.Paira -= Dt;
			if (D.Paira > 0) // levitando: treme no chão, desprega devagar e paira
			{
				D.Idade += Dt; D.A += D.R * Dt; const float Base = Chao(D.P) + D.E * 0.4f, K = FMath::SmoothStep(D.Espera, D.Espera + 1.5f, D.Idade), t = Relogio + i * 1.7f;
				if (D.Idade < D.Espera) D.P.Z = Base + 0.014f * FMath::Abs(FMath::Sin(t * 47.f)); // pulinhos no lugar
				else if (Dt > 0) { const float Quer = Base + D.Alto * (0.4f + 0.6f * ForcaLevita[D.Quem]) * K + 0.04f * K * FMath::Sin(t * 1.6f), De = D.P.Z; D.P.Z += (Quer - De) * (1 - FMath::Exp(-7 * Dt)); D.P.X += 0.05f * K * FMath::Sin(t * 0.9f) * Dt; D.P.Y += 0.05f * K * FMath::Cos(t * 1.1f) * Dt; D.Vel = V3(0, 0, (D.P.Z - De) / Dt); }
				continue;
			}
			D.Vel.Z -= (bGrande ? 22 : 26) * Dt; D.P += D.Vel * Dt; D.A += D.R * Dt;
			const float EmPe = FMath::Max(FMath::Abs(FMath::Sin(FMath::DegreesToRadians(D.A.Pitch))), FMath::Abs(FMath::Sin(FMath::DegreesToRadians(D.A.Roll)))), Meia = D.E * D.F.Z * (bGrande ? 0.3f + 0.5f * EmPe : 0.55f); float Fundo = Chao(D.P) + Meia; // os blocos são achatados
			if (Piso && D.P.Z < Fundo - D.E * 1.2f && Chao(Era) < Fundo - Meia - 0.3f) { D.P.X = Era.X; D.P.Y = Era.Y; D.Vel.X *= -0.3f; D.Vel.Y *= -0.3f; Fundo = Chao(D.P) + Meia; } // bateu na parede do buraco
			if (D.P.Z < Fundo && D.Vel.Z < 0)
			{
				if (!bGrande && D.Vel.Z < -7 && D.E > 0.3f) { FPontoOp O; O.Cresce = 1; O.Alfa = 0.55f; O.Freio = 2; Poeira(V3(D.P.X, D.P.Y, Fundo - Meia + 0.2f), V3(Ale(-1, 1), Ale(-1, 1), 1), Claro, D.E * 2.4f, 0.9f, O); }
				if (bGrande && D.Vel.Z < -4) // cada batida levanta poeira e solta cacos, conforme o tamanho
				{
					const V3 Pe(D.P.X, D.P.Y, Fundo - Meia); const float F = FMath::Min(1.f, D.Vel.Z / -14);
					for (int32 k = 0; k < 5; k++) { const V3 L = Disco(1).GetSafeNormal(1e-6f, V3(1, 0, 0)); FPontoOp O; O.Cresce = 1.5f; O.Alfa = 0.6f * F + 0.1f; O.Freio = 3; Poeira(Pe + L * D.E * 0.6f + V3(0, 0, 0.15f + D.E * 0.2f), L * Ale(2, 5) * F + V3(0, 0, Ale(0.3f, 1.2f)), Claro, D.E * Ale(1.1f, 1.9f) + 0.2f, Ale(0.7f, 1.3f), O); }
					if (D.E > 0.35f) { FFilmeOp O; O.Tam = D.E * 2.6f; O.Cresce = 1.5f; O.Vida = 0.9f; O.Alfa = 0.6f * F; O.Vel = V3(0, 0, 0.8f); Filme(Terra, Pe + V3(0, 0, D.E * 0.5f), Claro, O); }
					if (Pe.Z > -0.1f) Pedra(Pe, 1, D.E * 0.4f, 4 * F + 1.5f, D.Calor * 0.6f);
				}
				D.P.Z = Fundo; D.Vel.Z *= bGrande ? -0.24f : -0.3f; if (D.Vel.Z < 0.8f) D.Vel.Z = 0; const float K = FMath::Exp(-Dt * 60 * (bGrande ? 0.2f : 0.35f)); D.Vel.X *= K; D.Vel.Y *= K; D.R *= K;
				if (bGrande) { const float Q = 1 - FMath::Exp(-Dt * 9); Tomba(D.A.Pitch, Q); Tomba(D.A.Roll, Q); }
			}
			if (D.bRastro && D.Vel.SizeSquared() > (bGrande ? 25 : 40) && Sorte((bGrande ? 0.5f : 0.35f) * Dt * 60)) { FPontoOp O; O.Cresce = bGrande ? 1.6f : 1.f; O.Alfa = 0.4f; Poeira(D.P, D.Vel * (bGrande ? 0.12f : 0.f), Rasto, D.E * 1.5f, bGrande ? 0.9f : 0.6f, O); }
			if (D.Calor.SizeSquared() > 0.f)
			{
				if (bGrande && D.Vel.SizeSquared() > 25 && Sorte(0.25f * Dt * 60)) { FFagulhaOp O; O.Vida = Ale(0.3f, 0.8f); O.G = 8; O.Brilho = 6; Fagulha(D.P + Solto() * D.E * 0.6f, D.Vel * 0.35f + Solto() * 1.5f, FLinearColor(D.Calor / D.Calor.GetMax()), O); }
				D.Calor *= FMath::Exp(-0.8f * Dt); if (D.Calor.GetMax() < 0.02f) D.Calor = V3::ZeroVector; Dados(D, Onde, i);
			}
		}
	}
	if (!bHa && !bTinha) return;
	// só as pedras que se mexeram ou acabaram de sumir vão para a placa de vídeo, em trechos seguidos: mandar todas refaz a sombra até das que estão paradas
	auto Viva = [&](int32 k) { return Quais[k * 3].bNaTela || Quais[k * 3 + 1].bNaTela || Quais[k * 3 + 2].bNaTela; }; const int32 Filas = Max / 3; TArray<FTransform> T[3];
	for (int32 k = 0; k < Filas; k++)
	{
		if (!Viva(k)) continue;
		int32 Fim = k; for (int32 j = k + 1; j < Filas && j - Fim <= 8; j++) if (Viva(j)) Fim = j; // um vão pequeno sai mais barato junto
		for (TArray<FTransform>& X : T) X.Reset();
		for (int32 i = k * 3; i < Fim * 3 + 3; i++)
		{
			FLasca& D = Quais[i]; V3 P = D.P; if (D.Vida < 0.5f) P.Z -= (0.5f - FMath::Max(0.f, D.Vida)) * D.E * 2.4f; // some afundando, sem encolher no ar
			T[i % 3].Emplace(FQuat(FQuat4f(D.A)), FVector(P) * 100.0, FVector(D.F) * (D.Vida > 0 && !(Visao && Visao->TampaSolto(FVector(P), D.E * 0.7, P.Z + D.E * 0.7)) ? D.E : 0.0001f)); D.bNaTela = D.Vida > 0;
		}
		for (int32 i = 0; i < 3; i++) Onde[i]->BatchUpdateInstancesTransforms(k, T[i], true, true, true);
		k = Fim;
	}
	if (bHa != bTinha) for (UInstancedStaticMeshComponent* C : Onde) C->SetVisibility(bHa);
	bTinha = bHa;
}

/** as fontes mais fortes e mais perto ficam com as quatro luzes */
void ADKEfeitos::Clareia(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const V3 Olho = PC && PC->PlayerCameraManager ? Metros(PC->PlayerCameraManager->GetCameraLocation()) : V3::ZeroVector;
	for (FLuz& L : Rapidas) { L.T += Dt; if (L.T < L.Dura) { FLuz F = L; F.Forca *= FMath::Square(1 - L.T / L.Dura) * 1.45f; Fixas.Add(F); } }
	Rapidas.RemoveAll([](const FLuz& L) { return L.T >= L.Dura; });
	auto Nota = [&](const FLuz& L) { return L.Forca / (1 + V3::Dist(L.P, Olho) * 0.05f); }; Fixas.Sort([&](const FLuz& A, const FLuz& B) { return Nota(A) > Nota(B); });
	for (int32 i = 0; i < Lampadas.Num(); i++)
	{
		const bool bTem = Fixas.IsValidIndex(i) && Fixas[i].Forca > 0.05f; UPointLightComponent* L = Lampadas[i]; if (L->IsVisible() != bTem) L->SetVisibility(bTem);
		if (bTem) { L->SetWorldLocation(FVector(Fixas[i].P) * 100.0); L->SetLightColor(FLinearColor(Fixas[i].Cor)); L->SetAttenuationRadius(Fixas[i].Alcance * 100); L->SetIntensity(Fixas[i].Forca * 1.1f); } // lá a luz cai mais devagar com a distância
	}
	Fixas.Reset();
}

float ADKEfeitos::Sobra(const V3& P, float Tam) const
{
	float Fica = 1.f;
	for (const FLivra& Q : Livres)
	{
		const V3 D = Q.Ate - Q.De; const float U = V3::DotProduct(P - Q.De, D) / FMath::Max(D.SizeSquared(), 0.01f); if (U <= 0.f || U >= 1.1f) continue;
		const float Perto = FMath::SmoothStep(Tam * 0.55f + 1.f, Tam * 0.8f + 2.5f, V3::Dist(P, Q.De + D * U)); Fica = FMath::Min(Fica, FMath::Lerp(Q.Fica + (1.f - Q.Fica) * Perto, 1.f, FMath::SmoothStep(1.f, 1.1f, U))); // logo atrás dele a nuvem já volta, aos poucos
	}
	return Fica;
}

void ADKEfeitos::Atualizar(float Dt)
{
	if (TQuadro > 0.f && Dt > 0.f && !bQuadro) if ((TQuadro -= GetWorld()->GetDeltaSeconds()) <= 0.f) { Clarao = FMath::Max(Clarao, ClaraoDepois); ClaraoDepois = 0.f; }
	bCidade = Arena && Arena->NaPraca(); if (bCidade != bPedraDaPraca) VestirPedras();
	Relogio += Dt; AndaRojoes(Dt); Pacotes->Passo(Dt); if (bQuadro) { bQuadro = false; Pacotes->Quadro(OndeQuadro, Olho); } AndaFontes(Dt); AndaLascas(Lascas, Rochas, bHaLascas, Dt); AndaLascas(Blocos, Grandes, bHaBlocos, Dt); AndaLascas(Cacos, Gelos, bHaCacos, Dt); AndaGeada(Dt); Clareia(Dt);
	TArray<FDKPeca> F, L, TO; F.Reserve(Filmes.Num() + 256); L = MoveTemp(Agora); Agora.Reset();
	for (int32 i = Pontos.Num() - 1; i >= 0; i--)
	{
		FPonto& P = Pontos[i]; P.Vida -= Dt; if (P.Vida <= 0) { Pontos.RemoveAtSwap(i); continue; }
		P.Vel.Z -= P.G * Dt; if (P.Freio > 0) P.Vel *= FMath::Exp(-P.Freio * Dt); P.P += P.Vel * Dt;
		if (P.G > 0 && P.Vel.Z < 0) { const float B = Chao(P.P) + 0.05f; if (P.P.Z < B - 1.2f) { Pontos.RemoveAtSwap(i); continue; } if (P.P.Z < B) P.P.Z = B; } // já bem abaixo do chão: caiu num buraco
		const float K = P.Vida / P.Max, Treme = P.Turb > 0 && P.Tipo == ETipo::Ponto ? 0.62f + 0.38f * FMath::Sin(Relogio * 19 + P.Sorteio * 60) : 1.f;
		if (P.Turb > 0) { const float S = P.Sorteio * UE_TWO_PI; P.Vel += V3(FMath::Sin(P.P.Y * 1.7f + P.P.Z * 1.1f + Relogio * 1.6f + S), FMath::Sin(P.P.X * 1.9f - P.P.Z * 1.3f - Relogio * 1.3f + S * 2), 0.4f * FMath::Sin(P.P.X * 1.3f + P.P.Y * 1.5f + Relogio * 2.1f + S * 3)) * P.Turb * Dt; } // redemoinhos: vizinhas vão quase juntas
		 FDKPeca X; X.Tipo = P.Tipo; X.P = P.P * 100.f; X.Cor = P.Cor; X.Tam = P.Tam * (1 + P.Cresce * (1 - K)) * (P.Cresce > 0 ? 1.f : 0.35f + 0.65f * K) * 100.f; X.N[0] = P.Alfa * FMath::Min(1.f, K * 2) * Treme; X.N[1] = P.Sorteio;
		if (P.Tipo == ETipo::Poeira) X.N[0] *= Sobra(P.P, X.Tam / 100.f);
		(P.Tipo == ETipo::Poeira ? F : L).Add(X);
	}
	for (int32 i = Filmes.Num() - 1; i >= 0; i--)
	{
		FFilme& P = Filmes[i]; if (P.Espera > 0) { P.Espera -= Dt; continue; }
		P.Vida -= Dt; if (P.Vida <= 0) { Filmes.RemoveAt(i); continue; }
		P.Vel.Z += P.Sobe * Dt; if (P.Freio > 0) P.Vel *= FMath::Exp(-P.Freio * Dt); P.P += P.Vel * Dt; P.Giro += P.Gira * Dt;
		const float K = 1 - P.Vida / P.Max, E = 1 - FMath::Square(1 - K), Some = P.bFixo ? 1.f : FMath::Min(1.f, K * 9) * FMath::Min(1.f, (1 - K) * 4);
		FDKPeca X; X.Tipo = ETipo::Filme; X.P = P.P * 100.f; X.Cor = P.Cor; X.Quente = P.Quente; X.Tam = P.Tam * (1 + (P.Cresce - 1) * E) * 100.f; if (P.Estica > 0) X.Q = P.Vel.GetSafeNormal(1e-6f, V3(1, 0, 0)) * P.Estica;
		if (P.Tipo % 10 == Gasolina) { X.Tam = P.Tam * AbreGasolina(FMath::Pow(K, 0.95f)) * 100.f; X.P.Z += X.Tam * 0.5f; } // P é o pé dela: a bola abre com ele parado no chão
		const float N[8] = { P.bFixo ? FMath::Pow(K, 0.95f) : P.Fase + K * 0.5f * P.Max, P.Giro, P.Alfa * Some, static_cast<float>(P.Tipo), P.Brilho, K, P.Vira, FMath::Clamp(P.P.Z * -3.f, 0.f, 1.f) }; FMemory::Memcpy(X.N, N, sizeof(N)); if (const int32 Q = P.Tipo % 10; Q == Fumaca || Q == Terra || Q == Nuvem) X.N[2] *= Sobra(P.P, X.Tam / 100.f); else if (Q == Gasolina) X.N[2] *= FMath::Lerp(1.f, Sobra(X.P / 100.f, X.Tam / 100.f), FMath::SmoothStep(0.12f, 0.4f, K)) * FMath::Min(1.f, (1 - K) * 5); /* o clarão tampa tudo; depois, quem luta aparece de novo */ F.Add(X);
	}
	TArray<FFagulha> Lascadas; // a fagulha que bate forte no chão se parte em outras menores
	for (int32 i = Fagulhas.Num() - 1; i >= 0; i--)
	{
		FFagulha& P = Fagulhas[i]; P.Vida -= Dt; if (P.Vida <= 0) { Fagulhas.RemoveAtSwap(i); continue; }
		P.Vel.Z -= P.G * Dt; P.Vel *= FMath::Exp(-(0.55f + 0.05f * P.Vel.Size()) * Dt); // o ar segura mais quem vai mais depressa
		if (P.Vida < P.Max * 0.6f) { const float S = i * 2.39996f; P.Vel += V3(FMath::Sin(P.P.Y * 2.3f + Relogio * 3.1f + S), FMath::Sin(P.P.X * 2.1f - Relogio * 2.7f + S), 0.5f * FMath::Sin(Relogio * 3.7f + S * 2)) * 3.2f * Dt; } // já fria e leve, a brasa dança no ar quente
		P.P += P.Vel * Dt;
		if (P.G > 0 && P.Vel.Z < 0) if (const float B = Chao(P.P) + 0.03f; P.P.Z < B) { if (P.P.Z < B - 1.2f) { Fagulhas.RemoveAtSwap(i); continue; } P.P.Z = B; if (P.Vel.Z < -3.5f && P.Larg > 0.008f && Lascadas.Num() < 60 && Sorte(0.5f)) for (int32 k = 0; k < 2; k++) { FFagulha N = P; N.Vel = V3(P.Vel.X * 0.4f + Ale(-1.6f, 1.6f), P.Vel.Y * 0.4f + Ale(-1.6f, 1.6f), -P.Vel.Z * Ale(0.2f, 0.45f)); N.Larg *= 0.6f; N.Vida *= Ale(0.4f, 0.8f); Lascadas.Add(N); } P.Vel.Z *= -Ale(0.22f, 0.45f); P.Vel.X *= Ale(0.45f, 0.75f); P.Vel.Y *= Ale(0.45f, 0.75f); }
		const float K = P.Vida / P.Max; FDKPeca X; X.Tipo = ETipo::Fagulha; X.P = P.P * 100.f; X.Q = P.Vel * 100.f; X.Tam = P.Larg * (0.45f + 0.55f * K) * 100.f; X.Cor = FMath::Lerp(P.Cor * V3(1.f, 0.55f + 0.45f * FMath::Min(1.f, K * 2.5f), 0.5f + 0.5f * K), P.Quente, K * K); X.N[0] = P.Brilho * FMath::Min(1.f, K * 1.6f) * (0.25f + 0.75f * K) * 1.3f * (K < 0.5f ? 0.75f + 0.25f * FMath::Sin(Relogio * 31.f + i * 1.7f) : 1.f); L.Add(X); // esfria: do miolo claro ao vermelho escuro, e treme antes de apagar
	}
	for (const FFagulha& N : Lascadas) { if (Fagulhas.Num() >= MaxFagulhas) break; Fagulhas.Add(N); }
	Deriva += DKVento::Vetor() * (0.16f * FMath::Clamp(DKVento::Forca(), 0.3f, 1.8f) * Dt); PoeiraNoAr(L);
	for (int32 i = Cortes.Num() - 1; i >= 0; i--)
	{
		FCorte& C = Cortes[i]; C.T += Dt / C.Dura; if (C.T >= 1) { Cortes.RemoveAt(i); continue; }
		const float E = 1 - FMath::Pow(1 - C.T, 4.f), Fim = 1 - C.T;
		for (int32 k = 0; k < 2; k++) { FDKPeca X; X.Tipo = ETipo::Corte; X.P = C.P * 100.f; X.Cor = k ? V3::OneVector : C.Cor; const float N[5] = { C.Ang, C.Tam * (0.35f + 0.65f * E) * (k ? 92.f : 100.f), C.Tam * (k ? 0.55f : 1.5f) * Fim * 4.5f, FMath::Min(1.f, Fim * 1.6f) * (k ? 1.f : 0.8f), k ? (C.bPreto ? 1.f : 6.f) : 3.f }; FMemory::Memcpy(X.N, N, sizeof(N)); L.Add(X); }
	}
	for (int32 i = Ondas.Num() - 1; i >= 0; i--)
	{
		FOnda& O = Ondas[i]; O.T += Dt / O.Dura; if (O.T >= 1) { Ondas.RemoveAt(i); continue; }
		if (O.bPuxa) { Entorta(O.P, O.R * (1.f - O.T * O.T) + 0.1f, -2.2f * FMath::Sin(UE_PI * O.T)); continue; }
		if (O.bVoz) // o som anda sempre na mesma velocidade: dá para ver cada crista sair da boca
		{
			FDKPeca X; X.Tipo = ETipo::Onda; X.P = (O.P + O.Vai * O.T) * 100.f; X.Cor = O.Cor; X.Tam = O.R * (0.03f + 0.97f * O.T) * 100.f; const float N[5] = { 1 - O.T, O.T, O.Sorteio, 1.f, 2.f }; FMemory::Memcpy(X.N, N, sizeof(N)); L.Add(X);
			X.N[0] = 2.6f * (1 - O.T); X.N[4] = 1; TO.Add(X); continue;
		}
		FDKPeca X; X.Tipo = ETipo::Onda; X.P = O.P * 100.f; X.Cor = O.Cor; X.Tam = O.R * (0.08f + 0.92f * (1 - FMath::Pow(1 - O.T, 3.f))) * 100.f; X.N[0] = 1 - O.T; X.N[1] = O.T; X.N[2] = O.Sorteio; X.N[3] = O.bBranca; L.Add(X); X.N[4] = 1; TO.Add(X);
	}
	TO.Append(Dobras); Dobras.Reset(); TArray<FDKFio> R = MoveTemp(Fitas); Fitas.Reset();
	for (int32 i = Fios.Num() - 1; i >= 0; i--)
	{
		FFio& X = Fios[i]; if (X.T >= X.Dura) { Fios.RemoveAt(i); continue; } if (X.bGrande) { AndaRaiao(X, Dt, R); continue; } TArray<V3>& P = X.Pt;
		if ((X.Muda -= Dt) <= 0) // o caminho quebra ao meio várias vezes, como um relâmpago de verdade, e solta galhos que morrem no ar
		{
			auto Quebra = [&P](int32 De, int32 N, float Amp) { for (int32 k = N; k > 1; k >>= 1, Amp *= 0.56f) for (int32 q = De; q < De + N; q += k) P[q + k / 2] = (P[q] + P[q + k]) * 0.5f + Solto() * Amp; };
			X.Muda = 0.036f; X.Pisca = Ale(0.68f, 1.15f); const float Comp = V3::Dist(X.A, X.B), Amp = Comp * X.Torto * 1.32f; P[0] = X.A; P[NR - 1] = X.B; Quebra(0, NR - 1, Amp);
			for (int32 g = 0; g < NG; g++) { const int32 k = NR + g * PG, o = 3 + FMath::RandHelper(NR - 9); P[k] = P[o]; P[k + PG - 1] = P[o] + (P[o + 3] - P[o]).GetSafeNormal() * Comp * Ale(0.06f, 0.2f) + Solto() * FMath::Min(Comp * 0.1f, Amp * 2.5f); Quebra(k, PG - 1, Amp * 0.3f); }
			for (int32 k = 0; k < NT; k++) X.F[k] = k < NR ? 1.f : X.Torto > 0 ? 0.6f * (1 - ((k - NR) % PG) / float(PG - 1)) : 0.f;
		}
		FDKFio Y; Y.P.Reserve(NT); for (const V3& Q : P) Y.P.Add(Q * 100.f); Y.F = X.F; Y.Cor = X.Cor.Cor; Y.Quente = X.Cor.Quente; Y.bPreto = X.Cor.bPreto; Y.Larg = X.Larg * 100.f; Y.Alfa = (1 - FMath::Square(X.T / X.Dura)) * X.Pisca; X.T += Dt; R.Add(MoveTemp(Y));
	}
	for (const FQueda& Q : Quedas) Queimar(Q); Quedas.Reset(); // só agora: as faíscas entram na mesma lista dos raios, e ela muda de lugar ao crescer
	if (Arena) Arena->Relampejar(FVector(OndeLuzeiro) * 100.0, Luzeiro); Luzeiro = 0.f;
	TArray<FDKPeca> S; for (int32 i = L.Num() - 1; i >= 0; i--) if (L[i].Tipo == ETipo::Sombra) { S.Add(L[i]); L.RemoveAtSwap(i); } // a energia preta fica atrás da aura e dos raios
	Lotes[LSombra]->Mandar(MoveTemp(S)); Lotes[LFilme]->Mandar(MoveTemp(F)); Lotes[LAura]->Mandar(MoveTemp(Auras)); Lotes[LSolar]->Mandar(MoveTemp(Solares)); Lotes[LBola]->Mandar(MoveTemp(Bolas)); Lotes[LRaio]->Mandar(MoveTemp(Raios)); Lotes[LLuz]->Mandar(MoveTemp(L), MoveTemp(R)); Lotes[LTortoRaio]->Mandar(MoveTemp(Tortos)); Lotes[LTortoOnda]->Mandar(MoveTemp(TO)); Lotes[LAr]->Mandar(CopyTemp(Ares)); Lotes[LTortoAr]->Mandar(MoveTemp(Ares)); Ares.Reset();
	Auras.Reset(); Solares.Reset(); Bolas.Reset(); Raios.Reset(); Tortos.Reset(); Livres.Reset();
}

/** ciscos que flutuam no ar da ilha e brilham contra o sol; no planeta destruído são cinzas em brasa que caem. Não guardam nada: cada um tem o seu lugar numa caixa que se repete em volta da câmera */
void ADKEfeitos::PoeiraNoAr(TArray<FDKPeca>& L) const
{
	const float Aceso = Arena ? Arena->ArAceso() : 0.f; if (Aceso <= 0.02f) return;
	constexpr int32 N = 130; constexpr float Lado = 11.f, Alta = 5.f; const V3 O = Metros(Olho), Luz(Arena->RumoDaLuz()); const bool bCinza = Arena->NoFim();
	auto Volta = [](float X, float Tam) { return X - Tam * FMath::FloorToFloat(X / Tam); };
	for (int32 i = 0; i < N; i++)
	{
		const float A = FMath::Frac(i * 0.7548777f), B = FMath::Frac(i * 0.5698403f), C = FMath::Frac(i * 0.3819660f), S = i * 2.39996f, Desce = bCinza ? 0.35f + 0.3f * A : 0.02f;
		const V3 Quer(A * Lado + Deriva.X * (0.7f + 0.6f * B) + 0.22f * FMath::Sin(Relogio * 0.7f + S), B * Lado + Deriva.Y * (0.7f + 0.6f * C) + 0.22f * FMath::Sin(Relogio * 0.6f + S * 1.3f), C * Alta - Desce * Relogio + 0.12f * FMath::Sin(Relogio * 0.9f + S * 2));
		V3 P(O.X + Volta(Quer.X - O.X, Lado) - Lado / 2, O.Y + Volta(Quer.Y - O.Y, Lado) - Lado / 2, O.Z + Volta(Quer.Z - O.Z, Alta) - Alta / 2); if (P.Z < 0.05f) continue;
		const V3 D = P - O; const float Longe = D.Size(); const float Some = FMath::SmoothStep(0.5f, 1.4f, Longe) * (1.f - FMath::SmoothStep(Lado * 0.36f, Lado * 0.5f, Longe)) * (1.f - FMath::SmoothStep(Alta * 0.34f, Alta * 0.5f, FMath::Abs(D.Z))); if (Some <= 0.01f) continue; // nunca cola na lente nem some de repente na borda da caixa
		const float Contra = FMath::Pow(FMath::Max(0.f, -V3::DotProduct(D / Longe, Luz)), 4.f), Pisca = 0.55f + 0.45f * FMath::Sin(Relogio * (1.1f + A) + S * 3); // vira de lado e de frente para a luz
		FDKPeca X; X.Tipo = ETipo::Ponto; X.P = P * 100.f; X.Tam = 0.45f + 0.65f * A * B; X.Cor = bCinza ? V3(1.f, 0.24f, 0.04f) : V3(1.f, 0.90f, 0.72f); X.N[0] = Some * Pisca * (bCinza ? 0.5f : Aceso * (0.05f + 0.55f * Contra)); X.N[1] = A; if (X.N[0] > 0.004f) L.Add(X);
	}
}

void ADKEfeitos::Limpar()
{
	Pontos.Reset(); Filmes.Reset(); Rojoes.Reset(); Fagulhas.Reset(); Fios.Reset(); Ondas.Reset(); Cortes.Reset(); Rapidas.Reset(); Fixas.Reset(); Agora.Reset(); Raios.Reset(); Tortos.Reset(); Auras.Reset(); Solares.Reset(); Bolas.Reset(); Fontes.Reset(); Dobras.Reset(); Ares.Reset(); Fitas.Reset();
	for (TArray<FLasca>* Q : { &Lascas, &Blocos, &Cacos }) for (FLasca& D : *Q) { D.Vida = 0; D.Paira = -9; D.bNaTela = true; } // bNaTela: vão todas mais uma vez para a placa, já encolhidas
	for (FGeada& G : Geadas) G = FGeada();
	Pacotes->Limpar(); bQuadro = false; TQuadro = ClaraoDepois = 0.f;
}

void ADKEfeitos::Aquecer(const FVector& Olho, const FVector& Frente)
{
	const V3 P = Metros(Olho + Frente * 600.0), D(1, 0, 0); const FLinearColor Vermelho(1, 0.02f, 0.01f);
	if (Filmes.IsEmpty()) { Combustivel(P, 4.f, 1.f); Explodir(P, Vermelho, 2); Explodir(P, FLinearColor::Black, 1); Impacto(P, Vermelho, 1); Po(P, 1); Pedra(P, 4, 0.6f, 5); Labareda(P, 0.6f, V3::ZeroVector, 3); Relampago(P, P + D, FLinearColor::White); Raiao(P, P + D, FLinearColor::White, 0.1f, 0.3f); Negra(P, V3(0, 0, 1), 0.5f, 0.6f); Detritos(P, P, Vermelho, 0.6f, 3); PoRasteiro(P, Vermelho, 2, 0.6f); Brasas(P, Vermelho, 1, 12); Barreira(P, D, 1); Sugar(P, 1); QuebrarGelo(P); Gear(2, V3(P.X, P.Y, Chao(P)), D, 0.5f, 0.f); Cortes.Add({ P, V3::OneVector, 0.f, 2.f, 1.f, 0.f, false }); }
	Pacotes->Aquecer(FVector(P) * 100.0); Raio(P, D, 4, 0.3f, Relogio, Vermelho, 0.3f); Tiro(P, D, 0.2f, -2, 0, true, Vermelho, 0.1f); Bola(P, 0.5f); Aura(P, 1, Relogio, 1, V3::ZeroVector, Vermelho); AuraSolar(P, V3(0, 0, 0.8f), Relogio, 1, 1, V3::ZeroVector); Vibra(P, 1, 1, false, Vermelho, 0.1f);
}
