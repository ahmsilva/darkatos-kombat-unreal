#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Regras/Regras.h"
#include "DKTransito.generated.h"

class UInstancedStaticMeshComponent;

/** O trânsito de Belo Horizonte em volta da Praça Sete, além de onde a luta alcança: centenas de carros com motorista, que seguem o da frente, param no sinal, viram nas esquinas e trocam de faixa, e os estacionados.
	A malha das ruas é de Ferramentas/arena/transito.mjs (Content/Dados/transito.bin). Cada modelo é desenhado de uma vez só, com todas as cópias dele, em Nanite. A 270 m do Pirulito (Partida::CARRO_LONGE) o carro passa para as regras, que têm batida, mossa e fogo, e as regras o devolvem do outro lado */
UCLASS()
class ADKTransito : public AActor
{
	GENERATED_BODY()
public:
	ADKTransito();
	/** lê a malha e os modelos; falso: falta alguma coisa, e a cidade fica sem trânsito */
	bool Preparar(const FVector& Pirulito);
	/** a cada quadro. bVe: a cidade está à vista; bCarros: os das regras também */
	void Atualizar(const dk::Partida& P, bool bVe, bool bCarros, TArrayView<const FVector> Cameras);
	/** o carro i das regras está inteiro e longe: quem o desenha é o trânsito, com o material leve */
	bool Cuida(int32 i) const { return Longes.IsValidIndex(i) && Longes[i]; }
	/** a tinta de fábrica de cada um */
	static FLinearColor Tinta(int32 Tipo, int32 Cor);
private:
	static constexpr int32 TIPOS = 6, REGRAS = dk::Partida::CARROS;
	/** uma faixa de rua (Tipo 0) ou uma conversão dentro do cruzamento (1 em frente, 2 à direita, 3 à esquerda). Metros, contados do Pirulito, z para cima */
	struct FTrecho { int32 Tipo = 0, No = -1, Fase = -1, Porta = -1, Borda = 0, Esq = -1, Dir = -1, Origem = -1; float V = 10.f, L = 0.f; TArray<FVector3f> P; TArray<float> Ate; TArray<TPair<int32, float>> Segue; TArray<int32> Cede, Irmas; }; // Cede: quem passa antes; Irmas: as outras conversões que caem na mesma faixa
	struct FMotorista
	{
		int32 Trecho = INDEX_NONE, Antes = INDEX_NONE, Depois = INDEX_NONE, Tipo = 0, Cor = 0, Vaga = INDEX_NONE, Seta = 0; float S = 0.f, V = 0.f, Pressa = 1.f, Torto = 0.f; // Torto: cada um dirige um pouco mais para um lado
		float LadoDe = 0.f, TLado = 9.f, TMuda = 0.f, Espera = 0.f, Parado = 0.f, TFreio = 0.f; bool bFreia = false, bNovo = true; // LadoDe: de quantos metros ao lado ele vem, trocando de faixa há TLado segundos
	};
	struct FParado { FVector3f Onde, Rumo; int32 Tipo = 0, Cor = 0; };
	TArray<FTrecho> Trechos; TArray<float> Atrasos; TArray<FParado> Parados; TArray<int32> Nascem; int32 Entra[8], Sai[8];
	TArray<FMotorista> Gente; TArray<int32> Ordem, Primeiro, Quantos; FRandomStream Sorte; double Relogio = 0.0, Ultimo = -1.0; int32 Nivel = -1; bool bPronto = false;
	// o que as regras mostravam no quadro anterior, para saber quem chegou à beira e trocou
	struct FVisto { uint32 Vez = 0; int32 Porta = 0, Tipo = 0, Cor = 0; double S = 0, V = 0; bool bInteiro = false; }; TArray<FVisto> Vistos; uint32 Fila = 0; TArray<bool> Longes;
	// cada tipo tem um número fixo de cópias: as dos motoristas e, no fim, uma para cada carro das regras. As que sobram ficam miudinhas debaixo do chão
	struct FCopias { int32 N = 0; TArray<int32> Livres; TArray<FTransform> Agora, Era; TArray<float> Corpo, Luz; bool bCorpo = true; }; FCopias Copias[TIPOS];
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Moveis; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Luzes; UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Fixos;
	FVector Meio = FVector::ZeroVector; bool bVisivel = false, bQuieto = false;

	bool Ler(); void Povoar(); void Ordenar(); void Andar(float Dt); void Portas(const dk::Partida& P); void Mostrar(const dk::Partida& P, bool bCarros);
	float Meia(int32 Tipo) const { return dk::Carro::TIPOS[Tipo].meia.x; }
	FVector3f Ponto(int32 T, float S) const; FVector3f Onde(const FMotorista& C, float S) const; FTransform Pose(const FMotorista& C) const;
	int32 UltimoDe(int32 T) const { return T >= 0 && Quantos[T] ? Ordem[Primeiro[T] + Quantos[T] - 1] : INDEX_NONE; }
	/** verde para esta fase? bAmarelo: acabou de fechar, e quem não consegue mais parar passa */
	bool Verde(int32 No, int32 Fase, bool* bAmarelo = nullptr) const; bool CaminhoLivre(const FMotorista& C) const;
	int32 Escolhe(const FMotorista& C, int32 Evita = INDEX_NONE); void Muda(FMotorista& C, float Livre); bool Nasce(FMotorista& C); bool Vestir(FMotorista& C, int32 Tipo, int32 Cor);
};
