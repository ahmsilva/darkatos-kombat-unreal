#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Scalability.h"
#include "DKMedir.generated.h"

class ADKModo;

/** Mede o jogo em cada qualidade gráfica, sem limite de quadros. Ligado com -DKMedir (e -DKEstrago, para explodir carros e prédios sem parar na Praça Sete); resultado em resultado.txt, ao lado do jogo */
UCLASS()
class ADKMedir : public AActor
{
	GENERATED_BODY()
public:
	ADKMedir();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<ADKModo> Modo;
private:
	void Aplicar();
	Scalability::FQualityLevels Antes; // o Unreal guarda a qualidade ao sair: no fim volta a que estava
	int32 Atual = -1;
	float T = 0.f;
	double Relogio = 0.0, SomaGpu = 0.0, SomaPontos = 0.0;
	TArray<float> Tempos;
	FString Relatorio;
};
