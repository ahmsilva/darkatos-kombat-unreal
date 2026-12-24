#include "DKCapa.h"
#include "Components/SkeletalMeshComponent.h"
#include "KismetProceduralMeshLibrary.h"

namespace
{
	constexpr float Comprimento = 120.f, Topo = 38.f, Barra = 80.f, Fatia = 1.f / 90.f;
	struct FCapsula { FName A, B; float R; };
	void Mola(FVector& A, FVector& B, float R, bool bFixo, float F = 1.f)
	{
		FVector D = B - A;
		const float S = FMath::Max(D.Size(), 0.001f);
		D *= (S - R) / S * F;
		if (bFixo) B -= D; else { A += D * 0.5f; B -= D * 0.5f; }
	}
	float Largura(int32 l, int32 Lin, int32 Col) { return FMath::Lerp(Topo, Barra, l / float(Lin - 1)) / (Col - 1); }
}

UDKCapa::UDKCapa(const FObjectInitializer& Init) : Super(Init)
{
	SetUsingAbsoluteLocation(true); SetUsingAbsoluteRotation(true); SetUsingAbsoluteScale(true);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	P.SetNumZeroed(Col * Lin); Antes.SetNumZeroed(Col * Lin); Pino.SetNumZeroed(Col);
}

void UDKCapa::Prender(USkeletalMeshComponent* Corpo)
{
	const FVector E = Corpo->GetSocketLocation("LeftArm"), D = Corpo->GetSocketLocation("RightArm"), Pescoco = Corpo->GetSocketLocation("Neck"), Meio = (E + D) * 0.5f;
	const FVector Lado = (E - D).GetSafeNormal(), Cima = (Pescoco - Corpo->GetSocketLocation("Spine")).GetSafeNormal();
	// esquerda x cima aponta para as costas nos eixos do Unreal (frente X, direita Y, cima Z)
	const FVector Costas = CostasCorpo = FVector::CrossProduct(Lado, Cima).GetSafeNormal();
	for (int32 k = 0; k < Col; k++)
	{
		const float U = k / float(Col - 1) * 2.f - 1.f;
		Pino[k] = Meio + Lado * (U * Topo * 0.5f) + Cima * (2.f - U * U * 2.5f) + Costas * (12.f - U * U * 6.f);
	}
}

