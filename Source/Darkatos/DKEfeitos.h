#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKLote.h"
#include "DKEfeitos.generated.h"

class ADKArena;
class ADKDestrocos;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UDKPacotes;
namespace dk { class Partida; enum class Fx; }

/** cor da borda, cor do miolo quente e se é energia preta */
struct FDKPaleta { FVector3f Cor, Quente; bool bPreto = false; explicit FDKPaleta(const FLinearColor& C = FLinearColor::White); };

/* fora da classe: o compilador do Linux não aceita usá-los como valor padrão lá dentro */
struct FDKPontoOp { float G = 0, Freio = 0, Cresce = 0, Alfa = 1, Turb = 0; };
struct FDKFagulhaOp { float Vida = 0, Larg = 0, G = 15, Brilho = 9; };

/** Todos os efeitos da luta, traduzidos de src/efeitos.js, energia.js e fogo.js. Por dentro as contas são em metros, com Z para cima; quem chama de fora usa centímetros. */
UCLASS()
class ADKEfeitos : public AActor
{
	GENERATED_BODY()
public:
	using V3 = FVector3f;
	enum EFilme { Explosao, Estouro, Fogo, Chama, Fumaca, Terra = 6, Nuvem, ChamaNegra, Gasolina }; // os números são os de filme.hlsl; o 5 é a poeira
	struct FFilmeOp { V3 Vel = V3::ZeroVector; float Vida = 1, Tam = 1, Cresce = 1, Sobe = 0, Freio = 0, Gira = 0, Alfa = 1, Brilho = 1, Espera = 0, Estica = 0; FLinearColor Luz = FLinearColor::Black; float Acende = 0; }; // Estica: quantas vezes mais comprido no rumo em que anda (0 = redondo); Luz e Acende: Terra e Nuvem clareadas por baixo
	using FPontoOp = FDKPontoOp; using FFagulhaOp = FDKFagulhaOp;

	ADKEfeitos();
	virtual void BeginPlay() override;
	/** o que as regras da luta pedem */
	void Soltar(dk::Fx Qual, const FVector& Onde, const FVector& Ate, const FLinearColor& Cor, float Tam, float Outro);

