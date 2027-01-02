#include "DKMetal.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"

namespace
{
	using V3 = FVector3f; using Q4 = FQuat4f; using M = ADKMetal;
	constexpr int32 CABE[M::NFormas] = { 520, 200, 170, 180, 260, 60, 90 };
	const V3 Cima(0, 0, 1); constexpr float OURO = 2.39996f;
	const V3 CAMPO(0.42f, 0.22f, 0.95f), CAMPO_VIVO(0.86f, 0.74f, 1.f); // a cor do campo: lilás, quase branco no meio
	V3 Lugar(const dk::V& P) { return V3(DK::Dir(P)); }
	V3 Entre2(const dk::V& A, const dk::V& B, float K) { return FMath::Lerp(Lugar(A), Lugar(B), K); }
	float Lim(float X) { return FMath::Clamp(X, 0.f, 1.f); }
	float Suave(float X) { X = Lim(X); return X * X * (3.f - 2.f * X); }
	/** sorteio fixo: o mesmo número para o mesmo objeto, a mesma peça e o mesmo uso */
	float So(uint32 S, uint32 K, uint32 C) { uint32 H = S * 374761393u + K * 668265263u + C * 2147483647u; H = (H ^ (H >> 13)) * 1274126177u; H ^= H >> 16; return static_cast<float>(H & 0xFFFFFF) / 16777216.f; }
	float Mm(uint32 S, uint32 K, uint32 C) { return So(S, K, C) * 2.f - 1.f; }
	V3 Disco(uint32 S, uint32 K, uint32 C) { const float A = So(S, K, C) * UE_TWO_PI, R = FMath::Sqrt(So(S, K, C + 1)); return V3(FMath::Cos(A) * R, FMath::Sin(A) * R, 0); }
	Q4 Torto(uint32 S, uint32 K, uint32 C) { return Q4(V3(Mm(S, K, C), Mm(S, K, C + 1), Mm(S, K, C + 2) + 0.01f).GetSafeNormal(1e-6f, Cima), So(S, K, C + 3) * UE_TWO_PI); }
	/** deita o comprimento da peça (o Z dela) no rumo D */
	Q4 Para(const V3& D, float Rola = 0.f) { return Q4::FindBetweenNormals(Cima, D.GetSafeNormal(1e-6f, Cima)) * Q4(Cima, Rola); }
	/** o ponto K de N espalhados por igual numa esfera, de baixo para cima */
	V3 NaEsfera(int32 K, int32 N) { const float Z = -1.f + 2.f * (K + 0.5f) / N, R = FMath::Sqrt(FMath::Max(0.f, 1.f - Z * Z)); return V3(FMath::Cos(K * OURO) * R, FMath::Sin(K * OURO) * R, Z); }

	/* os objetos: o comprimento de cada um no Z, com a ponta para cima */
	const TArray<M::FPeca>& PecasDaLamina()
	{
		static const TArray<M::FPeca> L = { { M::Lamina, V3(0, 0, 0.12f), Q4::Identity, V3(1.f, 1.3f, 0.92f) }, { M::Lamina, V3(0.035f, 0.01f, -0.22f), Q4(V3(0, 1, 0), 0.16f), V3(0.8f, 1.2f, 0.5f) }, { M::Lamina, V3(-0.04f, -0.01f, -0.26f), Q4(V3(0, 1, 0), -0.2f), V3(0.7f, 1.2f, 0.45f) }, { M::Ponta, V3(0.f, 0.03f, 0.30f), Q4::Identity, V3(0.42f, 0.42f, 0.7f) }, { M::Lamina, V3(0.01f, -0.07f, -0.05f), Q4(V3(1, 0, 0), 0.22f), V3(0.6f, 1.1f, 0.55f) }, { M::Placa, V3(0.f, 0.02f, -0.34f), Q4(V3(1, 0, 0), 1.3f), V3(0.16f) } }; return L;
	}
	const TArray<M::FPeca>& PecasDaLanca() // três metros: a ponta, a haste de vigas trançadas e as farpas
	{
		static const TArray<M::FPeca> L = []
		{
			TArray<M::FPeca> R; R.Add({ M::Ponta, V3(0, 0, 1.15f), Q4::Identity, V3(1.25f, 1.25f, 0.95f) });
			for (int32 k = 0; k < 5; k++) R.Add({ M::Viga, V3(0.012f * (k % 2 ? 1 : -1), 0, 0.62f - 0.47f * k), Q4(Cima, 0.7f * k), V3(0.30f, 0.28f, 0.46f) });
			for (int32 k = 0; k < 3; k++) { const float A = k * UE_TWO_PI / 3; R.Add({ M::Lamina, V3(FMath::Cos(A) * 0.11f, FMath::Sin(A) * 0.11f, 0.72f), Q4(Cima, A) * Q4(V3(0, 1, 0), -0.22f), V3(0.9f, 1.3f, 0.62f) }); }
			for (int32 k = 0; k < 4; k++) { const float A = k * UE_HALF_PI + 0.4f; R.Add({ M::Lamina, V3(FMath::Cos(A) * 0.09f, FMath::Sin(A) * 0.09f, -1.25f + 0.06f * k), Q4(Cima, A) * Q4(V3(0, 1, 0), 0.16f + UE_PI), V3(0.8f, 1.2f, 0.5f) }); }
			for (int32 k = 0; k < 3; k++) R.Add({ M::Verga, V3(0.05f * FMath::Cos(k * 2.1f), 0.05f * FMath::Sin(k * 2.1f), -0.3f), Q4(Cima, k * 2.1f), V3(0.8f, 0.8f, 1.9f) });
			for (int32 k = 0; k < 10; k++) { const float A = k * 1.15f, Z = 0.95f - 0.21f * k; R.Add({ M::Lamina, V3(FMath::Cos(A) * 0.10f, FMath::Sin(A) * 0.10f, Z), Q4(Cima, A + UE_HALF_PI) * Q4(V3(1, 0, 0), 0.16f), V3(1.15f, 1.3f, 0.42f) }); } // escamas em espiral por cima da haste
			return R;
		}(); return L;
	}
	const TArray<M::FPeca>& PecasDoBloco() // de raio 1: minério no miolo, vigas e chapas entaladas nele
	{
		static const TArray<M::FPeca> L = []
		{
			TArray<M::FPeca> R; R.Add({ M::Torrao, V3::ZeroVector, Q4::Identity, V3(1.45f, 1.3f, 1.4f) });
			for (int32 k = 0; k < 9; k++) { const V3 D = NaEsfera(k, 9); R.Add({ M::Torrao, D * 0.52f, Torto(7, k, 0), V3(0.62f + 0.3f * So(7, k, 9)) }); }
			for (int32 k = 0; k < 10; k++) { const V3 D = NaEsfera(k, 10); R.Add({ M::Viga, D * 0.6f + V3(Mm(8, k, 1), Mm(8, k, 2), Mm(8, k, 3)) * 0.12f, Para(D + V3(Mm(8, k, 4), Mm(8, k, 5), Mm(8, k, 6)) * 0.7f, k * 1.3f), V3(0.62f, 0.62f, 0.8f + 0.5f * So(8, k, 7)) }); }
			for (int32 k = 0; k < 9; k++) { const V3 D = NaEsfera(k, 9), E = Q4(V3(0, 0, 1), 1.1f).RotateVector(D); R.Add({ M::Placa, E * 0.74f, Para(E + V3(Mm(9, k, 1), Mm(9, k, 2), Mm(9, k, 3)) * 0.35f, k * 0.9f), V3(0.72f + 0.25f * So(9, k, 4)) }); }
			for (int32 k = 0; k < 6; k++) { const V3 D = NaEsfera(k, 6); R.Add({ M::Verga, D * 0.85f, Para(D + V3(Mm(6, k, 1), Mm(6, k, 2), Mm(6, k, 3)) * 0.5f), V3(0.9f, 0.9f, 0.85f) }); }
			return R;
		}(); return L;
	}
	const TArray<M::FPeca>& PecasDaArgola() // um aro de raio 1, deitado
	{
		static const TArray<M::FPeca> L = [] { TArray<M::FPeca> R; for (int32 k = 0; k < 6; k++) R.Add({ M::Elo, V3::ZeroVector, Q4(Cima, k * UE_TWO_PI / 6), V3(1.f) }); return R; }(); return L;
	}
}

