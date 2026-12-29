#include "DKDestrocos.h"
#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	using V3 = FVector3f;
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	V3 Solto() { return V3(Ale(-1, 1), Ale(-1, 1), Ale(-1, 1)); }
	/** quanto cada qualidade aguenta: blocos no chão ao mesmo tempo, rombos nos prédios e quantos blocos saem de cada pancada */
	struct FTeto { int32 Blocos, Rombos; float Solta; };
	const FTeto& Teto() { static const FTeto T[] = { { 36, 5, 0.35f }, { 84, 8, 0.65f }, { 138, 12, 1.f }, { 192, 12, 1.35f } }; const int32 Q = DKQualidade::Atual(); return T[FMath::Clamp(DKQualidade::Leve() ? FMath::Min(Q, 1) : Q, 0, 3)]; }
	const V3 Meias[] = { V3(1.11f, 0.58f, 0.39f), V3(1.05f, 0.80f, 0.54f), V3(0.70f, 1.02f, 0.32f) }; // metade do tamanho de SM_Bloco1 a 3
	const FLinearColor& Po() { static const FLinearColor C = DK::Cor("#9c978e"); return C; } // concreto moído
	constexpr float Peso = 17.f;
	float Parede(const V3& P) { const dk::Dados* D = DK::Dados(); return D ? float(D->muro.em(P.X, P.Y)) : 99.f; }
	V3 Sai(const V3& P) { const dk::Dados* D = DK::Dados(); if (!D) return V3(1, 0, 0); const dk::V N = D->muro.sai(P.X, P.Y); return V3(N.x, N.z, 0); }
}

ADKDestrocos::ADKDestrocos()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	for (int32 i = 0; i < 3; i++)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Entulho%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false); Formas.Add(C);
	}
}

void ADKDestrocos::BeginPlay()
{
	Super::BeginPlay(); UMaterialInterface* M = DK::Material(TEXT("M_Lasca_Praca")); Faltando += !M; Blocos.SetNum(MaxBlocos);
	for (int32 i = 0; i < 3; i++)
	{
		UStaticMesh* F = DK::Forma(*FString::Printf(TEXT("SM_Bloco%d"), i + 1)); Faltando += !F; Formas[i]->SetStaticMesh(F); Formas[i]->SetMaterial(0, M); Formas[i]->SetNumCustomDataFloats(6); // tamanho, sorteio, de que é feito, calor
		TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)), MaxBlocos / 3); Formas[i]->AddInstances(T, false, true);
	}
}

/** um bloco novo no lugar do mais antigo; Tipo: 0 concreto, 1 asfalto, 2 tijolo */
int32 ADKDestrocos::Novo(const V3& P, float E, int32 Tipo, float Calor)
{
	const int32 Max = Teto().Blocos; int32 i = Vez % Max; for (int32 k = 0; k < Max; k++) if (!Blocos[(Vez + k) % Max].bVivo) { i = (Vez + k) % Max; break; } Vez = (i + 1) % Max;
	FBloco& B = Blocos[i]; B = FBloco(); B.P = P; B.E = E; B.F = V3(Ale(0.8f, 1.2f), Ale(0.8f, 1.2f), Ale(0.8f, 1.25f)); B.Q = FRotator3f(Ale(0, 360), Ale(0, 360), Ale(0, 360)).Quaternion(); B.bVivo = B.bMudou = true;
	const float N[6] = { E, float(i), float(Tipo), 4.f * Calor, 0.9f * Calor, 0.12f * Calor }; Formas[i % 3]->SetCustomData(i / 3, MakeArrayView(N, 6), true); return i;
}

