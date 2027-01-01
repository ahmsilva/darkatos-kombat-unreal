#include "DKFogo.h"
#include "DKAnim.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace
{
	using V3 = FVector3f;
	constexpr int32 MaxSoltas = 260, MaxCentelhas = 160; constexpr float DURA_CORTE = 0.27f;
	const V3 Cima(0, 0, 1);
	float Ale(float A, float B) { return FMath::FRandRange(A, B); }
	float Suave(float A, float B, float X) { return FMath::SmoothStep(A, B, X); }
	/** a largura de uma língua ao longo da altura: nasce redonda, engorda logo e acaba em ponta */
	float Forma(float S) { return FMath::Pow(FMath::Max(0.f, FMath::Sin(UE_PI * FMath::Sqrt(FMath::Clamp(S, 0.f, 1.f)))), 0.85f) * (1.f - 0.3f * S); }
	V3 Perto(const V3& A, const V3& B, const V3& C, const V3& D, float U) { return FMath::CubicInterp(B, (C - A) * 0.5f, C, (D - B) * 0.5f, U); }
	float Conta(uint64_t Obj) { return FMath::Frac(static_cast<float>(Obj % 997) * 0.618034f); }
}

ADKFogo::ADKFogo()
{
	Malha = CreateDefaultSubobject<UProceduralMeshComponent>("Fogo"); RootComponent = Malha; Malha->SetCollisionEnabled(ECollisionEnabled::NoCollision); Malha->SetCastShadow(false); Malha->SetReceivesDecals(false); Malha->bAffectDistanceFieldLighting = false; Malha->bAffectDynamicIndirectLighting = false; Malha->SetTranslucentSortPriority(1);
}
void ADKFogo::BeginPlay() { Super::BeginPlay(); if (UMaterialInterface* M = DK::Material(TEXT("M_Fogo_Mario"))) Malha->SetMaterial(0, M); else Faltando++;
	ModeloTigre = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Tigre/SK_Tigre.SK_Tigre")); Galope = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Tigre/Anim/Galope.Galope")); Salto = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Tigre/Anim/Salto.Salto"));
	if (!ModeloTigre || !Galope || !Salto) { Faltando++; ModeloTigre = nullptr; UE_LOG(LogTemp, Error, TEXT("Falta importar o Tigre de Brasa: rode Ferramentas/importar.py tigre")); return; }
	Jaula(1); Jaula(2); for (FDKTigre& X : Tigres) X.Obj = 0; // os dois do Sol Carmesim já ficam prontos, para o golpe não engasgar na primeira vez
}
void ADKFogo::Limpar() { Soltas.Reset(); Centelhas.Reset(); for (int32 i = 0; i < 2; i++) { Cortes[i].Reset(); bCortava[i] = false; } for (FCamada& C : Camadas) C.Zera(); Halos.Zera(); for (FDKTigre& X : Tigres) { X.Obj = 0; if (X.Malha) X.Malha->SetVisibility(false); } }

