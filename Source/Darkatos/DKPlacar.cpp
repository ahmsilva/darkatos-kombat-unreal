#include "DKPlacar.h"
#include "DKBotoes.h"
#include "DKCamera.h"
#include "DKEfeitos.h"
#include "DKEntrada.h"
#include "DKLutador.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKTelas.h"
#include "DKVisual.h"
#include "Regras/Cena.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	using DKVisual::Aco2; using DKVisual::Branco; using DKVisual::Brasa; using DKVisual::Fio; using DKVisual::Nevoa; using DKVisual::Osso;
	const FDKCor &Tinta = DKVisual::Noite, &Sol = DKVisual::Prata, &Vazio = DKVisual::Aco2;
	FDKCor Cor(const std::string& H) { return FDKCor(H.c_str()); }
	FDKLetra Letra(EDKFonte F, float Tam, const FDKCor& C, float Contorno, float Lado = 0.f) { FDKLetra L; L.Fonte = F; L.Tam = Tam; L.Cor = C; L.Contorno = Contorno; L.CorContorno = Tinta; L.Lado = Lado; return L; }
	/** barra inclinada com borda: fundo, camadas de cheio e a borda por cima */
	struct FCheio { float V; FDKCor Cima, Baixo; };
	void Barra(FDKPincel& P, float X, float Y, float W, float H, float Bd, float Graus, const FDKCor& Borda, TArrayView<const FCheio> L, bool bDireita)
	{
		P.Inclina(Graus, Y + H / 2); P.Ret(X, Y, W, H, Borda); const float Xi = X + Bd, Yi = Y + Bd, Wi = W - 2 * Bd, Hi = H - 2 * Bd; P.Ret(Xi, Yi, Wi, Hi, Vazio);
		for (const FCheio& C : L) { const float V = Wi * FMath::Clamp(C.V, 0.f, 1.f), Xv = bDireita ? Xi + Wi - V : Xi; const FDKParada G[4] = { { 0, C.Cima.Mistura(Branco, 0.3f) }, { 0.45f, C.Cima }, { 0.5f, C.Baixo }, { 1, C.Baixo.Mistura(Tinta, 0.25f) } }; if (V > 0.f) { P.Degrade(Xv, Yi, V, Hi, G, false); P.Ret(Xv, Yi + 1, V, 1.5f, Branco.Com(0.45f)); } }
		P.Volta();
	}
	/** batendo, apanhando ou soltando poder; parado, andando, na defesa ou caído ele fica sério */
	bool Brigando(dk::Est E) { using dk::Est; switch (E) { case Est::livre: case Est::defesa: case Est::percepcao: case Est::caido: case Est::congelado: case Est::vitoria: case Est::espera: return false; default: return true; } }
	/** a animação de quase todas as mensagens: chega grande, para, some */
	void Pula(float Q, float& Escala, float& Alfa)
	{
		Escala = 1.f; Alfa = 1.f; if (Q < 0.14f) { const float K = DKCurva::Sai(Q / 0.14f); Escala = 1.7f - 0.7f * K; Alfa = K; } else if (Q > 0.75f) Alfa = 1.f - DKCurva::Sai((Q - 0.75f) / 0.25f);
	}
}

void FDKPlacar::Zerar() { Aviso.Idade = Letreiro.Idade = 99.f; Combo[0] = Combo[1] = 0; VeCombo[0] = VeCombo[1] = Briga[0] = Briga[1] = Brava[0] = Brava[1] = 0.f; Duelo = {}; Luva = {}; }

bool FDKPlacar::Entrando(const dk::Partida& P) { return P.naEntrada(0) >= 0 || P.naEntrada(1) >= 0; }
bool FDKPlacar::Transformando(const dk::Partida& P) { return P.a.estado == dk::Est::transformando || P.b.estado == dk::Est::transformando || P.a.noPlaneta() || P.b.noPlaneta(); }

void FDKPlacar::Passo(const ADKModo& M, float Dt)
{
	const dk::Partida& P = *M.Luta; Aviso.Idade += Dt; Letreiro.Idade += Dt;
	for (int32 i = 0; i < 2; i++)
	{
		const int32 N = P.l[i]->alvo->comboTomado; if (N >= 2) Combo[i] = N;
		VeCombo[i] = FMath::Clamp(VeCombo[i] + (N >= 2 ? Dt : -Dt) / 0.25f, 0.f, 1.f);
		Briga[i] = Brigando(P.l[i]->estado) ? 0.7f : FMath::Max(0.f, Briga[i] - Dt); // a cara de luta dura um pouco mais que o golpe, senão piscaria entre um soco e outro
		Brava[i] = FMath::Clamp(Brava[i] + (Briga[i] > 0.f ? Dt / 0.07f : -Dt / 0.25f), 0.f, 1.f);
	}
	const auto& H = P.choque; if (H.ativo && !Duelo.bNoAr) Duelo = {}; if (!H.ativo && Duelo.bNoAr) Duelo.Fim = 0.f; Duelo.bNoAr = H.ativo; Duelo.T += Dt; Duelo.Fim += H.ativo ? 0.f : Dt;
	for (int32 i = 0; i < 2; i++) { Duelo.Pulso[i] += Dt; if (H.ativo && H.apertos[i] != Duelo.Visto[i]) { Duelo.Visto[i] = H.apertos[i]; Duelo.Pulso[i] = 0.f; } }
	const float Lim = dk::Partida::CHOQUE_LIMITE, Quer = H.ativo ? FMath::Clamp((float(H.pos) - Lim) / (1 - 2 * Lim), 0.f, 1.f) : H.pos >= 0.5 ? 1.f : 0.f; Duelo.Pos += (Quer - Duelo.Pos) * (1 - FMath::Exp(-Dt * 14.f));
	const auto& S = P.troca; if (S.ativo && !Luva.bNoAr) Luva = {}; if (!S.ativo && Luva.bNoAr) Luva.Fim = 0.f; Luva.bNoAr = S.ativo; Luva.T += Dt; Luva.Fim += S.ativo ? 0.f : Dt;
	Luva.Pos += (float(S.pos) - Luva.Pos) * (1 - FMath::Exp(-Dt * 12.f));
	const dk::Cena* C = P.cena.get(); Faixa = FMath::Clamp(Faixa + ((C && C->cartao < 3) || Transformando(P) || Entrando(P) ? Dt : -Dt) / 0.25f, 0.f, 1.f);
	const int32 Cartao = C ? C->cartao : 0; TCartao = Cartao == CartaoVisto ? TCartao + Dt : 0.f; CartaoVisto = Cartao;
}

void FDKPlacar::Fundo(FDKPincel& P, const ADKModo& M) const
{
	if (M.bDividida) P.Ret(P.Larg / 2 - 3, 128, 6, P.Alt - 128, Tinta);
}

void FDKPlacar::Cara(FDKPincel& P, const ADKModo& M, int32 i, float X, float Y, float Lado) const
{
	if (!M.Palco) return; const dk::Ficha& Q = M.Luta->l[i]->cfg; UMaterialInstanceDynamic* const Seria = M.Palco->Icone(Q, i); UMaterialInstanceDynamic* const Luta = M.Palco->Icone(Q, i, true); const float V = Luta ? Brava[i] : 0.f;
	if (Seria && V < 1.f) P.Foto(Seria, X, Y, Lado, Lado); if (V > 0.f) P.Foto(Luta, X, Y, Lado, Lado, FBox2f(FVector2f(0, 0), FVector2f(1, 1)), 1.f, V); // na troca uma aparece por cima da outra
}