void UDKCapa::Atualizar(USkeletalMeshComponent* Corpo, float Dt)
{
	if (!Corpo || !Corpo->GetSkeletalMeshAsset()) return;
	const FCapsula Caps[] = { { "Hips", "Spine2", 15.f }, { "Spine2", "Head", 14.f }, { "LeftUpLeg", "LeftLeg", 11.5f }, { "LeftLeg", "LeftFoot", 12.f }, { "RightUpLeg", "RightLeg", 11.5f }, { "RightLeg", "RightFoot", 12.f } };
	const float Dl = Comprimento / (Lin - 1);
	const FVector Costas = -Corpo->GetOwner()->GetActorForwardVector(), Velho = Pino[Col / 2];
	Prender(Corpo);
	const FVector Pulo = Pino[Col / 2] - Velho;
	if (!bPronta)
	{
		for (int32 i = 0; i < P.Num(); i++) { const int32 l = i / Col, k = i % Col; const float F = l / float(Lin - 1); P[i] = Pino[k] - FVector(0, 0, l * Dl) + Costas * (F * 12.f) + (Pino[k] - Pino[Col / 2]) * (F * (Barra / Topo - 1.f)); }
		Antes = P; bPronta = true;
	}
	else // o pano acompanha a maior parte do movimento: numa arrancada ele arrasta, mas não vira por cima da cabeça
	{
		const bool bTeleporte = Pulo.Size() > 200.f;
		const FVector Leva = bTeleporte ? Pulo : Pulo - (Pulo * 0.2f).GetClampedToMaxSize(200.f * Dt);
		if (!bTeleporte && Dt > 0.f) VelCorpo += (Pulo / Dt - VelCorpo) * (1.f - FMath::Exp(-15.f * Dt));
		for (int32 i = 0; i < P.Num(); i++) { P[i] += Leva; Antes[i] += Leva; }
	}

	Resto = FMath::Min(Resto + Dt, Fatia * 4.f);
	const float Atrito = FMath::Exp(-Fatia * 2.6f);
	const FVector Ar = (VelCorpo * -0.7f).GetClampedToMaxSize(3500.f); // o ar empurra a capa para trás no voo e some na freada
	for (; Resto >= Fatia; Resto -= Fatia)
	{
		Tempo += Fatia;
		for (int32 i = Col; i < P.Num(); i++)
		{
			const int32 l = i / Col, k = i % Col;
			const FVector Anda = (P[i] - Antes[i]) * Atrito;
			Antes[i] = P[i];
			const float Vento = (FMath::Sin(Tempo * 3.1f + k * 0.9f - l * 0.55f) * 1.6f + 1.f) * (0.4f + l * 0.12f);
			P[i] += Anda + (FVector(0, 0, -1300.f) + Costas * (Vento * 100.f) + Ar) * (Fatia * Fatia);
		}
		for (int32 v = 0; v < 5; v++)
		{
			for (int32 k = 0; k < Col; k++) P[k] = Pino[k];
			for (int32 l = 1; l < Lin; l++) for (int32 k = 0; k < Col; k++)
			{
				const int32 i = l * Col + k; const float W = Largura(l, Lin, Col);
				Mola(P[i - Col], P[i], Dl, l == 1);
				if (k) Mola(P[i - 1], P[i], W, false);
				if (k > 1) Mola(P[i - 2], P[i], W * 1.9f, false, 0.25f);
			}
		}
		for (int32 i = Col; i < P.Num(); i++)
		{
			for (const FCapsula& C : Caps) // o pano não entra no corpo
			{
				const FVector B = FMath::ClosestPointOnSegment(P[i], Corpo->GetSocketLocation(C.A), Corpo->GetSocketLocation(C.B));
				FVector D = P[i] - B;
				if (D.SizeSquared() >= C.R * C.R) continue;
				const float Dentro = FVector::DotProduct(D, CostasCorpo);
				if (Dentro < 0.f) D -= CostasCorpo * (2.f * Dentro);
				const FVector Fora = B + D.GetSafeNormal(KINDA_SMALL_NUMBER, CostasCorpo) * C.R;
				Antes[i] += Fora - P[i]; // o corpo afasta o pano sem arremessá-lo
				P[i] = Fora;
			}
			const FVector& Pn = Pino[i % Col];
			P[i] = Pn + (P[i] - Pn).GetClampedToMaxSize((i / Col) * Dl * 1.12f);
			if (P[i].Z < 3.f) { P[i].Z = 3.f; Antes[i] = FMath::Lerp(Antes[i], P[i], 0.4f); }
		}
	}
	Desenhar();
}

void UDKCapa::Desenhar()
{
	TArray<FVector2D> Uv; TArray<int32> Tri; TArray<FVector> Normais; TArray<FProcMeshTangent> Tan;
	for (int32 i = 0; i < P.Num(); i++) Uv.Add(FVector2D(i % Col / float(Col - 1), i / Col / float(Lin - 1)));
	for (int32 l = 0; l < Lin - 1; l++) for (int32 k = 0; k < Col - 1; k++) { const int32 i = l * Col + k; Tri.Append({ i, i + Col, i + 1, i + 1, i + Col, i + Col + 1 }); }
	UKismetProceduralMeshLibrary::CalculateTangentsForMesh(P, Tri, Uv, Normais, Tan);
	if (GetNumSections() == 0) CreateMeshSection_LinearColor(0, P, Tri, Normais, Uv, TArray<FLinearColor>(), Tan, false);
	else UpdateMeshSection_LinearColor(0, P, Normais, Uv, TArray<FLinearColor>(), Tan);
}