/* ---------- as peças ---------- */
int32 ADKFogo::Vertice(FCamada& C, const V3& P, const V3& N, const FLinearColor& Cor, const FVector2D& U0, const FVector2D& U1, const FVector2D& U2, const FVector2D& U3)
{
	C.P.Add(FVector(P) * 100.0); C.N.Add(FVector(N)); C.C.Add(Cor); C.U0.Add(U0); C.U1.Add(U1); C.U2.Add(U2); C.U3.Add(U3); return C.P.Num() - 1;
}
/** entre as beiradas A e B. A malha passa um pouco delas, porque quem recorta a beirada é o material */
void ADKFogo::Faixa(int32 K, TConstArrayView<V3> A, TConstArrayView<V3> B, bool bSol, float S0, float S1, float X0, int32 Tipo)
{
	constexpr float Passa = 0.09f; FCamada& C = Camadas[K]; const int32 N = A.Num(); if (N < 2) return; const bool bDisco = X0 > -1.f;
	float Larg = 0.004f, Anda = 0.f, Tudo = 0.f; for (int32 i = 0; i < N; i++) { Larg = FMath::Max(Larg, V3::Dist(A[i], B[i]) * 0.5f); if (i) Tudo += V3::Dist(A[i] + B[i], A[i - 1] + B[i - 1]) * 0.5f; }
	const FVector2D U1(Tipo, K), U2(1, bSol ? 1 : 0); int32 Era = 0; for (int32 i = 0; i < N; i++)
	{
		if (i) Anda += V3::Dist(A[i] + B[i], A[i - 1] + B[i - 1]) * 0.5f;
		const V3 D = B[i] - A[i]; const float S = FMath::Lerp(S0, S1, static_cast<float>(i) / (N - 1)); const FVector2D U3(Tipo == 4 ? static_cast<float>(i) / (N - 1) : (bDisco ? FMath::Min(Anda, Tudo - Anda) : Anda) / Larg, Sorte); // o disco vai e volta, para não ter emenda
		const float X[3] = { bDisco ? 0.f : -Passa, 0.5f, 1.f + Passa }; int32 I = 0; for (int32 k = 0; k < 3; k++) { const int32 V = Vertice(C, A[i] + D * X[k], Cima, FLinearColor::White, FVector2D(FMath::Lerp(X0, 1.f, X[k]), S), U1, U2, U3); if (!k) I = V; }
		if (i) for (int32 k = 0; k < 2; k++) C.T.Append({ Era + k, Era + k + 1, I + k, Era + k + 1, I + k + 1, I + k }); Era = I;
	}
}
void ADKFogo::Halo(const V3& P, float Raio, float Forca, bool bSol)
{
	V3 X, Y; Para(P).FindBestAxisVectors(X, Y); const FVector2D U1(2, 0), U2(Forca, bSol ? 1 : 0); const int32 I = Halos.P.Num();
	for (int32 k = 0; k < 4; k++) { const float A = k & 1 ? 1.f : -1.f, B = k & 2 ? 1.f : -1.f; Vertice(Halos, P + (X * A + Y * B) * Raio, Cima, FLinearColor::White, FVector2D(A, B), U1, U2, FVector2D::ZeroVector); }
	Halos.T.Append({ I, I + 1, I + 2, I + 1, I + 3, I + 2 });
}
ADKFogo::V3 ADKFogo::Para(const V3& P) const
{
	V3 D = (Olho[0] - P).GetSafeNormal(1e-6f, V3(1, 0, 0)); if (NOlhos > 1) D = (D + (Olho[1] - P).GetSafeNormal(1e-6f, V3(1, 0, 0))).GetSafeNormal(0.01f, D); return D;
}
/** o pedaço de S0 a S1 de uma língua: as três camadas dela são a mesma curva, cada vez mais curta e mais fina */
void ADKFogo::Folha(int32 K, const V3& Base, const V3& Rumo, const V3& Lado, float Alto, float Larg, float Fase, float S0, float S1, float KLarg, bool bSol)
{
	constexpr int32 N = 10; V3 A[N], B[N]; const float t = Relogio * 9.f + Fase * 17.f;
	for (int32 i = 0; i < N; i++)
	{
		const float X = static_cast<float>(i) / (N - 1), S = FMath::Lerp(S0, S1, X), Dobra = Alto * S * (0.19f * FMath::Sin(S * 3.9f - t) + 0.07f * FMath::Sin(S * 8.3f - t * 1.7f + Fase * 5.f)), W = Larg * KLarg * Forma(X); const V3 M = Base + Rumo * (Alto * S) + Lado * Dobra;
		const float Vivo = 0.34f * S; A[i] = M - Lado * (W * (1.f + Vivo * FMath::Sin(S * 7.1f - t * 1.25f + Fase * 31.f))); B[i] = M + Lado * (W * (1.f + Vivo * FMath::Sin(S * 8.7f - t * 1.05f + Fase * 53.f))); // cada beirada ondula do seu jeito: fogo não é simétrico
	}
	Faixa(K, MakeArrayView(A, N), MakeArrayView(B, N), bSol, 0.f, 1.f, -1.f, 3);
}
void ADKFogo::Lingua(const V3& Base, const V3& Rumo, float Alto, float Larg, float Fase, bool bSol)
{
	if (Alto < 0.02f || Larg < 0.004f) return; Sorte = FMath::Frac(Fase * 0.731f) * 7.f; const V3 R = Rumo.GetSafeNormal(1e-6f, Cima), Lado = V3::CrossProduct(R, Para(Base + R * (Alto * 0.4f))).GetSafeNormal(1e-6f, V3(1, 0, 0));
	Folha(0, Base, R, Lado, Alto * 1.12f, Larg, Fase, 0.f, 1.f, 1.45f, bSol); Folha(1, Base, R, Lado, Alto, Larg, Fase, 0.f, 0.86f, 1.f, bSol); Folha(2, Base, R, Lado, Alto, Larg, Fase, 0.02f, 0.55f, 0.62f, bSol); // com folga: o ar come boa parte da beirada
	if (Alto > 0.12f) Halo(Base + R * (Alto * 0.35f) - Para(Base) * (Alto * 0.3f), Alto * 0.8f, 0.17f / (1.f + Alto * 0.6f), bSol); // atrás da língua, para não lavar quem está perto dela
	if (Alto < 0.45f) return; // as maiores se partem: uma ponta menor sai do lado
	const float S = FMath::Frac(Fase * 3.7f) > 0.5f ? 1.f : -1.f, Onde = 0.24f + 0.16f * FMath::Frac(Fase * 9.1f); const V3 P = Base + R * (Alto * Onde) + Lado * (Larg * 0.55f * S), Q = (R + Lado * (0.55f * S)).GetSafeNormal(); const V3 L2 = V3::CrossProduct(Q, Para(P)).GetSafeNormal(1e-6f, Lado);
	Folha(0, P, Q, L2, Alto * 0.46f, Larg * 0.57f, Fase + 0.37f, 0.f, 1.f, 1.f, bSol); Folha(1, P, Q, L2, Alto * 0.46f, Larg * 0.57f, Fase + 0.37f, 0.f, 0.7f, 0.74f, bSol);
}
void ADKFogo::Cano(int32 K, TConstArrayView<V3> P, TConstArrayView<float> R, float Escala, bool bSol, const FLinearColor& Cor, float Brilho)
{
	constexpr int32 L = 10; const int32 N = P.Num(); if (N < 2) return; FCamada& C = Camadas[K]; V3 X = V3::ZeroVector; const int32 I0 = C.P.Num();
	float Larg = 0.004f, Anda = 0.f; for (int32 i = 0; i < N; i++) Larg = FMath::Max(Larg, R[i] * Escala); const FVector2D U1(1, K), U2(1, bSol ? 1 : 0);
	for (int32 i = 0; i < N; i++)
	{
		const int32 A = FMath::Max(i - 1, 0), B = FMath::Min(i + 1, N - 1); const V3 Vai = P[B] - P[A]; const V3 D = Vai.GetSafeNormal(1e-6f, Cima); X = X - D * V3::DotProduct(X, D); if (X.SizeSquared() < 1e-4f) { V3 Y; D.FindBestAxisVectors(X, Y); } X.Normalize(); const V3 Y = V3::CrossProduct(D, X);
		if (i) Anda += V3::Dist(P[i], P[i - 1]); const float Afina = (R[A] - R[B]) * Escala / FMath::Max(1e-4f, Vai.Size()); // onde ele afina, a parede olha para a ponta
		for (int32 k = 0; k <= L; k++) { const float G = UE_TWO_PI * k / L; const V3 F = X * FMath::Cos(G) + Y * FMath::Sin(G); Vertice(C, P[i] + F * (R[i] * Escala), (F + D * Afina).GetSafeNormal(1e-6f, F), Cor, FVector2D(static_cast<float>(k) / L, 0), U1, U2, FVector2D(Anda / Larg, K == 3 ? Brilho : Sorte)); }
	}
	for (int32 i = 0; i + 1 < N; i++) for (int32 k = 0; k < L; k++) { const int32 A = I0 + i * (L + 1) + k, B = A + 1, Q = L + 1; C.T.Append({ A, B, A + Q, B, B + Q, A + Q }); }
}
void ADKFogo::Tubo(TConstArrayView<V3> P, TConstArrayView<float> R, bool bSol) { constexpr float E[3] = { 1.18f, 0.86f, 0.5f }; for (int32 K = 0; K < 3; K++) Cano(K, P, R, E[K], bSol); }
void ADKFogo::Mancha(const V3& P, float Raio, float Fase, float Oco, bool bSol)
{
	const V3 F = Para(P); V3 X, Y; F.FindBestAxisVectors(X, Y); constexpr int32 N = 49; constexpr float E[3] = { 1.f, 0.8f, 0.54f }; V3 A[N], B[N]; Sorte = FMath::Frac(Fase * 0.731f) * 7.f;
	for (int32 K = 0; K < 3; K++)
	{
		for (int32 i = 0; i < N; i++)
		{
			const float G = UE_TWO_PI * i / (N - 1), Onda = 1.f + 0.13f * FMath::Sin(G * 5.f + Fase * 9.f + Relogio * 5.f) + 0.08f * FMath::Sin(G * 9.f - Fase * 13.f - Relogio * 8.f), R = Raio * E[K] * Onda; const V3 D = X * FMath::Cos(G) + Y * FMath::Sin(G);
			A[i] = P + D * (Raio * Oco * (1.f + 0.12f * (2 - K)) * FMath::Min(1.f, E[K] + 0.1f)); B[i] = P + D * FMath::Max(R, Raio * Oco * 1.02f);
		}
		Faixa(K, MakeArrayView(A, N), MakeArrayView(B, N), bSol, 0.f, 0.f, -FMath::Min(1.f, Oco * 2.5f), 4);
	}
}
void ADKFogo::Brasas(const V3& P, float Raio, float PorSegundo, float Sobe)
{
	const float Quer = PorSegundo * FMath::Min(DtAntes, 0.05f); int32 N = FMath::FloorToInt32(Quer); if (FMath::FRand() < Quer - N) N++;
	for (; N > 0 && Centelhas.Num() < MaxCentelhas; N--) Centelhas.Add({ P + V3(Ale(-1.f, 1.f), Ale(-1.f, 1.f), Ale(-0.4f, 0.8f)) * Raio, V3(Ale(-0.5f, 0.5f), Ale(-0.5f, 0.5f), Ale(0.6f, 1.3f)) * Sobe, Ale(0.008f, 0.02f), 0.f, Ale(0.5f, 1.2f), Ale(0.f, 10.f) });
}
void ADKFogo::Centelha(const FCentelha& C)
{
	const float q = C.T / C.Vida, Brilha = (1.f - q * q) * (0.75f + 0.25f * FMath::Sin(C.T * 37.f + C.Fase * 9.f)); const V3 F = Para(C.P), Y = (C.Vel - F * V3::DotProduct(C.Vel, F)).GetSafeNormal(1e-6f, Cima), X = V3::CrossProduct(Y, F).GetSafeNormal(1e-6f, V3(1, 0, 0)); const float Longa = C.Tam * (1.3f + 0.35f * FMath::Min(4.f, C.Vel.Size())); // esticada no rumo em que voa
	FCamada& D = Camadas[3]; const int32 I = D.P.Num(); for (int32 k = 0; k < 4; k++) { const float A = k & 1 ? 1.f : -1.f, B = k & 2 ? 1.f : -1.f; Vertice(D, C.P + X * (A * C.Tam) + Y * (B * Longa), Cima, FLinearColor::White, FVector2D(A, B), FVector2D(5, 3), FVector2D(Brilha, 0), FVector2D(1.f - q, 0)); }
	D.T.Append({ I, I + 1, I + 2, I + 1, I + 3, I + 2 });
}