	/* peças soltas, em metros */
	void Brilho(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O = FPontoOp());
	void Poeira(const V3& P, const V3& Vel, const FLinearColor& Cor, float Tam, float Vida, const FPontoOp& O = FPontoOp());
	void Filme(EFilme Qual, const V3& P, const FLinearColor& Cor, const FFilmeOp& O);
	void Fagulha(const V3& P, const V3& Vel, const FLinearColor& Cor, const FFagulhaOp& O = FFagulhaOp());
	void Chuva(const V3& P, const FLinearColor& Cor, int32 N, float Forca, const FFagulhaOp& O);
	void Relampago(const V3& A, const V3& B, const FLinearColor& Cor, float Larg = 0.05f, float Dura = 0.12f, float Torto = 0.07f);
	/** raio de tempestade de A até B: a descarga procura o caminho, estoura e pisca no mesmo traçado, com galhos. Acende as nuvens em A e, se B é no chão, queima ali */
	void Raiao(const V3& A, const V3& B, const FLinearColor& Cor, float Larg, float Dura, float Torto = 0.05f);
	/** labareda de chama negra com o pé em Pe, subindo com a velocidade Vel */
	/** bola de fogo negro; N: quantas chamas soltar agora. Parada, elas sobem; voando, ficam para trás */
	void BolaNegra(const V3& P, float R, const V3& Vel, int32 N);
	/** o fogo negro estoura */
	void EstouraNegro(const V3& P, float R);
	void Negra(const V3& Pe, const V3& Vel, float Tam, float Vida, float Brilho = 1.f, float Espera = 0.f);
	void Faiscas(const V3& P, const FLinearColor& Cor, float Raio, int32 N, float Larg);
	/** risco de lâmina; Ang em radianos */
	void Corte(const V3& P, const FLinearColor& Cor, float Ang, float Tam, float Dura);
	/** as pedras soltas somem em Resta segundos */
	void LascasSomem(float Resta) { for (TArray<FLasca>* Q : { &Lascas, &Blocos }) for (FLasca& L : *Q) L.Vida = FMath::Min(L.Vida, Resta); }
	void Onda(const V3& P, const FLinearColor& Cor, float Raio, float Dura);
	/** uma frente da onda sonora de um grito, que sai da boca P no rumo Dir */
	void Voz(const V3& P, const V3& Dir, float Raio, float Dura);
	void Impacto(const V3& P, const FLinearColor& Cor, float Forca);
	void Explodir(const V3& P, FLinearColor Cor, float R);
	/** o tanque de um carro estoura, em camadas: clarão, bola de fogo, a segunda explosão que sobe, estilhaços, vidro, onda de pó e a coluna preta; F = 1 num carro, mais no ônibus */
	/** a bola de fogo de combustível que nasce no chão e sobe; Alto = a altura que a nuvem alcança, em metros */
	void Combustivel(const V3& Pe, float Alto, float Vida, float Espera = 0.f, float Brilho_ = 1.f);
	void ExplodirCarro(const V3& P, float F);
	void Po(const V3& P, float F);
	/** Calor = cor vezes força do que ainda arde nas frestas; zero = pedra fria */
	void Pedra(const V3& P, int32 N, float Esp, float Forca, const V3& Calor = V3::ZeroVector);
	/* destruição do cenário. Cor viva ou preta = lava ou energia, que ilumina o resto; cor apagada = só terra */
	/** coluna que jorra do chão até a altura Alt, por uma boca de raio Raio */
	void Geiser(const V3& P, const FLinearColor& Cor, float Alt, float Raio);
	/** fonte de lava: gotas que sobem em pulsos, esticam, esfriam e respingam no chão */
	void Lava(const V3& P, const FLinearColor& Cor, float Alt, float Raio);
	/** blocos grandes, que quicam e assentam; Ate igual a P = para todo lado */
	void Detritos(const V3& P, const V3& Ate, const FLinearColor& Cor, float Lado, int32 N);
	void Brasas(const V3& P, const FLinearColor& Cor, float Raio, int32 N);
	void Fumaceira(const V3& P, const FLinearColor& Cor, float Raio, float Dura);
	void PoRasteiro(const V3& P, const FLinearColor& Cor, float Raio, float Dura);
	/** altura do chão num ponto (x, y), tudo em metros: quem abre um buraco avisa aqui, e as pedras e gotas caem nele. Vazio = chão plano em zero */
	TFunction<float(float, float)> Piso;
	/** labaredas soltas em volta de um ponto; Vel é o movimento da bola e o fogo fica para trás */
	void Labareda(const V3& P, float Raio, const V3& Vel, int32 N);
	/** o mesmo, em chama de energia de outra cor, sem fumaça */
	void Labareda(const V3& P, float Raio, const V3& Vel, int32 N, const FLinearColor& Cor, bool bFumaca = false);
	/* quem não tem ki mexe com o ar */
	/** o ar de volta é puxado para P, vindo da distância Raio */
	void Sugar(const V3& P, float Raio);
	/** disco de vapor atravessado no caminho Dir, e o estouro que ele dá */
	void Barreira(const V3& P, const V3& Dir, float Raio);
	/* gelo: o Sopro Congelante */
	/** um quadro do sopro, T segundos depois de começar. Quem = de que lutador é, 0 ou 1 */
	void Sopro(int32 Quem, const V3& Boca, const V3& Dir, float T, float Dt, float Amplo = 1.f); // Amplo: quantas vezes mais longe chega
	/** antes de soprar ele puxa o ar */
	void Inspirar(const V3& Boca, const V3& Dir, float Dt);
	/** o sopro pega em alguém: o vapor bate no corpo e abre para os lados */
	void Congelar(const V3& P, const V3& Rumo);
	/** o ar frio que escorre de quem está congelado; F de 0 a 1 */
	void Frio(int32 Quem, const V3& Pes, float Alt, float F, float Dt);
	void QuebrarGelo(const V3& P);
	/** pedaços de gelo de verdade, que quicam e ficam um pouco no chão */
	void Caco(const V3& P, const V3& Vel, float Tam, float Vida);
	/** clarão que apaga sozinho */
	void Pisca(const V3& P, const FLinearColor& Cor, float Forca, float Alcance, float Dura);

