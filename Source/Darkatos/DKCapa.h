#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DKCapa.generated.h"

class USkeletalMeshComponent;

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
	/** na luta: move o pano neste mesmo quadro, mas só depois que a animação do corpo terminar. Antes dela, o pano desviaria da pose do quadro passado */
	void Agendar(USkeletalMeshComponent* Corpo, float Dt);
	/** a próxima vez começa com a capa já caída nas costas */
	void Reiniciar() { bPronta = false; }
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
	TArray<FVector> P, V, Bate;
	FCorpo Agora, Antes, Meio;
	FVector Tronco = FVector::ZeroVector, VelCorpo = FVector::ZeroVector; FQuat Giro = FQuat::Identity;
	float Tempo = 0.f, Escala = 1.f, Chao = 0.f;
	bool bPronta = false;
};
