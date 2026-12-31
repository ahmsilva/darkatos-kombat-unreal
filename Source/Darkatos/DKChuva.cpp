#include "DKChuva.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKVento.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr int32 NGotas = 13000, NCortina = 1200, NRespingos = 2800; // na qualidade épica; nas outras cai uma parte (ADKChuva::Mandar)
	constexpr float Queda = 1750.f, Encosta = 60000.f; // cm/s de uma gota grossa; e até onde a caixa das placas chega, para o Unreal nunca achar que elas estão fora da vista
}

ADKChuva::ADKChuva()
{
	Placas = CreateDefaultSubobject<UProceduralMeshComponent>("Placas"); RootComponent = Placas; Placas->SetCollisionEnabled(ECollisionEnabled::NoCollision); Placas->SetCastShadow(false); Placas->SetReceivesDecals(false); Placas->bAffectDistanceFieldLighting = false; Placas->bAffectDynamicIndirectLighting = false; Placas->SetVisibility(false);
}

void ADKChuva::BeginPlay()
{
	Super::BeginPlay();
	TArray<FVector> P; TArray<int32> T; TArray<FVector2D> U0, U1, U2, U3; FRandomStream S(1207); const int32 Total = (NGotas + NCortina + NRespingos) * 4; P.Reserve(Total); U0.Reserve(Total); U1.Reserve(Total); U2.Reserve(Total); U3.Reserve(Total); T.Reserve(Total / 4 * 6);
	const int32 Quantas[3] = { NGotas, NCortina, NRespingos };
	for (int32 Tipo = 0; Tipo < 3; Tipo++) for (int32 i = 0; i < Quantas[Tipo]; i++)
	{
		const FVector2D A(S.FRand(), S.FRand()), B(S.FRand(), (i + 0.5) / Quantas[Tipo]), C(Tipo, S.FRand()); const int32 I = P.Num();
		for (int32 k = 0; k < 4; k++) { const double X = k == 1 || k == 2 ? 1 : -1, Y = k > 1 ? 1 : 0; P.Add(FVector(X, Y * 2 - 1, Y * 2 - 1) * Encosta); U0.Add(FVector2D(X, Y)); U1.Add(A); U2.Add(B); U3.Add(C); }
		T.Append({ I, I + 1, I + 2, I, I + 2, I + 3 });
	}
	Placas->CreateMeshSection_LinearColor(0, P, T, TArray<FVector>(), U0, U1, U2, U3, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	UMaterialInterface* const M = DK::Material(TEXT("M_Chuva")); if (!M) { Faltando++; return; } Placas->SetMaterial(0, M);
}

void ADKChuva::Mandar(float K, const FVector3f& Vel, const FLinearColor& Cor)
{
	if (!Mat) { if (!Placas->GetMaterial(0) || Faltando) return; Mat = Placas->CreateDynamicMaterialInstance(0); if (!Mat) return; }
	const int32 Q = FMath::Clamp(DKQualidade::Atual(), 0, 3); const float Leve = DKQualidade::Leve() ? 0.6f : 1.f; static const float Partes[4][3] = { { 0.35f, 0.3f, 0.f }, { 0.6f, 0.55f, 0.5f }, { 0.85f, 0.8f, 0.8f }, { 1.f, 1.f, 1.f } };
	Mat->SetVectorParameterValue("Quanta", FLinearColor(Partes[Q][0], Partes[Q][1], Partes[Q][2]) * (K * Leve)); Mat->SetVectorParameterValue("Andou", FLinearColor(Andou.X, Andou.Y, Andou.Z)); Mat->SetVectorParameterValue("Vel", FLinearColor(Vel.X, Vel.Y, Vel.Z));
	Mat->SetVectorParameterValue("Cor", Cor); Mat->SetScalarParameterValue("Relogio", Relogio);
}

void ADKChuva::Mostrar(bool bCai, float Dt, float DtFx, bool bEsconde, const FLinearColor& Cor)
{
	Quanto = FMath::Clamp(Quanto + FMath::Min(Dt, 0.1f) * (bCai ? 1.f / 2.5f : -1.f / 1.6f), 0.f, 1.f); if (Quanto <= 0.f) { Parar(); return; }
	const FVector3f V = DKVento::Vetor() * 80.f + FVector3f(0, 0, -Queda); Andou += V * DtFx; Relogio += DtFx; // a gota não alcança o vento: vai a oito décimos dele
	if (Placas->IsVisible() == bEsconde) Placas->SetVisibility(!bEsconde); if (!bEsconde) Mandar(FMath::SmoothStep(0.f, 1.f, Quanto), V, Cor);
}

void ADKChuva::Parar() { Quanto = Relogio = 0.f; Andou = FVector3f::ZeroVector; if (Placas->IsVisible()) Placas->SetVisibility(false); }
void ADKChuva::Aquecer() { Mandar(1.f, FVector3f(0, 0, -Queda), FLinearColor(0.4f, 0.4f, 0.5f)); if (!Placas->IsVisible()) Placas->SetVisibility(true); }
