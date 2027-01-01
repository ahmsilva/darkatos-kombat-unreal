#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"

class FDKPincel;
class UMaterialInstanceDynamic;

/** A tela de carregamento: a logo no preto, depois um lutador por vez, com o nome e os poderes dele, a fileira do elenco que vai acendendo, uma dica e a barra.
Quem diz o que está sendo feito e quanto falta é o ADKModo; aqui só se mostra. Os cartazes dos lutadores são fotos prontas (T_Cartaz_*, -DKCartaz): aparecem antes de o modelo deles existir na memória. */
class FDKCarga
{
public:
	/** começa do zero. bLogo: a abertura do jogo, só com a logo no meio; sem isso, já com este lutador na tela */
	void Abrir(bool bLogo, int32 Lutador = 0);
	/** Dt de verdade; aqui dentro ele tem teto, para a tela seguir de onde estava depois de um quadro comprido, sem pular */
	void Passo(float Dt);
	void Desenha(FDKPincel& Pi) const;
	/** troca o lutador que está na tela */
	void Mostrar(int32 Lutador);
	void Proximo();
	int32 Mostrado() const { return Quem; }
	float HaQuanto() const { return TQuem; }
	/** nada se mexendo depressa: se um arquivo grande prender o jogo agora, ninguém percebe */
	bool Parada() const { return TQuem >= (Quem < 0 ? 0.9f : 0.75f); }
	/** quanto já foi, de 0 a 1; nunca anda para trás */
	void Ate(float V) { Feito = FMath::Max(Feito, FMath::Min(1.f, V)); }
	void Chegou(int32 Lutador) { Prontos |= 1 << Lutador; }
	FString Fase;

	/** pronto: a tela se parte no meio e abre para o que vem depois */
	void AbrirCortina() { TCortina = 0.f; }
	void Cortina(FDKPincel& Pi) const;
private:
	void Lutador(FDKPincel& Pi, int32 i, float Entra, float Sai) const;
	TArray<TStrongObjectPtr<UMaterialInstanceDynamic>> Cartazes; // na ordem do elenco; nulo: ainda não há foto dele
	TArray<int32> Dicas; int32 iDica = 0;
	int32 Quem = -1, Antes = -1; uint32 Prontos = 0;
	float TQuem = 0.f, TLogo = 0.f, TDica = 0.f, Relogio = 0.f, Feito = 0.f, Vista = 0.f, TCortina = 9.f; // Vista: o que a barra mostra, que corre atrás do Feito
};