ADKMetal::ADKMetal()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Raiz");
	for (int32 i = 0; i < NFormas; i++)
	{
		UInstancedStaticMeshComponent* C = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Ferro%d"), i));
		C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->SetCastShadow(true); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false); Malhas.Add(C);
	}
}
void ADKMetal::BeginPlay()
{
	Super::BeginPlay(); static const TCHAR* const NOMES[NFormas] = { TEXT("Lamina"), TEXT("Placa"), TEXT("Viga"), TEXT("Ponta"), TEXT("Torrao"), TEXT("Elo"), TEXT("Verga") }; UMaterialInterface* const Mat = DK::Material(TEXT("M_Ferro")); if (!Mat) Faltando++;
	for (int32 i = 0; i < NFormas; i++)
	{
		UStaticMesh* const F = DK::Forma(*(FString(TEXT("SM_Ferro_")) + NOMES[i])); if (!F) { Faltando++; continue; }
		Malhas[i]->SetStaticMesh(F); Malhas[i]->SetMaterial(0, Mat); Malhas[i]->SetNumCustomDataFloats(3); // sorteio, calor, e quanto a foto se repete
		TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)), CABE[i]); Malhas[i]->AddInstances(T, false, true);
	}
}
void ADKMetal::Limpar() { for (FLote& X : Lotes) { X.T.Reset(); X.N.Reset(); } Entrega(); }

void ADKMetal::Peca(EForma F, const V3& P, const Q4& Q, const V3& E, float Sem, float Quente)
{
	FLote& X = Lotes[F]; if (X.T.Num() >= CABE[F] || E.GetMax() < 0.01f) return;
	const float R = 0.5f * E.GetMax(); for (const V3& O : Olhos_) if (V3::DistSquared(O, P) < FMath::Square(Livre + R)) return; // nada encosta na lente
	X.T.Emplace(FQuat(Q), FVector(P) * 100.0, FVector(E)); X.N.Append({ Sem, Quente, FMath::Pow(FMath::Max(0.01f, E.X * E.Y * E.Z), 1.f / 3.f) });
}
void ADKMetal::Entrega()
{
	for (int32 i = 0; i < NFormas; i++)
	{
		FLote& X = Lotes[i]; UInstancedStaticMeshComponent* const C = Malhas[i]; const int32 N = X.T.Num(), Mexe = FMath::Max(N, X.Era); if (!Mexe || C->GetInstanceCount() < CABE[i]) { X.T.Reset(); X.N.Reset(); continue; }
		while (X.T.Num() < Mexe) { X.T.Emplace(FQuat::Identity, FVector(0, 0, -9900), FVector(0.0001)); X.N.Append({ 0.f, 0.f, 1.f }); }
		C->SetCustomData(0, Mexe - 1, TConstArrayView<float>(X.N), false); C->BatchUpdateInstancesTransforms(0, X.T, true, true, true); if (C->IsVisible() != (N > 0)) C->SetVisibility(N > 0); X.Era = N; X.T.Reset(); X.N.Reset();
	}
}

void ADKMetal::Monta(const TArray<FPeca>& Qual, const V3& Onde, const Q4& Gira, float Tam, const V3& De, float U, float Solto, const V3& Vel, uint32 Sem, float Quente)
{
	const int32 N = Qual.Num(); constexpr float SOME = static_cast<float>(dk::FerroE::SOME);
	for (int32 k = 0; k < N; k++)
	{
		const FPeca& X = Qual[k]; V3 P = Onde + Gira.RotateVector(X.P * Tam), E = X.E * Tam; Q4 Q = Gira * X.Q; const float u = Lim(U * 1.55f - 0.55f * k / FMath::Max(1, N - 1));
		if (u < 1.f) // do chão ao lugar, numa curva, e o encaixe é seco
		{
			if (u <= 0.f) continue; const float S = u * u * (3.f - 2.f * u); const V3 Sai = De + Disco(Sem, k, 1) * (0.45f + 0.9f * Tam) + Cima * 0.05f, Curva = V3(Mm(Sem, k, 3), Mm(Sem, k, 4), 0.4f) * (0.55f + 0.5f * Tam);
			P = FMath::Lerp(Sai, P, S) + Curva * FMath::Sin(UE_PI * S); Q = Q4::Slerp(Torto(Sem, k, 5) * Q4(Cima, 5.f * (1.f - S)), Q, S); E *= FMath::Lerp(0.55f, 1.f, S) * FMath::Min(1.f, u * 9.f);
		}
		if (Solto >= 0.f) // cada pedaço cai para o seu lado
		{
			const V3 Fora = ((P - Onde).GetSafeNormal(1e-6f, Cima) + V3(Mm(Sem, k, 11), Mm(Sem, k, 12), 0.5f + So(Sem, k, 13))) * (1.8f + 1.4f * Tam); P += (Fora + Vel) * Solto - Cima * (7.f * Solto * Solto); Q = Q4(V3(Mm(Sem, k, 14), Mm(Sem, k, 15), 0.3f).GetSafeNormal(), Solto * (6.f + 8.f * So(Sem, k, 16))) * Q; E *= 1.f - Suave((Solto / SOME - 0.45f) / 0.55f); P.Z = FMath::Max(P.Z, De.Z + 0.06f * Tam);
		}
		Peca(X.F, P, Q, E, So(Sem, k, 17), Quente);
	}
}

/** um feixe de pontas que rasga o chão: a do meio reta e as de volta abertas. Sobe: de 0 (debaixo da terra) a 1; Treme: o aviso, de 0 a 1 */
void ADKMetal::Espinho(const V3& Pe, const V3& Rumo, float Alto, float Larg, float Sobe, float Treme, uint32 Sem)
{
	if (Treme > 0.f) for (int32 k = 0; k < 9; k++) { const V3 D = Disco(Sem, k, 30) * Larg * 1.1f; Peca(k % 3 ? Torrao : Lamina, Pe + D + Cima * (0.05f + 0.32f * Treme * So(Sem, k, 32) + 0.03f * FMath::Sin(Treme * 40.f + k)), Torto(Sem, k, 33), V3(0.16f + 0.16f * So(Sem, k, 37)), So(Sem, k, 38)); }
	if (Sobe <= 0.f) return;
	for (int32 k = 0; k < 8; k++)
	{
		const float A = k * 0.8976f + So(Sem, k, 40), Fora = k ? 0.34f + 0.22f * So(Sem, k, 41) : 0.f, H = Alto * (k ? 0.38f + 0.32f * So(Sem, k, 42) : 1.f), G = Larg * (k ? 0.5f : 0.95f); const V3 Lado(FMath::Cos(A), FMath::Sin(A), 0), D = (Cima + Lado * Fora + Rumo * 0.1f).GetSafeNormal();
		const float s = Lim(Sobe * 1.25f - 0.03f * k); Peca(Ponta, Pe + Lado * (k ? Larg * 0.38f : 0.f) + D * (H * (s - 0.56f)), Para(D, A), V3(G * 2.6f, G * 2.6f, H * 1.12f), So(Sem, k, 43));
	}
	for (int32 k = 0; k < 6; k++) { const V3 D = Disco(Sem, k, 50).GetSafeNormal(1e-6f, V3(1, 0, 0)); Peca(Placa, Pe + D * Larg * 0.95f + Cima * (0.1f * Sobe - 0.05f), Para(D * 0.9f + Cima * 0.8f, k), V3(Larg * 0.42f) * Lim(Sobe * 2.f), So(Sem, k, 52)); } // o chão aberto em volta
}

