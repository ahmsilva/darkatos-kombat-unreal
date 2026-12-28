#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKArena.generated.h"

class UDecalComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPlanarReflectionComponent;
class UPointLightComponent;
class UPostProcessComponent;
class USkyLightComponent;
class UStaticMeshComponent;
namespace dk { class Cena; class Partida; struct V; }
struct FDKOrbita;
struct FDKVisao;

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
	/** some com as pedras quebradas e, só nas cenas, com as que ficam na frente da câmera; o céu acompanha quem luta */
	struct FVista { FVector Camera, Foco; };
	void Atualizar(const dk::Partida& P, TArrayView<const FVista> Vistas, const FDKVisao& Visao);
	/** 0 = dia, 1 = tempestade: escurece o céu e as luzes */
	void Tempestade(float K);
	/** a tempestade do Boris molha o chão e enche as poças; pedir a cada quadro, falso: vai secando */
	void Molhar(bool bSim, float Dt);
	/** o planeta destruído: outro chão, mar de lava, montanhas queimadas, outro céu e pedaços do mundo no ar. Falso: tudo de volta */
	void Fim(bool bSim);
	/** as cenas mandam no céu, na luz, na névoa e na brasa do chão aberto; C nula: volta ao dia */
	void Luz(const dk::Cena* C, float Breu = 0.f, const dk::V* Lava = nullptr, const FDKOrbita* O = nullptr); // O: em órbita, só existe a luz do sol da cena, que vem de lá e faz as sombras. Breu: quanto a transformação escurece o céu; Lava: o centro do mapa destruído, que fica escuro e em brasa
	/** um raio acende as nuvens por dentro e clareia a ilha; pedir a cada quadro, Forca 0 = nenhum */
	void Relampejar(const FVector& Onde, float Forca);
	/** os menus usam a luz do céu com outra força; negativo devolve a da arena */
	void LuzDoPalco(float X);
	/** quanto o ar da ilha está à vista e aceso, de 0 a 1: no espaço, zero. E para onde vai a luz do sol, para a poeira solta no ar (ADKEfeitos) */
	float ArAceso() const; FVector RumoDaLuz() const; bool NoFim() const { return bFim; }
	/** o material do chão, para DKRuina abrir buracos nele (Ferramentas/materiais/buraco.hlsl) */
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChao;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChaoFim;
	/** a pedra i já quebrada, no lugar da de fábrica; nula: inteira. Some e aparece junto com ela */
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Trocas;
	int32 Faltando = 0; // peças do cenário que não vieram, para o teste automático
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ceu;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chao;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mar;
	UPROPERTY() TObjectPtr<UPlanarReflectionComponent> ReflexoMar;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Montanhas;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Capim;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sol;
	UPROPERTY() TObjectPtr<USkyLightComponent> LuzCeu;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Nevoa;
	/** caixa sobre a ilha que enche a névoa volumétrica com os bancos baixos (Ferramentas/materiais/nevoa.hlsl) */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bruma;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzBrasa;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Imagem;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCeu;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> DeDia; // os quatro materiais de sempre: céu, mar, chão e montanhas
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> DoFim; // e os do planeta destruído, na mesma ordem
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pedacos; // do planeta, boiando no ar
	TArray<FTransform> LugarPedaco; // de onde cada um balança
	bool bFim = false;
	TArray<int32> SomePedra, SomePedaco; // a tomada em que cada um saiu da frente da câmera (FDKVisao::Some)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatBruma;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCapim;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pedras;
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Marcas;
	int32 VezMarca = 0;
	/** tudo de que a luz da arena depende; Acender só mexe nas luzes quando algo aqui muda */
	struct FEstado
	{
		float Escuro = 0.f, Sol = 1.f, Ceu = 1.f, Brasa = 0.f; bool bPropria = false, bNoite = false, bFim = false, bOrbita = false, bAstro = false; FLinearColor Cor = FLinearColor::Black; FVector Onde = FVector::ZeroVector, Rumo = FVector::ZeroVector; float Carga = 0.f, Altura = 1.f;
		bool operator==(const FEstado&) const = default;
	};
	FEstado Agora, Aceso;
	void Acender(bool bForcar = false);
	void ClaraoCeu(float X);
	bool bSolFora = false, bSolAlto = false; // a luz do sol está virada para a cena em órbita; ou no lugar das cenas de fora da ilha
	float Molhado = 0.f; // o chão, de 0 (seco) a 1 (encharcado)
	float CeuBase = 1.f, Raio = 0.f;
};