void FDKPlacar::Painel(FDKPincel& P, const ADKModo& M, int32 i) const
{
	const dk::Partida& L = *M.Luta; const dk::Lutador& Q = *L.l[i]; const dk::Regras& R = L.R; const bool bD = i == 1; const float S = bD ? -1.f : 1.f;
	const float W = FMath::Min(0.41f * P.Larg, 600.f), Col = W - 104, Fora = bD ? P.Larg - 28 : 28.f; auto X = [&](float De, float Tam) { return bD ? Fora - De - Tam : Fora + De; }; // De: distância da beirada de fora
	/* retrato: a cabeça passa por cima da moldura */
	Cara(P, M, i, bD ? P.Larg - 140 : 16.f, 12, 120);
	FDKLetra N = Letra(EDKFonte::Teko, 25, Osso, 4, bD); N.Espaco = 30; DKVisual::Dito(P, (L.op.dois ? FString::Printf(TEXT("J%d "), i + 1) : FString()) + DK::Maiusculas(DK::Texto(Q.cfg.nome)), bD ? Fora - 118 : Fora + 118, 35, N);
	/* 3 barras de vida estilo Dragon Ball Budokai Tenkaichi: um terço da vida em cada: verde -> laranja -> vermelho -> Preta */
	const float Pct = FMath::Clamp(float(Q.vida / Q.cfg.vida), 0.f, 1.f), Ghost = FMath::Clamp(float(Q.vidaFantasma / Q.cfg.vida), Pct, 1.f);
	constexpr float T1 = 1.f / 3.f, T2 = 2.f / 3.f;
	FCheio Vida[3];
	if (Pct > T2)
	{
		Vida[0] = { 1.f, "#ffa62e", "#e06a00" };
		Vida[1] = { FMath::Clamp((Ghost - T2) * 3.f, 0.f, 1.f), "#ffffff", "#c3c9d2" };
		Vida[2] = { FMath::Clamp((Pct - T2) * 3.f, 0.f, 1.f), "#7be356", "#1f9430" };
	}
	else if (Pct > T1)
	{
		Vida[0] = { 1.f, "#ff4a4a", "#a80c1e" };
		Vida[1] = { FMath::Clamp((Ghost - T1) * 3.f, 0.f, 1.f), "#ffffff", "#c3c9d2" };
		Vida[2] = { FMath::Clamp((Pct - T1) * 3.f, 0.f, 1.f), "#ffa62e", "#e06a00" };
	}
	else
	{
		Vida[0] = { 1.f, "#0a0607", "#0a0607" };
		Vida[1] = { FMath::Clamp(Ghost * 3.f, 0.f, 1.f), "#ffffff", "#c3c9d2" };
		Vida[2] = { FMath::Clamp(Pct * 3.f, 0.f, 1.f), "#ff4a4a", "#a80c1e" };
	}
	Barra(P, X(104, Col), 51, Col, 30, 3, -24, Tinta, Vida, bD);
	/* ki ou concentração, em cinco partes; cheio, a borda acende. O ki é azul, cor que a vida nunca tem (verde, laranja, vermelho e branco); a concentração do Dedos é cinza */
	const float Wk = Col * 0.72f, Xk = X(110, Wk); const bool bCheio = Q.ki >= R.ki - 0.5; if (bCheio) { P.Inclina(-24, 93); P.Brilho(Xk, 86, Wk, 14, 3, 12, Q.cfg.usaKi ? FDKCor("#2f9bff") : Osso); P.Volta(); }
	const FCheio Ki[1] = { { float(Q.ki / R.ki), Q.cfg.usaKi ? "#58ccff" : "#ffffff", Q.cfg.usaKi ? "#0f5fe6" : "#a9adb5" } }; Barra(P, Xk, 86, Wk, 14, 2, -24, bCheio ? Branco : Tinta, Ki, bD);
	P.Inclina(-24, 93); for (int32 k = 1; k < 5; k++) P.Ret(Xk + 2 + (Wk - 4) * k / 5 - 2, 86, 4, 14, Tinta); P.Volta();
	P.Texto(Q.cfg.chakra ? TEXT("CHAKRA") : Q.cfg.usaKi ? TEXT("KI") : TEXT("CONCENTRAÇÃO"), bD ? Fora - 110 - Wk - 12 : Fora + 110 + Wk + 12, 93, Letra(EDKFonte::RajdhaniForte, 14, bCheio ? Branco : Osso, 3, bD));
	/* habilidades */
	for (int32 k = 0; k < int32(R.habMax); k++)
	{
		const bool bT = Q.transformado(), bS = Q.soberano(), bL = Q.lendario(); const float n = FMath::Clamp(float(Q.hab) - k, 0.f, 1.f), Xh = X(110 + 24 * k, 15), Yh = 109.5f; const bool b = n >= 1.f; if (b) P.Brilho(Xh, Yh, 15, 15, 0, 7, bS ? "#ff3a24" : bL ? "#3dff2e" : bT ? "#ff3a50" : "#cdd5df");
		P.Roda(45, Xh + 7.5f, Yh + 7.5f); P.Ret(Xh, Yh, 15, 15, Tinta); P.Ret(Xh + 2, Yh + 2, 11, 11, b ? bS ? FDKCor("#ff9c86") : bL ? FDKCor("#b4ff9c") : bT ? FDKCor("#ffb0a8") : Sol : Vazio); if (!b && n > 0.f) P.Ret(Xh + 2, Yh + 2, 11 * n, 11, bS ? "#ff3a24" : bL ? "#3dff2e" : bT ? "#ff3a50" : "#8a929e"); P.Volta();
	}
	if (Q.transformado()) // quanto a forma ainda dura; nos últimos 5 segundos pisca
	{
		const float Wf = 24 * int32(R.habMax) - 9, Resta = FMath::Clamp(float(Q.tTrans / R.transDura), 0.f, 1.f), Wr = (Wf - 2) * Resta; const bool bPisca = Q.tTrans < 5 && FMath::Fmod(Q.tTrans, 0.5) < 0.2;
		P.Ret(X(110, Wf), 131, Wf, 6, Tinta); if (Wr > 0.f) P.Ret(X(111, Wr), 132, Wr, 4, bPisca ? FDKCor("#ffffff") : Q.soberano() ? FDKCor("#ff3a24") : Q.lendario() ? FDKCor("#3dff2e") : FDKCor("#ff3a50"));
	}
	float De = 110 + 24 * int32(R.habMax) + 6; const float Ym = 117.f;
	if (Q.cfg.olhos)
	{
		const bool bSeco = Q.recarga && !Q.laser, bNega = Q.negou > 0; FDKLetra T = Letra(EDKFonte::RajdhaniForte, 14, bSeco ? "#a9adb5" : "#ffffff", 3, bD); const float Wt = P.Mede(TEXT("LASER"), T);
		P.Texto(TEXT("LASER"), bD ? Fora - De : Fora + De, Ym, T); De += Wt + 6; const float Xl = X(De, 92); if (bNega) { P.Inclina(-24, Ym); P.Brilho(Xl, Ym - 5.5f, 92, 11, 2, 8, "#ff2414"); P.Volta(); }
		const FCheio Lz[1] = { { float(Q.cargaL), bSeco ? "#7f838b" : "#ff8a70", bSeco ? "#7f838b" : "#ff2414" } }; Barra(P, Xl, Ym - 5.5f, 92, 11, 2, -24, bNega ? Branco : Tinta, Lz, bD); De += 92 + 8;
	}
	const bool bTem = Q.temEspecial(); FDKLetra T = Letra(EDKFonte::RajdhaniForte, 15, bTem ? Sol : Nevoa, 3, bD); const float Wt = P.Texto(TEXT("ESPECIAL"), bD ? Fora - De : Fora + De, Ym, T); if (!bTem && Q.usouEsp) P.Ret(X(De, Wt), Ym, Wt, 1.5f, T.Cor); // riscado: já foi; só apagado: sem especial
	/* nas duplas, quem está no banco: rosto, vida e se a troca já pode sair */
	if (!L.op.dupla() || !L.reserva[i].quem) return;
	const auto& B = L.reserva[i]; const bool bVivo = B.vida > 0, bPode = bVivo && L.cdReveza[i] <= 0 && L.caiu[i] <= 0; const float Yb = 150, Xb = X(88, 190), Vb = float(B.vida / B.quem->vida), Al = bVivo ? bPode ? 1.f : 0.7f : 0.3f;
	if (M.Palco) if (UMaterialInstanceDynamic* F = M.Palco->Icone(*B.quem, i)) P.Foto(F, X(18, 62), Yb - 8, 62, 62, FBox2f(FVector2f(0.f), FVector2f(1.f)), 1.f, Al);
	DKVisual::Dito(P, DK::Maiusculas(DK::Texto(B.quem->nome)), bD ? Fora - 92 : Fora + 92, Yb + 7, Letra(EDKFonte::Teko, 18, Osso.Com(Al), 3, bD));
	const FCheio Vb1[1] = { { Vb, Vb > T2 ? "#7be356" : Vb > T1 ? "#ffa62e" : "#ff4a4a", Vb > T2 ? "#1f9430" : Vb > T1 ? "#e06a00" : "#a80c1e" } }; Barra(P, Xb, Yb + 20, 190, 11, 2, -24, Tinta, Vb1, bD);
	const FString Diz = !bVivo ? FString(TEXT("FORA")) : bPode ? FString(TEXT("TROCA")) : FString::Printf(TEXT("TROCA EM %d"), FMath::Max(1, FMath::CeilToInt32(L.cdReveza[i]))); P.Texto(Diz, bD ? Fora - 86 : Fora + 86, Yb + 42, Letra(EDKFonte::RajdhaniForte, 14, bPode ? Branco : Nevoa, 3, bD));
}

