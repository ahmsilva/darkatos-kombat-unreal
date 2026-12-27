#include "DKPlacar.h"
#include "DKBotoes.h"
#include "DKCamera.h"
#include "DKEfeitos.h"
#include "DKEntrada.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKTelas.h"
#include "Regras/Cena.h"

namespace
{
	const FDKCor Tinta("#17142b"), Sol("#ffd21f"), Vazio("#2b2740"), Branco("#ffffff");
	FDKCor Cor(const std::string& H) { return FDKCor(H.c_str()); }
	FDKLetra Letra(EDKFonte F, float Tam, const FDKCor& C, float Contorno, float Lado = 0.f) { FDKLetra L; L.Fonte = F; L.Tam = Tam; L.Cor = C; L.Contorno = Contorno; L.Lado = Lado; return L; }
	/** barra inclinada com borda: fundo, camadas de cheio e a borda por cima */
	struct FCheio { float V; FDKCor Cima, Baixo; };
	void Barra(FDKPincel& P, float X, float Y, float W, float H, float Bd, float Graus, const FDKCor& Borda, TArrayView<const FCheio> L, bool bDireita)
	{
		P.Inclina(Graus, Y + H / 2); P.Ret(X, Y, W, H, Borda); const float Xi = X + Bd, Yi = Y + Bd, Wi = W - 2 * Bd, Hi = H - 2 * Bd; P.Ret(Xi, Yi, Wi, Hi, Vazio);
		for (const FCheio& C : L) { const float V = Wi * FMath::Clamp(C.V, 0.f, 1.f), Xv = bDireita ? Xi + Wi - V : Xi; P.Ret(Xv, Yi, V, Hi, C.Baixo); P.Ret(Xv, Yi, V, Hi * 0.45f, C.Cima); }
		P.Volta();
	}
	/** a animação de quase todas as mensagens: chega grande, para, some */
	void Pula(float Q, float& Escala, float& Alfa)
	{
		Escala = 1.f; Alfa = 1.f; if (Q < 0.14f) { const float K = DKCurva::Sai(Q / 0.14f); Escala = 1.7f - 0.7f * K; Alfa = K; } else if (Q > 0.75f) Alfa = 1.f - DKCurva::Sai((Q - 0.75f) / 0.25f);
	}
}

void FDKPlacar::Zerar() { Aviso.Idade = Letreiro.Idade = 99.f; Combo[0] = Combo[1] = 0; VeCombo[0] = VeCombo[1] = Corre[0] = Corre[1] = 0.f; }

bool FDKPlacar::Transformando(const dk::Partida& P) { return P.a.estado == dk::Est::transformando || P.b.estado == dk::Est::transformando; }

void FDKPlacar::Passo(const ADKModo& M, float Dt)
{
	const dk::Partida& P = *M.Luta; Aviso.Idade += Dt; Letreiro.Idade += Dt;
	for (int32 i = 0; i < 2; i++)
	{
		const int32 N = P.l[i]->alvo->comboTomado; if (N >= 2) Combo[i] = N;
		VeCombo[i] = FMath::Clamp(VeCombo[i] + (N >= 2 ? Dt : -Dt) / 0.25f, 0.f, 1.f); Corre[i] = FMath::Clamp(Corre[i] + (P.l[i]->dashing && !P.cena && (i == 0 || M.bDividida) ? Dt : -Dt) / 0.15f, 0.f, 1.f);
	}
	const dk::Cena* C = P.cena.get(); Faixa = FMath::Clamp(Faixa + ((C && C->cartao < 3) || Transformando(P) ? Dt : -Dt) / 0.25f, 0.f, 1.f);
	const int32 Cartao = C ? C->cartao : 0; TCartao = Cartao == CartaoVisto ? TCartao + Dt : 0.f; CartaoVisto = Cartao;
}

void FDKPlacar::Fundo(FDKPincel& P, const ADKModo& M) const
{
	for (int32 i = 0; i < 2; i++) if (Corre[i] > 0.f) { const float W = M.bDividida ? P.Larg / 2 : P.Larg; P.Riscos(i * W * (M.bDividida ? 1 : 0), 0, W, P.Alt, 0.75f * DKCurva::Suave(Corre[i])); }
	if (M.bDividida) P.Ret(P.Larg / 2 - 3, 104, 6, P.Alt - 104, Tinta);
}