/* ---------- a espada ---------- */
void ADKFogo::Lamina(int32 Quem, const V3& Base, const V3& Ponta, const V3& Vel, bool bRisca, float Forca, float Dt, bool bSol, bool bPerto)
{
	const V3 Fio = (Ponta - Base).GetSafeNormal(1e-6f, Cima), Vai = Cima * 0.75f + Fio * 0.55f - Vel * 0.05f; const float K = bPerto ? 0.4f : 1.f; const int32 N = Forca > 0.7f ? 14 : 10;
	if (Forca > 0.12f && !bRisca) // uma bainha de fogo colada no fio, para a chama ser uma só; as línguas saem dela
	{
		constexpr int32 M = 16; constexpr float E[3] = { 1.35f, 0.95f, 0.57f }; const V3 L = V3::CrossProduct(Fio, Para(FMath::Lerp(Base, Ponta, 0.5f))).GetSafeNormal(1e-6f, Cima), S = V3::DotProduct(L, Vai) < 0.f ? -L : L; const float W0 = (0.018f + 0.018f * FMath::Min(Forca, 1.6f)) * (bPerto ? 0.6f : 1.f); V3 A[M], B[M]; Sorte = 1.7f + Quem;
		for (int32 k = 0; k < 3; k++)
		{
			for (int32 i = 0; i < M; i++) { const float s = static_cast<float>(i) / (M - 1), W = W0 * (1.f + 0.34f * FMath::Sin(s * 19.f - Relogio * 13.f) + 0.2f * FMath::Sin(s * 43.f - Relogio * 21.f)) * E[k] * FMath::Min(1.f, s * 14.f + 0.25f) * FMath::Pow(FMath::Min(1.f, (1.f - s) * 7.f), 0.7f); const V3 Q = FMath::Lerp(Base, Ponta, s) + S * (W0 * 0.5f * (1.f - 0.2f * k) * (1.f + 0.5f * FMath::Sin(s * 11.f - Relogio * 9.f))); A[i] = Q - S * W; B[i] = Q + S * W; }
			Faixa(k, MakeArrayView(A, M), MakeArrayView(B, M), bSol, 0.f, 0.55f);
		}
	}
	if (Forca > 0.12f && !bRisca) for (int32 i = 0; i < N; i++) { const float U = 0.1f + 0.9f * i / (N - 1), F = 0.13f * i + Quem * 0.41f, Pulsa = 0.78f + 0.4f * FMath::Sin(Relogio * 11.f + i * 2.3f); Lingua(FMath::Lerp(Base, Ponta, U), Vai, (0.07f + 0.27f * FMath::Min(Forca, 1.6f)) * Pulsa * K * (0.7f + 0.5f * U), (0.022f + 0.042f * FMath::Min(Forca, 1.6f)) * K, F, bSol); }
	TArray<FAmostra>& H = Cortes[Quem]; for (FAmostra& A : H) A.T += Dt; H.RemoveAll([](const FAmostra& A) { return A.T > DURA_CORTE; });
	if (bRisca && Dt > 0.f) { const bool bNova = !bCortava[Quem] || !H.Num() || V3::Dist(H.Last().P, Ponta) > 3.2f; H.Add({ Base, Ponta, 0.f, bNova }); if (H.Num() > 48) H.RemoveAt(0); }
	if (Dt > 0.f) bCortava[Quem] = bRisca; Rastro(Quem, bSol);
}
/** a faixa de fogo no caminho do corte: larga onde a lâmina acabou de passar, cada vez mais fina para trás, com línguas que escapam da beirada de fora */
void ADKFogo::Rastro(int32 Quem, bool bSol)
{
	const TArray<FAmostra>& H = Cortes[Quem]; const int32 M = H.Num(); int32 De = 0;
	while (De < M)
	{
		int32 Ate = De + 1; while (Ate < M && !H[Ate].bNova) Ate++; const int32 N = Ate - De; if (N < 2) { De = Ate; continue; }
		TArray<V3, TInlineAllocator<200>> B, P; TArray<float, TInlineAllocator<200>> T; constexpr int32 S = 4;
		for (int32 i = 0; i < N - 1; i++) for (int32 k = 0; k < S + (i == N - 2 ? 1 : 0); k++)
		{
			const FAmostra &A0 = H[De + FMath::Max(i - 1, 0)], &A1 = H[De + i], &A2 = H[De + i + 1], &A3 = H[De + FMath::Min(i + 2, N - 1)]; const float U = static_cast<float>(k) / S;
			B.Add(Perto(A0.B, A1.B, A2.B, A3.B, U)); P.Add(Perto(A0.P, A1.P, A2.P, A3.P, U)); T.Add(FMath::Lerp(A1.T, A2.T, U) / DURA_CORTE);
		}
		constexpr float Dentro[3] = { 0.12f, 0.36f, 0.6f }, Fora[3] = { 1.16f, 1.04f, 0.94f }; const int32 Q = B.Num(); TArray<V3, TInlineAllocator<200>> X, Y; X.SetNumUninitialized(Q); Y.SetNumUninitialized(Q);
		for (int32 K = 0; K < 3; K++)
		{
			for (int32 i = 0; i < Q; i++) { const float q = FMath::Clamp(T[i], 0.f, 1.f), Onda = 0.05f * FMath::Sin(i * 1.15f + K * 1.9f + Relogio * 13.f), O = Fora[K] + Onda, D = FMath::Lerp(Dentro[K], O, FMath::Pow(q, 1.15f + 0.25f * (2 - K)) * (K == 2 ? 1.f : 0.97f)); X[i] = FMath::Lerp(B[i], P[i], FMath::Min(D, O)); Y[i] = FMath::Lerp(B[i], P[i], O); }
			Faixa(K, X, Y, bSol, 0.9f, 0.1f); // o que ficou para trás se desfaz
		}
		float Andou = 0.3f; int32 Vez = 0; for (int32 i = 1; i < Q; i++) // as línguas da beirada, uma a cada palmo e meio
		{
			const V3 D = P[i] - P[i - 1]; Andou += D.Size(); if (Andou < 0.34f) continue; Andou = 0.f; const float q = FMath::Clamp(T[i], 0.f, 1.f), Vive = FMath::Sin(UE_PI * FMath::Min(1.f, 0.22f + q * 0.78f)); if (Vive < 0.1f) continue;
			const V3 Sai = (P[i] - B[i]).GetSafeNormal(1e-6f, Cima); Lingua(P[i] - Sai * 0.12f, Sai * 0.62f - D.GetSafeNormal() * 1.f + Cima * 0.25f, (0.42f + 0.34f * FMath::Frac(Vez * 0.618f)) * Vive, 0.13f * Vive, 0.19f * Vez + Quem, bSol); Vez++;
		}
		De = Ate;
	}
}
void ADKFogo::Gigante(const V3& Base, const V3& Dir, float Comp)
{
	if (Comp < 0.2f) return; const V3 D = Dir.GetSafeNormal(1e-6f, Cima), L = V3::CrossProduct(D, Para(Base + D * (Comp * 0.4f))).GetSafeNormal(1e-6f, V3(1, 0, 0)); constexpr int32 N = 18; V3 P[N]; float R[N];
	for (int32 i = 0; i < N; i++) { const float s = static_cast<float>(i) / (N - 1); P[i] = Base + D * (Comp * s) + L * (0.02f * Comp * s * FMath::Sin(s * 9.f - Relogio * 15.f)); R[i] = (0.05f + 0.05f * Comp * FMath::Min(1.f, s * 5.f)) * FMath::Pow(1.f - s, 0.55f) + 0.004f; } Tubo(MakeArrayView(P, N), MakeArrayView(R, N), true);
	for (int32 i = 1; i < N - 1; i++) { const float s = static_cast<float>(i) / (N - 1), Lado = i % 2 ? 1.f : -1.f; Lingua(P[i] + L * (R[i] * 0.6f * Lado), D + L * (0.42f * Lado), Comp * (0.1f + 0.07f * FMath::Frac(i * 0.618f)) * (1.f - 0.4f * s), Comp * 0.018f, 0.31f * i, true); }
}
void ADKFogo::Roda(const V3& O, const V3& Eixo, float Raio, float Giro, float Forca, bool bSol)
{
	V3 A, B; Eixo.GetSafeNormal(1e-6f, V3(1, 0, 0)).FindBestAxisVectors(A, B); const float R = Raio * FMath::Clamp(Forca, 0.f, 1.f); if (R < 0.1f) return; auto Em = [&](float G, float r) { return O + (A * FMath::Cos(G) + B * FMath::Sin(G)) * r; };
	constexpr int32 N = 41; V3 X[N], Y[N]; constexpr float De[3] = { 0.84f, 0.89f, 0.93f }, Ate[3] = { 1.05f, 1.01f, 0.975f };
	for (int32 K = 0; K < 3; K++) { for (int32 i = 0; i < N; i++) { const float G = UE_TWO_PI * i / (N - 1), W = 0.022f * FMath::Sin(G * 7.f - Giro * 2.f + K); X[i] = Em(G, R * (De[K] - W)); Y[i] = Em(G, R * (Ate[K] + W)); } Faixa(K, MakeArrayView(X, N), MakeArrayView(Y, N), bSol); }
	constexpr int32 J = 15; const int32 Bracos = bSol ? 4 : 3; for (int32 b = 0; b < Bracos; b++) for (int32 K = 0; K < 3; K++) // as pás: meias-luas que afinam para trás; o meio fica aberto
	{
		constexpr float Meia[3] = { 0.2f, 0.135f, 0.07f }; for (int32 i = 0; i < J; i++) { const float s = static_cast<float>(i) / (J - 1), G = Giro + b * UE_TWO_PI / Bracos - s * 1.75f, C = FMath::Lerp(0.74f, 0.86f, s), W = Meia[K] * FMath::Pow(1.f - s, 0.8f) * FMath::Min(1.f, s * 9.f + 0.15f); X[i] = Em(G, R * (C - W)); Y[i] = Em(G, R * (C + W)); }
		Faixa(K, MakeArrayView(X, J), MakeArrayView(Y, J), bSol);
	}
	const int32 L = bSol ? 18 : 13; for (int32 i = 0; i < L; i++) { const float G = Giro * 0.55f + UE_TWO_PI * i / L; const V3 Sai = Em(G, 1.f) - O, Atras = A * FMath::Sin(G) - B * FMath::Cos(G); Lingua(Em(G, R * 0.98f), Sai * 0.55f + Atras, R * (0.2f + 0.1f * FMath::Frac(i * 0.618f)), R * 0.06f, 0.23f * i, bSol); }
}
void ADKFogo::Crescente(const V3& P, const V3& Vel, float Tam, float Idade, float Deita, bool bSol)
{
	const V3 D = Vel.GetSafeNormal(1e-6f, V3(1, 0, 0)), L = V3(-D.Y, D.X, 0).GetSafeNormal(1e-6f, V3(0, 1, 0)), U = V3::CrossProduct(D, L), A = L * FMath::Cos(Deita) + U * FMath::Sin(Deita); const float R = Tam * FMath::Min(1.f, 0.35f + Idade * 7.f);
	constexpr int32 N = 11; V3 Q[N]; float W[N]; for (int32 i = 0; i < N; i++) { const float s = -1.f + 2.f * i / (N - 1); Q[i] = P + A * (R * s) - D * (R * 0.8f * s * s); W[i] = R * 0.2f * FMath::Pow(FMath::Max(0.f, 1.f - s * s), 0.7f) + 0.004f; }
	Tubo(MakeArrayView(Q, N), MakeArrayView(W, N), bSol); for (int32 i = 1; i < N - 1; i++) Lingua(Q[i], -D + A * (0.25f * (i - N / 2) / N), R * (0.75f + 0.35f * FMath::Frac(i * 0.618f)) * (0.5f + W[i] / (R * 0.4f)), R * 0.13f, 0.27f * i + Deita, bSol);
}

