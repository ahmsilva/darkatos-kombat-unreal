#include "DKRastro.h"

UDKRastro::UDKRastro(const FObjectInitializer& Init) : Super(Init)
{
	SetUsingAbsoluteLocation(true); SetUsingAbsoluteRotation(true); SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision); SetCastShadow(false);
}

void UDKRastro::Limpar() { Marcas.Reset(); if (GetNumSections()) ClearAllMeshSections(); }

void UDKRastro::Passo(const FVector& Base, const FVector& Ponta, bool bRisca, float Dt)
{
	if (Dt <= 0.f) return; // na pausa do impacto a fita fica parada no ar
	for (FMarca& M : Marcas) M.Vida -= Dt / 0.17f;
	Marcas.RemoveAll([](const FMarca& M) { return M.Vida <= 0.f; });
	if (bRisca)
	{
		if (Marcas.Num() && FVector::Dist(Marcas.Last().Ponta, Ponta) > 600.0) Marcas.Reset(); // teletransporte
		Marcas.Add({ Base, Ponta, 1.f });
		if (Marcas.Num() > 12) Marcas.RemoveAt(0);
	}
	const int32 N = Marcas.Num();
	if (N < 2) { if (GetNumSections()) ClearAllMeshSections(); return; }
	TArray<FVector> Pontos; TArray<FLinearColor> Cores; TArray<int32> Tri;
	auto Curva = [&](int32 q, double U, FVector FMarca::* K) // passa por todas as marcas, arredondando entre elas
	{
		const FVector A = Marcas[FMath::Max(0, q - 1)].*K, B = Marcas[q].*K, C = Marcas[FMath::Min(N - 1, q + 1)].*K, D = Marcas[FMath::Min(N - 1, q + 2)].*K;
		return FMath::CubicInterp(B, (C - A) * 0.5, C, (D - B) * 0.5, U);
	};
	for (int32 i = 0; i < Fatias; i++)
	{
		const double Onde = i / double(Fatias - 1) * (N - 1); const int32 q = FMath::Min(N - 2, FMath::FloorToInt32(Onde)); const double U = Onde - q;
		const FVector B = Curva(q, U, &FMarca::Base), P = Curva(q, U, &FMarca::Ponta); const float V = FMath::Lerp(Marcas[q].Vida, Marcas[q + 1].Vida, U), F = V * V;
		Pontos.Append({ B, FMath::Lerp(B, P, 0.7), P });
		Cores.Append({ FLinearColor::Black, Cor * (F * 0.45f), FMath::Lerp(Cor, FLinearColor::White, V * 0.8f) * F });
		if (i) for (int32 k = 0; k < 2; k++) { const int32 A = (i - 1) * 3 + k; Tri.Append({ A, A + 1, A + 3, A + 1, A + 4, A + 3 }); }
	}
	CreateMeshSection_LinearColor(0, Pontos, Tri, TArray<FVector>(), TArray<FVector2D>(), Cores, TArray<FProcMeshTangent>(), false);
}
