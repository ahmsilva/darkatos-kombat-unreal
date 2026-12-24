#include "DKEfeitos.h"
#include "DKArena.h"
#include "DKPonte.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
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
	constexpr int32 NR = 33, NG = 5, PG = 9, NT = NR + NG * PG; // pontos do relâmpago: caminho, galhos e pontos de cada galho
}

FDKPaleta::FDKPaleta(const FLinearColor& C)
{
	if (Escura(C)) { bPreto = true; Cor = V3(0.2f, 0.08f, 0.62f); Quente = V3(0.62f, 0.5f, 1.f); } // preta: miolo escuro com contorno lilás
	else if (C.R > 0.6f && C.B < 0.25f && C.G < 0.7f) { Cor = V3(1.f, FMath::Min(0.2f, C.G * 0.8f + 0.012f), 0.006f); Quente = V3(1.f, 0.34f + C.G * 0.5f, 0.1f + C.B * 0.3f); } // vermelho e laranja esquentam como fogo
	else { Cor = Tom(C) / FMath::Max3(C.R, C.G, C.B); Quente = FMath::Lerp(Cor, V3::OneVector, 0.55f); }
}

ADKEfeitos::ADKEfeitos()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Raiz");
	for (int32 i = 0; i < NLotes; i++) { UDKLote* L = CreateDefaultSubobject<UDKLote>(*FString::Printf(TEXT("Lote%d"), i)); L->SetupAttachment(RootComponent); Lotes.Add(L); }
	for (int32 i = 0; i < 4; i++) // quatro luzes emprestadas a cada quadro para as fontes mais fortes
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i));
		L->SetupAttachment(RootComponent); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(0.f); L->SetVisibility(false); L->SetIndirectLightingIntensity(0.f); L->SetSourceRadius(20.f); L->SetSpecularScale(0.2f);
		Lampadas.Add(L);
	}
	for (int32 i = 0; i < 3; i++)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Lascas%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false);
		Rochas.Add(C);
	}
}

void ADKEfeitos::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Nomes[NLotes] = { TEXT("M_Luz"), TEXT("M_Filme"), TEXT("M_Aura"), TEXT("M_Bola"), TEXT("M_Raio"), TEXT("M_Luz"), TEXT("M_Torto_Raio"), TEXT("M_Torto_Onda") };
	for (int32 i = 0; i < NLotes; i++) Lotes[i]->Usar(DK::Material(Nomes[i]), 4 + i);
	Lascas.SetNum(MaxLascas); UMaterialInterface* Rocha = DK::Material(TEXT("M_Lasca"));
	for (FLasca& L : Lascas) L.A = FRotator3f(Ale(0, 360), Ale(0, 360), 0);
	for (int32 i = 0; i < 3; i++)
	{
		UInstancedStaticMeshComponent* C = Rochas[i]; C->SetStaticMesh(DK::Forma(*FString::Printf(TEXT("SM_Lasca%d"), i + 1))); C->SetMaterial(0, Rocha); C->SetNumCustomDataFloats(3);
		TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)), MaxLascas / 3); C->AddInstances(T, false, true);
	}
}

/* ---------- peças soltas ---------- */
void ADKEfeitos::Brilho(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O)
{
	if (Pontos.Num() >= MaxPontos) return;
	const bool bPreto = Escura(Cor); // luz somada não escurece nada, então a energia preta cobre o fundo
	Pontos.Add({ P, Vel, Tom(Cor), Vida, Vida, bPreto ? Tam * 0.8f : Tam, O.G, O.Freio, O.Cresce, O.Alfa, FMath::FRand(), bPreto ? ETipo::Sombra : ETipo::Ponto });
}
void ADKEfeitos::Poeira(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O) { if (Pontos.Num() < MaxPontos) Pontos.Add({ P, Vel, Tom(Cor), Vida, Vida, Tam, O.G, O.Freio, O.Cresce, O.Alfa, FMath::FRand(), ETipo::Poeira }); }

