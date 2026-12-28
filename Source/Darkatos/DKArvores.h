#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKArvores.generated.h"

class ADKArena;
class ADKEfeitos;
class UDKSom;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
struct FDKVisao;
namespace dk { class Partida; }

/** Coqueiros 3D AAA da arena com tronco anelado PBR, cacho de cocos, 11–14 folhas (fronds) arqueadas em 2 camadas,
    balanço sincronizado com o vento global (DKVento), corte real ao meio pela espada do Boris, quebra por poderes,
    folhas soltas voando no vento e pólen dourado atmosférico. */
UCLASS()
class ADKArvores : public AActor
{
	GENERATED_BODY()
public:
	ADKArvores();
	/** Posiciona e constrói os 10 coqueiros da arena (4 na zona de combate + 6 no perímetro), evitando sobrepor pedras. */
	void Montar(const dk::Partida& P);
	/** Atualiza vento nos materiais, detecta cortes de espada e quebras por poderes, simula peças caídas, folhas e pólen. */
	void Mostrar(dk::Partida& P, float Dt, const FDKVisao& Visao);
	/** Remove todos os coqueiros, peças caídas e folhas soltas. */
	void Limpar();

	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;

private:
	struct FPalma
	{
		float Azimute = 0.f;
		float ElevIni = 0.4f;  // ângulo inicial saindo da coroa (rad)
		float Comp = 4.2f;     // comprimento (m)
		float Larg = 1.85f;    // largura máxima (m)
		float Queda = 1.45f;   // arqueamento vertical para baixo (m)
		float Rolagem = 0.f;   // leve inclinação lateral (rad)
		float Fase = 0.f;      // fase aleatória para tremor independente no vento
		float DeslocZ = 0.f;   // deslocamento vertical na coroa (camada inferior vs superior)
		FLinearColor CorBase = FLinearColor(0.55f, 0.72f, 0.42f, 1.f);
		FLinearColor CorPonta = FLinearColor(0.94f, 1.04f, 0.76f, 1.f);
	};

	struct FCoco
	{
		FVector Offset = FVector::ZeroVector; // relativo ao topo do tronco (m)
		float Raio = 0.17f;
		FLinearColor Cor = FLinearColor(0.42f, 0.30f, 0.15f, 1.f);
	};

	struct FArvore
	{
		FVector BaseM = FVector::ZeroVector; // metros no mundo Unreal (Z = 0)
		float HTronco = 13.5f, HTotal = 16.5f, RaioBase = 0.38f, RaioTopo = 0.17f;
		float CurvaX = 0.f, CurvaY = 0.f, Giro = 0.f;
		float TocoZ = 0.f;
		bool bEmPe = true;
		TArray<FCoco> Cocos;
		TArray<FPalma> Palmas;
		int32 CompIdx = -1;
		int32 Some = 0;        // a tomada em que saiu da frente da câmera (FDKVisao::Some)
	};

	struct FCaida
	{
		int32 CompIdx = -1;
		FVector P = FVector::ZeroVector; // centro de massa em metros Unreal
		FVector V = FVector::ZeroVector; // m/s
		FVector W = FVector::ZeroVector; // rad/s
		FQuat Q = FQuat::Identity;
		TArray<FVector> Apoios;          // pontos de colisão locais em metros
		float Raio = 2.0f, Idade = 0.f, Parado = 0.f;
		bool bBateu = false, bDorme = false, bComCopa = true;
		int32 Some = 0;
	};

	struct FFolhaSolta
	{
		FVector P = FVector::ZeroVector; // metros Unreal
		FVector V = FVector::ZeroVector; // m/s
		FVector Eixo = FVector::UpVector;
		float Ang = 0.f, VelAng = 3.f, Tam = 0.20f, Idade = 0.f, Vida = 7.f, Fase = 0.f;
		FLinearColor Cor = FLinearColor::White;
	};

	void GarantirMateriais();
	UProceduralMeshComponent* CriarComp(bool bCaido);
	FVector CentroTronco(const FArvore& A, float Z) const;
	float RaioTronco(const FArvore& A, float Z) const;
	/** o coqueiro, ou o toco dele, está na frente da câmera? */
	bool TampaArvore(const FArvore& A, const FDKVisao& Visao) const;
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
	void AtualizarPolen(float Dt, bool bLonge);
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
	float TempoFolha = 0.f, TempoPolen = 0.f, SossegoSom = 0.f, Relogio = 0.f;
	bool bMontadas = false;
};
