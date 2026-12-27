#pragma once
// As peças soltas da armadura do Marcão, cada uma com o seu osso: a ombreira sobe com o braço e as abas do saiote abrem com a coxa, para nada atravessar.
// A mesma conta está em Ferramentas/animar/armadura.py, que grava nos clipes o que o menu e os retratos mostram: mudou numa, mude na outra.
#include "CoreMinimal.h"

class USkeletalMesh;
struct FCompactPose;

class FDKArmadura
{
public:
	void Ler(const USkeletalMesh* Modelo);
	/** só os modelos do Marcão e do Raff têm estes ossos. No do Raff a ombreira não move nada: ele não usa */
	bool Tem() const { return bTem; }
	/** olha braços e coxas da pose pronta e gira as peças */
	void Aplicar(FCompactPose& Saida) const;
private:
	enum EOsso { OmbroE, OmbroD, BracoE, BracoD, AnteE, AnteD, Quadril, CoxaE, CoxaD, PernaE, PernaD, OmbreiraE, OmbreiraD, AbaFrente, AbaTras, AbaE, AbaD, Quantos };
	int32 Indice[Quantos] = {};
	FQuat Ref[Quantos]; // giro de repouso, no espaço do modelo
	FVector RetoBraco[2], RetoCoxa[2]; // para onde o braço e a coxa apontam em repouso; 0 é a esquerda
	bool bTem = false;
};
