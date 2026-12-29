#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Regras/Rocha.h"
#include "DKPedras.generated.h"

class ADKArena;
class ADKEfeitos;
class UDKSom;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FDKVisao;

/** As pedras que levaram golpe e os pedaços que caem delas. Quem cava e decide o que se solta é Regras/Rocha.cpp; aqui fica a malha de cada uma e o tombo dos pedaços, que é só imagem: eles batem no chão e no que sobrou da pedra, param e depois afundam na terra. */
UCLASS()
class ADKPedras : public AActor
{
	GENERATED_BODY()
public:
	ADKPedras();
	void Mostrar(dk::Partida& P, float Dt, const FDKVisao& Visao);
	void Limpar();
	/** um pedaço à vista atrás do aviso de preparo, para o material compilar antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;
	int32 Faltando = 0;
private:
	UProceduralMeshComponent* Nova();
	void Vestir(UProceduralMeshComponent* C, const dk::GradePedra& G, const FVector& Base, const FVector& Origem, const FLinearColor& Cor, TArray<FVector>* Apoios);
	struct FVistaPedra { const dk::Rocha* Quem = nullptr; int32 Versao = 0; };
	struct FCaco { int32 Peca = -1; std::shared_ptr<dk::Rocha> De; std::shared_ptr<dk::CacoPedra> Forma; FVector Pe, P, V, W; FQuat Q = FQuat::Identity; TArray<FVector> Apoios; FVector Base = FVector::ZeroVector; bool bTorre = false, bParte = false; float Raio = 1.f, Volume = 1.f, Idade = 0.f, Parado = 0.f, Quente = 1.f; bool bBateu = false, bDorme = false; int32 Some = 0; }; // Base: o meio dele contado do pé da pedra inteira; bTorre: tomba inteiro; bParte: bateu no chão e vai se partir. Some: a tomada em que saiu da frente da câmera (FDKVisao::Some)
	void Cair(FCaco& C, float Dt);
	void Acertar(FCaco& C, dk::Partida& P);
	void Largar(int32 i); bool Vestido(FCaco& C, const FLinearColor& Cor); void Partir(int32 i);
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Inteiras;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Pecas; // as dos pedaços, usadas de novo
	TArray<int32> Livres; TArray<FVistaPedra> Vistas; TArray<FCaco> Cacos; float Sossego = 0.f; bool bAquecendo = false;
};