void ADKEfeitos::Filme(EFilme Qual, const V3& P, const FLinearColor& Cor, const FFilmeOp& O)
{
	if (Filmes.Num() >= MaxFilmes) Filmes.RemoveAt(0);
	const FDKPaleta C(Cor); FFilme F; F.P = P; F.Vel = O.Vel; F.Tipo = Qual + (C.bPreto && Qual != Fumaca ? 10 : 0); F.bFixo = Qual <= Estouro; F.Cor = Qual == Fumaca ? Tom(Cor) : C.Cor; F.Quente = C.Quente;
	F.Vida = F.Max = O.Vida; F.Espera = O.Espera; F.Tam = O.Tam; F.Cresce = O.Cresce; F.Sobe = O.Sobe; F.Freio = O.Freio; F.Giro = Ale(0, UE_TWO_PI); F.Gira = O.Gira; F.Alfa = O.Alfa; F.Brilho = O.Brilho; F.Fase = FMath::FRand(); Filmes.Add(F);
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
	if (Fios.Num() >= 48) Fios.RemoveAt(0);
	FFio F; F.Pt.SetNumZeroed(NT); F.F.SetNumZeroed(NT); F.A = A; F.B = B; F.Cor = FDKPaleta(Cor); F.Larg = Larg; F.Dura = Dura; F.Torto = Torto; Fios.Add(MoveTemp(F));
}
void ADKEfeitos::Corte(const V3& P, const FLinearColor& Cor, float Ang, float Tam, float Dura) { if (Cortes.Num() >= 10) Cortes.RemoveAt(0); Cortes.Add({ P, Tom(Escura(Cor) ? FLinearColor(FDKPaleta(Cor).Cor) : Cor), Ang, Tam, Dura, 0.f, Escura(Cor) }); }
void ADKEfeitos::Faiscas(const V3& P, const FLinearColor& Cor, float Raio, int32 N, float Larg) { for (int32 i = 0; i < N; i++) Relampago(P + Solto() * Raio * 0.4f, P + Solto() * Raio, Cor, Larg, 0.1f, 0.16f); }
void ADKEfeitos::Onda(const V3& P, const FLinearColor& Cor, float Raio, float Dura) { if (Ondas.Num() >= 18) Ondas.RemoveAt(0); Ondas.Add({ P, FDKPaleta(Cor).Cor, Raio, Dura, 0.f, FMath::FRand(), FMath::Min3(Cor.R, Cor.G, Cor.B) > 0.55f }); }

void ADKEfeitos::Impacto(const V3& P, const FLinearColor& Cor, float Forca)
{
	const FDKPaleta C(Cor); FFagulhaOp O; O.Vida = 0.45f + Forca * 0.15f; Chuva(P, Cor, FMath::CeilToInt32(8 + Forca * 18), 6 + Forca * 12, O);
	FPontoOp Q; Q.Freio = 4; for (int32 i = 0; i < 4 + Forca * 6; i++) Brilho(P, Solto().GetSafeNormal() * Ale(2, 6 + Forca * 6), Cor, Ale(0.08f, 0.2f + Forca * 0.08f), Ale(0.12f, 0.35f), Q);
	if (!C.bPreto) Brilho(P, V3::ZeroVector, FLinearColor(C.Quente), 1 + Forca * 1.2f, 0.08f);
	FFilmeOp F; F.Tam = 0.7f + Forca * 1.1f; F.Vida = 0.16f + Forca * 0.06f; F.Cresce = 1.7f; F.Brilho = 0.8f; Filme(Fogo, P, Cor, F);
	if (Forca > 0.6f) Onda(P, Cor, 0.9f + Forca * 1.4f, 0.2f);
	Pisca(P, Cor, 10 + Forca * 24, 18, 0.18f);
}

void ADKEfeitos::Explodir(const V3& P, FLinearColor Cor, float R)
{
	if (FMath::Min3(Cor.R, Cor.G, Cor.B) > 0.45f) Cor = Hex("#ff9a4a"); // branca ou quase: arde como fogo comum
	const FDKPaleta C(Cor); const float Vida = 1.25f + R * 0.09f;
	Onda(P, Cor, R * 2.3f, 0.4f + R * 0.035f); if (!C.bPreto) Brilho(P, V3::ZeroVector, FLinearColor(C.Quente), R * 1.15f, 0.08f);
	Pisca(P + V3(0, 0, R * 0.7f), Cor, 40 + R * 26, 14 + R * 8, 0.7f + R * 0.05f); // no alto, para não queimar um ponto só do chão
	// a bola de fogo principal e estouros menores em volta, um pouco atrasados
	FFilmeOp F; F.Tam = R * 3; F.Cresce = 1.25f; F.Vida = Vida; F.Vel = V3(0, 0, R * 0.12f); F.Gira = Ale(-0.15f, 0.15f); F.Brilho = 1.15f; Filme(Explosao, P, Cor, F);
	for (int32 i = 0; i < FMath::Min(5.f, 2 + R * 0.35f); i++)
	{
		const V3 D = V3(Ale(-1, 1), Ale(-1, 1), Ale(-0.15f, 0.9f)).GetSafeNormal(); FFilmeOp E; E.Tam = R * Ale(1.1f, 1.9f); E.Cresce = 1.3f; E.Vida = Vida * Ale(0.65f, 0.95f); E.Espera = Ale(0.02f, 0.05f + R * 0.02f); E.Vel = D * R * 0.55f; E.Freio = 1.6f; E.Gira = Ale(-0.3f, 0.3f);
		Filme(Estouro, P + D * R * Ale(0.45f, 0.8f), Cor, E);
	}
	FFagulhaOp O; O.Vida = 0.9f + R * 0.06f; O.Larg = 0.014f + R * 0.004f; O.Brilho = 12; Chuva(P, Cor, FMath::CeilToInt32(24 + R * 9), 9 + R * 3.2f, O);
	FPontoOp Q; Q.Freio = 0.6f; for (int32 i = 0; i < 6 + R * 3; i++) Brilho(P + V3(Ale(-R, R) * 0.6f, Ale(-R, R) * 0.6f, Ale(0, R)), V3(Ale(-1, 1), Ale(-1, 1), Ale(0.6f, 2.6f)), C.bPreto ? Cor : FLinearColor(C.Cor), Ale(0.05f, 0.13f), Ale(0.7f, 1.8f), Q); // brasas que sobem
	if (P.Z < R) Po(P, R * 0.9f);
}