void ADKMetal::Punhado(const dk::Lutador& L, int32 Mao, float F)
{
	if (F < 0.02f || !L.corpo) return; const V3 P = Lugar(L.corpo->mao(!Mao)); const float h = static_cast<float>(FApp::GetCurrentTime() - 60.0 * FMath::FloorToDouble(FApp::GetCurrentTime() / 60.0)), Mais = L.transformado() ? 1.35f : 1.f; const uint32 Sem = 701 + 10 * L.lado + Mao;
	for (int32 k = 0; k < 11; k++)
	{
		const Q4 Eixo = Torto(Sem, k, 1); const float A = h * (3.2f + 2.6f * So(Sem, k, 5)) + k * OURO, R = (0.17f + 0.20f * So(Sem, k, 6)) * Mais; const V3 O = Eixo.RotateVector(V3(FMath::Cos(A), FMath::Sin(A), 0.f)) * R;
		Peca(k % 4 == 3 ? Torrao : Lamina, P + O, Torto(Sem, k, 7) * Q4(Cima, h * 4.f + k), (k % 4 == 3 ? V3(0.055f) : V3(0.55f, 0.8f, 0.14f + 0.12f * So(Sem, k, 11)) * 0.9f) * (F * Mais), So(Sem, k, 12));
	}
	if (Efeitos && F > 0.3f) Linha(P, 0.30f * Mais, 0.9f + 0.4f * FMath::Sin(h * 2.f), h * 1.7f + Mao, 0.55f * F);
}

void ADKMetal::Linha(const V3& Meio, float Raio, float Tomba, float Hora, float Forca)
{
	if (!Efeitos || Forca < 0.02f) return; TArray<V3> P; TArray<float> F; P.Reserve(33); F.Reserve(33); const Q4 Q = Q4(Cima, Hora * 0.6f) * Q4(V3(1, 0, 0), Tomba);
	for (int32 i = 0; i < 33; i++)
	{
		const float s = i / 32.f, A = s * UE_TWO_PI; const V3 X = Meio + Q.RotateVector(V3(FMath::Cos(A), FMath::Sin(A), 0.07f * FMath::Sin(A * 5.f + Hora * 9.f)) * (Raio * (1.f + 0.04f * FMath::Sin(A * 7.f - Hora * 13.f)))); float Perto = 1.f; for (const V3& O : Olhos_) Perto *= Suave((V3::Dist(O, X) - 0.8f) / 0.9f); // nenhum fio passa na lente
		P.Add(X); F.Add(Perto * (0.25f + 0.75f * FMath::Pow(0.5f + 0.5f * FMath::Sin(A * 2.f - Hora * 7.f), 3.f)));
	}
	Efeitos->Fita(P, F, CAMPO, CAMPO_VIVO, 0.006f + 0.005f * FMath::Min(Raio, 2.f), 0.5f * Forca);
}

void ADKMetal::Rastro(const V3& P, const V3& D, float Comp, float Larg, float Forca, float Andou, uint32 Sem)
{
	const float C = FMath::Min(Comp, Andou); if (C < 0.25f) return; const V3 Lado = V3::CrossProduct(D, FMath::Abs(D.Z) > 0.9f ? V3(1, 0, 0) : Cima).GetSafeNormal(1e-6f, V3(1, 0, 0)), Alto = V3::CrossProduct(Lado, D);
	if (Efeitos) for (int32 j = 0; j < 2; j++)
	{
		TArray<V3> Q; TArray<float> F; Q.Reserve(33); F.Reserve(33);
		for (int32 i = 0; i < 33; i++) { const float s = i / 32.f, A = (Andou - s * C) * 2.6f + j * UE_PI, R = Larg * (2.2f + 1.5f * s); const V3 X = P - D * (s * C) + Lado * (FMath::Cos(A) * R) + Alto * (FMath::Sin(A) * R); float Perto = 1.f; for (const V3& O : Olhos_) Perto *= Suave((V3::Dist(O, X) - 0.9f) / 1.1f); Q.Add(X); F.Add(Perto * FMath::Min(1.f, s * 9.f) * FMath::Square(1.f - s)); }
		Efeitos->Fita(Q, F, CAMPO, CAMPO_VIVO, Larg * (j ? 0.32f : 0.5f), (j ? 0.38f : 0.6f) * Forca);
	}
	for (int32 k = 0; k < 6; k++) // as lascas que não acompanham a peça
	{
		const float Atras = C * (0.16f + 0.14f * k) + 0.25f; if (Atras > Andou) break; const V3 O = Lado * (Mm(Sem, k, 61) * Larg * 3.4f) + Alto * (Mm(Sem, k, 62) * Larg * 3.4f);
		Peca(k % 3 == 2 ? Torrao : Lamina, P - D * Atras + O, Q4(D, Andou * (0.6f + So(Sem, k, 63))) * Torto(Sem, k, 64), (k % 3 == 2 ? V3(1.1f) : V3(3.4f, 4.6f, 3.2f)) * (Larg * (1.f - 0.11f * k)), So(Sem, k, 65));
	}
}

