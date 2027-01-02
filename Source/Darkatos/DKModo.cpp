#include "DKModo.h"
#include "DKArena.h"
#include "DKArvores.h"
#include "DKCamera.h"
#include "DKCena.h"
#include "DKChuva.h"
#include "DKFogo.h"
#include "DKMetal.h"
#include "Camera/PlayerCameraManager.h"
#include "DKEfeitos.h"
#include "DKEntrada.h"
#include "DKJanela.h"
#include "DKLutador.h"
#include "DKMedir.h"
#include "DKPalco.h"
#include "DKPedras.h"
#include "DKDestrocos.h"
#include "DKEstruturas.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKRuina.h"
#include "DKSom.h"
#include "DKVisao.h"
#include "DKEnsaio.h"
#include "DKTelas.h"
#include "DKTeste.h"
#include "AssetCompilingManager.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SViewport.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Widgets/SLeafWidget.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "UnrealEngine.h"

namespace
{
	/** a folha inteira da janela: menus, placar e legendas */
	class SDKFolha : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SDKFolha) {} SLATE_END_ARGS()
		void Construct(const FArguments&, TWeakPtr<FDKTelas> T) { Telas = T; SetVisibility(EVisibility::HitTestInvisible); ForceVolatile(true); }
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(16, 9); }
		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& G, const FSlateRect&, FSlateWindowElementList& L, int32 Camada, const FWidgetStyle&, bool) const override
		{
			const TSharedPtr<FDKTelas> T = Telas.Pin(); if (!T || G.GetLocalSize().Y < 1) return Camada; FDKPincel P(G, L, Camada); T->Desenha(P); return P.Camada + 1;
		}
	private:
		TWeakPtr<FDKTelas> Telas;
	};

	/** o que a luta pede vai para os sons, os efeitos e o placar */
	struct FLiga : dk::Saida
	{
		explicit FLiga(ADKModo* M) : Modo(M) {}
		ADKModo* Modo;
		virtual void tocar(const char* N) override { Modo->Som->Tocar(UTF8_TO_TCHAR(N)); }
		virtual void quebra(const char* Que, double Forca, const dk::V& P) override { Modo->Som->Quebra(UTF8_TO_TCHAR(Que), static_cast<float>(Forca), DK::Lugar(P)); }
		virtual void fala(int Quem, const char* Evento) override { if (!Modo->Luta || Modo->Luta->mudo(Quem)) return; const dk::Lutador& L = *Modo->Luta->l[Quem]; Modo->Som->Falar(DK::Texto(L.cfg.id), DK::Texto(L.alvo->cfg.id), UTF8_TO_TCHAR(Evento)); }
		virtual void narrador(const std::string& E) override { Modo->Som->Narrar(DK::Texto(E)); }
		virtual double duracaoNarrador(const std::string& E) override { return Modo->Som->DuracaoNarrador(DK::Texto(E)); }
		/* cenas */
		static FVector3f M3(const dk::V& P) { return FVector3f(DK::Dir(P)); }
		virtual double duracaoFala(int Quem, const char* Evento) override { const dk::Lutador& L = *Modo->Luta->l[Quem]; return Modo->Som->DuracaoFala(DK::Texto(L.cfg.id), DK::Texto(L.alvo->cfg.id), UTF8_TO_TCHAR(Evento)); }
		virtual double duracaoExata(int Quem, const char* Evento) override { return Modo->Som->DuracaoExata(DK::Texto(Modo->Luta->l[Quem]->cfg.id), UTF8_TO_TCHAR(Evento)); }
		virtual void falaExata(int Quem, const char* Evento) override { Modo->Som->FalarExata(DK::Texto(Modo->Luta->l[Quem]->cfg.id), UTF8_TO_TCHAR(Evento)); }
		virtual double restaFala(int Quem) override { return Modo->Som->RestaFala(DK::Texto(Modo->Luta->l[Quem]->cfg.id)); }
		virtual void calar() override { Modo->Som->CalarVozes(); }
		virtual void calarUm(int Quem) override { if (Modo->Luta) Modo->Som->CalarUm(DK::Texto(Modo->Luta->l[Quem]->cfg.id)); }
		virtual void abafar(double S) override { Modo->Som->Abafar(S); }
		virtual void brilho(const dk::V& P, const dk::V& Vel, const std::string& Cor, double Tam, double Vida) override { Modo->Efeitos->Brilho(M3(P), M3(Vel), DK::Cor(Cor), Tam, Vida); }
		virtual void poeira(const dk::V& P, const dk::V& Vel, const char* Cor, double Tam, double Vida, double Cresce, double Alfa) override { ADKEfeitos::FPontoOp O; O.Cresce = Cresce; O.Alfa = Alfa; Modo->Efeitos->Poeira(M3(P), M3(Vel), DK::Cor(Cor), Tam, Vida, O); }
		virtual void relampago(const dk::V& A, const dk::V& B, const std::string& Cor, double Larg, double Dura, double Torto) override { Modo->Efeitos->Relampago(M3(A), M3(B), DK::Cor(Cor), Larg, Dura, Torto); }
		virtual void corte(const dk::V& P, const std::string& Cor, double Ang, double Tam, double Dura) override { Modo->Efeitos->Corte(M3(P), DK::Cor(Cor), Ang, Tam, Dura); }
		virtual void marcar(const dk::V& P, double Raio, const char* Cor) override { Modo->Arena->Marcar(DK::Lugar(P), Raio, DK::Cor(Cor)); }
		virtual void lascas(const dk::V& P, int N, double Esp, double Forca) override { Modo->Efeitos->Pedra(M3(P), N, Esp, Forca); }
		virtual void lascasSomem(double Resta) override { Modo->Efeitos->LascasSomem(Resta); }
		virtual void aviso(int Quem, const std::string& T) override { if (Modo->Telas) Modo->Telas->Placar.Avisar(Quem, DK::Texto(T)); }
		virtual void letreiro(const std::string& T, double S) override { if (Modo->Telas) Modo->Telas->Placar.Anunciar(DK::Texto(T), S); }
		virtual void efeito(dk::Fx F, const dk::V& Onde, const dk::V& Ate, const std::string& Cor, double Tam, double Outro) override { Modo->Efeitos->Soltar(F, DK::Lugar(Onde), DK::Lugar(Ate), DK::Cor(Cor), Tam, Outro); }
	};
}

ADKModo::ADKModo()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDClass = nullptr; // o placar é desenhado pela folha das telas, que vale para a janela inteira
	DefaultPawnClass = nullptr;
}

void ADKModo::StartPlay()
{
	Super::StartPlay(); // depois disto, quem nasce já recebe BeginPlay na hora
	if (!DK::Dados()) return;
	AcertarTela(); DKQualidade::Iniciar();
	/* só o que a tela de carregamento precisa: ela aparece no primeiro quadro, já com a música, e o resto vem atrás dela (Carregar) */
	Som = NewObject<UDKSom>(this); Som->Preparar(this); Entrada = MakeShared<FDKEntrada>(); Entrada->bSoTeste = FDKAjustes::Teste(); Entrada->Ouvir(); Telas = MakeShared<FDKTelas>(this); Som->Volumes(Telas->Aj.Vol);
	ListarCarga(); ListarObras(); bCarregando = bAbertura = true; Telas->Carga.Abrir(true);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->SetForceDisableSplitscreen(true); V->AddViewportWidgetContent(SAssignNew(Telas->Folha, SDKFolha, Telas.ToWeakPtr()), 10); V->bDisableWorldRendering = true; }
}

