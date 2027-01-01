#pragma once
// O movimento feito à mão: junta as poses de Content/Dados/movimentos.json, as passadas e as reações capturadas e as molas do voo numa pose só por quadro.
// Não há troca seca de clipe: toda passagem herda a posição e a velocidade de antes, e o voo é uma mistura contínua das poses conforme
// a velocidade, a aceleração e a curva.
#include "CoreMinimal.h"
#include "DKPose.h"

struct FDKChave { float T = 0.f; FDKPose P; };
/** poses no tempo, em segundos. Livre: o caminho está todo escrito, sem passar do ponto sozinho */
struct FDKSequencia
{
	TArray<FDKChave> Chaves; TArray<FDKPose> Rampa; // a inclinação da curva em cada chave
	void Fechar();
	/** o quadril vai na frente, a mão e o pé chegam por último */
	FDKPose Em(float T) const;
};

/** captura de gente de verdade, 30 quadros por segundo. Quase todas são só a diferença, somada à pose: fora do tempo dela não muda nada. "Levanta" é a pose inteira: quem usa cuida de não passar do fim */
struct FDKReacao
{
	TArray<FDKPose> Quadros;
	FDKPose Em(float T) const;
	/** repete em ciclo suave (para guardas, cargas aéreas e caído derrotado) */
	FDKPose Ciclo(float T) const;
};

/** golpe capturado a 30 quadros por segundo (capturas_golpes.json): remapeia o instante de impacto para o tempo real do golpe */
struct FDKGolpeCaptura
{
	TArray<FDKPose> Quadros;
	float Impacto = 0.25f, Dur = 0.5f;
	/** arma devagar, solta de uma vez e demora a sair do impacto; bSegue: o corpo ainda passa do ponto depois de bater (follow through). Golpe de vários toques fica no ritmo da captura */
	FDKPose Em(float T, float Bate, float DurGolpe, bool bSegue = true) const;
};

/** uma animação do mostruário do Treino (mostruario.json): só para olhar, não entra na luta sozinha */
struct FDKAmostra { FString Id, Nome, Uso; bool bCiclo = false, bEspada = false; FDKReacao Corpo; };

/** o que está no disco, lido uma vez */
struct FDKAcervo
{
	static const FDKAcervo& Pegar();
	const FDKPose& Pose(const FString& Nome) const;
	bool Tem(const FString& Nome) const { return Poses.Contains(Nome); }
	const FDKSequencia* Seq(const FString& Nome) const { return Seqs.Find(Nome); }
	const FDKSequencia* Golpe(const FString& Id) const { return Golpes.Find(Id); }
	/** golpe em captura 30 fps (também resolve sufixo _m espelhado); devolve nullptr se o golpe usa keyframes */
	const FDKGolpeCaptura* GolpeCap(const FString& Id) const;
	/** as capturas de reacoes.json, e quais servem para cada dor (dor_rosto, dor_cabeca, dor_corpo, dor_perna, costas) */
	const FDKReacao* Reacao(const FString& Nome) const { return Reacoes.Find(Nome); }
	/** as animações grátis da Quaternius, uma por uma; só são lidas na primeira vez que o mostruário abre */
	static const TArray<FDKAmostra>& Mostruario();
	const TArray<FString>* Dores(const FString& Dor) const { return QuaisDores.Find(Dor); }
	/** um quadro da passada; Fase de 0 a 1. Lado: 0 frente, 1 frente-direita ... 7 frente-esquerda */
	FDKPose Passada(int32 Tipo, int32 Lado, float Fase) const;
	enum { Andando, Trotando, Correndo };
	float Avanco(int32 Tipo, int32 Lado) const { return Passos[Tipo][Lado].Avanca; }
	/** passadas que só acontecem uma vez: arrancada, inversão de rumo e pouso já correndo, leve e pesado. Vão do apoio até um ciclo e meio depois, contado em passadas. Pe: qual pousa primeiro, 0 o direito (em meio ciclo), 1 o esquerdo. Vazia: não há captura para esse lado com esse pé */
	enum { Saindo, Virando, Pousando, Tombando, QuantasUnicas };
	const TArray<FDKPose>& Unica(int32 Tipo, int32 Lado, int32 Pe) const { return Unicas[Tipo][Lado][Pe]; }
	static constexpr float UnicaFim = 1.5f;
	int32 Faltando = 0;
private:
	struct FPassada { float Avanca = 300.f; TArray<FDKPose> Quadros; };
	mutable TMap<FString, FDKPose> Poses; mutable TMap<FString, FDKGolpeCaptura> GolpesCap; TMap<FString, FDKSequencia> Seqs, Golpes; FPassada Passos[3][8]; TArray<FDKPose> Unicas[QuantasUnicas][8][2]; TMap<FString, FDKReacao> Reacoes; TMap<FString, TArray<FString>> QuaisDores;
	void Ler(); void LerGolpes(const TCHAR* Arquivo);
};

