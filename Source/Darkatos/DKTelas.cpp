#include "DKTelas.h"
#include "DKCamera.h"
#include "Framework/Application/SlateApplication.h"
#include "DKEfeitos.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKSom.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	std::vector<std::string> Ids() { std::vector<std::string> V; for (const dk::Ficha& F : DK::Dados()->fichas) V.push_back(F.id); return V; }
	int32 Numero(const FString& Id) { const auto& F = DK::Dados()->fichas; for (int32 i = 0; i < int32(F.size()); i++) if (DK::Texto(F[i].id) == Id) return i; return 0; }
	double Sorte() { return FMath::FRand(); }
	FString Virgulas(const TCHAR* S) { return FString::Printf(TEXT("◂ %s ▸"), S); }
}

FDKTelas::FDKTelas(ADKModo* M) : Modo(M), E(M->Entrada)
{
	Aj.Abrir(); P[0] = Numero(Aj.P[0]); P[1] = Numero(Aj.P[1]); Par[0] = Numero(Aj.Par[0]); Par[1] = Numero(Aj.Par[1]); Cur = P[0]; Subida.abre(DK::Simples(Aj.Torre), Ids());
}

int32 FDKTelas::Elenco() const { return DK::Dados()->fichas.size(); }
FString FDKTelas::Nome(int32 i) const { return i >= 0 && i < Elenco() ? DK::Texto(DK::Dados()->fichas[i].nome) : FString(TEXT("Sorteio")); }
void FDKTelas::Som(const TCHAR* N) { Modo->Som->Tocar(N); }
EDKJanela FDKTelas::Janela() const { return bOpcoes ? EDKJanela::Opcoes : bPainel ? EDKJanela::Painel : bFim ? EDKJanela::Fim : TelaTorre ? EDKJanela::Torre : bMenu ? EDKJanela::Menu : EDKJanela::Nenhuma; }

void FDKTelas::Focar(EDKJanela J, int32 Id, bool bSom) { int32& F = Foco(J); if (F == Id) return; F = Id; if (bSom) Som(TEXT("menu")); }

/* ===== caminho entre as telas ===== */
void FDKTelas::AbrirMenu(int32 Qual)
{
	bMenu = true; bPainel = bOpcoes = bFim = bLutaDaTorre = false; TelaTorre = 0; if (Qual < 0) bDois = bDupla = false; Modo->Parar(); IrEtapa(Qual);
}
void FDKTelas::IrEtapa(int32 Qual)
{
	if (Qual < 0 && Etapa >= 0) { if (Modo->Palco) Modo->Palco->NovaDupla(false); }
	Etapa = Qual; Vez = 0; Cur = P[0]; if (Qual < 0) { Foco(EDKJanela::Menu) = 0; MarcaT = 1.f; Marca = MarcaDe = 0.f; }
}
int32 FDKTelas::LugarNoMenu(int32 Id) { const TArray<FDKItem> L = Itens(EDKJanela::Menu); const int32 i = L.IndexOfByPredicate([Id](const FDKItem& I) { return I.Id == Id; }); return FMath::Max(0, i); }
void FDKTelas::AbrirModo(bool bDoisJogadores, bool bTorre, bool bTreino, bool bDuplas)
{
	bDois = bDoisJogadores; bEscolhaTorre = bTorre; bDupla = bDuplas;
	if (bTreino) { if (!Treino()) Aj.NivelLuta = Aj.Nivel; Aj.Nivel = TEXT("treino"); } else if (Treino()) Aj.Nivel = Aj.NivelLuta;
	IrEtapa(0);
}
/** muda quem está marcado; a tela mostra na hora e o busto troca logo depois */
void FDKTelas::Apontar(int32 i) { if (i == Cur) return; Cur = i; Som(TEXT("menu")); }

void FDKTelas::Confirmar()
{
	const int32 L = Etapa; if (L < 0 || L > 1) return;
	if (bDupla && Vez == 1)
	{
		if (Cur == P[L]) { Som(TEXT("falhou")); return; } // o parceiro é sempre outro
		int32 Q = Cur; while (Q >= Elenco() || Q == P[L]) Q = FMath::RandHelper(Elenco());
		Som(TEXT("escolhe")); Par[L] = Q; Aj.Par[L] = DK::Texto(DK::Dados()->fichas[Q].id); Modo->Som->Narrar(Aj.Par[L]); Aj.Guardar(); Modo->Efeitos->Clarao = FMath::Max(Modo->Efeitos->Clarao, 0.35f); Vez = 0;
		if (L == 0) { Etapa = 1; Cur = P[1]; return; } Etapa = 2; ListarControles(); Foco(EDKJanela::Menu) = 210; return;
	}
	Som(TEXT("escolhe")); P[L] = Cur < Elenco() ? Cur : FMath::RandHelper(Elenco()); Aj.P[L] = DK::Texto(DK::Dados()->fichas[P[L]].id); Modo->Som->Narrar(Aj.P[L]); Aj.Guardar(); Modo->Efeitos->Clarao = FMath::Max(Modo->Efeitos->Clarao, 0.35f);
	if (bDupla) { Vez = 1; Cur = Par[L] != P[L] ? Par[L] : (P[L] + 1) % Elenco(); return; }
	if (L == 0 && bEscolhaTorre) { Subida = dk::Subida(); AbrirTorre(1); return; }
	if (L == 0) { Etapa = 1; Cur = P[1]; return; }
	if (Treino() && !bDois) { MostrarVS(Pedido()); return; }
	Etapa = 2; ListarControles(); Foco(EDKJanela::Menu) = 210;
}
void FDKTelas::Voltar()
{
	if (Etapa < 0 || Etapa > 2) return; Som(TEXT("volta"));
	if (bDupla && Etapa < 2 && Vez == 1) { Vez = 0; Cur = P[Etapa]; return; }
	if (Etapa == 0) IrEtapa(-1); else { Etapa--; Vez = bDupla ? 1 : 0; Cur = bDupla ? Par[Etapa] : P[Etapa]; }
}
void FDKTelas::MudarNivel(int32 D)
{
	if (Treino() || bDois || bEscolhaTorre) return; static const TCHAR* N[] = { TEXT("facil"), TEXT("normal"), TEXT("dificil") };
	int32 i = 0; while (i < 2 && Aj.Nivel != N[i]) i++; Aj.Nivel = N[(i + D + 3) % 3]; Som(TEXT("menu")); Aj.Guardar();
}