/** o que trazer do disco antes de jogar, para nada engasgar no meio da luta: primeiro a arena e os materiais, depois a pasta de cada lutador */
void ADKModo::ListarCarga()
{
	TSet<FName> Ja; auto Lista = [&Ja](const FString& Pasta, TFunctionRef<void(FName)> Poe)
	{
		auto Um = [&](FName N) { bool bTinha = false; Ja.Add(N, &bTinha); if (!bTinha) Poe(N); };
		TArray<FString> Arquivos; FPackageName::FindPackagesInDirectory(Arquivos, FPackageName::LongPackageNameToFilename(Pasta));
		for (const FString& A : Arquivos) if (FPaths::GetExtension(A, true) != FPackageName::GetMapPackageExtension()) Um(FName(*FPackageName::FilenameToLongPackageName(A)));
		TArray<FAssetData> Achados; if (FAssetRegistryModule* R = FModuleManager::LoadModulePtr<FAssetRegistryModule>(TEXT("AssetRegistry"))) R->Get().GetAssetsByPath(FName(*Pasta), Achados, true); // no jogo empacotado os arquivos não ficam soltos na pasta: quem sabe deles é o registro
		for (const FAssetData& A : Achados) if (!(A.PackageFlags & PKG_ContainsMap)) Um(A.PackageName);
	};
	for (const TCHAR* P : { TEXT("/Game/Arena"), TEXT("/Game/Materiais") }) Lista(P, [this](FName N) { Pecas.Add({ N, -1 }); });
	int32 i = 0; for (const dk::Ficha& F : DK::Dados()->fichas) { const FString Id = DK::Texto(F.modelo); Lista(TEXT("/Game/") + Id.Left(1).ToUpper() + Id.Mid(1), [this, i](FName N) { Pecas.Add({ N, i }); }); i++; } // o corpo que ele usa na luta, que nem sempre tem o nome dele: o do Marcão é o Lee
	Lista(TEXT("/Game/Sons"), [this](FName N) { Leves.Add(N); });
}

void ADKModo::Trazer(FName Pacote)
{
	const FString Nome = Pacote.ToString(); UPackage* P = FindPackage(nullptr, *Nome); if (P) P->FullyLoad(); else P = LoadPackage(nullptr, *Nome, LOAD_None); if (!P) return;
	ForEachObjectWithOuter(P, [this](UObject* O) { if (O->IsAsset()) Guardados.Add(O); }, EGetObjectsFlags::None);
}

/** um pedaço do carregamento. Arquivo grande prende o jogo por um ou dois segundos e não há como dividir: só começa quando a tela está parada, e a tela segue de onde estava */
void ADKModo::Carregar(float Real)
{
	FDKCarga& C = Telas->Carga; const double Ini = FPlatformTime::Seconds(); auto Sobra = [Ini](double Ms) { return (FPlatformTime::Seconds() - Ini) * 1000.0 < Ms; };
	C.Passo(Real); Entrada->Fechar(); Som->Reger(*this); Som->Tick(FMath::Min(Real, 0.1f));
	auto TrazLeves = [&](double Ms) { while (iLeve < Leves.Num() && Sobra(Ms)) Trazer(Leves[iLeve++]); };
	constexpr float PesoLeve = 0.3f, AteArquivos = 0.5f, AteObras = 0.62f; const float Peso = Pecas.Num() + PesoLeve * Leves.Num();
	auto Conta = [&] { C.Ate(AteArquivos * (iPeca + PesoLeve * iLeve) / FMath::Max(1.f, Peso)); };
	if (iPeca < Pecas.Num())
	{
		const int32 Quem = Pecas[iPeca].Quem, Visto = C.Mostrado();
		if (Quem != Visto) // acabou o que está na tela: o próximo entra, mas ninguém passa correndo
		{
			if (Visto >= 0) C.Chegou(Visto); if (C.Parada() && (Visto < 0 || Ini - MostrouEm >= 1.5)) { C.Mostrar(Quem); MostrouEm = Ini; } TrazLeves(12.0); Conta(); return;
		}
		C.Fase = Quem < 0 ? FString(TEXT("Carregando as arenas")) : TEXT("Carregando ") + Telas->Nome(Quem);
		if (Quem >= 0 && !C.Parada()) { TrazLeves(12.0); Conta(); return; }
		const double Ms = Quem < 0 ? 28.0 : 50.0; do Trazer(Pecas[iPeca++].Pacote); while (iPeca < Pecas.Num() && Pecas[iPeca].Quem == Quem && Sobra(Ms)); Conta(); return;
	}
	if (iLeve < Leves.Num()) { C.Fase = TEXT("Carregando vozes e sons"); TrazLeves(28.0); Conta(); return; }
	if (C.Mostrado() >= 0) C.Chegou(C.Mostrado());
	if (iObra < Obras.Num())
	{
		if (!bAvisouObra) { C.Fase = Obras[iObra].Diz; bAvisouObra = true; return; } // primeiro o texto aparece
		if (!C.Parada()) return;
#if WITH_EDITOR
		if (iObra + 1 == Obras.Num()) // o que o Unreal ainda compila na primeira vez termina em segundo plano, com a tela andando
		{
			if (CompilaDesde == 0.0) CompilaDesde = Ini; if (const int32 N = FAssetCompilingManager::Get().GetNumRemainingAssets(); N > 0 && Ini - CompilaDesde < 120.0) { C.Fase = FString::Printf(TEXT("Preparando %d arquivos, só na primeira vez"), N); if (C.HaQuanto() > 3.2f) C.Proximo(); return; }
		}
#endif
		Obras[iObra++].Faz(); bAvisouObra = false; C.Ate(FMath::Lerp(AteArquivos, AteObras, float(iObra) / Obras.Num())); return;
	}
	Pecas.Empty(); Leves.Empty(); Obras.Empty(); bCarregando = false;
}

/** o mundo, um ator por vez, na ordem em que um precisa do outro */
void ADKModo::ListarObras()
{
	Obras.Add({ TEXT("Montando a ilha e a Praça Sete"), [this] { Arena = GetWorld()->SpawnActor<ADKArena>(); } });
	Obras.Add({ TEXT("Montando os poderes"), [this] { Efeitos = GetWorld()->SpawnActor<ADKEfeitos>(); Efeitos->Arena = Arena; Cena = GetWorld()->SpawnActor<ADKCena>(); Cena->Efeitos = Efeitos; } });
	Obras.Add({ TEXT("Montando o que se quebra"), [this]
	{
		Ruina = GetWorld()->SpawnActor<ADKRuina>(); Ruina->Preparar(Arena); Cena->Faltando += Ruina->Faltando; Efeitos->Piso = [R = TWeakObjectPtr<ADKRuina>(Ruina)](float X, float Y) { const ADKRuina* Q = R.Get(); return Q ? Q->Piso(X, Y) : 0.f; }; // pedras e fagulhas caem dentro do buraco
		Pedras = GetWorld()->SpawnActor<ADKPedras>(); Pedras->Arena = Arena; Pedras->Efeitos = Efeitos; Pedras->Som = Som;
		Destrocos = GetWorld()->SpawnActor<ADKDestrocos>(); Destrocos->Arena = Arena; Destrocos->Efeitos = Efeitos; Destrocos->Som = Som; Efeitos->Destrocos = Destrocos; Arena->Efeitos = Efeitos; Cena->Faltando += Destrocos->Faltando;
	} });
	Obras.Add({ TEXT("Erguendo os prédios"), [this]
	{
		Estruturas = GetWorld()->SpawnActorDeferred<ADKEstruturas>(ADKEstruturas::StaticClass(), FTransform::Identity); Estruturas->Arena = Arena; Estruturas->Efeitos = Efeitos; Estruturas->Som = Som; Estruturas->FinishSpawning(FTransform::Identity); Cena->Faltando += Estruturas->Faltando;
	} });
	Obras.Add({ TEXT("Plantando as árvores"), [this]
	{
		Arvores = GetWorld()->SpawnActor<ADKArvores>(); Arvores->Arena = Arena; Arvores->Efeitos = Efeitos; Arvores->Som = Som;
		Chuva = GetWorld()->SpawnActor<ADKChuva>(); Cena->Faltando += Chuva->Faltando;
		Fogo = GetWorld()->SpawnActor<ADKFogo>(); Efeitos->FogoMario = Fogo; Cena->Faltando += Fogo->Faltando;
		Metal = GetWorld()->SpawnActor<ADKMetal>(); Metal->Efeitos = Efeitos; Cena->Faltando += Metal->Faltando;
	} });
	Obras.Add({ TEXT("Chamando os lutadores"), [this] { MontarElenco(); } });
}