/** a entrada: cento e vinte peças em três voltas — cacos de perto, chapas e vigas no meio, lâminas do tamanho dele por fora. Giram enquanto ele desce; quando ele solta, as grandes se cravam em volta, de pé, e o resto cai */
void ADKMetal::Chegada(const dk::Lutador& L, const V3& Pes, float Chao, float Te)
{
	const float Pousa = static_cast<float>(dk::Partida::ROVEDA_POUSA), Larga = static_cast<float>(dk::Partida::ROVEDA_LARGA), Cai = Te - Larga, Hora = FMath::Min(Te, Larga) - 0.35f * FMath::Max(0.f, FMath::Min(Te, Larga) - Pousa); const uint32 Sem = 91 + L.lado;
	const V3 ParaOlho = Olhos_.Num() ? (Olhos_[0] - Pes).GetSafeNormal2D(1e-4f) : V3::ZeroVector; const float Perto = Suave((Te - 1.9f) / 0.3f);
	for (int32 k = 0; k < 120; k++)
	{
		const int32 m = k % 12, Volta = m < 7 ? 0 : m < 10 ? 1 : 2; const float Nasce = Suave((Te - 0.02f - 0.8f * So(Sem, k, 1)) / 1.15f); if (Nasce <= 0.f) continue;
		const float A = k * OURO + (Volta == 1 ? -1.f : 1.f) * Hora * (Volta == 0 ? 1.15f : Volta == 1 ? 0.6f : 0.34f) * (0.85f + 0.3f * So(Sem, k, 2)), Pulso = Cai > 0.f ? 0.35f * (Volta + 1) * Suave(Cai / 0.22f) : 0.f;
		const float R = (Volta == 0 ? 0.95f + 0.7f * So(Sem, k, 3) : Volta == 1 ? 1.75f + 0.9f * So(Sem, k, 3) : 2.9f + 1.1f * So(Sem, k, 3)) * FMath::Lerp(1.7f, 1.f, Nasce) + Pulso; const V3 Lado(FMath::Cos(A), FMath::Sin(A), 0); const float Frente = V3::DotProduct(Lado, ParaOlho);
		float Some = 1.f, Z = Pes.Z + (Volta == 2 ? 0.7f + 1.5f * So(Sem, k, 4) : 0.1f + 2.3f * So(Sem, k, 4)) + 0.28f * FMath::Sin(A * 1.f + Volta * 2.f) + 0.06f * FMath::Sin(Te * 2.1f + k);
		if (Frente > 0.45f) { if (Volta == 2) continue; const float Abaixa = Perto * Suave((Frente - 0.45f) / 0.25f); Z = FMath::Lerp(Z, Pes.Z + 0.12f + 0.22f * So(Sem, k, 4), Abaixa); Some *= 1.f - 0.45f * Abaixa; } // entre ele e a câmera, só o que não tampa o rosto
		Z = FMath::Lerp(Chao - 0.1f, Z, Nasce); Q4 Q = Q4(Cima, Hora * (0.7f + So(Sem, k, 5))) * Torto(Sem, k, 6) * Q4(V3(1, 0, 0), Hora * (0.5f + 0.6f * So(Sem, k, 10)));
		const EForma Fo = Volta == 0 ? (m % 3 == 2 ? Torrao : Lamina) : Volta == 1 ? (m == 7 ? Placa : m == 8 ? Viga : Verga) : (m == 10 ? Ponta : Lamina); const float g = So(Sem, k, 11);
		V3 E = Volta == 0 ? (Fo == Torrao ? V3(0.10f + 0.16f * g) : V3(0.9f, 1.3f, 0.7f) * (0.26f + 0.34f * g)) : Fo == Placa ? V3(0.38f + 0.4f * g) : Fo == Viga ? V3(0.5f, 0.5f, 0.55f + 0.5f * g) : Fo == Verga ? V3(0.9f, 0.9f, 0.7f + 0.5f * g) : Fo == Ponta ? V3(1.5f, 1.5f, 1.5f + 0.5f * g) : V3(1.9f, 2.4f, 1.5f + 0.7f * g);
		if (Volta == 2) Q = Q4::Slerp(Q, Para(-Cima + Lado * 0.18f + V3(Mm(Sem, k, 12), Mm(Sem, k, 13), 0) * 0.12f, k), 0.55f + 0.45f * Suave(Cai / 0.2f)); // as grandes já descem de ponta para baixo
		if (Cai > 0.f)
		{
			const float c = FMath::Max(0.f, Cai - (Volta == 2 ? 0.05f + 0.16f * So(Sem, k, 14) : 0.1f * So(Sem, k, 14)));
			if (Volta == 2) { Z = FMath::Max(Chao + 0.30f * E.Z, Z - 14.f * c * c); const float Vai = Suave((Cai - 1.35f - 0.3f * So(Sem, k, 15)) / 0.5f); Z -= Vai * E.Z * 0.95f; } // cravadas, ficam de guarda; depois a terra as engole
			else { Z = FMath::Max(Chao + 0.04f, Z - 5.f * c * c); Some *= 1.f - Suave((Cai - 0.75f - 0.35f * So(Sem, k, 15)) / 0.45f); }
		}
		Peca(Fo, V3(Pes.X + Lado.X * R, Pes.Y + Lado.Y * R, Z), Q, E * (FMath::Min(1.f, Nasce * 2.5f) * Some), So(Sem, k, 16));
	}
	const float Campo = Suave(Te / 0.8f) * (1.f - Suave(Cai / 0.25f)); for (int32 k = 0; k < 4; k++) Linha(Pes + Cima * (0.15f + 0.55f * k), 1.15f + 0.35f * FMath::Sin(Te * 0.9f + k * 1.9f), 0.16f * FMath::Sin(Te * 0.7f + k * 2.3f), Te * (k % 2 ? -0.5f : 0.6f) + k, 0.8f * Campo); // as linhas do campo que o carrega
	if (Efeitos && Campo > 0.05f) Efeitos->Luz(Pes + Cima * 0.2f - ParaOlho * 1.3f, V3(0.72f, 0.55f, 1.f), 9.f * Campo, 7.f);
}

void ADKMetal::Ferro(const dk::Lutador& L, const dk::FerroE& X, float Entre)
{
	using dk::FerroE; const V3 P = Entre2(X.antes, X.pos, Entre), De = Lugar(X.de), D = Lugar(X.dir).GetSafeNormal(1e-6f, V3(1, 0, 0)); const float t = static_cast<float>(X.t) + (Entre - 1.f) / 60.f, Giro = static_cast<float>(FMath::Lerp(X.giroAntes, X.giro, static_cast<double>(Entre))), Larg = static_cast<float>(X.larg); const uint32 Sem = static_cast<uint32>(X.obj * 2654435761ull >> 7);
	float Solto = X.morre < 0 ? -1.f : static_cast<float>(X.morre); if (X.cravada && Solto >= 0.f) Solto = Solto < 0.26f ? -1.f : Solto - 0.26f; const float U = X.morre >= 0 ? 1.f : Lim(t / static_cast<float>(FerroE::JUNTA)); const V3 Vel = X.cravada || X.morre < 0 ? V3::ZeroVector : X.pegou ? D * -1.2f : X.solta ? D * 4.f : V3::ZeroVector;
	switch (X.que)
	{
	case FerroE::lamina: Monta(PecasDaLamina(), P, Para(D, Giro), Larg * 1.45f, De, U, Solto, Vel, Sem); if (X.solta && X.morre < 0) Rastro(P - D * 0.5f, D, 3.4f, 0.055f * Larg, 1.f, FMath::Max(0.f, t - static_cast<float>(FerroE::JUNTA)) * 50.f, Sem); break;
	case FerroE::lanca: if (X.solta && X.morre < 0) { Rastro(P - D * 1.5f, D, 7.f, 0.12f, 1.f, FMath::Max(0.f, t - static_cast<float>(FerroE::JUNTA)) * 54.f, Sem); if (Efeitos) Efeitos->Luz(P - D * 0.8f, V3(0.78f, 0.66f, 1.f), 16.f, 9.f); } else if (!X.solta && X.morre < 0) Linha(P, 0.55f, 1.2f, t * 1.6f, Lim(t * 2.f));
		Monta(PecasDaLanca(), P, Para(D, Giro), 1.22f, De, X.solta ? 1.f : Lim(t / static_cast<float>(dk::Lutador::PREPARA_LANCA * 0.85)), Solto, Vel, Sem); break;
	case FerroE::bloco: Monta(PecasDoBloco(), P, Q4(V3(0.5f, 0.7f, 0.3f).GetSafeNormal(), Giro), Larg, De, X.solta ? 1.f : Lim(t / static_cast<float>(dk::Lutador::PREPARA_BLOCO * 0.85)), Solto, Vel, Sem); break;
	case FerroE::algema:
		if (X.pegou) for (int32 k = 0; k < 3; k++) { const float Fecha = FMath::Lerp(1.5f, k == 0 ? 0.43f : k == 1 ? 0.40f : 0.34f, Suave(t / 0.16f - 0.25f * k)); Monta(PecasDaArgola(), P + Cima * (0.40f - 0.43f * k), Q4(V3(FMath::Cos(k * 2.f), FMath::Sin(k * 2.f), 0), 0.14f) * Q4(Cima, Giro * (k % 2 ? -1.f : 1.f)), Fecha, De, 1.f, Solto, V3::ZeroVector, Sem + k); } // peito, quadril e pernas
		else for (int32 k = 0; k < 2; k++) Monta(PecasDaArgola(), P + D * (0.3f * k), Para(D + V3(0, 0, k ? 0.25f : -0.2f), Giro * (k ? -1.f : 1.f)), 0.5f - 0.1f * k, De, Lim(t / 0.16f), Solto, Vel, Sem + k);
		break;
	case FerroE::espinho:
	{
		const float Avisa = X.ultima ? static_cast<float>(FerroE::AVISA) : 0.12f; if (t < 0.f) break; const float s = t < Avisa ? 0.f : (1.f - FMath::Exp(-(t - Avisa) * 26.f)) * (X.morre < 0 ? 1.f : 1.f - Suave(static_cast<float>(X.morre / FerroE::SOME))); // não quebra: volta para a terra
		Espinho(P, V3(D.X, D.Y, 0), static_cast<float>(X.alto), Larg, X.subiu ? s : 0.f, X.morre < 0 && !X.subiu ? Lim(t / Avisa) : 0.f, Sem); break;
	}
	}
}