/** seta em cima do rival, com a distância */
void FDKPlacar::Alvo(FDKPincel& P, const ADKModo& M, int32 i) const
{
	const dk::Partida& L = *M.Luta; const dk::Lutador &Q = *L.l[i], &R = *Q.alvo; if (L.fase != dk::Fase::luta || L.cena || L.choque.ativo || L.troca.ativo || (Q.raio && !Q.raio->fogo) || (L.op.dois && !M.bDividida)) return;
	const FDKCamera& C = *M.Cams[i]; dk::V Onde = R.pos; if (!R.pulou()) { Onde = R.posAntes; Onde.rumo(R.pos, L.entre); }
	const float W = M.bDividida ? P.Larg / 2 : P.Larg; const FVector D = C.Giro.UnrotateVector(DK::Lugar(Onde) + FVector(0, 0, (R.cfg.altura + 0.45) * 100) - C.Lugar); if (D.X < 10) return;
	const double T = FMath::Tan(FMath::DegreesToRadians(C.Abertura / 2.0)), Nx = D.Y / D.X / T, Ny = D.Z / D.X / T * (W / P.Alt); if (FMath::Abs(Nx) > 1.02 || FMath::Abs(Ny) > 1.02) return;
	const float X = W * (i && M.bDividida ? 1 : 0) + W * (Nx + 1) / 2, Y = P.Alt * (1 - Ny) / 2; const FVector2f F[3] = { { X - 13, Y - 26 }, { X + 13, Y - 26 }, { X, Y - 13 } };
	P.Linha(F, 3, FDKCor("#00000060"), true); P.Forma(F, "#ff3a2a"); const double Dist = (Q.pos - R.pos).tam();
	if (Dist > 6) { FDKLetra N = Letra(EDKFonte::Rajdhani, 18, Branco, 0, 0.5f); N.Halo = 5; P.Texto(FString::Printf(TEXT("%d m"), int32(FMath::RoundToInt(Dist))), X, Y - 40, N); }
}

/** os comandos do Treino, na linha de baixo */
void FDKPlacar::Dica(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Ficha& F = L.a.cfg; const std::string& Poder = !F.sopro.empty() ? F.sopro : !F.agarrao.empty() ? F.agarrao : F.trovao; const FString Hab = DK::Texto(Poder).ToLower();
	const bool bPad = M.Entrada->bControle, bPS = M.Entrada->EmUso().bPlaystation, bC = L.entradas[0].classico; const FString D = bC ? TEXT("LB") : TEXT("RB"), G = bC ? TEXT("LT") : TEXT("RT");
	using FPar = TPair<FString, FString>; TArray<FPar> T; const FString Cam = L.op.camLivre ? TEXT("câmera no rival") : TEXT("câmera livre"); // o que o botão faz agora
	if (bPad) T = { FPar(TEXT("X"), TEXT("soco")), FPar(TEXT("B"), TEXT("chute")), FPar(TEXT("Y"), TEXT("ki")), FPar(TEXT("A"), TEXT("passo")), FPar(D, TEXT("defesa")), FPar(TEXT("L3"), TEXT("percepção")), FPar(G, TEXT("carregar")), FPar(G + TEXT("+Y"), TEXT("raio")), FPar(G + TEXT("+X"), Hab), FPar(TEXT("X+A"), TEXT("investida")), FPar(G + TEXT("+B"), TEXT("ESPECIAL")), FPar(TEXT("CRUZ↓"), Cam), FPar(TEXT("CRUZ→"), TEXT("volta à posição")), FPar(TEXT("☰"), TEXT("TESTES")), FPar(TEXT("⧉"), TEXT("recomeça")) };
	else T = { FPar(TEXT("J"), TEXT("soco")), FPar(TEXT("N"), TEXT("chute")), FPar(TEXT("K"), TEXT("ki")), FPar(TEXT("Shift"), TEXT("passo")), FPar(TEXT("Z"), TEXT("andar")), FPar(TEXT("L"), TEXT("defesa")), FPar(TEXT("H"), TEXT("percepção")), FPar(TEXT("U"), TEXT("carregar")), FPar(TEXT("I"), TEXT("raio")), FPar(TEXT("O"), Hab), FPar(TEXT("J+Shift"), TEXT("investida")), FPar(TEXT("P"), TEXT("ESPECIAL")), FPar(TEXT("T"), Cam), FPar(TEXT("B"), TEXT("volta à posição")), FPar(TEXT("F6"), TEXT("ver animações")), FPar(TEXT("Esc"), TEXT("TESTES")), FPar(TEXT("R"), TEXT("recomeça")) };
	if (!F.voa) // o que ele faz no ar
	{
		const FString So = bPad ? (bC ? TEXT("RB") : TEXT("LB")) : TEXT("Espaço"), Ds = bPad ? (bC ? TEXT("RT") : TEXT("LT")) : TEXT("C");
		for (int32 i = 0; i < T.Num(); i++) if (T[i].Value == Cam) { T.Insert(FPar(So, TEXT("pular (e de novo no ar)")), i + 1); T.Insert(FPar(Ds, TEXT("no ar: cair com força")), i + 2); T.Insert(FPar(bPad ? G + TEXT("+A") : TEXT("U+Shift"), TEXT("saltar até o rival")), i + 3); break; }
	}
	if (!F.transforma.empty()) T.Insert(FPar(bPad ? TEXT("R3") : TEXT("F"), TEXT("transformação (3 losangos)")), T.Num() - 2);
	if (F.chamas) for (FPar& X : T) { if (X.Value == TEXT("ki")) X.Value = L.a.solar() ? TEXT("corte (segurar: roda do sol)") : TEXT("corte (segurar: roda de fogo)"); else if (X.Value == TEXT("raio")) X.Value = L.a.solar() ? TEXT("erupção carmesim") : DK::Texto(F.raio).ToLower(); else if (X.Value == Hab && L.a.solar()) X.Value = TEXT("tigres gêmeos"); }
	else if (F.metal) for (FPar& X : T) { if (X.Value == TEXT("ki")) X.Value = TEXT("lâmina (segurar: enxame)"); else if (X.Value == TEXT("raio")) X.Value = L.a.transformado() ? TEXT("colosso de ferro") : DK::Texto(F.raio).ToLower(); else if (X.Value == Hab) X.Value = L.a.transformado() ? TEXT("espinhos de ferro") : TEXT("algemas (para trás: puxa)"); }
	else if (L.a.transformado()) for (FPar& X : T) { if (X.Value == TEXT("raio")) X.Value = F.soberano ? TEXT("raio ilimitado") : F.lendario ? TEXT("canhão lendário") : TEXT("chamas negras"); else if (X.Value == Hab) X.Value = F.soberano ? TEXT("palma sônica") : F.lendario ? TEXT("martelo lendário") : TEXT("puxão"); }
	if (F.chakra) for (FPar& X : T) if (X.Value == TEXT("ki")) X.Value = TEXT("chakra");
	if (!F.usaKi) for (FPar& X : T) { if (X.Value == TEXT("ki")) X.Value = TEXT("laser"); else if (X.Value == TEXT("carregar")) X.Value = TEXT("concentrar"); }
	FDKLetra A = Letra(EDKFonte::RajdhaniForte, 20, Sol, 0), B = Letra(EDKFonte::Rajdhani, 20, Branco, 0); A.Halo = B.Halo = 6; A.SombraY = B.SombraY = 2; A.CorHalo = B.CorHalo = A.CorSombra = B.CorSombra = Tinta;
	auto Um = [&](FDKPincel* Q, const FPar& X, float x, float Y) { const float W = bPad ? DKBotoes::Frase(Q, X.Key, x + 15, Y, A, bPS) : Q ? Q->Texto(X.Key, x + 15, Y, A) : P.Mede(X.Key, A); if (Q) Q->Texto(X.Value, x + 20 + W, Y, B); return 20 + W + P.Mede(X.Value, B); };
	TArray<TArray<int32>> Linhas; float X = 0; for (int32 i = 0; i < T.Num(); i++) { const float W = Um(nullptr, T[i], 0, 0); if (!Linhas.Num() || X + W > P.Larg * 0.94f) { Linhas.AddDefaulted(); X = 0; } Linhas.Last().Add(i); X += W; }
	for (int32 l = 0; l < Linhas.Num(); l++) { float W = 0; for (int32 i : Linhas[l]) W += Um(nullptr, T[i], 0, 0); float x = (P.Larg - W) / 2 - 7; for (int32 i : Linhas[l]) x += Um(&P, T[i], x, P.Alt - 22 - 27 * (Linhas.Num() - l - 0.5f)); }
}