dk::Opcoes FDKTelas::Pedido() const
{
	dk::Opcoes Op; Op.p1 = DK::Dados()->fichas[P[0]].id; Op.p2 = DK::Dados()->fichas[P[1]].id; Op.nivel = DK::Simples(Aj.Nivel); Op.rounds = Aj.Rounds; Op.tempo = Aj.Tempo; Op.dois = bDois; Op.kiInfinito = Aj.bKiInfinito; Op.camLivre = Aj.bCamLivre; Op.semVoo = !Aj.bVooAuto; if (!FDKAjustes::Teste()) Op.arena = DK::Simples(Aj.Arena); Op.conversa = Op.troca = true; UsarTreino(Op);
	if (bDupla && !bLutaDaTorre) { Op.p1b = DK::Dados()->fichas[Par[0]].id; Op.p2b = DK::Dados()->fichas[Par[1]].id; Op.rounds = 1; Op.tempo = Aj.TempoDupla; }
	if (bLutaDaTorre) Subida.prepara(Op);
	return Op;
}
void FDKTelas::UsarTreino(dk::Opcoes& Op) const
{
	static const double Forca[] = { 0, 2, 6.3, 8.5 }, Vel[] = { 1, 0.5, 0.25 }; Op.rival = static_cast<dk::RivalTreino>(Aj.TreinoRival); Op.forcaChoque = Forca[Aj.TreinoForca]; Op.vel = Vel[Aj.TreinoVel];
}
void FDKTelas::MudarCamera(bool bLivre, bool bAvisa)
{
	Aj.bCamLivre = Modo->Luta->op.camLivre = bLivre; Aj.Guardar(); if (bAvisa) { Som(TEXT("menu")); E->Aviso = bLivre ? TEXT("Câmera livre") : TEXT("Câmera no rival"); E->AvisoEm = FPlatformTime::Seconds(); }
}
void FDKTelas::MudarVoo(bool bAuto, bool bAvisa)
{
	if (bAvisa && !Modo->Luta->op.dois && !Modo->Luta->a.cfg.voa) { E->Aviso = DK::Texto(Modo->Luta->a.cfg.nome) + TEXT(" não voa: ele pula"); E->AvisoEm = FPlatformTime::Seconds(); return; }
	Aj.bVooAuto = bAuto; Modo->Luta->op.semVoo = !bAuto; Aj.Guardar(); if (bAvisa) { Som(TEXT("menu")); E->Aviso = bAuto ? TEXT("Voo automático ligado") : TEXT("Voo automático desligado"); E->AvisoEm = FPlatformTime::Seconds(); }
}
void FDKTelas::Reposicionar() { if (Modo->Luta->voltarAoLugar()) { Som(TEXT("escolhe")); for (int32 i = 0; i < 2; i++) Modo->Cams[i]->Zerar(i); } }
/** recomeça o Treino já fazendo o que foi pedido */
void FDKTelas::Provar(dk::Prova Qual) { UltimaProva = static_cast<int32>(Qual); bPainel = bOpcoes = false; LigarEntradas(); Modo->Comecar(); Modo->Luta->provar(Qual, LadoProva); }
void FDKTelas::MostrarVS(const dk::Opcoes& Op) { bMenu = true; TelaTorre = 0; Etapa = 3; TempoVS = 0.f; Modo->Efeitos->Clarao = FMath::Max(Modo->Efeitos->Clarao, 0.35f); Modo->Montar(Op); }

/* ===== controles de cada jogador ===== */
void FDKTelas::ListarControles()
{
	TArray<FString> L; const int32 N = E->Ligados(); if (N >= 2) L.Append({ TEXT("cc"), TEXT("cd") }); if (N >= 1) L.Append({ TEXT("tc"), TEXT("ct") }); L.Add(TEXT("tt"));
	if (!bControlesNaMao || !L.Contains(Controles)) { Controles = L[0]; bControlesNaMao = false; }
}
void FDKTelas::LigarEntradas()
{
	dk::Partida& L = *Modo->Luta; using M = dk::Entrada::Mapa; M Mapa[2] = { M::inteiro, M::nenhum }; PadDe[0] = -2; PadDe[1] = -1;
	if (L.op.dois)
	{
		const int32 A = E->Lugar(0), B = E->Lugar(1); PadDe[0] = -1;
		if (Controles == TEXT("tt")) { Mapa[0] = M::j1; Mapa[1] = M::j2; } else if (Controles == TEXT("tc")) PadDe[1] = A; else if (Controles == TEXT("ct")) { Mapa[0] = M::nenhum; Mapa[1] = M::inteiro; PadDe[0] = A; }
		else { Mapa[0] = M::nenhum; const bool b = Controles == TEXT("cd"); PadDe[0] = b ? B : A; PadDe[1] = b ? A : B; }
	}
	for (int32 i = 0; i < 2; i++) { L.entradas[i].usarMapa(Mapa[i]); L.entradas[i].classico = Aj.bClassico; bTeclado[i] = Mapa[i] != M::nenhum; const int32 Q = PadDe[i] == -2 ? E->PadUsado : PadDe[i]; L.entradas[i].pad = Q >= 0 ? E->Pads[Q].C : dk::Controle(); L.entradas[i].prender(); }
}
int32 FDKTelas::DonoDoTeclado() const { return bTeclado[0] || !bTeclado[1] ? 0 : 1; }
/** um controle ligou ou caiu */
void FDKTelas::PadsMudaram()
{
	if (bMenu) { ListarControles(); return; } if (bFim || Modo->Luta->op.demo) return;
	if (!E->Cairam) CaiuDe = -1; // ligou de novo antes de a pausa abrir
	if (!Modo->Luta->op.dois) { if (E->bCaiuEmUso) CaiuDe = 0; return; }
	for (int32 i = 0; i < 2; i++) if (PadDe[i] >= 0 && !E->Pads[PadDe[i]].C.ligado)
	{
		if (E->Cairam & (1 << PadDe[i])) CaiuDe = i;
		int32 Novo = -1; for (int32 k = 0; k < FDKEntrada::MaxPads; k++) if (E->Pads[k].C.ligado && k != PadDe[1 - i]) Novo = k;
		if (Novo >= 0) PadDe[i] = Novo; // outro controle ligado assume, mas a luta espera do mesmo jeito
	}
}
void FDKTelas::ComecarLuta() { bMenu = bFim = bPainel = bOpcoes = false; TelaTorre = 0; Etapa = 3; LigarEntradas(); Modo->Comecar(); }

