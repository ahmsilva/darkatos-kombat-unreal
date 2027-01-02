#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DKMaos.h"
#include "DKFisica.h"
#include "DKGuarda.h"
#include "DKMovimento.h"
#include "DKTombo.h"
#include "DKLutador.generated.h"

class ADKEfeitos; class ADKEstruturas;
class UAnimSequence;
class UDKCapa;
class UDKRastro;
class UDKSom;
class UMaterialInstanceDynamic;
class USkeletalMeshComponent;
class UStaticMeshComponent;
namespace dk { class Lutador; class Cena; struct Corpo; struct Ficha; }

/** O corpo de um lutador na tela. Não decide nada: lê o que as regras (Regras/Lutador.cpp) calcularam e mostra. */
UCLASS()
class ADKLutador : public AActor
{
	GENERATED_BODY()
public:
	ADKLutador();
	/** carrega modelo, animações e cores do personagem; o chefão da torre é a sombra de outro */
	void Vestir(const dk::Ficha& Qual);
	bool EspadaFora() const { return bFora; }
	/** Dt: tempo do quadro; DtLuta: quanto a luta andou (zero na pausa do impacto); Entre: quanto falta para o próximo passo das regras */
	void Mostrar(float Dt, float DtLuta, float Entre);
	void Reiniciar();
	/** o mostruário do Treino: parado no chão, o corpo mostra uma das animações de FDKAcervo::Mostruario(). -1 desliga */
	void Amostrar(int32 Qual) { Amostra = Qual; TAmostra = 0.f; }
	int32 QualAmostra() const { return Amostra; }
	/** atualiza materiais que mudam com a qualidade gráfica (ex.: cabelo leve em PCs fracos) */
	void AtualizarQualidade();
	/** depois de os dois se mostrarem: se este está agarrando V, prende o corpo dele na mão, pendurado, com peso, e leva os braços dos dois ao lugar. Dt: tempo do quadro; DtLuta: quanto a luta andou */
	void Pegar(ADKLutador& V, float Dt, float DtLuta);
	/** depois de Pegar: na hora em que o golpe de mão limpa bate, o quadril entra e o punho, o pé, o joelho ou a testa chegam de fato ao corpo de V, e ficam nele enquanto a imagem segura o impacto */
	void Encostar(ADKLutador& V);
	/** quem apanha: a pancada empurra o corpo no ponto em que pegou, e a cabeça, o tronco e os braços reagem com o peso que têm (DKFisica) */
	void Sacode(FDKPose& P, float DtLuta, bool bReagiu, bool bGuardou);
	/** a reação que faz par com o golpe que o arremessou (sequências par_... de movimentos.json); vazio: a de sempre */
	FString QualPar() const;
	void Girar(ADKLutador& V, float t);
	void MataLeao(ADKLutador& V, const dk::Cena& C);
	/** onde as regras acham mãos, olhos e espada */
	dk::Corpo* Corpo();
	FVector Osso(FName Nome) const;
	FVector Olho(int32 Lado) const; FVector3f BocaMundo() const;
	/** para onde o rosto aponta */
	FVector Rosto() const;
	/** um ponto da lâmina; Longe em centímetros a partir do meio do cabo */
	FVector Lamina(float Longe) const;
	static constexpr float PontaDaLamina = 85.5f, BaseDaLamina = 23.5f;

