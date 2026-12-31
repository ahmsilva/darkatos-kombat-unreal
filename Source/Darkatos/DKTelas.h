#pragma once
#include "CoreMinimal.h"
#include "DKAjustes.h"
#include "DKEntrada.h"
#include "DKPlacar.h"
#include "Regras/Torre.h"

class ADKModo;
class SWidget;
struct FDKLetra;

/** de cima para baixo, quem recebe os comandos é a primeira que estiver aberta */
enum class EDKJanela : uint8 { Opcoes, Painel, Fim, Torre, Menu, Nenhuma };
enum class EDKEstilo : uint8 { Lista, Celula, Opcao, Comecar, Rodape, Padrao, Leve, Miudo, Lateral, Barra, Carta, Torre, TorrePrincipal };

/** algo que se pode escolher na tela, com o lugar em pontos da folha de 1080 */
struct FDKItem
{
	int32 Id = 0; float X = 0, Y = 0, W = 0, H = 0; EDKEstilo Estilo = EDKEstilo::Padrao; FString Texto;
	TFunction<void()> Ok; TFunction<void(int32)> Lado;
	bool bLigado = false, bGira = false, bForaDoFoco = false; // bGira: faz o som de mudar valor; bForaDoFoco: só o mouse alcança
	float Escala = 1.f; // o painel inteiro encolhe em telas estreitas
	bool Tem(const FVector2D& P, float Larg) const { const FVector2D Q(Larg / 2 + (P.X - Larg / 2) / Escala, 540 + (P.Y - 540) / Escala); return Q.X >= X && Q.X < X + W && Q.Y >= Y && Q.Y < Y + H; }
};

/** Menus, pausa, resultado e torre: o que está aberto, o que está escolhido e o que cada comando faz. Traduzido de src/main.js e src/torre.js; o desenho fica em DKTelasDesenho.cpp. */
class FDKTelas
{
public:
	explicit FDKTelas(ADKModo* M);
	/** uma vez por quadro, com tempo de verdade */
	void Passo(float Dt);
	void Desenha(FDKPincel& Pi);

	/* chamado pelo modo de jogo */
	void AbrirMenu(int32 Qual);
	void AbrirTorre(int32 Tela, bool bSubiu = false);
	void Encerrar();
	void Pausar(bool bSim, int32 Quem = 0, bool bCaiu = false);
	bool NoMenu() const { return bMenu; }
	/** quem está na vez de ser mostrado no palco */
	EDKJanela Janela() const;
	void Acao(EDKAcao A, bool bPad);
	/** a luta que as escolhas atuais pedem */
	dk::Opcoes Pedido() const;
	/** liga teclado e controles a cada jogador */
	void LigarEntradas();