/* ===== pausa, resultado ===== */
void FDKTelas::Pausar(bool bSim, int32 Quem, bool bCaiu)
{
	if (bSim == Modo->bPausado) return; Modo->bPausado = bSim; Som(bSim ? TEXT("escolhe") : TEXT("volta")); for (dk::Entrada& X : Modo->Luta->entradas) X.limpar();
	if (!bSim) { bPainel = bOpcoes = false; for (int32 i = 0; i < 2; i++) { const int32 Q = PadDe[i] == -2 ? E->PadUsado : PadDe[i]; if (Q >= 0) Modo->Luta->entradas[i].pad = E->Pads[Q].C; Modo->Luta->entradas[i].prender(); } return; }
	CombosDe = Quem; VerPad = Modo->Luta->op.dois ? (PadDe[Quem] >= 0 ? 1 : 0) : -1; E->SegurarMenu(); AbrirPainel(bCaiu ? TEXT("Controle desconectado") : TEXT("Jogo pausado"), true);
}
void FDKTelas::AbrirPainel(const FString& Titulo, bool bCombos) { TituloPainel = Titulo; bAbaTreino = bCombos && Modo->bPausado && Modo->Luta->treino; bAbaCombos = bCombos && !bAbaTreino; bPainel = true; VoltarAoAlto(); Foco(EDKJanela::Painel) = bAbaTreino ? 80 + (UltimaProva ? UltimaProva : static_cast<int32>(dk::Prova::especial)) : bMenu ? LISTA : 20; /* quem acabou de testar repete com um aperto */ if (bMenu) { VerPad = -1; CombosDe = 0; } }
void FDKTelas::FecharPainel() { bPainel = false; }
void FDKTelas::Continuar() { if (Modo->bPausado) Pausar(false); else FecharPainel(); }
void FDKTelas::SairDaLuta() { const bool bT = bLutaDaTorre; Modo->bPausado = false; AbrirMenu(-1); if (bT) AbrirTorre(2); }
void FDKTelas::AbrirOpcoes() { bOpcoes = true; Foco(EDKJanela::Opcoes) = 40; }
void FDKTelas::MexerVolume(int32 i, float V)
{
	V = FMath::Clamp(FMath::RoundToInt(V * 20) / 20.f, 0.f, 1.f); if (V == Aj.Vol[i]) return; Aj.Vol[i] = V; Modo->Som->Volumes(Aj.Vol); Aj.Guardar();
	if (i < 2) Som(TEXT("punho")); else if (i == 2) { Modo->Som->CalarVozes(); Modo->Som->Narrar(TEXT("prontos")); }
}
void FDKTelas::Encerrar()
{
	const dk::Partida& L = *Modo->Luta; bFim = true; E->SegurarMenu(); Foco(EDKJanela::Fim) = 30; const bool bEu = L.vencedor == &L.a; const int32 Andar = Subida.andar + 1;
	BotaoFim = TEXT("Revanche"); TituloFim = L.op.demo ? DK::Texto(L.vencedor->cfg.nome) + TEXT(" venceu!") : L.op.dois ? (bEu ? TEXT("Jogador 1 venceu!") : TEXT("Jogador 2 venceu!")) : bEu ? TEXT("Você venceu!") : TEXT("Você perdeu");
	if (bLutaDaTorre)
	{
		const bool bChefe = Subida.noChefe(); Subida.resultado(bEu); Aj.Torre = DK::Texto(Subida.guarda()); Aj.Guardar();
		TituloFim = !bEu ? FString(TEXT("Você caiu")) : bChefe ? FString(TEXT("Você venceu o chefão!")) : FString::Printf(TEXT("Andar %d vencido!"), Andar); BotaoFim = !bEu ? TEXT("Tentar de novo") : bChefe ? TEXT("Chegar ao topo") : TEXT("Subir"); bVaiSubir = bEu;
	}
	TextoFim = L.vitAlvo > 1 ? FString::Printf(TEXT("Rounds: %d a %d. "), L.vit[0], L.vit[1]) : FString();
	auto D = [&](int32 i) { return FMath::RoundToInt(L.l[i]->stats.dano); }; auto C = [&](int32 i) { return L.l[i]->stats.maiorCombo; };
	if (L.op.dois) TextoFim += FString::Printf(TEXT("J1 %s: maior combo %d, dano %d. J2 %s: maior combo %d, dano %d."), *DK::Texto(L.a.cfg.nome), int32(C(0)), int32(D(0)), *DK::Texto(L.b.cfg.nome), int32(C(1)), int32(D(1)));
	else TextoFim += FString::Printf(TEXT("Seu maior combo: %d golpes. Dano causado: %d."), int32(C(0)), int32(D(0)));
}
void FDKTelas::Revanche() { if (bLutaDaTorre && bVaiSubir) { AbrirMenu(-1); AbrirTorre(2, true); } else ComecarLuta(); }