void FDKPlacar::Painel(FDKPincel& P, const ADKModo& M, int32 i) const
{
	const dk::Partida& L = *M.Luta; const dk::Lutador& Q = *L.l[i]; const dk::Regras& R = L.R; const bool bD = i == 1; const float S = bD ? -1.f : 1.f;
	const float W = FMath::Min(0.42f * P.Larg, 560.f), Col = W - 88, Fora = bD ? P.Larg - 20 : 20.f; auto X = [&](float De, float Tam) { return bD ? Fora - De - Tam : Fora + De; }; // De: distância da beirada de fora
	/* retrato */
	const float Xr = X(0, 78); P.Inclina(-8, 63.5f); P.Ret(Xr, 24.5f, 78, 78, Tinta); P.Ret(Xr + 3, 27.5f, 72, 72, Cor(Q.cfg.corUI));
	if (M.Palco) if (UMaterialInstanceDynamic* F = M.Palco->Retrato(Q.cfg.sombra.empty() ? DK::Texto(Q.cfg.id) : TEXT("darkatos_") + DK::Texto(Q.cfg.modelo))) P.Foto(F, Xr + 3, 27.5f, 72, 72, FBox2f(FVector2f(0.1f, 0), FVector2f(0.9f, 1)));
	P.Volta();
	FDKLetra N = Letra(EDKFonte::Oswald, 20, Branco, 5, bD); N.Espaco = 30; P.Texto((L.op.dois ? FString::Printf(TEXT("J%d "), i + 1) : FString()) + DK::Maiusculas(DK::Texto(Q.cfg.nome)), bD ? Fora - 88 : Fora + 88, 28, N);
	const bool bBaixa = Q.vida < 300; const FCheio Vida[2] = { { float(Q.vidaFantasma / R.vida), "#ff3b3b", "#ff3b3b" }, { float(Q.vida / R.vida), bBaixa ? "#ffb04a" : "#a7f35a", bBaixa ? "#f0561d" : "#4fc02c" } };
	Barra(P, X(88, Col), 42, Col, 25, 3, -24, Tinta, Vida, bD);
	/* ki ou concentração, em cinco partes; cheio, a borda acende */
	const float Wk = Col * 0.72f, Xk = X(88, Wk); const bool bCheio = Q.ki >= R.ki - 0.5; if (bCheio) { P.Inclina(-24, 78.5f); P.Brilho(Xk, 71, Wk, 15, 3, 12, Q.cfg.usaKi ? "#6fd8ff" : "#e4ecff"); P.Volta(); }
	const FCheio Ki[1] = { { float(Q.ki / R.ki), Q.cfg.usaKi ? "#8fe4ff" : "#ffffff", Q.cfg.usaKi ? "#1fa3f5" : "#93a9cc" } }; Barra(P, Xk, 71, Wk, 15, 3, -24, bCheio ? Branco : Tinta, Ki, bD);
	P.Inclina(-24, 78.5f); for (int32 k = 1; k <= 5; k++) P.Ret(Xk + 3 + (Wk - 6) * k / 5 - 3, 74, 3, 9, Tinta); P.Volta();
	P.Texto(Q.cfg.usaKi ? TEXT("KI") : TEXT("CONCENTRAÇÃO"), bD ? Fora - 88 - Wk - 12 : Fora + 88 + Wk + 12, 78.5f, Letra(EDKFonte::BarlowForte, 12, bCheio ? Branco : FDKCor("#cfc9e2"), 3, bD));
	/* habilidades */
	for (int32 k = 0; k < int32(R.habMax); k++)
	{
		const bool bT = Q.transformado(); const float n = FMath::Clamp(float(Q.hab) - k, 0.f, 1.f), Xh = X(92 + 22 * k, 15), Yh = 93; const bool b = n >= 1.f; if (b) P.Brilho(Xh, Yh, 15, 15, 0, 7, bT ? "#a06bff" : "#ffd21f");
		P.Roda(45, Xh + 7.5f, Yh + 7.5f); P.Ret(Xh, Yh, 15, 15, Tinta); P.Ret(Xh + 2, Yh + 2, 11, 11, b ? bT ? FDKCor("#c9b3ff") : Sol : Vazio); if (!b && n > 0.f) P.Ret(Xh + 2, Yh + 2, 11 * n, 11, bT ? "#a06bff" : "#ffb02e"); P.Volta();
	}
	float De = 92 + 22 * int32(R.habMax) - 7 + 15; const float Ym = 100.5f;
	if (Q.cfg.olhos)
	{
		const bool bSeco = Q.recarga && !Q.laser, bNega = Q.negou > 0; FDKLetra T = Letra(EDKFonte::BarlowForte, 12, bSeco ? "#b9b3cf" : "#ffffff", 3, bD); const float Wt = P.Mede(TEXT("LASER"), T);
		P.Texto(TEXT("LASER"), bD ? Fora - De : Fora + De, Ym, T); De += Wt + 6; const float Xl = X(De, 92); if (bNega) { P.Inclina(-24, Ym); P.Brilho(Xl, Ym - 5.5f, 92, 11, 2, 8, "#ff2414"); P.Volta(); }
		const FCheio Lz[1] = { { float(Q.cargaL), bSeco ? "#8d86a8" : "#ff8a70", bSeco ? "#8d86a8" : "#ff2414" } }; Barra(P, Xl, Ym - 5.5f, 92, 11, 2, -24, bNega ? Branco : Tinta, Lz, bD); De += 92 + 8;
	}
	const bool bTem = Q.temEspecial(); FDKLetra T = Letra(EDKFonte::BarlowForte, 13, bTem ? Sol : FDKCor("#8d86a8"), 3, bD); const float Wt = P.Texto(TEXT("ESPECIAL"), bD ? Fora - De : Fora + De, Ym, T); if (!bTem) P.Ret(X(De, Wt), Ym, Wt, 1.5f, T.Cor);
}

