#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "DKCapa.generated.h"

class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class FDKManto;
class UStaticMeshComponent;

/** Capa de pano. A do Dedos é costurada no traje: nasce na beira do decote, entra por baixo da faixa do peito e cobre os ombros seguindo as dobras esculpidas nele; só atrás dos ombros o pano é solto, puxado pelo peso, pelo vento e pelo movimento, e não atravessa o corpo.
    A gola e a forma do corpo estão em Content/Dados/capa.json, tirados do modelo por Ferramentas/animar/capa.mjs.
    A do Soberano (a forma transformada do Dedos) é outra: capa_soberano.json, e em cima da grade de pano anda a capa modelada dele, capa_soberano.malha. */
UCLASS()
class UDKCapa : public UProceduralMeshComponent
{
	GENERATED_BODY()
public:
	UDKCapa(const FObjectInitializer& Init);
	virtual ~UDKCapa() override;
	/** move o pano com a pose que o corpo tem agora */
	void Atualizar(USkeletalMeshComponent* Corpo, float Dt);
	/** na luta: move o pano neste mesmo quadro, mas só depois que a animação do corpo terminar. Antes dela, o pano desviaria da pose do quadro passado. CargaKi em [0, 2] joga a capa para trás com chicoteio rápido de baixo para cima; QuantoCampo em [0, 1] é o campo gravitacional de quem concentra: tira o peso do pano, que se ergue aos poucos atrás dele e fica boiando, balançando devagar */
	void Agendar(USkeletalMeshComponent* Corpo, float Dt, float CargaKi = 0.f, float QuantoCampo = 0.f);
	/** ajusta a intensidade de carga de ki/especial [0, 2] sem precisar reagendar */
	void DefinirEnergia(float CargaKi) { EnergiaAlvo = FMath::Clamp(CargaKi, 0.f, 2.f); }
	/** troca de capa: 0, a do Dedos; 1, a do Soberano; 2, a do Mario, que tem mangas e outro pano (DKManto); 3, a do Roveda, modelada como a do Soberano */
	void Vestir(int32 Qual);
	bool Soberano() const { return Molda == 1; }
	bool Mario() const { return Molda == 2; }
	bool Roveda() const { return Molda == 3; }
	TWeakObjectPtr<UStaticMeshComponent> Bainha; // a da katana de quem a veste: a capa do Mario cai por cima dela
	/** a capa cresce e enche de vento. Quanto: 0 = do tamanho do modelo, 1 = a da pose imponente. Vento: para onde o vento dela puxa, no mundo; o tamanho é a força (1 = segura o pano na horizontal). QuantoEnvolve: 1 = ela se abre como um sino em volta do corpo */
	void Engrandecer(float Quanto, const FVector& Vento, float QuantoEnvolve = 0.f) { GrandezaAlvo = FMath::Clamp(Quanto, 0.f, 1.f); SopraAlvo = Vento; EnvolveAlvo = FMath::Clamp(QuantoEnvolve, 0.f, 1.f); }
	/** aplica dano, queimadura e cortes de espada [0, 1] no material da capa (M_Capa) */
	void DefinirDano(float Dano, float Queimado, float Corte);
	/** a transformação do Dedos: quanto o sol já queimou do pano preto, de 0 a 1 (capa.hlsl). Vale a partir do próximo DefinirDano, que é de todo quadro */
	void DefinirSol(float Quanto) { SolAtual = FMath::Clamp(Quanto, 0.f, 1.f); }
	/** uma pancada no corpo: o pano solto ganha esta velocidade (cm/s, no mundo) de uma vez, mais na barra do que na gola */
	void Tranco(const FVector& Vel);
	/** a próxima vez começa com a capa já caída nas costas e sem dano */
	void Reiniciar();
	virtual void TickComponent(float Dt, ELevelTick Tipo, FActorComponentTickFunction* Funcao) override;
private:
	/** o corpo num instante: bolas, para onde ficam as costas em cada uma, a gola, onde o pano descansa nos ombros e a pele das costas, com o lado de fora dela */
	struct FCorpo { TArray<FVector> Bolas, Costas, Gola, Ombros, Sai, Pele, Fora; FVector Bacia, Peito, CostasBacia, CostasPeito; };
	void Medir(USkeletalMeshComponent* Corpo);
	void Nascer();
	void Passo(float H, float Parte);
	void Desviar();
	void Desenhar();
	void DesenharCosturada();
	void DesenharModelada(const TArray<FVector>& Lugar, const TArray<FVector>& Normais, int32 C2, int32 L2);
	double Comprido() const; // da última linha presa até a barra, no mundo
	double Largo(double F, double Topo) const; // numa altura do pano: F = 0 na gola, 1 na barra
	TWeakObjectPtr<USkeletalMeshComponent> Dono; float DtDono = 0.f; bool bAgendada = false;
	TWeakObjectPtr<UMaterialInstanceDynamic> MatDano;
	TArray<FVector> P, V, Bate;
	FCorpo Agora, Antes, Meio;
	FVector Tronco = FVector::ZeroVector, VelCorpo = FVector::ZeroVector; FQuat Giro = FQuat::Identity;
	float Tempo = 0.f, Escala = 1.f, Chao = 0.f, EnergiaAlvo = 0.f, EnergiaKi = 0.f, CampoAlvo = 0.f, Campo = 0.f, FaseCampo = 0.f; // FaseCampo: o relógio do campo, que corre mais depressa quanto mais forte ele é
	int32 Molda = 0; float Grandeza = 0.f, GrandezaAlvo = 0.f, Envolve = 0.f, EnvolveAlvo = 0.f; FVector Sopra = FVector::ZeroVector, SopraAlvo = FVector::ZeroVector;
	float DanoAtual = 0.f, QueimadoAtual = 0.f, CorteAtual = 0.f, SolAtual = 0.f;
	bool bPronta = false;
	TSharedPtr<FDKManto> Manto; // só existe com a capa do Mario
};