void ADKEfeitos::Po(const V3& P, float F)
{
	static const FLinearColor Cor = Hex("#b0906b"); FPontoOp O; O.Freio = 3; O.Cresce = 1.4f; O.Alfa = 0.55f;
	for (int32 i = 0; i < 5 + F * 5; i++) { const float A = Ale(0, UE_TWO_PI), V = Ale(1.5f, 4 + F * 2.6f), S = FMath::Sin(A), C = FMath::Cos(A); Poeira(V3(P.X + C * 0.3f, P.Y + S * 0.3f, 0.25f), V3(C * V, S * V, Ale(0.3f, 1.1f + F * 0.6f)), Cor, Ale(0.45f, 0.75f + F * 0.28f), Ale(0.6f, 1.1f + F * 0.12f), O); }
}

void ADKEfeitos::Pedra(const V3& P, int32 N, float Esp, float Forca) // muitas pequenas, poucas grandes
{
	for (int32 i = 0; i < N * 1.5f; i++)
	{
		VezLasca = (VezLasca + 1) % MaxLascas; FLasca& D = Lascas[VezLasca]; D.P = V3(P.X + Ale(-Esp, Esp), P.Y + Ale(-Esp, Esp), FMath::Max(0.3f, P.Z + Ale(-Esp, Esp)));
		D.E = 0.07f + (0.2f + Esp * 0.24f) * FMath::Pow(FMath::FRand(), 2.6f); D.Vel = V3(Ale(-1, 1), Ale(-1, 1), Ale(0.3f, 1.3f)) * Forca * (1.15f - FMath::Min(0.5f, D.E * 0.5f));
		D.R = FRotator3f(Ale(-515, 515), Ale(-515, 515), Ale(-286, 286)); D.F = V3(Ale(0.8f, 1.35f), Ale(0.75f, 1.15f), Ale(0.6f, 1.f)); D.Vida = Ale(2.6f, 5.5f); D.bRastro = D.E > 0.35f && Sorte(0.5f);
		const float Dados[3] = { D.E, static_cast<float>(VezLasca), 0.f }; Rochas[VezLasca % 3]->SetCustomData(VezLasca / 3, MakeArrayView(Dados, 3), false);
	}
}

void ADKEfeitos::Labareda(const V3& P, float Raio, const V3& Vel, int32 N)
{
	for (int32 i = 0; i < N; i++)
	{
		const V3 Onde = P + Solto().GetSafeNormal() * Raio * Ale(0.2f, 0.8f), V = V3(Ale(-1, 1), Ale(-1, 1), Ale(0.6f, 2.6f)) + Vel * 0.1f;
		FFilmeOp F; F.Vel = V; F.Tam = Raio * Ale(1.5f, 2.5f); F.Cresce = 1.5f; F.Vida = Ale(0.2f, 0.42f); F.Sobe = 5; F.Gira = Ale(-2, 2); F.Brilho = Ale(0.3f, 0.6f); Filme(Fogo, Onde, CorFogo(), F);
		if (Sorte(0.3f)) { FFagulhaOp O; O.Vida = Ale(0.3f, 0.8f); O.G = 4; Fagulha(Onde, V * 1.6f + V3(Ale(-3, 3), Ale(-3, 3), Ale(0, 4)), CorFogo(), O); }
	}
	static const FLinearColor Escuro = Hex("#2a2522");
	if (Sorte(0.12f * N)) { FFilmeOp F; F.Tam = Raio * 1.8f; F.Cresce = 2.4f; F.Vida = Ale(0.6f, 1.1f); F.Sobe = 2; F.Alfa = 0.4f; Filme(Fumaca, P + V3(0, 0, Raio * 0.6f), Escuro, F); }
}