/** seta em cima do rival, com a distância */
void FDKPlacar::Alvo(FDKPincel& P, const ADKModo& M, int32 i) const
{
	const dk::Partida& L = *M.Luta; const dk::Lutador &Q = *L.l[i], &R = *Q.alvo; if (L.fase != dk::Fase::luta || L.cena || (Q.raio && !Q.raio->fogo) || (L.op.dois && !M.bDividida)) return;
	const FDKCamera& C = *M.Cams[i]; dk::V Onde = R.pos; if ((R.pos - R.posAntes).tam() < 1.8) { Onde = R.posAntes; Onde.rumo(R.pos, L.entre); }
	const float W = M.bDividida ? P.Larg / 2 : P.Larg; const FVector D = C.Giro.UnrotateVector(DK::Lugar(Onde) + FVector(0, 0, (R.cfg.altura + 0.45) * 100) - C.Lugar); if (D.X < 10) return;
	const double T = FMath::Tan(FMath::DegreesToRadians(C.Abertura / 2.0)), Nx = D.Y / D.X / T, Ny = D.Z / D.X / T * (W / P.Alt); if (FMath::Abs(Nx) > 1.02 || FMath::Abs(Ny) > 1.02) return;
	const float X = W * (i && M.bDividida ? 1 : 0) + W * (Nx + 1) / 2, Y = P.Alt * (1 - Ny) / 2; const FVector2f F[3] = { { X - 13, Y - 26 }, { X + 13, Y - 26 }, { X, Y - 13 } };
	P.Linha(F, 3, FDKCor("#00000060"), true); P.Forma(F, "#ff4b2b"); const double Dist = (Q.pos - R.pos).tam();
	if (Dist > 6) { FDKLetra N = Letra(EDKFonte::Barlow, 18, Branco, 0, 0.5f); N.Halo = 5; P.Texto(FString::Printf(TEXT("%d m"), int32(FMath::RoundToInt(Dist))), X, Y - 40, N); }
}