/** o que flutua em volta dele: as limalhas ao juntar ki, o ferro que sobe na transformação e o disco em que ele desce na entrada */
void ADKMetal::Corpo(const dk::Lutador& L, float Entre)
{
	using dk::Est; V3 Pes = Entre2(L.posAntes, L.pos, Entre); if (L.pulou()) Pes = Lugar(L.pos); const float Chao = static_cast<float>(L.piso), t = static_cast<float>(L.t); const uint32 Sem = 91 + L.lado;
	if (const float Te = static_cast<float>(L.jogo.naEntrada(L.lado, true)); Te >= 0.f && Te < static_cast<float>(dk::Partida::ROVEDA_LARGA) + 2.2f) { Chegada(L, Pes, Chao, Te); return; }
	{
		// a mão que comanda o ferro leva um punhado dele em volta; transformado e no ar, as duas
		const float Dt = FMath::Min(0.05f, static_cast<float>(FApp::GetDeltaTime())); const bool bTiro = L.estado == Est::livre && L.tRajada < 0.32, bGolpe = L.estado == Est::ataque && L.golpe && L.golpe->efeito == "metal", bDuas = L.transformado() && (L.noAr() || L.estado == Est::lanca || L.estado == Est::algema), bSoDireita = L.estado == Est::lanca || L.estado == Est::algema || L.estado == Est::enxame;
		for (int32 l = 0; l < 2; l++)
		{
			const bool bEsta = L.estado == Est::ki || bDuas || (bSoDireita && !l) || (bTiro && (L.maoAlt ? 0 : 1) == l) || (bGolpe && ((L.golpe->membro == "handL") == (l == 1) || L.golpe->lanca > 38));
			float& F = Maos[L.lado][l]; F += ((bEsta && L.estado != Est::cine ? 1.f : 0.f) - F) * (1.f - FMath::Exp(-Dt * (bEsta ? 22.f : 6.f))); Punhado(L, l, F);
		}
	}
	if (L.estado == Est::ki) // baixo e aberto, para nunca esconder o corpo
	{
		const float F = Suave((t - 0.15f) / 0.5f); const int32 N = L.transformado() ? 34 : 24; for (int32 k = 0; k < N; k++) { const float U = FMath::Frac(t * 0.42f + So(Sem, k, 1)), A = k * OURO + t * 2.2f, R = (L.transformado() ? 1.5f : 1.2f) - 0.35f * U; Peca(k % 3 ? Lamina : Torrao, V3(Pes.X + FMath::Cos(A) * R, Pes.Y + FMath::Sin(A) * R, Pes.Z + 1.25f * U), Torto(Sem, k, 2) * Q4(Cima, t * 3.f), V3((L.transformado() ? 0.46f : 0.34f) * F * FMath::Sin(UE_PI * U)), So(Sem, k, 6)); }
	}
	else if (L.estado == Est::vitoria && L.corpo) // a mão brinca com um punhado de ferro: as peças se montam e se desmontam devagar em cima da palma
	{
		const V3 Mao = Lugar(L.corpo->mao(true)) + Cima * 0.26f; const float F = Suave((t - 0.9f) / 0.7f), Abre_ = 0.5f + 0.5f * FMath::Sin(t * 1.3f); for (int32 k = 0; k < 7; k++) { const V3 P = Q4(Cima, t * 1.1f).RotateVector(NaEsfera(k, 7)) * (0.05f + 0.08f * Abre_); Peca(k % 2 ? Lamina : Torrao, Mao + P, Q4::Slerp(Para(P), Torto(Sem, k, 2), Abre_) * Q4(Cima, t), V3(k % 2 ? 0.2f : 0.1f) * F, So(Sem, k, 6)); }
	}
	else if (L.estado == Est::transformando)
	{
		const dk::Regras& R = L.jogo.R; const float Ergue = static_cast<float>(R.ferroErgue), Abre = static_cast<float>(R.ferroAbre), Solta = t - Abre; if (t < Ergue || Solta > 0.8f) return;
		for (int32 k = 0; k < 64; k++)
		{
			const float U = Suave((t - Ergue - 0.9f * So(Sem, k, 1)) / 0.9f), A = k * OURO + (t - Ergue) * 0.55f; float Raio = 1.9f + 1.5f * So(Sem, k, 2), Z = Pes.Z + U * (0.15f + 2.2f * So(Sem, k, 3)) + 0.05f * FMath::Sin(t * 1.7f + k), Some = FMath::Min(1.f, U * 6.f); if (Solta > 0.f) { Raio += 13.f * Solta; Some *= 1.f - Suave((Solta - 0.3f) / 0.5f); }
			const EForma Fo = k % 5 == 0 ? Placa : k % 5 == 1 ? Viga : k % 5 == 2 ? Torrao : Lamina; Peca(Fo, V3(Pes.X + FMath::Cos(A) * Raio, Pes.Y + FMath::Sin(A) * Raio, Z), Torto(Sem, k, 4) * Q4(Cima, t * (0.5f + So(Sem, k, 8))), V3(0.32f + 0.55f * So(Sem, k, 9)) * Some, So(Sem, k, 10));
		}
	}
}