void ADKEfeitos::Emanar(const V3& Pes, const FLinearColor& Cor, float F)
{
	static const FLinearColor Terra = Hex("#a98d6c"); const float G = Ale(0, UE_TWO_PI), S = FMath::Sin(G), C = FMath::Cos(G), R = 0.4f + FMath::FRand() * 0.9f;
	if (Sorte(F)) { FFagulhaOp O; O.Vida = Ale(0.3f, 0.8f); O.G = -3; O.Larg = Ale(0.012f, 0.026f); O.Brilho = 6; Fagulha(Pes + V3(C * R, S * R, FMath::FRand() * 0.8f), V3(-C * 0.7f, -S * 0.7f, 4 + FMath::FRand() * 7 * F), Cor, O); }
	if (Sorte(F * 0.16f)) Faiscas(Pes + V3(0, 0, 1.08f), Cor, 1, 1, 0.013f);
	if (Pes.Z < 0.05f && Sorte(F * 0.3f)) { FFilmeOp O; O.Vel = V3(C * 4, S * 4, 0.8f); O.Tam = 0.9f; O.Cresce = 2.4f; O.Vida = 0.7f; O.Freio = 2; O.Alfa = 0.4f; Filme(Fumaca, V3(Pes.X + C * 1.2f, Pes.Y + S * 1.2f, 0.35f), Terra, O); }
}

void ADKEfeitos::Pisca(const V3& P, const FLinearColor& Cor, float Forca, float Alcance, float Dura) { if (Rapidas.Num() >= 24) Rapidas.RemoveAt(0); Rapidas.Add({ P, FDKPaleta(Cor).Quente, Forca, Alcance, Dura }); }

/* ---------- o que as regras pedem ---------- */
void ADKEfeitos::Soltar(dk::Fx Qual, const FVector& Lugar, const FVector& LugarAte, const FLinearColor& Cor, float Tam, float Outro)
{
	const V3 P = Metros(Lugar), Ate = Metros(LugarAte);
	switch (Qual)
	{
	case dk::Fx::Impacto: Impacto(P, Cor, Tam); break;
	case dk::Fx::Onda: Onda(P, Cor, Tam, FMath::Max(Outro, 0.05f)); break;
	case dk::Fx::Explosao: Explodir(P, Cor, Tam); break;
	case dk::Fx::Po: Po(P, Tam); break;
	case dk::Fx::Pedra: Pedra(P, FMath::RoundToInt32(Outro), Tam, 9); break;
	case dk::Fx::Quebrar: // Lugar = meio da pedra, Tam = raio, Outro = altura
	{
		static const FLinearColor Claro = Hex("#a98663"), Escuro = Hex("#8d6b4d");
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
	case dk::Fx::OlhosGolpe: { const V3 D = Ate - P, Lado = V3(-D.Y, D.X, 0).GetSafeNormal() * 0.031f; for (const float S : { 1.f, -1.f }) Relampago(P + Lado * S, Ate, Cor, 0.09f, 0.2f, 0.f); break; }
	case dk::Fx::FogoGolpe: if (Tam > 2.f) { Explodir(P, CorFogoClaro(), Tam); Labareda(P, 1.3f, V3::ZeroVector, 18); } else Labareda(P, Tam, V3::ZeroVector, 18); break;
	case dk::Fx::GeloQuebra: { static const FLinearColor A = Hex("#d8f7ff"), B = Hex("#8fd4f2"); FPontoOp O; O.G = 18; for (int32 i = 0; i < 40; i++) Poeira(P, V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(-0.2f, 0.8f)) * 14, i % 2 ? A : B, Ale(0.12f, 0.26f), Ale(0.5f, 0.9f), O); break; }
	case dk::Fx::Marca: if (Arena) { static const FLinearColor Terra = Hex("#6e4a2c"), Queimado = Hex("#2a1a12"); Arena->Marcar(Lugar, Tam, FMath::IsNearlyEqual(Tam, 2.4f, 0.01f) ? Queimado : Terra); } break;
	case dk::Fx::Emana: Emanar(P, Cor, Tam); break;
	case dk::Fx::Clarao: Clarao = FMath::Max(Clarao, Tam); break;
	default: break;
	}
}

