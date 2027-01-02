#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKPalco.generated.h"

class ADKArena;
class UDirectionalLightComponent;
class UDKCapa;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneCaptureComponent2D;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextureRenderTarget2D;
namespace dk { struct Ficha; class Partida; }

/** Um lutador parado para os menus e os retratos: só o corpo, a capa e a espada, sem regras de luta */
UCLASS()
class ADKBoneco : public AActor
{
	GENERATED_BODY()
public:
	ADKBoneco();
	void Vestir(const dk::Ficha& F);
	/** toca uma animação em laço; Parada: congela neste segundo */
	void Pose(const FString& Nome, float Parada = -1.f);
	void Mostrar(float Dt);
	/** pede o modelo e as texturas no tamanho máximo; Chegando: ainda tem coisa vindo do disco. Devolve true quando está tudo aí */
	bool Nitido(bool& bChegando) const;
	FVector Cabeca() const;
	TArray<UPrimitiveComponent*> Pecas() const;
	FString Quem; float Altura = 1.8f; bool bSombra = false;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Malha;
	/** o chefão da torre: pinta de sombra o corpo, a capa e a espada */
	/** o mesmo, no lutador de verdade: o chefão é escuro com a beirada em brasa */
	static void EnsombrarLutador(const AActor* Quem, USkeletalMeshComponent* M, bool bLiga);
	static void Ensombrar(bool bLiga, USkeletalMeshComponent* Malha, UDKCapa* Capa, UStaticMeshComponent* Espada, UStaticMeshComponent* Bainha);
private:
	UPROPERTY() TObjectPtr<UDKCapa> Capa;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Espada;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bainha;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatRosto; // só o Marcão do Mal tem o rosto separado do corpo
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatPele;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatGlobo;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatBoca;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatAco;
	FString Pasta;
	float TempoVivo = 0.f;
	/** a pose feita à mão do Roveda no menu, respirando: uma mão erguida, de palma para cima, e a outra em punho */
	void Impor(); bool bImpoe = false;
	bool bEspadaNaMao = false, bRosto = false, bRostoARKit = false; // bRosto / bRostoARKit: rosto novo com expressões faciais ao vivo
public:
	void EspadaNaMao(bool bSim);
	/** a cara do choque de socos. Tudo de 0 a 1: Raiva franze e mostra os dentes, Grito escancara a boca, Dor fecha um olho, Riso é o de quem venceu */
	struct FCareta { float Raiva = 0.f, Grito = 0.f, Dor = 0.f, Riso = 0.f, Dano = 0.f, OlhaX = 0.f, OlhaY = 0.f, Arregala = 0.f, Fecha = 0.f; }; // Fecha: os lábios se encostam e os dentes somem
	void Careta(const FCareta& C);
	bool TemRosto() const { return bRosto || bRostoARKit; }
	/** um fio de luz nos olhos do rosto novo: do lado da sombra eles sumiam */
	void LuzDosOlhos(float Quanto);
	/** troca cabelo completo/leve e LOD conforme a qualidade gráfica */
	void AtualizarQualidade();
};

