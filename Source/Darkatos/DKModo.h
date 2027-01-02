#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DKModo.generated.h"

class ACameraActor;
class ADKArena;
class ADKArvores;
class ADKChuva;
class ADKCena;
class ADKEfeitos;
class ADKLutador;
class ADKPalco;
class ADKRuina;
class ADKPedras;
class ADKDestrocos;
class ADKEstruturas;
class FDKEntrada;
class FDKTelas;
class SWidget;
class UDKSom;
struct FDKCamera;
struct FDKVisao;
namespace dk { class Partida; struct Opcoes; struct Saida; }

/** Liga as regras (pasta Regras) à tela: monta a arena, lê os comandos, avança a luta e mostra o resultado. Os menus ficam em DKTelas. */
UCLASS()
class ADKModo : public AGameModeBase
{
	GENERATED_BODY()
public:
	ADKModo();
	virtual void StartPlay() override;
	virtual void Tick(float Dt) override;
	virtual void RestartPlayer(AController*) override {} // não há peão: os comandos vão direto para as regras
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;
	/** começa uma luta nova, do primeiro round */
	void Comecar();
	/** o que fazer quando os efeitos ficarem prontos */
	enum class EDepois : uint8 { Luta, Menu, Continua };
	/** espera o Unreal preparar os efeitos visuais */
	void Preparar(EDepois Entao = EDepois::Luta);
	/** muda a dificuldade do rival e recomeça; Qual: treino, facil, normal ou dificil */
	void MudarNivel(const FString& Qual);
	/** troca os dois lutadores e começa outra luta; Eu e Outro: id de personagens.json */
	void Escalar(const FString& Eu, const FString& Outro);
	/** veste os dois e deixa a luta pronta, sem começar */
	void Montar(const dk::Opcoes& Op);
	/** volta ao menu: some com a luta que estava na tela */
	void Parar();
	void MudarQualidade(int32 Nivel);
	void TelaCheia();
	void AcertarTela();

	TSharedPtr<dk::Partida> Luta;
	TSharedPtr<FDKEntrada> Entrada;
	TSharedPtr<FDKTelas> Telas;
	TSharedPtr<FDKVisao> Visao; // nas cenas, o que não pode ficar na frente da câmera
	TSharedPtr<FDKCamera> Cams[2]; // a segunda só anda com a tela dividida
	UPROPERTY() TObjectPtr<ADKLutador> Jogador;
	UPROPERTY() TObjectPtr<ADKLutador> Rival;
	/** nas duplas, o corpo de quem acabou de entrar */
	void VestirQuemEntrou(); int32 TrocaVista[2] = { 0, 0 };
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKCena> Cena;
	UPROPERTY() TObjectPtr<ADKEstruturas> Estruturas; // os oito prédios que se quebram por dentro, com a física do Unreal
	UPROPERTY() TObjectPtr<ADKDestrocos> Destrocos; // rombos nos prédios, crateras e entulho da Praça Sete
	UPROPERTY() TObjectPtr<ADKPedras> Pedras; // as que levaram golpe e os pedaços
	UPROPERTY() TObjectPtr<ADKArvores> Arvores; // árvores AAA com corte na espada, quebra em poderes e folhas ao vento
	UPROPERTY() TObjectPtr<ADKChuva> Chuva; // a da tempestade do Boris
	UPROPERTY() TObjectPtr<class ADKFogo> Fogo; // o fogo desenhado do Mario
	UPROPERTY() TObjectPtr<class ADKMetal> Metal; // o ferro do Roveda
	UPROPERTY() TObjectPtr<ADKRuina> Ruina; // o chão que os especiais abrem
	UPROPERTY() TObjectPtr<ADKPalco> Palco;
	UPROPERTY() TObjectPtr<UDKSom> Som;

	int32 AmostraVista = 0; // a última animação vista no mostruário
	bool bCarasAntes = false; bool bPronto = false, bPausado = false, bDividida = false;
	int32 MaisFaltam = 0;
	float TempoPreparo = 0.f, Quadros = 60.f;
	/** ainda trazendo os arquivos do disco e montando o mundo, aos poucos, atrás da tela de carregamento: Luta e os atores ainda não existem */
	bool bCarregando = false;
	/** do início do jogo até o primeiro menu, ou a primeira luta, aparecer */
	bool Abrindo() const { return bAbertura; }
private:
	/* o carregamento: um pouco por quadro, na ordem em que a tela mostra os lutadores (DKCarga) */
	struct FPeca { FName Pacote; int32 Quem; }; // Quem: o lutador dono do arquivo; -1, a arena e os materiais
	struct FObra { const TCHAR* Diz; TFunction<void()> Faz; };
	TArray<FPeca> Pecas; TArray<FName> Leves; TArray<FObra> Obras; // Leves: os sons, trazidos enquanto algo se mexe na tela, porque nenhum deles prende o jogo
	int32 MaisRetratos = 0, iPeca = 0, iLeve = 0, iObra = 0; double MostrouEm = 0.0, CompilaDesde = 0.0; bool bAvisouObra = false, bAbertura = false; // bAbertura: até o primeiro menu, ou a primeira luta, aparecer
	void ListarCarga(); void ListarObras();
	void Carregar(float Real);
	void Trazer(FName Pacote);
	void MontarElenco();
	void LerComandos();
	void Atalhos();
	/** com a câmera livre, o mouse some e gira a câmera de quem joga no teclado */
	void GirarComMouse(); bool bGirava = false;
	void Lutar(float Dt, float Real);
	void Focar(FDKCamera& C, class UCameraComponent& Olho, float Real, bool bEspaco);
	/** o desfoque de movimento desta câmera, na intensidade escolhida nas opções; bParado: tomada sem borrão nenhum */
	void Borrar(int32 i, float Proporcao, bool bParado);
	/** a luz do grito do Raff na transformação (berro.hlsl) */
	void Berrar(int32 i, float Proporcao);
	void Dividir(bool bSim);
	TSharedPtr<dk::Saida> Liga;
	float Breu = 0.f; // quanto a transformação escurece o céu
	float Nuvem = 0.f, Furo = 0.f; // o banco de nuvens em cima da arena, de 0 a 1, e o raio em km do buraco que o Dedos, ou a pedra do Boris, abriu nele
	FVector2f OndeFuro = FVector2f::ZeroVector; bool bTemporal = false; // onde esse buraco fica; e se as nuvens são as da tempestade do Boris
	float Quieto = 0.f; EDepois Depois = EDepois::Menu; bool bRetratou = false;
	int32 RoundVisto = -1;
	UPROPERTY() TObjectPtr<ACameraActor> Olhos[2];
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Berros[2]; // a luz do grito do Raff, uma por câmera
	TMap<FName, FLinearColor> LuzBerro[2]; // os números dela, um quadro atrasados
	UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Velozes[2]; // o fundo que borra na velocidade, um por câmera
	UPROPERTY() TArray<TObjectPtr<UObject>> Guardados; // animações e sons já na memória: nada engasga no meio da luta
};