/* ---------- só neste quadro ---------- */
void ADKEfeitos::Tiro(const V3& P, const V3& Dir, float R, float De, float Ate, bool bCometa, const FLinearColor& Cor, float Sorteio)
{
	const FDKPaleta C(Cor); FDKPeca X; X.Tipo = ETipo::Raio; X.P = P * 100.f; X.Q = Dir.GetSafeNormal(1e-6f, V3(1, 0, 0)); X.Cor = C.Cor; X.Quente = C.Quente;
	const float N[7] = { Relogio, R, De, Ate, 1.f, static_cast<float>(4 + C.bPreto + bCometa * 2), Sorteio }; FMemory::Memcpy(X.N, N, sizeof(N)); Raios.Add(X);
}
void ADKEfeitos::Raio(const V3& P, const V3& Dir, float Comp, float Larg, float T, const FLinearColor& Cor, float Sorteio, float Forca)
{
	const FDKPaleta C(Cor); const bool bTem = Comp > 0.1f; FDKPeca X; X.Tipo = ETipo::Raio; X.P = P * 100.f; X.Q = Dir.GetSafeNormal(1e-6f, V3(1, 0, 0)); X.Cor = C.Cor; X.Quente = C.Quente;
	const float N[7] = { T, Larg * (1 + FMath::Sin(T * 60) * 0.05f) * (bTem ? 1.f : 1.1f), 0.f, bTem ? Comp : 0.f, 1.f, static_cast<float>(C.bPreto), Sorteio }; FMemory::Memcpy(X.N, N, sizeof(N)); Raios.Add(X); Tortos.Add(X); // comprimento zero = só a esfera de energia
	if (Forca != 0.f) Luz(P + X.Q * FMath::Min(Comp * 0.5f, 5.f), C.Quente, Forca > 0 ? Forca : (C.bPreto ? 14 : 42) * Larg, 45);
}
void ADKEfeitos::Bola(const V3& P, float R) { const FDKPaleta C(CorFogo()); FDKPeca X; X.Tipo = ETipo::Bola; X.P = P * 100.f; X.Tam = R * 100.f; X.Cor = C.Cor; X.Quente = C.Quente; X.N[0] = Relogio; Bolas.Add(X); }
void ADKEfeitos::Aura(const V3& Pes, float Escala, float T, float Acende, const V3& Puxa, const FLinearColor& Cor)
{
	const FDKPaleta C(Cor); FDKPeca X; X.Tipo = ETipo::Aura; X.P = Pes * 100.f; X.Q = Puxa; X.Tam = Escala; X.Cor = C.Cor; X.Quente = C.Quente; X.N[0] = T; X.N[1] = Acende; X.N[2] = C.bPreto; Auras.Add(X);
	Luz(Pes + V3(0, 0, 1), C.bPreto ? C.Cor : C.Quente, Acende * (C.bPreto ? 4 : 9) * (0.85f + 0.15f * FMath::Sin(T * 31)), 16);
}
void ADKEfeitos::Ponto(const V3& P, const FLinearColor& Cor, float Tam) { FDKPeca X; X.Tipo = Escura(Cor) ? ETipo::Sombra : ETipo::Ponto; X.P = P * 100.f; X.Cor = Tom(Cor); X.Tam = Tam * (Escura(Cor) ? 80.f : 100.f); X.N[0] = 1; Agora.Add(X); }
void ADKEfeitos::Luz(const V3& P, const V3& Cor, float Forca, float Alcance) { Fixas.Add({ P, Cor, Forca, Alcance, 1.f }); }