/** os comandos do Treino, na linha de baixo */
void FDKPlacar::Dica(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Ficha& F = L.a.cfg; const std::string& Poder = !F.sopro.empty() ? F.sopro : !F.agarrao.empty() ? F.agarrao : F.trovao; const FString Hab = DK::Texto(Poder).ToLower();
	const bool bPad = M.Entrada->bControle, bPS = M.Entrada->EmUso().bPlaystation, bC = L.entradas[0].classico; const FString D = bC ? TEXT("LB") : TEXT("RB"), G = bC ? TEXT("LT") : TEXT("RT");
	using FPar = TPair<FString, FString>; TArray<FPar> T;
	if (bPad) T = { FPar(TEXT("X"), TEXT("soco")), FPar(TEXT("B"), TEXT("chute")), FPar(TEXT("Y"), TEXT("ki")), FPar(TEXT("A"), TEXT("passo")), FPar(D, TEXT("defesa")), FPar(TEXT("L3"), TEXT("percepção")), FPar(G, TEXT("carregar")), FPar(G + TEXT("+Y"), TEXT("raio")), FPar(G + TEXT("+X"), Hab), FPar(TEXT("X+A"), TEXT("investida")), FPar(G + TEXT("+B"), TEXT("ESPECIAL")), FPar(TEXT("☰"), TEXT("TESTES")), FPar(TEXT("⧉"), TEXT("recomeça")) };
	else T = { FPar(TEXT("J"), TEXT("soco")), FPar(TEXT("N"), TEXT("chute")), FPar(TEXT("K"), TEXT("ki")), FPar(TEXT("Shift"), TEXT("passo")), FPar(TEXT("L"), TEXT("defesa")), FPar(TEXT("H"), TEXT("percepção")), FPar(TEXT("U"), TEXT("carregar")), FPar(TEXT("I"), TEXT("raio")), FPar(TEXT("O"), Hab), FPar(TEXT("J+Shift"), TEXT("investida")), FPar(TEXT("P"), TEXT("ESPECIAL")), FPar(TEXT("Esc"), TEXT("TESTES")), FPar(TEXT("R"), TEXT("recomeça")) };
	if (!F.transforma.empty()) T.Insert(FPar(bPad ? TEXT("R3") : TEXT("F"), TEXT("transformação (3 losangos)")), T.Num() - 2);
	if (L.a.transformado()) for (FPar& X : T) { if (X.Value == TEXT("raio")) X.Value = TEXT("chamas negras"); else if (X.Value == Hab) X.Value = TEXT("puxão"); }
	if (!F.usaKi) for (FPar& X : T) { if (X.Value == TEXT("ki")) X.Value = TEXT("laser"); else if (X.Value == TEXT("carregar")) X.Value = TEXT("concentrar"); }
	FDKLetra A = Letra(EDKFonte::BarlowForte, 20, Sol, 0), B = Letra(EDKFonte::Barlow, 20, Branco, 0); A.Halo = B.Halo = 6; A.SombraY = B.SombraY = 2; A.CorHalo = B.CorHalo = A.CorSombra = B.CorSombra = Tinta;
	auto Um = [&](FDKPincel* Q, const FPar& X, float x, float Y) { const float W = bPad ? DKBotoes::Frase(Q, X.Key, x + 15, Y, A, bPS) : Q ? Q->Texto(X.Key, x + 15, Y, A) : P.Mede(X.Key, A); if (Q) Q->Texto(X.Value, x + 20 + W, Y, B); return 20 + W + P.Mede(X.Value, B); };
	TArray<TArray<int32>> Linhas; float X = 0; for (int32 i = 0; i < T.Num(); i++) { const float W = Um(nullptr, T[i], 0, 0); if (!Linhas.Num() || X + W > P.Larg * 0.94f) { Linhas.AddDefaulted(); X = 0; } Linhas.Last().Add(i); X += W; }
	for (int32 l = 0; l < Linhas.Num(); l++) { float W = 0; for (int32 i : Linhas[l]) W += Um(nullptr, T[i], 0, 0); float x = (P.Larg - W) / 2 - 7; for (int32 i : Linhas[l]) x += Um(&P, T[i], x, P.Alt - 22 - 27 * (Linhas.Num() - l - 0.5f)); }
}

