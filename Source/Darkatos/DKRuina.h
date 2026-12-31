#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "GameFramework/Actor.h"
#include "Regras/Cena.h"
#include "DKRuina.generated.h"

class ADKArena;
class UDecalComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;
class UTextureRenderTarget2D;
struct FDKPlacas;

/** as peças de um buraco: a parede, as placas partidas em volta (em roda para as crateras, em faixa para a vala) e os materiais delas */
USTRUCT()
struct FDKBuraco
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Poco;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Placas[2];
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Parede;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TopoIlha;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> TopoPraca;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Lado;
	dk::Ruina R; int32 Numero = 0; bool bUsado = false, bMostra = false, bVala = false; // Numero: qual cratera das regras; 0 = a que está se abrindo agora
	uint32 Ordem = 0; bool bVestida[2] = { false, false }, bGasta = false; // bVestida: já tem as placas dela (roda, faixa); bGasta: essas placas já apareceram, e o próximo buraco pede outras
};

/** O chão aberto pelos especiais: cratera ou vala em brasa, placas de chão partido e rachaduras. Não decide nada: lê dk::Ruina, das cenas (Regras/Cena.cpp) e das que ficaram na arena (Regras/Crateras.cpp).
 *  O que quebra fica até o fim da luta. Rachaduras, queimadas e marcas de pancada são pintadas num mapa de dano visto de cima (M_Carimbo), que o material do chão lê para afundar de verdade (Ferramentas/materiais/dano.hlsl).
 *  Nenhum buraco se repete: a boca, a parede e o fundo saem do sorteio dele (Ruina::semente), e as placas são cortadas de novo para cada um. Quem abre, afunda, levanta e assenta é a placa de vídeo (Ferramentas/materiais/ruina.hlsl), com os números que Aplicar manda. */
UCLASS()
class ADKRuina : public AActor
{
	GENERATED_BODY()
public:
	ADKRuina();
	virtual void BeginPlay() override;
	/** o topo das placas arrancadas é o chão de cada arena; no mapa destruído, rocha */
	void Asfalto(bool bPraca, bool bFim);
	/** acha no cenário os materiais que sabem abrir buraco: o chão e o capim */
	void Preparar(ADKArena* Arena);
	/** mostra o buraco que a cena está abrindo e os que já ficaram na arena. Entre: quanto falta para o próximo passo das regras */
	void Mostrar(const dk::Partida& P, float Dt);
	/** luta nova: chão inteiro de novo */
	void Limpar();
	/** deixa tudo à vista atrás do aviso de preparo, para os materiais compilarem antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	/** altura do chão em metros num ponto do Unreal, também em metros: a mesma conta de ruina.hlsl, sem as asperezas da parede */
	float Piso(float X, float Y) const;
	int32 Faltando = 0; // peças que não vieram, para o teste automático
private:
	static constexpr int32 PECAS = dk::Partida::ABERTAS + 1; // as que podem ficar abertas e a que está se abrindo
	/** passa um buraco para os materiais e as peças dele; Agora: também é o que o chão, o capim, a brasa e as luzes mostram */
	void Aplicar(FDKBuraco& B, bool bAgora);
	void Esconder(FDKBuraco& B);
	void Vestir(FDKBuraco& B, bool bFaixa);
	FDKBuraco* Livre(); FDKBuraco* Proxima(); void Pedir(bool bFaixa);
	/** onde duas crateras se encostam, cada uma perde o pedaço que a outra levou */
	void Encostar();
	/** pinta no mapa de dano. R nula: só marcas. bFica: vira o ponto de partida do próximo; senão vale até a próxima pintura */
	void Carimbar(const dk::Ruina* R, const FVector4f* M, int32 N, bool bAbre, bool bFica);
	/** pinta tudo de novo, do chão inteiro: quando um buraco antigo se enche de entulho */
	void Refazer(const dk::Partida& P);
	void Publicar(UTextureRenderTarget2D* T);
	void Zerar();
	UPROPERTY() FDKBuraco Pecas[PECAS];
	UPROPERTY() TObjectPtr<UDecalComponent> Rachas;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Luzes;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Chaos; // os do cenário
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Leem;  // todos os que leem o mapa de dano
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Brasa;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Carimbo;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Mapas[2]; // Mapas[Vale] é o que ficou; o outro, o rascunho do que está se abrindo
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Publicado;
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	int32 Vale = 0; float Meia = 104.f; bool bPraca = false, bFim = false, bAquece = false; uint32 Vez = 0;
	/** o buraco da cena de agora ou o que ainda está assentando; nulo: nada se mexe */
	FDKBuraco* Vivo = nullptr; float Pintado = -1.f, Pintou = 0.f, Resfria = 0.f, Relogio = 0.f; int32 Ultima = 0; // Ultima: a última cratera das regras que já entrou no mapa
	TFuture<TSharedPtr<FDKPlacas>> Vindo[2]; // as próximas placas, em roda e em faixa
	TSet<int32> Tapadas; TArray<FVector4f> Marcas; // todas as da luta: lugar, raio e força
};
