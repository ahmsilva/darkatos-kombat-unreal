#pragma once
// A cara do jogo num lugar só: cores e formas que o menu, as janelas, a torre e o placar dividem.
// Sangue e Prata: a maior parte é preto quente, o apoio é branco e cinza de aço, e o carmesim (Brasa) só aparece no que está escolhido, com a prata de par.
// Nas telas a cor é do lado, não do lutador: carmesim para o jogador 1, prata para o 2. Os poderes, na luta, continuam com a cor de cada um.
#include "DKPincel.h"

namespace DKVisual
{
	inline const FDKCor Noite("#0a0607"), Aco("#170d0f"), Aco2("#2a171a"), Fio("#4a3639"), Nevoa("#a9adb5"), Osso("#f1f3f6"), Brasa("#d3122c"), Sangue("#6a0814"), Prata("#cdd5df"), Rubro("#e0596b"), Branco("#ffffff"), Preto("#000000");
	inline const FDKCor& CorLado(int32 i) { return i ? Prata : Brasa; }
	constexpr float Pende = -12.f, PendeLetra = -8.f; // inclinação das placas e das letras, em graus

	FDKLetra Letra(EDKFonte F, float Tam, const FDKCor& C, float Lado = 0.f, float Contorno = 0.f, float Espaco = 0.f);
	/** a placa inclinada, a forma de tudo */
	void Lasca(FDKPincel& P, float X, float Y, float W, float H, const FDKCor& C);
	/** placa vazia: fio por fora, aço por dentro */
	void Vazada(FDKPincel& P, float X, float Y, float W, float H, float Es, const FDKCor& Beira, const FDKCor& Dentro);
	/** placa acesa: brasa, brilho em volta e um reflexo que passa de tempos em tempos */
	void Acesa(FDKPincel& P, float X, float Y, float W, float H, float Relogio, bool bSome = false);
	/** texto inclinado; devolve a largura */
	float Dito(FDKPincel& P, const FString& S, float X, float Yc, const FDKLetra& L);
	/** painel das janelas: aço, risco de brasa em cima e o canto dobrado */
	void Quadro(FDKPincel& P, float X, float Y, float W, float H);
	/** o nome do jogo; Lado como nas letras */
	void Logo(FDKPincel& P, float X, float Yc, float K, float Lado);
	/** título no alto da tela, numa faixa que some nas pontas */
	void Cabecalho(FDKPincel& P, const FString& S, float Cx, float Yc);
}