	dk::Lutador* L = nullptr;
	UPROPERTY() TObjectPtr<ADKEfeitos> Efeitos;
	UPROPERTY() TObjectPtr<UDKSom> Som;
	UPROPERTY() TObjectPtr<ADKEstruturas> Estruturas;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Malha;
	int32 AnimsFaltando = 0; // para o teste automático

private:
	/** escolhe o movimento do estado de agora e entrega a pose pronta ao esqueleto */
	void Pose(float DtLuta);
	/** escolhe a forma de cada mão e balança os pulsos no voo; não faz nada em quem não tem ossos nos dedos */
	/** o Dedos e o Raff: parados, no chão ou no ar, ficam na pose imponente deles, esteja o rival perto ou longe */
	bool Impoe() const;
	void Maos(float DtLuta, FDKPose* P);
	/** quanto a mão livre de quem agarra está enterrada na barriga do rival, de 0 a 1 */
	float SocoPreso() const;
	/** altura do chão no espaço do modelo: o que está debaixo dele, seja o fundo de uma cratera, a terra ou o alto de uma pedra. Nunca acima dos pés, senão as pernas dobram para caber */
	float Piso() const;
	void Risada(FDKPose& P, float t, float Dura);
	/** energia: raio, laser, aura, bola, sopro e poeira do arremesso */
	void Energia(float Dt, float DtLuta);
	/** o que se vê em volta de quem não tem ki: campo magnético no chão, ar suprimido no voo. F de 0 a 1 */
	void Campo(const FVector3f& Pes, float F, float DtLuta);
	void OndaDaPalma(float DtLuta);
	/** a onda sonora que sai do pescoço quebrado: o ar entorta em cascas que correm para fora. Ha: há quantos segundos foi */
	void OndaDoEstalo(const FVector3f& Meio, float Ha);
	void Raio(float DtLuta);
	void MaosProprias();
	void Chidori(float DtLuta); float ForcaChidori = 0.f;
	/** visão de calor: dois feixes finos que se encontram em Fim, em metros */
	void FeixeDosOlhos(const FVector3f& Fim, float Comp, float Larg, float Tempo);
	/** o rosto esquenta em volta dos olhos enquanto ele junta e solta a visão de calor, e esfria depois */
	void CalorDosOlhos(float DtLuta);
	/** transformação: os olhos se fecham, sangram e abrem mudados, e a tempestade gira em volta do corpo; depois, o vapor do cansaço */
	void Tempestade(const FVector3f& Pes, float DtLuta);
	/** as chamas do Mario: a espada em brasa, os olhos acesos, a barra da capa ardendo e o fogo que sobe em volta quando ele junta ki ou luta no limite */
	void Chamas(const FVector3f& Pes, float DtLuta);
	float Chama = 0.f, TFuria = 9.f; bool bFuriaVista = false; // Chama: de 0 (aço frio) a 2 (o Ultimate); TFuria: há quanto tempo o coração incendiou
	/** o Roveda: os olhos acendem de capacete e o campo entorta o ar quando o ferro responde */
	void Magnetismo(const FVector3f& Pes, float DtLuta);
	/** as vinte placas do capacete dele (Fonte/Arena/SM_Capacete_Roveda_*.glb), cada uma já no lugar certo do corpo em repouso: sobem do chão, rodeiam a cabeça e se encaixam duas a duas; sem a transformação, se soltam e caem */
	void Capacete(float DtLuta);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Placas;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCapacete;
	FTransform DaCabeca = FTransform::Identity; float TSemCapacete = 9.f; bool bPlacas = false, bSemCabelo = false; // DaCabeca: do corpo em repouso para o osso da cabeça; bSemCabelo: o casco fechou, e o cabelo sai de dentro dele
	/** a transformação do Dedos: o calor junta nos olhos, as pedras sobem, e depois o ar pesa em volta dele o tempo todo */
	void Majestade(const FVector3f& Pes, float DtLuta);
	/** a transformação do Soberano enquanto o tempo está parado: o ar da raiva, a força do sol entrando nele e o fogo da volta */
	void Ascensao(const FVector3f& Pes, float DtLuta);
	/** a aura solar do Soberano: acende na transformação, some 2 s depois do pouso e só volta em outra transformação */
	void AuraDoSol(float DtLuta);
	/** a energia que sai do sol: fitas de luz que vêm de lá, entram pelo peito, dão a volta no corpo e sobem, virando a aura. Devolve a força delas, de 0 a 1 */
	float ForcaDoSol(const FVector3f& Peito, const FVector3f& Sol);
	/** o sol queima a roupa preta e mostra a do Soberano por baixo: enquanto dura, os dois corpos ficam no mesmo lugar e dividem a máscara (materiais/queima.hlsl). Fora da transformação, desfaz */
	void QueimarTraje(bool bQueima);
	/** quanto do traje já queimou, de 0 a 1 */
	float SolNoTraje() const;
	/** um ponto qualquer dentro do corpo, em metros */
	FVector3f PontoDoCorpo() const;
	/** o feixe colossal: sai fino dos dois olhos e vira uma coluna de força, com o ar dobrado, ondas de choque e o chão varrido embaixo */
	void FeixeSoberano(const FVector3f& Meio, const FVector3f& Fim, float Grosso, float Tempo, float DtLuta);
	/** veste o modelo de outro corpo sem mudar de lutador: a pose, as molas e a luta seguem de onde estavam */
	void VestirCorpo(const FString& Nome);
	/** as formas do rosto (13_rosto.py), os olhos e as rugas; só em quem tem o rosto novo */
	void Expressao(float Dt, float Fala);
	/** gelo ou sombra por cima do corpo; o cabelo de fitas (cabelo.py) fica de fora e se cobre no próprio material */
	void Cobrir(UMaterialInterface* M);
	/** vira o Soberano, com a capa dele, ou volta ao corpo de sempre */
	void Trocar(bool bSoberano);
	/** vira o Raff Lendário, com o rosto, os olhos e o cabelo dele, ou volta ao corpo de sempre */
	void TrocarLenda(bool bVira);
	/** a transformação do Raff: a energia que vaza, o grito, a coluna de luz e os olhos; depois, a força verde que nunca se acalma em volta dele */
	void Furor(const FVector3f& Pes, float DtLuta);
	/** a luz e os raios que saem da boca dele no grito */
	void Berro(float t, float DtLuta, const FVector3f& Tom);
	/** a capa certa para quem ele é agora: a da sombra do chefão, a do Soberano ou a de sempre */
	UMaterialInterface* PanoDaCapa() const;
	/** o quanto a capa cresce e para onde o vento dela sopra */
	void SoprarCapa();
	float CalorDaCena() const;
	/** o fogo negro no corpo de quem foi visto pelo olho vermelho */
	void Queimando(float DtLuta);
	/** o bloco de gelo sobe em volta de quem congelou e a geada cobre a pele, a capa e a espada; solto, ela derrete aos poucos */
	void Gelar(float DtLuta);
	/** no Ultimate do Dedos: o corpo vira carvão e se desfaz de fora para dentro. Quanto: de 0 (inteiro, com a roupa dele) a 1 */
	void Desfazer(float Quanto);
	void Carbonizar(float DtLuta); float CarvaoVisto = 0.f, Brasa = 1.f;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCinza;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Vestia; // o que cada parte vestia antes de virar carvão
	void UsarEspada(float DtLuta);
	float HoraDaGuarda() const;
	/** há quantos segundos ele está entrando na luta (Partida::encenar); negativo: não é hora disso */
	float Entrada() const;
	static float Chamando(float Te);
	FVector BocaDoRaio() const;
	void Pouso(float DtLuta);
	/** voando ou correndo depressa rente ao chão, o ar que ele empurra abre a poeira para os dois lados */
	void Rasante(const FVector3f& Pes, float DtLuta);
	FVector3f RasoAntes = FVector3f::ZeroVector; // onde ele estava no quadro passado: a poeira nasce no caminho inteiro, não aos montes
	UAnimSequence* Anim(const FString& Nome);

