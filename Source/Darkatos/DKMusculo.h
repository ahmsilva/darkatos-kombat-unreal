#pragma once
// A musculatura que se mexe: o osso do deltoide gira metade do que o braço girou, e as formas de músculo (Musculo_*) entram conforme a pose, para o ombro não murchar com o braço erguido e o bíceps crescer com o cotovelo dobrado.
// As formas saem de uma simulação da carne em volta dos ossos (Ferramentas/animar/musculos/gerar.py); em que pose cada uma aparece está em Content/Dados/musculos/<modelo>.json.
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DKMusculo.generated.h"

class USkeletalMesh;
class USkeletalMeshComponent;
struct FReferenceSkeleton;
struct FCompactPose;
struct FBlendedCurve;

class FDKMusculo
{
public:
	void Ler(const USkeletalMesh* Modelo);
	/** só os modelos que já ganharam o osso e as formas (importar.py musculos) */
	bool Tem() const { return bTem; }
	/** olha os braços da pose pronta, gira os deltoides e diz quanto de cada forma aparece. É a última coisa a mexer nos braços */
	void Aplicar(FCompactPose& Saida, FBlendedCurve& Curvas) const;
private:
	enum EOsso { Ombro, Braco, Ante, Mao, Deltoide, Quantos };
	struct FLado { int32 Indice[Quantos] = {}; FQuat RefOmbro = FQuat::Identity, RefBraco = FQuat::Identity; FVector4 Meio; TArray<FVector4> Amostras; TArray<float> Contas; TArray<FName> Nomes; FName Cotovelo[2]; };
	FLado Lados[2]; // primeiro a esquerda
	float Graus[3] = {}; // a dobra do cotovelo em repouso e nas duas formas dele
	bool bTem = false;
};

/** Os pontos de uma capa que encostam na pele, com os pesos e as formas da musculatura: sem isto o ombro cheio furaria o pano. Content/Dados/musculos/capa_<quem>.json, feito por Ferramentas/animar/musculos/capas.py na ordem dos pontos do arquivo da capa */
class FDKMusculoCapa
{
public:
	void Ler(const TCHAR* Quem, int32 Quantos);
	/** falso enquanto o modelo não tiver o osso do deltoide: aí valem os pesos do arquivo da capa */
	bool Serve(const FReferenceSkeleton& R) const;
	/** quanto cada ponto sai do lugar, no repouso, com as formas que o corpo mostra agora */
	void Levar(const USkeletalMeshComponent* Corpo, TArray<FVector>& Passo) const;
	TArray<FName> Ossos; TArray<TArray<TPair<int32, double>, TInlineAllocator<4>>> Pesos; // o osso é o lugar dele em Ossos
private:
	struct FForma { FName Nome; TArray<TPair<int32, FVector>> Anda; };
	TArray<FForma> Formas; bool bValido = false;
};

/** Põe a musculatura no modelo, dentro do editor; quem chama é Ferramentas/importar.py */
UCLASS()
class UDKMusculos : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Arquivo: Fonte/Musculos/<modelo>.bin. Cria os ossos dos deltoides, troca os pesos em volta deles e grava as formas. Rodar de novo troca tudo pelo que está no arquivo. Devolve o que fez, ou ERRO: e o motivo */
	UFUNCTION(BlueprintCallable, Category = "Darkatos") static FString Vestir(USkeletalMesh* Modelo, const FString& Arquivo);
};
