#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DKPacotes.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

/** Efeitos prontos da Fab (Vefects: Free Fire e Easy Impact Frames). Os pacotes não vão no repositório, porque a licença não deixa: se a pasta não está no disco, nada daqui aparece e ficam só os efeitos do jogo.
 *  Lugares em centímetros. */
UCLASS()
class UDKPacotes : public UActorComponent
{
	GENERATED_BODY()
public:
	void Ler();
	/** fogo que fica ardendo no chão por Dura segundos; Raio, em metros, é o tamanho da explosão que o acendeu */
	void Queimar(const FVector& Chao, float Raio, float Dura);
	/** a tela vira tinta preta e branca por um instante, com os riscos saindo de P. Olho: onde está a câmera */
	void Quadro(const FVector& P, const FVector& Olho);
	/** já passou tempo bastante do último? bDecide: ultimate, disputa vencida e nocaute, que quase não esperam; golpe comum da luta espera bem mais */
	bool PodeQuadro(bool bDecide) const { return Quadros.Num() && Desde > (bDecide ? 2.5f : 8.f); }
	static constexpr float DuraQuadro = 0.1f; // em segundos de verdade: a câmera lenta do nocaute não o estica
	/** um de cada na tela, para nada engasgar na primeira vez */
	void Aquecer(const FVector& P);
	/** acompanha o tempo da luta: na pausa para, na câmera lenta anda devagar */
	void Passo(float Dt);
	void Limpar();
private:
	struct FVivo { float T = 0.f, Dura = 1.f, Some = 0.f; bool bApagou = false, bEnsaio = false, bQuadro = false; }; // Some: segundos para as últimas chamas morrerem; bEnsaio: é do preparo, quando a luta ainda está parada
	UNiagaraComponent* Soltar(UNiagaraSystem* Qual, const FVector& P, float Escala, float Dura, float Some);
	void Tirar(int32 i);
	UPROPERTY() TArray<TObjectPtr<UNiagaraSystem>> Fogos;
	UPROPERTY() TArray<TObjectPtr<UNiagaraSystem>> Quadros;
	UPROPERTY() TArray<TObjectPtr<UNiagaraComponent>> Pecas; // Vivos[i] é o tempo de Pecas[i]
	TArray<FVivo> Vivos; float Desde = 99.f; int32 Vez = 0;
	static constexpr int32 MaxPecas = 9;
};
