#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKMetal.generated.h"

class ADKEfeitos; class UInstancedStaticMeshComponent;
namespace dk { class Partida; class Lutador; class Cena; struct FerroE; }

/** O ferro do Roveda. Sete formas feitas em Ferramentas/cenas/ferro.py (lâmina, placa, viga, ponta, torrão, elo e verga) montam tudo o que ele ergue: cada objeto é uma lista de peças que saem do chão espalhadas, sobem girando e se encaixam no lugar; ao acabar, se soltam e caem.
 *  Nada fica guardado de um quadro para o outro: o lugar de cada peça sai da hora do objeto e de um sorteio fixo por peça. Por dentro as contas são em metros, com Z para cima, como em ADKEfeitos. */
UCLASS()
class ADKMetal : public AActor
{
	GENERATED_BODY()
public:
	using V3 = FVector3f; using Q4 = FQuat4f;
	enum EForma { Lamina, Placa, Viga, Ponta, Torrao, Elo, Verga, NFormas };
	/** uma peça de um objeto montado, no espaço dele, com o comprimento no Z */
	struct FPeca { EForma F; V3 P; Q4 Q; V3 E; };
	ADKMetal();
	virtual void BeginPlay() override;
	/** desenha o que as regras mantêm no ar. Olhos: as câmeras, em centímetros */
	void Mostrar(const dk::Partida& Luta, TConstArrayView<FVector> Olhos);
	/** no preparo: uma peça de cada forma atrás do aviso, para nada engasgar na primeira vez */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	void Limpar();
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	int32 Faltando = 0; // para o teste automático

private:
	/** uma peça solta, só neste quadro. Quente: de 0 a 1, o ferro em brasa */
	void Peca(EForma F, const V3& P, const Q4& Q, const V3& E, float Sem, float Quente = 0.f);
	/** um objeto de várias peças. U: quanto já se juntou; De: o ponto do chão de onde elas saem; Solto: há quantos segundos se desfez, ou negativo; Vel: o impulso que os pedaços levam */
	void Monta(const TArray<FPeca>& Qual, const V3& Onde, const Q4& Gira, float Tam, const V3& De, float U, float Solto, const V3& Vel, uint32 Sem, float Quente = 0.f);
	void Ferro(const dk::Lutador& L, const dk::FerroE& X, float Entre);
	void Espinho(const V3& Pe, const V3& Rumo, float Alto, float Larg, float Sobe, float Treme, uint32 Sem);
	void Corpo(const dk::Lutador& L, float Entre);
	/** o ferro dos golpes de corpo a corpo: sai do chão em volta dele, e é ele que chega no rival */
	void Golpe(const dk::Lutador& L, float Entre);
	void Cena(const dk::Cena& C, float Entre);
	void Agulha(const V3& Ponta_, const V3& Pe, float Comp, float Grossa, float Junta, float Sobe, float Quente, float Some, float Giro);
	/** o punhado de cacos que gira em volta da mão que comanda o ferro. Mao: 0 a direita, 1 a esquerda; F: de 0 a 1 */
	void Punhado(const dk::Lutador& L, int32 Mao, float F);
	/** o rastro do que voa: um fio lilás, que é o campo empurrando, e cacos que vêm atrás. Andou: quantos metros já fez */
	void Rastro(const V3& P, const V3& D, float Comp, float Larg, float Forca, float Andou, uint32 Sem);
	/** uma linha de força fechada em volta de um ponto, com a luz correndo nela */
	void Linha(const V3& Meio, float Raio, float Tomba, float Hora, float Forca);
	void Chegada(const dk::Lutador& L, const V3& Pes, float Chao, float Te);
	void Entrega();

	struct FLote { TArray<FTransform> T; TArray<float> N; int32 Era = 0; };
	FLote Lotes[NFormas]; TArray<V3> Olhos_; float Maos[2][2] = {}; float Livre = 0.f; // Livre: a distância da câmera em que nenhuma peça aparece
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Malhas;
};