/* ===== torre ===== */
void FDKTelas::AbrirTorre(int32 Tela, bool bSubiu)
{
	bMenu = true; TelaTorre = Tela; bVaiSubir = false; const int32 N = Subida.ativa() ? Subida.total() : 1; Sobe = FMath::Min(Subida.andar, N - 1);
	if (Tela == 1) { Foco(EDKJanela::Torre) = 61; for (int32 i = 0; i < 3; i++) Ofertas[i].comeca(Ids(), DK::Dados()->fichas[P[0]].id, dk::torres()[i].id, Sorte); } else { Foco(EDKJanela::Torre) = 70; TSobe = bSubiu ? 0.f : 9.f; bSomSobe = bSubiu; if (bSubiu && !Subida.venceu()) Sobe -= 1; }
}
void FDKTelas::EscolherTorre(const FString& Id) { for (const dk::Subida& O : Ofertas) if (O.tipo == DK::Simples(Id)) Subida = O; Aj.Torre = DK::Texto(Subida.guarda()); Aj.Guardar(); AbrirTorre(2); TDesce = 0.f; }
void FDKTelas::LutarNaTorre() { bDois = false; bLutaDaTorre = true; MostrarVS(Pedido()); }
void FDKTelas::VoltarDaTorre()
{
	if (Subida.ativa() && Subida.venceu()) Subida = dk::Subida(); TelaTorre = 0;
	if (!Subida.ativa() && bEscolhaTorre) AbrirModo(false, true, false); else { IrEtapa(-1); Foco(EDKJanela::Menu) = 2; Marca = MarcaDe = LugarNoMenu(2); }
}