	/* peças que valem só para este quadro: quem quer que continuem pede de novo no próximo */
	void Raio(const V3& P, const V3& Dir, float Comp, float Larg, float T, const FLinearColor& Cor, float Sorteio, float Luz = -1.f, bool bSolido = false); // bSolido: coluna cheia, que nasce fina e engrossa logo
	void Tiro(const V3& P, const V3& Dir, float R, float De, float Ate, bool bCometa, const FLinearColor& Cor, float Sorteio);
	void Bola(const V3& P, float R);
	void Bola(const V3& P, float R, const FLinearColor& Cor);
	/** esfera de energia: a bola que ferve, com o miolo claro e a luz dela no que estiver perto */
	void Esfera(const V3& P, float R, const FLinearColor& Cor);
	void Aura(const V3& Pes, float Escala, float T, float Acende, const V3& Puxa, const FLinearColor& Cor, bool bLuz = true); // bLuz: a luz dela fica dentro do corpo e não faz sombra; com o rosto em close, atravessa a pele e a mancha
	/** a coroa do sol em volta do corpo, por trás dele. Eixo: do meio até a cabeça; Acende: 0 apagada, 1 forte; Carga: 0 a 1, os fios se alongam; Puxa: para onde o movimento a leva, em metros */
	void AuraSolar(const V3& Meio, const V3& Eixo, float T, float Acende, float Carga, const V3& Puxa);
	void Ponto(const V3& P, const FLinearColor& Cor, float Tam);
	/** uma fita macia de luz por este quadro. P: 33 pontos, em metros; F: quanto cada um acende; Larg em metros */
	void Fita(const TArray<V3>& P, const TArray<float>& F, const V3& Cor, const V3& Quente, float Larg, float Alfa);
	/** entorta a imagem num anel em volta de P. Forca positiva empurra para fora, negativa puxa para dentro */
	void Entorta(const V3& P, float Raio, float Forca);
	/** o ar vibra em volta de P, translúcido, até a distância Raio; F de 0 a 1. bDentro: a vibração corre para o meio em vez de sair dele */
	void Vibra(const V3& P, float Raio, float F, bool bDentro, const FLinearColor& Cor, float Sorteio);
	/** pedrinhas que tremem no chão, sobem e ficam pairando enquanto alguém pedir. Quem = de que lutador são, 0 ou 1 */
	/** as pedras em volta de quem pesa no chão sobem e pairam. O campo anda com ele: a que fica para trás cai, e andando depressa não nascem novas */
	void Levitar(int32 Quem, const V3& Pes, float F, float Dt);
	void Luz(const V3& P, const FVector3f& Cor, float Forca, float Alcance);