/* ---------- em volta do corpo ---------- */
void ADKFogo::Aura(const V3& Pes, float Alto, float Forca, float Giro, const V3& Vel, bool bSol)
{
	if (Forca < 0.03f) return; const V3 F = Para(Pes + Cima * (Alto * 0.5f)); const int32 N = 11;
	for (int32 i = 0; i < N; i++)
	{
		const float G = Giro * 0.5f + UE_TWO_PI * i / N, Sorte = FMath::Frac(i * 0.618f + 0.2f), R = 0.42f + 0.22f * Sorte; const V3 D(FMath::Cos(G), FMath::Sin(G), 0); const float Atras = FMath::Clamp(0.5f - V3::DotProduct(D, V3(F.X, F.Y, 0).GetSafeNormal()) * 1.4f, 0.f, 1.f); // 1 atrás do corpo, 0 na frente dele
		const V3 B = Pes + D * R - F * (0.22f * Atras) + Cima * 0.03f; Lingua(B, Cima + D * 0.12f - Vel * 0.045f, Alto * (0.18f + (0.55f + 0.55f * Sorte) * Atras) * Forca, (0.07f + 0.13f * Atras) * (0.6f + 0.4f * Forca), 0.31f * i, bSol);
	}
	Brasas(Pes + Cima * (Alto * 0.35f), 0.55f, 9.f * Forca, 1.5f);
}
void ADKFogo::Coroa(const V3& Meio, const V3& Frente, float Raio, float Forca, float Giro)
{
	if (Forca < 0.04f) return; const V3 F = V3(Frente.X, Frente.Y, 0).GetSafeNormal(1e-6f, V3(1, 0, 0)), S(-F.Y, F.X, 0); const float R = Raio * (0.7f + 0.3f * FMath::Min(1.f, Forca)); auto Em = [&](float G, float r) { return Meio + (S * FMath::Cos(G) + Cima * FMath::Sin(G)) * r; };
	constexpr int32 N = 31; V3 X[N], Y[N]; constexpr float De[3] = { 0.93f, 0.955f, 0.975f }, Ate[3] = { 1.07f, 1.045f, 1.02f }; // um anel fino, aberto embaixo, por trás dos ombros e da cabeça
	for (int32 K = 0; K < 3; K++) { for (int32 i = 0; i < N; i++) { const float s = static_cast<float>(i) / (N - 1), G = FMath::Lerp(-0.62f, UE_PI + 0.62f, s), P = FMath::Min(1.f, FMath::Min(s, 1.f - s) * 7.f), M = (De[K] + Ate[K]) * 0.5f; X[i] = Em(G, R * FMath::Lerp(M, De[K], P)); Y[i] = Em(G, R * FMath::Lerp(M, Ate[K], P)); } Faixa(K, MakeArrayView(X, N), MakeArrayView(Y, N), true); }
	constexpr int32 L = 11; for (int32 i = 0; i < L; i++) { const float G = FMath::Lerp(-0.45f, UE_PI + 0.45f, static_cast<float>(i) / (L - 1)), Pulsa = 0.8f + 0.2f * FMath::Sin(Giro * 2.f + i * 1.7f); const V3 Sai = Em(G, 1.f) - Meio; Lingua(Em(G, R), Sai + Cima * 0.3f - F * 0.25f, R * (i % 2 ? 0.34f : 0.52f) * Pulsa * FMath::Min(1.4f, Forca), R * 0.075f, 0.37f * i, true); }
}
void ADKFogo::Sol(const V3& P, float Raio, float Forca)
{
	const float R = Raio * FMath::Clamp(Forca, 0.f, 1.f); if (R < 0.05f) return; const V3 F = Para(P); V3 X, Y; F.FindBestAxisVectors(X, Y);
	constexpr int32 N = 26; for (int32 i = 0; i < N; i++) { const float G = UE_TWO_PI * i / N + Relogio * 0.12f; const V3 D = X * FMath::Cos(G) + Y * FMath::Sin(G); Lingua(P + D * (R * 0.82f), D + (Y * FMath::Cos(G) - X * FMath::Sin(G)) * 0.35f, R * (i % 2 ? 0.42f : 0.72f), R * 0.13f, 0.29f * i, true); }
	Mancha(P, R, 0.3f, 0.f, true);
}
void ADKFogo::Feixe(const V3& De, const V3& Dir, float Comp, float Larg, bool bSol)
{
	const float Ate = FMath::Min(Comp, 55.f); V3 A, B; Dir.FindBestAxisVectors(A, B); constexpr int32 N = 30; V3 P[N]; float R[N];
	for (int32 k = 0; k < 2; k++) { for (int32 i = 0; i < N; i++) { const float s = static_cast<float>(i) / (N - 1), Z = Ate * s, G = Z * 0.62f - Relogio * 16.f + k * UE_PI, r = (0.32f + 0.4f * FMath::Min(1.f, Z / 8.f)) * (0.7f + 0.5f * Larg); P[i] = De + Dir * Z + (A * FMath::Cos(G) + B * FMath::Sin(G)) * r; R[i] = (0.13f + 0.1f * FMath::Min(1.f, Z / 6.f)) * FMath::Min(1.f, s * 8.f + 0.2f) * FMath::Min(1.f, (1.f - s) * 6.f + 0.05f); } Tubo(MakeArrayView(P, N), MakeArrayView(R, N), bSol); }
	for (int32 i = 0; i < 26; i++) { const float Z = Ate * FMath::Frac(i * 0.0385f + Relogio * 0.9f), G = i * 2.4f; const V3 D = A * FMath::Cos(G) + B * FMath::Sin(G); Lingua(De + Dir * Z + D * 0.25f, D * 0.5f - Dir, 0.7f + 0.05f * Z, 0.14f + 0.006f * Z, 0.17f * i, bSol); }
	Mancha(De + Dir * 0.3f, 0.42f, 0.4f, 0.f, bSol); Brasas(De + Dir * (Ate * FMath::FRand()), 0.6f, 26.f, 1.6f);
}