/* ===== o que dá para escolher em cada tela ===== */
void FDKTelas::MenuInicial(TArray<FDKItem>& L)
{
	static const TCHAR* N[] = { TEXT("Lutar"), TEXT("2 Jogadores"), TEXT("Torre"), TEXT("Treino"), TEXT("Controles"), TEXT("Opções"), TEXT("Sair do jogo"), TEXT("Duplas") };
	int32 Fila = 0; for (const int32 i : { 0, 1, 7, 2, 3, 4, 5, 6 })
	{
		FDKItem I; I.Id = i; I.X = 60.f; I.Y = 334.f + 68.f * Fila++; I.W = 480.f; I.H = 63.f; I.Estilo = EDKEstilo::Lista; I.Texto = N[i];
		I.Ok = [this, i] { switch (i) { case 0: AbrirModo(false, false, false); break; case 1: AbrirModo(true, false, false); break; case 2: if (Subida.ativa()) AbrirTorre(2); else AbrirModo(false, true, false); break; case 3: AbrirModo(false, false, true); break; case 4: AbrirPainel(TEXT("Controles"), false); break; case 5: AbrirOpcoes(); break; case 7: AbrirModo(false, false, false, true); break; default: UKismetSystemLibrary::QuitGame(Modo, nullptr, EQuitPreference::Quit, false); } };
		L.Add(I);
	}
}
void FDKTelas::Grade(TArray<FDKItem>& L)
{
	/* uma fileira só, com o sorteio no fim; se o elenco crescer, as placas estreitam */
	const int32 N = Elenco() + 1; const float Vao = 16, W = FMath::Min(182.f, (Larg - 150 + Vao) / N - Vao);
	for (int32 i = 0; i < N; i++)
	{
		FDKItem I; I.Id = 100 + i; I.X = Larg / 2 - (N * (W + Vao) - Vao) / 2 + i * (W + Vao); I.Y = 788; I.W = W; I.H = 206; I.Estilo = EDKEstilo::Celula;
		I.Ok = [this, i] { Cur = i; Confirmar(); };
		L.Add(I);
	}
}
void FDKTelas::OpcoesDaLuta(TArray<FDKItem>& L)
{
	float Y = 174.8f; const float X = Larg / 2 - 228, D = bDois ? 5.f : 10.f;
	auto Poe = [&](int32 Id, const FString& T, TFunction<void(int32)> Lado) { FDKItem I; I.Id = Id; I.X = X; I.Y = Y + 26.3f; I.W = 456; I.H = 46; I.Estilo = EDKEstilo::Opcao; I.Texto = Virgulas(*T); I.Lado = Lado; I.Ok = [Lado] { Lado(1); }; L.Add(I); Y += 72.3f; };
	if (bDois)
	{
		static const TCHAR* C[] = { TEXT("cc"), TEXT("cd"), TEXT("tc"), TEXT("ct"), TEXT("tt") }; static const TCHAR* N[] = { TEXT("Controle 1 e controle 2"), TEXT("Controle 2 e controle 1"), TEXT("Teclado e controle"), TEXT("Controle e teclado"), TEXT("Dois no teclado") };
		int32 k = 0; while (k < 4 && Controles != C[k]) k++;
		Poe(200, N[k], [this, k](int32 d) { const int32 Ini = E->Ligados() >= 2 ? 0 : E->Ligados() == 1 ? 2 : 4, T = 5 - Ini; Controles = C[Ini + (k - Ini + d + T) % T]; bControlesNaMao = true; }); Y += E->Ligados() ? 42.6f : 59.4f;
	}
	if (bDupla) { Poe(205, bDois ? TEXT("Outro jogador") : TEXT("Computador"), [this](int32) { bDois = !bDois; ListarControles(); }); Y += D; }
	else { Poe(201, DKOpcao::Mostra(DKOpcao::Rounds, Aj.Rounds), [this](int32 d) { Aj.Rounds = DKOpcao::Vizinho(DKOpcao::Rounds, Aj.Rounds, d); Aj.Guardar(); }); Y += D; }
	int32& Tempo = bDupla ? Aj.TempoDupla : Aj.Tempo; Poe(202, DKOpcao::Mostra(DKOpcao::Tempo, Tempo), [this, &Tempo](int32 d) { Tempo = DKOpcao::Vizinho(DKOpcao::Tempo, Tempo, d); Aj.Guardar(); }); Y += D;
	Poe(203, Aj.Arena == TEXT("praca") ? TEXT("Praça Sete") : TEXT("Ilha"), [this](int32) { Aj.Arena = Aj.Arena == TEXT("praca") ? TEXT("ilha") : TEXT("praca"); Aj.Guardar(); }); Y += D;
	FDKItem I; I.Id = 210; I.X = X; I.Y = Y + 6; I.W = 456; I.H = 54; I.Estilo = EDKEstilo::Comecar; I.Texto = TEXT("Começar a luta"); I.Ok = [this] { MostrarVS(Pedido()); }; L.Add(I);
}
void FDKTelas::Rodape(TArray<FDKItem>& L)
{
	const bool bPad = E->bControle, bPS = MarcaPS(); FDKLetra T; T.Fonte = EDKFonte::RajdhaniForte; T.Tam = 18;
	auto Poe = [&](int32 Id, const FString& S, float X, bool bDireita, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.W = FDKPincel::Mede(S, T) + 30; I.X = bDireita ? X - I.W : X; I.Y = 1029.5f; I.H = 40; I.Estilo = EDKEstilo::Rodape; I.Texto = S; I.Ok = Ok; I.bForaDoFoco = true; L.Add(I); return I.W; };
	if (!bDois && !bEscolhaTorre && !Treino()) { const float W = Poe(300, bPad ? bPS ? TEXT("◂ L1") : TEXT("◂ LB") : TEXT("◂ Q"), 22, false, [this] { MudarNivel(-1); }); Poe(301, bPad ? bPS ? TEXT("R1 ▸") : TEXT("RB ▸") : TEXT("E ▸"), 22 + W + 8 + 78 + 8, false, [this] { MudarNivel(1); }); L[L.Num() - 1].bGira = L[L.Num() - 2].bGira = true; }
	Poe(302, bPad ? bPS ? TEXT("△ Controles") : TEXT("Y Controles") : TEXT("Controles"), Larg - 22, true, [this] { AbrirPainel(TEXT("Controles"), false); });
}
void FDKTelas::ItensTorre(TArray<FDKItem>& L)
{
	const float Cx = Larg / 2;
	if (TelaTorre == 1)
	{
		const float Vao = FMath::Min(440.f, (Larg - 330) / 2); for (int32 i = 0; i < 3; i++) { FDKItem I; I.Id = 60 + i; I.X = Cx - 150 + Vao * (i - 1); I.Y = 210; I.W = 300; I.H = 690; I.Estilo = EDKEstilo::Carta; I.Texto = DK::Texto(dk::torres()[i].nome); I.Ok = [this, i] { EscolherTorre(DK::Texto(dk::torres()[i].id)); }; L.Add(I); }
		auto Gira = [&](int32 Id, float X, const TCHAR* S, TFunction<void(int32)> Lado) { FDKItem I; I.Id = Id; I.X = X; I.Y = 948; I.W = 240; I.H = 46; I.Estilo = EDKEstilo::Torre; I.Texto = Virgulas(S); I.bGira = true; I.Lado = Lado; I.Ok = [Lado] { Lado(1); }; L.Add(I); };
		Gira(63, Cx - 247, DKOpcao::Mostra(DKOpcao::Rounds, Aj.Rounds), [this](int32 d) { Aj.Rounds = DKOpcao::Vizinho(DKOpcao::Rounds, Aj.Rounds, d); Aj.Guardar(); });
		Gira(64, Cx + 7, DKOpcao::Mostra(DKOpcao::Tempo, Aj.Tempo), [this](int32 d) { Aj.Tempo = DKOpcao::Vizinho(DKOpcao::Tempo, Aj.Tempo, d); Aj.Guardar(); });
		FDKLetra T; T.Fonte = EDKFonte::Teko; T.Tam = 19; FDKItem I; I.Id = 65; I.W = FDKPincel::Mede(TEXT("Voltar"), T) + 36; I.X = Cx - I.W / 2; I.Y = 1006; I.H = 46; I.Estilo = EDKEstilo::Torre; I.Texto = TEXT("Voltar"); I.Ok = [this] { VoltarDaTorre(); }; L.Add(I);
		return;
	}
	/* os botões da subida: o principal ao pé da torre, os outros nos cantos */
	auto Poe = [&](int32 Id, const TCHAR* S, bool bPrincipal, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.Estilo = bPrincipal ? EDKEstilo::TorrePrincipal : EDKEstilo::Torre; I.Texto = S; I.Ok = Ok; FDKLetra T; T.Fonte = EDKFonte::Teko; T.Tam = bPrincipal ? 28 : 19; I.W = FDKPincel::Mede(bPrincipal ? DK::Maiusculas(S) : FString(S), T) + (bPrincipal ? 110 : 36); I.H = bPrincipal ? 66 : 46; I.X = Id == 70 ? Cx - I.W / 2 : Id == 71 ? 64 : Larg - 64 - I.W; I.Y = 1012 - I.H / 2; L.Add(I); };
	const bool bGanhou = Subida.venceu();
	if (bGanhou) Poe(70, TEXT("Subir outra torre"), true, [this] { Subida = dk::Subida(); AbrirTorre(1); }); else { Poe(70, Subida.noChefe() ? TEXT("Enfrentar o chefão") : TEXT("Lutar"), true, [this] { LutarNaTorre(); }); Poe(71, TEXT("Trocar de lutador ou torre"), false, [this] { AbrirModo(false, true, false); TelaTorre = 0; }); }
	Poe(72, TEXT("Menu principal"), false, [this] { if (Subida.venceu()) Subida = dk::Subida(); TelaTorre = 0; IrEtapa(-1); });
}
TArray<FDKItem> FDKTelas::Itens(EDKJanela J)
{
	TArray<FDKItem> L;
	if (J == EDKJanela::Menu) { if (Etapa < 0) MenuInicial(L); else if (Etapa < 2) Grade(L); else if (Etapa == 2) OpcoesDaLuta(L); if (Etapa >= 0 && Etapa < 3) Rodape(L); }
	else if (J == EDKJanela::Torre) ItensTorre(L);
	else if (J != EDKJanela::Nenhuma) { const FMedida M = Medida(J); Caixa(nullptr, &L, J, M.Topo); for (FDKItem& I : L) I.Escala = M.K; }
	return L;
}