void ADKEfeitos::Tiros(const dk::Partida& P, float Dt)
{
	const float Passos = Dt * 60.f;
	if (P.choque.ativo && Passos > 0 && P.a.raio && P.b.raio) { dk::V M = P.a.raio->orig; M.rumo(P.b.raio->orig, P.choque.pos); Brilho(Metros(DK::Lugar(M)), V3::ZeroVector, FLinearColor::White, 5, 0.08f); }
	for (const dk::Projetil& T : P.projeteis)
	{
		dk::V Lugar = T.antes; Lugar.rumo(T.pos, P.entre); const V3 Onde = Metros(DK::Lugar(Lugar)), Vel(DK::Dir(T.vel)); const FLinearColor Cor = T.fogo ? CorFogo() : DK::Cor(T.de->cfg.corRaio); const float Bo = T.bola, Sorteio = FMath::Frac(T.obj * 0.618034);
		if (T.fogo) { const float R = Bo ? 0.3f + Bo * 0.5f : 0.24f; Bola(Onde, R); if (Passos > 0) { const float N = (Bo ? 3 : 1) * Passos; Labareda(Onde, R, Vel, FMath::FloorToInt32(N) + Sorte(FMath::Frac(N))); } }
		else if (T.laser) { const V3 Lado = V3(-Vel.Y, Vel.X, 0).GetSafeNormal(1e-6f, V3(1, 0, 0)) * 0.055f; for (const float S : { 1.f, -1.f }) Tiro(Onde + Lado * S, Vel, 0.036f, -1.1f, 1.1f, false, Cor, Sorteio); } // dois riscos paralelos, um de cada olho
		else Tiro(Onde, Vel, Bo ? 0.3f + Bo * 0.35f : 0.16f, Bo ? -3.4f - Bo * 2 : -2.4f, 0.f, true, Cor, Sorteio);
		if (!T.fogo && Sorte(0.5f * Passos)) { FFagulhaOp O; O.Vida = 0.35f; O.Larg = 0.012f; O.G = 6; Fagulha(Onde, Vel * 0.25f + V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(-0.3f, 0.7f)) * 5, Cor, O); }
		if (!T.laser) Luz(Onde, FDKPaleta(Cor).Quente, 9 + Bo * 22, 16);
		if (T.t < 0.05 && Passos > 0) Ponto(Onde, Cor, 1.2f);
	}
}

