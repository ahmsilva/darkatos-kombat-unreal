#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKFogo.generated.h"

class UAnimSequence; class UMaterialInstanceDynamic; class UProceduralMeshComponent; class USkeletalMesh; class USkeletalMeshComponent;
namespace dk { class Partida; struct BrasaE; }

/** um Tigre de Brasa solto na arena: o corpo com ossos (Ferramentas/cenas/tigre.py), o fogo dele e o que se guarda de um quadro para o outro */
USTRUCT()
struct FDKTigre
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Malha = nullptr;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Corpo = nullptr;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Chama = nullptr;
	uint64 Obj = 0; FVector3f Antes = FVector3f::ZeroVector; float Pula = 0.f, Inclina = 0.f; bool bVivo = false; // Obj: de qual tigre das regras ele é; 0 = livre
};

/** O fogo do Mario: a silhueta é de anime, línguas e faixas de forma definida em três camadas, borda vermelha, meio laranja e miolo claro; o que queima dentro dela é de verdade, com os fios de um filme de fogo simulado, a beirada rasgada e o clarão (fogo_mario.hlsl). Não há fumaça; brasas soltas, só nos poderes, nunca nos golpes. As formas são refeitas a cada quadro e pintadas por camada: primeiro todas as bordas, depois todos os meios, por fim os miolos; por isso línguas vizinhas viram uma chama só, sem emenda.
 *  Por dentro as contas são em metros, com Z para cima, como em ADKEfeitos. O que se pede com Lingua, Fita, Tubo e parecidos vale só para o quadro; o que se pede com Golpe e Solta vive sozinho. */
UCLASS()
class ADKFogo : public AActor
{
	GENERATED_BODY()
public:
	using V3 = FVector3f;
	ADKFogo();
	virtual void BeginPlay() override;

	/* só neste quadro. bSol: as cores da transformação, mais claras no miolo */
	/** uma língua de fogo com o pé em Base; Fase: qualquer número, para cada uma se mexer do seu jeito */
	void Lingua(const V3& Base, const V3& Rumo, float Alto, float Larg, float Fase, bool bSol = false);
	/** uma faixa redonda de fogo que passa pelos pontos P, com os raios R: tem as três cores de qualquer lado que se olhe */
	void Tubo(TConstArrayView<V3> P, TConstArrayView<float> R, bool bSol = false);
	/** uma mancha de fogo recortada, sempre de frente para a câmera; Oco: de 0 (cheia) a 1 (só o anel) */
	void Mancha(const V3& P, float Raio, float Fase, float Oco = 0.f, bool bSol = false);
	/** a lâmina em chamas e, enquanto bRisca, a faixa que fica no caminho do corte. Quem: 0 ou 1 */
	void Lamina(int32 Quem, const V3& Base, const V3& Ponta, const V3& Vel, bool bRisca, float Forca, float Dt, bool bSol, bool bPerto);
	/** a espada girando: um anel de fogo aberto no meio, para nunca esconder quem gira */
	void Roda(const V3& O, const V3& Eixo, float Raio, float Giro, float Forca, bool bSol);
	/** a meia-lua que sai da lâmina */
	void Crescente(const V3& P, const V3& Vel, float Tam, float Idade, float Deita, bool bSol);
	/** línguas em volta do corpo, dos pés aos ombros; as que ficam entre ele e a câmera são baixas */
	void Aura(const V3& Pes, float Alto, float Forca, float Giro, const V3& Vel, bool bSol);
	/** a coroa de chamas nas costas de quem está transformado */
	void Coroa(const V3& Meio, const V3& Frente, float Raio, float Forca, float Giro);
	/** o sol que nasce na cena do Ultimate */
	void Sol(const V3& P, float Raio, float Forca);
	/** o dragão que se enrola no feixe */
	void Feixe(const V3& De, const V3& Dir, float Comp, float Larg, bool bSol);

	/* vive sozinho */
	void Solta(const V3& P, const V3& Vel, const V3& Rumo, float Alto, float Larg, float Vida, bool bSol = false);
	/** o golpe pega: poucas línguas em pé, ou um estouro em estrela quando Quantas não diz quantas */
	void Golpe(const V3& P, float Tam, float Quantas);
	void Pilar(const V3& P, float Alto, float Boca, float Vida = 0.7f);