	UPROPERTY() TObjectPtr<UDKCapa> Capa;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Espada;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bainha;
	UPROPERTY() TObjectPtr<UDKRastro> Rastro;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatAco;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatPele; // só em quem solta raio pelos olhos
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatOlho; // só em quem se transforma
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatRaff; // roupa do Raff (M_Raff)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatLenda; // o corpo dele transformado (M_Lendario); nulo fora da forma
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatMario; // pele e uniforme do Mario (M_Mario) ou do Roveda (M_Roveda), que têm o rosto e a roupa num material só
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCapaMario; // a capa dele (M_Capa_Mario ou M_Capa_Roveda)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatEspada; // a espada dele, com o fogo pintado na lâmina (M_Espada_Mario)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatMarcao; // pele/rosto do Marcão (M_Marcao)
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsLee; // rosto (sempre o primeiro), mãos e cabelo do Marcão do Mal
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatsMarcaoV2; // 16 materiais PBR do novo SK_Marcao_Final (GateLevel 0..2)
	UPROPERTY() TObjectPtr<UAnimSequence> AnimVitoriaMarcao; // AS_Intro_Confident (polegar no peito) do novo SK_Marcao_Final
	UPROPERTY() TObjectPtr<UAnimSequence> AnimChuteGiratorioMarcao; // AS_UniMate_KonohaSenpu (60 FPS UniMate + Blender 4.5 + ARKit Lip-Sync)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatSoberano; // corpo do Soberano (M_Soberano) quando bForma está ativa
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gelo;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatGelo;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatGeada;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCapaGeada;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatManto; // a capa do Soberano; nulo em quem não vira um
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> MalhaBaixo; // a roupa do Soberano por baixo da preta, só na transformação
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatBaixo;
	bool bQueimando = false;
	UPROPERTY() TObjectPtr<USkeletalMesh> OutroCorpo; // já carregado, para a troca não travar a imagem
	UPROPERTY() TObjectPtr<USkeletalMesh> CorpoPortao6;
	UPROPERTY() TObjectPtr<USkeletalMesh> CorpoPortao8;
	UPROPERTY() TMap<FString, TObjectPtr<UAnimSequence>> Anims;
	TSharedPtr<dk::Corpo> Pontos;
	FString Pasta;
	FVector3f Puxa = FVector3f::ZeroVector, Antes = FVector3f::ZeroVector; // o movimento puxa as chamas da aura para trás, em metros
	FVector3f VentoAgora = FVector3f(0.85f, 0.32f, 0.12f); float VentoForca = 0.25f; // vento e turbulência das roupas (M_Boris e M_Raff)
	float DanoVisual = 0.f, QueimadoVisual = 0.f, CorteVisual = 0.f; // quanto a capa já se gastou na luta (0..1)
	float BocaAgora = 0.f, RaivaAgora = 0.f, DorAgora = 0.f; // lip-sync sincronizado com a fala + expressões faciais (0..1)
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatGlobo; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatBoca; UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatCabelo; // o globo do olho e a boca por dentro, no rosto novo
	bool bRosto = false, bRostoARKit = false, bRostoAtivo = false, bPiscaPar = false; float Rosto8[8] = {}, RostoEnviado[8] = {}, FechaDAgora = 0.f, FechaEAgora = 0.f, FechaDEnviado = 0.f, FechaEEnviado = 0.f, TPisca = 9.f, EsperaPisca = 2.f, TMira = 0.f, TRosto = 0.f; FVector2f Mira = FVector2f::ZeroVector, MiraSolta = FVector2f::ZeroVector; // Rosto8: quanto há agora de cada forma, na ordem de FORMAS; bPiscaPar: tem PiscaD/PiscaE independentes (Boris)
	int32 ReacaoDanoVista = 0; double VidaVista = 1000.0; // detecta impactos e perda de vida para queimaduras/cortes
	double T = 0.0, Entre = 1.0, Queda = 0.0, Voou = 0.0, YAntes = 0.0;
	float SolAgora = 0.f, TSol = 9.f; // quanto a aura solar está acesa e há quanto tempo ele pousou da transformação
	int32 PuloVisto = 0; float Inclina = 0.f, AuraAgora = 0.f, TPouso = 9.f, TPassoSom = 0.25f, Relogio = 0.f;
	float Escala = 1.f, TParado = 0.f, TFora = 0.f, Carga = 0.f, Tremeu = 0.f;
	int32 ReacaoVista = 0, GuardaVista = 0, SocoVisto = 0;
	bool bFora = false, bRisca = false, bOssoOlhos = false, bOssoOlhosFAC = false; // bOssoOlhos / bOssoOlhosFAC: o modelo tem ossos dedicados para cada olho
	bool bLenda = false; // está com o corpo do Raff Lendário
	bool bForma = false; int32 PortaoVisto = 0; float PortaoSuave = 0.f, Altivo = 0.f; // bForma: está com o corpo do Soberano; PortaoVisto: 0=Base, 1=6º Portão, 2=8º Portão; Altivo: quanto da pose imponente ele mostra, de 0 a 1
	bool bGiraEspada = false; float Gume = 0.f, GumeVai = 0.f, SemRisco = 9.f; FVector PontaEra = FVector::ZeroVector; // Gume: quanto a espada rola na mão, além da meia volta de FDKGuarda::Punho, para o gume ir na frente no corte; bGiraEspada: a Roda de Fogo: a espada gira solta do pulso
	float FogoVisto = 0.f; // quanto faltava das chamas negras no quadro passado
	float PoderOlho = 0.f, Sangue = 0.f; // dos olhos da transformação: 0 apagado, 1 aceso, mais que isso no clarão; Sangue: quanto já escorreu
	FVector LugarOlho[2]; // direito e esquerdo, a partir do osso da cabeça, com o modelo em repouso
	float Gelado = 0.f; bool bGeada = false; // quanto a geada cobre o corpo, de 0 a 1; bGeada: os materiais dela estão vestidos
	float Calor = 0.f; // da visão de calor no rosto: 0 frio, perto de 1 carregada, mais que isso soltando
	FQuat CaboReto = FQuat::Identity; // a espada na mão em repouso: quanto mais ela deita, mais os dedos se arrumam no cabo
	FDKMaoViva Dedos[2]; float Aperto[2] = {}; // direita e esquerda; Aperto: força que treme
	FDKGuarda Guarda; FDKGuarda::EModo ModoGuarda = FDKGuarda::Nada; float TModo = 0.f, SacaDe = 11.5f, TVence = 0.f; bool bGuardaNova = true, bBainhaGira = false; float Pende = 1.f; /* quanto a bainha do Mario pende do cinto, de 0 a 1 */ // a katana indo e vindo da bainha; TVence: há quanto tempo ele está de pé na pose de vitória
	FDKTombo Tombo; // o corpo solto de quem voa e de quem cai
	FDKFisica Fisica; FVector VelVista = FVector::ZeroVector; int32 CascaVista = 0;
	// golpe em par: Par é a sequência de quem apanha e bParE a espelha; Aperta: quanto ela já andou com a imagem parada; Colado: onde ele estava na batida, de onde só sai aos poucos, junto do punho
	FString Par; bool bParE = false, bParAr = false, bCola = false; float Aperta = 0.f, ParGira = 0.f; FVector Colado = FVector::ZeroVector;
	FDKMovimento Mov; FQuat GiroCabeca = FQuat::Identity;
	float TDor = 9.f, TGuarda = 9.f, TMao = 9.f, TiroVisto = 9.f, PousoVisto = 9.f, TMortal = 9.f, LadoMortal = 1.f, TFogo = 0.f, TChega = 0.f, DorForca = 1.f, DorGira = 0.f, AltGuarda = 0.f, Descansa = 0.f; FString Dor = TEXT("dor_corpo"), Captura, Morte; bool bMorteE = false; /* Morte: a pose de mortos.json em que ele ficou; bMorteE: espelhada */ float PousoForca = 1.f; bool bCostas = false; // Captura: a de reacoes.json que toca nesta dor
	bool bDorE = false, bMaoVista = false, bPousoForte = false;
	const void* GolpeVisto = nullptr;
	// agarrado: quanto o corpo saiu do lugar das regras para ficar na mão do outro, em centímetros; Massa: o peso que pende da mão, a partir de quem segura
	FVector Desvio = FVector::ZeroVector, Massa = FVector::ZeroVector, MassaVel = FVector::ZeroVector, MaoAntes = FVector::ZeroVector; float Prende = 0.f, PrendeMao = 0.f, NoPiso = 0.f; bool bPego = false, bLevou = false;
	float TSolta = 9.f; bool bAgarrava = false; // há quanto tempo largou o rival
	int32 Amostra = -1; float TAmostra = 0.f; bool bAmostra = false; // bAmostra: ela está na tela agora
	FString Erguer = TEXT("Levanta"); // com que captura ele se levanta desta vez
	float TErgue = 9.f; // há quanto tempo começou a se levantar apoiado no joelho; a captura termina já com o lutador livre
	float TFreia = 9.f, VelPico = 0.f, FreiaForca = 0.f; FVector2D RumoFreia = FVector2D(0, 1); FString Freada, Pousada = TEXT("Aterrissa"); /* Pousada: a captura deste pouso, conforme para onde ele vinha */ // parou de correr: a passada que trava. VelPico: a maior velocidade de há pouco
};