/* ===== comandos ===== */
void FDKTelas::Ativar(int32 Id)
{
	const EDKJanela J = Janela(); for (const FDKItem& I : Itens(J)) if (I.Id == Id && I.Ok)
	{
		if (!I.bForaDoFoco && I.Estilo != EDKEstilo::Celula) Foco(J) = Id; // sem som: o do clique já diz
		if (I.Estilo != EDKEstilo::Celula) Som(I.bGira ? TEXT("menu") : TEXT("escolhe")); const TFunction<void()> F = I.Ok; F(); return;
	}
}
/** o mais perto naquela direção, com desconto para quem está na mesma linha */
void FDKTelas::AndarFoco(EDKAcao A)
{
	const EDKJanela J = Janela(); const TArray<FDKItem> L = Itens(J); const FDKItem* Eu = L.FindByPredicate([&](const FDKItem& I) { return I.Id == Foco(J); }); if (!Eu) { for (const FDKItem& I : L) if (!I.bForaDoFoco) { Focar(J, I.Id, true); return; } return; }
	const FVector2D D = A == EDKAcao::Esq ? FVector2D(-1, 0) : A == EDKAcao::Dir ? FVector2D(1, 0) : A == EDKAcao::Cima ? FVector2D(0, -1) : FVector2D(0, 1), C(Eu->X + Eu->W / 2, Eu->Y + Eu->H / 2); double Melhor = 1e9; int32 Vai = -1;
	for (const FDKItem& I : L) if (I.Id != Eu->Id && !I.bForaDoFoco) { const FVector2D V = FVector2D(I.X + I.W / 2, I.Y + I.H / 2) - C; const double f = FVector2D::DotProduct(V, D), l = FMath::Abs(V.X * D.Y - V.Y * D.X); if (f > 8 && f + 2.5 * l < Melhor) { Melhor = f + 2.5 * l; Vai = I.Id; } }
	if (Vai >= 0) Focar(J, Vai, true);
}
void FDKTelas::Ordem(int32 D)
{
	const EDKJanela J = Janela(); if (J == EDKJanela::Menu && (Etapa == 0 || Etapa == 1)) { Apontar((Cur + D + Elenco() + 1) % (Elenco() + 1)); return; }
	TArray<int32> L; for (const FDKItem& I : Itens(J)) if (!I.bForaDoFoco) L.Add(I.Id); if (!L.Num()) return; const int32 i = L.Find(Foco(J)); Focar(J, L[i < 0 ? 0 : (i + D + L.Num()) % L.Num()], true);
}
void FDKTelas::Acao(EDKAcao A, bool bPad)
{
	const EDKJanela J = Janela(); if (A == EDKAcao::Nada || J == EDKJanela::Nenhuma) return; if (bPad) bPorPad = true;
	const bool bAnda = A >= EDKAcao::Esq; const TArray<FDKItem> L = Itens(J); const FDKItem* Eu = L.FindByPredicate([&](const FDKItem& I) { return I.Id == Foco(J); }); const int32 D = A == EDKAcao::Esq ? -1 : 1;
	if (J == EDKJanela::Menu)
	{
		if (Etapa > 2) return;
		if (A == EDKAcao::Ajuda) { Ativar(Etapa < 0 ? 4 : 302); return; }
		if (Etapa < 0) { if (A == EDKAcao::Cima || A == EDKAcao::Baixo) Ordem(A == EDKAcao::Cima ? -1 : 1); else if (A == EDKAcao::Ok || A == EDKAcao::Menu) Ativar(Foco(J)); return; }
		if (A == EDKAcao::NivelMenos || A == EDKAcao::NivelMais) { MudarNivel(A == EDKAcao::NivelMais ? 1 : -1); return; }
		if (A == EDKAcao::Volta) { Voltar(); return; }
		if (Etapa < 2)
		{
			if (!bAnda) { Confirmar(); return; }
			if (A == EDKAcao::Esq || A == EDKAcao::Dir) Ordem(D); return; // a fileira dá a volta
		}
		if (A == EDKAcao::Menu) { Ativar(210); return; }
		if (A == EDKAcao::Cima || A == EDKAcao::Baixo) Ordem(A == EDKAcao::Cima ? -1 : 1); else if (bAnda) { if (Eu && Eu->Lado) { Eu->Lado(D); Som(TEXT("menu")); } } else if (Eu) Ativar(Eu->Id); else Ativar(210);
		return;
	}
	if (A == EDKAcao::Menu || A == EDKAcao::Volta)
	{
		if (J == EDKJanela::Opcoes) Ativar(46); else if (J == EDKJanela::Painel) Ativar(20); else if (J == EDKJanela::Fim) Ativar(A == EDKAcao::Menu ? 30 : bLutaDaTorre ? 32 : 31);
		else if (A == EDKAcao::Volta) { Som(TEXT("volta")); VoltarDaTorre(); } else if (TelaTorre == 2) Ativar(70); else if (Eu) Ativar(Eu->Id);
		return;
	}
	if (A == EDKAcao::Ok) { if (Eu) Ativar(Eu->Id); else { AndarFoco(EDKAcao::Baixo); Ativar(Foco(J)); } return; }
	if (!bAnda) return;
	/* a lista de combos ou de comandos: entra-se nela pela direita ou descendo dos botões de cima; lá dentro as setas rolam */
	if (J == EDKJanela::Painel && !bAbaTreino && Eu)
	{
		if (Eu->Id == LISTA)
		{
			if (A == EDKAcao::Baixo) RoloQuer = FMath::Min(RoloMax, RoloQuer + 124); else if (A == EDKAcao::Cima && RoloQuer > 1) RoloQuer = FMath::Max(0.f, RoloQuer - 124);
			else if (A == EDKAcao::Cima) { if (const FDKItem* C = L.FindByPredicate([](const FDKItem& I) { return I.Estilo == EDKEstilo::Miudo; })) Focar(J, C->Id, true); } else if (A == EDKAcao::Esq) Focar(J, bAbaCombos ? 10 : 11, true);
			return;
		}
		if ((Eu->Estilo == EDKEstilo::Lateral && A == EDKAcao::Dir) || (Eu->Estilo == EDKEstilo::Miudo && A == EDKAcao::Baixo)) { Focar(J, LISTA, true); return; }
	}
	if (Eu && Eu->Lado && (A == EDKAcao::Esq || A == EDKAcao::Dir)) { Eu->Lado(D); if (J == EDKJanela::Torre) Som(TEXT("menu")); return; }
	AndarFoco(A);
}

