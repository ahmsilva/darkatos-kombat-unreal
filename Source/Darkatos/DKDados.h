#pragma once
#include "CoreMinimal.h"
#include "DKDados.generated.h"

// Números do lutador, lidos de Content/Dados/dedos.json. Mude lá: é texto, o Git junta normalmente.
USTRUCT()
struct FDKGolpe
{
	GENERATED_BODY()
	UPROPERTY() float Impacto = 0.13f;   // quando acerta, em segundos
	UPROPERTY() float Duracao = 0.35f;
	UPROPERTY() float Dano = 15.f;
	UPROPERTY() float Lanca = 0.f;       // m/s; acima de zero arremessa
	UPROPERTY() int32 Altura = 0;        // 1 joga para cima, -1 para baixo
	UPROPERTY() FString Zona = TEXT("corpo");
	UPROPERTY() int32 Lado = 1;
	UPROPERTY() bool Varre = false;
	UPROPERTY() FString Membro;
};

USTRUCT()
struct FDKNumeros
{
	GENERATED_BODY()
	UPROPERTY() FString Nome;
	UPROPERTY() float Altura = 180.f;
	UPROPERTY() float Vida = 1000.f;
	UPROPERTY() float Forca = 1.f;
	UPROPERTY() float Energia = 1.f;
	UPROPERTY() float Velocidade = 1.f;
	UPROPERTY() float KiMax = 100.f;
	UPROPERTY() float KiInicial = 40.f;
	UPROPERTY() float KiCarga = 38.f;
	UPROPERTY() float KiNatural = 1.5f;
	UPROPERTY() float Andar = 1300.f;
	UPROPERTY() float VoarVertical = 1500.f;
	UPROPERTY() float VooRapido = 4000.f;
	UPROPERTY() float VooRapidoKi = 11.f;
};

USTRUCT()
struct FDKRaio
{
	GENERATED_BODY()
	UPROPERTY() float Custo = 60.f;
	UPROPERTY() float Carga = 0.75f;
	UPROPERTY() float Duracao = 1.35f;
	UPROPERTY() float Dano = 230.f;
	UPROPERTY() float Velocidade = 15000.f;
};

USTRUCT()
struct FDKDados
{
	GENERATED_BODY()
	UPROPERTY() FDKNumeros Lutador;
	UPROPERTY() FDKRaio Raio;
	UPROPERTY() TArray<FString> Combo;
	UPROPERTY() TArray<FString> ComboChute;
	UPROPERTY() TMap<FString, FDKGolpe> Golpes;

	bool Carregar(const FString& Arquivo);
};
