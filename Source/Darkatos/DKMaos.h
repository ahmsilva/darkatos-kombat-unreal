#pragma once
// As mãos de quem tem dedos: poses de Content/Dados/maos.json, molas que atrasam cada dedo um pouco e a conta que passa tudo para os ossos.
// Modelo sem ossos de dedo não é tocado: FDKDedos::Tem() responde não e ninguém faz nada.
#include "CoreMinimal.h"
#include "BoneIndices.h"

class USkeletalMesh;
struct FCompactPose;

/** indicador, médio, anelar e mínimo, cada um com [dobra da base, do meio, da ponta em graus, junta os dedos de 0 a 1]; depois, para onde
    apontam as três falanges do polegar, cada uma com [ponta dos dedos, palma, lado do mínimo] */
struct FDKMao
{
	static constexpr int32 Total = 25, Polegar = 16;
	float V[Total] = {};
	void Rumo(const FDKMao& O, float K) { for (int32 i = 0; i < Total; i++) V[i] += (O.V[i] - V[i]) * K; }
	/** fecha (positivo) ou abre um dedo inteiro, em graus de cada junta */
	void Dobra(int32 Dedo, float Base, float Meio, float Ponta) { V[Dedo * 4] += Base; V[Dedo * 4 + 1] += Meio; V[Dedo * 4 + 2] += Ponta; }
	/** o mesmo para o polegar, em graus: positivo atravessa a palma na direção do mínimo, negativo abre. As falanges da ponta andam mais */
	void DobraPolegar(float Graus) { const float A = FMath::DegreesToRadians(Graus); for (int32 j = 0; j < 3; j++) { float* P = V + Polegar + j * 3; const float K = A * (0.6f + 0.35f * j); P[1] += K * 0.45f; P[2] += K; } }
	/** de 0 (aberta, em garra ou segurando alguma coisa) a 1 (punho) */
	float Fechada() const { float S = 0.f; for (int32 k = 0; k < 4; k++) S += (V[k * 4] + V[k * 4 + 1]) * 0.25f; return FMath::SmoothStep(115.f, 180.f, S); }
	/** até onde o pulso de gente vai, em graus: Torce no próprio eixo, Dobra para cima e para baixo. De punho fechado ele quase não dobra: as poses de mão aberta vão a 78, e com a mão fechada os dedos apareciam virados para cima */
	void LimitaPulso(float& Torce, float& Dobra, float Peso = 1.f) const;
	static const FDKMao& Pegar(const TCHAR* Nome);
	/** quantas poses o código pediu e o arquivo não tem */
	static int32 Faltando();
};

/** os ossos dos dedos de um modelo */
class FDKDedos
{
public:
	void Ler(const USkeletalMesh* Modelo);
	bool Tem() const { return bTem; }
	/** a mão em repouso, no espaço do modelo: para onde vão os dedos, para onde olha a palma e quanto vai do punho aos nós dos dedos */
	const FVector& Ponta(int32 l) const { return Lado[l].Ponta; } const FVector& Palma(int32 l) const { return Lado[l].Palma; } float Nos(int32 l) const { return Lado[l].Nos; }
	/** M[0] é a direita, M[1] a esquerda. Só mexe nos ossos dos dedos */
	void Aplicar(const FDKMao M[2], FCompactPose& Saida) const;
private:
	struct FLado
	{
		int32 Osso[5][3]; FQuat Ref[5][3], RefPai[5]; // no espaço do modelo; RefPai: a mão
		FVector Dir[5][3]; // para onde cada falange aponta em repouso
		FVector Ponta, Palma, Minimo; // a mão: para a ponta dos dedos, para fora da palma e para o lado do dedo mínimo
		float Nos = 9.f;
	} Lado[2];
	bool bTem = false;
};

/** uma mão mexendo: cada dedo persegue a pose pedida no seu tempo, o indicador na frente e o mínimo por último */
struct FDKMaoViva
{
	FDKMao Agora, Vel; float Dobra = 0.f, Torce = 0.f, VelDobra = 0.f, VelTorce = 0.f; // Dobra e Torce: o balanço do pulso
	void Passo(float Dt, const FDKMao& Alvo, float Pressa, float AlvoDobra = 0.f, float AlvoTorce = 0.f);
	bool bTemPose = false;
};