/** Palco dos menus, longe da arena: fotografa os lutadores com luz própria, para as telas desenharem por cima do fundo. Traduzido de src/vitrine.js e de retratar() em src/main.js. */
UCLASS()
class ADKPalco : public AActor
{
	GENERATED_BODY()
public:
	ADKPalco();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type M) override;
	UPROPERTY() TObjectPtr<ADKArena> Arena;

	/* retratos: 480 x 384, um por lutador e mais o de cada um como chefão ("dedos", "darkatos_dedos") */
	void PedirRetratos();
	bool Retratar(); // uma vez por quadro, até devolver false
	/** quanta luz tem o lutador neste retrato, de 0 a 1, para o teste automático: perto de zero, saiu preto */
	float Claridade(const FString& Chave) const;
	int32 Borrados = 0; // retratos tirados sem as texturas inteiras, para o teste automático; na qualidade baixa é normal
	bool RetratosProntos() const { return Fila.IsEmpty(); } int32 RetratosQueFaltam() const { return Fila.Num(); }
	/** -DKCartaz: fotografa cada lutador (com -DKCartazSo=roveda, só ele) para a tela de carregamento, em Fonte/Telas/T_Cartaz_*.png. Uma vez por quadro, até devolver false. Depois: importar.py cartazes */
	bool Cartaz();
	UMaterialInstanceDynamic* Retrato(const FString& Chave, bool bApagado = false) const;
	/** o ícone do placar, já com a moldura e a energia da cor do lutador; a cabeça passa por cima da borda. Lado 0 fica à esquerda e olha para a direita; 1, o contrário. bBriga: a cara de luta, no lugar da séria */
	UMaterialInstanceDynamic* Icone(const dk::Ficha& F, int32 Lado, bool bBriga = false) const;

	/** fotografa um lutador da luta só ele, sem fundo, com a luz do palco, e guarda num .png. Lado: de onde a câmera olha */
	void Recortar(const AActor* Quem, const FVector& Meio, const FVector& Lado, const FLinearColor& Cor, const FString& Arquivo);

	/* menu principal */
	void NovaDupla(bool bRaio);
	void Vitrine(float Dt, float Larg);
	/** os dois bustos: o que cada lado mostra e quanta luz recebe; Sorteio: só a silhueta */
	struct FBusto { const dk::Ficha* F = nullptr; float Luz = 1.f; bool bSorteio = false; };
	void Bustos(float Dt, float Larg, const FBusto (&B)[2]);
	/** o choque de socos: veste os dois antes da hora e os fotografa ao vivo, bem de perto. Vence: 0 ou 1, -1 empate, -2 ainda não acabou */
	void VestirCaras(const dk::Partida& L);
	void Caras(float Dt, float T, const dk::Partida& L, int32 Vence);
	/** sai do menu: apaga as luzes e devolve o céu à arena */
	void Fechar();
	/** atualiza os materiais dos bonecos quando a qualidade gráfica muda */
	void AtualizarQualidade();

	/* o que as telas desenham, em pontos da folha de 1080 */
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Fotos[2];
	float XFoto[2] = { 0, 0 }, LFoto[2] = { 1, 1 };
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Noite; // o fundo do menu principal
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Frente; // a fumaça baixa e as fagulhas, na frente do lutador
	int32 Heroi = -1; /* quem aparece no menu principal: todos se revezam */ float AlfaHeroi = 0.f; float Relogio = 0.f; int32 Tirou = 0;
private:
	struct FTiro { FVector Olho, SolDe, SolAlvo, Contra; FLinearColor CorContra, CorSol = FLinearColor::White; float Fov = 22.f, X0 = -1.f, X1 = 1.f; float Sol = 0, Ceu = 0, ForcaContra = 0; bool bSombraContra = false; }; // bSombraContra: a cabeça tapa a luz de trás, que senão acende o fundo da boca
	void Tirar(const TArray<UPrimitiveComponent*>& Pecas, UTextureRenderTarget2D* Alvo, const FTiro& T);
	void Preparar(int32 i, float Larg, float Escala);
	void PoseDeMenu(ADKBoneco* B);
	/** os bonecos só se mexem quando alguém os fotografa: na luta eles continuariam calculando a pose a cada quadro, sem aparecer */
	void Acordar(bool bSim);
	void VestirDupla();
	void Adiantar(int32 i);
	UTextureRenderTarget2D* Tela(int32 L, int32 A);
	UPROPERTY() TObjectPtr<ADKBoneco> Bonecos[2];
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Camera;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sol;
	UPROPERTY() TObjectPtr<UPointLightComponent> Contraluz;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Alvos[2];
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Recorte;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Negativo; // a foto grande de onde saem os ícones; solta depois do último
	void FazerIcones(const FString& Chave, const dk::Ficha& F, float Tamanho);
	UPROPERTY() TMap<FString, TObjectPtr<UTextureRenderTarget2D>> Retratos;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MatRetratos;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MatIcones;
	int32 iCartaz = 0; TArray<FString> Fila; int32 Espera = 0, Calmos = 0; double Desde = 0, Agitado = 0;
	FString Mostrando[2]; float Entrada[2] = { 0, 0 }, Troca[2] = { 0, 0 };
	float TempoDupla = 0.f, Raio = 0.f; bool bAceso = false, bVitrine = false;
	TSharedPtr<struct FStreamableHandle> Proximo; float Espera0 = 0.f;
	inline static const FLinearColor CorNoite = FLinearColor(0.62f, 0.07f, 0.10f); // a fumaça carmesim do menu, em cor de tela
	FVector CabecaMenu = FVector::ZeroVector;
};