/** o que o corpo está fazendo neste quadro, em metros e no referencial do lutador (X direita, Y frente, Z cima) */
struct FDKSituacao
{
	FVector Vel = FVector::ZeroVector; double RumoMundo = 0.0; // para onde vai no mundo, em graus: mede a curva
	bool bAr = false, bRapido = false, bEsquiva = false, bTurbo = false, bHeroi = false, bNovaArrancada = false, bPasseio = false, bMarcha = false, bSalta = false, bQueda = false; // bSalta: está no ar sem voar, num pulo; bQueda: caindo com força; bPasseio: anda no passo de propósito, e a caminhada aparece inteira; bMarcha: esse passo é o de quem impõe respeito (FDKMovimento::Marchar)
	float Altura = 0.f; FTransform Ator; // sem escala
	/** a altura do chão num ponto do mundo e a do chão em que o corpo está, em cm. Sem Relevo, o chão é plano */
	TFunction<double(double X, double Y)> Relevo; double Solo = 0.0;
	float Escala = 1.f, Perna = 82.5f, Anca = 81.f; // Perna: comprimento dela esticada; Anca: altura do encaixe da coxa acima do tornozelo, de pé
};

class FDKMovimento
{
public:
	void Vestir(const FString& Id);
	/** troca as poses de base (guarda, repouso, voo) no meio da luta, sem parar o corpo: a forma transformada do Raff */
	void Mudar(const FString& Id);
	void Reiniciar();
	/** mede velocidade, aceleração e curva e anda com as molas do voo e a passada. Uma vez por quadro, antes de escolher */
	void Passo(float Dt, const FDKSituacao& S);
	/** o alvo deste quadro. Chave nova ou bDeNovo: a passagem herda o movimento de antes e some em cerca de Meia segundos */
	void Mostra(const FString& Chave, const FDKPose& Alvo, float Meia = 0.05f, bool bDeNovo = false);
	/** fecha a pose: pés no chão, passagem e limites */
	const FDKPose& Fim(float Dt, bool bNoChao);
	/** voltou de um clipe: não há de onde herdar */
	void Esquece() { bTem = false; }
	const FDKPose& Voo() const { return PoseVoo; }
	/** Cruzados, de 0 a 1: braços cruzados se apoiam um no outro e não balançam separados */
	FDKPose Chao(const FDKPose& Parado, float Cruzados = 0.f) const;
	/** da guarda (0) para o descanso (1) */
	FDKPose Descanso(float K) const;
	bool CruzaBracos() const { return Quem == TEXT("marcao") || Quem == TEXT("lee"); }
	float Andando() const { return Anda; }
	/** passadas inteiras (dois passos) por segundo */
	float Cadencia() const { return Ritmo; }
	/** tocou o chão: quem vem andando entra na passada pelo pouso; quem está parado fica com o de ADKLutador */
	void Pousar(bool bPesado, float Forca);
	/** quanto Marcão está em corrida ninja para frente (0 a 1), para abrir as mãos em lâmina */
	float CorridaNinja() const;
	/** para as mãos: quanto do voo é rápido e quanto é turbo, de 0 a 1, e a velocidade já sem trancos */
	float Rapido() const { return Cruza; } float NoTurbo() const { return Turbo; } const FVector& VelDoVoo() const { return VelMacia; }
	/** ruído de gente viva: respiração e balanço */
	void Vida(FDKPose& P, float Quanto, float Cruzados = 0.f) const;
	/** tira as pernas do chão para um golpe ou uma pose no ar */
	void PernasNoAr(FDKPose& P) const;
	/** troca só da cintura para cima */
	static void Tronco(FDKPose& P, const FDKPose& De, float K);
	const FDKPose& Pose(const TCHAR* Nome) const { return FDKAcervo::Pegar().Pose(Nome); }
	/** poses com o nome do lutador no fim: guarda_dedos */
	const FDKPose& Minha(const TCHAR* Nome) const { return FDKAcervo::Pegar().Pose(FString(Nome) + TEXT("_") + Quem); }
	FVector Acel = FVector::ZeroVector;
private:
	void Voar(float Dt); void Andar(float Dt); void Pes(float Dt, FDKPose& P, bool bNoChao);
	FString Quem; FDKSituacao S; float Tempo = 0.f;
	// voo
	FDKPose PoseVoo, VelVoo; FVector VelAntes = FVector::ZeroVector, VelMacia = FVector::ZeroVector;
	float Cruza = 0.f, TRapido = 0.f, Freio = 0.f, Arranca = 9.f, Turbo = 0.f, Curva = 0.f, Azimute = 0.f, Esquiva = 0.f, Mexido = 0.f; double RumoAntes = 0.0; bool bEraRapido = false; float Cai = 0.f; /* a queda com força */ FVector DirEsquiva = FVector::ZeroVector;
	// quem tem poses veloz_lado e veloz_tras não voa de cabeça para os lados nem de ré. Frontal: 1 vai para a frente (cruzeiro), 0 vai de lado ou de costas
	bool bVeloz = false; float Frontal = 1.f, FreioReto = 1.f; FVector2D DirFreio = FVector2D(0, 1);
	// chão
	float PesoLado[8] = {}, Fase = 0.f, Anda = 0.f, Corre = 0.f, Trota = 0.f, Estica = 1.f, Ritmo = 1.f; FVector RumoChao = FVector(0, 1, 0);
	// a passada que só acontece uma vez, em cima das outras e no mesmo passo delas. UnicaVai: quantos ciclos já andou; UnicaPeso: quanto aparece agora; Pico: a maior velocidade de há pouco
	int32 Unica = -1, UnicaPe = 0; float UnicaVai = 0.f, UnicaForca = 1.f, UnicaPeso = 0.f, UnicaLado[8] = {}, RAntes = 0.f, Pico = 0.f;
	void Comecar(int32 Tipo, int32 Pe, float Forca);
	// passagem
	FString Atual; FDKPose Alvo, Saida, SaidaAntes, Resto, RestoVel; float MeiaVida = 0.05f; bool bTem = false, bTroca = false;
	// pés: cada um fica preso no mundo até o corpo se afastar; aí dá um passo. Andando, ele trava onde pisou (bTrava) e só larga quando a passada o levanta ou a perna não alcança mais. Vai: onde a passada o põe, no rumo de quem anda; Ponta: quanto o calcanhar já subiu para a perna alcançar
	struct FPe { FVector Lugar = FVector::ZeroVector, De = FVector::ZeroVector, Sobra = FVector::ZeroVector; float Giro = 0.f, GiroDe = 0.f, Ponta = 0.f, T = -1.f, Dura = 0.15f, Vai = 0.f; bool bPreso = false, bTrava = false;
		// o relevo debaixo deste pé, no mundo: Solo é a altura e Sobe o quanto ela cresce por cm em X e Y; os Mede são a última medida, feita em Onde
		double Solo = 0.0, MedeSolo = 0.0; FVector2D Sobe = FVector2D::ZeroVector, MedeSobe = FVector2D::ZeroVector, Onde = FVector2D::ZeroVector; float Idade = 9.f; bool bSolo = false; } Pisa[2];
	double AtorZ = 0.0; float Baixa = 0.f; // Baixa: quanto o quadril desceu (ou subiu) para as duas pernas alcançarem o chão, em cm do modelo
	void Relevar(float Dt, FDKPose& P, const bool* bPlanta, const float* Ergue);
};