void FDKPlacar::Tecla(FDKPincel& P, const ADKModo& M, int32 Quem, float Cx, float Cy, float Afunda, int32 Qual) const
{
	const bool bDois = M.Luta->op.dois; const int32 Pad = M.Telas ? M.Telas->PadDe[Quem] : -1; const bool bPad = bDois ? Pad >= 0 : M.Entrada->bControle, bPS = bPad && (bDois ? M.Entrada->Pads[Pad] : M.Entrada->EmUso()).bPlaystation;
	const float Desce = 15.f * Afunda, R = 50.f, Topo = Cy - 15 + Desce; const FDKCor Base("#0d0809");
	if (bPad)
	{
		static const TCHAR* Nome[] = { TEXT("X"), TEXT("B"), TEXT("Y"), TEXT("A") }; static const char* Escura[] = { "#083c69", "#6a1518", "#80600a", "#064a06" }; const FDKCor Lado = bPS ? FDKCor("#17171d") : FDKCor(Escura[Qual]); P.Circulo(Cx, Cy + 9, R + 11, Base); P.Circulo(Cx, Cy + 5, R + 7, "#3c3a40"); P.Circulo(Cx, Cy + 5, R + 3, Base); // o encaixe onde ele afunda
		for (float Y = Cy + 4; Y > Topo; Y -= 3) P.Circulo(Cx, Y, R, Lado);
		// desenhado já no tamanho em que aparece: o botão pequeno das telas, esticado, fica serrilhado
		static const TCHAR* Sinal[] = { TEXT("□"), TEXT("○"), TEXT("△"), TEXT("✕") }; static const char* Viva[] = { "#0f6cbd", "#d13438", "#ffc20e", "#107c10" }; static const char* CorPS[] = { "#f59ad6", "#ff7b7b", "#4fe0b8", "#8fb4ff" };
		const FDKCor Cheia = bPS ? FDKCor("#2b2b33") : FDKCor(Viva[Qual]), Luz = Cheia.Mistura(Branco, bPS ? 0.16f : 0.34f); P.Circulo(Cx, Topo, R, Cheia.Mistura(Branco, 0.5f)); P.Circulo(Cx, Topo + 0.8f, R - 2.2f, Cheia.Mistura("#000000", 0.22f));
		for (int32 k = 0; k <= 12; k++) { const float q = k / 12.f; P.Circulo(Cx, Topo - 9 * q, (R - 3.5f) * (1 - 0.42f * q), Cheia.Mistura("#000000", 0.16f * (1 - q)).Mistura(Luz, q * q * 0.8f)); } // o volume: mais claro em cima
		FDKLetra N = Letra(EDKFonte::RajdhaniForte, bPS ? 70 : 68, bPS ? FDKCor(CorPS[Qual]) : Qual == 2 ? Tinta : Branco, 0, 0.5f); if (!bPS && Qual != 2) { N.SombraY = 3; N.CorSombra = FDKCor("#000000").Com(0.45f); } P.Texto(bPS ? Sinal[Qual] : Nome[Qual], Cx, Topo, N);
	}
	else
	{
		const FVector4f C(16, 16, 16, 16); P.Redondo(Cx - 60, Cy - 50, 120, 116, C, Base); P.Redondo(Cx - 56, Cy - 46, 112, 108, C, "#3c3a40"); P.Redondo(Cx - 52, Cy - 42, 104, 100, C, Base);
		P.Redondo(Cx - 48, Topo - 40, 96, 80 + (Cy + 12 - Topo), C, "#8f929b"); P.Redondo(Cx - 48, Topo - 44, 96, 88, C, "#ffffff"); P.Redondo(Cx - 41, Topo - 39, 82, 74, C, "#e9e6f4");
		const bool bNumero = bDois && Quem == 1 && Pad < 0 && M.Telas && M.Telas->Controles == TEXT("tt"); static const TCHAR* Num[] = { TEXT("1"), TEXT("2"), TEXT("3"), TEXT("0") }; static const TCHAR* Letras[] = { TEXT("J"), TEXT("N"), TEXT("K"), TEXT("SHIFT") }; P.Texto(bNumero ? Num[Qual] : Letras[Qual], Cx, Topo - 2, Letra(EDKFonte::RajdhaniForte, Qual == 3 && !bNumero ? 26 : 56, Tinta, 0, 0.5f)); if (bNumero) P.Texto(TEXT("NUM"), Cx, Topo - 31, Letra(EDKFonte::RajdhaniForte, 13, Tinta, 0, 0.5f));
	}
	if (Afunda < 0.4f) P.Radial(Cx - 34, Topo - 42, 68, 34, Cx, Topo - 28, 32, 13, TArray<FDKParada>{ { 0.f, Branco.Com(0.3f) }, { 1.f, Branco.Com(0.f) } }); // reflexo
}

