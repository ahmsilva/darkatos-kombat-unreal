#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKArvores.generated.h"

class ADKArena;
class ADKEfeitos;
class UDKSom;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
namespace dk { class Partida; }

/** Árvores 3D AAA da arena com casca e folhas PBR, balanço sincronizado com o vento global (DKVento),
    corte real ao meio pela espada do Boris, quebra violenta por poderes/impactos e folhas soltas voando no vento. */
UCLASS()
class ADKArvores : public AActor
{
	GENERATED_BODY()
public:
	ADKArvores();
	/** Posiciona e constrói as 18 árvores da arena (6 na zona de combate + 12 no perímetro), evitando sobrepor pedras. */
	void Montar(const dk::Partida& P);
	/** Atualiza vento nos materiais, detecta cortes de espada e quebras por poderes, simula peças caídas e folhas voando. */
	void Mostrar(dk::Partida& P, float Dt);
	/** Remove todas as árvores, peças caídas e folhas soltas. */
	void Limpar();

	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;

private:
	struct FGalho
	{
		float InicioZ = 2.f;
		FVector Origem = FVector::ZeroVector; // relativo à base da árvore, em metros (Z cima)
		FVector Dir = FVector(1, 0, 0.5f);
		float Comp = 2.f, RaioIni = 0.16f, RaioFim = 0.04f;
	};

	struct FCarta
	{
		FVector Pos = FVector::ZeroVector; // relativo à base da árvore, em metros (Z cima)
		FVector EixoU = FVector::RightVector;
		FVector EixoV = FVector::UpVector;
		FVector Normal = FVector::ForwardVector;
		FLinearColor Cor = FLinearColor::White;
		float Tam = 1.8f, Fase = 0.f;
	};

	struct FArvore
	{
		FVector BaseM = FVector::ZeroVector; // metros no mundo Unreal (Z = 0)
		float HTronco = 5.5f, HTotal = 8.5f, RaioBase = 0.44f, RaioTopo = 0.18f;
		float CurvaX = 0.f, CurvaY = 0.f, Giro = 0.f;
		float TocoZ = 0.f;
		bool bEmPe = true;
		TArray<FGalho> Galhos;
		TArray<FCarta> Cartas;
		int32 CompIdx = -1;
	};

	struct FCaida
	{
		int32 CompIdx = -1;
		FVector P = FVector::ZeroVector; // centro de massa em metros Unreal
		FVector V = FVector::ZeroVector; // m/s
		FVector W = FVector::ZeroVector; // rad/s
		FQuat Q = FQuat::Identity;
		TArray<FVector> Apoios;          // pontos de colisão locais em metros
		float Raio = 1.5f, Idade = 0.f, Parado = 0.f;
		bool bBateu = false, bDorme = false, bComCopa = true;
	};

	struct FFolhaSolta
	{
		FVector P = FVector::ZeroVector; // metros Unreal
		FVector V = FVector::ZeroVector; // m/s
		FVector Eixo = FVector::UpVector;
		float Ang = 0.f, VelAng = 3.f, Tam = 0.19f, Idade = 0.f, Vida = 7.f, Fase = 0.f;
		FLinearColor Cor = FLinearColor::White;
	};

	void GarantirMateriais();
	UProceduralMeshComponent* CriarComp(bool bCaido);
	FVector CentroTronco(const FArvore& A, float Z) const;
	float RaioTronco(const FArvore& A, float Z) const;
	void ConstruirFatia(
		UProceduralMeshComponent* C, const FArvore& A,
		float ZMin, float ZMax, bool bTampaBaixo, bool bTampaCima, bool bComCopa,
		const FVector& OrigemM, TArray<FVector>* OutApoios) const;
	void ConstruirTora(
		UProceduralMeshComponent* C, float Comp, float Raio, float HTotal,
		TArray<FVector>* OutApoios) const;
	void CortarArvore(FArvore& A, float CorteZ, const FVector& DirCorte);
	void QuebrarArvore(FArvore& A, float QuebraZ, const FVector& DirImp, float ForcaImp);
	void SoltarFolhas(const FVector& CentroM, float RaioM, int32 N, const FVector& ImpulsoM);
	void SimularCaida(FCaida& C, float Dt);
	void AtualizarFolhas(float Dt, bool bLonge);
	void LiberarCaida(int32 Idx);

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatTroncoFixo;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatFolhaFixa;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatTroncoCaido;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatFolhaCaida;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> MalhaFolhas;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> CompsArvores;
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> CompsCaidas;

	TArray<FArvore> Arvores;
	TArray<FCaida> Caidas;
	TArray<int32> LivresCaidas;
	TArray<FFolhaSolta> Folhas;
	float TempoFolha = 0.f, SossegoSom = 0.f, Relogio = 0.f;
	bool bMontadas = false;
};
