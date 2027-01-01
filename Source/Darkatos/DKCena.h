#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Regras/Cena.h"
#include "DKCena.generated.h"

class ADKEfeitos;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;
struct FDKOrbita;

/** O que só aparece nos especiais e nas cenas finais: o dragão de raios, a Terra, a lua, o sol e as estrelas. Não decide nada: lê o que Regras/Cena.cpp calculou e mostra. */
UCLASS()
class ADKCena : public AActor
{
	GENERATED_BODY()
public:
	ADKCena();
	virtual void BeginPlay() override;
	/** C nula: nada no ar. Entre: quanto falta para o próximo passo das regras */
	const struct FDKVisao* Visao = nullptr; TArray<int32> SomeCaco; // nem os estilhaços do meteoro ficam na frente de quem luta
	void Mostrar(const dk::Cena* C, double Entre, const FDKOrbita* O = nullptr); // O: a transformação do Soberano, em órbita
	/** deixa tudo à vista atrás do aviso de preparo, para os efeitos compilarem antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	int32 Faltando = 0; // peças que não vieram, para o teste automático
private:
	enum EPeca { Estrelas, Terra, Cascalho, Halo, FogoTerra, Anel, Lua, ClaraoLua, Sol, Coroa, JatoSol, LuaPartida, CascalhoLua, FogoLua, Saturno, AnelSaturno, Galaxia, SolRaff, CoroaRaff, JatoSolRaff, LuaPartidaRaff, CascalhoLuaRaff, FogoLuaRaff, Orbita, Massa, Marte, MartePartido, CascalhoMarte, FogoMarte, Orbitas, CeuMarte, Cauda, Mundo, NPecas = Mundo + dk::Cena::MUNDOS };
	/** os estilhaços da batida: pedra partida em faces, nunca um bloco */
	void Destrocos(const dk::Cena* C, double Entre);
	/** onde o Raff pousa em Marte: dunas e pedras num planeta pequeno, que se vê encurvar */
	void FazerMarte();
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> ChaoMarte;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChaoMarte;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Cacos;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCacos;
	/** 0: a pedra do Tengai Shinsei, de raio 1 m, com a forma de Content/Dados/meteoro.alto (Ferramentas/cenas/meteoro.py); o tamanho vem da escala. 1: a laje em que o Boris fica de pé no fim, plana em cima */
	void FazerMeteoros();
	void Meteoros(const dk::Cena* C, double Entre);
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Rochas;
	void Dragao(const dk::Fera& F, const FLinearColor& Cor);
	void Numero(int32 Qual, FName Nome, double V);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pecas;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Corpo;
	/** a luz do sol em quem está na frente dele: fica atrás do lutador e morre junto com o sol */
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzSol;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCorpo;
	/** pontos do dragão, de Content/Dados/fera.bin (Ferramentas/cenas/dragao.py): lugar e direção em relação à peça de cada um */
	TArray<FVector3f> Lugar, Face; TArray<uint8> Dono; TArray<int32> Tri; TArray<FVector2D> Uv0, Uv1, Uv2, Uv3; TArray<FVector> Pontos, Faces;
};