/** leve: três lâminas que fazem a curva por trás dele. Forte: uma lança que atravessa; para cima, as pontas que rasgam o chão; para baixo, a viga que cai. Com a forma, tudo maior e em mais quantidade */
void ADKMetal::Golpe(const dk::Lutador& L, float Entre)
{
	const dk::Golpe* const G = L.golpe; if (L.estado != dk::Est::ataque || !G || G->efeito != "metal" || !L.alvo || (L.aprox > 0.05 && L.t < 0.05)) return;
	const float t = static_cast<float>(L.estadoAntes == L.estado && L.tAntes <= L.t ? FMath::Lerp(L.tAntes, L.t, static_cast<double>(Entre)) : L.t), Bate = static_cast<float>(G->bate), u = t / Bate, Depois = t - Bate, Tam = L.transformado() ? 1.5f : 1.f; const uint32 Sem = static_cast<uint32>(L.n * 977 + 13 + L.lado);
	const V3 Pes = Entre2(L.posAntes, L.pos, Entre), D = Lugar(L.dir).GetSafeNormal2D(1e-6f), S(D.Y, -D.X, 0), Meu = Pes + Cima * 1.25f, Alvo = L.acertou ? Lugar(L.ondeBate) : Entre2(L.alvo->posAntes, L.alvo->pos, Entre) + Cima * 1.0f, Vai = (Alvo - Meu).GetSafeNormal(1e-6f, D); const float Chao = static_cast<float>(L.piso); const V3 De(Pes.X - D.X * 0.3f, Pes.Y - D.Y * 0.3f, Chao);
	const float Some = Depois < 0.f ? 1.f : 1.f - Suave((Depois - 0.06f) / 0.2f); if (L.acertou && !L.conectou && Depois > 0.26f) return;
	if (G->lanca <= 0) // as lâminas
	{
		if (Some <= 0.f) return; const int32 N = L.transformado() ? 8 : 5; const float Lado = G->lado < 0 ? -1.f : 1.f;
		for (int32 k = 0; k < N; k++)
		{
			const float w = Lim((u - 0.05f * k) / (1.f - 0.05f * k)), A = (k - 0.5f * (N - 1)) * 0.55f; const V3 Sai = Meu - D * 0.45f + S * (Lado * (0.75f + 0.12f * k)) + Cima * (0.25f + 0.3f * FMath::Sin(A * 2.f)), Curva = S * (Lado * 1.5f * FMath::Cos(A)) + Cima * (0.9f * FMath::Sin(A)), Fim = Alvo + S * (0.16f * Mm(Sem, k, 1)) + Cima * (0.28f * Mm(Sem, k, 2));
			const auto Em = [&](float x) { return FMath::Lerp(Sai, Fim, x * x) + Curva * FMath::Sin(UE_PI * x); }; const V3 P = Depois > 0.f ? Fim + Vai * (9.f * Depois) : Em(w), R = Depois > 0.f || w >= 0.98f ? Vai : Em(FMath::Min(1.f, w + 0.03f)) - Em(w);
			Peca(Lamina, P, Para(R, w * 7.f + k), V3(1.6f, 2.1f, 1.15f) * (Tam * (1.f - 0.07f * k) * FMath::Min(1.f, u * 4.f) * Some), So(Sem, k, 3)); if (k < 3 && w > 0.1f) Rastro(P, R.GetSafeNormal(1e-6f, Vai), 1.5f, 0.045f * Tam, 0.9f * Some, 2.4f * w + (Depois > 0.f ? 9.f * Depois : 0.f), Sem + 31 * k);
		}
		return;
	}
	if (G->altura > 0) { if (Alvo.Z - Chao < 4.5f) Espinho(V3(Alvo.X, Alvo.Y, Chao), V3(D.X, D.Y, 0), 2.5f * Tam, 0.75f * Tam, Depois < -0.05f ? 0.f : Suave((Depois + 0.05f) / 0.07f) * (1.f - Suave((Depois - 0.22f) / 0.3f)), Depois < 0.f ? Lim(u) : 0.f, Sem); else for (int32 k = 0; k < 3; k++) { const V3 P = Alvo + S * (0.3f * (k - 1)) + Cima * (Depois * 16.f - 0.4f); Peca(Ponta, P, Q4::Identity, V3(1.4f, 1.4f, 1.1f) * (Tam * Lim(u * 1.4f) * Some), So(Sem, k, 5)); } return; }
	const float Solto = Depois < 0.1f ? -1.f : Depois - 0.1f; if (Solto > static_cast<float>(dk::FerroE::SOME)) return;
	if (G->altura < 0) // junta-se no alto e despenca
	{
		const float Cai = Suave((u - 0.62f) / 0.38f); const V3 P = Alvo + Cima * (3.4f * (1.f - Cai * Cai) + 0.5f) - D * (0.9f * (1.f - Cai)); Monta(PecasDoBloco(), P, Q4(V3(0.5f, 0.7f, 0.3f).GetSafeNormal(), 2.2f * Cai), 0.62f * Tam, V3(P.X, P.Y, Chao), Lim(u / 0.62f), Solto, V3::ZeroVector, Sem); return;
	}
	const float Vai_ = Lim((u - 0.6f) / 0.4f); const V3 Arma = Meu + S * (0.75f * (G->lado < 0 ? -1.f : 1.f)) + Cima * 0.45f, P = FMath::Lerp(Arma, Alvo - Vai * 0.9f, Vai_ * Vai_) + Vai * (Depois > 0.f ? FMath::Min(Depois, 0.1f) * 8.f : 0.f); Monta(PecasDaLanca(), P, Para(Alvo - Arma, t * 6.f), 0.95f * Tam, De, Lim(u / 0.6f), Solto, Vai * 2.f, Sem); if (Vai_ > 0.05f && Solto < 0.f) Rastro(P - Vai * (1.3f * Tam), (Alvo - Arma).GetSafeNormal(1e-6f, Vai), 3.f, 0.09f * Tam, 1.f, 5.f * Vai_, Sem);
}

/** a agulha, com a ponta para baixo em Ponta_: a ponta maciça e, acima dela, voltas de lâminas enormes em torno de um miolo de minério */
void ADKMetal::Agulha(const V3& Ponta_, const V3& Pe, float Comp, float Grossa, float Junta, float Sobe, float Quente, float Some, float Giro)
{
	constexpr int32 VOLTAS = 9, LADOS = 7; const float Bico = Comp * 0.34f; int32 n = 0;
	const auto Poe = [&](EForma F, const V3& P, const Q4& Q, const V3& E, float Ordem, float Calor)
	{
		const int32 k = n++; const float u = Lim(Junta * 1.6f - 0.6f * Ordem), S = u * u * (3.f - 2.f * u), Nasce = Suave(Sobe * 1.7f - 0.7f * So(77, k, 1)); if (Nasce <= 0.f) return;
		const V3 D = Disco(77, k, 2) * 10.f; const float A = Giro * 0.6f; const V3 Solta = Pe + V3(D.X * FMath::Cos(A) - D.Y * FMath::Sin(A), D.X * FMath::Sin(A) + D.Y * FMath::Cos(A), -1.f + Nasce * (2.f + 9.f * So(77, k, 4)));
		Peca(F, FMath::Lerp(Solta, P, S) - Cima * (Some * Comp * 0.9f), Q4::Slerp(Torto(77, k, 5) * Q4(Cima, Giro), Q, S), E * FMath::Lerp(0.34f, 1.f, S), So(77, k, 9), Lim(Calor));
	};
	Poe(Ponta, Ponta_ + Cima * (Bico * 0.5f), Para(-Cima), V3(Grossa * 3.5f, Grossa * 3.5f, Bico), 0.f, Quente * 1.25f);
	for (int32 v = 0; v < VOLTAS; v++)
	{
		const float s = (v + 0.5f) / VOLTAS, Z = Bico * 0.72f + (Comp - Bico * 0.72f) * s, R = Grossa * 0.5f * (v < 2 ? 0.86f + 0.1f * v : FMath::Lerp(1.05f, 0.42f, FMath::Pow((v - 2.f) / (VOLTAS - 3.f), 1.3f))), Passo = Comp / VOLTAS, Calor = Quente * FMath::Lerp(1.1f, 0.6f, s);
		Poe(Torrao, Ponta_ + Cima * Z, Q4(Cima, v * 1.7f), V3(R * 1.75f, R * 1.75f, Passo * 1.5f), s, Calor);
		for (int32 k = 0; k < LADOS; k++) { const float A = k * UE_TWO_PI / LADOS + v * 0.45f; const V3 L(FMath::Cos(A), FMath::Sin(A), 0); Poe(Lamina, Ponta_ + Cima * (Z + 0.35f * Mm(78, v * 9 + k, 1)) + L * (R * 0.84f), Q4(Cima, A + UE_HALF_PI) * Q4(V3(1, 0, 0), 0.10f + 0.08f * So(78, v * 9 + k, 2)) * Q4(V3(0, 1, 0), 0.16f), V3(R * 6.2f, R * 6.f, Passo * 1.55f), s + 0.04f * k / LADOS, Calor); }
	}
}

