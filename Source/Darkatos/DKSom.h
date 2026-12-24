#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DKSom.generated.h"

class UAudioComponent;
class USoundBase;

/** Sons, falas e narrador, com as regras de src/som.js: quando repete, quem interrompe quem */
UCLASS()
class UDKSom : public UObject
{
	GENERATED_BODY()
public:
	void Preparar(UObject* Mundo);
	void Tocar(const FString& Nome);
	/** devolve true se a fala saiu */
	bool Falar(const FString& Quem, const FString& Rival, const FString& Evento);
	void Narrar(const FString& Evento);
	float DuracaoNarrador(const FString& Evento);
	void Tick();
	void Calar();
private:
	struct FRegra { float Chance = 1.f; int32 Prio = 2; float Espera = 0.f; };
	struct FVoz { FString Evento; int32 Prio = -1; double Fim = -1.0; TMap<FString, double> Ultima; TMap<FString, int32> Vez; };
	USoundBase* Abrir(const FString& Nome);
	TArray<USoundBase*> Versoes(const FString& Nome);
	bool Dizer(const FString& Quem, const FString& Evento, const FRegra& R);
	double Agora() const;
	TMap<FString, int32> Sons, Ultimo;
	TMap<FString, float> Lacos;
	TMap<FString, double> Quando, FimLaco;
	TMap<FString, TMap<FString, FRegra>> Falas;
	TMap<FString, FVoz> Vozes;
	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Abertos;
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> Tocando;
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> Boca;
	UPROPERTY() TObjectPtr<UObject> Onde;
};
