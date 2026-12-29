#pragma once
// Um dono só para teclado, mouse e controles: os menus e a luta leem daqui. Traduzido de src/entrada.js.
#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Regras/Regras.h"

enum class EDKAcao : uint8 { Nada, Ok, Volta, Menu, NivelMenos, NivelMais, Ajuda, Esq, Dir, Cima, Baixo };

/** uma tecla que desceu ou subiu, com o nome do lugar dela no teclado, igual ao do navegador ("KeyJ", "Numpad1") */
struct FDKTecla { std::string Codigo; bool bDesce = true, bRepete = false, bAtalho = false; }; // bAtalho: com Ctrl, Alt ou Windows
struct FDKPad { dk::Controle C, Antes; EDKAcao Vista = EDKAcao::Nada; bool bPlaystation = false; FString Nome; int32 Fonte = -1; }; // Fonte: de 0 a 3, XInput; de 100 em diante, FDKControlesHid; -1, vazio

class FDKEntrada : public IInputProcessor, public TSharedFromThis<FDKEntrada>
{
public:
	static constexpr int32 MaxPads = 4;
	FDKEntrada();
	virtual ~FDKEntrada() override;
	/** começa a ouvir; o último passo é Parar() */
	void Ouvir();
	void Parar();
	/** lê os controles; uma vez por quadro, antes de tudo. bTodos: em menu, qualquer controle conta como "em uso" */
	void Ler(float Dt, bool bTodos, const bool (&Usados)[MaxPads]);
	/** esvazia o que já foi lido; no fim do quadro */
	void Fechar();

	/** o que o controle pediu ao menu neste quadro: um aperto só, sem repetir */
	EDKAcao AcaoDoControle();
	/** o que está apertado agora não vale como aperto novo no menu, até soltar */
	void SegurarMenu();
	bool Desceu(int32 Pad, int32 Botao) const { return Pads[Pad].C.b[Botao] && !Pads[Pad].Antes.b[Botao]; }
	int32 Ligados() const { int32 N = 0; for (const FDKPad& P : Pads) N += P.C.ligado; return N; }
	/** o n-ésimo controle ligado, ou -1 */
	int32 Lugar(int32 N) const { for (int32 i = 0; i < MaxPads; i++) if (Pads[i].C.ligado && N-- == 0) return i; return -1; }

	/** o controle em uso, ou o primeiro ligado; as telas desenham os botões da marca dele */
	const FDKPad& EmUso() const { const int32 P = Pads[PadUsado].C.ligado ? PadUsado : Lugar(0); return Pads[P < 0 ? PadUsado : P]; }

	TArray<FDKTecla> Teclas; // as deste quadro, em ordem
	FDKPad Pads[MaxPads];
	FVector2D Mouse = FVector2D(-1, -1); // na tela, em pixels
	bool bMouseMexeu = false, bClicou = false, bSoltou = false, bMouseBaixo = false; float Roda = 0.f;
	bool bControle = false; int32 PadUsado = 0; // aparelho em uso: muda os botões desenhados
	bool bMudouAparelho = false, bPerdeuFoco = false, bMudouPads = false;
	int32 Cairam = 0; bool bCaiuEmUso = false; // neste quadro: os controles que desligaram, um bit cada, e se entre eles estava o que o jogador usava
	FString Aviso; double AvisoEm = -99.0; // "DualSense conectado", por uns segundos

	/** os testes apertam por aqui, no mesmo caminho das teclas de verdade */
	void Tecla(const std::string& Codigo, bool bDesce, bool bRepete = false, bool bAtalho = false);
	dk::Controle Falso; bool bFalso = false, bFalsoPS = false; // controle de mentira, no primeiro lugar
	bool bSoTeste = false; // teste automático: ignora o mouse e os controles de verdade

	/* IInputProcessor */
	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override;
	virtual bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& E) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& E) override;
	virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& E) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& A, const FPointerEvent& E) override { return HandleMouseButtonDownEvent(A, E); }
	virtual bool HandleMouseButtonUpEvent(FSlateApplication&, const FPointerEvent& E) override;
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&, const FPointerEvent& E, const FPointerEvent*) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("Darkatos"); }
private:
	void Foco(bool bTem);
#if !PLATFORM_WINDOWS
	void TeclaDoUnreal(const FKeyEvent& E, bool bDesce);
	void BotaoDoUnreal(const FKeyEvent& E, bool bDesce);
	/** os controles ligados agora, com o que está apertado */
	TArray<struct FDKAparelho> DoUnreal();
	TMap<int32, dk::Controle> Vindos; // pelo número que o Unreal dá a cada controle
	bool bOuveTeclas = false; TSet<uint32> Embaixo; // Embaixo: as teclas que desceram e ainda não subiram
#endif
	TUniquePtr<class FDKTeclado> Teclado; TUniquePtr<class FDKControlesHid> Hid;
	FDelegateHandle OuveFoco;
	double UltimoPad = -9.0; bool bOuvindo = false; float Procura = 0.f;
};
