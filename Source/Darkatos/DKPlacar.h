#pragma once
#include "CoreMinimal.h"

class ADKModo;
class FDKPincel;
namespace dk { class Partida; }

/** Vida, ki, habilidades, relógio, rounds, combos, avisos e legendas na tela. Traduzido de index.html, style.css e hud() de src/main.js. */
class FDKPlacar
{
public:
	/** mensagem no meio da tela, com a idade em segundos: ela chega grande, para e some */
	struct FRecado { FString Texto; float Dura = 1.1f, Idade = 99.f; int32 Lado = 0; bool Vale() const { return Idade < Dura; } };
	FRecado Aviso, Letreiro;
	void Avisar(int32 Lado, const FString& T) { Aviso = { T, 1.1f, 0.f, Lado }; }
	void Anunciar(const FString& T, float S) { Letreiro = { T, S, 0.f, 0 }; }
	/** luta nova: some com tudo o que é passageiro */
	void Zerar();
	/** a cena da transformação está no ar: o placar sai da frente */
	/** a imagem é toda de quem se transforma ou dá a Volta ao Mundo: uma tela só, sem barras */
	static bool Transformando(const dk::Partida& P);
	/** alguém está entrando na luta: faixas pretas, nada de barras, e o nome dele num canto */
	static bool Entrando(const dk::Partida& P);
	/** Dt: tempo de verdade; parado enquanto o jogo está pausado */
	void Passo(const ADKModo& M, float Dt);
	/** a divisória das duas telas: por baixo de tudo */
	void Fundo(FDKPincel& P, const ADKModo& M) const;
	void Desenha(FDKPincel& P, const ADKModo& M) const;
	/** faixas pretas, legenda e cartão do final: por cima das janelas */
	void Cena(FDKPincel& P, const ADKModo& M) const;
	int32 Combo[2] = { 0, 0 };
private:
	float VeCombo[2] = { 0, 0 }, Faixa = 0.f, TCartao = 0.f; int32 CartaoVisto = 0;
	float Briga[2] = { 0, 0 }, Brava[2] = { 0, 0 }; // Briga: quanto falta para a cara voltar a ficar séria; Brava: de 0, sério, a 1, a cara de luta
	/** o ícone do lutador, sério ou brigando */
	void Cara(FDKPincel& P, const ADKModo& M, int32 i, float X, float Y, float Lado) const;
	void Painel(FDKPincel& P, const ADKModo& M, int32 i) const;
	void Alvo(FDKPincel& P, const ADKModo& M, int32 i) const;
	void Dica(FDKPincel& P, const ADKModo& M) const;
	/** a disputa de raios: a barra dos dois raios, o botão a apertar com o tempo em volta e, no fim, quem venceu */
	void Choque(FDKPincel& P, const ADKModo& M) const;
	/** o botão grande, afundando; Afunda de 0 a 1; Qual: 0 soco, 1 chute, 2 ki, 3 passo */
	void Tecla(FDKPincel& P, const ADKModo& M, int32 Quem, float Cx, float Cy, float Afunda, int32 Qual = 0) const;
	/** a tela dividida nos dois rostos; Vai: de 0, fora, a 1, no lugar. bFinal: quem perdeu fica cinza */
	void Rostos(FDKPincel& P, const ADKModo& M, float Vai, float T, bool bFinal) const;
	/** o choque de socos: os rostos, a barra que cada um empurra e os quatro botões */
	void Socos(FDKPincel& P, const ADKModo& M) const;
	struct { bool bNoAr = false; float T = 0.f, Fim = 99.f, Pos = 0.5f; } Luva;
	struct { bool bNoAr = false; float T = 0.f, Fim = 99.f, Pos = 0.5f, Pulso[2] = { 9.f, 9.f }; int32 Visto[2] = { 0, 0 }; } Duelo; // Fim: há quanto tempo acabou; Pulso: há quanto tempo cada um apertou
};
