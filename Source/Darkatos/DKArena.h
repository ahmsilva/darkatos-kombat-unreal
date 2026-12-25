#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKArena.generated.h"

class UDecalComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class USkyLightComponent;
class UStaticMeshComponent;
namespace dk { class Cena; class Partida; }

/** O cenário: ilha de grama e terra, mar, montanhas, pedras que quebram, céu, luz e a imagem final. Traduzido de src/arena.js. */
UCLASS()
class ADKArena : public AActor
{
	GENERATED_BODY()
public:
	ADKArena();
	virtual void BeginPlay() override;
	/** as pedras ficam nos lugares das regras */
	void Montar(const dk::Partida& P);
	void Reiniciar();
	/** mancha de terra revirada no chão; Onde em centímetros, Raio em metros */
	void Marcar(const FVector& Onde, float Raio, const FLinearColor& Cor);
	/** some com as pedras quebradas e com as que ficam entre a câmera e o lutador; o céu acompanha quem luta */
	struct FVista { FVector Camera, Foco; class APlayerController* PC = nullptr; };
	void Atualizar(const dk::Partida& P, TArrayView<const FVista> Vistas);
	/** 0 = dia, 1 = tempestade: escurece o céu e as luzes */
	void Tempestade(float K);
	/** as cenas mandam no céu, na luz e na névoa; C nula: volta ao dia */
	void Luz(const dk::Cena* C);
	/** os menus usam a luz do céu com outra força; negativo devolve a da arena */
	void LuzDoPalco(float X);
	int32 Faltando = 0; // peças do cenário que não vieram, para o teste automático
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ceu;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chao;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mar;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Montanhas;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Capim;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sol;
	UPROPERTY() TObjectPtr<USkyLightComponent> LuzCeu;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Nevoa;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Imagem;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCeu;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pedras;
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Marcas;
	int32 VezMarca = 0; float Escuro = 0.f; bool bLuzPropria = false;
	void ClaraoCeu(float X);
};
