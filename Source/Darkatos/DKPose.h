#pragma once
// Pose feita à mão: uma lista curta de ângulos com sentido para gente (quanto o braço sobe, quanto o cotovelo dobra), e não de ossos.
// Assim dá para misturar, exagerar, espelhar e pôr molas em qualquer movimento sem escolher um clipe vencedor.
#include "CoreMinimal.h"
#include "BoneIndices.h"

class USkeletalMesh;
struct FCompactPose;

/** ângulos em graus, distâncias em centímetros. Frente positivo inclina ou leva para a frente; Gira e Lado positivos vão para a direita do lutador. */
namespace dkp
{
	enum : int32
	{
		QuadrilX, QuadrilY, QuadrilZ, QuadrilFrente, QuadrilGira, QuadrilLado, QuadrilTorce, // lugar (direita, frente, cima) e giro do corpo inteiro; Torce roda no próprio eixo: deitado no ar, é a inclinação da curva
		TroncoFrente, TroncoGira, TroncoLado, CabecaFrente, CabecaGira, CabecaLado, Fio, Duas, // Fio: inclinação da espada na mão; Duas: quanto a esquerda segura o cabo junto com a direita, de 0 a 1
		// de cada lado, primeiro a direita
		OmbroSobe, OmbroFrente, BracoFrente, BracoAbre, BracoTorce, Cotovelo, MaoTorce, MaoVira, MaoDobra, // Torce positivo é para dentro; MaoVira deita a mão para as costas dela (a palma encara quem está na frente do braço), MaoDobra a deita para o lado do polegar
		CoxaFrente, CoxaAbre, CoxaTorce, Joelho, Pe, // Torce positivo é para fora; Pe positivo estica a ponta
		Planta, PlantaX, PlantaY, PlantaZ, PlantaGira, PlantaPonta, // Planta 1: o pé fica num lugar do chão e a perna se vira; 0: valem os ângulos da coxa
		ChaoFora, ChaoFrente, // quanto o chão sobe debaixo do pé, em cm por cm: para fora do corpo e para a frente. Quem põe é FDKMovimento::Pes; nas poses fica 0
		FimLado
	};
	constexpr int32 PorLado = FimLado - OmbroSobe, Total = OmbroSobe + PorLado * 2;
	inline constexpr int32 D(int32 Qual) { return Qual; }
	inline constexpr int32 E(int32 Qual) { return Qual + PorLado; }
}

struct FDKPose
{
	float V[dkp::Total] = {};
	float& operator[](int32 i) { return V[i]; }
	float operator[](int32 i) const { return V[i]; }
	void Soma(const FDKPose& O, float K) { for (int32 i = 0; i < dkp::Total; i++) V[i] += O.V[i] * K; }
	void Rumo(const FDKPose& O, float K) { for (int32 i = 0; i < dkp::Total; i++) V[i] += (O.V[i] - V[i]) * K; }
	FDKPose Espelho() const;
	/** cotovelo e joelho não dobram ao contrário */
	void Limita();
};

/** onde o punho tem de chegar, no espaço do modelo; o braço se vira. Peso 0: vale a pose */
struct FDKAlvo { FVector Punho = FVector::ZeroVector; float Peso = 0.f; FVector Polo = FVector::ZeroVector; /* para onde o cotovelo aponta; zero deixa o da pose */ FQuat Mao = FQuat::Identity; bool bMao = false; /* com bMao, o giro da mão no espaço do modelo; sem, ela segue o antebraço */ };

struct FDKMolde;

/** passa a FDKPose para os ossos de um modelo. Os nossos esqueletos têm os nomes do Mixamo e estão com os braços em A na pose de repouso */
class FDKEsqueleto
{
public:
	void Ler(const USkeletalMesh* Modelo);
	bool Valido() const { return bValido; }
	/** o comprimento da perna esticada e a altura do encaixe da coxa acima do tornozelo, em cm do modelo */
	float Perna() const { return static_cast<float>((Ref[PernaD].GetLocation() - Ref[CoxaD].GetLocation()).Size() + (Ref[PeD].GetLocation() - Ref[PernaD].GetLocation()).Size()); }
	float Anca() const { return static_cast<float>(Ref[CoxaD].GetLocation().Z - Ref[PeD].GetLocation().Z); }
	enum EOsso { Quadril, Coluna, Coluna1, Coluna2, Pescoco, Cabeca, OmbroD, BracoD, AnteD, MaoD, CoxaD, PernaD, PeD, DedoD, OmbroE, BracoE, AnteE, MaoE, CoxaE, PernaE, PeE, DedoE, EspadaMao, Quantos };
	struct FCorpo { FQuat G[Quantos]; FVector L[Quantos]; }; // giro a partir do repouso e lugar de cada osso, no espaço do modelo
	/** onde fica cada osso nesta pose. Piso: altura do chão no espaço do modelo; o corpo sobe o que for preciso para não atravessar, a não ser que bSemChao */
	void Resolver(const FDKPose& P, float Piso, FCorpo& C, bool bSemChao = false) const;
	/** dobra um braço (0 direito, 1 esquerdo) até o punho chegar ao alvo; o cotovelo continua do lado em que a pose o deixou */
	static void Braco(FCorpo& C, int32 Lado, const FDKAlvo& Alvo);
	/** leva a mão esquerda ao cabo da espada, embaixo da direita; se ele estiver longe demais, a direita cede um pouco sem mudar o rumo da lâmina */
	void Juntar(FCorpo& C, float Peso) const;
	/** o giro do pulso direito que tira a lâmina de dentro das pernas */
	FQuat Livrar(const FCorpo& C) const;
	/** Alvos: um para cada punho, primeiro o direito */
	void Aplicar(const FDKPose& P, float Piso, const FDKAlvo* Alvos, const FDKMolde& Molde, FCompactPose& Saida, FQuat* Alivio = nullptr, float Dt = 0.f) const; // Alivio: a espada está na mão, e o pulso cede para a lâmina não entrar nas pernas; guarda o quanto cedeu de um quadro para o outro
	/** onde o osso fica com o modelo em repouso, e o giro que o leva dali para reto, pendurado */
	FVector Repouso(int32 Osso) const { return Ref[Osso].GetLocation(); }
	FQuat Reto(int32 Osso) const { return Alinha[Osso]; }
private:
	int32 Indice[Quantos], Pai[Quantos];
	int32 IndArmTwist[2] = { INDEX_NONE, INDEX_NONE }, IndForeArmTwist[2] = { INDEX_NONE, INDEX_NONE }; // ossos opcionais de torcao do deltoide/antebraco (SK_Marcao_Final)
	FTransform Ref[Quantos]; // no espaço do modelo
	FQuat RefArmTwist[2] = { FQuat::Identity, FQuat::Identity }, RefForeArmTwist[2] = { FQuat::Identity, FQuat::Identity };
	FQuat Alinha[Quantos]; // leva o osso da pose de repouso para "reto para baixo"
	FQuat RefRaiz = FQuat::Identity; FVector RefRaizPos = FVector::ZeroVector;
	bool bValido = false;
};

/** o corpo como a física o deixou (DKTombo), por cima da pose. Peso: de 0 (só a pose) a 1; G: o giro de cada osso a partir do repouso; Desvio: quanto o quadril saiu do lugar da pose. No espaço do modelo */
struct FDKMolde { float Peso = 0.f; FQuat G[FDKEsqueleto::Quantos]; FVector Desvio = FVector::ZeroVector; };
