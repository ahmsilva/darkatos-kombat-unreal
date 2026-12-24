#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKLutador.generated.h"

class ADKEfeitos;
class UAnimSequence;
class UDKCapa;
class UDKRastro;
class UDKSom;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
namespace dk { class Lutador; struct Corpo; }

/** O corpo de um lutador na tela. Não decide nada: lê o que as regras (Regras/Lutador.cpp) calcularam e mostra. */
UCLASS()
class ADKLutador : public AActor
{
	GENERATED_BODY()
public:
	ADKLutador();
	/** carrega modelo, animações e cores do personagem */
	void Vestir(const FString& Id);
	/** Dt: tempo do quadro; DtLuta: quanto a luta andou (zero na pausa do impacto); Entre: quanto falta para o próximo passo das regras */
	void Mostrar(float Dt, float DtLuta, float Entre);
	void Reiniciar();
	/** onde as regras acham mãos, olhos e espada */
	dk::Corpo* Corpo();
	FVector Osso(FName Nome) const;
	FVector Olho(int32 Lado) const;
	/** um ponto da lâmina; Longe em centímetros a partir do meio do cabo */
	FVector Lamina(float Longe) const;
	static constexpr float PontaDaLamina = 85.5f, BaseDaLamina = 23.5f;

	dk::Lutador* L = nullptr;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Malha;
	int32 AnimsFaltando = 0; // para o teste automático

private:
	void Pose(float DtLuta);
	void Raio();
	void UsarEspada(float DtLuta);
	void BolaDeFogo(float DtLuta);
	FVector BocaDoRaio() const;
	void Pouso(float DtLuta);
	UAnimSequence* Anim(const FString& Nome);
	void Tocar(const FString& Nome, float Mistura = 0.1f, float Ritmo = 1.f, bool bMesmoPasso = false);
	void Marcar(const FString& Nome, float Tempo, float Mistura = 0.05f, bool bDoZero = false);

	UPROPERTY() TObjectPtr<UDKCapa> Capa;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feixes;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Brilho;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Boca;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Fogo;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Espada;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bainha;
	UPROPERTY() TObjectPtr<UDKRastro> Rastro;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatAco;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Aura;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gelo;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzRaio;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatAura;
	UPROPERTY() TMap<FString, TObjectPtr<UAnimSequence>> Anims;
	TSharedPtr<dk::Corpo> Pontos;
	FString Pasta;
	FVector Vindo = FVector::ZeroVector; // posição mostrada, em metros das regras
	double T = 0.0, Queda = 0.0, Voou = 0.0, YAntes = 0.0;
	float Inclina = 0.f, AuraAgora = 0.f, TPouso = 9.f, Relogio = 0.f;
	float Escala = 1.f, TParado = 0.f, TFora = 0.f, Carga = 0.f, Tremeu = 0.f;
	int32 ReacaoVista = 0, GuardaVista = 0, BatidaCena = 0, SocoVisto = 0;
	bool bFora = false, bRisca = false;
	bool bRecua = false, bPique = false, bCorrendo = false;
	const void* GolpeVisto = nullptr;
};
