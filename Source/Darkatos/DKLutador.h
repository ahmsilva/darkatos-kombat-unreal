#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "DKDados.h"
#include "DKLutador.generated.h"

class UAnimSequence;
class UCameraComponent;
class UDKCapa;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;

enum class EDKEstado : uint8 { Livre, Ataque, Defesa, Ki, Raio, Atingido, Arremessado, Caido, Vitoria };
/** O que o rival faz no treino (tecla T) */
enum class EDKTreino : uint8 { Parado, Defende, Luta, Total };

struct FDKEntrada
{
	float Lado = 0.f, Frente = 0.f, Sobe = 0.f;
	bool bRapido = false, bDefesa = false, bCarrega = false;
	bool bSoco = false, bChute = false, bRaio = false; // só no quadro em que aperta
};

/** Regras da luta: movimento, voo, golpes, reações e raio. Os pés ficam na posição do ator; o chão é Z = 0. */
UCLASS()
class ADKLutador : public APawn
{
	GENERATED_BODY()
public:
	ADKLutador();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	void Reiniciar(const FVector& Onde);
	void Congelar(float Segundos) { Gelo = FMath::Max(Gelo, Segundos); }
	/** Devolve true se o golpe pegou no corpo; false se foi defendido ou não valeu */
	bool Receber(ADKLutador* De, float Dano, const FVector& Dir, const FDKGolpe* Golpe, float Lanca);
	FVector Meio() const { return GetActorLocation() + FVector(0, 0, D.Lutador.Altura * 0.6f); }

	UPROPERTY() TObjectPtr<ADKLutador> Alvo;
	bool bRival = false;
	bool bRoteiro = false; // comandos vindos do teste automático, não do teclado
	FDKEntrada Roteiro;
	float Rapidez() const { return Vel.Size(); }
	EDKTreino Treino = EDKTreino::Parado;
	FDKDados D;
	EDKEstado Estado = EDKEstado::Livre;
	float Vida = 1000.f, Ki = 40.f;
	int32 GolpesSeguidos = 0; // quantos golpes este lutador acertou em sequência
	float TempoCombo = 0.f;

private:
	void LerJogador(FDKEntrada& E);
	void LerRival(FDKEntrada& E, float Dt);
	void Mudar(EDKEstado Novo) { Estado = Novo; T = 0.f; }
	void Mover(const FDKEntrada& E, float Dt);
	void Atacar(const FString& Nome);
	FString ProximoGolpe(bool bPe, float Direcao) const;
	void AtualizarAtaque(const FDKEntrada& E, float Dt);
	void AtualizarRaio(float Dt);
	void MostrarRaio(const FVector& Fim, float Raio);
	void EsconderRaio();
	void Voar(float Dt);
	void Limites();
	void Virar(float Dt, float Rapidez);
	void Camera(float Dt);
	void EscolherPose();
	void Tocar(const FString& Nome, bool bLaco, float Mistura = 0.1f, float Ritmo = 1.f);
	void Som(const TCHAR* Nome, int32 Quantos, float Volume = 1.f);
	void Falar(const TCHAR* Evento, int32 Quantos, float Chance);
	bool NoAr() const { return GetActorLocation().Z > 6.f; }

	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Malha;
	UPROPERTY() TObjectPtr<UCameraComponent> Cam;
	UPROPERTY() TObjectPtr<UDKCapa> Capa;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feixes;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Brilho;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzRaio;
	UPROPERTY() TMap<FString, TObjectPtr<UAnimSequence>> Anims;

	FVector Vel = FVector::ZeroVector, DirRaio = FVector::ForwardVector, Mexe = FVector::ZeroVector;
	float T = 0.f, Gelo = 0.f, Atordoado = 0.4f, Invencivel = 0.f, Aproxima = 0.f, CompRaio = 0.f, TickRaio = 0.f, TempoFala = 0.f, TempoIA = 0.f, Inclina = 0.f, Pousando = 0.f;
	int32 Passo = 0;
	bool bAcertou = false, bConectou = false, bGuardou = false, bGuardaPe = false, bRapido = false, bQuicou = false, bLevantando = false, bCameraPronta = false;
	float GuardaDirecao = 0.f;
	FString Atual;
	FDKEntrada PlanoIA;
	FVector CamPos = FVector::ZeroVector, CamOlha = FVector::ZeroVector, CamDir = FVector::ForwardVector;
};