/** os lutadores, as câmeras e a primeira luta. Vai num passo só: os dois corpos já se mexem assim que nascem, e sem a luta não teriam o que mostrar */
void ADKModo::MontarElenco()
{
	const dk::Dados* D = DK::Dados();
	Jogador = GetWorld()->SpawnActor<ADKLutador>();
	Rival = GetWorld()->SpawnActor<ADKLutador>();
	for (TObjectPtr<ACameraActor>& O : Olhos) { O = GetWorld()->SpawnActor<ACameraActor>(); O->GetCameraComponent()->SetConstraintAspectRatio(false); }
	if (UMaterialInterface* M = DK::Material(TEXT("M_Velocidade"))) for (int32 i = 0; i < 2; i++) Velozes[i] = UMaterialInstanceDynamic::Create(M, this); else UE_LOG(LogTemp, Error, TEXT("Falta M_Velocidade: rode importar.py velocidade"));
	if (UMaterialInterface* M = DK::Material(TEXT("M_Berro"))) for (int32 i = 0; i < 2; i++) Berros[i] = UMaterialInstanceDynamic::Create(M, this); else UE_LOG(LogTemp, Error, TEXT("Falta M_Berro: rode importar.py berro"));
	for (TSharedPtr<FDKCamera>& C : Cams) C = MakeShared<FDKCamera>(); Visao = MakeShared<FDKVisao>(); Liga = MakeShared<FLiga>(this);
	Palco = GetWorld()->SpawnActor<ADKPalco>(); Palco->Arena = Arena;
	for (ADKLutador* Q : { Jogador.Get(), Rival.Get() }) { Q->Efeitos = Efeitos; Q->Som = Som; Q->Estruturas = Estruturas; Q->Malha->AddTickPrerequisiteActor(this); } // primeiro as regras, depois a animação do mesmo quadro
	/* testes, medições e quem pede uma dupla na linha de comando entram direto na luta */
	dk::Opcoes Op = Telas->Pedido(); FString S; const TCHAR* Linha = FCommandLine::Get(); bool bDireto = FDKAjustes::Teste(); Op.demo = FParse::Param(Linha, TEXT("DKDemo")); Op.conversa = !Op.demo && !bDireto; bDireto |= Op.demo;
	if (FDKAjustes::Teste()) { Op.p1 = "dedos"; Op.p2 = "marcao"; }
	if (FParse::Value(Linha, TEXT("DKEu="), S) && D->ficha(DK::Simples(S))) { Op.p1 = DK::Simples(S); bDireto = true; }
	if (FParse::Value(Linha, TEXT("DKRival="), S) && D->ficha(DK::Simples(S))) { Op.p2 = DK::Simples(S); bDireto = true; }
	if (FParse::Value(Linha, TEXT("DKNivel="), S) && D->nivel(DK::Simples(S))) Op.nivel = DK::Simples(S);
	if (FParse::Value(Linha, TEXT("DKArena="), S)) Op.arena = DK::Simples(S);
	Montar(Op); Arena->Montar(); Preparar(bDireto ? EDepois::Luta : EDepois::Menu);
#if WITH_EDITOR
	FAssetCompilingManager::Get().FinishAllCompilation(); // no editor, espera animações e materiais ficarem prontos
#endif
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->bAutoManageActiveCameraTarget = false; PC->SetViewTarget(Olhos[0]); PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false)); }
	if (FParse::Param(Linha, TEXT("DKTeste"))) GetWorld()->SpawnActor<ADKTeste>()->Modo = this;
	if (FString So; FParse::Value(Linha, TEXT("DKEnsaio="), So)) GetWorld()->SpawnActor<ADKEnsaio>()->Modo = this;
	if (FParse::Param(Linha, TEXT("DKMedir"))) GetWorld()->SpawnActor<ADKMedir>()->Modo = this;
}

void ADKModo::EndPlay(const EEndPlayReason::Type Motivo)
{
	if (Jogador) Jogador->L = nullptr;
	if (Rival) Rival->L = nullptr;
	if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && Telas && Telas->Folha) V->RemoveViewportWidgetContent(Telas->Folha.ToSharedRef());
	if (Entrada) Entrada->Parar(); Telas.Reset(); Entrada.Reset(); FDKTintas::Larga(); Luta.Reset();
	Super::EndPlay(Motivo);
}

void ADKModo::Comecar()
{
	bPausado = false; if (Telas) { Telas->bMenu = Telas->bFim = false; Telas->Placar.Zerar(); } if (Palco) Palco->Fechar();
	Som->Calar(); Luta->comecar(); VestirQuemEntrou(); RoundVisto = -1; if (Palco && Luta->op.troca) Palco->VestirCaras(*Luta);
}

void ADKModo::Montar(const dk::Opcoes& Op)
{
	Dividir(false); Som->CalarVozes(); Efeitos->Limpar(); if (Fogo) Fogo->Limpar(); if (Metal) Metal->Limpar(); Pedras->Limpar(); Destrocos->Limpar(); Estruturas->Limpar(); if (Arvores) Arvores->Limpar(); if (Chuva) Chuva->Parar(); Nuvem = 0.f; Arena->Reiniciar(); Ruina->Limpar(); Jogador->L = Rival->L = nullptr; Luta.Reset(); bPausado = false; RoundVisto = -1;
	Luta = MakeShared<dk::Partida>(*DK::Dados(), Op, Jogador->Corpo(), Rival->Corpo(), *Liga, false);
	Arena->Escolher(Luta->praca); Ruina->Asfalto(Luta->praca, false); if (Arvores) Arvores->Montar(*Luta);
	Jogador->L = Luta->l[0]; Rival->L = Luta->l[1]; Jogador->Vestir(Luta->a.cfg); Rival->Vestir(Luta->b.cfg);
	for (ADKLutador* Q : { Jogador.Get(), Rival.Get() }) ADKBoneco::EnsombrarLutador(Q, Q->Malha, !Q->L->cfg.sombra.empty());
	if (Luta->op.dupla()) // o parceiro veste antes, uma vez, para tudo dele já estar na memória na hora da troca
	{
		for (int32 i = 0; i < 2; i++) if (const dk::Ficha* F = DK::Dados()->ficha(i ? Op.p2b : Op.p1b)) { ADKLutador* const Q = i ? Rival : Jogador; Q->Vestir(*F); Q->Vestir(Luta->l[i]->cfg); }
	}
	for (int32 i = 0; i < 2; i++) TrocaVista[i] = Luta->trocas[i];
	for (dk::Entrada& E : Luta->entradas) E.classico = Telas->Aj.bClassico;
}
void ADKModo::VestirQuemEntrou()
{
	for (int32 i = 0; i < 2; i++) if (TrocaVista[i] != Luta->trocas[i]) { TrocaVista[i] = Luta->trocas[i]; ADKLutador* const Q = i ? Rival : Jogador; Q->Vestir(Luta->l[i]->cfg); ADKBoneco::EnsombrarLutador(Q, Q->Malha, !Q->L->cfg.sombra.empty()); }
}
void ADKModo::Parar() { dk::Opcoes Op = Luta->op; Op.p1b = Op.p2b = ""; Op.dois = Op.chefe = Op.demo = false; Op.bate = -1; Op.couro = 1; Montar(Op); }

void ADKModo::Escalar(const FString& Eu, const FString& Outro)
{
	const dk::Dados* D = DK::Dados(); dk::Opcoes Op = Luta->op; Op.p1b = Op.p2b = ""; if (!D->ficha(DK::Simples(Eu)) || !D->ficha(DK::Simples(Outro))) return;
	Op.p1 = DK::Simples(Eu); Op.p2 = DK::Simples(Outro); Som->Calar(); Montar(Op); Preparar();
}

void ADKModo::MudarNivel(const FString& Qual) { if (DK::Dados()->nivel(DK::Simples(Qual))) { Luta->op.nivel = DK::Simples(Qual); Comecar(); } }

void ADKModo::Preparar(EDepois Entao) { bPronto = false; TempoPreparo = Quieto = 0.f; MaisFaltam = 0; Depois = Entao; if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->bDisableWorldRendering = false; if (Telas && !bAbertura) Telas->Carga.Abrir(false, Telas->P[0]); }
void ADKModo::MudarQualidade(int32 Nivel) { DKQualidade::Usar(Nivel, !FDKAjustes::Teste()); if (Jogador) Jogador->AtualizarQualidade(); if (Rival) Rival->AtualizarQualidade(); if (Palco) Palco->AtualizarQualidade(); Preparar(EDepois::Continua); }
/** na tela cheia o jogo desenha sempre no tamanho do monitor. O tamanho guardado pode ser o da janela (TelaCheia), e com ele a imagem abria em 1080p esticada num monitor 2K */
void ADKModo::AcertarTela()
{
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings(); FString Pedido; const TCHAR* Linha = FCommandLine::Get();
	if (!G || GIsEditor || FDKAjustes::Teste() || GSystemResolution.WindowMode == EWindowMode::Windowed || FParse::Value(Linha, TEXT("ResX="), Pedido) || FParse::Value(Linha, TEXT("Res="), Pedido)) return; // quem pediu um tamanho fica com ele
	const FIntPoint T = G->GetDesktopResolution(); if (T.X <= 0 || T.Y <= 0) return;
	const bool bCerto = GSystemResolution.ResX == T.X && GSystemResolution.ResY == T.Y; G->SetFullscreenMode(EWindowMode::WindowedFullscreen); G->SetScreenResolution(T); if (!bCerto) G->ApplyResolutionSettings(false); G->SaveSettings();
	UE_LOG(LogTemp, Display, TEXT("TELA: %d x %d, o tamanho do monitor"), T.X, T.Y);
}

