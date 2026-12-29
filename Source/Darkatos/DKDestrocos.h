#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKDestrocos.generated.h"

class ADKArena;
class ADKEfeitos;
class UDKSom;
class UInstancedStaticMeshComponent;

/** O estrago na Praça Sete: rombos que ficam nos prédios até o fim do round, placas de asfalto erguidas em volta das crateras e os blocos que caem, batem na parede e no chão, assentam e viram entulho. É só imagem: as regras não sabem dele. Quem pede é ADKEfeitos::Soltar. Lugares em metros, Z para cima */
UCLASS()
class ADKDestrocos : public AActor
{
	GENERATED_BODY()
public:
	using V3 = FVector3f;
	ADKDestrocos();
	virtual void BeginPlay() override;
	/** a parede em P levou pancada; Fora: para onde ela olha; Raio do rombo; Calor de 0 a 1: quanto fica em brasa */
	void Fachada(const V3& P, const V3& Fora, float Raio, float Calor);
	/** o asfalto afunda em P e as placas em volta se erguem */
	void Cratera(const V3& P, float Raio, float Calor);
	/** uma explosão de raio R: racha o que estiver perto, parede ou chão */
	void Estouro(const V3& P, float R);
	void Andar(float Dt, bool bVe);
	void Limpar();
	/** um bloco à vista atrás do aviso de preparo, para o material compilar antes da luta */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;
	int32 Faltando = 0;
private:
	struct FRombo { V3 P = V3::ZeroVector, Fora = V3(1, 0, 0); float R = 0.f, Calor = 0.f, Cai = 0.f, Sobra = 0.f, Idade = 0.f; }; // Cai: segundos em que ainda escorre pó e caco dele
	struct FCova { V3 P; float R; };
	struct FBloco { V3 P = V3(0, 0, -99), V = V3::ZeroVector, W = V3::ZeroVector, F = V3::OneVector; FQuat4f Q = FQuat4f::Identity; float E = 0.f, Parado = 0.f, Idade = 0.f, Rastro = 0.f; bool bVivo = false, bDorme = false, bMudou = false; };
	int32 Novo(const V3& P, float E, int32 Tipo, float Calor);
	void Cair(FBloco& B, int32 Forma, float Dt);
	void PorRombos();
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Formas;
	TArray<FRombo> Rombos; TArray<FCova> Covas; TArray<FBloco> Blocos; int32 Vez = 0; float Folego = 1.f, Sossego = 0.f; bool bHa = false, bBrasa = false, bAquece = false;
	static constexpr int32 MaxBlocos = 192, MaxRombos = 12; // o segundo é o tamanho da lista de praca.hlsl
};