/** a roda do mouse e o analógico direito rolam a lista de onde quer que o foco esteja; com o foco nela, segurar a direção também */
void FDKTelas::Rolar(float Dt)
{
	float V = 0, Preso = 0; for (const FDKPad& Q : E->Pads) if (Q.C.ligado) { if (FMath::Abs(Q.C.eixo[3]) > 0.25) V = float(Q.C.eixo[3]); if (Q.C.b[12] || Q.C.eixo[1] < -0.6) Preso = -1; else if (Q.C.b[13] || Q.C.eixo[1] > 0.6) Preso = 1; }
	Segura = Preso != 0 && Foco(EDKJanela::Painel) == LISTA ? Segura + Dt : 0.f; if (Segura > 0.35f && V == 0) V = Preso * 0.6f;
	RoloQuer = FMath::Clamp(RoloQuer + V * 1400 * Dt - E->Roda * 124, 0.f, RoloMax); Rolo = FMath::Clamp(FMath::FInterpTo(Rolo, RoloQuer, Dt, 16.f), 0.f, RoloMax);
}

void FDKTelas::Passo(float Dt)
{
	Relogio += Dt; FVector2D Tela(1920, 1080), Rel(-1, -1); if (const UGameViewportClient* V = Modo->GetWorld()->GetGameViewport()) V->GetViewportSize(Tela); if (Tela.Y > 0) Larg = 1080 * Tela.X / Tela.Y;
	if (Folha) { const FGeometry& G = Folha->GetTickSpaceGeometry(); const FVector2f T = G.GetLocalSize(); if (T.Y > 0) Rel = FVector2D(G.AbsoluteToLocal(FVector2f(E->Mouse))) * (1080.0 / T.Y); } Rato = Rel;
	if (E->bMudouPads) PadsMudaram(); if (E->bMudouAparelho && !(Modo->bPausado && Modo->Luta->op.dois)) VerPad = -1;
	if (const EDKJanela J = Janela(); J != Vista) { TVista = J < Vista && J <= EDKJanela::Fim ? 0.f : 9.f; Vista = J; SobreAntes = -1; } TVista += Dt;
	const dk::Fase F = Modo->Luta->fase; const bool bLutando = !bMenu && !bFim, bPodePausar = bLutando && (F == dk::Fase::luta || F == dk::Fase::intro);
	if (!bLutando || Modo->bPausado) CaiuDe = -1; else if (CaiuDe >= 0 && bPodePausar) { const int32 Q = CaiuDe; CaiuDe = -1; Pausar(true, Q, true); return; } // se caiu entre um round e outro, pausa quando o próximo começar
	/* pausa e recomeço, direto da luta */
	if (bLutando && !Modo->bPausado)
	{
		for (int32 i = 0; i < FDKEntrada::MaxPads; i++) if (bPodePausar && !Modo->bPausado && E->Pads[i].C.ligado && (E->Desceu(i, 9) || E->Desceu(i, 12))) { int32 Q = 0; if (PadDe[1] == i) Q = 1; if (Modo->Luta->op.dois && PadDe[0] != i && PadDe[1] != i) continue; Pausar(true, Q); }
		bool bR = false; for (int32 i = 0; i < FDKEntrada::MaxPads; i++) bR |= E->Desceu(i, 8);
		if (!Modo->bPausado && bPodePausar && !Modo->Luta->op.demo) // câmera, voo e posição: T, G e B, ou a cruz para baixo, para a esquerda e para a direita
		{
			bool bCam = false, bVoo = false, bLugar = false; for (int32 i = 0; i < FDKEntrada::MaxPads; i++) if (E->Pads[i].C.ligado) { bCam |= E->Desceu(i, 13); bVoo |= E->Desceu(i, 14); bLugar |= E->Desceu(i, 15); }
			for (const FDKTecla& T : E->Teclas) if (T.bDesce && !T.bRepete && !T.bAtalho) { bCam |= T.Codigo == "KeyT"; bVoo |= T.Codigo == "KeyG"; bLugar |= T.Codigo == "KeyB"; }
			if (bCam) MudarCamera(!Aj.bCamLivre, true); if (bVoo) MudarVoo(!Aj.bVooAuto, true); if (bLugar && Modo->Luta->treino) Reposicionar();
		}
		for (const FDKTecla& T : TArray<FDKTecla>(E->Teclas)) if (T.bDesce && !T.bRepete && !T.bAtalho) { if (bPodePausar && !Modo->bPausado && (T.Codigo == "Escape" || T.Codigo == "Tab")) { Pausar(true, DonoDoTeclado()); return; } if (T.Codigo == "KeyR") bR = true; }
		if (bR && !Modo->bPausado && Modo->Luta->treino && F == dk::Fase::luta) { LigarEntradas(); Modo->Comecar(); }
		if (E->bPerdeuFoco && !Modo->bPausado && F == dk::Fase::luta && !Modo->Luta->op.demo) Pausar(true, 0);
		return;
	}
	for (const FDKTecla& T : TArray<FDKTecla>(E->Teclas))
	{
		if (!T.bDesce || T.bAtalho) continue; const std::string& C = T.Codigo; EDKAcao A = EDKAcao::Nada; const bool bMenuPuro = Janela() == EDKJanela::Menu;
		if (C == "ArrowLeft" || C == "KeyA") A = EDKAcao::Esq; else if (C == "ArrowRight" || C == "KeyD") A = EDKAcao::Dir; else if (C == "ArrowUp" || C == "KeyW") A = EDKAcao::Cima; else if (C == "ArrowDown" || C == "KeyS") A = EDKAcao::Baixo;
		if (A != EDKAcao::Nada) { Acao(A, false); continue; } if (T.bRepete) continue;
		if (C == "Enter" || C == "NumpadEnter" || C == "Space" || C == "KeyJ") Acao(EDKAcao::Ok, false);
		else if (C == "Escape") { if (Janela() == EDKJanela::Painel && Modo->bPausado) { Pausar(false); return; } Acao(EDKAcao::Volta, false); }
		else if (C == "Tab") { bool bShift = FSlateApplication::Get().GetModifierKeys().IsShiftDown(); Ordem(bShift ? -1 : 1); }
		else if (C == "KeyQ" && bMenuPuro) Acao(EDKAcao::NivelMenos, false); else if (C == "KeyE" && bMenuPuro) Acao(EDKAcao::NivelMais, false);
		else if (C == "Home" || C == "End") { for (const FDKItem& I : Itens(Janela())) if (I.Id == Foco(Janela()) && I.Estilo == EDKEstilo::Barra) I.Lado(C == "Home" ? -100 : 100); }
	}
	Acao(E->AcaoDoControle(), true); const EDKJanela J = Janela(); if (J == EDKJanela::Nenhuma) return; if (J == EDKJanela::Painel && !bAbaTreino) Rolar(Dt);
	/* mouse */
	if (E->bMouseMexeu || E->bClicou || E->bSoltou || Apertado >= 0)
	{
		const TArray<FDKItem> L = Itens(J); Sobre = -1; for (const FDKItem& I : L) if (I.Ok && I.Tem(Rel, Larg)) Sobre = I.Id;
		if (E->bMouseMexeu && Sobre >= 0 && Sobre != SobreAntes && Apertado < 0) for (const FDKItem& I : L) if (I.Id == Sobre && !I.bForaDoFoco) { if (I.Estilo == EDKEstilo::Celula) Apontar(I.Id - 100); else Focar(J, I.Id, true); }
		SobreAntes = Sobre; if (E->bClicou) Apertado = Sobre;
		if (Apertado >= 0) for (const FDKItem& I : L) if (I.Id == Apertado && I.Estilo == EDKEstilo::Barra) { Foco(J) = I.Id; MexerVolume(I.Id - 40, (Larg / 2 + (Rel.X - Larg / 2) / I.Escala - I.X - 8) / (I.W - 16)); }
		if (E->bSoltou) { const int32 A = Apertado; Apertado = -1; if (A >= 0 && A == Sobre) Ativar(A); }
	}
	/* o que anda sozinho */
	auto Vai = [Dt](float& V, float Alvo, float T) { V = FMath::Clamp(V + (Alvo > V ? Dt : -Dt) / T, FMath::Min(V, Alvo), FMath::Max(V, Alvo)); };
	Vai(AlfaMoldura, Etapa == 3 ? 0.f : 1.f, 0.3f); for (int32 i = 0; i < 2; i++) Vai(AlfaFaixa[i], i > Etapa ? 0.4f : 1.f, 0.25f / 0.6f); for (int32 i = 0; i < 3; i++) Vai(Ergue[i], TelaTorre == 1 && Foco(EDKJanela::Torre) == 60 + i ? 1.f : 0.f, 0.15f);
	if (Etapa < 0) { const float Quer = LugarNoMenu(Foco(EDKJanela::Menu)); if (Quer != Marca) { const float K = DKCurva::Sai(MarcaT); MarcaDe = MarcaT < 1.f ? FMath::Lerp(MarcaDe, Marca, K) : Marca; Marca = Quer; MarcaT = 0.f; } MarcaT = FMath::Min(1.f, MarcaT + Dt / 0.12f); }
	if (TelaTorre == 2) { TSobe += Dt; TDesce += Dt; if (TSobe >= 0.45f && bSomSobe) { bSomSobe = false; Som(TEXT("escolhe")); } if (Subida.ativa()) { const float Fim = FMath::Min(Subida.andar, Subida.total() - 1); if (TSobe >= 0.45f && Sobe < Fim) Sobe = Fim - 1 + DKCurva::Bezier(FMath::Min(1.f, (TSobe - 0.45f) / 1.1f), .4f, 0.f, .2f, 1.f); } }
	if (bMenu && Etapa == 3 && !TelaTorre) { TempoVS += Dt; if (TempoVS >= 2.3f) ComecarLuta(); }
}

