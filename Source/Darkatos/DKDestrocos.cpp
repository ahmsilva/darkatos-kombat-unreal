#include "DKDestrocos.h"
#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "DKVisao.h"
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
	/** o prédio de fábrica mais perto de P, a até 3 m; -1: nenhum */
	int32 QualPredio(const V3& P) { const dk::Dados* D = DK::Dados(); double Perto = 3; int32 Q = -1; if (D && !D->entorno.solidos.empty()) { for (const int i : D->entorno.perto(P.X, P.Y)) if (const auto& S = D->entorno.solidos[i]; S.alto + 0.5 > P.Z) if (const double L = S.fora(P.X, P.Y); L < Perto) { Perto = L; Q = S.dono; } return Q; } /* depois dos prédios soltos vêm os quarteirões do entorno */ if (D) for (int32 i = 0; i < static_cast<int32>(D->predios.size()); i++) { const dk::Predio& E = D->predios[i]; if (FMath::Square(P.X - E.x) + FMath::Square(P.Y - E.z) > FMath::Square(E.raio + Perto)) continue; if (const double L = E.fora(P.X, P.Y); L < Perto) { Perto = L; Q = i; } } return Q; }
	/** os oito que têm andares se quebram peça por peça em DKEstruturas: neles o rombo não é pintado e sai menos entulho avulso */
	bool Abre(int32 i) { const dk::Dados* D = DK::Dados(); return D && i >= 0 && i < static_cast<int32>(D->qualEstrutura.size()) && D->qualEstrutura[i] >= 0; }
	V3 PeDo(int32 i) { const dk::Dados* D = DK::Dados(); if (D && i >= static_cast<int32>(D->predios.size())) { const size_t K = i - D->predios.size(); return K < D->entorno.quarteiroes.size() ? V3(D->entorno.quarteiroes[K].x, D->entorno.quarteiroes[K].z, 0) : V3::ZeroVector; } return D && i >= 0 ? V3(D->predios[i].x, D->predios[i].z, 0) : V3::ZeroVector; }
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
	B.Tipo = Tipo; B.Fuligem = FMath::Min(1.f, Calor * 1.6f); B.Calor = Calor * (Tipo == 1 ? 0.35f : 1.f); Numeros(i); return i; // asfalto quase não guarda brasa: fica a fuligem
}

/** o que o material sabe do bloco. A fuligem vai na parte quebrada do tipo, de 0 a 0,4 (lasca_praca.hlsl) */
void ADKDestrocos::Numeros(int32 i)
{
	const FBloco& B = Blocos[i]; const float N[6] = { B.E, float(i), float(B.Tipo) + 0.4f * B.Fuligem, 4.f * B.Calor, 0.9f * B.Calor, 0.12f * B.Calor }; Formas[i % 3]->SetCustomData(i / 3, MakeArrayView(N, 6), true);
}

