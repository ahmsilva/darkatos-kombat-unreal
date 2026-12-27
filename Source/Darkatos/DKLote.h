#pragma once
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "DKLote.generated.h"

/** uma peça de efeito já calculada, em centímetros do mundo. O que cada número quer dizer está em Ferramentas/materiais/<material>.hlsl */
struct FDKPeca
{
	enum class ETipo : uint8 { Ponto, Sombra, Poeira, Filme, Fagulha, Corte, Onda, Aura, Solar, Bola, Raio };
	ETipo Tipo = ETipo::Ponto;
	FVector3f P = FVector3f::ZeroVector, Q = FVector3f::ZeroVector; // lugar; velocidade, puxão da aura, eixo do corpo na aura solar, direção do raio ou para onde o filme se estica (tamanho = quantas vezes)
	FVector3f Cor = FVector3f::OneVector, Quente = FVector3f::OneVector;
	float Tam = 1.f, N[8] = {};
};

/** um relâmpago: caminho principal e galhos, cada ponto com a sua força */
struct FDKFio { TArray<FVector3f> P; TArray<float> F; FVector3f Cor, Quente; float Larg = 0.f, Alfa = 1.f; bool bPreto = false, bVeu = false; int32 Tronco = 33, Galho = 9; }; // bVeu: só o ar aceso em volta; Tronco e Galho: quantos pontos cada um tem

/** Desenha muitas peças de uma vez, sempre viradas para quem olha. Serve para qualquer número de câmeras (a tela dividida usa duas). */
UCLASS()
class UDKLote : public UPrimitiveComponent
{
	GENERATED_BODY()
public:
	UDKLote(const FObjectInitializer& Init);
	void Usar(UMaterialInterface* M, int32 Ordem);
	/** troca tudo o que aparece; chamar uma vez por quadro */
	void Mandar(TArray<FDKPeca>&& P, TArray<FDKFio>&& F = TArray<FDKFio>());
	virtual FPrimitiveSceneProxy* CreateSceneProxy() override;
	virtual FBoxSphereBounds CalcBounds(const FTransform&) const override { return FBoxSphereBounds(FVector::ZeroVector, FVector(1e6), 1e6); }
	virtual void GetUsedMaterials(TArray<UMaterialInterface*>& Quais, bool) const override { if (Mat) Quais.Add(Mat); }
	virtual int32 GetNumMaterials() const override { return 1; }
	virtual UMaterialInterface* GetMaterial(int32) const override { return Mat; }
protected:
	virtual void SendRenderDynamicData_Concurrent() override;
private:
	UPROPERTY() TObjectPtr<UMaterialInterface> Mat;
	TArray<FDKPeca> Pecas; TArray<FDKFio> Fios; bool bVazio = true;
};
