#pragma once
// A física do corpo de quem apanha, por cima da pose. Cada junta é uma mola com massa: a pancada empurra o ponto em que pegou, e o quanto cada junta gira
// sai da própria geometria do corpo naquela pose (a alavanca do ponto até a junta). Por isso o soco no queixo, de lado, vira o rosto; o do estômago dobra o
// tronco; e os braços e a cabeça chegam sempre depois. Nada é sorteado e nada substitui a animação: em repouso, soma zero.
#include "CoreMinimal.h"
#include "DKPose.h"

class FDKFisica
{
public:
	void Parar();
	/** uma pancada: Onde devolve o ponto que levou, no espaço do modelo, para uma pose qualquer; Forca: para onde e quanto (1 = golpe leve) */
	void Bater(const FDKEsqueleto& E, const FDKPose& P, float Piso, TFunctionRef<FVector(const FDKEsqueleto::FCorpo&)> Onde, const FVector& Forca);
	/** o corpo inteiro mudou de velocidade de repente (quicou no chão, bateu na parede): o que é mole continua indo. Muda: em m/s, no espaço do modelo */
	void Tranco(const FDKEsqueleto& E, const FDKPose& P, float Piso, const FVector& Muda);
	/** anda com as molas e soma o resultado à pose */
	void Passo(FDKPose& P, float Dt, float QuerPeso);
private:
	void Empurrar(const FDKEsqueleto& E, const FDKPose& P, float Piso, const TFunctionRef<FVector(const FDKEsqueleto::FCorpo&)>* Onde, const FVector& Forca);
	FDKPose Lugar, Vel; float Peso = 1.f; bool bMexe = false;
};