void ADKModo::TelaCheia()
{
	UGameUserSettings* G = UGameUserSettings::GetGameUserSettings(); if (!G || FDKAjustes::Teste()) return; const bool bJanela = GSystemResolution.WindowMode != EWindowMode::Windowed; /* o modo de verdade: o guardado nao sabe do -windowed nem do Alt+Enter */ const FIntPoint T = G->GetDesktopResolution();
	G->SetFullscreenMode(bJanela ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen); G->SetScreenResolution(bJanela ? FIntPoint(T.X * 3 / 4, T.Y * 3 / 4) : T); G->ApplyResolutionSettings(false); G->SaveSettings();
}

/** teclado e controles entram nas regras do mesmo jeito que no navegador */
void ADKModo::LerComandos()
{
	for (int32 i = 0; i < 2; i++)
	{
		dk::Entrada& E = Luta->entradas[i]; for (const FDKTecla& T : Entrada->Teclas) if (!T.bDesce) E.tecla(T.Codigo, false); else if (!T.bRepete && !T.bAtalho) E.tecla(T.Codigo, true);
		const int32 Q = Telas->PadDe[i] == -2 ? Entrada->PadUsado : Telas->PadDe[i]; E.pad = Q >= 0 ? Entrada->Pads[Q].C : dk::Controle(); if (Entrada->bPerdeuFoco) E.limpar();
	}
}

void ADKModo::GirarComMouse()
{
	FSlateApplication& S = FSlateApplication::Get(); UGameViewportClient* V = GetWorld()->GetGameViewport(); const TSharedPtr<SViewport> Tela = V ? V->GetGameViewportWidget() : nullptr;
	const bool bAgora = Tela && bPronto && !bPausado && !Telas->NoMenu() && !Telas->bFim && Luta->op.camLivre && !Luta->op.demo && !Entrada->bSoTeste && !Entrada->bPerdeuFoco && S.IsActive() && Telas->bTeclado[Telas->DonoDoTeclado()]; if (!bAgora) { bGirava = false; return; }
	const FVector2f Meio = Tela->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)); const FVector2D M(FMath::RoundToDouble(Meio.X), FMath::RoundToDouble(Meio.Y)), Anda = S.GetCursorPos() - M;
	if (bGirava && !Luta->cena) Cams[Telas->DonoDoTeclado()]->Rato += Anda; if (!Anda.IsNearlyZero()) S.SetCursorPos(M); bGirava = true; // preso no meio, ele nunca encosta na beirada da tela
}

void ADKModo::Atalhos()
{
	for (const FDKTecla& T : TArray<FDKTecla>(Entrada->Teclas)) if (T.bDesce && !T.bRepete && !T.bAtalho)
	{
		if (T.Codigo == "F3") { Telas->Aj.bFps = !Telas->Aj.bFps; Telas->Aj.Guardar(); } else if (T.Codigo == "F4") { MudarQualidade((DKQualidade::Atual() + 1) % 4); return; }
		else if (Luta->treino && bPronto && !bPausado && !Telas->NoMenu() && !Telas->bFim && Jogador && (T.Codigo == "F6" || (Jogador->QualAmostra() >= 0 && (T.Codigo == "PageUp" || T.Codigo == "PageDown")))) // o mostruário de animações; sair e voltar continua na mesma
		{
			if (const int32 N = FDKAcervo::Mostruario().Num()) { if (T.Codigo != "F6") Jogador->Amostrar(AmostraVista = (AmostraVista + (T.Codigo == "PageDown" ? 1 : N - 1)) % N); else Jogador->Amostrar(Jogador->QualAmostra() >= 0 ? -1 : AmostraVista); }
		}
		else if (T.Codigo == "KeyM" && (Telas->NoMenu() || bPausado || Luta->fase != dk::Fase::luta)) Som->Mudo();
	}
}

/** duas câmeras lado a lado; cada uma é de um jogador do Unreal */
void ADKModo::Dividir(bool bSim)
{
	if (bSim == bDividida) return; bDividida = bSim; for (TSharedPtr<FDKCamera>& C : Cams) C->Soltar();
	if (bSim && !UGameplayStatics::GetPlayerController(this, 1)) if (APlayerController* PC = UGameplayStatics::CreatePlayer(this, 1, true)) { PC->bAutoManageActiveCameraTarget = false; PC->SetViewTarget(Olhos[1]); }
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->SetForceDisableSplitscreen(!bSim);
}

void ADKModo::Tick(float Dt)
{
	Super::Tick(Dt); DKJanela::Acertar(); DKQualidade::Conferir();
	if (bCarregando) { Carregar(FApp::GetDeltaTime()); return; }
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); UGameViewportClient* V = GetWorld()->GetGameViewport(); if (!Luta || !PC || !Telas) return;
	const float Real = FApp::GetDeltaTime(); if (Real > 0.f) Quadros += (1.f / Real - Quadros) * 0.05f;
	if (!bPronto)
	{
		TempoPreparo += Real; const int32 Faltam = DKQualidade::Faltam(); MaisFaltam = FMath::Max(MaisFaltam, Faltam); Quieto = Faltam > 0 ? 0.f : Quieto + Real; // meio segundo sem pedido novo quer dizer que acabou
		FDKCarga& C = Telas->Carga; const float De = bAbertura ? 0.62f : 0.f, Meio = bAbertura ? 0.76f : 1.f; C.Passo(Real); C.Ate(FMath::Lerp(De, Meio, MaisFaltam > 0 ? 1.f - float(Faltam) / MaisFaltam : FMath::Min(1.f, TempoPreparo)));
		if (!bRetratou || !bAbertura) C.Fase = TempoPreparo > 12.f ? TEXT("Preparando os efeitos visuais, só na primeira vez em cada PC") : TEXT("Preparando os efeitos visuais"); else { C.Fase = TEXT("Últimos retoques"); if (MaisRetratos > 0) C.Ate(FMath::Lerp(Meio, 1.f, 1.f - float(Palco->RetratosQueFaltam()) / MaisRetratos)); }
		if (C.HaQuanto() > 3.2f) C.Proximo(); // enquanto espera, o elenco se reveza
		Entrada->Fechar(); Lutar(0.f, 0.f); Som->Tick(FMath::Min(Real, 0.1f)); if (!((Quieto >= 0.5f && TempoPreparo >= 1.f) || TempoPreparo >= 180.f)) return;
		Chuva->Parar(); if (!bRetratou) { bRetratou = true; Palco->PedirRetratos(); MaisRetratos = Palco->RetratosQueFaltam(); } if (Palco->Retratar()) return; // as fotos do elenco, uma vez só
		if (static const bool bCartaz = FParse::Param(FCommandLine::Get(), TEXT("DKCartaz")); bCartaz) { if (!Palco->Cartaz()) FPlatformMisc::RequestExit(false); return; }
		Palco->Fechar(); bPronto = true; if (Depois == EDepois::Luta) { Telas->bMenu = false; Telas->LigarEntradas(); Comecar(); } else if (Depois == EDepois::Menu) Telas->AbrirMenu(-1); bAbertura = false; if (!FDKAjustes::Teste()) C.AbrirCortina(); return;
	}
	const bool bLutando = !Telas->NoMenu() && !Telas->bFim; bool Usados[FDKEntrada::MaxPads]; for (int32 i = 0; i < FDKEntrada::MaxPads; i++) Usados[i] = Telas->PadDe[0] == -2 || Telas->PadDe[0] == i || Telas->PadDe[1] == i;
	Entrada->Ler(Real, !bLutando || bPausado, Usados); Atalhos(); if (bPronto) { Telas->Passo(Real); Telas->Carga.Passo(Real); }
	const bool bMenu = Telas->NoMenu(), bRato = bMenu || bPausado || Telas->bFim; if (PC->bShowMouseCursor != bRato) PC->bShowMouseCursor = bRato;
	if (V) V->bDisableWorldRendering = bMenu && bPronto;
	if (bMenu) { Dividir(false); Telas->Palco(FMath::Min(Real, 0.1f)); Efeitos->Clarao *= FMath::Exp(-FMath::Min(Real, 0.05f) * 5.f); Som->Reger(*this); Som->Tick(Real); }
	GirarComMouse();
	if (!bMenu) { if (bLutando && !bPausado) LerComandos(); Lutar(bPausado || !bPronto ? 0.f : FMath::Min(Dt, 0.1f), Real); if (Luta->fase == dk::Fase::fim && !Telas->bFim) { if (Luta->treino && !FDKAjustes::Teste()) { Comecar(); Luta->provar(dk::Prova::volta, 0); } else Telas->Encerrar(); } } // no Treino, depois do Ultimate a luta recomeça sozinha
	if (const float V2 = Luta->treino && !Telas->NoMenu() ? static_cast<float>(Luta->op.vel) : 1.f; V2 != UGameplayStatics::GetGlobalTimeDilation(this)) UGameplayStatics::SetGlobalTimeDilation(this, V2); // câmera lenta do Treino
	if (!bMenu && bPronto) // os rostos do choque de socos são fotografados ao vivo; enquanto tapam a tela, a arena não precisa ser desenhada
	{
		const auto& S = Luta->troca; const double Ini = dk::Partida::TROCA_ARRANCA, U = S.etapa == 0 ? S.t - Ini : S.t, Fim = S.etapa == 0 ? dk::Partida::TROCA_ROSTOS - Ini : dk::Partida::TROCA_FINAL; const bool bCaras = S.ativo && (S.etapa == 0 || S.etapa == 2) && U >= 0 && U < Fim - 0.12;
		if (bCaras) Palco->Caras(bPausado ? 0.f : FMath::Min(Real, 0.05f), static_cast<float>(U), *Luta, S.etapa == 0 ? -2 : S.vence); else if (bCaras != bCarasAntes) Palco->Fechar();
		if (V) V->bDisableWorldRendering = bCaras; bCarasAntes = bCaras;
	}
	Entrada->Fechar();
}

