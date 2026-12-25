#pragma once
// Os botões dos controles desenhados nas telas e no placar, com a cara do Xbox ou do PlayStation
#include "DKPincel.h"

namespace DKBotoes
{
	/** um botão ("A", "LB", "RT", "LS", "L3", "CRUZ", "☰", "⧉", "↑"); P nulo só mede. Devolve a largura */
	float Botao(FDKPincel* P, const FString& Qual, float X, float Yc, bool bPS);
	/** texto em que os nomes dos botões viram desenho */
	float Frase(FDKPincel* P, const FString& S, float X, float Yc, const FDKLetra& L, bool bPS);
}
