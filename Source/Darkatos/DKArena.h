#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Regras/Regras.h"
#include "DKArena.generated.h"

class UDecalComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPlanarReflectionComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMesh;
class UTexture;
class ADKEfeitos;
class ADKTransito;
class UPostProcessComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
struct FDKOrbita;
struct FDKVisao;

/** O cenário: ilha de grama e terra, mar, montanhas, pedras que quebram, céu, luz e a imagem final. Traduzido de src/arena.js. */
UCLASS()
class ADKArena : public AActor
{
	GENERATED_BODY()
public:
	ADKArena();
	virtual void BeginPlay() override;
	/** faz as pedras da ilha e as da Praça Sete, nos lugares das regras */
	void Montar();
	/** em qual das duas arenas se luta; pode pedir a cada quadro. A praça é sempre de noite */
	void Escolher(bool bNaPraca); bool NaPraca() const { return bPraca && !bFim; }
	void Reiniciar();
	/** mancha de terra revirada no chão; Onde em centímetros, Raio em metros */
	void Marcar(const FVector& Onde, float Raio, const FLinearColor& Cor);
	TArray<FVector4f> NovasMarcas; // lugar e raio em metros, e força: ADKRuina as leva para o mapa de dano
	/** some com as pedras quebradas e, só nas cenas, com as que ficam na frente da câmera; o céu acompanha quem luta */
	struct FVista { FVector Camera, Foco; };
	void Atualizar(const dk::Partida& P, TArrayView<const FVista> Vistas, const FDKVisao& Visao);
	/** 0 = dia, 1 = tempestade: escurece o céu e as luzes */
	void Tempestade(float K);
	/** a tempestade do Boris molha o chão e enche as poças; pedir a cada quadro, falso: vai secando */
	void Molhar(bool bSim, float Dt);
	/** o planeta destruído: outro chão, mar de lava, montanhas queimadas, outro céu e pedaços do mundo no ar. Falso: tudo de volta */
	void Fim(bool bSim);
	/** a cidade, ou o chão da ilha, depois do meteoro do Boris: segue Partida::arraso */
	void Arrasar(const dk::Partida& P, bool bPreparo = false);
	/** as cenas mandam no céu, na luz, na névoa e na brasa do chão aberto; C nula: volta ao dia */
	void Luz(const dk::Cena* C, float Breu = 0.f, const dk::V* Lava = nullptr, const FDKOrbita* O = nullptr); // O: em órbita, só existe a luz do sol da cena, que vem de lá e faz as sombras. Breu: quanto a transformação escurece o céu; Lava: o centro do mapa destruído, que fica escuro e em brasa
	/** o banco de nuvens com volume em cima da arena (Ferramentas/materiais/nuvens.hlsl), que o Dedos fura quando salta para o espaço. Quanto: de 0 (nenhuma) a 1; Furo: o raio do buraco, em km; Onde: o lugar dele, em km a partir do meio do céu (zero: bem no alto); bTemporal: são as da tempestade do Boris, que ficam a luta toda e por isso custam menos nas qualidades baixas. Pode pedir a cada quadro */
	void Nublar(float Quanto, float Furo, const FVector2f& Onde = FVector2f::ZeroVector, bool bTemporal = false); FLinearColor CorDaChuva() const; // a cor que a luz de agora dá às gotas (ADKChuva)
	 static FVector SolDoDia(); // e de onde vem o sol da arena
	/** um raio acende as nuvens por dentro e clareia a ilha; pedir a cada quadro, Forca 0 = nenhum */
	void Relampejar(const FVector& Onde, float Forca);
	/** os menus usam a luz do céu com outra força; negativo devolve a da arena */
	void LuzDoPalco(float X);
	/** um rosto em close com luz própria (a transformação do Soberano), de 0 a 1: os postes baixam e a lua perde o lilás da tempestade. Pedir a cada quadro, antes de Luz */
	void Retratar(float Quer, float Dt);
	/** quanto o ar da ilha está à vista e aceso, de 0 a 1: no espaço, zero. E para onde vai a luz do sol, para a poeira solta no ar (ADKEfeitos) */
	float ArAceso() const; FVector RumoDaLuz() const; bool NoFim() const { return bFim; }
	/** o material do chão, para DKRuina abrir buracos nele (Ferramentas/materiais/buraco.hlsl) */
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChao;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChaoFim;
	/** a pedra i já quebrada, no lugar da de fábrica; nula: inteira. Some e aparece junto com ela */
	UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> Trocas;
	int32 Faltando = 0; // peças do cenário que não vieram, para o teste automático
	/** as luzes da rua e dos prédios perto da pancada piscam; Forca de 0 a 2 */
	void Abalar(const FVector& Onde, float Forca);
	/** levanta uma nuvem de pó com volume, que as luzes atravessam (Ferramentas/materiais/nevoa_praca.hlsl); Forca de 0 a 1 */
	void Poeirar(const FVector& Onde, float Forca);
	/** o material de cada prédio que pode desabar, na ordem de Dados::predios, para DKDestrocos abrir rombos nele (Ferramentas/materiais/praca.hlsl) */
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsPredio; UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsQuebra; // o segundo é o do mesmo prédio quebrado por dentro (DKEstruturas); nulo nos que não têm
	/** o prédio i dá lugar ao pré-quebrado de DKEstruturas, ou volta. Escondido, ele ainda conta para a luz indireta */
	/** nas cenas, diz que prédio inteiro e que monte de entulho saem da imagem porque estão entre a câmera e quem luta. Antes de Atualizar */
	void AbrirVista(const FDKVisao& Visao); bool SemMonte(double X, double Y) const; // SemMonte: aqui havia um monte que saiu, e o que estava em cima dele sai junto
	void Trocar(int32 i, bool bQuebrado); FTransform OndeEsta(int32 i) const; float QuantoFalha() const { return Apagao; }
	/** em metros: quanto falta até a parede em pé mais perto, para que lado ela olha e a altura do entulho dos prédios que caíram */
	float Parede(float X, float Y) const { return float(Muro.em(X, Y)); } FVector3f SaiDaParede(float X, float Y) const { const dk::V N = Muro.sai(X, Y); return FVector3f(N.x, N.z, 0); } float Monte(float X, float Y) const; float MonteDe(int32 i, float X, float Y) const; // MonteDe: a altura final do entulho do prédio i
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos; // o fogo das peças de carro que voam; DKModo preenche
private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ceu;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chao;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mar;
	UPROPERTY() TObjectPtr<UPlanarReflectionComponent> ReflexoMar;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Montanhas;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Capim;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sol;
	UPROPERTY() TObjectPtr<USkyLightComponent> LuzCeu;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Nevoa;
	/** caixa sobre a ilha que enche a névoa volumétrica com os bancos baixos (Ferramentas/materiais/nevoa.hlsl) */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bruma;
	UPROPERTY() TObjectPtr<UPointLightComponent> LuzBrasa;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Imagem;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatImagem;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCeu; // o que está à mostra: um dos dois de baixo
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CeuIlha;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CeuPraca;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> DeDia; // os quatro materiais de sempre: céu, mar, chão e montanhas
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> DoFim; // e os do planeta destruído, na mesma ordem
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pedacos; // do planeta, boiando no ar
	TArray<FTransform> LugarPedaco; // de onde cada um balança
	bool bFim = false; float NuvensVistas = 0.f, FuroVisto = 0.f, PassosVistos = 0.f; FVector2f OndeFuro = FVector2f::ZeroVector;
	/** a Praça Sete: o asfalto, a cidade, o Pirulito, que é a pedra dela, os carros e os postes */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ChaoPraca;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cidade;
	/** as árvores do pacote: a cheia, em Nanite, e a leve, para a qualidade baixa e as placas integradas. Nulas: sem o pacote, valem as de Cidade[2] */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ArvoreCheia; UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ArvoreLeve;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsSomem; void PlantarArvores(const dk::Dados& D); void Desimpedir(const dk::Partida& P); // MatsSomem: os que ficam pontilhados na frente da luta
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PedrasPraca;
	/** Belo Horizonte ao longe, só para ver: o chão e as luzes em oito fatias do círculo (Ferramentas/arena/horizonte.mjs), e os prédios, as casas e as árvores em mais dezesseis, em Nanite (cidade.mjs). Com ela à mostra, o céu recua e a névoa afina, para caberem 10 km */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Horizonte; bool bLonge = false, bLongeLeve = false; void ArDeLonge(); UPROPERTY() TObjectPtr<ADKTransito> Transito; // e os carros dela
	/** os quarteirões entre os prédios soltos e o fim do mapa (Ferramentas/arena/entorno.mjs), cada um em dois modelos: o de perto, com as janelas fundas, as lojas e os telhados cheios, e o de longe, com as janelas rasas. Só um dos dois aparece, conforme a distância da câmera. Eles racham (MatsPredio, depois dos prédios soltos), mas não caem */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> EntornoPerto; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> EntornoLonge; UPROPERTY() TObjectPtr<UStaticMeshComponent> EntornoRua; TArray<bool> EntornoEm; void MostrarEntorno(TArrayView<const FVista> Vistas, bool bAqui);
	/** os prédios soltos e o entulho de cada um. O estado vem das regras (Regras/Predios.cpp): aqui eles só racham, tombam, afundam e dão lugar ao monte */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Predios; UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Montes;
	struct FPredioVisto { bool bTrocado = false, bSemPredio = false, bSemMonte = false; int32 SomePredio = 0, SomeMonte = 0; float Ruina = 0.f, Queda = -1.f, Subiu = 0.f; double Sorte = 0; }; TArray<FPredioVisto> Vistos; dk::Dados::Muro Muro; int32 MuroVisto = -1;
	void MostrarPredios(const dk::Partida& P, bool bAqui); void FazerMonte(int32 i);
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Postes; TArray<float> ForcaPoste, Pisca; float TApagao = 0.f, Apagao = 0.f; bool bApagao = false; // Pisca: segundos em que cada poste ainda falha
	/** a luz que os quatro postes do meio jogam para baixo, com sombra e feixe na névoa, e os faróis dos carros mais perto: só da qualidade alta para cima (Aparecer) */
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Fachos;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Farois;
	void Falhar(float Dt); void AcenderFarois(const dk::Partida& P, const FVector& Foco, bool bAqui); void PorBruma(); FVector LugarDaBruma() const;
	FVector4f Poeiras[4] = { FVector4f(0, 0, 0, 0), FVector4f(0, 0, 0, 0), FVector4f(0, 0, 0, 0), FVector4f(0, 0, 0, 0) }; bool bPoeira = false;
	/** um por carro das regras (Regras/Carros.cpp); a forma muda quando entra outro no lugar */
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> ModelosCarro; UPROPERTY() TArray<TObjectPtr<UTexture>> FotosCarro; // os seis veículos ficam na memória: carregar no meio da luta engasga
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Carros; int32 FaixasDeFabrica = 4; // as faixas de sombra do sol na ilha
	TArray<int32> QualCarro; TArray<bool> CarroSujo; // CarroSujo: o material dele guarda mossas
	/** uma porta, um capô, um para-choque ou uma roda que se soltou: o mesmo modelo do carro, com o material desenhando só aquela peça */
	struct FPecaSolta { FVector Pos = FVector::ZeroVector, Vel = FVector::ZeroVector, Gira = FVector::ZeroVector, Meio = FVector::ZeroVector; FQuat Rot = FQuat::Identity; FVector Chapa = FVector::UpVector; float T = -1.f, Baixo = 5.f; bool bFogo = false; };
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> PecasCarro; TArray<FPecaSolta> Soltas; TArray<uint32> FaltaVista; int32 VezPeca = 0; double TPecas = 0.0;
	void Vestir(UMaterialInstanceDynamic* M, const dk::Carro& Q) const; void Soltar(const dk::Carro& Q, int32 Peca); void VoarPecas(const dk::Partida& P, bool bAqui);
	void MostrarCarros(const dk::Partida& P, const FVector& Foco, TArrayView<const FVista> Vistas);
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatChaoPraca;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatArraso; bool bArraso = false, bArrasoPraca = false, bAssentou = false; FVector OndeArraso = FVector::ZeroVector;
	bool bPraca = false, bPalco = false; // bPalco: os menus estão com a luz
	void Aparecer();
	TArray<int32> SomePedra, SomePedaco; // a tomada em que cada um saiu da frente da câmera (FDKVisao::Some)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatBruma; // a que está à mostra: uma das duas de baixo
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BrumaIlha;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BrumaPraca;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCapim;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pedras;
	/** tudo de que a luz da arena depende; Acender só mexe nas luzes quando algo aqui muda */
	struct FEstado
	{
		float Escuro = 0.f, Sol = 1.f, Ceu = 1.f, Brasa = 0.f; bool bPropria = false, bNoite = false, bFim = false, bOrbita = false, bAstro = false, bPraca = false; FLinearColor Cor = FLinearColor::Black; FVector Onde = FVector::ZeroVector, Rumo = FVector::ZeroVector; float Carga = 0.f, Altura = 1.f, Luto = 0.f, Retrato = 0.f; // Retrato: ADKArena::Retratar. Luto: Cena::luto, com a luz vindo de Rumo
		bool operator==(const FEstado&) const = default;
	};
	FEstado Agora, Aceso;
	void Acender(bool bForcar = false);
	void ClaraoCeu(float X);
	bool bSolFora = false, bSolAlto = false; // a luz do sol está virada para a cena em órbita; ou no lugar das cenas de fora da ilha
	float Molhado = 0.f; // o chão, de 0 (seco) a 1 (encharcado)
	float CeuBase = 1.f, Raio = 0.f, Retrato = 0.f;
};
