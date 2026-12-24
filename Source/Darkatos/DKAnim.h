#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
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
};

/** Toca animações por código, com passagem suave entre elas. Para usar motion matching depois, troque só esta classe. */
UCLASS()
class UDKAnim : public UAnimInstance
{
	GENERATED_BODY()
public:
	/** Repetir a mesma animação em laço só ajusta o ritmo; as outras recomeçam. bMesmoPasso: entra no mesmo ponto da passada da anterior */
	void Tocar(UAnimSequence* Anim, bool bLaco, float Mistura = 0.1f, float Ritmo = 1.f, bool bMesmoPasso = false);
	/** Mostra a animação num instante exato: o golpe acompanha o relógio das regras. bDoZero: começa de novo mesmo que já seja ela */
	void Marcar(UAnimSequence* Anim, float Tempo, float Mistura = 0.05f, bool bDoZero = false);
	virtual void NativeUpdateAnimation(float Dt) override;
	UPROPERTY() TArray<FDKCamada> Camadas;
protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FDKAnimProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override { delete Proxy; }
};
