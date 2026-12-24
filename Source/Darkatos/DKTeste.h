#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKTeste.generated.h"

class ADKModo;
struct FDKEntrada;

/** Joga sozinho e confere as regras. Ligado com -DKTeste na linha de comando; fotos em Saved/Teste.
    As fotos travam a tela: para conferir regras use também -usefixedtimestep -fps=60; para medir velocidade, -DKSemFotos. */
UCLASS()
class ADKTeste : public AActor
{
	GENERATED_BODY()
public:
	ADKTeste();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<ADKModo> Modo;
private:
	struct FPasso
	{
		FString Nome;
		float Dura;
		TArray<float> Fotos;
		TFunction<void()> Comeca;
		TFunction<void(FDKEntrada&, float)> Joga;
		TFunction<FString()> Confere; // vazio quando deu certo
	};
	void Montar();
	void Anotar(const FString& Linha);
	TArray<FPasso> Passos;
	FString Relatorio;
	int32 Atual = -1, Falhas = 0, Foto = 0, Quadros = 0, MaxSeguidos = 0;
	float T = 0.f, Espera = 3.f, PiorQuadro = 0.f, VidaAntes = 0.f, MaxAltura = 0.f, MaxVel = 0.f;
	double Soma = 0.0, Relogio = 0.0;
	bool bSemFotos = false, bArremessou = false, bReagiu = false;
	FVector PosAntes = FVector::ZeroVector;
};
