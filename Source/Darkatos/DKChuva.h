#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKChuva.generated.h"

class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** A chuva da tempestade do Boris: gotas perto e longe, a cortina no fundo e os respingos no chão. As placas são feitas uma vez só; quem as espalha em volta de cada câmera, com a tela dividida ou não, é o material (Ferramentas/materiais/chuva.hlsl). */
UCLASS()
class ADKChuva : public AActor
{
	GENERATED_BODY()
public:
	ADKChuva();
	virtual void BeginPlay() override;
	/** a cada quadro. bCai: está chovendo (engrossa e afina aos poucos); Dt: o tempo de verdade, zero na pausa; DtFx: o da luta, que para no impacto e anda devagar na câmera lenta, e as gotas junto; bEsconde: a câmera está no espaço ou debaixo de um teto; Cor: ADKArena::CorDaChuva */
	void Mostrar(bool bCai, float Dt, float DtFx, bool bEsconde, const FLinearColor& Cor);
	/** para na hora: luta nova, round novo */
	void Parar();
	/** no preparo: desenha tudo, para a placa de vídeo já conhecer o material quando ele se transformar */
	void Aquecer();
	/** o quanto chove agora, de 0 a 1: engrossa e para junto com o desenho */
	float Nivel() const { return FMath::SmoothStep(0.f, 1.f, Quanto); }
	int32 Faltando = 0; // para o teste automático
private:
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Placas;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Mat;
	FVector3f Andou = FVector3f::ZeroVector; // quanto a chuva já caiu, em cm, com o vento
	float Quanto = 0.f, Relogio = 0.f;
	void Mandar(float K, const FVector3f& Vel, const FLinearColor& Cor);
};
