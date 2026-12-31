#pragma once
#include "CoreMinimal.h"

/** O que o jogador escolheu e fica guardado de um dia para o outro. Os testes usam outro arquivo, para não mexer no do jogador. */
struct FDKAjustes
{
	FString P[2] = { TEXT("dedos"), TEXT("marcao") };
	FString Nivel = TEXT("normal"), NivelLuta = TEXT("normal"); // NivelLuta: o de antes de entrar no Treino
	float Vol[4] = { 0.7f, 1.f, 1.f, 0.7f }; // geral, efeitos, vozes, música
	int32 Rounds = 3, Tempo = 99; // tempo 0: sem limite
	FString Par[2] = { TEXT("boris"), TEXT("raff") }; int32 TempoDupla = 180; // a luta de duplas: o parceiro de cada um e o tempo dela, que é de um round só
	FString Musica = TEXT("sorteio"); // música de fundo: sorteio, o nome de uma ou vazio
	int32 Borrao = 2; // desfoque de movimento: 0 desligado, 1 baixo, 2 médio, 3 alto
	FString Arena = TEXT("praca"); // onde se luta: ilha ou praca
	bool bClassico = false; // esquema do controle
	int32 TreinoRival = 0, TreinoVel = 0, TreinoForca = 2; // Treino, só enquanto o jogo está aberto: o que o rival faz, a velocidade e a força dele na disputa de raios
	bool bCamLivre = false, bVooAuto = true; // a câmera segue o rival ou é de quem joga; no ar, ele flutua ou cai quando solta o botão de subir
	bool bFps = false; // os quadros por segundo no canto da tela (também no F3)
	bool bKiInfinito = false; // no Treino, a barra de ki ou de concentração enche sozinha
	FString Torre; // a subida em andamento, em uma linha

	/** lê do disco; o que não fizer sentido fica no padrão */
	void Abrir();
	void Guardar() const;
	static bool Teste();
};

/** as opções da luta, na ordem em que aparecem */
namespace DKOpcao
{
	struct FValor { int32 V; const TCHAR* Texto; };
	inline const FValor Rounds[] = { { 1, TEXT("1 round") }, { 3, TEXT("Melhor de 3") }, { 5, TEXT("Melhor de 5") } };
	inline const FValor Tempo[] = { { 30, TEXT("30 segundos") }, { 60, TEXT("60 segundos") }, { 99, TEXT("99 segundos") }, { 180, TEXT("3 minutos") }, { 0, TEXT("Sem limite") } };
	inline const TCHAR* Mostra(TArrayView<const FValor> L, int32 V) { for (const FValor& X : L) if (X.V == V) return X.Texto; return L[0].Texto; }
	inline int32 Vizinho(TArrayView<const FValor> L, int32 V, int32 D) { int32 i = 0; while (i < L.Num() && L[i].V != V) i++; return L[((i % L.Num()) + D + L.Num()) % L.Num()].V; }
	inline bool Existe(TArrayView<const FValor> L, int32 V) { for (const FValor& X : L) if (X.V == V) return true; return false; }
}
