#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DKSom.generated.h"

class ADKModo;
class UAudioComponent;
class USoundSubmix;
namespace dk { class Cena; }
class USoundBase;

/** Sons, falas e narrador, com as regras de src/som.js: quando repete, quem interrompe quem */
UCLASS()
class UDKSom : public UObject
{
	GENERATED_BODY()
public:
	void Preparar(UObject* Mundo);
	void Tocar(const FString& Nome);
	/** um estrago com lugar e tamanho. Que: entulho, bloco, laje, parede, vidraca, lata, batida, estouro ou desmorona; Forca de 0 a 1; P em centímetros. Quanto mais longe da câmera, mais baixo e abafado; cada tipo tem uma espera e um limite de vozes, e o mais forte toma o lugar do mais fraco */
	void Quebra(const FString& Que, float Forca, const FVector& P);
	/** pedido a cada quadro por pedaço que ainda se mexe: juntos eles sobem e descem um laço só de escombros caindo. Quanto: o tamanho dele, em metros */
	void Escombros(float Quanto, const FVector& P);
	/** pedido a cada quadro enquanto chove, de 0 a 1; sem pedido, a chuva some */
	void Chover(float Quanto) { Chovendo = FMath::Clamp(Quanto, 0.f, 1.f); }
	/** de onde se ouve o estrago: as câmeras; com a tela inteira, as duas são a mesma */
	void Ouvir(const FVector& A, const FVector& B) { Ouvido[0] = A; Ouvido[1] = B; }
	/** devolve true se a fala saiu */
	bool Falar(const FString& Quem, const FString& Rival, const FString& Evento);
	void Narrar(const FString& Evento);
	float DuracaoNarrador(const FString& Evento);
	/** a gravação mais comprida desta fala, em segundos */
	float DuracaoFala(const FString& Quem, const FString& Rival, const FString& Evento);
	/** quanto falta para esta pessoa acabar de falar */
	float RestaFala(const FString& Quem) const;
	/** envelope silábico [0..1] da voz ativa de Quem para sincronia labial (lip-sync); 0 em silêncio */
	float NivelFala(const FString& Quem) const;
	/** ninguém mais fala; os outros sons continuam */
	void CalarVozes();
	/** só esta pessoa para de falar, sumindo depressa em vez de estalar */
	void CalarUm(const FString& Quem);
	/** efeitos bem baixos por um tempo, para o narrador aparecer */
	void Abafar(float Segundos) { FimAbafado = Agora() + Segundos; }
	/** os quatro volumes das Opções: geral, efeitos, vozes e música, de 0 a 1 */
	void Volumes(const float (&V)[4]) { for (int32 i = 0; i < 4; i++) Vol[i] = V[i]; }
	void Mudo() { bMudo = !bMudo; }
	bool EstaMudo() const { return bMudo; }
	/** a gravação com exatamente este nome, sem cair na fala comum; a da conversa antes da luta */
	float DuracaoExata(const FString& Quem, const FString& Evento);
	bool FalarExata(const FString& Quem, const FString& Evento);
	void Tick(float Dt);
	/** escolhe a música do momento, uma vez por quadro, também na pausa e nos menus */
	void Reger(const ADKModo& M);
	/** luta nova: esquece a música que tocava */
	void NovaLuta() { MusicaEsp.Reset(); MusicaTrans.Reset(); CineMusica = nullptr; bBatida = false; }
	/** sorteia a música de fundo da próxima luta; não repete a da última */
	void OutraBatalha();
	/** a música no ar e o nível pedido, para os testes; vazio: silêncio */
	const FString& NoAr() const { return Ativa; }
	float NivelNoAr() const { const FFaixa* F = Faixas.Find(Ativa); return F ? F->Alvo : 0.f; }
	void Calar();
	/** para os testes: grava o que sai da mesa em Saved/BouncedWavFiles/som.wav, com as caixas de som mudas */
	void Gravar(bool bLiga);
private:
	struct FRegra { float Chance = 1.f; int32 Prio = 2; float Espera = 0.f; FString De; TArray<int32> Quais; }; // De e Quais: esta fala usa só estas gravações de outra (transforma_ira: a 1 e a 2 de transforma); Quais sem De: só estas das próprias
	struct FVoz { FString Evento; int32 Prio = -1; double Inicio = -1.0, Fim = -1.0; TMap<FString, double> Ultima; TMap<FString, int32> Vez; };
	USoundBase* Abrir(const FString& Nome);
	TArray<USoundBase*> Versoes(const FString& Nome);
	TArray<USoundBase*> Gravacoes(const FString& Quem, const FString& Evento, const FRegra& R);
	bool Dizer(const FString& Quem, const FString& Evento, const FRegra& R, bool bExata = false);
	/** uma voz por vez: quanto esta fala espera por quem já está falando, ou -1 se não sai. Corta: quem ela cala */
	double Espera(const FString& Quem, const FString& Evento, int32 Prio, TArray<FString>& Corta) const;
	double Agora() const;
	float Abafado() const { return FMath::Lerp(0.25f, 1.f, FMath::Clamp(static_cast<float>(Agora() - FimAbafado) / 0.6f, 0.f, 1.f)); }
	struct FFaixa { float Nivel = 0.f, Alvo = 0.f, Tau = 0.35f; double Calada = 0.0, Tentou = 0.0; bool bNova = true, bParada = true, bUmaVez = false, bAcabou = false; float Onde = 0.f, Dura = 0.f; };
	/** põe esta música no ar; vazio: nenhuma. Continua: volta de onde parou. Devolve false se era de uma vez só e acabou */
	bool Musica(const FString& Nome, float Nivel = 1.f, bool bContinua = false, bool bDeNovo = false, bool bUmaVez = false);
	/** traz a música do disco e monta o canal dela, sem tocar */
	void Aprontar(const FString& Nome);
	void Adiantar(float Segundos);
	void Buscar(const FString& Nome, float Segundos);
	bool TemMusica(const FString& Nome);
	USoundSubmix* Mesa(const TCHAR* Nome, USoundSubmix* Mae, bool bAperto, float Limiar, float Joelho, float Razao, float Ataque, float Solta, float Ganho, float Freq = 0.f, float Banda = 2.f, float Corte = 0.f);
	void AbrirEspaco(float Segundos, float Espera) { EspacoDe = Agora() + Espera; EspacoAte = EspacoDe + Segundos; }
	float Vol[4] = { 0.7f, 1.f, 1.f, 0.7f }; bool bMudo = false, bPausaSom = false;
	double EspacoDe = -9.0, EspacoAte = -9.0; float Espaco = 1.f; // a voz abre espaço na música
	TMap<FString, FFaixa> Faixas; FString Ativa, MusicaEsp, MusicaTrans, Provando; double FimTrans = 0.0; const dk::Cena* CineMusica = nullptr; bool bBatida = false; double FimCena = 0.0;
	struct FEspera { FString Quem; double Quando; }; TArray<FEspera> Emendas; // falas que esperam a anterior acabar
	UPROPERTY() TObjectPtr<USoundSubmix> MesaGeral; UPROPERTY() TObjectPtr<USoundSubmix> MesaEfeitos; UPROPERTY() TObjectPtr<USoundSubmix> MesaVozes; UPROPERTY() TObjectPtr<USoundSubmix> MesaMusica;
	UPROPERTY() TMap<FString, TObjectPtr<USoundSubmix>> Mesas; // uma por música: cada uma é apertada antes de ter o volume mudado
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> Musicos;
	double FrenteDe = -9.0, FrenteAte = -9.0; float Frente = 1.f; // quanto os efeitos recuam para a fala importante de um lutador aparecer
	double FimAbafado = -9.0; float Recuo = 1.f, QuerRecuo = 1.f; // quanto os efeitos recuam para a música da transformação aparecer
	/** sorteio sem repetir: cada volta passa por todas as gravações, em outra ordem, e a primeira nunca é a que acabou de sair */
	struct FSaco { int32 Ultima = -1; TArray<int32> Restam; int32 Tirar(int32 Quantos); };
	FString Fundo; bool bFundoNovo = false; FSaco SacoFundo; // a música desta luta
	TMap<FString, int32> Sons; TMap<FString, FSaco> Sacos;
	TMap<FString, float> Lacos;
	TMap<FString, double> Quando, FimLaco;
	TMap<FString, TMap<FString, FRegra>> Falas;
	TMap<FString, FVoz> Vozes;
	TMap<FString, float> Ganhos; // gravações que não passaram pelo tratamento: quanto sobem ou descem para todos falarem no mesmo volume
	double FimFrase = -9.0; // quando a última frase, de qualquer um, acaba
	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Abertos;
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> Tocando;
	UPROPERTY() TMap<FString, TObjectPtr<UAudioComponent>> Boca;
	/* o estrago: poucas vozes, sempre as mesmas, que se revezam */
	static constexpr int32 MaxEstragos = 9;
	struct FEstragoNoAr { FString Que; float Alto = 0.f; double Inicio = -9.0, Fim = -9.0; };
	struct FEstragoVez { float Alto = 0.f; double Quando = -9.0, Livre = -9.0; FSaco Saco; };
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Estragos; TArray<FEstragoNoAr> NoArEstragos; TMap<FString, FEstragoVez> VezEstragos;
	FVector Ouvido[2] = { FVector::ZeroVector, FVector::ZeroVector }; float Caindo = 0.f, NivelEscombros = 0.f, Chovendo = 0.f, NivelChuva = 0.f;
	/** um laço que toca enquanto Nivel não é quase zero, com o volume dele; começa num ponto sorteado */
	void Laco(const FString& Nome, float Nivel, float Volume);
	float Perto(const FVector& P, float Alcance) const { const double D = FMath::Sqrt(FMath::Min(FVector::DistSquared(P, Ouvido[0]), FVector::DistSquared(P, Ouvido[1]))) / 100; return static_cast<float>(1 / (1 + FMath::Square(D / Alcance))); }
	UPROPERTY() TObjectPtr<UObject> Onde;
};
