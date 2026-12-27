#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DKCapa.generated.h"

class USkeletalMeshComponent;
class UMaterialInstanceDynamic;

/** Capa de pano. A gola anda com a pele dos ombros; dali para baixo o pano é solto, puxado pelo peso, pelo vento e pelo movimento, e não atravessa o corpo.
    A gola e a forma do corpo estão em Content/Dados/capa.json, tirados do modelo por Ferramentas/animar/capa.mjs. */
UCLASS()
class UDKCapa : public UProceduralMeshComponent
{
	GENERATED_BODY()
public:
	UDKCapa(const FObjectInitializer& Init);
	/** move o pano com a pose que o corpo tem agora */
	void Atualizar(USkeletalMeshComponent* Corpo, float Dt);
	/** na luta: move o pano neste mesmo quadro, mas só depois que a animação do corpo terminar. Antes dela, o pano desviaria da pose do quadro passado. CargaKi em [0, 2] joga a capa para trás com chicoteio rápido de baixo para cima */
	void Agendar(USkeletalMeshComponent* Corpo, float Dt, float CargaKi = 0.f);
	/** ajusta a intensidade de carga de ki/especial [0, 2] sem precisar reagendar */
	void DefinirEnergia(float CargaKi) { EnergiaAlvo = FMath::Clamp(CargaKi, 0.f, 2.f); }
	/** aplica dano, queimadura e cortes de espada [0, 1] no material da capa (M_Capa) */
	void DefinirDano(float Dano, float Queimado, float Corte);
	/** a próxima vez começa com a capa já caída nas costas e sem dano */
	void Reiniciar();
	virtual void TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcao) override;
private:
	/** o corpo num instante: bolas, para onde ficam as costas em cada uma, a gola e a pele das costas, com o lado de fora dela */
	struct FCorpo { TArray<FVector> Bolas, Costas, Gola, Pele, Fora; FVector Bacia, Peito, CostasBacia, CostasPeito; };
	void Medir(USkeletalMeshComponent* Corpo);
	void Nascer();
	void Passo(float H, float Parte);
	void Desviar();
	void Desenhar();
	TWeakObjectPtr<USkeletalMeshComponent> Dono; float DtDono = 0.f; bool bAgendada = false;
	TWeakObjectPtr<UMaterialInstanceDynamic> MatDano;
	TArray<FVector> P, V, Bate;
	FCorpo Agora, Antes, Meio;
	FVector Tronco = FVector::ZeroVector, VelCorpo = FVector::ZeroVector; FQuat Giro = FQuat::Identity;
	float Tempo = 0.f, Escala = 1.f, Chao = 0.f, EnergiaAlvo = 0.f, EnergiaKi = 0.f;
	float DanoAtual = 0.f, QueimadoAtual = 0.f, CorteAtual = 0.f;
	bool bPronta = false;
};