void ADKMetal::Cena(const dk::Cena& C, float Entre)
{
	const auto &A = C.ferroAntes, &B = C.ferro; if (!B.ativo) return; const auto Mx = [&](double X, double Y) { return static_cast<float>(FMath::Lerp(X, Y, static_cast<double>(Entre))); }; const bool bCorte = (B.ponta - A.ponta).tam() > 9 || (B.c - A.c).tam() > 6;
	const V3 c = bCorte ? Lugar(B.c) : Entre2(A.c, B.c, Entre), Pe = Lugar(B.pe), Olho = Olhos_.Num() ? Olhos_[0] : Pe; const float Prende = Mx(A.prende, B.prende), Sobe = Mx(A.sobe, B.sobe), Casca = Mx(A.casca, B.casca), Raio = Mx(A.raio, B.raio), Lancas = Mx(A.lancas, B.lancas), Crava = Mx(A.crava, B.crava), Aperta = Mx(A.aperta, B.aperta), Abre = Mx(A.abre, B.abre), Giro = Mx(A.giro, B.giro), Some = Mx(A.some, B.some), Paira = Mx(A.paira, B.paira), Chao = static_cast<float>(C.piso);
	if (!B.grande) // Sepulcro de Ferro
	{
		if (Prende > 0.f && Casca < 0.98f) for (int32 k = 0; k < 3; k++) { const float R = (k == 0 ? 0.45f : k == 1 ? 0.41f : 0.35f) * (1.f + 2.2f * (1.f - Suave(Prende * 1.5f - 0.25f * k))); Monta(PecasDaArgola(), c + Cima * (0.42f - 0.45f * k), Q4(V3(FMath::Cos(k * 2.f), FMath::Sin(k * 2.f), 0), 0.13f) * Q4(Cima, Giro * (k % 2 ? -0.5f : 0.5f)), R, Pe, Lim(Prende * 2.2f - 0.3f * k), -1.f, V3::ZeroVector, 300 + k); }
		if (Sobe > 0.f) for (int32 k = 0; k < 46; k++) // as chapas: do chão para a roda, da roda para a esfera, e dela para o chão outra vez
		{
			const float u = Suave(Sobe * 1.7f - 0.7f * So(41, k, 1)), q = Suave(Casca * 1.7f - 0.7f * k / 45.f), Ang = k * OURO + Giro * 1.1f, Ro = 4.3f + 1.1f * So(41, k, 2); if (u <= 0.f) continue;
			const V3 Terra = V3(Pe.X, Pe.Y, Chao + 0.05f) + Disco(41, k, 3) * 5.f, Roda(c.X + FMath::Cos(Ang) * Ro, c.Y + FMath::Sin(Ang) * Ro, c.Z - 2.4f + 4.6f * FMath::Frac(k * 0.618f)), D = NaEsfera(k, 46), Amassa = V3(Mm(41, k, 5), Mm(41, k, 6), Mm(41, k, 7)) * (0.10f + 0.5f * Aperta);
			V3 P = FMath::Lerp(FMath::Lerp(Terra, Roda, u), c + D * (Raio * (1.f + 0.06f * Mm(41, k, 8) * (1.f + Aperta))), q); Q4 Q = Q4::Slerp(Torto(41, k, 9) * Q4(Cima, Giro * 1.5f), Para(D + Amassa, k * 1.1f), q); V3 E(FMath::Lerp(1.05f, 1.42f, q) * FMath::Lerp(1.f, 0.66f, Aperta) * FMath::Min(1.f, u * 5.f)); E.Z *= 1.f + 0.9f * Aperta;
			if (Abre > 0.f) { const float m = Lim(Abre * 1.35f - 0.35f * So(41, k, 13)); const V3 Fora = (V3(D.X, D.Y, 0) + Disco(41, k, 14) * 0.4f).GetSafeNormal(1e-6f, V3(1, 0, 0)); const V3 Cai(c.X + Fora.X * (1.3f + 2.8f * So(41, k, 16)), c.Y + Fora.Y * (1.3f + 2.8f * So(41, k, 16)), Chao + 0.07f + 0.10f * So(41, k, 17)); P = V3(FMath::Lerp(P.X, Cai.X, m), FMath::Lerp(P.Y, Cai.Y, m), FMath::Lerp(P.Z, Cai.Z, m * m)); Q = Q4::Slerp(Q, Para(Cima + Fora * (0.25f * Mm(41, k, 18)), k), Suave(m)); }
			if (Some > 0.f) { P.Z -= 0.7f * Some; E *= 1.f - 0.6f * Some; }
			if (Paira > 0.f && k % 2 == 0) P = FMath::Lerp(P, Roda, Paira);
			Peca(k % 7 == 3 && q < 0.5f ? Viga : Placa, P, Q, E, So(41, k, 19));
		}
		if (Lancas > 0.f) for (int32 k = 0; k < dk::Cena::LANCAS; k++)
		{
			const V3 D = (Q4(Cima, 0.9f) * Q4(V3(1, 0, 0), 0.3f)).RotateVector(NaEsfera(k, dk::Cena::LANCAS)); const float Entra = Lim(Crava - k), Fora = FMath::Lerp(Raio + 3.3f + 0.3f * (1.f - Entra) * FMath::Sin(Giro * 5.f + k), Raio + 0.75f, Entra * Entra);
			Monta(PecasDaLanca(), c + D * Fora, Para(-D, k), 1.f, V3(c.X + D.X * 4.f, c.Y + D.Y * 4.f, Chao), Lancas, -1.f, V3::ZeroVector, 500 + k);
		}
	}
	else // Agulha do Mundo
	{
		const V3 P = bCorte ? Lugar(B.ponta) : Entre2(A.ponta, B.ponta, Entre); const float Quente = Mx(A.quente, B.quente), Flor = Mx(A.flor, B.flor), Junta = Mx(A.agulha, B.agulha), Comp = static_cast<float>(B.comp); if (Sobe > 0.f) Agulha(P, V3(Pe.X, Pe.Y, Chao), Comp, static_cast<float>(B.grossa), Junta, Sobe, Quente, Some, Giro);
		if (Quente > 0.02f && Junta > 0.3f && Efeitos && Some < 0.5f) Efeitos->Luz(V3(P.X, P.Y, FMath::Max(P.Z, Chao) + 4.f) + (Olho - P).GetSafeNormal2D() * 3.f, V3(1.f, 0.34f, 0.08f), 60.f * Quente, 26.f); // o ferro em brasa clareia o que está embaixo
		if (Prende > 0.f) for (int32 k = 0; k < 9; k++) { const float Ang = k * UE_TWO_PI / 9 + 0.2f, H = 2.1f + 0.7f * So(61, k, 1), s = Suave(Prende * 1.4f - 0.4f * So(61, k, 2)); const V3 Lado(FMath::Cos(Ang), FMath::Sin(Ang), 0), D = (Cima - Lado * 0.34f).GetSafeNormal(); const V3 Base = V3(Pe.X, Pe.Y, Chao) + Lado * 1.25f; if (FVector3f::DotProduct((Olho - Pe).GetSafeNormal2D(), Lado) > 0.72f) continue; Peca(Ponta, Base + D * (H * (s - 0.55f)), Para(D, Ang), V3(1.5f, 1.5f, H * 1.1f), So(61, k, 3)); } // a grade, aberta do lado de quem filma
		if (Flor > 0.f) // três voltas de pontas, as de fora mais tarde e mais deitadas
		{
			const V3 F = Lugar(B.florOnde); const float Ro = static_cast<float>(B.florRaio); int32 n = 0; for (int32 a = 0; a < 3; a++) for (int32 k = 0; k < 11 + 6 * a; k++, n++)
			{
				const float Ang = k * UE_TWO_PI / (11 + 6 * a) + a * 0.3f + 0.12f * Mm(62, n, 1), R = Ro * (0.3f + 0.34f * a) * (1.f + 0.1f * Mm(62, n, 2)), s = Suave((Flor * 1.8f - 0.34f * a - 0.12f * So(62, n, 3)) / 0.8f) * (1.f - Some), H = (6.4f - 1.3f * a) * (0.65f + 0.6f * So(62, n, 4)), G = H * 0.62f; if (s <= 0.f) continue;
				const V3 Lado(FMath::Cos(Ang), FMath::Sin(Ang), 0), D = (Cima + Lado * (0.5f + 0.28f * a + 0.2f * Mm(62, n, 5))).GetSafeNormal(); Peca(Ponta, V3(F.X, F.Y, Chao) + Lado * R + D * (H * (s - 0.56f)), Para(D, Ang), V3(G, G, H * 1.1f), So(62, n, 6), Quente * 0.35f * (2 - a));
			}
		}
	}
	if (Paira > 0.f) // na cena final: ferro parado no ar, dos lados e por trás de quem aparece, nunca na frente do rosto
	{
		const float Meio = FMath::Atan2(Pe.Y - Olho.Y, Pe.X - Olho.X); const V3 Base = Lugar(C.a.pos); for (int32 k = 0; k < 30; k++)
		{
			const float Ang = Meio + (k % 2 ? 1.f : -1.f) * (0.62f + 1.0f * So(63, k, 1)) + 0.03f * FMath::Sin(Giro + k), R = 2.3f + 3.4f * So(63, k, 2); const V3 P(Base.X + FMath::Cos(Ang) * R, Base.Y + FMath::Sin(Ang) * R, FMath::Lerp(Chao, Base.Z + 0.1f + 2.9f * So(63, k, 3) + 0.08f * FMath::Sin(Giro * 2.f + k), Paira));
			Peca(k % 5 == 0 ? Viga : k % 5 == 1 ? Placa : k % 5 == 2 ? Torrao : Lamina, P, Q4(Cima, Giro * (0.3f + 0.4f * So(63, k, 4))) * Torto(63, k, 5), V3(0.3f + 0.45f * So(63, k, 9)) * Paira, So(63, k, 10));
		}
	}
}