	/** no fim do quadro: desenha o que as regras mantêm vivo (tigres, ondas, colunas, a cena) e entrega tudo à placa de vídeo. Olhos: as câmeras, em centímetros */
	void Mostrar(const dk::Partida& Luta, float Dt, TConstArrayView<FVector> Olhos);
	/** a lâmina que cresce na cena do Ultimate, de Base para Dir, com Comp metros */
	void Gigante(const V3& Base, const V3& Dir, float Comp);
	void Limpar();
	bool bDoMario = true; // o fogo dos golpes é o daqui; nas cenas dos outros, não
	int32 Faltando = 0; // para o teste automático

private:
	struct FCamada { TArray<FVector> P, N; TArray<FLinearColor> C; TArray<FVector2D> U0, U1, U2, U3; TArray<int32> T; void Zera() { P.Reset(); N.Reset(); C.Reset(); U0.Reset(); U1.Reset(); U2.Reset(); U3.Reset(); T.Reset(); } };
	struct FSolta { V3 P, Vel, Rumo; float Alto, Larg, T, Vida, Fase; uint8 Tipo; bool bSol; }; // Tipo: 0 língua, 1 mancha, 2 pilar
	struct FAmostra { V3 B, P; float T; bool bNova; };
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Malha;
	struct FCentelha { V3 P, Vel; float Tam, T, Vida, Fase; }; // uma brasa que se soltou e sobe com o ar quente
	UPROPERTY() TArray<FDKTigre> Tigres; UPROPERTY() TObjectPtr<USkeletalMesh> ModeloTigre; UPROPERTY() TObjectPtr<UAnimSequence> Galope; UPROPERTY() TObjectPtr<UAnimSequence> Salto;
	FCamada Camadas[4], Halos; // borda, meio, miolo e detalhe; e, por baixo de tudo, o ar quente em volta de cada língua
	float Sorte = 0.f; // para a turbulência não ser a mesma em duas línguas vizinhas
	TArray<FSolta> Soltas; TArray<FCentelha> Centelhas; TArray<FAmostra> Cortes[2]; bool bCortava[2] = {};
	V3 Olho[2] = { V3::ZeroVector, V3::ZeroVector }; int32 NOlhos = 1; // em metros, os do quadro passado enquanto os lutadores pedem
	float Relogio = 0.f, DtAntes = 0.f; bool bTinha = false; // DtAntes: quanto durou o quadro passado; zero com o jogo pausado

	/** U0 a U3: o que cada par quer dizer está em fogo_mario.hlsl */
	static int32 Vertice(FCamada& C, const V3& P, const V3& N, const FLinearColor& Cor, const FVector2D& U0, const FVector2D& U1, const FVector2D& U2, const FVector2D& U3);
	/** S0 e S1: em que ponto da chama, do pé (0) à ponta (1), a faixa começa e acaba. Perto da ponta a beirada se rasga. X0: -1 se A também é beirada; 0 se é o meio de um disco cheio. Tipo: 0 faixa, 3 língua, 4 disco, como em fogo_mario.hlsl */
	void Faixa(int32 K, TConstArrayView<V3> A, TConstArrayView<V3> B, bool bSol, float S0 = 0.f, float S1 = 0.f, float X0 = -1.f, int32 Tipo = 0);
	void Folha(int32 K, const V3& Base, const V3& Rumo, const V3& Lado, float Alto, float Larg, float Fase, float S0, float S1, float KLarg, bool bSol);
	/** Cor e Brilho só valem para o detalhe (K = 3): as outras camadas tiram a cor do calor */
	void Cano(int32 K, TConstArrayView<V3> P, TConstArrayView<float> R, float Escala, bool bSol, const FLinearColor& Cor = FLinearColor::White, float Brilho = 0.f);
	void Halo(const V3& P, float Raio, float Forca, bool bSol);
	/** solta brasas em volta de P, tantas por segundo; Sobe: a velocidade delas, em metros por segundo */
	void Brasas(const V3& P, float Raio, float PorSegundo, float Sobe);
	void Centelha(const FCentelha& C);
	V3 Para(const V3& P) const;
	/** Entre: quanto do próximo passo das regras já passou, de 0 a 1 */
	void Tigre(const dk::BrasaE& B, const V3& P, float Some, float Entre, float Dt);
	FDKTigre* Jaula(uint64 Obj);
	void Mare(const dk::BrasaE& B, const V3& P, float Some);
	void Coluna(const dk::BrasaE& B, const V3& P, float Some, float Alto = 13.f);
	void DaCena(const dk::Partida& Luta);
	void Rastro(int32 Quem, bool bSol);
};