void ADKDestrocos::Fachada(const V3& Onde, const V3& Fora, float Raio, float Calor)
{
	if (!Arena || !Arena->NaPraca() || !Efeitos) return; V3 N = V3(Fora.X, Fora.Y, 0).GetSafeNormal(1e-4f, V3(1, 0, 0)); const FTeto& Lim = Teto();
	V3 P = Onde; if (const float D = Arena->Parede(P.X, P.Y); D < 3.f && D > -1.2f) P -= N * D; P.Z = FMath::Max(P.Z, 0.6f); const V3 Boca = P + N * 0.5f;
	const float Forte = FMath::Min(1.f, Folego); Folego = FMath::Max(0.12f, Folego - 0.45f); // raio seguido: cada quadro solta menos que o primeiro
	/* o rombo: cresce o que já estava ali ou abre outro */
	const int32 Dono = QualPredio(P); const V3 Pl = P - PeDo(Dono); const bool bAbre = Abre(Dono);
	if (Raio >= 0.5f && Dono >= 0)
	{
		FRombo* A = nullptr; for (FRombo& Q : Rombos) if (Q.Predio == Dono && !Q.bVidro && V3::Dist(Q.P, Pl) < Q.R + Raio * 0.35f) { A = &Q; break; }
		if (A) { const float Era = A->R; A->R = FMath::Min(3.6f, FMath::Sqrt(Era * Era + Raio * Raio * 0.22f)); A->P = FMath::Lerp(A->P, Pl, FMath::Min(0.35f, Raio / (Era + Raio) * 0.5f)); }
		else { A = NovoRombo(Dono, false); A->P = Pl; A->Fora = N; A->R = Raio * Ale(0.85f, 1.2f); }
		A->bAberto = bAbre; A->Calor = FMath::Max(A->Calor, Calor); A->Cai = FMath::Max(A->Cai, 0.8f + Raio * 0.7f); A->Idade = 0.f; PorRombos(Dono);
	}
	/* o que sai voando: blocos, cacos, vidro e pó */
	const int32 Quantos = FMath::CeilToInt32((1.5f + Raio * Raio * 2.4f) * Lim.Solta * Forte * (bAbre ? 0.3f : 1.f)); const V3 Lado(-N.Y, N.X, 0);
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

/** abre lugar para mais um rombo no prédio: quando não cabe, sai a janela quebrada mais antiga e, sem nenhuma, o rombo mais antigo */
ADKDestrocos::FRombo* ADKDestrocos::NovoRombo(int32 Predio, bool bVidro)
{
	int32 Tem = 0, Velho = -1, VelhoVidro = -1; for (int32 i = 0; i < Rombos.Num(); i++) if (Rombos[i].Predio == Predio) { Tem++; if (Velho < 0) Velho = i; if (VelhoVidro < 0 && Rombos[i].bVidro) VelhoVidro = i; }
	if (Tem >= Teto().Rombos) Rombos.RemoveAt(VelhoVidro >= 0 ? VelhoVidro : Velho); FRombo& Q = Rombos.AddDefaulted_GetRef(); Q.Predio = Predio; Q.bVidro = bVidro; return &Q;
}

void ADKDestrocos::Vidros(const V3& Onde, const V3& Fora, float Raio)
{
	if (!Arena || !Arena->NaPraca() || !Efeitos) return; const V3 N = V3(Fora.X, Fora.Y, 0).GetSafeNormal(1e-4f, V3(1, 0, 0)), Lado(-N.Y, N.X, 0); V3 P = Onde; if (const float D = Arena->Parede(P.X, P.Y); D < 3.f && D > -1.2f) P -= N * D; const int32 Dono = QualPredio(P); if (Dono < 0) return; const V3 Pl = P - PeDo(Dono);
	FRombo* A = nullptr; for (FRombo& Q : Rombos) if (Q.Predio == Dono && Q.bVidro && V3::Dist(Q.P, Pl) < Q.R * 0.7f && V3::DotProduct(Q.Fora, N) > 0.7f) { A = &Q; break; }
	if (A) A->R = FMath::Min(18.f, FMath::Sqrt(A->R * A->R + Raio * Raio * 0.35f)); else
	{
		int32 Buracos = 0; for (const FRombo& Q : Rombos) Buracos += Q.Predio == Dono && !Q.bVidro; if (Buracos < Teto().Rombos) { A = NovoRombo(Dono, true); A->P = Pl; A->Fora = N; A->R = Raio; } // janela quebrada não toma o lugar de um rombo
	}
	PorRombos(Dono); const float Solta = Teto().Solta; const int32 Quantos = FMath::RoundToInt32(FMath::Min(70.f, 8 + 6 * Raio) * Solta);
	for (int32 i = 0; i < Quantos; i++) { const float G = Ale(0, UE_TWO_PI), R = Raio * FMath::Sqrt(FMath::FRand()); V3 O = P + N * 0.4f + Lado * FMath::Cos(G) * R + V3(0, 0, FMath::Sin(G) * R); O.Z = FMath::Max(O.Z, 0.5f); Efeitos->Caco(O, N * Ale(1.5f, 7.f) + Solto() * 1.8f, Ale(0.04f, 0.13f), Ale(2.5f, 5.f)); }
	for (int32 i = 0, M = FMath::CeilToInt32(Raio * 0.35f * Solta); i < M; i++) { ADKEfeitos::FFilmeOp O; O.Tam = Ale(1.f, 2.f); O.Cresce = 2.f; O.Vida = Ale(0.8f, 1.5f); O.Freio = 1.6f; O.Alfa = 0.3f; O.Vel = N * Ale(1, 3); Efeitos->Filme(ADKEfeitos::Nuvem, P + N + Lado * Ale(-0.7f, 0.7f) * Raio + V3(0, 0, Ale(-0.4f, 0.7f) * Raio), Po(), O); }
	Arena->Abalar(FVector(P) * 100, 0.3f);
}

void ADKDestrocos::Desabar(int32 i)
{
	const dk::Dados* D = DK::Dados(); if (!Arena || !Arena->NaPraca() || !Efeitos || !D || i < 0 || i >= static_cast<int32>(D->predios.size())) return; const dk::Predio& E = D->predios[i]; FQueda Q; Q.i = i; Q.Dura = E.dura(); Quedas.Add(Q);
	Arena->Abalar(FVector(PeDo(i)) * 100, 2.f); Arena->Poeirar(FVector(PeDo(i)) * 100 + FVector(0, 0, 300), 1.f);
}

void ADKDestrocos::Descer(FQueda& Q, float Dt, bool bVe)
{
	const float Junto = FMath::Min(1.f, 5.f / FMath::Max(1, Quedas.Num())); // a cidade inteira caindo: os blocos e o pó são repartidos entre os prédios
	const dk::Predio& E = DK::Dados()->predios[Q.i]; Q.T += Dt; const float K = Q.T / Q.Dura, Solta = Teto().Solta, Resta = FMath::Max(3.f, float(E.alto) * (1 - K * K)), Tam = FMath::Clamp(float(E.raio) / 24.f, 0.55f, 1.5f); const int32 N = E.p.size(); if (!bVe) return;
	double Volta = 0; for (int32 k = 0; k < N; k++) Volta += (E.p[(k + 1) % N] - E.p[k]).tam();
	auto Beira = [&](V3& P, V3& Fora) // um ponto qualquer da fachada, em todo o contorno
	{
		double S = FMath::FRand() * Volta; for (int32 k = 0; k < N; k++)
		{
			const dk::V &A = E.p[k], &B = E.p[(k + 1) % N]; const double L = (B - A).tam(); if (S > L && k + 1 < N) { S -= L; continue; } const double U = L > 1e-6 ? FMath::Min(1.0, S / L) : 0; P = V3(A.x + (B.x - A.x) * U, A.z + (B.z - A.z) * U, 0); Fora = V3(B.z - A.z, -(B.x - A.x), 0).GetSafeNormal(1e-5f, V3(1, 0, 0)); if (E.fora(P.X + Fora.X * 0.4f, P.Y + Fora.Y * 0.4f) < 0) Fora = -Fora; return;
		}
	};
	V3 P, F; if (K < 1.f)
	{
		for (Q.Bloco += Dt * 34 * Junto * Solta * Tam * (0.4f + K); Q.Bloco >= 1.f; Q.Bloco -= 1.f) // pedaços da fachada e os vidros dela
		{
			Beira(P, F); P.Z = Resta * FMath::Sqrt(FMath::FRand()); const float T = Ale(0.25f, 1.05f); FBloco& B = Blocos[Novo(P + F * (T + 0.5f), T, FMath::FRand() < 0.3f ? 2 : 0, 0.f)]; B.V = F * Ale(2.f, 8.f) + Solto() * 1.5f - V3(0, 0, Ale(0, 6)); B.W = Solto() * (4.f / (0.4f + T * 2)); B.Rastro = T > 0.5f ? 1.f : 0.f;
			for (int32 k = 0; k < 3; k++) { Beira(P, F); P.Z = Resta * FMath::FRand(); Efeitos->Caco(P + F * 0.5f, F * Ale(1, 6) + Solto() * 2, Ale(0.05f, 0.14f), Ale(2.f, 4.f)); }
		}
	}
	if (K < 1.25f) for (Q.Po += Dt * 26 * Junto * FMath::Min(1.f, Solta) * Tam * FMath::Min(1.f, Q.T * 1.5f); Q.Po >= 1.f; Q.Po -= 1.f) // a nuvem que corre pela rua e a que sobe pela parede
	{
		Beira(P, F); const bool bAlta = FMath::FRand() < 0.35f && K < 0.9f; P.Z = bAlta ? Resta * Ale(0.2f, 0.95f) : Ale(0.5f, 4.f); ADKEfeitos::FFilmeOp O; O.Tam = Ale(3.f, 6.f) * Tam * (1.8f - 0.8f * Junto); O.Cresce = 2.6f; O.Vida = Ale(2.6f, 5.f); O.Freio = 0.9f; O.Sobe = bAlta ? -0.8f : 0.35f; O.Alfa = 0.8f; O.Gira = Ale(-0.15f, 0.15f); O.Vel = F * Ale(4.f, bAlta ? 7.f : 15.f) + V3(0, 0, Ale(0, 2)); Efeitos->Filme(ADKEfeitos::Nuvem, P + F * 1.2f, Po(), O);
	}
	if ((Q.Ar -= Dt) <= 0.f && K < 1.2f) { Q.Ar = 0.35f / Junto; Beira(P, F); Arena->Poeirar(FVector(P + F * 4 + V3(0, 0, 4)) * 100, 1.f); Arena->Abalar(FVector(P) * 100, 1.2f); }
	if (K < 0.95f || Q.bFim) return; Q.bFim = true; if (FMath::FRand() > Junto * 1.5f) return; // assentou: os blocos maiores ficam em cima do entulho
	const V3 Pe = PeDo(Q.i); Efeitos->PoRasteiro(V3(Pe.X, Pe.Y, 0.3f), Po(), float(E.raio) + 9.f, 2.6f); Efeitos->Fumaceira(V3(Pe.X, Pe.Y, 1.5f), Po(), FMath::Min(9.f, float(E.raio) * 0.35f), 6.f);
	for (int32 k = 0, M = FMath::RoundToInt32(30 * Junto * Solta * Tam); k < M; k++)
	{
		const float G = Ale(0, UE_TWO_PI), R = float(E.raio) * FMath::Sqrt(FMath::FRand()); P = Pe + V3(FMath::Cos(G) * R, FMath::Sin(G) * R, 0); if (E.fora(P.X, P.Y) > 1.0) continue; const float T = Ale(0.5f, 1.35f); FBloco& B = Blocos[Novo(P, T, FMath::FRand() < 0.25f ? 2 : 0, 0.f)]; B.P.Z = Arena->MonteDe(Q.i, P.X, P.Y) + T * 0.12f; B.bDorme = true;
	}
}

void ADKDestrocos::Cratera(const V3& P, float Raio, float Calor)
{
	if (!Arena || !Arena->NaPraca() || !Efeitos || Raio < 0.6f || P.Z > 1.5f || Arena->Parede(P.X, P.Y) < Raio * 0.6f) return; const FTeto& Lim = Teto(); Raio = FMath::Min(Raio, 3.2f); const V3 C(P.X, P.Y, 0);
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
	if (!Arena || !Arena->NaPraca() || R < 2.f) return; if (const float D = Arena->Parede(P.X, P.Y); D > -1.f && D < R * 1.3f) { const V3 N = Arena->SaiDaParede(P.X, P.Y); Fachada(P - N * FMath::Max(D, 0.f), N, FMath::Clamp((R - D * 0.6f) * 0.62f, 0.6f, 3.f), 0.8f); }
	if (P.Z < R * 0.8f) Cratera(P, R * 0.45f, 0.7f);
}

/** corpo rígido simples: as oito quinas batem no chão, com quique curto e atrito; a parede é um plano só */
void ADKDestrocos::Cair(FBloco& B, int32 Forma, float Dt)
{
	B.V.Z -= Peso * Dt; B.P += B.V * Dt; if (const float G = B.W.Size(); G > 1e-3f) B.Q = (FQuat4f(B.W / G, G * Dt) * B.Q).GetNormalized();
	const float Solo = (Efeitos ? FMath::Min(0.f, Efeitos->Chao(B.P)) : 0.f) + (Arena ? Arena->Monte(B.P.X, B.P.Y) : 0.f); const V3 M = Meias[Forma] * B.F * B.E * 0.88f; const float InvI = 1.f / (0.4f * M.SizeSquared() * 0.75f + 1e-4f); float Fundo = 0, Batida = 0; int32 Toques = 0;
	for (int32 k = 0; k < 8; k++)
	{
		const V3 R = B.Q.RotateVector(V3(k & 1 ? M.X : -M.X, k & 2 ? M.Y : -M.Y, k & 4 ? M.Z : -M.Z)); const float F = Solo - (B.P.Z + R.Z); if (F <= 0) continue; Toques++; Fundo = FMath::Max(Fundo, F);
		const V3 Vp = B.V + V3::CrossProduct(B.W, R); if (Vp.Z >= 0) continue; Batida = FMath::Max(Batida, -Vp.Z); const V3 Rn = V3::CrossProduct(R, V3(0, 0, 1)); const float J = -(1 + (Vp.Z < -2.f ? 0.22f : 0.f)) * Vp.Z / (1 + Rn.SizeSquared() * InvI); V3 I(0, 0, J);
		if (const V3 Vt(Vp.X, Vp.Y, 0); Vt.SizeSquared() > 1e-5f) { const float S = Vt.Size(); const V3 T = Vt / S, Rt = V3::CrossProduct(R, T); I -= T * FMath::Min(0.62f * J, S / (1 + Rt.SizeSquared() * InvI)); }
		B.V += I; B.W += V3::CrossProduct(R, I) * InvI;
	}
	if (Toques) { B.P.Z += FMath::Min(Fundo * 0.6f, 0.2f); const float K = FMath::Exp(-Dt * 2.f); B.W *= K; B.V.X *= K; B.V.Y *= K; } B.W = B.W.GetClampedToMaxSize(14.f);
	if (const float D = Arena ? Arena->Parede(B.P.X, B.P.Y) : 99.f; D < M.GetMin()) { const V3 N = Arena->SaiDaParede(B.P.X, B.P.Y); B.P += N * FMath::Min(0.25f, M.GetMin() - D); if (const float C = V3::DotProduct(B.V, N); C < 0) B.V -= N * C * 1.3f; }
	if (Batida > 3.f && Efeitos)
	{
		const float F = FMath::Min(1.f, Batida / 12.f); if (B.E > 0.22f) { Efeitos->Pedra(V3(B.P.X, B.P.Y, Solo + 0.1f), 1 + FMath::RoundToInt32(3 * F * B.E), B.E * 0.5f, 2 + 3 * F); Efeitos->Po(V3(B.P.X, B.P.Y, Solo), B.E * F * 1.6f); }
		if (Sossego <= 0.f && Som && B.E > 0.18f) { Sossego = 0.04f; Som->Quebra(B.E > 0.5f ? TEXT("bloco") : TEXT("entulho"), F * FMath::Min(1.f, 0.5f + B.E * 0.6f), FVector(B.P) * 100); }
	}
	B.Parado = Toques && B.V.Size() < 0.5f && B.W.Size() < 0.9f ? B.Parado + Dt : 0.f; if (B.Parado > 0.35f || (B.Idade > 7.f && Toques)) B.bDorme = true;
}

/** os rombos no material do prédio: o raio em centímetros e, na parte quebrada, o calor; negativo: só os vidros caíram */
void ADKDestrocos::PorRombos(int32 Predio)
{
	UMaterialInstanceDynamic* M = Arena && Arena->MatsPredio.IsValidIndex(Predio) ? Arena->MatsPredio[Predio].Get() : nullptr; if (!M) return; int32 Tem = 0; static const TArray<FName> Nomes = [] { TArray<FName> A; for (int32 i = 0; i < MaxRombos; i++) A.Add(*FString::Printf(TEXT("Ferida%d"), i)); return A; }();
	UMaterialInstanceDynamic* M2 = Arena->MatsQuebra.IsValidIndex(Predio) ? Arena->MatsQuebra[Predio].Get() : nullptr;
	for (const FRombo& Q : Rombos) if (Q.Predio == Predio && !Q.bAberto && Tem < MaxRombos) { const FLinearColor X(Q.P.X, Q.P.Z, Q.P.Y, Q.bVidro ? -FMath::FloorToFloat(Q.R * 100) : FMath::FloorToFloat(Q.R * 100) + FMath::Clamp(Q.Calor, 0.f, 0.95f)); M->SetVectorParameterValue(Nomes[Tem], X); if (M2) M2->SetVectorParameterValue(Nomes[Tem], X); Tem++; }
	if (M2) M2->SetScalarParameterValue("Feridas", Tem); M->SetScalarParameterValue("Feridas", Tem); // altura no meio, como em praca.hlsl
}

void ADKDestrocos::Andar(float Dt, bool bVe, float Ritmo, const FDKVisao* Visao)
{
	if (bAquece) { bAquece = false; Limpar(); } // os blocos do preparo não ficam para a luta
	Folego = FMath::Min(1.f, Folego + Dt * 1.6f); Sossego -= Dt; bool bAlgum = false; TArray<int32, TInlineAllocator<8>> Esfriam;
	for (int32 i = Quedas.Num() - 1; i >= 0; i--) { Descer(Quedas[i], Dt * Ritmo, bVe); if (Quedas[i].T > Quedas[i].Dura * 1.3f + 0.5f) { const int32 Qual = Quedas[i].i; Rombos.RemoveAll([Qual](const FRombo& R) { return R.Predio == Qual; }); PorRombos(Qual); Quedas.RemoveAt(i); } }
	for (FRombo& Q : Rombos)
	{
		Q.Idade += Dt; if (Q.Calor > 0.f) { Q.Calor = Q.Calor < 0.03f ? 0.f : Q.Calor * FMath::Exp(-Dt * 0.35f); Esfriam.AddUnique(Q.Predio); }
		if (Q.Cai <= 0.f || !Efeitos || !bVe) continue; Q.Cai -= Dt; Q.Sobra += Dt * (4 + 5 * Q.R) * FMath::Min(1.f, Teto().Solta) * FMath::Min(1.f, Q.Cai); const V3 L(-Q.Fora.Y, Q.Fora.X, 0);
		while (Q.Sobra >= 1.f) // ainda escorre: pó e pedrinhas pela beirada
		{
			Q.Sobra -= 1.f; const V3 B = PeDo(Q.Predio) + Q.P + Q.Fora * 0.35f + L * Ale(-0.8f, 0.8f) * Q.R + V3(0, 0, Ale(-0.6f, 0.4f) * Q.R); FDKPontoOp O; O.G = 3.f; O.Cresce = 1.6f; O.Alfa = 0.42f; O.Freio = 0.8f; Efeitos->Poeira(B, Q.Fora * Ale(0.1f, 0.9f), Po(), Ale(0.4f, 0.9f), Ale(1.f, 1.9f), O); if (FMath::FRand() < 0.3f) Efeitos->Pedra(B, 1, 0.1f, 1.f);
		}
	}
	if (GFrameCounter % 6 == 0) for (const int32 i : Esfriam) PorRombos(i); // o calor muda devagar: não precisa ser todo quadro
	for (int32 i = 0; i < MaxBlocos; i++)
	{
		FBloco& B = Blocos[i]; if (!B.bVivo) continue; bAlgum = true; if (B.Calor > 0.f && Dt > 0.f) { B.Calor = B.Calor < 0.02f ? 0.f : B.Calor * FMath::Exp(-Dt * 0.8f); if (B.Calor <= 0.f || (GFrameCounter + i) % 4 == 0) Numeros(i); } // esfria em poucos segundos, mesmo parado
		if (Som && bVe && Dt > 0.f && !B.bDorme && B.V.SizeSquared() > 4.f) Som->Escombros(B.E, FVector(B.P) * 100); if (B.bDorme || Dt <= 0.f) continue; B.Idade += Dt; const int32 Passos = FMath::Clamp(FMath::CeilToInt32(Dt * 75.f), 1, 4); for (int32 k = 0; k < Passos && !B.bDorme; k++) Cair(B, i % 3, Dt / Passos); B.bMudou = true;
		if (B.Rastro > 0.f && Efeitos && B.V.SizeSquared() > 16.f) { B.Rastro -= Dt; if (FMath::FRand() < Dt * 22.f) { FDKPontoOp O; O.Cresce = 1.7f; O.Alfa = 0.4f; O.Freio = 1.f; Efeitos->Poeira(B.P, B.V * 0.12f, Po(), B.E * 1.7f, Ale(0.7f, 1.2f), O); } }
	}
	if (Visao) for (FBloco& B : Blocos) if (B.bVivo) // nas cenas, nenhum bloco fica entre a câmera e quem luta
	{
		const FVector P(B.P); const bool b = Visao->bAtiva && Visao->Some(B.Some, Visao->TampaSolto(P, B.E * 1.1, P.Z + B.E * 0.8) || (Arena && Arena->SemMonte(P.X, P.Y))); if (b != B.bFora) { B.bFora = b; B.bMudou = true; }
	}
	/* só o que se mexeu vai para a placa de vídeo, em trechos seguidos: a sombra do entulho parado fica guardada */
	TArray<FTransform> T; for (int32 f = 0; f < 3; f++) for (int32 k = 0; k < MaxBlocos / 3; k++)
	{
		if (!Blocos[k * 3 + f].bMudou) continue; int32 Fim = k; for (int32 j = k + 1; j < MaxBlocos / 3 && j - Fim <= 6; j++) if (Blocos[j * 3 + f].bMudou) Fim = j; T.Reset();
		for (int32 j = k; j <= Fim; j++) { FBloco& B = Blocos[j * 3 + f]; B.bMudou = false; T.Emplace(FQuat(B.Q), FVector(B.P) * 100, FVector(B.F) * (B.bVivo && !B.bFora ? B.E : 0.0001f)); } Formas[f]->BatchUpdateInstancesTransforms(k, T, true, true, true); k = Fim;
	}
	const bool bMostra = bAlgum && bVe, bSombra = DKQualidade::Atual() > 0; if (bMostra != bHa) { bHa = bMostra; for (UInstancedStaticMeshComponent* C : Formas) C->SetVisibility(bHa); } for (UInstancedStaticMeshComponent* C : Formas) if (C->CastShadow != bSombra) C->SetCastShadow(bSombra);
}

void ADKDestrocos::Limpar()
{
	TArray<int32> Feridos; for (const FRombo& Q : Rombos) Feridos.AddUnique(Q.Predio); Rombos.Reset(); Quedas.Reset(); Covas.Reset(); for (const int32 i : Feridos) PorRombos(i); for (FBloco& B : Blocos) if (B.bVivo) { B.bVivo = false; B.bMudou = true; } Vez = 0; Folego = 1.f;
}

void ADKDestrocos::Aquecer(const FVector& Olho, const FVector& Frente)
{
	bAquece = false; if (!Blocos[0].bVivo) for (int32 i = 0; i < 3; i++) Novo(V3::ZeroVector, 0.4f, i, 0.5f); for (int32 i = 0; i < 3; i++) { Blocos[i].P = V3((Olho + Frente * (500 + i * 120)) / 100); Blocos[i].bDorme = Blocos[i].bMudou = true; } Andar(0.f, true); bAquece = true;
}