void ADKDestrocos::Fachada(const V3& Onde, const V3& Fora, float Raio, float Calor)
{
	if (!Arena || !Arena->NaPraca() || !Efeitos) return; V3 N = V3(Fora.X, Fora.Y, 0).GetSafeNormal(1e-4f, V3(1, 0, 0)); const FTeto& Lim = Teto();
	V3 P = Onde; if (const float D = Parede(P); D < 3.f) P -= N * D; P.Z = FMath::Max(P.Z, 0.6f); const V3 Boca = P + N * 0.5f;
	const float Forte = FMath::Min(1.f, Folego); Folego = FMath::Max(0.12f, Folego - 0.45f); // raio seguido: cada quadro solta menos que o primeiro
	/* o rombo: cresce o que já estava ali ou abre outro */
	if (Raio >= 0.5f)
	{
		FRombo* A = nullptr; for (FRombo& Q : Rombos) if (V3::Dist(Q.P, P) < Q.R + Raio * 0.35f) { A = &Q; break; }
		if (A) { const float Era = A->R; A->R = FMath::Min(3.6f, FMath::Sqrt(Era * Era + Raio * Raio * 0.22f)); A->P = FMath::Lerp(A->P, P, FMath::Min(0.35f, Raio / (Era + Raio) * 0.5f)); }
		else { if (Rombos.Num() >= Lim.Rombos) Rombos.RemoveAt(0); FRombo& Q = Rombos.AddDefaulted_GetRef(); Q.P = P; Q.Fora = N; Q.R = Raio; A = &Q; }
		A->Calor = FMath::Max(A->Calor, Calor); A->Cai = FMath::Max(A->Cai, 0.8f + Raio * 0.7f); A->Idade = 0.f; PorRombos();
	}
	/* o que sai voando: blocos, cacos, vidro e pó */
	const int32 Quantos = FMath::CeilToInt32((1.5f + Raio * Raio * 2.4f) * Lim.Solta * Forte); const V3 Lado(-N.Y, N.X, 0);
	for (int32 i = 0; i < Quantos; i++)
	{
		const float E = FMath::Min(0.75f, 0.10f + Raio * 0.20f * FMath::Pow(FMath::FRand(), 1.6f)); FBloco& B = Blocos[Novo(P + N * (0.35f + E) + (Lado * Ale(-1, 1) + V3(0, 0, Ale(-0.8f, 1))) * Raio * 0.65f, E, FMath::FRand() < 0.3f ? 2 : 0, Calor * Ale(0.f, 0.8f))]; B.P.Z = FMath::Max(B.P.Z, E);
		B.V = N * Ale(1.5f, 5.f + Raio * 2.2f) + Lado * Ale(-3, 3) + V3(0, 0, Ale(-0.5f, 4.5f)); B.W = Solto() * (5.f / (0.4f + E * 2)); B.Rastro = E > 0.28f ? 0.9f : 0.f;
	}
	Efeitos->Pedra(Boca, FMath::CeilToInt32((5 + 7 * Raio) * Lim.Solta * Forte), Raio * 0.45f, 4.5f + Raio * 1.5f, V3(4, 0.9f, 0.12f) * Calor * 0.7f);
	const int32 Vidros = FMath::RoundToInt32((4 + 9 * Raio) * Lim.Solta * Forte); for (int32 i = 0; i < Vidros; i++) Efeitos->Caco(Boca + (Lado * Ale(-1, 1) + V3(0, 0, Ale(-0.6f, 1))) * Raio, N * Ale(2, 7) + Solto() * 2.5f, Ale(0.03f, 0.09f), Ale(2.5f, 5.f));
	const int32 Nuvens = FMath::CeilToInt32((1.5f + Raio * 1.6f) * FMath::Min(1.f, Lim.Solta) * Forte);
	for (int32 i = 0; i < Nuvens; i++) // o pó sai em jato, freia e desce pela parede
	{
		ADKEfeitos::FFilmeOp O; O.Tam = Raio * Ale(0.9f, 1.5f) + 0.4f; O.Cresce = 2.3f; O.Vida = Ale(1.8f, 3.4f); O.Freio = 1.5f; O.Sobe = -0.5f; O.Alfa = 0.72f; O.Gira = Ale(-0.2f, 0.2f); O.Espera = i * 0.03f; O.Vel = N * Ale(2, 5) + Lado * Ale(-1.6f, 1.6f) + V3(0, 0, Ale(-0.4f, 1.4f)); if (Calor > 0.4f) { O.Luz = DK::Cor("#ff7a1a"); O.Acende = 0.8f * Calor; } Efeitos->Filme(ADKEfeitos::Nuvem, Boca + Lado * Ale(-0.5f, 0.5f) * Raio, Po(), O);
	}
	if (Raio > 0.9f && Forte > 0.5f) { Efeitos->Entorta(Boca, Raio * 1.6f, 0.5f); if (P.Z < 9.f) Efeitos->PoRasteiro(V3(Boca.X, Boca.Y, 0) + N, Po(), 1.6f + Raio * 1.6f, 1.5f); Arena->Poeirar(FVector(Boca + N * 1.5f) * 100, 0.35f + Raio * 0.25f); Arena->Abalar(FVector(P) * 100, Raio * 0.5f); }
}

