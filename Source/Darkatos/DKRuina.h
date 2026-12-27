#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Regras/Cena.h"
#include "Regras/Regras.h"
#include "DKRuina.generated.h"

class ADKArena;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

/** O chão aberto pelos especiais: cratera ou vala em brasa, placas de chão partido e rachaduras. Não decide nada: lê dk::Ruina de Regras/Cena.cpp.
 *  As malhas são feitas uma vez só; quem abre, afunda, levanta e assenta é a placa de vídeo (Ferramentas/materiais/ruina.hlsl), com os números que Aplicar manda. */
UCLASS()
class ADKRuina : public AActor
{
	GENERATED_BODY()
public:
	ADKRuina();
	virtual void BeginPlay() override;
	/** acha no cenário os materiais que sabem abrir buraco: o chão e o capim */
	void Preparar(ADKArena* Arena);
	/** C nula: a luta voltou e fica só a marca no chão. Entre: quanto falta para o próximo passo das regras */
	void Mostrar(const dk::Cena* C, double Entre, float Dt);
	/** o mapa destruído: rachaduras de lava na ilha inteira e o capim queimado. Chamar depois de Mostrar */
	void Devastar(const dk::Partida& P);
	/** chão inteiro de novo, sem marca */
	void Limpar();
	/** deixa tudo à vista atrás do aviso de preparo, para os materiais compilarem antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	/** altura do chão em metros num ponto do Unreal, também em metros: a mesma conta de ruina.hlsl, sem as asperezas da parede */
	float Piso(float X, float Y) const;
	int32 Faltando = 0; // peças que não vieram, para o teste automático
private:
	void Aplicar(const dk::Ruina& R, const FVector& Rumo);
	void Apagar(bool bMarca);
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Poco;
	/** as placas de chão partido: em roda para as crateras, em faixa para a vala */
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Placas[2];
	UPROPERTY() TObjectPtr<UDecalComponent> Rachas;
	UPROPERTY() TObjectPtr<UDecalComponent> Lava; // as do mapa destruído, à parte das que cada cena abre
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatLava;
	bool bDevasta = false, bQueimou = false;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Luzes;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats; // os da ruína
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Chaos; // os do cenário
	/** a última ruína mostrada: dela sobra a marca depois da cena */
	dk::Ruina Ult; bool bMarca = false, bSujo = false; float Relogio = 0.f, Resfria = 1.f;
	/** o que Piso usa: eixo, para onde o poço entorta, raio da boca, do fundo, fundura e quanto a vala já tem no começo */
	struct { FVector2f A, B, Torto; float Corte = 0.f, Base = 0.f, Fundo = 0.f, Raso = 1.f; } Oco;
};