/* ---------- o que vive sozinho ---------- */
void ADKFogo::Solta(const V3& P, const V3& Vel, const V3& Rumo, float Alto, float Larg, float Vida, bool bSol)
{
	if (Soltas.Num() >= MaxSoltas) Soltas.RemoveAt(0, 1, EAllowShrinking::No); Soltas.Add({ P, Vel, Rumo.GetSafeNormal(1e-6f, Cima), Alto, Larg, 0.f, Vida, FMath::FRand() * 10.f, 0, bSol });
}
void ADKFogo::Golpe(const V3& P, float Tam, float Quantas)
{
	if (Quantas >= 1.f && Quantas <= 6.f) // fogo que fica: línguas em pé, do tamanho pedido
	{
		for (int32 i = 0; i < (Quantas > 3.f ? 2 : 1); i++) Solta(P + V3(Ale(-0.4f, 0.4f), Ale(-0.4f, 0.4f), Ale(-0.35f, 0.f)) * Tam, Cima * 0.7f, Cima + V3(Ale(-0.25f, 0.25f), Ale(-0.25f, 0.25f), 0), Tam * Ale(1.2f, 1.9f), Tam * Ale(0.24f, 0.36f), Ale(0.3f, 0.5f)); return;
	}
	const float K = FMath::Clamp(Tam, 0.35f, 9.f); const int32 N = K < 1.f ? 7 : 11; const V3 F = Para(P); V3 X, Y; F.FindBestAxisVectors(X, Y); const float G0 = Ale(0.f, UE_TWO_PI); // o estouro: uma estrela de línguas virada para a câmera, com uma mancha no meio que se abre em anel
	for (int32 i = 0; i < N; i++) { const float G = G0 + UE_TWO_PI * (i + Ale(-0.25f, 0.25f)) / N; const V3 D = (X * FMath::Cos(G) + Y * FMath::Sin(G) + F * Ale(-0.2f, 0.45f) + Cima * 0.25f).GetSafeNormal(); Solta(P + D * (K * 0.16f), D * (K * 2.4f), D, K * Ale(0.7f, 1.25f), K * Ale(0.12f, 0.19f), Ale(0.2f, 0.34f) + 0.03f * K); }
	Soltas.Add({ P, V3::ZeroVector, Cima, K * 0.72f, 0.f, 0.f, 0.24f + 0.03f * K, FMath::FRand() * 10.f, 1, false });
}
void ADKFogo::Pilar(const V3& P, float Alto, float Boca, float Vida) { Soltas.Add({ P, V3::ZeroVector, Cima, Alto, Boca, 0.f, Vida, FMath::FRand() * 10.f, 2, false }); }

