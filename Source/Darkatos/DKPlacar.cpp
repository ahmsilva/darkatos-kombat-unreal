#include "DKPlacar.h"
#include "DKEfeitos.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "Regras/Cena.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void ADKPlacar::Texto(const FString& S, float X, float Y, float Tam, const FLinearColor& Cor, float Lado)
{
	UFont* Letra = GEngine->GetLargeFont(); float W = 0.f, H = 0.f;
	GetTextSize(S, W, H, Letra, 1.f);
	const float K = H > 0.f ? Tam / H : 1.f; X -= W * K * Lado;
	DrawText(S, FLinearColor(0, 0, 0, Cor.A * 0.8f), X + Tam * 0.06f, Y + Tam * 0.06f, Letra, K);
	DrawText(S, Cor, X, Y, Letra, K);
}

void ADKPlacar::DrawHUD()
{
	Super::DrawHUD();
	const ADKModo* M = GetWorld()->GetAuthGameMode<ADKModo>();
	if (!M || !Canvas) return;
	const float L = Canvas->ClipX, A = Canvas->ClipY, E = A / 1080.f, Larg = L * 0.36f, Margem = 40 * E;
	const FLinearColor Branco = FLinearColor::White, Ouro(1.f, 0.72f, 0.12f), Fundo(0.01f, 0.01f, 0.02f, 0.8f);
	if (!M->Luta) { Texto(TEXT("Os arquivos de Content/Dados estão com erro: veja o log"), L * 0.5f, A * 0.5f, 34 * E, Branco, 0.5f); return; }
	if (!M->bPronto)
	{
		const float Feito = M->MaisFaltam > 0 ? 1.f - static_cast<float>(DKQualidade::Faltam()) / M->MaisFaltam : 1.f;
		DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 1.f), 0, 0, L, A);
		Texto(TEXT("DARKATOS KOMBAT"), L * 0.5f, A * 0.4f, 80 * E, Ouro, 0.5f);
		Texto(TEXT("Preparando os efeitos visuais. Demora só na primeira vez em cada PC."), L * 0.5f, A * 0.52f, 28 * E, Branco, 0.5f);
		DrawRect(FLinearColor(0.1f, 0.1f, 0.14f, 1.f), L * 0.32f, A * 0.58f, Larg, 10 * E);
		DrawRect(Ouro, L * 0.32f, A * 0.58f, Larg * FMath::Clamp(Feito, 0.f, 1.f), 10 * E);
		return;
	}
	const dk::Partida& P = *M->Luta; const dk::Regras& R = P.R;
	auto Barra = [&](float X, float Y, float W, float H, double V, const FLinearColor& Cor, bool bDireita, bool bFundo = true)
	{
		V = FMath::Clamp(V, 0.0, 1.0);
		if (bFundo) DrawRect(Fundo, X - 3 * E, Y - 3 * E, W + 6 * E, H + 6 * E);
		DrawRect(Cor, bDireita ? X + W * (1.f - V) : X, Y, W * V, H);
	};
	if (M->Efeitos && M->Efeitos->Clarao > 0.02f) DrawRect(FLinearColor(1, 1, 1, FMath::Min(1.f, M->Efeitos->Clarao)), 0, 0, L, A);

	// cenas: faixas pretas em cima e embaixo, fala com legenda e o cartão do final
	const dk::Cena* C = P.cena.get(); const bool bFinal = C && C->final, bCine = C && C->cartao < 3; const float Dt = GetWorld()->GetDeltaSeconds();
	Faixa = FMath::Clamp(Faixa + (bCine ? Dt : -Dt) / 0.25f, 0.f, 1.f); const float AltF = A * 0.11f * Faixa * Faixa * (3 - 2 * Faixa);
	if (AltF > 0.5f) { DrawRect(FLinearColor::Black, 0, 0, L, AltF); DrawRect(FLinearColor::Black, 0, A - AltF, L, AltF); }
	const int32 Cartao = C ? C->cartao : 0; TCartao = Cartao == CartaoVisto ? TCartao + Dt : 0.f; CartaoVisto = Cartao;
	auto Bate = [this](float X, bool bEste) { const float K = bEste ? FMath::Clamp(TCartao / 0.3f, 0.f, 1.f) : 1.f; return X * (1 + 2.f * (1 - K * K)); }; // chega grande e encolhe
	if (C && C->legenda) Texto(DK::Texto(C->textoFinal()), L * 0.5f, A * 0.89f - 14 * E - 44 * E, 40 * E, Branco, 0.5f);
	if (Cartao == 1 || Cartao == 2)
	{
		const float Grande = Bate(230 * E, Cartao == 1), Nome = Bate(60 * E, Cartao == 2); const FLinearColor Vermelho = DK::Cor("#ff3a1c");
		Texto(TEXT("ULTIMATE"), L * 0.5f, A * 0.88f - 66 * E - 100 * E - Grande * 0.5f, Grande, Vermelho, 0.5f);
		if (Cartao == 2) Texto(DK::Maiusculas(DK::Texto(C->nomeFinal())), L * 0.5f, A * 0.88f - 33 * E - Nome * 0.5f, Nome, DK::Cor("#ffe9b0"), 0.5f);
	}

	if (!bFinal) for (int32 i = 0; i < 2; i++)
	{
		const dk::Lutador& Q = *P.l[i]; const bool bD = i == 1; const float X = bD ? L - Larg - Margem : Margem, Ponta = bD ? X + Larg : X, S = bD ? -1.f : 1.f;
		Texto(DK::Maiusculas(DK::Texto(Q.cfg.nome)), Ponta, 18 * E, 34 * E, Branco, bD ? 1.f : 0.f);
		Barra(X, 62 * E, Larg, 26 * E, Q.vidaFantasma / R.vida, FLinearColor(0.8f, 0.08f, 0.04f), bD);
		const bool bPisca = Q.vida < 300 && FMath::Fmod(GetWorld()->GetRealTimeSeconds(), 0.5f) < 0.25f;
		Barra(X, 62 * E, Larg, 26 * E, Q.vida / R.vida, Q.vida < 300 ? FLinearColor(1.f, bPisca ? 0.5f : 0.2f, 0.05f) : FLinearColor(0.2f, 0.75f, 0.1f), bD, false);
		const bool bCheio = Q.ki >= R.ki - 0.5; // ki em cinco partes de `barra`
		Barra(X, 100 * E, Larg, 13 * E, Q.ki / R.ki, bCheio ? Ouro : FLinearColor(0.08f, 0.4f, 1.f), bD);
		for (double V = R.barra; V < R.ki - 0.1; V += R.barra) DrawRect(Fundo, Ponta + S * Larg * V / R.ki - 1.5f * E, 100 * E, 3 * E, 13 * E);
		float Xh = Ponta; // bolinhas de habilidade, laser e especial
		for (int32 k = 0; k < static_cast<int32>(R.habMax); k++) { const float W = 46 * E; Barra(bD ? Xh - W : Xh, 125 * E, W, 9 * E, Q.hab - k, Q.hab >= k + 1 ? FLinearColor(0.75f, 0.35f, 1.f) : FLinearColor(0.3f, 0.2f, 0.4f), bD); Xh += S * (W + 12 * E); }
		if (Q.cfg.olhos) { const float W = 90 * E; Barra(bD ? Xh - W : Xh, 125 * E, W, 9 * E, Q.cargaL, Q.negou > 0 ? Branco : Q.recarga && !Q.laser ? FLinearColor(0.35f, 0.08f, 0.05f) : FLinearColor(1.f, 0.12f, 0.05f), bD); Xh += S * (W + 12 * E); }
		if (!P.treino) Texto(TEXT("ESPECIAL"), Xh, 119 * E, 20 * E, !Q.temEspecial() ? FLinearColor(0.35f, 0.35f, 0.35f) : bCheio ? Ouro : FLinearColor(0.8f, 0.8f, 0.8f), bD ? 1.f : 0.f);
		if (!P.treino && P.vitAlvo > 1) for (int32 k = 0; k < P.vitAlvo; k++) { const float Xv = L * 0.5f - S * (74 + k * 22) * E - 7 * E; DrawRect(Fundo, Xv - 2 * E, 62 * E, 18 * E, 18 * E); DrawRect(P.vit[i] > k ? Ouro : FLinearColor(0.15f, 0.15f, 0.18f), Xv, 64 * E, 14 * E, 14 * E); }
		if (M->Avisos[i].Tempo > 0.f) Texto(DK::Maiusculas(M->Avisos[i].Texto), Ponta, 205 * E, 44 * E, FLinearColor(1.f, bD ? 0.6f : 1.f, bD ? 0.5f : 1.f, FMath::Min(1.f, M->Avisos[i].Tempo * 3.f)), bD ? 1.f : 0.f);
		if (!C && M->TempoCombo[i] > 0.f) Texto(FString::Printf(TEXT("%d golpes"), M->Combo[i]), Ponta, 150 * E, 46 * E, FLinearColor(1.f, 0.72f, 0.12f, FMath::Min(1.f, M->TempoCombo[i] * 4.f)), bD ? 1.f : 0.f);
	}
	if (C) {}
	else if (P.treino) Texto(TEXT("TREINO"), L * 0.5f, 26 * E, 34 * E, Ouro, 0.5f);
	else { const int32 S = FMath::CeilToInt32(P.tempo); Texto(P.semLimite ? FString(TEXT("--")) : FString::FromInt(S), L * 0.5f, 34 * E, 62 * E, !P.semLimite && S <= 10 ? FLinearColor(1.f, 0.2f, 0.1f) : Branco, 0.5f); }

	if (P.choque.ativo)
	{
		const float W = L * 0.4f, X = L * 0.3f, Y = A * 0.8f;
		DrawRect(Fundo, X - 4 * E, Y - 4 * E, W + 8 * E, 32 * E);
		DrawRect(DK::Cor(P.b.cfg.corUI), X, Y, W, 24 * E); DrawRect(DK::Cor(P.a.cfg.corUI), X, Y, W * P.choque.pos, 24 * E);
		Texto(TEXT("DISPUTA! Aperte soco sem parar"), L * 0.5f, Y - 52 * E, 38 * E, Ouro, 0.5f);
	}
	if (P.a.estado == dk::Est::preso) Texto(TEXT("Aperte soco sem parar para escapar"), L * 0.5f, A * 0.78f, 32 * E, Ouro, 0.5f);
	if (P.a.estado == dk::Est::congelado) Texto(TEXT("Aperte soco sem parar para quebrar o gelo"), L * 0.5f, A * 0.78f, 32 * E, Ouro, 0.5f);
	if (M->Letreiro.Tempo > 0.f) Texto(DK::Maiusculas(M->Letreiro.Texto), L * 0.5f, A * 0.32f, 130 * E, FLinearColor(1.f, 0.8f, 0.3f, FMath::Min(1.f, M->Letreiro.Tempo * 4.f)), 0.5f);
	if (P.fase == dk::Fase::fim && P.vencedor)
	{
		const float Desce = bFinal ? 0.36f : 0.f; // no fim de um ultimate a cena continua à vista
		Texto(P.vencedor == &P.a ? TEXT("VITÓRIA") : TEXT("DERROTA"), L * 0.5f, A * (0.3f + Desce), 130 * E, P.vencedor == &P.a ? Ouro : FLinearColor(1.f, 0.2f, 0.12f), 0.5f);
		for (int32 i = 0; i < 2; i++) { const auto& S = P.l[i]->stats; Texto(FString::Printf(TEXT("%s: %d golpes, %.0f de dano, maior combo %d"), *DK::Texto(P.l[i]->cfg.nome), S.golpes, S.dano, S.maiorCombo), L * 0.5f, A * (0.46f + Desce + i * 0.04f), 30 * E, Branco, 0.5f); }
		Texto(TEXT("Enter luta de novo   F2 dificuldade   F6 seu lutador   F7 rival"), L * 0.5f, A * (0.56f + Desce), 30 * E, Ouro, 0.5f);
	}
	const FString Nivel = DK::Texto(DK::Dados()->nivel(P.op.nivel)->nome);
	if (M->TempoAviso > 0.f) Texto(FString::Printf(TEXT("Dificuldade: %s   Qualidade: %s"), *Nivel, DKQualidade::Nome(DKQualidade::Atual())), L * 0.5f, 170 * E, 34 * E, Branco, 0.5f);
	if (M->bMostraQuadros) Texto(FString::Printf(TEXT("%.0f quadros por segundo"), M->Quadros), L * 0.5f, 130 * E, 26 * E, FLinearColor(0.6f, 1.f, 0.6f), 0.5f);
	if (P.fase == dk::Fase::fim || P.cena) return;
	const dk::Ficha& Eu = P.a.cfg; const std::string& Poder = !Eu.sopro.empty() ? Eu.sopro : !Eu.agarrao.empty() ? Eu.agarrao : Eu.trovao;
	const FString Ajuda[] = {
		FString::Printf(TEXT("WASD mover   Espaço / C subir e descer   Shift passo e voo rápido   J soco   N chute   L defesa   U carregar ki   K rajada (segure: %s)"), Eu.olhos ? TEXT("laser") : Eu.fogo ? TEXT("bola de fogo gigante") : TEXT("várias seguidas")),
		FString::Printf(TEXT("I raio   O %s   H percepção   F vingança   P especial (ki cheio)   L na hora do golpe: contra-ataque   U + Shift: perseguição"), *DK::Texto(Poder)),
		TEXT("Combos: misture J e N e use W ou S junto   F1 esconde a ajuda   F2 dificuldade   F3 quadros por segundo   F4 qualidade   F5 recomeça   F6 seu lutador   F7 rival") };
	if (M->bMostraAjuda) for (int32 i = 0; i < 3; i++) Texto(Ajuda[i], Margem, A - (112 - i * 32) * E, 24 * E, i == 2 ? Ouro : FLinearColor(1, 1, 1, 0.92f));
}