void FDKPlacar::Choque(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const bool bVai = L.choque.ativo; constexpr float Dura = 1.3f; if (!bVai && Duelo.Fim >= Dura) return;
	const float T = Duelo.T, Cx = P.Larg / 2, Entra = DKCurva::Sai(FMath::Min(T / 0.2f, 1.f)), Some = bVai ? 1.f : 1 - FMath::Clamp((Duelo.Fim - 0.9f) / 0.4f, 0.f, 1.f), W = FMath::Min(0.58f * P.Larg, 1060.f), X0 = Cx - W / 2, H = 44, Yc = 948, V = Duelo.Pos, Xm = X0 + W * V; const bool bDois = L.op.dois;
	auto Frac = [](float X) { return X - FMath::FloorToFloat(X); }; auto Sorteio = [&](float N) { return Frac(FMath::Sin(N * 12.9898f) * 43758.5453f); };
	FDKCor C[2] = { Cor(L.a.cfg.corUI), Cor(L.b.cfg.corUI) }; if (L.a.cfg.corUI == L.b.cfg.corUI) C[1] = C[1].Mistura(Branco, 0.45f); // luta de espelho: dá para saber quem é quem
	P.Degrade(0, 600, P.Larg, 480, TArray<FDKParada>{ { 0.f, FDKCor(0, 0, 0, 0) }, { 0.55f, FDKCor(0, 0, 0, 0.42f * Entra * Some) }, { 1.f, FDKCor(0, 0, 0, 0.72f * Entra * Some) } }, false);

	/* os dois raios se empurrando */
	P.Aumenta(0.75f + 0.25f * Entra, Cx, Yc, Entra * Some); const float Perigo = bVai && !bDois && V < 0.3f ? 0.5f + 0.5f * FMath::Sin(T * 16) : 0.f;
	P.Inclina(-20, Yc); P.Brilho(X0, Yc - H / 2, W * V, H, 5, 26, C[0].Com(0.8f)); P.Brilho(Xm, Yc - H / 2, W * (1 - V), H, 5, 26, C[1].Com(0.8f));
	P.Ret(X0 - 8, Yc - H / 2 - 8, W + 16, H + 16, Tinta); P.Ret(X0 - 4, Yc - H / 2 - 4, W + 8, H + 8, Branco.Mistura("#ff2a1c", Perigo)); P.Ret(X0, Yc - H / 2, W, H, "#0d0809");
	for (int32 i = 0; i < 2; i++)
	{
		const float X = i ? Xm : X0, Wi = i ? W * (1 - V) : W * V, Treme = 0.04f * FMath::Sin(T * 31 + i * 2); if (Wi < 1) continue; const FDKCor Fundo = C[i].Mistura("#000000", 0.45f), Claro = C[i].Mistura(Branco, 0.75f);
		P.Degrade(X, Yc - H / 2, Wi, H, TArray<FDKParada>{ { 0.f, Fundo }, { 0.2f, C[i] }, { 0.4f + Treme, Claro }, { 0.5f, Branco }, { 0.6f - Treme, Claro }, { 0.8f, C[i] }, { 1.f, Fundo } }, false);
		for (int32 k = 0; k < 7; k++) // riscos de energia correndo para o encontro
		{
			const float U = Frac(T * (1.1f + 0.5f * Sorteio(k + i * 9.f)) + Sorteio(k * 3.f + i)), Lr = 60 + 70 * Sorteio(k + 4.f), De = i ? X0 + W - U * (Wi + Lr) : X0 + U * (Wi + Lr) - Lr, A = FMath::Max(De, X), B = FMath::Min(De + Lr, X + Wi);
			if (B > A) P.Ret(A, Yc - H / 2 + 5 + (H - 13) * Sorteio(k * 7.f + i), B - A, 3, Branco.Com(0.55f));
		}
	}
	P.Volta();
	/* o encontro: uma estrela que treme e incha a cada aperto */
	const float Bate = FMath::Max(FMath::Exp(-Duelo.Pulso[0] * 12), FMath::Exp(-Duelo.Pulso[1] * 12)), Re = (bVai ? 1.f : 1.f + 0.8f * FMath::Exp(-Duelo.Fim * 5)) * (62 + 26 * Bate);
	P.Radial(Xm - Re * 1.7f, Yc - Re * 1.7f, Re * 3.4f, Re * 3.4f, Xm, Yc, Re * 1.7f, Re * 1.7f, TArray<FDKParada>{ { 0.f, Branco.Com(0.95f) }, { 0.25f, FDKCor("#e8eef6").Com(0.6f) }, { 1.f, FDKCor("#b9c6d6").Com(0.f) } });
	const float Quadro = FMath::FloorToFloat(T * 24); for (int32 k = 0; k < 12; k++)
	{
		const float A = k * UE_TWO_PI / 12 + 0.3f * Sorteio(Quadro + k), Rp = Re * (0.65f + 0.75f * Sorteio(Quadro * 1.7f + k * 5.f)), G = 0.13f; const FVector2f F[3] = { { Xm + FMath::Cos(A) * Rp, Yc + FMath::Sin(A) * Rp }, { Xm + FMath::Cos(A + G * 5) * Re * 0.22f, Yc + FMath::Sin(A + G * 5) * Re * 0.22f }, { Xm + FMath::Cos(A - G * 5) * Re * 0.22f, Yc + FMath::Sin(A - G * 5) * Re * 0.22f } };
		P.Forma(F, k % 2 ? FDKCor("#ffffff") : FDKCor("#cdd5df"));
	}
	/* o rosto de cada um na ponta do raio dele */
	for (int32 i = 0; i < 2; i++)
	{
		const dk::Ficha& Q = L.l[i]->cfg; const float S = 92, X = i ? X0 + W + 26 : X0 - 26 - S, Y = Yc - S / 2, G = 1 + 0.14f * FMath::Exp(-Duelo.Pulso[i] * 12); const bool bGanha = i ? V < 0.5f : V > 0.5f;
		P.Aumenta(G, X + S / 2, Yc); if (bGanha) { P.Inclina(DKVisual::Pende, Yc); P.Brilho(X, Y, S, S, 3, 18, C[i]); P.Volta(); }
		Cara(P, M, i, X + S / 2 - 78, Yc - 95, 156);
		P.Volta();
	}
	P.Volta();

	if (!bVai) // quem venceu
	{
		float E, A; Pula(Duelo.Fim / Dura, E, A); const bool bA = L.choque.pos >= 0.5; const FString S = bDois ? FString::Printf(TEXT("J%d VENCEU!"), bA ? 1 : 2) : bA ? TEXT("VOCÊ VENCEU!") : TEXT("VOCÊ PERDEU!");
		P.Aumenta(E, Cx, 800, A); P.Texto(S, Cx, 800, Letra(EDKFonte::Metal, 88, bA || bDois ? Sol : FDKCor("#ff5a3c"), 12, 0.5f)); P.Volta(); return;
	}
	/* o botão: afunda sozinho no ritmo certo, para mostrar o que fazer, e na hora em que o jogador aperta */
	const float Resta = 1 - FMath::Clamp(float(L.choque.t / dk::Partida::CHOQUE_TEMPO), 0.f, 1.f), Ritmo = Frac(T * 6), Mostra = Ritmo < 0.5f ? FMath::SmoothStep(0.f, 0.2f, Ritmo) : 1 - FMath::SmoothStep(0.5f, 0.75f, Ritmo);
	for (int32 i = 0; i < (bDois ? 2 : 1); i++)
	{
		const float Bx = bDois ? (i ? X0 + W - 90 : X0 + 90) : Cx, By = 800, Q = Duelo.Pulso[i], Apertou = FMath::Exp(-Q * 16), Afunda = FMath::Max(0.8f * Mostra, FMath::Min(1.f, Apertou * 1.3f)), Ra = 84; P.Aumenta(0.6f + 0.4f * Entra, Bx, By, Entra);
		P.Radial(Bx - 150, By - 150, 300, 300, Bx, By, 150, 150, TArray<FDKParada>{ { 0.f, C[i].Mistura(Branco, 0.3f).Com(0.35f + 0.45f * Apertou) }, { 1.f, C[i].Com(0.f) } });
		if (Q < 0.3f) P.Anel(Bx, By, Ra + 90 * DKCurva::Sai(Q / 0.3f), 9 * (1 - Q / 0.3f), Branco.Com(1 - Q / 0.3f)); // cada aperto seu solta uma onda
		P.Anel(Bx, By, Ra, 13, Tinta); TArray<FVector2f, TInlineAllocator<64>> Arco; const int32 N = FMath::CeilToInt32(60 * Resta); for (int32 k = 0; k <= N; k++) { const float A = -UE_HALF_PI + UE_TWO_PI * Resta * k / FMath::Max(N, 1); Arco.Add(FVector2f(Bx + FMath::Cos(A) * Ra, By + FMath::Sin(A) * Ra)); } // o tempo que falta
		if (Resta > 0.01f) P.Linha(Arco, 7, Resta < 0.34f ? FDKCor("#ff4b2b") : Sol);
		Tecla(P, M, i, Bx, By, Afunda); P.Seta(Bx, By - 116 + 12 * Mostra, 30, 3, Sol);
		if (Duelo.Visto[i] > 0) { const float Xn = Bx + (bDois && i ? -1 : 1) * 112, G = 1 + 0.35f * Apertou; P.Aumenta(G, Xn, By); P.Texto(FString::Printf(TEXT("×%d"), Duelo.Visto[i]), Xn, By, Letra(EDKFonte::Teko, 44, Sol, 8, bDois && i ? 1.f : 0.f)); P.Volta(); }
		P.Volta();
	}
	const bool bGanha = !bDois && V > 0.7f, bPerde = !bDois && V < 0.3f; const FString S = bGanha ? TEXT("SÓ MAIS UM POUCO!") : bPerde ? TEXT("NÃO DESISTA!") : TEXT("APERTE SEM PARAR!"); const float G = (1.5f - 0.5f * Entra) * (1 + 0.05f * Mostra), Yt = bDois ? 800 : 636;
	P.Aumenta(G, Cx, Yt, Entra); P.Texto(S, Cx, Yt, Letra(EDKFonte::Metal, 58, bPerde ? FDKCor("#ff6a4a") : bGanha ? Sol : Branco, 10, 0.5f)); P.Volta();
}