void ADKMetal::Mostrar(const dk::Partida& Luta, TConstArrayView<FVector> Olhos)
{
	Olhos_.Reset(); for (const FVector& O : Olhos) Olhos_.Add(V3(O / 100.0)); const float Entre = static_cast<float>(Luta.entre); const dk::Cena* const C = Luta.cena.get(); Livre = C ? 0.9f : 1.1f;
	if (C) Cena(*C, Entre); else for (const dk::Lutador* L : Luta.l)
	{
		for (const dk::FerroE& X : L->ferros) Ferro(*L, X, Entre); if (L->cfg.metal) { Corpo(*L, Entre); Golpe(*L, Entre); }
	}
	for (const dk::Projetil& T : Luta.projeteis) if (T.de->cfg.metal) // o Estilhaço: uma lâmina; carregado, a ponta de uma lança com farpas em volta
	{
		const V3 P = Entre2(T.antes, T.pos, Entre), D = Lugar(T.vel).GetSafeNormal(1e-6f, V3(1, 0, 0)); const float t = static_cast<float>(T.t), Bo = static_cast<float>(T.bola), Nasce = Lim(t / 0.06f); const uint32 Sem = static_cast<uint32>(T.obj); const Q4 Q = Para(D, t * 9.f + Sem);
		const float Andou = t * Lugar(T.vel).Size();
			if (Bo <= 0.f) // um estilhaço do tamanho de um braço, dois menores girando em volta e o rastro
			{
				Peca(Lamina, P, Q, V3(1.9f, 2.5f, 1.4f) * Nasce, So(Sem, 0, 1)); for (int32 k = 0; k < 2; k++) { const float A = t * 16.f + k * UE_PI + Sem; Peca(k ? Ponta : Lamina, P - D * (0.28f + 0.22f * k) + Para(D).RotateVector(V3(FMath::Cos(A), FMath::Sin(A), 0) * 0.20f), Para(D, A), (k ? V3(0.6f, 0.6f, 0.62f) : V3(1.1f, 1.5f, 0.7f)) * Nasce, So(Sem, k, 2)); }
				Rastro(P - D * 0.5f, D, 3.6f, 0.065f, 1.f, Andou, Sem); continue;
			}
		const float G = 1.05f + 0.9f * Bo; Rastro(P - D * (0.5f * G), D, 6.f, 0.10f * G, 1.f, Andou, Sem); if (Efeitos) Efeitos->Luz(P - D * 0.5f, V3(0.78f, 0.66f, 1.f), 14.f * G * Nasce, 8.f);
			Peca(Ponta, P, Q, V3(1.5f, 1.5f, 1.15f) * (G * Nasce), So(Sem, 0, 1)); for (int32 k = 0; k < 5; k++) { const float A = k * UE_TWO_PI / 5; Peca(Lamina, P + Q.RotateVector(V3(FMath::Cos(A) * 0.3f, FMath::Sin(A) * 0.3f, -0.35f) * G), Q * Q4(V3(FMath::Sin(A), -FMath::Cos(A), 0), 0.2f), V3(0.8f, 1.2f, 0.7f) * (G * Nasce), So(Sem, k, 2)); }
	}
	Entrega();
}
void ADKMetal::Aquecer(const FVector& Olho, const FVector& Frente)
{
	Olhos_.Reset(); Livre = 0.f; const V3 P((Olho + Frente * 420.0) / 100.0); for (int32 i = 0; i < NFormas; i++) Peca(static_cast<EForma>(i), P + V3(0, 0, 0.2f * i - 0.6f), Q4::Identity, V3(0.3f), 0.f, i == 0 ? 1.f : 0.f); Entrega();
}