void ADKDestrocos::Cratera(const V3& P, float Raio, float Calor)
{
	if (!Arena || !Arena->NaPraca() || !Efeitos || Raio < 0.6f || P.Z > 1.5f || Parede(P) < Raio * 0.6f) return; const FTeto& Lim = Teto(); Raio = FMath::Min(Raio, 3.2f); const V3 C(P.X, P.Y, 0);
	for (int32 i = 0, N = FMath::CeilToInt32((1.f + Raio * 2.2f) * Lim.Solta); i < N; i++) // asfalto arrancado
	{
		const float An = Ale(0, UE_TWO_PI), E = FMath::Min(0.6f, 0.10f + Raio * 0.15f * FMath::Pow(FMath::FRand(), 1.5f)); const V3 D(FMath::Cos(An), FMath::Sin(An), 0); FBloco& B = Blocos[Novo(C + D * Raio * Ale(0.1f, 0.6f) + V3(0, 0, E + 0.15f), E, 1, Calor * Ale(0.f, 0.7f))]; B.F.Z = 0.55f;
		B.V = D * Ale(1.5f, 5.f) + V3(0, 0, Ale(4.f, 8.f + Raio)); B.W = Solto() * (4.f / (0.4f + E * 2)); B.Rastro = E > 0.25f ? 0.7f : 0.f;
	}
	Arena->Poeirar(FVector(C) * 100, 0.25f + Raio * 0.2f); if (Raio > 1.2f) Arena->Abalar(FVector(C) * 100, Raio * 0.35f);
	for (const FCova& Q : Covas) if (V3::Dist(Q.P, C) < (Q.R + Raio) * 0.75f) return; // as placas não se empilham no mesmo buraco
	if (Covas.Num() >= 10) Covas.RemoveAt(0); Covas.Add({ C, Raio });
	const int32 N = FMath::Clamp(FMath::RoundToInt32((5 + Raio * 2.f) * FMath::Min(1.f, Lim.Solta + 0.2f)), 4, 11); const float Vira = Ale(0, UE_TWO_PI);
	for (int32 i = 0; i < N; i++) // a borda: cada placa erguida para fora, com a beirada de dentro enterrada
	{
		if (FMath::FRand() < 0.12f) continue; const float An = Vira + UE_TWO_PI * (i + Ale(-0.25f, 0.25f)) / N, E = Raio * Ale(0.24f, 0.36f), Ergue = FMath::DegreesToRadians(Ale(12.f, 34.f)); const V3 D(FMath::Cos(An), FMath::Sin(An), 0);
		FBloco& B = Blocos[Novo(C + D * Raio * Ale(0.80f, 0.98f), E, 1, Calor * 0.3f)]; B.F = V3(Ale(0.8f, 1.05f), Ale(0.9f, 1.2f), 0.34f); B.P.Z = E * 0.10f; B.bDorme = true;
		B.Q = FQuat4f(V3(0, 0, 1), An) * FQuat4f(V3(0, 1, 0), -Ergue) * FQuat4f(V3(0, 0, 1), Ale(-0.4f, 0.4f)); // -Ergue: o lado de fora sobe
	}
}

void ADKDestrocos::Estouro(const V3& P, float R)
{
	if (!Arena || !Arena->NaPraca() || R < 2.f) return; if (const float D = Parede(P); D > -1.f && D < R * 1.3f) { const V3 N = Sai(P); Fachada(P - N * FMath::Max(D, 0.f), N, FMath::Clamp((R - D * 0.6f) * 0.62f, 0.6f, 3.f), 0.8f); }
	if (P.Z < R * 0.8f) Cratera(P, R * 0.45f, 0.7f);
}

