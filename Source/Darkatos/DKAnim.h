#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "DKArmadura.h"
#include "DKColisao.h"
#include "DKMaos.h"
#include "DKMusculo.h"
#include "DKPose.h"
#include "DKAnim.generated.h"

class UAnimSequence;

/** Uma animação tocando. Peso vai de 0 a 1 enquanto ela entra por cima das anteriores. */
USTRUCT()
struct FDKCamada
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UAnimSequence> Anim = nullptr;
	float Tempo = 0.f;
	float Ritmo = 1.f;
	float Peso = 1.f;
	float Mistura = 0.1f;
	bool bLaco = false;
};

USTRUCT()
struct FDKAnimProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()
	FDKAnimProxy() = default;
	explicit FDKAnimProxy(UAnimInstance* Dono) : FAnimInstanceProxy(Dono) {}
	virtual void PreUpdate(UAnimInstance* Dono, float Dt) override;
	virtual bool Evaluate(FPoseContext& Saida) override;
	TArray<FDKCamada> Camadas;
private:
	FDKMao Maos[2]; FDKDedos Dedos; bool bMaos = false; FDKArmadura Armadura; FDKMusculo Musculo; int32 MusculoVisto = 0; FDKColisao Colisao; // esta guarda o que se passou nos quadros de antes: só é copiada quando o modelo muda
	FDKPose Mao; FDKAlvo Alvos[2]; FDKMolde Molde; FDKEsqueleto Esqueleto; bool bMao = false, bMaoAntes = false, bSeco = false, bLamina = false; float Piso = 0.f, Passou = 9.f, Dt = 0.f; FQuat Alivio = FQuat::Identity;
	TArray<FTransform> Ultima, Antes; // a pose da tela e a de quando trocou, para passar de clipe para pose à mão sem pulo
};

/** Mostra no esqueleto a pose feita à mão (DKMovimento) ou, nas cenas, um clipe gravado, com passagem suave entre eles. */
UCLASS()
class UDKAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	/** Repetir a mesma animação em laço só ajusta o ritmo; as outras recomeçam. bMesmoPasso: entra no mesmo ponto da passada da anterior */
	void Tocar(UAnimSequence* Anim, bool bLaco, float Mistura = 0.1f, float Ritmo = 1.f, bool bMesmoPasso = false);
	/** Mostra a animação num instante exato: o golpe acompanha o relógio das regras. bDoZero: começa de novo mesmo que já seja ela */
	void Marcar(UAnimSequence* Anim, float Tempo, float Mistura = 0.05f, bool bDoZero = false);
	/** a próxima troca entre clipe e pose à mão aparece de uma vez, sem passagem: é o corte de uma cena */
	bool bSeco = false;
	/** a pose deste quadro, feita por DKMovimento; vale até o próximo Tocar ou Marcar. Piso: altura do chão no espaço do modelo */
	void Mostrar(const FDKPose& Pose, float AlturaDoPiso) { Mao = Pose; Piso = AlturaDoPiso; bMao = true; Camadas.Reset(); Alvos[0] = Alvos[1] = FDKAlvo(); Molde.Peso = 0.f; }
	/** depois de Mostrar: o punho (0 direito, 1 esquerdo) vai até um lugar, neste quadro */
	void Alcancar(int32 Lado, const FDKAlvo& Alvo) { Alvos[Lado] = Alvo; }
	/** os dedos deste quadro, por cima da pose ou do clipe. Quem não chama isto (as telas do menu) mostra os dedos gravados no clipe */
	void MostrarMaos(const FDKMao& Direita, const FDKMao& Esquerda) { Maos[0] = Direita; Maos[1] = Esquerda; bMaos = Dedos.Tem(); }
	/** depois de trocar o modelo */
	void Ler(const USkeletalMesh* Modelo) { Esqueleto.Ler(Modelo); Dedos.Ler(Modelo); Armadura.Ler(Modelo); Colisao.Ler(Modelo); LerMusculo(Modelo); bMaos = false; }
	/** o esqueleto, os dedos e a musculatura: a pose feita à mão que um lutador mostra no menu (ADKBoneco::Impor) */
	void LerCorpo(const USkeletalMesh* Modelo) { Esqueleto.Ler(Modelo); Dedos.Ler(Modelo); LerMusculo(Modelo); bMaos = false; }
	/** só a musculatura: as telas do menu, que tocam clipes prontos, não precisam do resto */
	void LerMusculo(const USkeletalMesh* Modelo) { Musculo.Ler(Modelo); MusculoVersao++; }
	virtual void NativeUpdateAnimation(float Dt) override;
	FDKPose Mao; FDKAlvo Alvos[2]; FDKEsqueleto Esqueleto; bool bMao = false, bLamina = false; float Piso = 0.f; // bLamina: a espada está na mão direita, e a lâmina desvia das pernas
	FDKMolde Molde; // depois de Mostrar: o corpo solto na física, neste quadro (DKTombo)
	FDKMao Maos[2]; FDKDedos Dedos; bool bMaos = false; FDKArmadura Armadura; FDKMusculo Musculo; int32 MusculoVersao = 0; FDKColisao Colisao;
	UPROPERTY() TArray<FDKCamada> Camadas;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FDKAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override { delete Proxy; }
};