/* ---------- os poderes ---------- */
/** o corpo que veste o tigre Obj das regras: o que já era dele, um livre ou um novo */
FDKTigre* ADKFogo::Jaula(uint64 Obj)
{
	if (!ModeloTigre) return nullptr;
	for (FDKTigre& X : Tigres) if (X.Obj == Obj) return &X;
	FDKTigre* T = Tigres.FindByPredicate([](const FDKTigre& X) { return !X.Obj; });
	if (!T)
	{
		T = &Tigres.AddDefaulted_GetRef(); USkeletalMeshComponent* const M = NewObject<USkeletalMeshComponent>(this); T->Malha = M;
		M->SetupAttachment(RootComponent); M->SetUsingAbsoluteLocation(true); M->SetUsingAbsoluteRotation(true); M->SetUsingAbsoluteScale(true); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCastShadow(false); M->SetReceivesDecals(false); M->bAffectDistanceFieldLighting = false; M->bAffectDynamicIndirectLighting = false; M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; M->BoundsScale = 2.f; M->bForceMipStreaming = true;
		M->SetSkeletalMeshAsset(ModeloTigre); M->SetAnimInstanceClass(UDKAnim::StaticClass()); M->SetVisibility(false); M->RegisterComponent();
		auto Veste = [M](const TCHAR* Nome) { UMaterialInterface* const X = DK::Material(Nome); const int32 i = M->GetMaterialIndex(Nome); return X && i != INDEX_NONE ? M->CreateDynamicMaterialInstance(i, X) : nullptr; };
		T->Corpo = Veste(TEXT("M_Tigre")); T->Chama = Veste(TEXT("M_Tigre_Chama")); if (!T->Corpo || !T->Chama) Faltando++;
	}
	T->Obj = Obj; T->Pula = T->Inclina = 0.f; T->Antes = V3::ZeroVector; return T;
}
void ADKFogo::Tigre(const dk::BrasaE& B, const V3& P, float Some, float Entre, float Dt)
{
	FDKTigre* const T = Jaula(B.obj); if (!T) return; const bool bNovo = T->Antes.IsZero(), bSol = B.grande; T->bVivo = true;
	const V3 F = V3(DK::Dir(B.dir)).GetSafeNormal(1e-6f, V3(1, 0, 0)); const float t = static_cast<float>(B.t) + Entre / 60.f, Nasce = FMath::Min(1.f, 0.12f + t * 4.5f) * Some, E = (bSol ? 1.6f : 1.72f) * (0.55f + 0.45f * Suave(0.f, 0.22f, t));
	// no bote ele estica: as patas da frente sobem com as garras abertas e a boca ruge. O corpo aponta para onde vai, no salto e na ladeira
	const float Quer = Suave(0.12f, 1.1f, static_cast<float>(B.alto)); T->Pula = bNovo ? Quer : FMath::Lerp(T->Pula, Quer, DK::Amort(11.f, Dt));
	if (!bNovo && Dt > 0.f) { const V3 D = P - T->Antes; const float Chao = V3(D.X, D.Y, 0).Size(); if (Chao > 0.02f) T->Inclina = FMath::Lerp(T->Inclina, FMath::Clamp(FMath::Atan2(D.Z, Chao), -0.5f, 0.7f), DK::Amort(9.f, Dt)); }
	T->Antes = P; const V3 Frente = (F * FMath::Cos(T->Inclina) + Cima * FMath::Sin(T->Inclina)).GetSafeNormal();
	const FTransform Corpo(FRotationMatrix::MakeFromYZ(FVector(Frente), FVector(Cima)).ToQuat(), FVector(P) * 100.0, FVector(E)); // a frente do modelo é +Y
	T->Malha->SetWorldTransform(Corpo); if (!T->Malha->IsVisible()) T->Malha->SetVisibility(true);
	const float Passada = FMath::Frac(t * 3.2f + Conta(B.obj));
	if (UDKAnim* const A = Cast<UDKAnim>(T->Malha->GetAnimInstance())) // quem conta o tempo é a regra: pausa e câmera lenta valem para ele
	{
		auto Camada = [](UAnimSequence* Clipe, float Parte, float Peso) { FDKCamada C; C.Anim = Clipe; C.Tempo = Parte * Clipe->GetPlayLength(); C.Ritmo = 0.f; C.Peso = Peso; C.Mistura = 1e6f; C.bLaco = true; return C; };
		A->Camadas.Reset(); A->Camadas.Add(Camada(Galope, Passada, 1.f)); if (T->Pula > 0.005f) A->Camadas.Add(Camada(Salto, FMath::Frac(t * 1.1f), T->Pula));
	}
	for (UMaterialInstanceDynamic* M : { T->Corpo.Get(), T->Chama.Get() }) if (M) { M->SetScalarParameterValue("t", FMath::Fmod(Relogio, 600.f)); M->SetScalarParameterValue("nasce", Nasce); M->SetScalarParameterValue("sol", bSol ? 1.f : 0.f); }
	if (T->Chama) { T->Chama->SetScalarParameterValue("Tam", E); T->Chama->SetVectorParameterValue("Vento", FLinearColor(-Frente.X, -Frente.Y, -Frente.Z, 0.95f)); }
	// por cima das labaredas presas no pelo, as línguas grandes do fogo do Mario: na ponta da cauda, nas patas e no dorso
	auto Osso = [&](FName Nome) { return V3(Corpo.TransformPosition(T->Malha->GetSocketTransform(Nome, RTS_Component).GetLocation()) * 0.01); };
	const float G = E * Nasce; if (bNovo || G < 0.08f) return; // no primeiro quadro os ossos ainda são os de outra corrida
	Lingua(Osso("tail_09"), -Frente + Cima * 0.3f, 0.62f * G, 0.12f * G, 0.4f, bSol); Lingua(Osso("tail_06"), -Frente + Cima * 0.5f, 0.42f * G, 0.10f * G, 0.9f, bSol);
	int32 i = 0; for (const FName Pata : { FName("hand_L"), FName("hand_R"), FName("foot_L"), FName("foot_R") }) { Lingua(Osso(Pata), -Frente + Cima * 0.35f, 0.34f * G, 0.075f * G, 0.3f * i + 0.13f, bSol); i++; }
	for (const FName Dorso : { FName("neck_02"), FName("spine_05"), FName("spine_03"), FName("pelvis") }) { Lingua(Osso(Dorso) + Cima * (0.07f * E), -Frente * 0.9f + Cima * 0.75f, 0.44f * G, 0.11f * G, 0.21f * i, bSol); i++; }
	Halo(P + Cima * (0.75f * E), 1.35f * E, 0.16f * Nasce, bSol); Brasas(P + Cima * (0.8f * E) - F * (0.5f * E), 0.45f * E, 22.f * Some, 1.2f);
	if (B.alto < 0.3 && Some > 0.9f && FMath::FRand() < DtAntes * 15.f) Solta(P + V3(-F.Y, F.X, 0) * Ale(-0.3f, 0.3f) - F * Ale(0.f, 0.6f), V3::ZeroVector, Cima - F * 0.3f, Ale(0.3f, 0.6f), Ale(0.07f, 0.12f), Ale(0.35f, 0.6f), bSol); // onde ele pisa o chão fica aceso um instante
}
void ADKFogo::Mare(const dk::BrasaE& B, const V3& P, float Some)
{
	const V3 F = V3(DK::Dir(B.dir)).GetSafeNormal(1e-6f, V3(1, 0, 0)), S(-F.Y, F.X, 0); const float Nasce = Suave(0.f, 0.28f, static_cast<float>(B.t)), Alto = 3.7f * Nasce * Some, Meia = static_cast<float>(B.larg) * 0.5f, Sorte = Conta(B.obj) * 5.f; if (Alto < 0.05f) return;
	for (int32 Fila = 0; Fila < 3; Fila++) // três fileiras: a crista, que se dobra para a frente, e duas mais baixas atrás
	{
		const int32 N = 9 - Fila; for (int32 i = 0; i < N; i++)
		{
			const float u = N > 1 ? -1.f + 2.f * i / (N - 1) : 0.f, H = Alto * (1.f - 0.42f * u * u) * (Fila ? 0.62f - 0.2f * (Fila - 1) : 1.f) * (0.82f + 0.18f * FMath::Sin(Relogio * 7.f + i * 2.1f + Sorte)); const V3 Pe = P + S * (u * Meia) - F * (Fila * 0.95f + 0.7f * u * u);
			Lingua(Pe, Cima + F * (Fila ? -0.15f : 0.42f) + S * (0.18f * u), H, 0.5f - 0.07f * Fila, 0.27f * i + Fila * 0.4f + Sorte, B.grande);
		}
	}
	constexpr int32 N = 9; V3 Q[N]; float R[N]; for (int32 i = 0; i < N; i++) { const float u = -1.f + 2.f * i / (N - 1); Q[i] = P + S * (u * Meia * 1.05f) + F * (0.35f - 0.7f * u * u) + Cima * (0.32f * Nasce); R[i] = 0.34f * Nasce * Some * FMath::Pow(1.f - u * u * 0.98f, 0.5f) + 0.004f; } Tubo(MakeArrayView(Q, N), MakeArrayView(R, N), B.grande); // o rolo de fogo no pé da onda
	Brasas(P + S * (Meia * Ale(-0.9f, 0.9f)) + Cima * (Alto * 0.5f), 0.5f, 34.f * Nasce * Some, 2.2f);
}
void ADKFogo::Coluna(const dk::BrasaE& B, const V3& P, float Some, float Alto)
{
	const float t = static_cast<float>(B.t), Avisa = static_cast<float>(dk::BrasaE::AVISA), R = static_cast<float>(B.larg), Sorte = Conta(B.obj) * 5.f; if (t < 0.f) return;
	if (t < Avisa) { const float q = t / Avisa; constexpr int32 N = 12; for (int32 i = 0; i < N; i++) { const float G = UE_TWO_PI * i / N + t * 5.f; const V3 D(FMath::Cos(G), FMath::Sin(G), 0); Lingua(P + D * (R * (1.25f - 0.35f * q)) + Cima * 0.03f, Cima - D * 0.4f, 0.25f + 0.6f * q * q, 0.09f, 0.3f * i, B.grande); } return; } // o chão avisa: uma roda de línguas baixas que se fecha
	const float u = (t - Avisa) / 0.62f, Sobe = 1.f - FMath::Square(1.f - FMath::Min(1.f, u * 3.2f)), Fina = (1.f - Suave(0.45f, 1.f, u)) * Some, H = Alto * Sobe; if (Fina < 0.02f) return;
	constexpr int32 N = 12; V3 Q[N]; float W[N]; for (int32 i = 0; i < N; i++) { const float s = static_cast<float>(i) / (N - 1); Q[i] = P + Cima * (H * s) + V3(FMath::Sin(s * 5.f - Relogio * 12.f + Sorte), FMath::Cos(s * 4.3f - Relogio * 10.f), 0) * (0.22f * s); W[i] = R * Fina * (0.62f - 0.16f * s + 0.1f * FMath::Sin(s * 14.f - Relogio * 26.f)) * FMath::Min(1.f, (1.f - s) * 5.f + 0.02f); } Tubo(MakeArrayView(Q, N), MakeArrayView(W, N), B.grande);
	for (int32 k = 0; k < 2; k++) { constexpr int32 M = 18; V3 X[M]; float Y[M]; for (int32 i = 0; i < M; i++) { const float s = static_cast<float>(i) / (M - 1), G = s * 9.f - Relogio * 14.f + k * UE_PI; X[i] = P + Cima * (H * 0.92f * s) + V3(FMath::Cos(G), FMath::Sin(G), 0) * (R * Fina * (0.95f - 0.25f * s)); Y[i] = 0.16f * R * Fina * FMath::Sin(UE_PI * FMath::Min(1.f, s + 0.06f)) + 0.003f; } Tubo(MakeArrayView(X, M), MakeArrayView(Y, M), B.grande); } // duas faixas enroladas nela
	for (int32 i = 0; i < 10; i++) { const float G = UE_TWO_PI * i / 10.f + Sorte; const V3 D(FMath::Cos(G), FMath::Sin(G), 0); Lingua(P + D * (R * 0.6f * Fina), Cima + D * 0.55f, (1.6f + 1.5f * FMath::Frac(i * 0.618f)) * Fina * FMath::Min(1.f, Sobe + 0.2f), 0.34f * Fina, 0.3f * i + Sorte, B.grande); }
	for (int32 i = 0; i < 5; i++) Lingua(Q[N - 1 - i % 3] - Cima * 0.6f, Cima + V3(FMath::Sin(i * 1.3f), FMath::Cos(i * 1.3f), 0) * 0.45f, 2.f * Fina, 0.4f * Fina, 0.41f * i, B.grande);
	Brasas(P + Cima * (H * FMath::FRand() * 0.7f), R * 0.7f, 40.f * Fina, 3.f);
}
void ADKFogo::DaCena(const dk::Partida& Luta)
{
	const dk::Cena* C = Luta.cena.get(); if (!C) return; const float U = static_cast<float>(Luta.entre);
	if (C->qual == dk::Cena::purgatorio && C->fera.visivel) // o dragão arde: a crista, a crina e a cauda soltam labaredas para trás
	{
		const dk::Fera F = dk::Fera::entre(C->feraAntes, C->fera, U); const float K = static_cast<float>(F.esc * F.a * F.nasce); const dk::Eixos Raiz = F.raiz(), Cranio = Raiz * F.cranio(); if (K < 0.05f) return;
		auto Sai = [&](const dk::Eixos& E, const dk::V& De, const dk::V& Vai, float Alto, float Larg, float Fase) { Lingua(V3(DK::Dir(E.ponto(De))), V3(DK::Dir(E.dir(Vai))), Alto * K, Larg * K, Fase); };
		for (int32 i = 1; i < dk::Fera::ESPINHOS; i += 2) { const double R = dk::Fera::grossura(0.5 + i * 0.36); const float q = FMath::Frac(i * 0.618f); Sai(Raiz * F.preso(i), { 0.05 * (q - 0.5), R * 1.05, 0 }, { 0.25 * (q - 0.5), 0.75, -1 }, (0.62f + 0.4f * q) * static_cast<float>(0.5 + R * 1.4), 0.085f + 0.05f * q, 0.29f * i); }
		for (int32 i = 0; i < 8; i++) { const double g = -0.7 + i * 0.63, q = FMath::Frac(i * 0.618); Sai(Cranio, { 0.24 * std::cos(g), 0.06 + 0.24 * std::sin(g), -0.35 }, { 0.5 * std::cos(g), 0.5 * std::sin(g) + 0.15, -1 }, static_cast<float>(0.75 + 0.4 * q), 0.12f, 0.37f * i); }
		for (int32 i = 0; i < 3; i++) Sai(Raiz * F.preso(dk::Fera::PRESOS - 1), { 0, 0.12 * (i - 1), -0.7 }, { 0, 0.45 * (i - 1), -1 }, 1.05f, 0.13f, 0.43f * i);
	}
	if (C->qual != dk::Cena::alvorada) return;
	for (const auto& Q : C->petalas) // cada corte deixa uma pétala atravessada no céu: uma faixa curva, gorda no meio
	{
		const float t = static_cast<float>(Q.t), Abre = Suave(0.f, 0.12f, t), K = Abre * static_cast<float>(C->flor) * (0.92f + 0.08f * FMath::Sin(Relogio * 9.f + static_cast<float>(Q.fase))); if (K < 0.02f) continue; constexpr int32 N = 17; V3 P[N]; float R[N]; const V3 A(DK::Dir(Q.de)), B(DK::Dir(Q.ate)), D(DK::Dir(Q.curva));
		for (int32 i = 0; i < N; i++) { const float s = static_cast<float>(i) / (N - 1) * FMath::Max(0.05f, Abre); P[i] = FMath::Lerp(A, B, s) + D * (4.f * s * (1.f - s)); R[i] = 0.62f * K * FMath::Pow(FMath::Max(0.f, FMath::Sin(UE_PI * s)), 0.8f) + 0.004f; } Tubo(MakeArrayView(P, N), MakeArrayView(R, N), true);
		for (int32 i = 2; i < N - 1; i += 2) { const V3 Vai = (P[i] - P[i - 1]).GetSafeNormal(); Lingua(P[i], Cima * 0.7f - Vai * 0.8f + D.GetSafeNormal() * 0.5f, 1.9f * K, 0.3f * K, 0.19f * i + static_cast<float>(Q.fase), true); }
	}
	if (C->solNasce > 0.01) { dk::V P = C->solAntes; P.rumo(C->solOnde, U); Sol(V3(DK::Dir(P)), static_cast<float>(C->solRaio), static_cast<float>(C->solNasce)); }
	if (C->fenda > 0.01) // o corte que abriu o chão arde de ponta a ponta
	{
		const V3 A(DK::Dir(C->fendaDe)), D = V3(DK::Dir(C->fendaAte)) - A; const float K = static_cast<float>(C->fenda); constexpr int32 N = 22; for (int32 i = 0; i < N; i++) { const float s = (i + 0.5f) / N, Q = FMath::Frac(i * 0.618f); const V3 P = A + D * s; if (V3::Dist(P, Olho[0]) < 3.f) continue; Lingua(P, Cima + V3(Q - 0.5f, FMath::Frac(i * 0.37f) - 0.5f, 0) * 0.5f, (1.5f + 2.6f * Q) * K * (1.f - 0.5f * FMath::Abs(2.f * s - 1.f)), 0.42f * K, 0.23f * i, true); }
	}
}

