#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DKModo.generated.h"

class ACameraActor;
class ADKEfeitos;
class ADKLutador;
class AStaticMeshActor;
class UDKSom;
struct FDKCamera;
namespace dk { class Partida; struct Saida; }

/** Liga as regras (pasta Regras) à tela: monta a arena, lê os comandos, avança a luta e mostra o resultado */
UCLASS()
class ADKModo : public AGameModeBase
{
	GENERATED_BODY()
public:
	ADKModo();
	virtual void StartPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController*) override {} // não há peão: os comandos vão direto para as regras
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	/** começa uma luta nova, do primeiro round */
	void Comecar();
	/** espera o Unreal preparar os efeitos visuais antes de lutar */
	void Preparar();
	/** muda a dificuldade do rival; Qual: treino, facil, normal ou dificil */
	void MudarNivel(const FString& Qual);
	/** troca os dois lutadores e começa outra luta; Eu e Outro: id de personagens.json */
	void Escalar(const FString& Eu, const FString& Outro);

	TSharedPtr<dk::Partida> Luta;
	UPROPERTY() TObjectPtr<ADKLutador> Jogador;
	UPROPERTY() TObjectPtr<ADKLutador> Rival;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;

	bool bPronto = false, bMostraQuadros = false, bMostraAjuda = true;
	int32 MaisFaltam = 0;
	float TempoPreparo = 0.f, Quadros = 60.f, TempoAviso = 0.f; // TempoAviso: mostra qualidade e nível depois de trocar
	struct FAviso { FString Texto; float Tempo = 0.f; };
	FAviso Avisos[2], Letreiro;
	int32 Combo[2] = { 0, 0 }; float TempoCombo[2] = { 0.f, 0.f };
private:
	void MontarArena();
	void MontarPedras();
	void LerComandos();
	void Atalhos();
	void Pedras();
	TSharedPtr<dk::Saida> Liga;
	TSharedPtr<FDKCamera> Cam;
	TArray<bool> Apertadas;
	float Quieto = 0.f;
	int32 RoundVisto = -1;
	UPROPERTY() TObjectPtr<ACameraActor> Olho;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Rochas;
	UPROPERTY() TArray<TObjectPtr<UObject>> Guardados; // animações e sons já na memória: nada engasga no meio da luta
};
