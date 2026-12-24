#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DKPlacar.generated.h"

/** Vida, ki, habilidades, relógio, rounds, combos e avisos na tela */
UCLASS()
class ADKPlacar : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
private:
	/** Lado: 0 começa em X, 0,5 fica centrado em X, 1 termina em X */
	void Texto(const FString& S, float X, float Y, float Tam, const FLinearColor& Cor, float Lado = 0.f);
	float Faixa = 0.f, TCartao = 0.f; int32 CartaoVisto = 0; // cenas: quanto as faixas pretas já entraram e há quanto tempo o cartão mudou
};