/** a lente de cinema: o foco segue quem luta e o fundo borra. Na luta quase nada, porque o rival tem de ficar nítido; nos closes e nas cenas, como numa lente de retrato */
void ADKModo::Focar(FDKCamera& C, UCameraComponent& Olho, float Real, bool bEspaco)
{
	const FVector Frente = C.Giro.Vector(); const double Meia = FMath::Tan(FMath::DegreesToRadians(C.Abertura * 0.5)); const dk::Cena* Q = Luta->cena.get(); const bool bPerto = Q || C.Abertura < 34.f;
	double Alvo = 0, Quer = 0, Outro = 0, Torto = 1e9; // Torto: quem está mais no meio da imagem é o assunto
	if (!bEspaco && !(Q && Q->espaco != dk::Espaco::nenhum))
	{
		ADKLutador* const Corpos[2] = { Jogador, Rival }; double Z[2] = { 0, 0 };
		for (int32 k = 0; k < 2; k++)
		{
			if (Q && !Q->visivel[k]) continue;
			const FVector D = Corpos[k]->Olho(0) - C.Lugar; const double Fundo = FVector::DotProduct(D, Frente), Fora = (D - Frente * Fundo).Size() / FMath::Max(Fundo, 1.0); if (Fundo < 15.0 || Fora > Meia * 1.6 + (bPerto ? 0.0 : 0.6)) continue;
			Z[k] = Fundo; if (Fora < Torto) { Torto = Fora; Alvo = Fundo; Outro = Z[1 - k]; } else Outro = Fundo;
		}
		if (bPerto) { if (Alvo <= 0 && Q) Alvo = FVector::DotProduct(DK::Lugar(Q->cam.olha) - C.Lugar, Frente); Quer = C.Abertura < 34.f ? 0.0065 : 0.0045; if (Alvo > 0 && Outro > 0) Quer = FMath::Min(Quer, 0.0030 / FMath::Max(FMath::Abs(Outro - Alvo) / Outro, 0.05)); }
		else if (Alvo > 0)
		{
			const double Perto = Outro > 0 ? FMath::Min(Alvo, Outro) : Alvo, Longe = Outro > 0 ? FMath::Max(Alvo, Outro) : Alvo; Alvo = 4.0 / (1.0 / Perto + 3.0 / Longe); // o foco fica mais para o lado de quem está longe, que é menor na tela
			Quer = FMath::Min(0.0022, 0.0003 / FMath::Max((Longe - Alvo) / Longe, 0.02));
		}
	}
	FPostProcessSettings& S = Olho.PostProcessSettings; const bool bTem = Alvo > 20.0 && Quer > 0.0;
	if (bTem) { const double K = C.bCortou || C.Foco <= 0 ? 1.0 : 1.0 - FMath::Exp(-FMath::Min(Real, 0.1f) * 9.0); C.Foco = FMath::Exp(FMath::Lerp(FMath::Loge(FMath::Max(C.Foco, Alvo * 0.02)), FMath::Loge(Alvo), K)); C.Borrao = FMath::Lerp(C.Borrao, Quer, C.bCortou ? 1.0 : 1.0 - FMath::Exp(-FMath::Min(Real, 0.1f) * 5.0)); } else C.Foco = C.Borrao = 0;
	S.bOverride_DepthOfFieldFocalDistance = true; S.DepthOfFieldFocalDistance = static_cast<float>(C.Foco); if (!bTem) return; // zero desliga o foco
	constexpr double Sensor = 3.6, Aperta = 1.33; const double F = FMath::Min(0.5 * Sensor * Aperta / Meia, C.Foco * 0.6); // sensor de cinema de 36 mm, lente anamórfica: o desfoque sai oval, mais alto que largo. F = distância focal, em cm
	S.bOverride_DepthOfFieldSensorWidth = S.bOverride_DepthOfFieldSqueezeFactor = S.bOverride_DepthOfFieldFstop = S.bOverride_DepthOfFieldBladeCount = true; S.DepthOfFieldSensorWidth = static_cast<float>(Sensor * 10); S.DepthOfFieldSqueezeFactor = static_cast<float>(Aperta); S.DepthOfFieldBladeCount = 9;
	S.DepthOfFieldFstop = static_cast<float>(FMath::Clamp(0.5 * F * F / ((C.Foco - F) * Sensor * Aperta * FMath::Max(C.Borrao, 1e-5)), 0.3, 4000.0)); // a abertura que dá esse borrão no fundo, pela conta do motor (DiaphragmDOFUtils.cpp)
}

void ADKModo::Borrar(int32 i, float Proporcao, bool bParado)
{
	struct FNivel { float Sempre, Corre, MaxSempre, MaxCorre, Fundo; }; // quanto o motor borra parado e na velocidade, até que tamanho (% da largura) e o quanto o fundo distante borra
	static const FNivel Niveis[] = { { 0.f, 0.f, 0.f, 0.f, 0.f }, { 0.25f, 0.42f, 3.f, 5.f, 0.5f }, { 0.42f, 0.72f, 4.f, 8.f, 1.f }, { 0.60f, 1.f, 5.f, 12.f, 1.7f } };
	const FNivel& Q = Niveis[FMath::Clamp(Telas ? Telas->Aj.Borrao : 2, 0, 3)]; const FDKCamera& C = *Cams[i]; const float K = static_cast<float>(C.Pressa); UCameraComponent& Olho = *Olhos[i]->GetCameraComponent(); FPostProcessSettings& S = Olho.PostProcessSettings;
	S.bOverride_MotionBlurAmount = S.bOverride_MotionBlurMax = true; S.MotionBlurAmount = FMath::Lerp(Q.Sempre, Q.Corre, K); S.MotionBlurMax = bParado ? 0.f : FMath::Lerp(Q.MaxSempre, Q.MaxCorre, K);
	UMaterialInstanceDynamic* const M = Velozes[i]; if (!M) return;
	const bool bUsa = !bParado && Q.Fundo > 0.f && K > 0.01f; Olho.AddOrUpdateBlendable(M, bUsa || !bPronto ? 1.f : 0.f); // no preparo ele já passa pela placa de vídeo, sem borrar, para a primeira arrancada não engasgar
	const FVector V = bUsa ? C.Vento * (100.0 * 0.023 * Q.Fundo) : FVector::ZeroVector; M->SetVectorParameterValue("Vel", FLinearColor(V.X * 0.6, V.Y * 0.8, V.Z)); // 0,023 s de obturador; de lado menos, porque ali a câmera gira atrás do rival e o motor já borra
	const FRotationMatrix Eixos(C.Giro); const FVector D = DK::Lugar(Luta->l[1 - i]->pos) + FVector(0, 0, 90) - C.Lugar; const double Fundo = FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::X)), Meia = FMath::Tan(FMath::DegreesToRadians(C.Abertura * 0.5)); FLinearColor Alvo(-9.f, -9.f, 0.01f);
	if (Fundo > 50.0) Alvo = FLinearColor(0.5 + 0.5 * FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::Y)) / (Fundo * Meia), 0.5 - 0.5 * FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::Z)) * Proporcao / (Fundo * Meia), FMath::Clamp(65.0 * Proporcao / (Fundo * Meia), 0.03, 0.3)); // o rival fica nítido no meio do borrão
	M->SetVectorParameterValue("Alvo", Alvo);
}