void FDKPlacar::Desenha(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Cena* C = L.cena.get(); const float Cx = P.Larg / 2; float E, A;
	if (!(C && C->final) && L.fase != dk::Fase::fim)
	{
		const bool bLimpa = C || Transformando(L); // sem barras nem comandos por cima da cena
		if (!bLimpa) for (int32 i = 0; i < 2; i++) Painel(P, M, i); // nas cenas a faixa preta de cima cobre os dois
		if (!bLimpa && !L.treino)
		{
			const int32 S = FMath::CeilToInt32(L.tempo); P.Texto(L.semLimite ? FString(TEXT("∞")) : FString::FromInt(S), Cx, 40, Letra(EDKFonte::Oswald, 52, !L.semLimite && S <= 10 ? "#ff5a3c" : "#ffffff", 8, 0.5f));
			if (L.vitAlvo > 1) for (int32 i = 0; i < 2; i++) for (int32 k = 0; k < L.vitAlvo; k++) { const float X = Cx + (i ? 1 : -1) * (8 + 8.5f + 23 * k); const bool b = L.vit[i] > k; if (b) P.Brilho(X - 6, 74.5f, 12, 12, 2, 8, "#ffd21f"); P.Circulo(X, 80.5f, 8.5f, Tinta); P.Circulo(X, 80.5f, 5.5f, b ? Sol : Vazio); }
		}
		if (!bLimpa) for (int32 i = 0; i < (L.op.dois ? 2 : 1); i++) if (VeCombo[i] > 0.f && Combo[i] >= 2)
		{
			const FDKLetra N = Letra(EDKFonte::Oswald, 54, Sol, 9), T = Letra(EDKFonte::Oswald, 22, Branco, 6); const FString S = FString::FromInt(Combo[i]); const float Wn = P.Mede(S, N), W = Wn + P.Mede(TEXT(" golpes"), T), X = i ? P.Larg - 28 - W : 28.f, Y = 0.32f * P.Alt + 27;
			P.Roda(i ? 5 : -5, X + W / 2, Y, DKCurva::Suave(VeCombo[i])); P.Texto(S, X, Y, N); P.Texto(TEXT(" golpes"), X + Wn, Y + 12, T); P.Volta();
		}
		if (Aviso.Vale())
		{
			Pula(Aviso.Idade / Aviso.Dura, E, A); const bool b = M.bDividida; const float Tam = b ? 38 : 56, X = b ? P.Larg * (Aviso.Lado ? 0.75f : 0.25f) : Cx, Y = P.Alt * 0.83f - Tam * 0.675f;
			P.Aumenta(E, X, Y, A); P.Texto(Aviso.Texto, X, Y, Letra(EDKFonte::Metal, Tam, Aviso.Lado ? "#ffc4b8" : "#ffffff", b ? 7 : 10, 0.5f)); P.Volta();
		}
		if (L.treino && !bLimpa) Dica(P, M);
		if (!bLimpa) for (int32 i = 0; i < (L.op.dois ? 2 : 1); i++) Alvo(P, M, i);
		if (L.choque.ativo)
		{
			const float Y = 0.64f * P.Alt; P.Texto(TEXT("APERTE SOCO SEM PARAR!"), Cx, Y + 20.5f, Letra(EDKFonte::Oswald, 28, Branco, 7, 0.5f)); const float Yb = Y + 49.5f, V = 592 * FMath::Clamp(float(L.choque.pos), 0.f, 1.f);
			P.Inclina(-20, Yb + 15); P.Ret(Cx - 300, Yb, 600, 30, Tinta); P.Ret(Cx - 296, Yb + 4, 592, 22, Cor(L.b.cfg.corUI)); P.Ret(Cx - 296, Yb + 4, V, 22, Cor(L.a.cfg.corUI)); P.Ret(Cx - 296 + FMath::Max(0.f, V - 6), Yb + 4, FMath::Min(6.f, V), 22, Branco); P.Volta();
		}
	}
	if (Letreiro.Vale()) { Pula(Letreiro.Idade / Letreiro.Dura, E, A); const float Tam = FMath::Clamp(0.13f * P.Larg, 60.f, 190.f); P.Aumenta(E, Cx, P.Alt / 2, A); P.Texto(Letreiro.Texto, Cx, P.Alt / 2, Letra(EDKFonte::Metal, Tam, Sol, Tam * 0.14f, 0.5f)); P.Volta(); }
}

void FDKPlacar::Cena(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Cena* C = L.cena.get(); const float H = P.Alt * 0.11f, F = H * DKCurva::Suave(Faixa), Cx = P.Larg / 2;
	if (F > 0.3f) { P.Ret(0, -2, P.Larg, F + 2, "#000000"); P.Ret(0, P.Alt - F, P.Larg, F + 2, "#000000"); }
	const FString Legenda = M.bPausado ? FString() : C && C->legenda ? DK::Texto(C->textoFinal()) : DK::Texto(L.legenda);
	if (!Legenda.IsEmpty()) { FDKLetra T = Letra(EDKFonte::Barlow, 36, Branco, 5, 0.5f); T.CorContorno = "#000000"; const float W = FMath::Min(900.f, P.Larg * 0.9f), Alt = 43.2f * P.Quebra(Legenda, W, T).Num(); P.Bloco(Legenda, Cx - W / 2, P.Alt - H - 14 - Alt, W, 43.2f, T); }
	const int32 Cartao = C ? C->cartao : 0; if (Cartao != 1 && Cartao != 2) return;
	auto Bate = [&](const FString& S, float Y, const FDKLetra& T, bool bEste) { const float K = bEste ? DKCurva::Entra(FMath::Clamp(TCartao / 0.3f, 0.f, 1.f)) : 1.f; P.Aumenta(3 - 2 * K, Cx, Y, K); P.Texto(S, Cx, Y, T); P.Volta(); };
	FDKLetra U = Letra(EDKFonte::Metal, 230, "#ff3a1c", 11.5f, 0.5f), N = Letra(EDKFonte::Metal, 60, "#ffe9b0", 7.2f, 0.5f); U.CorContorno = N.CorContorno = "#1a0403";
	Bate(TEXT("ULTIMATE"), 786.6f, U, Cartao == 1); if (Cartao == 2) Bate(DK::Texto(C->nomeFinal()), 917.4f, N, true);
}
