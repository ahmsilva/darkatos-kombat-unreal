#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** O pano da capa do Mario. Não é uma grade: é a própria capa modelada, com as mangas, amarrada por fios entre os pontos vizinhos. Presa só na gola; cada ponto se afasta do corpo até onde o corte da roupa deixa.
    Quem a faz é Ferramentas/animar/corpo/mario/9_capa.py: Content/Dados/capa_mario.json (os pontos do pano e as bolas do corpo) e capa_mario.malha (o desenho fino, preso nos triângulos do pano). UDKCapa é a dona e a move depois da animação do corpo. */
class FDKManto
{
public:
	/** Bainha: a da katana, que o pano cobre sem ser furado; nula em quem não tem */
	void Atualizar(USkeletalMeshComponent* Corpo, const UStaticMeshComponent* Bainha, float Dt, UProceduralMeshComponent& Tela);
	void Reiniciar();
	/** uma pancada no corpo: o pano solto ganha esta velocidade (cm/s, no mundo) de uma vez, mais na barra do que na gola */
	void Tranco(const FVector& Vel);
	float EnergiaAlvo = 0.f, CampoAlvo = 0.f; FVector SopraAlvo = FVector::ZeroVector; // o mesmo que em UDKCapa: a carga de ki, o campo de quem concentra e o vento que é só dela, em pesos do pano
private:
	/** onde a roupa do corpo quer cada ponto, para onde é o lado de fora, as bolas do corpo com o lado das costas de cada uma, e os pontos do uniforme por baixo do pano */
	struct FCorpo { TArray<FVector> Alvo, Fora, Bolas, Costas, Pele, PeleFora; FVector Bacia, Peito, CostasBacia, Boca = FVector::ZeroVector, Ponta = FVector::ZeroVector; }; // Boca, Ponta: as duas da bainha
	void Medir(USkeletalMeshComponent* Corpo, const UStaticMeshComponent* Bainha);
	void Passo(float H, float Parte);
	void Desviar();
	void CobrirBainha();
	void Desenhar(UProceduralMeshComponent& Tela) const;
	TArray<FVector> P, V, Bate; FCorpo Agora, Antes, Meio;
	FVector Tronco = FVector::ZeroVector, VelCorpo = FVector::ZeroVector, Sopra = FVector::ZeroVector; FQuat Giro = FQuat::Identity;
	double Tempo = 0.0, Escala = 1.0, Chao = 0.0, Energia = 0.0, Campo = 0.0, FaseCampo = 0.0; bool bPronto = false, bBainha = false;
};