/** o que o palco fotografa neste quadro */
void FDKTelas::Palco(float Dt)
{
	ADKPalco* A = Modo->Palco; if (!bMenu || TelaTorre == 1 || (TelaTorre && !Subida.ativa())) { A->Fechar(); return; }
	if (TelaTorre) // a subida: o jogador de um lado e o rival do andar do outro; torre vencida, só o jogador
	{
		static const dk::Ficha Sombra = dk::chefao(*DK::Dados()->ficha("raff")); ADKPalco::FBusto B[2]; B[0].F = DK::Dados()->ficha(Subida.eu);
		if (!Subida.venceu()) B[1].F = !Subida.noChefe() ? DK::Dados()->ficha(Subida.rivais[Subida.andar]) : Subida.sombra() ? &Sombra : DK::Dados()->ficha("raff");
		A->Bustos(Dt, Larg, B); return;
	} if (Etapa < 0) { A->Vitrine(Dt, Larg); return; }
	ADKPalco::FBusto B[2]; const auto& F = DK::Dados()->fichas;
	for (int32 i = 0; i < 2; i++)
	{
		const int32 Q = MostraNoLado(i); B[i].bSorteio = !LutaMontada() && Q >= Elenco(); B[i].F = LutaMontada() ? &Modo->Luta->l[i]->cfg : Q < Elenco() ? &F[Q] : nullptr;
		B[i].Luz = B[i].bSorteio || (i == 1 && bEscolhaTorre && Etapa == 0) ? 0.f : i > Etapa ? 0.3f : 1.f;
	}
	A->Bustos(Dt, Larg, B);
}