/* ---------- quadro a quadro ---------- */
void ADKEfeitos::AndaLascas(float Dt)
{
	static const FLinearColor Claro = Hex("#a98663"), Rasto = Hex("#b39372"); bool bHa = false; TArray<FTransform> T[3]; for (auto& X : T) X.Reserve(MaxLascas / 3);
	for (int32 i = 0; i < MaxLascas; i++)
	{
		FLasca& D = Lascas[i];
		if (D.Vida > 0)
		{
			bHa = true; D.Vida -= Dt; const float Chao = D.E * D.F.Z * 0.55f; D.Vel.Z -= 26 * Dt; D.P += D.Vel * Dt; D.A += D.R * Dt;
			if (D.P.Z < Chao && D.Vel.Z < 0)
			{
				if (D.Vel.Z < -7 && D.E > 0.3f) { FPontoOp O; O.Cresce = 1; O.Alfa = 0.55f; O.Freio = 2; Poeira(V3(D.P.X, D.P.Y, 0.2f), V3(Ale(-1, 1), Ale(-1, 1), 1), Claro, D.E * 2.4f, 0.9f, O); }
				D.P.Z = Chao; D.Vel.Z *= -0.3f; if (D.Vel.Z < 0.8f) D.Vel.Z = 0; const float K = FMath::Exp(-Dt * 60 * 0.35f); D.Vel.X *= K; D.Vel.Y *= K; D.R *= K;
			}
			if (D.bRastro && D.Vel.SizeSquared() > 40 && Sorte(0.35f * Dt * 60)) { FPontoOp O; O.Cresce = 1; O.Alfa = 0.4f; Poeira(D.P, V3::ZeroVector, Rasto, D.E * 1.5f, 0.6f, O); }
		}
		V3 P = D.P; if (D.Vida < 0.5f) P.Z -= (0.5f - FMath::Max(0.f, D.Vida)) * D.E * 2.4f; // some afundando, sem encolher no ar
		T[i % 3].Emplace(FQuat(FQuat4f(D.A)), FVector(P) * 100.0, FVector(D.F) * (D.Vida > 0 ? D.E : 0.0001f));
	}
	if (!bHa && !bHaLascas) return;
	for (int32 i = 0; i < 3; i++) { if (bHa != bHaLascas) Rochas[i]->SetVisibility(bHa); Rochas[i]->BatchUpdateInstancesTransforms(0, T[i], true, true, true); }
	bHaLascas = bHa;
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

void ADKEfeitos::Atualizar(float Dt)
{
	Relogio += Dt; AndaLascas(Dt); Clareia(Dt);
	TArray<FDKPeca> F, L, TO; F.Reserve(Filmes.Num() + 256); L = MoveTemp(Agora); Agora.Reset();
	for (int32 i = Pontos.Num() - 1; i >= 0; i--)
	{
		FPonto& P = Pontos[i]; P.Vida -= Dt; if (P.Vida <= 0) { Pontos.RemoveAtSwap(i); continue; }
		P.Vel.Z -= P.G * Dt; if (P.Freio > 0) P.Vel *= FMath::Exp(-P.Freio * Dt); P.P += P.Vel * Dt; if (P.G > 0 && P.P.Z < 0.05f) P.P.Z = 0.05f;
		const float K = P.Vida / P.Max; FDKPeca X; X.Tipo = P.Tipo; X.P = P.P * 100.f; X.Cor = P.Cor; X.Tam = P.Tam * (1 + P.Cresce * (1 - K)) * (P.Cresce > 0 ? 1.f : 0.35f + 0.65f * K) * 100.f; X.N[0] = P.Alfa * FMath::Min(1.f, K * 2); X.N[1] = P.Sorteio;
		(P.Tipo == ETipo::Poeira ? F : L).Add(X);
	}
	for (int32 i = Filmes.Num() - 1; i >= 0; i--)
	{
		FFilme& P = Filmes[i]; if (P.Espera > 0) { P.Espera -= Dt; continue; }
		P.Vida -= Dt; if (P.Vida <= 0) { Filmes.RemoveAt(i); continue; }
		P.Vel.Z += P.Sobe * Dt; if (P.Freio > 0) P.Vel *= FMath::Exp(-P.Freio * Dt); P.P += P.Vel * Dt; P.Giro += P.Gira * Dt;
		const float K = 1 - P.Vida / P.Max, E = 1 - FMath::Square(1 - K), Some = P.bFixo ? 1.f : FMath::Min(1.f, K * 9) * FMath::Min(1.f, (1 - K) * 4);
		FDKPeca X; X.Tipo = ETipo::Filme; X.P = P.P * 100.f; X.Cor = P.Cor; X.Quente = P.Quente; X.Tam = P.Tam * (1 + (P.Cresce - 1) * E) * 100.f;
		const float N[6] = { P.bFixo ? FMath::Pow(K, 0.95f) : P.Fase + K * 0.5f * P.Max, P.Giro, P.Alfa * Some, static_cast<float>(P.Tipo), P.Brilho, K }; FMemory::Memcpy(X.N, N, sizeof(N)); F.Add(X);
	}
	for (int32 i = Fagulhas.Num() - 1; i >= 0; i--)
	{
		FFagulha& P = Fagulhas[i]; P.Vida -= Dt; if (P.Vida <= 0) { Fagulhas.RemoveAtSwap(i); continue; }
		P.Vel.Z -= P.G * Dt; P.Vel *= FMath::Exp(-0.9f * Dt); P.P += P.Vel * Dt; if (P.G > 0 && P.P.Z < 0.03f && P.Vel.Z < 0) { P.P.Z = 0.03f; P.Vel.Z *= -0.38f; P.Vel.X *= 0.6f; P.Vel.Y *= 0.6f; }
		const float K = P.Vida / P.Max; FDKPeca X; X.Tipo = ETipo::Fagulha; X.P = P.P * 100.f; X.Q = P.Vel * 100.f; X.Tam = P.Larg * 100.f; X.Cor = FMath::Lerp(P.Cor, P.Quente, K * K); X.N[0] = P.Brilho * FMath::Min(1.f, K * 1.6f); L.Add(X);
	}
	for (int32 i = Cortes.Num() - 1; i >= 0; i--)
	{
		FCorte& C = Cortes[i]; C.T += Dt / C.Dura; if (C.T >= 1) { Cortes.RemoveAt(i); continue; }
		const float E = 1 - FMath::Pow(1 - C.T, 4.f), Fim = 1 - C.T;
		for (int32 k = 0; k < 2; k++) { FDKPeca X; X.Tipo = ETipo::Corte; X.P = C.P * 100.f; X.Cor = k ? V3::OneVector : C.Cor; const float N[5] = { C.Ang, C.Tam * (0.35f + 0.65f * E) * (k ? 92.f : 100.f), C.Tam * (k ? 0.55f : 1.5f) * Fim * 4.5f, FMath::Min(1.f, Fim * 1.6f) * (k ? 1.f : 0.8f), k ? (C.bPreto ? 1.f : 6.f) : 3.f }; FMemory::Memcpy(X.N, N, sizeof(N)); L.Add(X); }
	}
	for (int32 i = Ondas.Num() - 1; i >= 0; i--)
	{
		FOnda& O = Ondas[i]; O.T += Dt / O.Dura; if (O.T >= 1) { Ondas.RemoveAt(i); continue; }
		FDKPeca X; X.Tipo = ETipo::Onda; X.P = O.P * 100.f; X.Cor = O.Cor; X.Tam = O.R * (0.08f + 0.92f * (1 - FMath::Pow(1 - O.T, 3.f))) * 100.f; X.N[0] = 1 - O.T; X.N[1] = O.T; X.N[2] = O.Sorteio; X.N[3] = O.bBranca; L.Add(X); X.N[4] = 1; TO.Add(X);
	}
	TArray<FDKFio> R;
	for (int32 i = Fios.Num() - 1; i >= 0; i--)
	{
		FFio& X = Fios[i]; if (X.T >= X.Dura) { Fios.RemoveAt(i); continue; } TArray<V3>& P = X.Pt;
		if ((X.Muda -= Dt) <= 0) // o caminho quebra ao meio várias vezes, como um relâmpago de verdade, e solta galhos que morrem no ar
		{
			auto Quebra = [&P](int32 De, int32 N, float Amp) { for (int32 k = N; k > 1; k >>= 1, Amp *= 0.56f) for (int32 q = De; q < De + N; q += k) P[q + k / 2] = (P[q] + P[q + k]) * 0.5f + Solto() * Amp; };
			X.Muda = 0.045f; X.Pisca = Ale(0.6f, 1); const float Comp = V3::Dist(X.A, X.B), Amp = Comp * X.Torto * 1.25f; P[0] = X.A; P[NR - 1] = X.B; Quebra(0, NR - 1, Amp);
			for (int32 g = 0; g < NG; g++) { const int32 k = NR + g * PG, o = 3 + FMath::RandHelper(NR - 9); P[k] = P[o]; P[k + PG - 1] = P[o] + (P[o + 3] - P[o]).GetSafeNormal() * Comp * Ale(0.06f, 0.2f) + Solto() * FMath::Min(Comp * 0.1f, Amp * 2.5f); Quebra(k, PG - 1, Amp * 0.3f); }
			for (int32 k = 0; k < NT; k++) X.F[k] = k < NR ? 1.f : X.Torto > 0 ? 0.6f * (1 - ((k - NR) % PG) / float(PG - 1)) : 0.f;
		}
		FDKFio Y; Y.P.Reserve(NT); for (const V3& Q : P) Y.P.Add(Q * 100.f); Y.F = X.F; Y.Cor = X.Cor.Cor; Y.Quente = X.Cor.Quente; Y.bPreto = X.Cor.bPreto; Y.Larg = X.Larg * 100.f; Y.Alfa = (1 - FMath::Square(X.T / X.Dura)) * X.Pisca; X.T += Dt; R.Add(MoveTemp(Y));
	}
	TArray<FDKPeca> S; for (int32 i = L.Num() - 1; i >= 0; i--) if (L[i].Tipo == ETipo::Sombra) { S.Add(L[i]); L.RemoveAtSwap(i); } // a energia preta fica atrás da aura e dos raios
	Lotes[LSombra]->Mandar(MoveTemp(S)); Lotes[LFilme]->Mandar(MoveTemp(F)); Lotes[LAura]->Mandar(MoveTemp(Auras)); Lotes[LBola]->Mandar(MoveTemp(Bolas)); Lotes[LRaio]->Mandar(MoveTemp(Raios)); Lotes[LLuz]->Mandar(MoveTemp(L), MoveTemp(R)); Lotes[LTortoRaio]->Mandar(MoveTemp(Tortos)); Lotes[LTortoOnda]->Mandar(MoveTemp(TO));
	Auras.Reset(); Bolas.Reset(); Raios.Reset(); Tortos.Reset();
}

void ADKEfeitos::Limpar()
{
	Pontos.Reset(); Filmes.Reset(); Fagulhas.Reset(); Fios.Reset(); Ondas.Reset(); Cortes.Reset(); Rapidas.Reset(); Fixas.Reset(); Agora.Reset(); Raios.Reset(); Tortos.Reset(); Auras.Reset(); Bolas.Reset();
	for (FLasca& D : Lascas) D.Vida = 0; Clarao = 0.f;
}

void ADKEfeitos::Aquecer(const FVector& Olho, const FVector& Frente)
{
	const V3 P = Metros(Olho + Frente * 600.0), D(1, 0, 0); const FLinearColor Vermelho(1, 0.02f, 0.01f);
	if (Filmes.IsEmpty()) { Explodir(P, Vermelho, 2); Explodir(P, FLinearColor::Black, 1); Impacto(P, Vermelho, 1); Po(P, 1); Pedra(P, 4, 0.6f, 5); Labareda(P, 0.6f, V3::ZeroVector, 3); Relampago(P, P + D, FLinearColor::White); Cortes.Add({ P, V3::OneVector, 0.f, 2.f, 1.f, 0.f, false }); }
	Raio(P, D, 4, 0.3f, Relogio, Vermelho, 0.3f); Tiro(P, D, 0.2f, -2, 0, true, Vermelho, 0.1f); Bola(P, 0.5f); Aura(P, 1, Relogio, 1, V3::ZeroVector, Vermelho);
}
