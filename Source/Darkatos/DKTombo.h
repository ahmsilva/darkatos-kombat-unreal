#pragma once
// O corpo de quem é arremessado e de quem cai, com a física do Unreal (Chaos). São 14 partes com peso, presas por juntas que só dobram até onde gente dobra.
// As regras continuam mandando em onde o lutador está: elas levam o quadril. A pose feita à mão vira força de músculo, firme na batida e mole no voo. O resto é
// física: braço que bate na parede, perna que arrasta no chão, tronco que se dobra por cima do entulho. Ninguém cai duas vezes igual, e nada aqui muda a luta.
#include "CoreMinimal.h"
#include "DKPose.h"

class ADKEstruturas;
class USkeletalMesh;
namespace dk { class Lutador; class Partida; }

/** uma caixa em que o corpo pode bater: pedaço de prédio, móvel, carro. Em centímetros; A: para onde olham os três lados; M: metade de cada medida */
struct FDKTijolo
{
	FVector C = FVector::ZeroVector, A[3] = { FVector::ForwardVector, FVector::RightVector, FVector::UpVector }; double M[3] = { 1, 1, 1 };
	/** quanto P está para fora da caixa, negativo dentro; Fora: por onde sair */
	double Longe(const FVector& P, FVector& Fora) const;
};

class FDKTombo
{
public:
	FDKTombo();
	~FDKTombo();
	struct FAgora { dk::Lutador* L = nullptr; const ADKEstruturas* Estruturas = nullptr; const USkeletalMesh* Modelo = nullptr; FTransform Lugar; /* do modelo ao mundo, com a escala */ float T = 0.f; };
	/** round novo ou corte de cena: o corpo volta de uma vez à pose */
	void Parar();
	/** anda Dt segundos da luta e diz como o corpo ficou. Dt zero: a imagem está parada no impacto, e o corpo também */
	void Passo(const FDKEsqueleto& E, const FDKPose& P, float Piso, const FAgora& A, float Dt, FDKMolde& Sai);
	/** como o corpo caiu, para a pose sem vida combinar: 0 não há corpo caindo, 1 de costas, 2 de bruços, 3 de lado */
	int32 Deitou() const;
private:
	enum ECorpo { Bacia, Barriga, Peito, Cabeca, BracoD, AnteD, BracoE, AnteE, CoxaD, PernaD, PeD, CoxaE, PernaE, PeE, Corpos };
	enum { Chao, Parede, Caixa1, Caixa2, Planos }; // em que cada parte encosta: até uma superfície de cada tipo
	struct FFisica; // o que é do Chaos fica no .cpp
	struct FEstado { FVector X[Corpos]; FQuat Q[Corpos]; FVector Falta = FVector::ZeroVector; }; // Falta: quanto o quadril está longe de onde as regras o querem
	struct FMedida { FVector Meio, Ponta, Junta; double Raio = 5, Peso = 1; }; // em repouso, no espaço do modelo; Ponta: do meio a uma das pontas da cápsula
	struct FForca { float Membros = 1.f, Quadril = 1.f; bool bCaido = false, bMorto = false, bRapido = false; float T = 0.f; }; // de 0 (desmaiado) a 1 (duro na pose)
	struct FPerto { TArray<FDKTijolo> Caixas; TArray<int32> Pedras; bool bMuro = false; const void* Tronco = nullptr; };

	void Montar(const FDKEsqueleto& E, double Tamanho);
	void Mirar(const FDKEsqueleto& E, const FDKEsqueleto::FCorpo& C, const FQuat& Modelo);
	void Nascer(const FVector& Quadril, const FVector& Vel);
	void Olhar(const FAgora& A, const FVector& Meio);
	void Puxar(const FForca& F, const FVector& Alvo, const FVector& Vel, double H);
	void Encostar(dk::Partida& J, const FForca& F, double H);
	void Plano(int32 i, int32 Qual, const FVector& Ponto, const FVector& Normal, bool bUsa);
	bool Ler();

	TUniquePtr<FFisica> Fis;
	FMedida Med[Corpos]; FEstado Antes, Agora; FPerto Perto;
	FQuat Quer[Corpos]; // cada parte em relação à de que nasce, como a pose pede; a primeira, no mundo
	FQuat Rola[Corpos]; // o antebraço gira no próprio eixo, e cotovelo não: essa volta vem da pose, por fora da física
	const USkeletalMesh* Feito = nullptr; double Tam = 1.0;
	FVector Ator = FVector::ZeroVector, VelRegra = FVector::ZeroVector, DoAtor = FVector::ZeroVector; // DoAtor: o alvo do quadril contado do lutador
	double Sobra = 0.0; float Peso = 0.f, Mole = 0.f, Quieto = 0.f; bool bVivo = false, bDorme = false;
};
