#pragma once
#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Regras/Regras.h"
#include "DKEstruturas.generated.h"

class ADKArena;
class ADKEfeitos;
struct FDKVisao;
struct FDKTijolo;
class UBodySetup;
class UCapsuleComponent;
class UDKSom;
class UMaterialInstanceDynamic;
class UPhysicalMaterial;
class UPointLightComponent;
class UStaticMeshComponent;
class UTexture2D;

/** um corpo da física do Unreal (Chaos) feito de caixas, sem desenho próprio: quem se vê é o pedaço do prédio que o segue. É sempre reaproveitado */
UCLASS()
class UDKCorpo : public UPrimitiveComponent
{
	GENERATED_BODY()
public:
	struct FCaixa { FVector Meio = FVector::ZeroVector, Meia = FVector(10); float Giro = 0.f; }; // em centímetros, contados do meio do corpo; Giro em graus
	UDKCorpo();
	void Formar(const TArray<FCaixa>& Caixas, const FTransform& Onde, bool bSolto, UPhysicalMaterial* Feito);
	void Desfazer();
	virtual UBodySetup* GetBodySetup() override { return Molde; }
	virtual FBoxSphereBounds CalcBounds(const FTransform& L) const override { return FBoxSphereBounds(Volta).TransformBy(L); }
	UPROPERTY(Transient) TObjectPtr<UBodySetup> Molde;
	FBox Volta = FBox(FVector(-1), FVector(1));
};

/** Os oito prédios que se quebram por dentro, na tela e na física. As regras (Regras/Estrutura.cpp) dizem que peças se soltaram; aqui o prédio inteiro dá lugar ao pré-quebrado, e cada pedaço solto vira um corpo do Chaos: cai, bate, racha em pedaços menores e assenta.
 * Para não pesar: o prédio inteiro é um desenho só, com o lugar de cada peça numa imagem que o material lê; há um limite de corpos por qualidade, e o que passa dele cai numa conta simples; o que cai junto é um corpo só, que se parte na batida; quem para, dorme; e só as paredes perto de um pedaço em movimento têm colisão. Os outros prédios da cidade ficam fora disto. */
