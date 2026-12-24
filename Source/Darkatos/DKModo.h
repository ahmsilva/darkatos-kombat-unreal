#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "DKModo.generated.h"

class ADKLutador;

/** Monta a arena por código, põe os dois lutadores e recomeça depois do nocaute */
UCLASS()
class ADKModo : public AGameModeBase
{
	GENERATED_BODY()
public:
	ADKModo();
	virtual void StartPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController*) override {} // os lutadores são criados em StartPlay
	void Recomecar();
	float TempoAviso = 0.f; // mostra a qualidade por alguns segundos depois de trocar
	bool bMostraQuadros = false;
	bool bPronto = false; // a luta só começa com os efeitos visuais prontos
	float TempoPreparo = 0.f;
	int32 MaisFaltam = 0;
	void Preparar();
	float Quadros = 60.f;
	float Quieto = 0.f;
	UPROPERTY() TObjectPtr<ADKLutador> Jogador;
	UPROPERTY() TObjectPtr<ADKLutador> Rival;
	float TempoFim = 0.f;
private:
	UPROPERTY() TArray<TObjectPtr<UObject>> Guardados; // animações e sons já na memória: nada engasga no meio da luta
	void MontarArena();
};

/** Vida, ki, contagem de golpes e a lição de treino na tela */
UCLASS()
class ADKPlacar : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