/** a luz do grito do Raff, plano a plano: o rosto inundado, a coluna macia, o leque no escuro e o negativo que se abre em volta da cúpula */
void ADKModo::Berrar(int32 i, float Proporcao)
{
	UMaterialInstanceDynamic* const M = Berros[i]; if (!M) return; const dk::Regras& R = Luta->R; const dk::Lutador* Q = nullptr; if (!Luta->cena) for (const dk::Lutador* L : Luta->l) if (L->cfg.lendario && L->estado == dk::Est::transformando && L->t >= R.lendaGrito && L->t < R.lendaEstouro + 0.5) Q = L;
	Olhos[i]->GetCameraComponent()->AddOrUpdateBlendable(M, Q || !bPronto ? 1.f : 0.f); for (const TPair<FName, FLinearColor>& X : LuzBerro[i]) if (X.Key == "Tempo" || X.Key == "Brilho" || X.Key == "Raio" || X.Key == "Breu") M->SetScalarParameterValue(X.Key, X.Value.R); else M->SetVectorParameterValue(X.Key, X.Value); // a imagem usa a câmera do quadro passado: a luz espera um quadro para cair no mesmo corte
	TMap<FName, FLinearColor>& Vai = LuzBerro[i]; Vai.Reset(); auto Poe = [&](FName Nome, const FLinearColor& V) { Vai.Add(Nome, V); }; auto Numero = [&](FName Nome, float V) { Vai.Add(Nome, FLinearColor(V, 0, 0)); }; if (!Q) { Poe("Partes", FLinearColor(0, 0, 0, 0)); Numero("Brilho", 0.f); Numero("Breu", 0.f); return; } // no preparo passa pela placa de vídeo sem mudar nada
	const FDKCamera& C = *Cams[i]; const float t = static_cast<float>(Q->t), Meia = FMath::Tan(FMath::DegreesToRadians(C.Abertura * 0.5f)); const FRotationMatrix Eixos(C.Giro); auto Passo = [t](double De, double Ate) { return FMath::SmoothStep(static_cast<float>(De), static_cast<float>(Ate), t); };
	auto Tela = [&](const FVector& P) { const FVector D = P - C.Lugar; const double F = FMath::Max(FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::X)), 1.0); return FVector(0.5 + 0.5 * FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::Y)) / (F * Meia), 0.5 - 0.5 * FVector::DotProduct(D, Eixos.GetUnitAxis(EAxis::Z)) * Proporcao / (F * Meia), F); }; // z: a distância, em cm
	const ADKLutador& Dele = *(Q == Luta->l[0] ? Jogador : Rival); const FVector Pes = DK::Lugar(Q->pos), Boca = Tela(FVector(Dele.BocaMundo()) * 100.0), Chao = Tela(Pes), Corpo = Tela(Pes + FVector(0, 0, 100)); const bool bLonge = t >= R.lendaColuna && t < R.lendaTroca, bPilar = t >= R.lendaPilar && t < R.lendaRosto;
	const FVector Foco = bLonge ? Chao : bPilar ? FVector(Corpo.X, Boca.Y, Boca.Z) : Boca; Poe("Foco", FLinearColor(Foco.X, Foco.Y, Proporcao, static_cast<float>(Corpo.Z) + 95.f));
	const float Abre = bLonge ? t - static_cast<float>(R.lendaColuna) : 0.f, Meio = static_cast<float>(R.lendaTroca - R.lendaColuna);
	Poe("Partes", FLinearColor(t >= R.lendaRosto && t < R.lendaLado ? Passo(R.lendaInunda, R.lendaLado - 0.25) : 0.f, t >= R.lendaLado && t < R.lendaColuna ? 1.f : 0.f, bPilar ? 1.f : 0.f, bLonge ? 1.f : 0.f));
	Poe("Medidas", FLinearColor(0.10f + 1.5f * FMath::Pow(FMath::Clamp(Abre / (Meio * 0.62f), 0.f, 1.f), 2.2f), 0.05f + 0.03f * Abre / Meio + 0.9f * FMath::Pow(FMath::Clamp((Abre - Meio * 0.72f) / (Meio * 0.28f), 0.f, 1.f), 3.f), Chao.Y, 0.20f + 0.03f * Passo(R.lendaPilar, R.lendaRosto)));
	const FVector OM = Dele.Olho(0), Sobe = (OM - FVector(Dele.BocaMundo()) * 100.0).GetSafeNormal() * (t < R.lendaPilar ? 2.7 : 1.7), OD = Tela(OM + (Dele.Olho(1) - OM) * 1.2 + Sobe), OE = Tela(OM + (Dele.Olho(-1) - OM) * 1.2 + Sobe); // o rosto novo tem os olhos um pouco mais altos e separados que os pontos do modelo
	Numero("Breu", t >= R.lendaTroca ? 0.88f * (1.f - Passo(R.lendaEstouro, R.lendaEstouro + 0.45)) : 0.f); Poe("Olhos", FLinearColor(OD.X, OD.Y, OE.X, OE.Y)); Numero("Raio", static_cast<float>(1.75 * Proporcao / (Boca.Z * Meia) * 0.5)); // 1,75 cm: a meia largura do olho aberto
	Numero("Brilho", t < R.lendaPilar ? Passo(R.lendaGrito + 0.15, R.lendaGrito + 0.4) : t < R.lendaRosto || t >= R.lendaLado ? 0.f : 0.8f * Passo(R.lendaInunda, R.lendaInunda + 0.4));
	Numero("Tempo", t); if (!Q->cfg.sombra.empty()) Poe("Cor", FLinearColor(1.f, 0.22f, 0.08f)); else Poe("Cor", FLinearColor(0.05f, 0.93f, 0.80f));
}

