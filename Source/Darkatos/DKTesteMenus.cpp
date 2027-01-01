// O teste dos menus, dos modos e da torre: aperta as teclas como um jogador e olha onde o jogo foi parar.
#include "DKTeste.h"
#include "DKControleHid.h"
#include "Algo/Count.h"
#include "HAL/PlatformProcess.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPonte.h"
#include "DKSom.h"
#include "DKTelas.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWidget.h"

void ADKTeste::MontarMenus()
{
	FDKTelas* T = Modo->Telas.Get(); ADKModo* M = Modo; Toques.Reset(); Toque = 0; T->Aj = FDKAjustes(); T->P[0] = 0; T->P[1] = 1; T->Subida = dk::Subida(); T->bControlesNaMao = false;
	auto Espera = [this](float S) { Toques.Add({ FString(), S }); };
	auto Aperta = [this, M](const char* C, float S = 0.2f) { const std::string K = C; Toques.Add({ FString(), 0.05f, [M, K] { M->Entrada->Tecla(K, true); } }); Toques.Add({ FString(), S, [M, K] { M->Entrada->Tecla(K, false); } }); };
	auto Foto = [this](const TCHAR* N, float Antes = 0.f) { if (Antes > 0) Toques.Add({ FString(), Antes }); const FString F = N; Toques.Add({ FString(), 0.15f, [this, F] { if (!bSemFotos) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Teste") / (TEXT("60_") + F + TEXT(".png")), true, false); } }); };
	auto Ve = [this](const TCHAR* N, TFunction<bool()> C, float Ate = 0.f) { FToque X{ N, Ate }; X.Confere = C; Toques.Add(X); };
	auto Faz = [this](TFunction<void()> F, float S = 0.1f) { Toques.Add({ FString(), S, F }); };
	auto Fase = [M](dk::Fase F) { return [M, F] { return M->Luta->fase == F; }; };

	/* retratos: nenhum pode sair preto */
	Ve(TEXT("Retratos_com_luz"), [this, M] { bool bOk = true; for (const dk::Ficha& F : DK::Dados()->fichas) { const float C = M->Palco->Claridade(DK::Texto(F.id)); Anotar(FString::Printf(TEXT("retrato %s: claridade %.3f"), *DK::Texto(F.id), C)); bOk &= C > 0.03f; } return bOk; });
	/* menu principal */
	Faz([T] { T->AbrirMenu(-1); }, 1.6f); Ve(TEXT("Menu_abre"), [T, M] { return T->bMenu && T->Etapa == -1 && T->Foco(EDKJanela::Menu) == 0 && M->Som->NoAr() == TEXT("menu"); }); Foto(TEXT("Menu"));
	Aperta("ArrowUp"); Ve(TEXT("Menu_da_a_volta"), [T] { return T->Foco(EDKJanela::Menu) == 6; }); Aperta("ArrowUp"); Aperta("Enter"); Ve(TEXT("Opcoes_abre"), [T] { return T->bOpcoes; }); Foto(TEXT("Opcoes"), 0.2f);
	Aperta("ArrowLeft"); Ve(TEXT("Volume_desce"), [T] { return FMath::IsNearlyEqual(T->Aj.Vol[0], 0.65f, 0.001f); }); Aperta("ArrowRight"); Aperta("ArrowDown"); Aperta("ArrowDown"); Aperta("ArrowDown"); Ve(TEXT("Musica_de_amostra"), [M] { return M->Som->NoAr() == TEXT("menu"); }, 0.5f);
	Aperta("Escape"); Ve(TEXT("Opcoes_fecha"), [T] { return !T->bOpcoes && T->Etapa == -1; }); Aperta("ArrowUp"); Aperta("Enter"); Ve(TEXT("Controles_abre"), [T] { return T->bPainel && !T->bAbaCombos; }); Foto(TEXT("Comandos"), 0.2f); Aperta("Escape"); Ve(TEXT("Controles_fecha"), [T] { return !T->bPainel; });
	/* lutar */
	Faz([T] { T->Foco(EDKJanela::Menu) = 0; }); Aperta("Enter"); Ve(TEXT("Escolha_abre"), [T, M] { return T->Etapa == 0 && T->Cur == 0 && M->Som->NoAr() == TEXT("escolha_dedos"); }, 0.5f); Foto(TEXT("Escolha_1"), 1.2f);
	Aperta("KeyE"); Ve(TEXT("Dificuldade_sobe"), [T] { return T->Aj.Nivel == TEXT("dificil"); }); Aperta("KeyQ"); Aperta("ArrowRight"); Aperta("ArrowRight"); Ve(TEXT("Cursor_no_Boris"), [T, M] { return T->Cur == 2 && M->Som->NoAr() == TEXT("escolha_boris"); }, 0.5f);
	Aperta("Escape"); Ve(TEXT("Escolha_volta"), [T] { return T->Etapa == -1; }); Aperta("Enter"); Aperta("Enter"); Ve(TEXT("Escolha_do_rival"), [T] { return T->Etapa == 1 && T->P[0] == 0; }); Aperta("ArrowRight", 0.6f); Foto(TEXT("Escolha_2"), 1.2f); Faz([T] { T->Cur = T->Elenco(); }); Foto(TEXT("Escolha_Sorteio"), 0.8f);
	Faz([T] { T->Cur = 1; }); Aperta("Enter"); Ve(TEXT("Opcoes_da_luta"), [T] { return T->Etapa == 2 && T->Foco(EDKJanela::Menu) == 210; }); Foto(TEXT("Opcoes_Da_Luta"), 0.8f); Faz([T] { T->Foco(EDKJanela::Menu) = 201; }); Aperta("ArrowRight"); Ve(TEXT("Rounds_muda"), [T] { return T->Aj.Rounds == 5; }); Aperta("ArrowLeft");
	Faz([T] { T->Foco(EDKJanela::Menu) = 210; }); Aperta("Enter"); Ve(TEXT("VS_abre"), [T] { return T->Etapa == 3 && T->bMenu; }); Foto(TEXT("VS"), 1.0f);
	Ve(TEXT("Conversa"), [T, M] { return !T->bMenu && M->Luta->fase == dk::Fase::intro && M->Luta->quemFala == 0 && !M->Luta->legenda.empty(); }, 4.f); Foto(TEXT("Conversa"), 0.8f); Ve(TEXT("Musica_da_entrada"), [M] { return M->Som->NoAr() == TEXT("escolha_dedos"); });
	Aperta("KeyJ"); Ve(TEXT("Conversa_pula"), [M] { return M->Luta->quemFala < 0; }); Foto(TEXT("Prontos"), 0.3f); Ve(TEXT("Luta_comeca"), Fase(dk::Fase::luta), 6.f); Foto(TEXT("Luta"), 1.0f);
	/* pausa */
	Aperta("Escape"); Ve(TEXT("Pausa"), [T, M] { return M->bPausado && T->bPainel && T->bAbaCombos; }); Faz([this, M] { VidaAntes = M->Luta->tempo; }, 0.5f); Ve(TEXT("Pausa_para_o_relogio"), [this, M] { return FMath::IsNearlyEqual(VidaAntes, float(M->Luta->tempo)); }); Foto(TEXT("Pausa"));
	Faz([T] { T->Ativar(21); }); Ve(TEXT("Pausa_opcoes"), [T] { return T->bOpcoes; }); Aperta("Escape"); Aperta("Escape"); Ve(TEXT("Continua"), [T, M] { return !M->bPausado && !T->bPainel; });
	/* resultado */
	Faz([M] { M->Luta->travaEntrada = true; M->Luta->vit[0] = 1; M->Luta->b.vida = 0; M->Luta->nocaute(&M->Luta->b, &M->Luta->a); }); Ve(TEXT("Resultado"), [T] { return T->bFim && T->TituloFim == TEXT("Você venceu!"); }, 9.f); Foto(TEXT("Resultado"), 0.6f);
	Aperta("Enter"); Ve(TEXT("Revanche"), [T, M] { return !T->bFim && !T->bMenu && M->Luta->round == 1 && M->Luta->vit[0] == 0; }); Aperta("Escape"); Faz([T] { T->Ativar(22); }); Ve(TEXT("Pausa_volta_ao_menu"), [T, M] { return T->bMenu && T->Etapa == -1 && !M->bPausado; });
	/* treino: R recomeça */
	Faz([T] { T->Foco(EDKJanela::Menu) = 3; }); Aperta("Enter"); Ve(TEXT("Treino"), [T] { return T->Etapa == 0 && T->Treino(); }); Aperta("Enter"); Faz([T] { T->Cur = 2; }); Aperta("Enter"); Ve(TEXT("Treino_pula_as_opcoes"), [T] { return T->Etapa == 3; }); Ve(TEXT("Treino_luta"), [T, M] { return !T->bMenu && M->Luta->treino; }, 4.f); Aperta("KeyJ"); Ve(TEXT("Treino_comeca"), Fase(dk::Fase::luta), 8.f); Foto(TEXT("Treino"), 0.5f);
	Aperta("KeyR", 0.1f); Ve(TEXT("Treino_recomeca"), Fase(dk::Fase::intro)); Faz([T] { T->AbrirMenu(-1); }); 
	/* dois jogadores no teclado, com a tela dividida */
	Faz([T] { T->Foco(EDKJanela::Menu) = 1; }); Aperta("Enter"); Ve(TEXT("Dois"), [T] { return T->bDois && !T->Treino(); }); Aperta("Enter"); Faz([T] { T->Cur = 1; }); Aperta("Enter"); Ve(TEXT("Dois_opcoes"), [T] { return T->Etapa == 2 && T->Controles == TEXT("tt"); }); Foto(TEXT("Dois_Opcoes"), 0.6f); Aperta("Enter"); Ve(TEXT("Dois_luta"), [T, M] { return !T->bMenu && M->Luta->quemFala >= 0; }, 4.f); Aperta("KeyJ"); Ve(TEXT("Dois_comeca"), Fase(dk::Fase::luta), 8.f);
	Ve(TEXT("Tela_dividida"), [M] { return M->bDividida; }, 0.5f); Foto(TEXT("Dois"), 0.8f); Faz([M] { M->Luta->a.pos.set(0, 0, 1); M->Luta->b.pos.set(0, 0, -1); M->Luta->a.guardar(); M->Luta->b.guardar(); }); Aperta("Numpad1", 0.02f); Ve(TEXT("J2_no_teclado_numerico"), [M] { return M->Luta->b.estado == dk::Est::ataque; }, 0.3f); Foto(TEXT("Dois_Perto"), 0.2f);
	Faz([M] { M->Luta->travaEntrada = true; M->Luta->iniciarCena(&M->Luta->b, &M->Luta->a); }); Ve(TEXT("Cena_usa_a_tela_toda"), [M] { return !M->bDividida; }, 0.5f); Faz([T] { T->AbrirMenu(-1); });
	/* torre */
	Faz([T] { T->Foco(EDKJanela::Menu) = 2; }); Aperta("Enter"); Ve(TEXT("Torre_lutador"), [T] { return T->Etapa == 0 && T->bEscolhaTorre; }); Aperta("Enter"); Ve(TEXT("Torre_escolha"), [T] { return T->TelaTorre == 1; }); Foto(TEXT("Torre_Escolha"), 0.6f); Faz([T] { T->Foco(EDKJanela::Torre) = 60; }); Aperta("Enter"); Ve(TEXT("Torre_subida"), [T] { return T->TelaTorre == 2 && T->Subida.ativa() && T->Subida.andar == 0; }); Foto(TEXT("Torre_Subida"), 0.5f);
	Aperta("Enter"); Ve(TEXT("Torre_VS"), [T] { return T->Etapa == 3 && !T->TelaTorre; }); Ve(TEXT("Torre_luta"), [T, M] { return !T->bMenu && T->bLutaDaTorre && M->Luta->l[1]->cfg.id == T->Subida.rivais[0]; }, 4.f);
	/* sair pela pausa não conta queda, e a subida guardada volta quando o jogo abre de novo */
	Aperta("Escape"); Faz([T] { T->Ativar(22); }); Ve(TEXT("Torre_sai_pela_pausa"), [T] { return T->bMenu && T->Subida.ativa() && T->Subida.quedas == 0 && T->Subida.andar == 0; });
	Faz([this, T] { T->AbrirMenu(-1); T->Aj.Abrir(); dk::Subida Outra; std::vector<std::string> Todos; for (const dk::Ficha& F : DK::Dados()->fichas) Todos.push_back(F.id); Outra.abre(DK::Simples(T->Aj.Torre), Todos); bGuardada = Outra.ativa() && Outra.rivais == T->Subida.rivais && Outra.andar == 0; T->AbrirTorre(2); }); Ve(TEXT("Torre_guardada"), [this] { return bGuardada; });
	Aperta("Enter"); Ve(TEXT("Torre_volta_a_luta"), [T] { return !T->bMenu && T->bLutaDaTorre; }, 6.f);
	auto Vence = [=](bool bEu) { Espera(0.5f); Aperta("KeyJ"); Ve(TEXT("Torre_comeca"), Fase(dk::Fase::luta), 9.f); Faz([M, bEu] { dk::Partida& L = *M->Luta; L.travaEntrada = true; const int32 q = bEu ? 0 : 1; L.vit[q] = L.vitAlvo - 1; L.l[1 - q]->vida = 0; L.nocaute(L.l[1 - q], L.l[q]); }); Ve(TEXT("Torre_resultado"), [T] { return T->bFim; }, 9.f); };
	Vence(true); Ve(TEXT("Torre_andar_vencido"), [T] { return T->TituloFim == TEXT("Andar 1 vencido!") && T->BotaoFim == TEXT("Subir") && !T->Aj.Torre.IsEmpty(); }); Foto(TEXT("Torre_Resultado"), 0.4f); Aperta("Enter"); Ve(TEXT("Torre_sobe"), [T] { return T->TelaTorre == 2 && T->Subida.andar == 1; }); Foto(TEXT("Torre_Andar_2"), 1.8f);
	Faz([T] { T->Subida.andar = T->Subida.total() - 1; T->AbrirTorre(2); }); Ve(TEXT("Torre_chefao"), [T] { return T->Subida.noChefe(); }); Foto(TEXT("Torre_Chefao"), 0.4f); Aperta("Enter"); Foto(TEXT("VS_Chefao"), 1.0f); Ve(TEXT("Chefao_luta"), [T, M] { return !T->bMenu && M->Luta->op.chefe && M->Luta->b.cfg.modelo == "raff"; }, 4.f); Foto(TEXT("Chefao_Conversa"), 0.8f);
	Vence(false); Ve(TEXT("Torre_caiu"), [T] { return T->TituloFim == TEXT("Você caiu") && T->Subida.quedas == 1 && T->Subida.noChefe(); }); Aperta("Enter"); Aperta("KeyJ"); Ve(TEXT("Chefao_comeca"), Fase(dk::Fase::luta), 9.f); Foto(TEXT("Chefao"), 0.8f); Vence(true); Ve(TEXT("Chefao_vencido"), [T] { return T->TituloFim == TEXT("Você venceu o chefão!") && T->BotaoFim == TEXT("Chegar ao topo"); }); Aperta("Enter"); Ve(TEXT("Torre_topo"), [T] { return T->TelaTorre == 2 && T->Subida.venceu(); }); Foto(TEXT("Torre_Topo"), 1.8f);
	Aperta("Escape"); Ve(TEXT("Torre_sai"), [T] { return !T->TelaTorre && T->bMenu; }); Faz([T] { T->AbrirMenu(-1); });
	/* mouse */
	Faz([T, M] { const FDKItem I = T->Itens(EDKJanela::Menu)[4]; const FGeometry& G = T->Folha->GetTickSpaceGeometry(); const float E = G.GetLocalSize().Y / 1080; M->Entrada->Mouse = FVector2D(G.LocalToAbsolute(FVector2D((I.X + 20) * E, (I.Y + 20) * E))); M->Entrada->bMouseMexeu = true; }); Ve(TEXT("Mouse_aponta"), [T] { return T->Foco(EDKJanela::Menu) == 3; });
	Faz([M] { M->Entrada->bClicou = true; }, 0.05f); Faz([M] { M->Entrada->bSoltou = true; }); Ve(TEXT("Mouse_clica"), [T] { return T->Etapa == 0 && T->Treino(); }); Faz([T] { T->AbrirMenu(-1); });
	/* controle: menu, luta, pausa ao cair e volta ao ligar */
	auto Botao = [=](int32 b) { Faz([M, b] { M->Entrada->Falso.b[b] = true; }, 0.12f); Faz([M, b] { M->Entrada->Falso.b[b] = false; }, 0.15f); };
	Faz([M] { M->Entrada->bFalso = true; M->Entrada->Falso = dk::Controle(); M->Entrada->Falso.ligado = true; }); Botao(13); Ve(TEXT("Controle_no_menu"), [T, M] { return T->Foco(EDKJanela::Menu) == 1 && M->Entrada->bControle; }); Foto(TEXT("Menu_Controle"), 0.3f);
	/* a marca do controle troca os botões das telas; os pacotes são os que cada aparelho manda */
	Faz([M] { M->Entrada->bFalsoPS = true; }); Botao(3); Ve(TEXT("PlayStation_nas_telas"), [T] { return T->bPainel && T->MarcaPS(); }); Foto(TEXT("Controles_PS"), 0.3f); Faz([T] { T->bAbaCombos = !T->bAbaCombos; }); Foto(TEXT("Controles_PS_2"), 0.3f); Faz([M] { M->Entrada->bFalsoPS = false; }); Ve(TEXT("Xbox_nas_telas"), [T] { return T->bPainel && !T->MarcaPS(); }); Foto(TEXT("Controles_Xbox_2"), 0.3f); Faz([T] { T->bAbaCombos = !T->bAbaCombos; }); Foto(TEXT("Controles_Xbox"), 0.3f); Botao(1); Faz([T] { T->AbrirMenu(-1); }); Botao(13);
	Ve(TEXT("Pacote_DualSense_cabo"), [] { uint8 R[64] = { 0x01, 255, 128, 127, 0, 200, 0, 9, 0x20 | 2, 0x21 }; dk::Controle C; return FDKControlesHid::LerSony(R, 64, 64, 0x0CE6, C) && C.eixo[0] == 1 && C.eixo[1] == 0 && C.eixo[2] == 0 && C.eixo[3] == -1 && C.b[0] && !C.b[1] && !C.b[2] && !C.b[3] && C.b[15] && !C.b[12] && C.b[4] && C.b[6] && !C.b[7] && C.b[9]; });
	Ve(TEXT("Pacote_DualSense_sem_fio"), [] { uint8 R[78] = { 0x31, 0, 128, 0, 128, 128, 0, 255, 9, 0x80 | 8, 0x42 }; dk::Controle C, S; uint8 Q[78] = { 0x01, 128, 128, 128, 128, 0x40 | 0, 0x80, 0, 0, 255 }; return FDKControlesHid::LerSony(R, 78, 78, 0x0CE6, C) && C.eixo[1] == -1 && C.b[3] && !C.b[12] && C.b[5] && C.b[7] && C.b[10] && FDKControlesHid::LerSony(Q, 78, 78, 0x0CE6, S) && S.b[1] && S.b[12] && S.b[11] && S.b[7]; });
	Ve(TEXT("Pacote_DualShock_4"), [] { uint8 R[64] = { 0x01, 0, 128, 128, 128, 0x10 | 4, 0x10, 0, 90, 0 }; dk::Controle C, S; uint8 Q[78] = { 0x11, 0xC0, 0, 128, 128, 128, 255, 0x80 | 6, 0x02, 0, 0, 200 }; return FDKControlesHid::LerSony(R, 64, 64, 0x09CC, C) && C.eixo[0] == -1 && C.b[2] && C.b[13] && C.b[8] && C.b[6] && FDKControlesHid::LerSony(Q, 78, 547, 0x05C4, S) && S.eixo[3] == 1 && S.b[3] && S.b[14] && S.b[5] && S.b[7]; });
	Faz([] { FDKControlesHid H; FPlatformProcess::Sleep(1.6f); for (const FDKAparelho& A : H.Agora()) UE_LOG(LogTemp, Display, TEXT("TESTE: controle ligado neste PC: %s, PlayStation %d, ligado %d, alavancas %.2f %.2f %.2f %.2f, botoes %d"), *A.Nome, A.bPlaystation, A.C.ligado, A.C.eixo[0], A.C.eixo[1], A.C.eixo[2], A.C.eixo[3], int32(Algo::CountIf(A.C.b, [](bool b) { return b; }))); });
	Botao(0); Botao(0); Botao(0); Ve(TEXT("Controle_dois"), [T] { return T->Etapa == 2 && T->Controles == TEXT("tc"); }); Foto(TEXT("Controle_Opcoes"), 0.3f);
	Botao(0); Ve(TEXT("Controle_conversa"), [T, M] { return !T->bMenu && M->Luta->quemFala >= 0; }, 5.f); Espera(0.3f); Botao(2); Ve(TEXT("Controle_luta"), Fase(dk::Fase::luta), 8.f); Faz([M] { M->Luta->a.pos.set(0, 0, 9); M->Luta->b.pos.set(0, 0, -9); M->Luta->a.guardar(); M->Luta->b.guardar(); M->Entrada->Falso.eixo[1] = -1; }, 0.4f); Ve(TEXT("Controle_move_o_J2"), [M] { return M->Luta->b.pos.z > -8 && M->Luta->a.pos.z > 8.5; }); 
	Faz([M] { M->Entrada->Falso = dk::Controle(); }); Ve(TEXT("Controle_caiu"), [T, M] { return M->bPausado && T->TituloPainel == TEXT("Controle desconectado"); }); Foto(TEXT("Controle_Caiu"), 0.2f); Faz([M] { M->Entrada->Falso.ligado = true; }); Botao(1); Ve(TEXT("Controle_volta"), [M] { return !M->bPausado; });
	Botao(9); Ve(TEXT("Controle_pausa"), [T, M] { return M->bPausado && T->CombosDe == 1; }); Foto(TEXT("Controle_Pausa"), 0.2f); Botao(9); Ve(TEXT("Controle_continua"), [M] { return !M->bPausado; });
	Faz([M] { M->Entrada->bPerdeuFoco = true; }); Ve(TEXT("Alt_Tab_pausa"), [M] { return M->bPausado; }); Faz([T, M] { M->Entrada->bFalso = false; T->AbrirMenu(-1); });
	/* a ordem da conversa e o Marcão calado contra ele mesmo */
	Faz([T] { T->P[0] = 1; T->P[1] = 0; T->Etapa = 2; T->bDois = false; T->Ativar(210); }); Ve(TEXT("Dedos_fala_primeiro"), [M] { return M->Luta->quemFala == 1; }, 4.f); Ve(TEXT("Marcao_responde"), [M] { return M->Luta->quemFala == 0; }, 8.f); Faz([T] { T->AbrirMenu(-1); T->P[0] = T->P[1] = 1; T->Etapa = 2; T->Ativar(210); });
	Ve(TEXT("Marcao_contra_ele"), [M] { return M->Luta->quemFala == 0 && !M->Luta->legenda.empty(); }, 4.f); Ve(TEXT("So_um_fala"), [M] { return M->Luta->quemFala < 0 && M->Luta->anunciou; }, 5.f); Faz([T] { T->AbrirMenu(-1); T->P[0] = 0; });
	/* o que foi escolhido fica guardado */
	Ve(TEXT("Ajustes_guardados"), [T] { T->Aj.Rounds = 1; T->Aj.Vol[3] = 0.25f; T->Aj.Guardar(); FDKAjustes N; N.Abrir(); return N.Rounds == 1 && FMath::IsNearlyEqual(N.Vol[3], 0.25f) && N.P[0] == T->Aj.P[0]; });
}

/** devolve true quando acabou */
bool ADKTeste::PassoMenus(float Dt)
{
	T += Dt;
	while (Toques.IsValidIndex(Toque))
	{
		FToque& X = Toques[Toque]; if (!X.bFeito) { X.bFeito = true; T = 0.f; if (X.Faz) X.Faz(); if (!X.Confere) return false; }
		if (X.Confere)
		{
			const bool bOk = X.Confere(); if (!bOk && T < X.Dura) return false; Falhas += !bOk; const FDKTelas& Q = *Modo->Telas;
			Anotar(FString::Printf(TEXT("%s %s"), *X.Nome, bOk ? TEXT("ok") : *FString::Printf(TEXT("FALHOU: etapa %d, torre %d, menu %d, fim %d, janela %d, foco %d, fase %d, musica %s"), Q.Etapa, Q.TelaTorre, int32(Q.bMenu), int32(Q.bFim), int32(Q.Janela()), Modo->Telas->Foco(Q.Janela()), int32(Modo->Luta->fase), *Modo->Som->NoAr())));
		}
		else if (T < X.Dura) return false;
		Toque++;
	}
	return true;
}