/** corpo rígido simples: as oito quinas batem no chão, com quique curto e atrito; a parede é um plano só */
void ADKDestrocos::Cair(FBloco& B, int32 Forma, float Dt)
{
	B.V.Z -= Peso * Dt; B.P += B.V * Dt; if (const float G = B.W.Size(); G > 1e-3f) B.Q = (FQuat4f(B.W / G, G * Dt) * B.Q).GetNormalized();
	const V3 M = Meias[Forma] * B.F * B.E * 0.88f; const float InvI = 1.f / (0.4f * M.SizeSquared() * 0.75f + 1e-4f); float Fundo = 0, Batida = 0; int32 Toques = 0;
	for (int32 k = 0; k < 8; k++)
	{
		const V3 R = B.Q.RotateVector(V3(k & 1 ? M.X : -M.X, k & 2 ? M.Y : -M.Y, k & 4 ? M.Z : -M.Z)); const float F = -(B.P.Z + R.Z) + (Efeitos ? FMath::Min(0.f, Efeitos->Chao(B.P)) : 0.f); if (F <= 0) continue; Toques++; Fundo = FMath::Max(Fundo, F);
		const V3 Vp = B.V + V3::CrossProduct(B.W, R); if (Vp.Z >= 0) continue; Batida = FMath::Max(Batida, -Vp.Z); const V3 Rn = V3::CrossProduct(R, V3(0, 0, 1)); const float J = -(1 + (Vp.Z < -2.f ? 0.22f : 0.f)) * Vp.Z / (1 + Rn.SizeSquared() * InvI); V3 I(0, 0, J);
		if (const V3 Vt(Vp.X, Vp.Y, 0); Vt.SizeSquared() > 1e-5f) { const float S = Vt.Size(); const V3 T = Vt / S, Rt = V3::CrossProduct(R, T); I -= T * FMath::Min(0.62f * J, S / (1 + Rt.SizeSquared() * InvI)); }
		B.V += I; B.W += V3::CrossProduct(R, I) * InvI;
	}
	if (Toques) { B.P.Z += FMath::Min(Fundo * 0.6f, 0.2f); const float K = FMath::Exp(-Dt * 2.f); B.W *= K; B.V.X *= K; B.V.Y *= K; } B.W = B.W.GetClampedToMaxSize(14.f);
	if (const float D = Parede(B.P); D < M.GetMin()) { const V3 N = Sai(B.P); B.P += N * FMath::Min(0.25f, M.GetMin() - D); if (const float C = V3::DotProduct(B.V, N); C < 0) B.V -= N * C * 1.3f; }
	if (Batida > 3.f && Efeitos)
	{
		const float F = FMath::Min(1.f, Batida / 12.f); if (B.E > 0.22f) { Efeitos->Pedra(V3(B.P.X, B.P.Y, 0.1f), 1 + FMath::RoundToInt32(3 * F * B.E), B.E * 0.5f, 2 + 3 * F); Efeitos->Po(V3(B.P.X, B.P.Y, 0), B.E * F * 1.6f); }
		if (Sossego <= 0.f && Som && B.E > 0.25f) { Sossego = 0.12f; Som->Tocar(B.E > 0.5f ? TEXT("pouso_forte") : TEXT("pouso")); }
	}
	B.Parado = Toques && B.V.Size() < 0.5f && B.W.Size() < 0.9f ? B.Parado + Dt : 0.f; if (B.Parado > 0.35f || (B.Idade > 7.f && Toques)) B.bDorme = true;
}

/** os rombos no material dos prédios: o raio em centímetros e, na parte quebrada, o calor */
void ADKDestrocos::PorRombos()
{
	UMaterialInstanceDynamic* M = Arena ? Arena->MatPredios : nullptr; if (!M) return; M->SetScalarParameterValue("Feridas", Rombos.Num()); static const TArray<FName> Nomes = [] { TArray<FName> A; for (int32 i = 0; i < MaxRombos; i++) A.Add(*FString::Printf(TEXT("Ferida%d"), i)); return A; }();
	for (int32 i = 0; i < Rombos.Num(); i++) { const FRombo& Q = Rombos[i]; M->SetVectorParameterValue(Nomes[i], FLinearColor(Q.P.X, Q.P.Z, Q.P.Y, FMath::FloorToFloat(Q.R * 100) + FMath::Clamp(Q.Calor, 0.f, 0.95f))); } // altura no meio, como em praca.hlsl
}

