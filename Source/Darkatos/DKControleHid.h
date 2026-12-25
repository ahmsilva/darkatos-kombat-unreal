#pragma once
// Controles que não falam a língua do Xbox (XInput): DualSense, DualShock 4 e genéricos, por cabo ou Bluetooth.
#include "CoreMinimal.h"
#include "HAL/Runnable.h"
#include "Regras/Regras.h"

struct FDKAparelho { int32 Id = 0; FString Nome; bool bPlaystation = false; dk::Controle C; };

/** lê os aparelhos numa linha à parte: abrir e esperar um controle nunca segura o jogo */
class FDKControlesHid : public FRunnable
{
public:
	FDKControlesHid();
	virtual ~FDKControlesHid() override;
	/** os que estão ligados agora, com o que está apertado */
	TArray<FDKAparelho> Agora();
	virtual uint32 Run() override;
	virtual void Stop() override;

	/** entende o que um DualSense ou DualShock 4 manda. Tam é o tamanho do maior pacote do aparelho (64 no cabo). Falso se não for um pacote de botões */
	static bool LerSony(const uint8* R, int32 Lidos, int32 Tam, uint16 Produto, dk::Controle& C);
private:
	struct FLigado;
	void Procurar();
	bool Entender(FLigado& A, int32 Lidos);
	TArray<TUniquePtr<FLigado>> Ligados;
	TSet<FString> Ignorados; // teclados, mouses e controles de Xbox: não abre de novo
	TArray<FDKAparelho> Prontos; FCriticalSection Trava;
	void* Fim = nullptr; class FRunnableThread* Linha = nullptr; int32 Proximo = 100;
};