	FDKAjustes Aj; FDKPlacar Placar;
	/* estado, aberto para os testes */
	int32 Etapa = -1, Cur = 0; // -1 menu, 0 primeiro lutador, 1 segundo, 2 opções da luta, 3 VS
	bool bMenu = true, bPainel = false, bOpcoes = false, bFim = false, bDois = false, bEscolhaTorre = false, bLutaDaTorre = false;
	int32 TelaTorre = 0; // 1 escolher a torre, 2 a subida
	dk::Subida Subida; dk::Subida Ofertas[3]; // Ofertas: as três torres da tela de escolha, já com os rivais sorteados
	bool bDupla = false; int32 Par[2] = { 2, 3 }, Vez = 0; // luta de duplas: o parceiro de cada lado; Vez: 0 escolhendo o primeiro, 1 o parceiro
	int32 P[2] = { 0, 1 }; FString Controles = TEXT("tt"); bool bControlesNaMao = false;
	int32 CaiuDe = -1; /* o controle deste jogador desligou e a pausa ainda não abriu */ int32 PadDe[2] = { -2, -1 }; bool bTeclado[2] = { true, false }; // -1: sem controle; -2: o último que foi tocado
	bool bAbaTreino = false; int32 LadoProva = 0, UltimaProva = 0; // a aba de testes, só na pausa do Treino
	bool bAbaCombos = false; int32 CombosDe = 0, VerPad = -1; // VerPad: -1 o aparelho em uso, 0 teclado, 1 controle, 2 o teclado numérico do jogador 2 (só no menu)
	bool MarcaPS() const; // as telas mostram os botões do PlayStation
	FString TituloPainel, TituloFim, TextoFim, BotaoFim;
	TArray<FDKItem> Itens(EDKJanela J);
	int32& Foco(EDKJanela J) { return Focos[int32(J)]; }
	void Ativar(int32 Id);
	float LargFolha() const { return Larg; }
	TSharedPtr<SWidget> Folha;
	FString Nome(int32 i) const; int32 Elenco() const; bool Treino() const { return Aj.Nivel == TEXT("treino"); }
	void Palco(float Dt);
	/** com o cursor no volume da música, ela toca de amostra; na linha da música de fundo, só a de fundo */
	bool ProvandoMusica() const { return bOpcoes && Focos[int32(EDKJanela::Opcoes)] == 43; }
	bool ProvandoFundo() const { return Etapa == 2 && Focos[int32(EDKJanela::Menu)] == 203; }
	int32 DonoDoTeclado() const; // qual jogador usa o teclado e o mouse
private:
	/** quem aparece no lado i da tela de escolha; Elenco() é o sorteio */
	int32 MostraNoLado(int32 i) const { return i == 0 ? (Etapa == 0 ? Cur : P[0]) : Etapa == 1 ? Cur : P[1]; }
	/** no VS os dois lutadores já são os da luta: o chefão não está na lista */
	bool LutaMontada() const { return Etapa == 3; }
	void Som(const TCHAR* N);
	void Focar(EDKJanela J, int32 Id, bool bSom);
	void AbrirModo(bool bDoisJogadores, bool bTorre, bool bTreino, bool bDuplas = false);
	/** onde o item aparece na lista do menu principal */
	int32 LugarNoMenu(int32 Id);
	void IrEtapa(int32 E);
	void Apontar(int32 i);
	void Confirmar();
	void Voltar();
	void MudarNivel(int32 D);
	void MostrarVS(const dk::Opcoes& Op);
	void AbrirPainel(const FString& Titulo, bool bCombos);
	void Provar(dk::Prova Qual);
	void UsarTreino(dk::Opcoes& Op) const;
	/** valem na hora e ficam guardados; bAvisa: diz na tela, para quem trocou no meio da luta */
	void MudarCamera(bool bLivre, bool bAvisa); void MudarVoo(bool bAuto, bool bAvisa);
	/** no Treino, os dois voltam para onde a luta começa */
	void Reposicionar();
	void FecharPainel();
	void Continuar();
	void SairDaLuta();
	void AbrirOpcoes();
	void MexerVolume(int32 i, float V);
	void ListarControles();
	void PadsMudaram();
	void ComecarLuta();
	void Revanche();
	void VoltarDaTorre();
	void EscolherTorre(const FString& Id);
	void LutarNaTorre();
	void AndarFoco(EDKAcao A);
	void Ordem(int32 D);
	void MenuInicial(TArray<FDKItem>& L); void Grade(TArray<FDKItem>& L); void OpcoesDaLuta(TArray<FDKItem>& L); void Rodape(TArray<FDKItem>& L);
	void ItensTorre(TArray<FDKItem>& L);

	/* desenho: as janelas claras medem e desenham pela mesma conta; P nulo só mede */
	float Caixa(FDKPincel* P, TArray<FDKItem>* L, EDKJanela J, float Y);
	float LargJanela(EDKJanela J) const;
	void Item(FDKPincel& Pi, const FDKItem& I, EDKJanela J);
	void DesenhaMenu(FDKPincel& Pi); void DesenhaTorre(FDKPincel& Pi); void DesenhaEspera(FDKPincel& Pi); void DesenhaJanela(FDKPincel& Pi, EDKJanela J);
	/* as listas de Combos e Comandos: desenham só o que cai entre Y0 e Y1 e devolvem a altura inteira */
	float Combos(FDKPincel* P, float X, float Y, float W, float Y0, float Y1); float Comandos(FDKPincel* P, float X, float Y, float W, float Y0, float Y1);
	static constexpr int32 LISTA = 23; // o foco na lista: as setas rolam
	float Rolo = 0.f, RoloQuer = 0.f, RoloMax = 0.f, Segura = 0.f; // quanto a lista já rolou, até onde vai, o fim dela, e há quanto tempo a direção está presa
	void Rolar(float Dt); void VoltarAoAlto() { Rolo = RoloQuer = 0.f; }
	/** o jogador mostrado joga no teclado numérico */
	bool VendoNumerico() const; bool VendoPad() const;
	struct FMedida { float X, W, Topo, H, K; }; FMedida Medida(EDKJanela J);

	ADKModo* Modo; TSharedPtr<FDKEntrada> E; bool bPeloMouse = false, bPorPad = false;
	int32 Focos[6] = { 0, 0, 0, 0, 0, -1 }; int32 Sobre = -1, Apertado = -1; float Larg = 1920.f; FVector2D Rato = FVector2D(-1, -1);
	float TempoVS = 0.f, AlfaMoldura = 1.f, AlfaFaixa[2] = { 1, 1 }, Marca = 0.f, MarcaDe = 0.f, MarcaT = 1.f, Relogio = 0.f, TSobe = 9.f, Ergue[3] = { 0, 0, 0 }, Sobe = 0.f; bool bSomSobe = false, bVaiSubir = false;
	EDKJanela Vista = EDKJanela::Nenhuma; float TVista = 9.f; int32 SobreAntes = -1; // Vista: a janela de cima e há quanto tempo ela abriu
	float TDesce = 9.f; // há quanto tempo a torre começou: a câmera mostra o topo e desce até o primeiro andar
};