void ADKDestrocos::Andar(float Dt, bool bVe)
{
	if (bAquece) { bAquece = false; Limpar(); } // os blocos do preparo não ficam para a luta
	Folego = FMath::Min(1.f, Folego + Dt * 1.6f); Sossego -= Dt; bool bAlgum = false, bEsfria = false;
	for (FRombo& Q : Rombos)
	{
		Q.Idade += Dt; if (Q.Calor > 0.f) { Q.Calor = Q.Calor < 0.03f ? 0.f : Q.Calor * FMath::Exp(-Dt * 0.35f); bEsfria = true; }
		if (Q.Cai <= 0.f || !Efeitos || !bVe) continue; Q.Cai -= Dt; Q.Sobra += Dt * (4 + 5 * Q.R) * FMath::Min(1.f, Teto().Solta) * FMath::Min(1.f, Q.Cai); const V3 L(-Q.Fora.Y, Q.Fora.X, 0);
		while (Q.Sobra >= 1.f) // ainda escorre: pó e pedrinhas pela beirada
		{
			Q.Sobra -= 1.f; const V3 B = Q.P + Q.Fora * 0.35f + L * Ale(-0.8f, 0.8f) * Q.R + V3(0, 0, Ale(-0.6f, 0.4f) * Q.R); FDKPontoOp O; O.G = 3.f; O.Cresce = 1.6f; O.Alfa = 0.42f; O.Freio = 0.8f; Efeitos->Poeira(B, Q.Fora * Ale(0.1f, 0.9f), Po(), Ale(0.4f, 0.9f), Ale(1.f, 1.9f), O); if (FMath::FRand() < 0.3f) Efeitos->Pedra(B, 1, 0.1f, 1.f);
		}
	}
	if ((bBrasa || bEsfria) && GFrameCounter % 6 == 0) { PorRombos(); bBrasa = bEsfria; } // o calor muda devagar: não precisa ser todo quadro
	for (int32 i = 0; i < MaxBlocos; i++)
	{
		FBloco& B = Blocos[i]; if (!B.bVivo) continue; bAlgum = true; if (B.bDorme || Dt <= 0.f) continue; B.Idade += Dt; const int32 Passos = FMath::Clamp(FMath::CeilToInt32(Dt * 75.f), 1, 4); for (int32 k = 0; k < Passos && !B.bDorme; k++) Cair(B, i % 3, Dt / Passos); B.bMudou = true;
		if (B.Rastro > 0.f && Efeitos && B.V.SizeSquared() > 16.f) { B.Rastro -= Dt; if (FMath::FRand() < Dt * 22.f) { FDKPontoOp O; O.Cresce = 1.7f; O.Alfa = 0.4f; O.Freio = 1.f; Efeitos->Poeira(B.P, B.V * 0.12f, Po(), B.E * 1.7f, Ale(0.7f, 1.2f), O); } }
	}
	/* só o que se mexeu vai para a placa de vídeo, em trechos seguidos: a sombra do entulho parado fica guardada */
	TArray<FTransform> T; for (int32 f = 0; f < 3; f++) for (int32 k = 0; k < MaxBlocos / 3; k++)
	{
		if (!Blocos[k * 3 + f].bMudou) continue; int32 Fim = k; for (int32 j = k + 1; j < MaxBlocos / 3 && j - Fim <= 6; j++) if (Blocos[j * 3 + f].bMudou) Fim = j; T.Reset();
		for (int32 j = k; j <= Fim; j++) { FBloco& B = Blocos[j * 3 + f]; B.bMudou = false; T.Emplace(FQuat(B.Q), FVector(B.P) * 100, FVector(B.F) * (B.bVivo ? B.E : 0.0001f)); } Formas[f]->BatchUpdateInstancesTransforms(k, T, true, true, true); k = Fim;
	}
	const bool bMostra = bAlgum && bVe, bSombra = DKQualidade::Atual() > 0; if (bMostra != bHa) { bHa = bMostra; for (UInstancedStaticMeshComponent* C : Formas) C->SetVisibility(bHa); } for (UInstancedStaticMeshComponent* C : Formas) if (C->CastShadow != bSombra) C->SetCastShadow(bSombra);
}

void ADKDestrocos::Limpar()
{
	Rombos.Reset(); Covas.Reset(); for (FBloco& B : Blocos) if (B.bVivo) { B.bVivo = false; B.bMudou = true; } Vez = 0; Folego = 1.f; PorRombos();
}

void ADKDestrocos::Aquecer(const FVector& Olho, const FVector& Frente)
{
	bAquece = false; if (!Blocos[0].bVivo) for (int32 i = 0; i < 3; i++) Novo(V3::ZeroVector, 0.4f, i, 0.5f); for (int32 i = 0; i < 3; i++) { Blocos[i].P = V3((Olho + Frente * (500 + i * 120)) / 100); Blocos[i].bDorme = Blocos[i].bMudou = true; } Andar(0.f, true); bAquece = true;
}
