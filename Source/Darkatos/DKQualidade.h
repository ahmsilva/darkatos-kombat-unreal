#pragma once
#include "CoreMinimal.h"

/** Qualidade gráfica: 0 baixa, 1 média, 2 alta, 3 épica. Na primeira vez o jogo mede o PC e escolhe sozinho. */
namespace DKQualidade
{
	void Iniciar();
	void Usar(int32 Nivel, bool bGuardar);
	int32 Atual();
	/** Quantos efeitos a placa de vídeo ainda está preparando. Até acabar, o que depende deles fica invisível. */
	int32 Faltam();
	const TCHAR* Nome(int32 Nivel);
	/** placa de vídeo integrada ao processador (Intel Iris, AMD Vega): os quatro níveis ficam mais leves. -DKLeve=0 ou 1 força */
	bool Leve();
	/** o mar espelha a cena? Custa desenhá-la duas vezes */
	bool Espelha();
	/** a janela mudou de tamanho: acerta de que tamanho o jogo desenha */
	void Conferir();
}
