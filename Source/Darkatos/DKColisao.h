#pragma once
// O corpo que não se atravessa, na pose pronta: antebraços e mãos param na cabeça, no tronco, nas coxas e um no outro, e as pontas da faixa caem, balançam e encostam na coxa.
// Só vale para o modelo que traz os ossos da faixa (o Marcão do Mal, feito por Ferramentas/animar/corpo/lee). Os outros não são tocados: Tem() responde não.
#include "CoreMinimal.h"

class USkeletalMesh;
struct FCompactPose;

class FDKColisao
{
public:
	void Ler(const USkeletalMesh* Modelo);
	bool Tem() const { return bTem; }
	/** muda a cada Ler: quem guarda uma cópia sabe quando a dele ficou velha */
	int32 Versao = 0;
	/** Mundo: onde o corpo está. Livre: quanto cada braço obedece à colisão (0 direito, 1 esquerdo); a mão que segura o rival já sabe aonde vai. bSeco: corte de cena, nada de passagem */
	void Aplicar(FCompactPose& Saida, const FTransform& Mundo, const float Livre[2], float Dt, bool bSeco);
private:
	enum EOsso { Quadril, Coluna, Coluna1, Coluna2, Pescoco, Cabeca, CoxaD, PernaD, CoxaE, PernaE, BracoD, AnteD, MaoD, BracoE, AnteE, MaoE, MeioD, MeioE, Quantos }; // Meio: o nó do dedo médio, para saber para onde a mão aponta
	struct FCena { FVector L[Quantos]; FQuat G[Quantos]; }; // lugar e quanto girou desde o repouso, no espaço do modelo
	struct FFita { int32 Osso[3] = {}; FQuat Ref[3]; FVector Reto[3], Lado; float Tam[3] = {}, Coxa[4] = {}, Fora[4] = {}; FVector P[4], V[4]; bool bViva = false; };
	bool Empurra(const FCena& C, const FVector& Ponto, float Raio, const FVector& OutroCotovelo, const FVector& OutroPulso, FVector& Sai) const;
	void Fitas(FCompactPose& Saida, const FTransform& Mundo, const FCena& C, float Dt, bool bSeco);
	int32 Indice[Quantos] = {}; FQuat Ref[Quantos]; FVector Lugar[Quantos]; FFita Fita[2];
	FVector Agora[2] = { FVector::ZeroVector, FVector::ZeroVector }; // quanto cada punho está fora da pose
	float Relogio = 0.f; bool bTem = false, bPrimeira = true;
};