void FDKPlacar::Rostos(FDKPincel& P, const ADKModo& M, float Vai, float T, bool bFinal) const
{
	const dk::Partida& L = *M.Luta; const float Cx = P.Larg / 2, K = bFinal ? 60 : 190, Alt = P.Alt, Fora = (1 - Vai) * (Cx + 260); auto Sorteio = [](float N) { const float X = FMath::Sin(N * 12.9898f) * 43758.5453f; return X - FMath::FloorToFloat(X); };
	P.Ret(0, 0, P.Larg, Alt, "#08040a"); // a arena para de ser desenhada enquanto os rostos entram
	for (int32 i = 0; i < 2; i++)
	{
		const dk::Ficha& Q = L.l[i]->cfg; const bool bPerdeu = bFinal && L.troca.vence >= 0 && L.troca.vence != i; const FDKCor C = bPerdeu ? FDKCor("#4a4a52") : Cor(Q.corUI); const float X = i ? Fora : -Fora, Sx = i ? P.Larg + 40 : -40.f;
		const FVector2f A(Cx + K + X, 0), B(Cx - K + X, Alt), Ca(Sx + X, 0), Cb(Sx + X, Alt), Forma[4] = { Ca, A, B, Cb }; P.Forma(Forma, C.Mistura("#08040a", 0.62f));
		for (int32 k = 0; k < 16; k++) // riscos de velocidade passando atrás do rosto
		{
			const float Y = Sorteio(k * 3.1f + i * 50) * Alt, E = 3 + 12 * Sorteio(k * 7.7f), Anda = FMath::Fmod(Sorteio(k * 1.3f) + T * (1.6f + Sorteio(k * 5.f)), 1.f), Lg = 420, Lim = Cx + (i ? 1 : -1) * 0 + K - 2 * K * Y / Alt; float X0 = i ? P.Larg - Anda * (P.Larg - Lim + Lg) : Anda * (Lim + Lg) - Lg, X1 = X0 + Lg; if (i) X0 = FMath::Max(X0, Lim + 8); else X1 = FMath::Min(X1, Lim - 8);
			if (X1 > X0) P.Ret(X0 + X, Y, X1 - X0, E, C.Mistura(Branco, 0.35f).Com(bPerdeu ? 0.12f : 0.4f));
		}
		if (UMaterialInstanceDynamic* F = M.Palco ? M.Palco->Fotos[i].Get() : nullptr) // ao vivo: ADKPalco::Caras
		{
			const float Wf = 1188, Hf = Alt; const FVector2f Ce(i ? P.Larg * 0.745f + X : P.Larg * 0.255f + X, Alt / 2); const FBox2f Caixa(Ce - FVector2f(Wf, Hf) / 2, Ce + FVector2f(Wf, Hf) / 2);
			const float Bo = i ? FMath::Min(Ca.X, Caixa.Max.X) : FMath::Max(Ca.X, Caixa.Min.X); const FVector2f Es[4] = { { Bo, 0 }, A, { Bo, Alt }, B }, Di[4] = { A, { Bo, 0 }, B, { Bo, Alt } }; if (i) P.Recorte(F, Di, Caixa); else P.Recorte(F, Es, Caixa);
		}
		const FDKParada Beira[2] = { { 0.f, C.Com(i ? 0.f : 0.45f) }, { 1.f, C.Com(i ? 0.45f : 0.f) } }; P.Degrade(i ? P.Larg - 260 + X : X, 0, 260, Alt, Beira);
	}
	if (T < 0.1f) P.Ret(0, 0, P.Larg, Alt, Branco.Com(1.f - T / 0.1f)); // o clarão do impacto
	const FVector2f Risco[2] = { { Cx + K + 6, -20 }, { Cx - K - 6, Alt + 20 } }; if (Vai > 0.9f) { P.Linha(Risco, 26, Tinta); P.Linha(Risco, 11, Branco); }
}