void ADKFogo::Mostrar(const dk::Partida& Luta, float Dt, TConstArrayView<FVector> Olhos)
{
	NOlhos = FMath::Clamp(Olhos.Num(), 1, 2); for (int32 i = 0; i < FMath::Min(Olhos.Num(), 2); i++) Olho[i] = V3(Olhos[i] * 0.01);
	const float U = static_cast<float>(Luta.entre); const bool bLimpa = Luta.cena && Luta.cena->espaco != dk::Espaco::nenhum;
	if (!Luta.cena) for (const dk::Lutador* L : Luta.l) for (const dk::BrasaE& B : L->brasas)
	{
		dk::V P = B.antes; P.rumo(B.pos, U); const float Some = B.morre < 0 ? 1.f : 1.f - FMath::Clamp(static_cast<float>(B.morre / dk::BrasaE::SOME), 0.f, 1.f); const V3 Q(DK::Dir(P)); if (B.que == dk::BrasaE::tigre) Tigre(B, Q, Some, U, Dt); else if (B.que == dk::BrasaE::onda) Mare(B, Q, Some); else Coluna(B, Q, Some);
	}
	for (FDKTigre& X : Tigres) { if (!X.bVivo && X.Obj) { X.Obj = 0; X.Malha->SetVisibility(false); } X.bVivo = false; } // o que as regras já apagaram volta para a jaula
	DaCena(Luta);
	for (int32 i = Soltas.Num() - 1; i >= 0; i--)
	{
		FSolta& S = Soltas[i]; S.T += Dt; if (S.T >= S.Vida) { Soltas.RemoveAtSwap(i, 1, EAllowShrinking::No); continue; } S.P += S.Vel * Dt; S.Vel *= FMath::Exp(-5.f * Dt); if (bLimpa) continue;
		const float q = S.T / S.Vida, Abre = FMath::Min(1.f, 0.45f + q * 4.f), Fecha = 1.f - q * q;
		if (S.Tipo == 0) { const V3 R = FMath::Lerp(S.Rumo, Cima, 0.45f * q); Lingua(S.P + R * (S.Alto * 0.35f * q), R, S.Alto * Abre * FMath::Sqrt(Fecha), S.Larg * Abre * Fecha, S.Fase, S.bSol); }
		else if (S.Tipo == 1) Mancha(S.P, S.Alto * (0.35f + 0.65f * (1.f - FMath::Square(1.f - q))), S.Fase, FMath::Clamp(q * 1.5f - 0.25f, 0.f, 0.9f), S.bSol);
		else { dk::BrasaE B; B.que = dk::BrasaE::coluna; B.larg = S.Larg; B.t = dk::BrasaE::AVISA + 0.62 * q; B.obj = static_cast<uint64_t>(S.Fase * 97.f); B.grande = S.bSol; Coluna(B, S.P, 1.f, S.Alto); }
	}
	for (int32 i = Centelhas.Num() - 1; i >= 0; i--) // sobem devagar, bambeando no ar quente
	{
		FCentelha& C = Centelhas[i]; C.T += Dt; if (C.T >= C.Vida) { Centelhas.RemoveAtSwap(i, 1, EAllowShrinking::No); continue; }
		C.Vel += V3(FMath::Sin(C.T * 6.f + C.Fase), FMath::Cos(C.T * 5.1f + C.Fase * 1.7f), 0.35f) * (3.f * Dt); C.Vel *= FMath::Exp(-1.1f * Dt); C.P += C.Vel * Dt; if (!bLimpa) Centelha(C);
	}
	int32 Verts = 0, Tris = 0; const FCamada* const Todas[5] = { &Halos, &Camadas[0], &Camadas[1], &Camadas[2], &Camadas[3] }; for (const FCamada* C : Todas) { Verts += C->P.Num(); Tris += C->T.Num(); }
	if (!Verts) { if (bTinha) { Malha->ClearMeshSection(0); bTinha = false; } }
	else
	{
		TArray<FVector> P, Nor; TArray<FLinearColor> Cor; TArray<FVector2D> U0, U1, U2, U3; TArray<int32> T; P.Reserve(Verts); Nor.Reserve(Verts); U3.Reserve(Verts); Cor.Reserve(Verts); U0.Reserve(Verts); U1.Reserve(Verts); U2.Reserve(Verts); T.Reserve(Tris);
		for (const FCamada* C : Todas) { const int32 I = P.Num(); P.Append(C->P); Nor.Append(C->N); Cor.Append(C->C); U0.Append(C->U0); U1.Append(C->U1); U2.Append(C->U2); U3.Append(C->U3); for (const int32 X : C->T) T.Add(X + I); } // a ordem dos triângulos é a ordem da pintura
		Malha->CreateMeshSection_LinearColor(0, P, T, Nor, U0, U1, U2, U3, Cor, TArray<FProcMeshTangent>(), false); bTinha = true;
	}
	for (FCamada& C : Camadas) C.Zera(); Halos.Zera(); Relogio += Dt; DtAntes = Dt;
}
