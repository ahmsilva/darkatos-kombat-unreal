#pragma once
#include "CoreMinimal.h"
#include "DKPose.h"

class USkeletalMesh;

/** A katana saindo e voltando para a bainha, feita à mão. Quem manda é a espada: ela corre pelo eixo da bainha, a mão direita vai com o cabo, a esquerda segura a boca e a bainha gira na cintura para receber a ponta.
    Tudo no espaço do modelo e na pose deste quadro, para a mão, a lâmina e a bainha não se descolarem. As poses do corpo são de Content/Dados/movimentos.json (embainha_abre, embainha_entra, embainha_fecha). */
class FDKGuarda
{
public:
	/** Solene: depois de vencer, devagar, com a ponta procurando a boca. Rapida: entre um golpe e outro. Curta: por cima de um clipe gravado, sem mexer nos braços. Saque: da bainha para a mão.
	    Pronta: a base do saque do Ultimate do Mario, a espada na bainha, a direita no cabo e a esquerda na boca; o T é Cena::doSaque(), negativo. SaqueArmado: o saque que sai dela */
	enum EModo : uint8 { Nada, Solene, Rapida, Curta, Saque, Pronta, SaqueArmado };
	static constexpr float Clique = 2.1f, FimSolene = 2.7f, CliqueRapida = 0.58f, FimRapida = 0.85f, FimCurta = 0.28f, FimSaque = 0.13f; // Clique: a hora em que a guarda encosta na boca da bainha, contada do começo da Solene

	static constexpr float Punho = -180.f; // o osso da mão nasceu com o gume virado para quem segura: na mão, a espada dá meia volta no próprio eixo e o gume olha para o rival
	static FQuat Vira(float Graus) { return FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(Graus)); }

	void Ler(const USkeletalMesh* Modelo, bool bCurva);
	bool Valida() const { return bValida; }
	/** onde ficam a espada e a bainha em relação ao osso da bainha, e para onde vão os punhos. Esqueleto e Pose: a pose à mão deste quadro; nulos num clipe, e aí valem os ossos da tela. NaMao: quanto a espada está virada na mão, em graus */
	void Em(EModo Modo, float T, const FDKEsqueleto* Esqueleto, const FDKPose* Pose, float Piso, const FTransform& OssoBainha, const FTransform& OssoEspada, float SacaDe = 11.5f, float NaMao = Punho);
	/** sem mão nenhuma nela, a bainha pende: a ponta desce Cai graus em volta do cinto. É assim que ela cabe embaixo da capa do Mario */
	static constexpr float CaiMario = 20.f; float Cai = 0.f; FTransform Caida() const;
	FTransform Espada, Bainha; FDKAlvo Alvos[2];
	float Sobra = 11.5f; // que ponto da lâmina está na boca da bainha, em cm a partir do cabo: 11,5 guardada, 85,5 só com a ponta
private:
	FTransform RefBainha, RefEspada; bool bValida = false, bArco = false;
};