void FDKPlacar::Socos(FDKPincel& P, const ADKModo& M) const
{
	using dk::Partida; const Partida& L = *M.Luta; const auto& S = L.troca; const bool bVai = S.ativo, bDois = L.op.dois; constexpr float Dura = 1.3f; if (!bVai && Luva.Fim >= Dura) return;
	const float T = Luva.T, t = float(S.t), Cx = P.Larg / 2; auto Sorteio = [](float N) { const float X = FMath::Sin(N * 12.9898f) * 43758.5453f; return X - FMath::FloorToFloat(X); };
	if (!bVai || S.etapa == 3) return; // o golpe final fala por si
	if (S.etapa == 0)
	{
		const float U = t - float(Partida::TROCA_ARRANCA), Resta = float(Partida::TROCA_ROSTOS - S.t); if (U < 0) return; Rostos(P, M, DKCurva::Sai(FMath::Min(U / 0.16f, 1.f)) * DKCurva::Sai(FMath::Clamp(Resta / 0.14f, 0.f, 1.f)), U, false);
		if (U > 0.35f && Resta > 0.14f) { const float En = DKCurva::Sai(FMath::Min((U - 0.35f) / 0.18f, 1.f)); P.Aumenta(1.8f - 0.8f * En, Cx, 985, En); P.Texto(TEXT("CHOQUE DE SOCOS!"), Cx, 972, Letra(EDKFonte::Metal, 88, Sol, 13, 0.5f)); P.Texto(TEXT("Aperte o botão certo quando o anel fechar"), Cx, 1044, Letra(EDKFonte::Teko, 36, Branco, 7, 0.5f)); P.Volta(); }
		return;
	}
	if (S.etapa == 2) // quem levou a melhor
	{
		Rostos(P, M, DKCurva::Sai(FMath::Min(t / 0.12f, 1.f)), t, true); if (t < 0.22f) return; const bool bA = S.vence == 0; const float En = DKCurva::Sai(FMath::Min((t - 0.22f) / 0.16f, 1.f));
		const FString F = S.vence < 0 ? FString(TEXT("EMPATE!")) : bDois ? FString::Printf(TEXT("J%d VENCEU!"), bA ? 1 : 2) : bA ? FString(TEXT("VOCÊ VENCEU!")) : FString(TEXT("VOCÊ PERDEU!")); P.Aumenta(1.8f - 0.8f * En, Cx, 985, En); P.Texto(F, Cx, 985, Letra(EDKFonte::Metal, 96, S.vence < 0 ? Branco : bA || bDois ? Sol : FDKCor("#ff5a3c"), 13, 0.5f)); P.Volta(); return;
	}

	/* a troca de golpes: a cor de cada um do seu lado e os riscos correndo pelas beiradas */
	FDKCor C[2] = { Cor(L.a.cfg.corUI), Cor(L.b.cfg.corUI) }; if (L.a.cfg.corUI == L.b.cfg.corUI) C[1] = C[1].Mistura(Branco, 0.45f); const float Entra = DKCurva::Sai(FMath::Min(t / 0.25f, 1.f)), V = Luva.Pos, Quadro = FMath::FloorToFloat(T * 20);
	for (int32 i = 0; i < 2; i++) { const FDKParada G[2] = { { 0.f, C[i].Com(i ? 0.f : 0.24f * Entra) }, { 1.f, C[i].Com(i ? 0.24f * Entra : 0.f) } }; P.Degrade(i ? P.Larg * 0.6f : 0, 0, P.Larg * 0.4f, P.Alt, G); }
	for (int32 k = 0; k < 44; k++)
	{
		const float A = UE_TWO_PI * (k + Sorteio(Quadro + k)) / 44, G = 0.006f + 0.014f * Sorteio(Quadro * 1.3f + k), De = 0.62f + 0.3f * Sorteio(Quadro * 2.1f + k * 3); const FVector2f R(Cx * 1.5f, P.Alt * 0.8f), O(Cx, P.Alt / 2); auto Em = [&](float a, float r) { return O + FVector2f(FMath::Cos(a) * R.X, FMath::Sin(a) * R.Y) * r; };
		const FVector2f F[3] = { Em(A, De), Em(A + G, 1.1f), Em(A - G, 1.1f) }; P.Forma(F, (FMath::Cos(A) < 0 ? C[0] : C[1]).Mistura(Branco, 0.6f).Com(0.5f * Entra));
	}
	P.Degrade(0, 740, P.Larg, 340, TArray<FDKParada>{ { 0.f, FDKCor(0, 0, 0, 0) }, { 1.f, FDKCor(0, 0, 0, 0.8f * Entra) } }, false);

	/* a barra: uma só, que um empurra para cima do outro */
	const float W = FMath::Min(P.Larg * 0.56f, 1080.f), Hb = 46, Yb = 950, X0 = Cx - W / 2, Xm = X0 + W * V; P.Aumenta(0.8f + 0.2f * Entra, Cx, Yb, Entra); P.Inclina(DKVisual::Pende, Yb);
	P.Ret(X0 - 7, Yb - Hb / 2 - 7, W + 14, Hb + 14, Tinta); P.Brilho(X0, Yb - Hb / 2, W * V, Hb, 3, 20, C[0].Com(0.7f)); P.Brilho(Xm, Yb - Hb / 2, W * (1 - V), Hb, 3, 20, C[1].Com(0.7f));
	for (int32 i = 0; i < 2; i++) { const FDKParada G[3] = { { 0.f, C[i].Mistura(Branco, 0.55f) }, { 0.45f, C[i] }, { 1.f, C[i].Mistura("#000000", 0.45f) } }; P.Degrade(i ? Xm : X0, Yb - Hb / 2, i ? X0 + W - Xm : W * V, Hb, G, false); }
	for (int32 k = 1; k < 4; k++) P.Ret(X0 + W * k / 4 - 1.5f, Yb - Hb / 2, 3, Hb, Tinta.Com(0.55f));
	P.Brilho(Xm - 4, Yb - Hb / 2 - 10, 8, Hb + 20, 5, 24, Branco); P.Ret(Xm - 5, Yb - Hb / 2 - 10, 10, Hb + 20, Branco); P.Volta(); P.Volta();

	/* um ponto por lance, na cor de quem encaixou; o último vale por dois */
	for (int32 n = 0; n < Partida::LANCES; n++)
	{
		const auto& Q = S.lances[n]; const bool bFim = n == Partida::LANCES - 1; const float X = Cx + (n - (Partida::LANCES - 1) * 0.5f) * 50, R = bFim ? 16.f : 11.f; P.Circulo(X, 1016, R + 5, Tinta.Com(Entra)); P.Circulo(X, 1016, R, (Q.vence >= 0 ? C[Q.vence] : Q.vence == -1 ? Branco : FDKCor("#4a4a52")).Com(Entra));
	}
	/* o botão do lance: aparece, o anel fecha sobre ele e na hora certa os dois se encostam */
	for (int32 i = 0; i < (bDois ? 2 : 1); i++)
	{
		const float Bx = bDois ? Cx + (i ? 330.f : -330.f) : Cx, By = 800; int32 n = 0; while (n < Partida::LANCES && t > Partida::LANCE_HORA[n] - Partida::LANCE_AVISO) n++; if (--n < 0) continue; // o que está na tela é o último que já apareceu
		const auto& Q = S.lances[n]; const float J = t - float(Partida::LANCE_HORA[n]), Vem = FMath::Clamp((J + float(Partida::LANCE_AVISO)) / 0.14f, 0.f, 1.f); const int32 Nota = Q.nota[i]; const float Foi = Nota >= 0 ? t - float(Q.foi[i]) : 0.f, Some = 1 - FMath::SmoothStep(0.34f, 0.5f, Foi); if (Some <= 0) continue;
		const FDKCor Diz = Nota == 2 ? Sol : Nota == 1 ? Branco : FDKCor("#ff5a3c"); constexpr float R = 74.f; P.Aumenta(DKCurva::Sai(Vem), Bx, By, Some * Vem); P.Radial(Bx - 170, By - 170, 340, 340, Bx, By, 170, 170, TArray<FDKParada>{ { 0.f, Tinta.Com(0.75f) }, { 0.55f, Tinta.Com(0.5f) }, { 1.f, Tinta.Com(0.f) } });
		P.Anel(Bx, By, R, 9, Nota >= 0 ? Diz : Branco.Com(0.55f)); const float Falta = FMath::Max(0.f, -J) / float(Partida::LANCE_AVISO);
		if (Nota < 0) { const bool bJa = FMath::Abs(J) < Partida::LANCE_BOM; P.Anel(Bx, By, R + 150 * Falta, bJa ? 13 : 8, bJa ? Sol : Branco); } else if (Nota > 0) P.Anel(Bx, By, R + 210 * FMath::Min(Foi / 0.3f, 1.f), 10 * (1 - FMath::Min(Foi / 0.3f, 1.f)) + 0.5f, Diz.Com(1 - FMath::Min(Foi / 0.3f, 1.f)));
		P.Aumenta(0.95f, Bx, By); Tecla(P, M, i, Bx, By, Nota > 0 ? FMath::Max(0.f, 1 - Foi / 0.2f) : 0.f, Q.botao); P.Volta();
		if (Nota >= 0) { const float En = DKCurva::Sai(FMath::Min(Foi / 0.1f, 1.f)); P.Aumenta(1.6f - 0.6f * En, Bx, By - 118, En); P.Texto(Nota == 2 ? TEXT("PERFEITO!") : Nota ? TEXT("BOM!") : TEXT("ERROU!"), Bx, By - 118, Letra(EDKFonte::Metal, 58, Diz, 10, 0.5f)); P.Volta(); }
		P.Volta();
	}
}

