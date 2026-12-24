#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DKCapa.generated.h"

class USkeletalMeshComponent;

/** Capa de pano: grade de pontos presa nos ombros, puxada pelo movimento. Veio de src/capa.js do jogo original. */
UCLASS()
class UDKCapa : public UProceduralMeshComponent
{
	GENERATED_BODY()
public:
	UDKCapa(const FObjectInitializer& Init);
	void Atualizar(USkeletalMeshComponent* Corpo, float Dt);
private:
	static constexpr int32 Col = 9, Lin = 12;
	void Prender(USkeletalMeshComponent* Corpo);
	void Desenhar();
	TArray<FVector> P, Antes, Pino;
	float Tempo = 0.f, Resto = 0.f;
	FVector CostasCorpo = FVector::BackwardVector, VelCorpo = FVector::ZeroVector;
	bool bPronta = false;
};