	/** os tiros que estão voando; Dt: quanto a luta andou */
	void Tiros(const dk::Partida& P, float Dt);
	/** anda no tempo e manda tudo para a tela; por último no quadro */
	void Atualizar(float Dt);
	void Limpar();
	/** põe um de cada na tela, atrás do aviso de preparo, para nada engasgar na primeira explosão */
	void Aquecer(const FVector& Olho, const FVector& Frente);
	float Clarao = 0.f; // brilho branco na tela inteira
	FVector Olho = FVector::ZeroVector; // a câmera deste quadro, em centímetros; DKModo avisa antes de Atualizar
	UPROPERTY() TObjectPtr<ADKArena> Arena;
	UPROPERTY() TObjectPtr<class ADKFogo> FogoMario; // o do Mario, desenhado como em anime
	UPROPERTY() TObjectPtr<ADKDestrocos> Destrocos; // o que racha de verdade na Praça Sete
	/** poeira e fumaça que ficarem entre estes dois pontos, em metros, somem: assim o lutador nunca fica tampado. Pedir a cada quadro */
	void Livrar(const V3& De, const V3& Ate, float Fica = 0.f) { Livres.Add({ De, Ate, Fica }); } /** Fica: quanto da nuvem sobra na frente dele */
	/** a regra das cenas, só nos quadros em que uma lasca no ar tamparia o lutador; nula: aparecem todas. DKModo avisa antes de Atualizar */
	const struct FDKVisao* Visao = nullptr;
	int32 Vivos() const { return Pontos.Num() + Filmes.Num() + Fagulhas.Num(); }
	float Chao(const V3& P) const { return Piso ? Piso(P.X, P.Y) : 0.f; }
private:
	bool bPedraDaPraca = false; void VestirPedras(); // na praça as lascas são de concreto, asfalto e tijolo
	struct FLivra { V3 De, Ate; float Fica; }; TArray<FLivra, TInlineAllocator<4>> Livres; TArray<FDKFio> Fitas;
	/** quanto sobra de uma nuvem de largura Tam em P: 0 na frente do lutador, 1 fora do caminho ou atrás dele */
	float Sobra(const V3& P, float Tam) const;
	struct FPonto { V3 P, Vel, Cor; float Vida, Max, Tam, G, Freio, Cresce, Alfa, Sorteio; FDKPeca::ETipo Tipo; float Turb; };
	struct FFilme { V3 P, Vel, Cor, Quente; float Vida, Max, Espera, Tam, Cresce, Sobe, Freio, Giro, Gira, Alfa, Brilho, Fase, Vira, Estica; int32 Tipo; bool bFixo; };
	/** um destroço em chamas: voa, deixa um rastro de fogo e fumaça e continua ardendo onde cai */
	struct FRojao { V3 P, Vel; float R, Vida, Fogo = 0, Fumo = 0; bool bNoChao = false; }; TArray<FRojao> Rojoes; void AndaRojoes(float Dt);
	struct FFagulha { V3 P, Vel, Cor, Quente; float Vida, Max, Larg, G, Brilho; };
	struct FFio { TArray<V3> Pt; TArray<float> F; V3 A, B; FDKPaleta Cor; float Larg, Dura, Torto, T = 0, Muda = 0, Pisca = 1; bool bGrande = false, bCaiu = false; TArray<V3> Veu; float Golpe[3] = {}; }; // bGrande: raio de tempestade; Golpe: a hora de cada piscada
	struct FOnda { V3 P, Cor; float R, Dura, T = 0, Sorteio; bool bBranca; bool bPuxa = false; bool bVoz = false; V3 Vai = V3::ZeroVector; }; // bPuxa: fecha em vez de abrir e só entorta a imagem; bVoz: as cristas de um grito, que correm no rumo Vai (metros até o fim)
	struct FCorte { V3 P, Cor; float Ang, Tam, Dura, T = 0; bool bPreto; };
	struct FLasca { V3 P = V3(0, 0, -99), Vel = V3::ZeroVector, F = V3::OneVector; FRotator3f A = FRotator3f::ZeroRotator, R = FRotator3f::ZeroRotator; V3 Calor = V3::ZeroVector; float E = 0, Vida = 0; bool bRastro = false; float Paira = -9, Alto = 0, Espera = 0, Idade = 0; int32 Quem = 0; bool bNaTela = false; }; // bNaTela: a placa de vídeo ainda a desenha; Paira > 0: levita até a altura Alto, depois de tremer Espera segundos no chão
	struct FLuz { V3 P, Cor; float Forca, Alcance, Dura, T = 0; };
	/** chão congelado (Ferramentas/materiais/geada_chao.hlsl): cresce enquanto alguém pedir, espera e derrete, deixando a terra molhada. 0 e 1 = cone do sopro de cada lutador, 2 e 3 = em volta de quem congelou */
	struct FGeada { V3 Boca = V3::ZeroVector, Rumo = V3(1, 0, 0); float Raio = 0, Avanca = 0, Cobre = 0, Molha = 0, Parada = 0; bool bPediu = false; };
	void Gear(int32 Qual, const V3& Boca, const V3& Rumo, float Raio, float Avanca);
	void AndaGeada(float Dt);
	/** efeito que continua soltando peças sozinho; A e B são os dois números do pedido */
	struct FFonte { dk::Fx Qual; V3 P; FLinearColor Cor; float A, B, Dura, T = 0; float Sobra[5] = {}; };
	void PoeFonte(dk::Fx Qual, const V3& P, const FLinearColor& Cor, float A, float B, float Dura);
	void AndaFontes(float Dt);
	void Fumo(const FFonte& F);
	void Brasa(const FFonte& F);
	void Dados(const FLasca& D, TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Onde, int32 i);
	void AndaLascas(TArray<FLasca>& Quais, TArray<TObjectPtr<UInstancedStaticMeshComponent>>& Onde, bool& bTinha, float Dt);
	void Clareia(float Dt);
	void PoeiraNoAr(TArray<FDKPeca>& L) const;
	V3 Deriva = V3::ZeroVector; // quanto o vento já levou a poeira solta no ar
	void AndaRaiao(FFio& X, float Dt, TArray<FDKFio>& Saem);
	struct FQueda { V3 P; FLinearColor Cor; float G; }; // onde um raio bateu neste quadro e com que força
	void Queimar(const FQueda& Q);
	TArray<FQueda> Quedas;
	float Luzeiro = 0.f; V3 OndeLuzeiro = V3::ZeroVector; // o raio mais forte deste quadro, para as nuvens
	TArray<FPonto> Pontos; TArray<FFilme> Filmes; TArray<FFagulha> Fagulhas; TArray<FFio> Fios; TArray<FOnda> Ondas; TArray<FCorte> Cortes; TArray<FLuz> Rapidas, Fixas;
	TArray<FLasca> Lascas, Blocos, Cacos; int32 VezLasca = 0, VezBloco = 0, VezCaco = 0; bool bHaLascas = false, bHaBlocos = false, bHaCacos = false; FGeada Geadas[4]; TArray<FFonte> Fontes;
	TArray<FDKPeca> Raios, Tortos, Auras, Solares, Bolas, Agora, Dobras, Ares;
	float ForcaLevita[2] = {}, SobraLevita[2] = {}; V3 PesLevita[2] = { V3::ZeroVector, V3::ZeroVector }; // PesLevita: onde ele estava no quadro passado
	float Relogio = 0.f;
	enum ELote { LSombra, LFilme, LAura, LSolar, LBola, LRaio, LLuz, LTortoRaio, LTortoOnda, LAr, LTortoAr, NLotes };
	UPROPERTY() TArray<TObjectPtr<UDKLote>> Lotes;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lampadas;
	float TQuadro = 0.f, ClaraoDepois = 0.f; bool bQuadro = false; FVector OndeQuadro = FVector::ZeroVector; // o quadro de tinta aparece primeiro e o clarão branco espera ele acabar, senão um esconde o outro
	UPROPERTY() TObjectPtr<UDKPacotes> Pacotes; // os efeitos prontos da Fab, se estiverem no disco
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rochas;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Grandes;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Gelos;
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> ChaoGelado;
	static constexpr int32 MaxPontos = 4000, MaxFilmes = 420, MaxFagulhas = 2400, MaxLascas = 780, MaxBlocos = 120, MaxCacos = 210, MaxFontes = 24;
};