void FDKPlacar::Desenha(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Cena* C = L.cena.get(); const float Cx = P.Larg / 2; float E, A;
	if (!(C && C->final) && L.fase != dk::Fase::fim)
	{
		const bool bCena = C || Transformando(L) || Entrando(L), bLimpa = bCena || L.troca.ativo; // sem barras nem comandos por cima da cena, nem no choque de socos
		if (!bLimpa) { const FDKParada Topo[2] = { { 0, Tinta.Com(0.55f) }, { 1, Tinta.Com(0) } }; P.Degrade(0, 0, P.Larg, 170, Topo, false); } // um escuro leve em cima, para as barras se lerem no céu claro
		if (!bLimpa) for (int32 i = 0; i < 2; i++) Painel(P, M, i); // nas cenas a faixa preta de cima cobre os dois
		if (!bLimpa && !L.treino)
		{
			const int32 S = FMath::CeilToInt32(L.tempo); const bool bAcaba = !L.semLimite && S <= 10; P.Inclina(DKVisual::Pende, 58); P.Ret(Cx - 62, 22, 124, 72, Tinta.Com(0.88f)); P.Ret(Cx - 62, 90, 124, 4, Brasa); P.Volta(); P.Texto(L.semLimite ? FString(TEXT("∞")) : FString::FromInt(S), Cx, 56, Letra(EDKFonte::Teko, 54, bAcaba ? Brasa : Osso, 0, 0.5f));
			if (L.vitAlvo > 1) for (int32 i = 0; i < 2; i++) for (int32 k = 0; k < L.vitAlvo; k++) { const float X = i ? Cx + 10 + 30 * k : Cx - 34 - 30 * k; const bool b = L.vit[i] > k; P.Inclina(DKVisual::Pende, 107); if (b) P.Brilho(X, 102, 24, 10, 1, 8, Sol); P.Ret(X, 102, 24, 10, Tinta); P.Ret(X + 2, 104, 20, 6, b ? Sol : Fio); P.Volta(); }
		}
		if (!bLimpa) for (int32 i = 0; i < (L.op.dois ? 2 : 1); i++) if (VeCombo[i] > 0.f && Combo[i] >= 2)
		{
			const FDKLetra N = Letra(EDKFonte::Teko, 92, Sol, 8), T = Letra(EDKFonte::Teko, 30, Osso, 6); const FString S = FString::FromInt(Combo[i]), G = TEXT("GOLPES"); const float Wn = P.Mede(S, N), W = Wn + 14 + P.Mede(G, T), X = i ? P.Larg - 40 - W : 40.f, Y = 372;
			P.Anda(0, 0, DKCurva::Suave(VeCombo[i])); DKVisual::Dito(P, S, X, Y, N); DKVisual::Dito(P, G, X + Wn + 14, Y + 20, T); P.Volta();
		}
		if (Aviso.Vale() && !L.choque.ativo && !L.troca.ativo)
		{
			Pula(Aviso.Idade / Aviso.Dura, E, A); const bool b = M.bDividida; const float Tam = b ? 38 : 56, X = b ? P.Larg * (Aviso.Lado ? 0.75f : 0.25f) : Cx, Y = P.Alt * 0.83f - Tam * 0.675f;
			P.Aumenta(E, X, Y, A); P.Texto(Aviso.Texto, X, Y, Letra(EDKFonte::Metal, Tam, Aviso.Lado ? "#ffc4b8" : "#ffffff", b ? 7 : 10, 0.5f)); P.Volta();
		}
		if (L.treino && !bLimpa && !L.choque.ativo && !L.troca.ativo) Dica(P, M);
		if (const int32 Qual = L.treino && !bLimpa && M.Jogador ? M.Jogador->QualAmostra() : -1; Qual >= 0 && FDKAcervo::Mostruario().IsValidIndex(Qual)) // o mostruário: o número e o nome de cada uma
		{
			const FDKAmostra& A_ = FDKAcervo::Mostruario()[Qual]; FString Baixo = A_.Uso.IsEmpty() ? FString(TEXT("ainda não está na luta")) : TEXT("já está na luta: ") + A_.Uso; if (A_.bEspada && !L.a.cfg.espada) Baixo += TEXT("  ·  com o Boris ou o Mario a espada aparece");
			P.Texto(FString::Printf(TEXT("%d de %d  ·  %s"), Qual + 1, FDKAcervo::Mostruario().Num(), *A_.Nome), Cx, 176, Letra(EDKFonte::Teko, 44, Sol, 6, 0.5f));
			P.Texto(A_.Id + TEXT("  ·  ") + Baixo, Cx, 226, Letra(EDKFonte::RajdhaniForte, 20, Osso, 4, 0.5f)); P.Texto(TEXT("PageUp / PageDown: outra animação  ·  F6: sair"), Cx, 254, Letra(EDKFonte::Rajdhani, 20, Branco, 4, 0.5f));
		}
		if (!bLimpa) for (int32 i = 0; i < (L.op.dois ? 2 : 1); i++) Alvo(P, M, i);
		if (!bLimpa) for (int32 i = 0; i < (L.op.dois ? 2 : 1); i++) if (const dk::Lutador& Q = *L.l[i]; !L.op.demo && Q.emCombo()) // apanhando no meio de um combo: o botão da saída
		{
			const bool bDois = L.op.dois, bPad = bDois ? M.Telas && M.Telas->PadDe[i] >= 0 : M.Entrada->bControle, bPS = bPad && (bDois ? M.Entrada->Pads[M.Telas->PadDe[i]] : M.Entrada->EmUso()).bPlaystation, bPode = Q.podeEscapar();
			FDKLetra K = Letra(EDKFonte::RajdhaniForte, 34, Sol, 5), T = Letra(EDKFonte::Teko, 34, bPode ? Sol : Osso, 5); const FString B = bPad ? TEXT("A") : bDois && i ? TEXT("Num 0") : TEXT("Shift"), S = bPode ? FString(TEXT("ESCAPAR")) : FString::Printf(TEXT("APERTE!  %d de %d"), FMath::Min(Q.nEscapa, int32(L.R.escapaAperta)), int32(L.R.escapaAperta));
			const float Wb = bPad ? DKBotoes::Frase(nullptr, B, 0, 0, K, bPS) : P.Mede(B, K), W = Wb + 14 + P.Mede(S, T), X = (M.bDividida ? P.Larg * (i ? 0.75f : 0.25f) : Cx) - W / 2, Y = P.Alt * 0.72f; if (bPad) DKBotoes::Frase(&P, B, X, Y, K, bPS); else P.Texto(B, X, Y, K); P.Texto(S, X + Wb + 14, Y + 2, T);
		}
		if (!bCena) { Choque(P, M); Socos(P, M); }
	}
	if (Letreiro.Vale()) { Pula(Letreiro.Idade / Letreiro.Dura, E, A); const float Tam = FMath::Clamp(0.13f * P.Larg, 60.f, 190.f); P.Aumenta(E, Cx, P.Alt / 2, A); FDKLetra T = Letra(EDKFonte::Metal, Tam, Osso, Tam * 0.06f, 0.5f); T.Tam = FMath::Min(Tam, Tam * 0.92f * P.Larg / FMath::Max(1.f, P.Mede(Letreiro.Texto, T))); T.Halo = Tam * 0.12f; T.CorHalo = Brasa; P.Texto(Letreiro.Texto, Cx, P.Alt / 2, T); P.Volta(); }
}

void FDKPlacar::Cena(FDKPincel& P, const ADKModo& M) const
{
	const dk::Partida& L = *M.Luta; const dk::Cena* C = L.cena.get(); const float H = P.Alt * 0.11f, F = H * DKCurva::Suave(Faixa), Cx = P.Larg / 2;
	if (F > 0.3f) { P.Ret(0, -2, P.Larg, F + 2, "#000000"); P.Ret(0, P.Alt - F, P.Larg, F + 2, "#000000"); }
	const FString Legenda = M.bPausado ? FString() : DK::Texto(L.legenda);
	if (!Legenda.IsEmpty()) { FDKLetra T = Letra(EDKFonte::Rajdhani, 36, Branco, 5, 0.5f); T.CorContorno = "#000000"; const float W = FMath::Min(900.f, P.Larg * 0.9f), Alt = 43.2f * P.Quebra(Legenda, W, T).Num(); P.Bloco(Legenda, Cx - W / 2, P.Alt - H - 14 - Alt, W, 43.2f, T); }
	if (const float T = L.quemFala >= 0 ? static_cast<float>(L.naEntrada(L.quemFala, true)) : -1.f; T > 0.9f && T < 3.3f) // quem está entrando: o nome e o estilo de luta
	{
		const dk::Ficha& Q = L.l[L.quemFala]->cfg; const float K = DKCurva::Sai(FMath::Min(1.f, (T - 0.9f) / 0.3f)) * (1.f - DKCurva::Entra(FMath::Clamp((T - 3.f) / 0.3f, 0.f, 1.f))), Y = P.Alt * 0.7f;
		FDKLetra N = Letra(EDKFonte::Metal, 84, Osso, 7), E = Letra(EDKFonte::RajdhaniForte, 30, Sol, 4); const FString Nome = DK::Texto(Q.nome).ToUpper(); P.Anda(-60.f * (1.f - K), 0, K); P.Ret(90, Y - 46, 6, 112, Cor(Q.corUI)); P.Texto(Nome, 116, Y, N); P.Texto(DK::Texto(Q.estilo), 118, Y + 56, E); P.Volta();
	}
	const int32 Cartao = C ? C->cartao : 0; if (Cartao != 1 && Cartao != 2) return;
	auto Bate = [&](const FString& S, float Y, const FDKLetra& T, bool bEste) { const float K = bEste ? DKCurva::Entra(FMath::Clamp(TCartao / 0.3f, 0.f, 1.f)) : 1.f; P.Aumenta(3 - 2 * K, Cx, Y, K); P.Texto(S, Cx, Y, T); P.Volta(); };
	FDKLetra U = Letra(EDKFonte::Metal, 230, Brasa, 11.5f, 0.5f), N = Letra(EDKFonte::Metal, 60, Osso, 7.2f, 0.5f); U.CorContorno = N.CorContorno = "#1a0403";
	Bate(TEXT("ULTIMATE"), 786.6f, U, Cartao == 1); if (Cartao == 2) Bate(DK::Texto(C->nomeFinal()), 917.4f, N, true);
}
