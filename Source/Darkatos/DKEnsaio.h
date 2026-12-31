#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKEnsaio.generated.h"

class ADKModo;
class ACameraActor;
namespace dk { struct Comandos; }

/** Ensaio dos movimentos: joga trechos curtos com uma câmera que acompanha o lutador e fotografa quadro a quadro, para julgar o
    movimento e não uma pose só. Uso: -DKEnsaio=Cruzeiro+Curva (ou Tudo) -DKEu=dedos -usefixedtimestep -fps=60; fotos em Saved/Ensaio.
    Também mede tranco (graus que um osso pula de um quadro para o outro) e pé que escorrega. */
UCLASS()
class ADKEnsaio : public AActor
{
	GENERATED_BODY()
public:
	ADKEnsaio();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<ADKModo> Modo;
private:
	struct FTrecho
	{
		FString Nome;
		float De, Ate; int32 Fotos; // quando começa e termina de fotografar
		float Angulo, Longe; // da câmera em volta do lutador: 90 é o lado direito, 180 as costas; em graus e centímetros
		TFunction<void()> Comeca;
		TFunction<void(dk::Comandos&)> Joga;
		bool bJogo = false; // filma com a câmera do jogo
		bool bRival = false; // acompanha o rival (quem apanha)
	};
	void Montar();
	void Medir(float Dt);
	TArray<FTrecho> Trechos;
	int32 Atual = -1, Foto = 0, Quadro = 0;
	float T = 0.f, Espera = 1.f, Olhar = 0.f;
	bool bApertou = false; float Ritmo = 0.f;
	FString Quem;
	FVector Foco = FVector::ZeroVector;
	struct FMedida { TArray<FQuat> Antes; FVector Pe[2]; FVector Lugar; float Pior = 0.f; FString Onde; float Escorrega = 0.f; int32 Contatos = 0; bool bTem = false; } Medida;
	UPROPERTY() TObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<AActor> DoJogo; // a câmera da luta
};