UCLASS()
class ADKEstruturas : public AActor
{
	GENERATED_BODY()
public:
	ADKEstruturas();
	virtual void BeginPlay() override;
	/** Visao: nas cenas, o que não pode ter nada na frente */
	void Andar(dk::Partida& P, float Dt, bool bVe, float Ritmo, const FDKVisao* Visao = nullptr);
	void Limpar();
	/** um prédio quebrado à vista atrás do aviso de preparo, para o material compilar antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;
	int32 Faltando = 0;
	/** os pedaços, caídos ou no ar, a menos de Raio cm de Onde: é neles que o corpo de quem cai se apoia (DKTombo) */
	void Entulho(const FVector& Onde, double Raio, int32 Max, TArray<FDKTijolo>& Sai) const;
private:
	using FPecas = TArray<uint16>;
	/** Some: a tomada em que cada peça saiu da frente da câmera (FDKVisao::Some); Oculta: quem não se desenha agora. Só a imagem muda: na física e nas regras a peça continua lá.
	 * um dos oito. Dados: quatro números por ponto da imagem e quatro pontos por peça: lugar e estado, giro, e os dois do quadro anterior, para o borrão de movimento. A última peça é o próprio prédio, que tomba e afunda quando desaba */
	struct FVivo
	{
		int32 Predio = -1; const dk::Estrutura* E = nullptr; FVector Pe = FVector::ZeroVector; bool bAberto = false, bCaindo = false, bSombraViva = false; float Mexeu = 0.f, Lascou = 0.f; int32 Blocos = 0;
		TArray<FVector4f> Dados; TArray<uint8> Estado; FPecas Agora; TArray<int32> Some; TBitArray<> Oculta; TBitArray<> Sujas; TMap<int32, FPecas> Celas; FTransform Queda = FTransform::Identity;
	};
	struct FCorpo { TObjectPtr<UDKCorpo> C; int32 V = 0; FPecas Pecas; FVector Meio = FVector::ZeroVector, Era = FVector::ZeroVector; float Idade = 0.f, Parado = 0.f, Volume = 0.f; }; // Meio: contado do pé do prédio, em cm, onde ele estava inteiro; Era: a velocidade do quadro anterior
	struct FAssente { TObjectPtr<UDKCorpo> C; int32 V = 0; FPecas Pecas; FVector Meio = FVector::ZeroVector; FTransform Onde; }; // o que já parou: segue à vista e, enquanto couber, segura quem cai em cima
	struct FLeve { int32 V = 0; uint16 Peca = 0; FVector P, Vel, W; FQuat Q = FQuat::Identity; float Solo = 0.f, Pousou = -1.f, Idade = 0.f; }; // fora do limite: cai numa conta simples
	struct FNovo { int32 V = 0; FPecas Pecas; FVector Vel = FVector::ZeroVector; };
	struct FCela { TObjectPtr<UDKCorpo> C; float Usada = 0.f; };
	void Abrir(int32 V, const dk::Partida& P); void Fechar(int32 V); void Soltar(dk::Partida& P); void Nascer(const dk::Partida& P); void Desabar(int32 V, const dk::Partida& P, float Dt);
	bool Corpo(int32 V, FPecas&& Pecas, const FTransform* Onde, const FVector& Vel, const FVector& Giro); void Leve(const dk::Partida& P, int32 V, uint16 Peca, const FTransform& Onde, const FVector& Meio, const FVector& Vel);
	bool Vaga(); void Assentar(int32 i); void Partir(const dk::Partida& P, int32 i, const FVector& Batida); void Acordar(const dk::Partida& P, const FVector& Onde, float Lado); void Pisar(const dk::Partida& P); void Cercar(const dk::Partida& P); void Cerca(const FCorpo& Q); void FazerCela(int32 Qual, FCela& F); void Bater(dk::Partida& P, FCorpo& Q); void Paredes(const dk::Partida& P);
	void Mover(int32 V, uint16 Peca, const FQuat& Q, const FVector& T); void Sumir(int32 V, uint16 Peca); void Enviar(); void Desimpedir(const FDKVisao& Visao, bool bVe); void Caixas(int32 V, const FPecas& Pecas, const FVector& Meio, float Encolhe, int32 Max, TArray<UDKCorpo::FCaixa>& Sai) const; void Luzes(const dk::Partida& P, bool bVe, float Dt);
	FVector MeioDe(int32 V, uint16 k) const { const dk::Estrutura::Peca& Q = Vivos[V].E->pecas[k]; return FVector(Q.x, Q.z, Q.y) * 100; }
	UDKCorpo* Novo(); void Guardar(UDKCorpo* C);
	TArray<FVivo> Vivos; TArray<FCorpo> Corpos; TArray<FAssente> Assentes; TArray<FLeve> Leves; TArray<FNovo> Fila; TMap<int32, FCela> Celas; int32 MuroVisto = -1; float Sossego = 0.f, Folego = 0.f, TConfere = 0.f; bool bAquece = false, bAlgum = false, bOcultas = false;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cascas; // a fachada de cada um
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Miolos; // e o que há dentro
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Mats;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> Imagens;
	UPROPERTY() TArray<TObjectPtr<UDKCorpo>> Todos; TArray<UDKCorpo*> Livres; // todos os corpos já feitos e os que estão sem uso
	UPROPERTY() TObjectPtr<UDKCorpo> Chao; UPROPERTY() TArray<TObjectPtr<UDKCorpo>> Muros; // a rua e as paredes de cada prédio inteiro, ou o monte de quem caiu
	UPROPERTY() TArray<TObjectPtr<UCapsuleComponent>> Gente; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lampadas;
	UPROPERTY() TObjectPtr<UPhysicalMaterial> Concreto;
};
