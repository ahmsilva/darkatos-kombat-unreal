#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKEfeitos.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
namespace dk { class Partida; struct V; enum class Fx; }

USTRUCT()
struct FDKParte
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UStaticMeshComponent> C = nullptr;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat = nullptr;
	FVector Vel = FVector::ZeroVector, De = FVector::OneVector, Ate = FVector::OneVector; // tamanhos em metros
	float T = 0.f, Dura = 0.f, Forca = 1.f, Cai = 0.f;
};

/** Efeitos simples feitos de formas que crescem e somem. Na etapa da arena entram os definitivos, só aqui. */
UCLASS()
class ADKEfeitos : public AActor
{
	GENERATED_BODY()
public:
	ADKEfeitos();
	virtual void BeginPlay() override;
	void Soltar(dk::Fx Qual, const FVector& Onde, const FVector& Ate, const FLinearColor& Cor, float Tam, float Outro);
	void Puff(const FVector& Onde, const FVector& Vel, const FLinearColor& Cor, float De, float Ate, float Dura, float Forca);
	/** labaredas soltas em volta de um ponto; Raio em metros, Vel é o movimento da bola e o fogo fica para trás */
	void Labareda(const FVector& Onde, float Raio, const FVector& Vel, int32 Quantas);
	void Atualizar(float Dt);
	void Tiros(const dk::Partida& P);
	void Limpar();
	float Clarao = 0.f; // brilho branco na tela inteira
private:
	enum EForma { Energia, Casca, Poeira, Pedra, Risco, Fogo, Formas };
	void Por(EForma F, const FVector& Onde, const FRotator& Giro, const FVector& De, const FVector& Ate, float Dura, const FLinearColor& Cor, float Forca, const FVector& Vel = FVector::ZeroVector, float Cai = 0.f);
	UStaticMeshComponent* Peca(UStaticMesh* M, UMaterialInterface* Mat);
	void Luz(const FVector& Onde, const FLinearColor& Cor, float Forca);
	UPROPERTY() TArray<FDKParte> Partes; // blocos iguais, um por forma
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bolas;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatBolas;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatTreva;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Luzes;
	TArray<float> LuzForca;
	int32 Vez[Formas] = {}, VezLuz = 0;
	static constexpr int32 PorForma = 36, MaxTiros = 40;
};