/** um quadro da luta; Dt zero só mostra o que está parado */
void ADKModo::Lutar(float Dt, float Real)
{
	const double Antes = Luta->gelo, Ritmo = Luta->cena ? Luta->cena->ritmo() : 1.0; // a câmera lenta das cenas
	const int32 Era = Luta->round * 10 + Luta->vit[0] + Luta->vit[1];
	if (Dt > 0.f) { Luta->quadro(Dt); VestirQuemEntrou(); }
	if (Dt > 0.f && (RoundVisto != Era || Luta->round * 10 + Luta->vit[0] + Luta->vit[1] < Era)) { RoundVisto = Era; if (Luta->fase == dk::Fase::intro) { Cams[0]->Zerar(0); Cams[1]->Zerar(1); Telas->Placar.Aviso.Idade = 99.f; Jogador->Reiniciar(); Rival->Reiniciar(); Efeitos->Limpar(); Fogo->Limpar(); Metal->Limpar(); Arena->Reiniciar(); if (Luta->nova) { Pedras->Limpar(); Destrocos->Limpar(); Estruturas->Limpar(); if (Arvores) Arvores->Montar(*Luta); Ruina->Limpar(); } } } // de um round para o outro o cenário continua quebrado: só a luta nova o devolve inteiro
	if (Dt > 0.f && Luta->gelo > FMath::Max(Antes, 0.0) + 0.02) for (int32 i = 0; i < 2; i++) // o impacto vibra no controle de quem bateu e, mais forte, no de quem apanhou
	{
		if (Luta->op.demo || (i == 1 && !Luta->op.dois)) continue;
		const int32 Q = Telas->PadDe[i] == -2 ? (Entrada->bControle ? Entrada->PadUsado : -1) : Telas->PadDe[i]; APlayerController* Pc = Q >= 0 ? UGameplayStatics::GetPlayerController(this, Q) : nullptr; if (!Pc) continue;
		const dk::Est X = Luta->l[i]->estado; const float K = FMath::Clamp(static_cast<float>(Luta->gelo) / 0.16f, 0.25f, 1.f) * (X == dk::Est::atingido || X == dk::Est::arremessado ? 1.f : 0.75f);
		Pc->PlayDynamicForceFeedback(K, 0.06f + static_cast<float>(Luta->gelo) * 0.8f, true, true, true, true);
	}
	const float DtLuta = Antes > 0 ? 0.f : Dt * (Luta->fase == dk::Fase::ko && Luta->lento < 1 ? Luta->lento : 1.0) * Ritmo;
	Jogador->Mostrar(Dt, DtLuta, Luta->entre); Rival->Mostrar(Dt, DtLuta, Luta->entre); Jogador->Pegar(*Rival, Dt, DtLuta); Rival->Pegar(*Jogador, Dt, DtLuta); Jogador->Encostar(*Rival); Rival->Encostar(*Jogador);

	const dk::Lutador* Ascende = nullptr; if (!Luta->cena && Luta->fase == dk::Fase::luta) for (const dk::Lutador* Q : Luta->l) if (Q->estado == dk::Est::transformando && Q->cfg.soberano) Ascende = Q; // a transformação do Soberano, que tem cenário próprio
	const dk::Cena* const Sobe = Luta->cena && Luta->cena->subida.ativo ? Luta->cena.get() : nullptr; // o Último Aviso, que leva o rival pelo mesmo caminho
	const bool bPlaneta = !Luta->cena && (Luta->a.noPlaneta() || Luta->b.noPlaneta()); // a Volta ao Mundo vista do espaço
	if (!bPausado) Dividir(bPronto && Luta->op.dois && !Luta->cena && !FDKPlacar::Transformando(*Luta) && !Luta->choque.ativo && !Luta->troca.ativo && (Luta->fase == dk::Fase::luta || (Luta->fase == dk::Fase::intro && Luta->anunciou)));
	FVector2D Tela(1920, 1080); if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->GetViewportSize(Tela);
	ADKArena::FVista Vistas[2]; const int32 N = bDividida ? 2 : 1;
	for (int32 i = 0; i < N; i++)
	{
		FDKCamera& C = *Cams[i]; if (i) C.TTremor = Cams[0]->TTremor - Dt; C.Atualizar(*Luta, i, Dt, (Tela.Y > 0 ? Tela.X / Tela.Y : 16.0 / 9.0) / N, bDividida); UCameraComponent* Olho = Olhos[i]->GetCameraComponent();
		Olhos[i]->SetActorLocationAndRotation(C.Lugar, C.Giro); Olho->SetFieldOfView(C.Abertura); Borrar(i, (Tela.Y > 0 ? Tela.X / Tela.Y : 16.0 / 9.0) / N, Luta->cena != nullptr || Ascende || bPlaneta); Berrar(i, (Tela.Y > 0 ? Tela.X / Tela.Y : 16.0 / 9.0) / N); // nas cenas a câmera e os lutadores pulam de lugar: sem borrão
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, i); if (C.bCortou && PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
		Focar(C, *Olho, Real, bPlaneta || (Ascende && Ascende->naOrbita()) || (Sobe && C.Abertura >= 34.f));
		Vistas[i] = { C.Lugar, DK::Lugar(Luta->fase == dk::Fase::ko && Luta->vencedor ? Luta->vencedor->alvo->pos : Luta->l[i]->pos) };
	}
	const float DtFx = Antes > 0 ? Dt * 0.3f : DtLuta; const FDKCamera& C0 = *Cams[0]; Som->Ouvir(C0.Lugar, Cams[N - 1]->Lugar); Visao->Olhar(*Luta, C0.Lugar, C0.Giro.Vector(), C0.Abertura, C0.bCortou);
	Luta->tremor *= FMath::Exp(-DtFx * 6.0); Efeitos->Clarao *= FMath::Exp(-FMath::Min(Dt, 0.05f) * 5.f);
	FDKOrbita Orbita; const FDKOrbita* const Fora = bPlaneta || Sobe || (Ascende && Ascende->naOrbita()) ? &Orbita : nullptr; if (bPlaneta) { Orbita.bVolta = true; Orbita.Centro = DK::Lugar(dk::Cena::longe()); Orbita.Olho = C0.Lugar; Orbita.Sol = FVector(-0.62, 0.62, 0.48).GetSafeNormal(); Orbita.T = GetWorld()->GetTimeSeconds(); } else if (Sobe) { const auto& X = Sobe->subida; Orbita.Centro = C0.Lugar; Orbita.Sol = DK::Dir(X.sol).GetSafeNormal(); Orbita.T = static_cast<float>(X.t); Orbita.Altura = static_cast<float>(FMath::Lerp(X.antes, X.altura, Luta->entre)); Orbita.Carga = static_cast<float>(X.carga); }
	else if (Fora) { Orbita.Centro = C0.Lugar; Orbita.Sol = DK::Dir(Ascende->solDaCena()).GetSafeNormal(); Orbita.T = static_cast<float>(Ascende->t - Luta->R.soberEspaco); Orbita.Altura = static_cast<float>(Ascende->altura()); Orbita.Carga = static_cast<float>(Ascende->cargaSolar()); }
	Orbita.Dia = ADKArena::SolDoDia(); Orbita.bNoite = Luta->praca; Orbita.Furo = FMath::Lerp(0.07f, 0.55f, FMath::SmoothStep(0.03f, 0.2f, Orbita.Altura));
	bool bChuva = Luta->cena && Luta->cena->qual == dk::Cena::tempestade; for (const dk::Lutador* Q : Luta->l) bChuva |= !Q->cfg.transforma.empty() && !Q->cfg.chamas && !Q->cfg.soberano && !Q->cfg.lendario && !Q->cfg.portoes && !Q->cfg.metal && (Q->estado == dk::Est::transformando || Q->transformado()); // a tempestade do Boris: fecha o céu, chove e molha o chão enquanto ele estiver transformado
	{
		/* o banco de nuvens que o Dedos fura quando sai do planeta: junta quando a cena abre, o estrondo do salto abre o buraco, e depois elas se desfazem devagar. As do temporal do Boris juntam na transformação, ficam até ela acabar e se abrem para a pedra do Ultimate passar */
		float QuerFuro = -1.f; if (Luta->cena) QuerFuro = static_cast<float>(Luta->cena->nuvens); else if (Ascende) { const float T0 = static_cast<float>(Ascende->t - Luta->R.soberPunho) - 0.52f; QuerFuro = T0 <= 0.f ? 0.f : 0.6f * (1.f - FMath::Exp(-T0 * 1.6f)); }
		if (Nuvem <= 0.f) { Furo = 0.f; OndeFuro = FVector2f::ZeroVector; bTemporal = false; } if (bChuva) bTemporal = true;
		if (QuerFuro >= 0.f) { Nuvem = FMath::Min(1.f, Nuvem + Dt / 0.7f); Furo = QuerFuro; OndeFuro = Luta->cena ? FVector2f(Luta->cena->furo.x, Luta->cena->furo.z) : FVector2f::ZeroVector; }
		else if (bChuva) { Nuvem = FMath::Min(1.f, Nuvem + Dt / 3.f); Furo = FMath::Max(0.f, Furo - Dt * 0.12f); } else if (Luta->fase == dk::Fase::intro) Nuvem = 0.f; else if (Nuvem > 0.f) { Nuvem = FMath::Max(0.f, Nuvem - Dt / (bTemporal ? 6.f : 14.f)); Furo += Dt * 0.03f; }
		Arena->Nublar(FMath::SmoothStep(0.f, 1.f, Nuvem), Furo, OndeFuro, bTemporal);
	}
	Arena->AbrirVista(*Visao); Cena->Visao = Visao.Get(); Cena->Mostrar(Luta->cena.get(), Luta->entre, Fora); if (const FVector P = C0.Lugar; !Luta->b.cfg.sombra.empty() && !(Luta->cena && !Luta->cena->visivel[1])) for (int32 l : { 1, -1 }) // os olhos do chefão, em brasa quando estão de frente para a câmera
	{
		const FVector O = Rival->Olho(l), D = P - O; if (FVector::DotProduct(D, Rival->GetActorForwardVector()) > 0) Efeitos->Ponto(FVector3f((O + D * FMath::Min(0.3, 9.0 / FMath::Max(D.Size(), 1.0))) / 100), DK::Cor(Luta->b.cfg.corRaio), 0.16f);
	}
	{ const bool bOutra = bPronto ? Luta->praca : GFrameCounter / 40 % 2 == 0; Arena->Escolher(bOutra); Ruina->Asfalto(bOutra, bPronto && Luta->lava.ativo); } // no preparo, as duas arenas
	if (bPronto) Ruina->Mostrar(*Luta, DtFx); else Ruina->Aquecer(C0.Lugar, C0.Giro.Vector()); Arena->Arrasar(*Luta, !bPronto && GFrameCounter / 40 % 4 == 0); Arena->Fim(bPronto ? Luta->lava.ativo && !Luta->lava.soChao : GFrameCounter / 20 % 2 == 0); // no preparo mostra os dois cenários, para nada engasgar na hora da destruição
	if (const dk::Cena* Q = Luta->cena.get(); Q && Q->qual == dk::Cena::tengai && Q->visivel[Q->a.lado]) Efeitos->Livrar(FVector3f(C0.Lugar / 100.0), FVector3f(DK::Lugar(Q->a.pos) / 100.0) + FVector3f(0, 0, 0.95f)); // a fumaça da batida nunca tampa o Boris
	if (const dk::Cena* Q = Luta->cena.get(); Q && Visao->bForte) for (const FDKVisao::FGente& G : Visao->Gente) // nem a poeira e a fumaça tampam quem aparece num Ultimate. Param um metro antes dele: o pó dos pés e a cinza que sai do corpo ficam
	{
		const FVector3f De(C0.Lugar / 100.0), D = FVector3f(G.Meio) - De; if (const float S = D.Size(); S > 1.5f && S < 25.f) Efeitos->Livrar(De, De + D * ((S - 1.f) / S), Q->qual == dk::Cena::aco ? 0.f : 0.1f);
	}
	if (!Luta->cena && Luta->fase == dk::Fase::luta) for (const dk::Lutador* Q : Luta->l) Efeitos->Livrar(FVector3f(C0.Lugar / 100.0), FVector3f(DK::Lugar(Q->pos) / 100.0) + FVector3f(0, 0, 1.2f), Q->estado == dk::Est::transformando ? 0.f : 0.2f); // pó e fumaça nunca escondem quem está lutando
	Efeitos->Visao = (Visao->bForte || Visao->Berra) && Visao->bPerto ? Visao.Get() : nullptr;
	Efeitos->Tiros(*Luta, DtLuta); if (!bPronto) { Efeitos->Aquecer(C0.Lugar, C0.Giro.Vector()); Cena->Aquecer(C0.Lugar, C0.Giro.Vector()); } Efeitos->Olho = C0.Lugar; Efeitos->Atualizar(DtFx);
	float QuerBreu = 0.f; for (const dk::Lutador* Q : Luta->l) QuerBreu = FMath::Max(QuerBreu, Q->cfg.soberano ? 0.f /* o Dedos não puxa tempestade: o céu dele fica na cor de sempre */ : Q->cfg.metal ? (Q->estado == dk::Est::transformando ? 0.45f : 0.f) /* uma sombra curta, enquanto o ferro sobe */ : Q->cfg.chamas ? (Q->estado == dk::Est::transformando ? (Q->t < Luta->R.solAcende ? 0.7f : 0.25f) : Q->solar() ? 0.1f : 0.f) /* escurece só para o sol dele nascer */ : Q->estado == dk::Est::transformando ? (Q->cfg.lendario ? (Q->t < Luta->R.lendaTroca ? 0.9f : 0.6f) : 1.f) : Q->lendario() ? 0.15f : Q->transformado() ? 0.5f : 0.f);
	Breu += (QuerBreu - Breu) * DK::Amort(3.f, FMath::Min(Dt, 0.1f)); if (FMath::Abs(QuerBreu - Breu) < 0.01f) Breu = QuerBreu;
	Pedras->Mostrar(*Luta, DtFx, *Visao); if (!bPronto) Pedras->Aquecer(C0.Lugar, C0.Giro.Vector());
	Destrocos->Andar(DtFx, Arena->NaPraca() && !(Luta->cena && Luta->cena->espaco != dk::Espaco::nenhum && Luta->cena->espaco != dk::Espaco::noite) && !Fora, Luta->cena ? Luta->cena->ritmoDaQueda() : 1.0, Visao.Get()); if (!bPronto) Destrocos->Aquecer(C0.Lugar, C0.Giro.Vector());
	Estruturas->Andar(*Luta, DtFx, Arena->NaPraca() && !(Luta->cena && Luta->cena->espaco != dk::Espaco::nenhum && Luta->cena->espaco != dk::Espaco::noite) && !Fora, Luta->cena ? Luta->cena->ritmoDaQueda() : 1.f, Visao.Get()); if (!bPronto) Estruturas->Aquecer(C0.Lugar, C0.Giro.Vector());
	if (Arvores) Arvores->Mostrar(*Luta, DtFx, *Visao);
	Arena->Retratar(!Ascende || Ascende->naOrbita() ? 0.f : Ascende->t < Luta->R.soberRaio ? 1.f : FMath::Clamp(static_cast<float>(Luta->R.soberPrep - Ascende->t) / 0.8f, 0.f, 1.f), FMath::Min(Dt, 0.1f)); // no close da transformação quem ilumina o rosto é a luz da cena
	Arena->Molhar(bChuva, FMath::Min(Dt, 0.1f)); Arena->Luz(Luta->cena.get(), Breu, Luta->lava.ativo && !Luta->lava.soChao ? &Luta->lava.centro : nullptr, Fora); Arena->Atualizar(*Luta, MakeArrayView(Vistas, N), *Visao);
	if (!bPronto) Chuva->Aquecer(); else if (Luta->fase == dk::Fase::intro && !bChuva) Chuva->Parar(); else
	{
		const dk::Cena* const C = Luta->cena.get(); const bool bLonge = Fora || (C && C->espaco != dk::Espaco::nenhum && C->espaco != dk::Espaco::noite); bool bEsconde = bLonge;
		if (C && C->meteoros[0].ativo) { const auto& M = C->meteoros[0]; const dk::V O = DK::DeLugar(C0.Lugar); const double L2 = FMath::Square(O.x - M.p.x) + FMath::Square(O.z - M.p.z), R2 = M.r * M.r; if (L2 < R2 && M.p.y - FMath::Sqrt(R2 - L2) < 60) bEsconde = true; } // debaixo da pedra do Tengai Shinsei não chove
		Chuva->Mostrar(bChuva, Dt, DtFx, bEsconde, Arena->CorDaChuva()); Som->Chover(bLonge ? 0.f : Chuva->Nivel() * (bEsconde ? 0.5f : 1.f) * (bPausado ? 0.3f : 1.f)); // no espaço não se ouve; debaixo da pedra ela cai em volta
	}
	{
		FVector Onde[2] = { C0.Lugar, Cams[N - 1]->Lugar }; if (!bPronto) Fogo->Mancha(FVector3f((C0.Lugar + C0.Giro.Vector() * 400.0) / 100.0), 0.3f, 0.f); // no preparo, uma chama atrás do aviso
		Fogo->bDoMario = !Luta->cena || Luta->cena->a.cfg.chamas; Metal->Mostrar(*Luta, MakeArrayView(Onde, N)); if (!bPronto) Metal->Aquecer(C0.Lugar, C0.Giro.Vector()); Fogo->Mostrar(*Luta, DtFx, MakeArrayView(Onde, N)); // por último: já com as câmeras deste quadro
	}
	Som->Reger(*this); Som->Tick(Real);
	if (Telas) Telas->Placar.Passo(*this, bPausado ? 0.f : Dt);
}
