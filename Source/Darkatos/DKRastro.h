#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DKRastro.generated.h"

/** Fita que a lâmina deixa no ar. Veio da classe Rastro de src/espada.js do jogo original. */
UCLASS()
class UDKRastro : public UProceduralMeshComponent
{
	GENERATED_BODY()
public:
	UDKRastro(const FObjectInitializer& Init);
	/** Base e Ponta da lâmina neste quadro; bRisca: a lâmina está cortando */
	void Passo(const FVector& Base, const FVector& Ponta, bool bRisca, float Dt);
	void Limpar();
	FLinearColor Cor = FLinearColor::White;
private:
	struct FMarca { FVector Base, Ponta; float Vida; };
	TArray<FMarca> Marcas;
	static constexpr int32 Fatias = 40;
};
