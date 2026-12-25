#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKTeste.generated.h"

class ADKModo;
namespace dk { struct Comandos; enum class Est; }

/** Joga sozinho e confere se as regras chegam certas à tela. Ligado com -DKTeste na linha de comando; fotos em Saved/Teste.
    As fotos travam a tela: para conferir regras use também -usefixedtimestep -fps=60; para medir velocidade, -DKSemFotos.
    As regras em si são conferidas contra o jogo original por Ferramentas/comparar. */
UCLASS()
class ADKTeste : public AActor
{
	GENERATED_BODY()
public:
	ADKTeste();
	virtual void Tick(float Dt) override;
	UPROPERTY() TObjectPtr<ADKModo> Modo;
private:
	struct FPasso
	{
		FString Nome;
		float Dura;
		TArray<float> Fotos;
		TFunction<void()> Comeca;
		TFunction<void(dk::Comandos&, bool)> Joga; // bool: hora de apertar (a cada 0,12 s)
		TFunction<FString()> Confere; // vazio quando deu certo
		int32 Cena = 0; // as horas das fotos são: 0 = do passo, 1 = do relógio do especial, 2 = do relógio da cena final
	};
	void Montar();
	/** o especial e a cena final de quem está jogando, do começo ao fim */
	void MontarCenas();
	void MontarNovos(TFunction<void(double, double)> Perto, TFunction<bool(const TCHAR*, dk::Est)> Viu, TFunction<float()> Tirou, TFunction<FString(bool, const FString&)> Junta);
	void Anotar(const FString& Linha);
	void Aperta(const char* Codigo, bool bDesce);
	/** o grupo 3: menus, modos e torre, em DKTesteMenus.cpp */
	struct FToque { FString Nome; float Dura = 0.f; TFunction<void()> Faz; TFunction<bool()> Confere; bool bFeito = false; };
	void MontarMenus();
	bool PassoMenus(float Dt);
	TArray<FToque> Toques; int32 Toque = 0;
	TArray<FPasso> Passos;
	FString Relatorio, Vistos;
	int32 Grupo = 0, Montado = -1, UltimoGrupo = 3; // 0 Dedos, 1 Marcão contra Boris, 2 Boris contra Marcão, 3 menus
	int32 Atual = -1, Falhas = 0, Foto = 0, Quadros = 0, MaxSeguidos = 0, Tecla = 0;
	float T = 0.f, Espera = 1.f, Ritmo = 0.f, PiorQuadro = 0.f, VidaAntes = 0.f, MaxAltura = 0.f, MaxVel = 0.f, MaxTrecho = 0.f;
	bool bGuardada = false;
	double Soma = 0.0, Relogio = 0.0;
	bool bSemFotos = false, bPrimeiro = false;
};
