// O desenho dos menus, na folha de 1080 de altura. As cores e as formas vêm de DKVisual.h.
#include "DKTelas.h"
#include "DKBotoes.h"
#include "DKEfeitos.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "DKVisual.h"
#include "Regras/Cena.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace DKVisual;

namespace
{
	const TCHAR* TeclaCombo(TCHAR C, bool bNum)
	{
		switch (C) { case 's': return bNum ? TEXT("Num 1") : TEXT("J"); case 'f': return bNum ? TEXT("↑+1") : TEXT("W+J"); case 't': return bNum ? TEXT("↓+1") : TEXT("S+J"); case 'c': return bNum ? TEXT("Num 2") : TEXT("N"); case 'u': return bNum ? TEXT("↑+2") : TEXT("W+N"); case 'b': return bNum ? TEXT("↓+2") : TEXT("S+N"); case 'k': return bNum ? TEXT("Num 3") : TEXT("K"); default: return bNum ? TEXT("Num 7") : TEXT("O"); }
	}
	FDKCor CorCombo(TCHAR C) { switch (C) { case 's': return "#f1f3f6"; case 'f': case 't': return "#d8dde3"; case 'c': return "#ffc9cf"; case 'u': case 'b': return "#ff8a96"; case 'k': return "#a9d0f5"; default: return "#ff9f94"; } }
	/** um golpe do combo: tecla numa caixinha colorida ou os botões do controle; devolve a largura */
	float Golpe(FDKPincel* P, TCHAR C, float X, float Yc, bool bPad, bool bPS, bool bNum, bool bClassico)
	{
		if (bPad)
		{
			TArray<FString> B; switch (C) { case 's': B = { TEXT("X") }; break; case 'f': B = { TEXT("↑"), TEXT("X") }; break; case 't': B = { TEXT("↓"), TEXT("X") }; break; case 'c': B = { TEXT("B") }; break; case 'u': B = { TEXT("↑"), TEXT("B") }; break; case 'b': B = { TEXT("↓"), TEXT("B") }; break; case 'k': B = { TEXT("Y") }; break; default: B = { bClassico ? TEXT("LT") : TEXT("RT"), TEXT("X") }; }
			float W = 0; for (const FString& S : B) W += DKBotoes::Botao(P, S, X + W, Yc, bPS) + 1; return W + 4;
		}
		const FDKLetra L = Letra(EDKFonte::RajdhaniForte, 16, Noite, 0.5f); const FString S = TeclaCombo(C, bNum); const float W = FMath::Max(26.f, FDKPincel::Mede(S, L) + 12);
		if (P) { P->Redondo(X, Yc - 13, W, 26, FVector4f(4, 4, 4, 4), CorCombo(C).Mistura(Noite, 0.25f)); P->Redondo(X + 1, Yc - 12, W - 2, 24, FVector4f(3, 3, 3, 3), CorCombo(C)); P->Texto(S, X + W / 2, Yc, L); } return W;
	}
	/** uma tecla do teclado, em relevo */
	float Capa(FDKPincel* P, const FString& S, float X, float Yc)
	{
		const FDKLetra L = Letra(EDKFonte::RajdhaniForte, 20, Noite, 0.5f); const float W = FMath::Max(36.f, FDKPincel::Mede(S, L) + 20);
		if (P) { P->Redondo(X, Yc - 18, W, 36, FVector4f(6, 6, 6, 6), Nevoa.Mistura(Noite, 0.35f)); P->Redondo(X, Yc - 18, W, 32, FVector4f(6, 6, 6, 6), Osso); P->Texto(S, X + W / 2, Yc - 2, L); } return W;
	}
	/** os botões de um comando: nomes separados por espaço ("_" é um espaço dentro do nome); as palavras de ligação saem como texto */
	void Botoes(FDKPincel& P, const FString& S, float X, float Yc, bool bPad, bool bPS)
	{
		static const TSet<FString> Liga = { TEXT("e"), TEXT("ou"), TEXT("mais"), TEXT("segure"), TEXT("aperte"), TEXT("várias"), TEXT("vezes"), TEXT("o"), TEXT("da"), TEXT("tela") };
		TArray<FString> T; S.ParseIntoArray(T, TEXT(" ")); const FDKLetra L = Letra(EDKFonte::Rajdhani, 20, Nevoa);
		for (const FString& Q : T)
		{
			if (Liga.Contains(Q)) X += P.Texto(Q == TEXT("mais") ? FString(TEXT("+")) : Q, X, Yc, L) + 8;
			else if (bPad) { P.Aumenta(1.4f, X, Yc); const float W = DKBotoes::Botao(&P, Q, X, Yc, bPS); P.Volta(); X += W * 1.4f + 8; }
			else X += Capa(&P, Q.Replace(TEXT("_"), TEXT(" ")), X, Yc) + 8;
		}
	}
	/** título de uma parte da lista, com o fio até a ponta */
	void Parte(FDKPincel& P, const FString& S, const FString& Nota, float X, float Yc, float W)
	{
		const FDKLetra L = Letra(EDKFonte::Teko, 28, Prata, 0, 0, 30), N = Letra(EDKFonte::Rajdhani, 18, Nevoa); float x = X + Dito(P, DK::Maiusculas(S), X, Yc, L) + 18; if (!Nota.IsEmpty()) x += P.Texto(Nota, x, Yc, N) + 18;
		const FDKParada G[2] = { { 0, Prata.Com(0.5f) }, { 1, Prata.Com(0) } }; P.Degrade(x, Yc - 1, X + W - x, 2, G);
	}
	/* ===== a pedra da torre ===== */
	const FDKCor Metal("#7d8490"), Verde("#39ff2e");
	/** o céu em brasa e as montanhas atrás da torre; Ys: a altura do sol */
	void CeuDaTorre(FDKPincel& Pi, float Ys)
	{
		const float W = Pi.Larg, Cx = W / 2, K = FMath::Max(1.f, W / 1920); const FTransform2D T(K, FVector2D(Cx - 960 * K, 1080 - 1080 * K));
		const FDKParada Ceu[4] = { { 0, "#7a0f1c" }, { 0.38f, "#3c0d14" }, { 0.7f, "#1c0b0d" }, { 1, Noite } }, Sol[4] = { { 0, FDKCor("#ff4658").Com(0.75f) }, { 0.62f, FDKCor("#b8122a").Com(0.7f) }, { 0.86f, FDKCor("#6a0d18").Com(0.4f) }, { 1, FDKCor("#6a0d18").Com(0) } };
		Pi.Radial(0, 0, W, 1080, Cx, Ys, 0.5f * W, 640, Ceu); Pi.Radial(Cx - 300, Ys - 300, 600, 600, Cx, Ys, 300, 300, Sol);
		const FDKParada Longe[1] = { { 0, "#260e0f" } }, Perto[1] = { { 0, "#120809" } };
		Pi.Caminho("M0 700L90 590 170 660 260 470 350 610 470 540 560 700 700 620 820 760 1100 760 1230 610 1360 690 1450 500 1560 640 1660 450 1760 610 1850 560 1920 680V1080H0Z", T, Longe);
		Pi.Caminho("M0 860L140 760 260 850 420 740 560 880 760 820 1160 830 1340 890 1500 750 1650 860 1780 770 1920 850V1080H0Z", T, Perto);
	}
	/** um andar de pedra, com as beiradas saltadas. Modo: 0 comum, 1 aceso, 2 vencido */
	void Pedra(FDKPincel& Pi, float Cx, float Y, float W, float H, int32 Modo)
	{
		static const FDKParada G[3][5] = { { { 0, "#150c0d" }, { 0.18f, "#3b3a40" }, { 0.5f, "#57565e" }, { 0.82f, "#3b3a40" }, { 1, "#150c0d" } }, { { 0, "#33060d" }, { 0.2f, "#8a1020" }, { 0.5f, "#d0243a" }, { 0.8f, "#8a1020" }, { 1, "#33060d" } }, { { 0, "#0d0809" }, { 0.18f, "#221f23" }, { 0.5f, "#2e2b30" }, { 0.82f, "#221f23" }, { 1, "#0d0809" } } };
		const float X = Cx - W / 2, a = W * 0.028f, b = H * 0.12f; Pi.Degrade(X + a, Y, W - 2 * a, H, G[Modo]); for (int32 i = 1; i < 4; i++) Pi.Ret(X + a, Y + H * i / 4, W - 2 * a, 2, Noite.Com(0.45f));
		const FVector2f C[4] = { { X, Y }, { X + W, Y }, { X + W - a, Y + b }, { X + a, Y + b } }, R[4] = { { X + a, Y + H - b }, { X + W - a, Y + H - b }, { X + W, Y + H }, { X, Y + H } }; const FDKCor Topo[3] = { "#74747e", "#f04a5e", "#38353b" };
		Pi.Forma(C, Topo[Modo]); Pi.Forma(R, FDKCor("#1e1213").Mistura(Topo[Modo], 0.25f));
	}
	/** o rosto na janela do andar, cortado na proporção dela */
	void Vitral(FDKPincel& Pi, UMaterialInterface* R, float Cx, float Cy, float W, float H, const FDKCor& Beira, float Es, float Claro)
	{
		const FDKParada F[2] = { { 0, "#4a2028" }, { 1, "#160c0d" } }; const float X = Cx - W / 2, Y = Cy - H / 2, V = FMath::Min(1.f, H * 1.25f / W), V0 = FMath::Clamp(0.47f - V / 2, 0.f, 1.f - V);
		Pi.Ret(X - Es - 2, Y - Es - 2, W + 2 * Es + 4, H + 2 * Es + 4, Noite); Pi.Ret(X - Es, Y - Es, W + 2 * Es, H + 2 * Es, Beira); Pi.Degrade(X, Y, W, H, F, false); if (R) Pi.Foto(R, X, Y, W, H, FBox2f(FVector2f(0, V0), FVector2f(1, V0 + V)), Claro);
	}
	constexpr float AltTrono = 0.375f; // do trono, em relação à largura
	/** o trono do vilão, no topo; Yb: onde ele encosta no último andar */
	void Trono(FDKPincel& Pi, UMaterialInterface* R, float Cx, float Yb, float W, const FDKCor& Aura, bool bAceso, bool bFoi)
	{
		const float K = W / 640, H = W * AltTrono, Hf = H * 0.86f, Wf = Hf * 1.25f; const FDKParada F[3] = { { 0, "#120a0b" }, { 0.5f, bAceso ? FDKCor("#560d18") : FDKCor("#2c1a1b") }, { 1, "#120a0b" } };
		if (bAceso) Pi.Brilho(Cx - W * 0.42f, Yb - H * 0.6f, W * 0.84f, H * 0.6f, 0, 60 * K, Brasa); Pi.Caminho("M34 240L4 110 26 138 44 10 74 122 206 60 320 0 434 60 566 122 596 10 614 138 636 110 606 240Z", FTransform2D(K, FVector2D(Cx - 320 * K, Yb - H)), F, FMath::Max(1.5f, 3 * K), bAceso ? Brasa : Metal);
		if (!bFoi) { const FDKParada A[3] = { { 0, Aura.Com(0.75f) }, { 0.45f, Aura.Com(0.35f) }, { 1, Aura.Com(0) } }; Pi.Radial(Cx - W * 0.3f, Yb - H * 0.95f, W * 0.6f, H * 0.95f, Cx, Yb - H * 0.45f, W * 0.28f, H * 0.5f, A); }
		if (R) Pi.Foto(R, Cx - Wf / 2, Yb - Hf, Wf, Hf, FBox2f(FVector2f(0, 0), FVector2f(1, 1)), bFoi ? 0.3f : 1.f); if (bFoi) Pi.Xis(Cx, Yb - H * 0.45f, H * 0.32f, 16 * K, Brasa);
		Pi.Ret(Cx - W * 0.45f, Yb - 6 * K, W * 0.9f, 6 * K, bAceso ? Brasa : Metal);
	}
	/** foto num quadro inclinado, sem esticar o rosto */
	void Rosto(FDKPincel& Pi, UMaterialInterface* R, float X, float Y, float W, float H, float Claro = 1.f) { const float U = FMath::Min(0.5f, W / H / 1.25f / 2); if (R) Pi.Foto(R, X, Y, W, H, FBox2f(FVector2f(0.5f - U, 0), FVector2f(0.5f + U, 1)), Claro); }
}

bool FDKTelas::VendoNumerico() const { return bMenu ? VerPad == 2 : Modo->Luta->op.dois && CombosDe == 1 && bTeclado[0] && bTeclado[1]; }
bool FDKTelas::VendoPad() const { return VerPad < 0 ? E->bControle : VerPad == 1; }
bool FDKTelas::MarcaPS() const { const bool bDele = !bMenu && Modo->bPausado && Modo->Luta->op.dois && PadDe[CombosDe] >= 0; return (bDele ? E->Pads[PadDe[CombosDe]] : E->EmUso()).bPlaystation; } // na pausa de dois, a do controle de quem pausou

/* ===== um item ===== */
void FDKTelas::Item(FDKPincel& Pi, const FDKItem& I, EDKJanela J)
{
	const bool bFoco = !I.bForaDoFoco && Foco(J) == I.Id && J == Janela(), bSobre = Sobre == I.Id && J == Janela(), bBaixo = bSobre && Apertado == I.Id; const float Cx = I.X + I.W / 2, Cy = I.Y + I.H / 2; const float d = bBaixo ? 3.f : 0.f;
	switch (I.Estilo)
	{
	case EDKEstilo::Lista: // a faixa de brasa que corre até o escolhido é desenhada antes, em DesenhaMenu
	{
		const bool bAtivo = Foco(J) == I.Id; const float X = 96 + d, K = bAtivo ? DKCurva::Sai(MarcaT) : 0.f;
		if (bAtivo) { Pi.Aumenta(0.74f + 0.26f * K, X, Cy); Dito(Pi, DK::Maiusculas(I.Texto), X + 8 * K, Cy, Letra(EDKFonte::Teko, 46, Branco, 0, 0, 10)); Pi.Volta(); }
		else Dito(Pi, DK::Maiusculas(I.Texto), X, Cy, Letra(EDKFonte::Teko, 34, bSobre ? Osso : I.Id == 6 ? Nevoa.Com(0.8f) : Osso.Com(0.78f), 0, 0, 20));
		break;
	}
	case EDKEstilo::Celula:
	{
		const int32 i = I.Id - 100; const bool bSorte = i == Elenco(); const int32 M1 = Etapa == 0 ? Cur : this->P[0], M2 = Etapa == 0 ? -1 : Etapa == 1 ? Cur : this->P[1]; const bool b1 = M1 == i || (bDupla && (Etapa == 0 ? Vez == 1 && this->P[0] == i : Par[0] == i)), b2 = M2 == i || (bDupla && Etapa == 1 && Vez == 1 && this->P[1] == i), bVivo = Cur == i, bAceso = b1 || b2;
		const float Bate = 0.5f + 0.5f * FMath::Sin(Relogio * 4.5f), Y = I.Y - (bVivo ? 10 : 0) + d; const FDKCor C = CorLado(b1 ? 0 : b2 || Etapa == 1 ? 1 : 0);
		Pi.Inclina(Pende, Y + I.H / 2); if (bAceso) Pi.Brilho(I.X, Y, I.W, I.H, 2, 30, C.Com(bVivo ? 0.55f + 0.4f * Bate : 0.45f)); const float Es = bVivo ? 4 : 3; Pi.Ret(I.X - Es, Y - Es, I.W + 2 * Es, I.H + 2 * Es, bVivo ? C.Mistura(Branco, 0.25f + 0.45f * Bate) : bAceso ? C : bSobre ? Nevoa : Fio);
		const FDKParada F[2] = { { 0, bAceso ? C : bSobre ? Fio : Aco2 }, { 1, Noite } }; Pi.Ret(I.X, Y, I.W, I.H, Noite); Pi.Degrade(I.X, Y, I.W, I.H, F, false);
		if (!bSorte && Modo->Palco) Rosto(Pi, Modo->Palco->Retrato(DK::Texto(DK::Dados()->fichas[i].id)), I.X, Y, I.W, I.H, bAceso ? 1.f : 0.8f);
		const FDKParada Pe[2] = { { 0, Noite.Com(0) }, { 1, Noite.Com(0.95f) } }; Pi.Degrade(I.X, Y + I.H * 0.55f, I.W, I.H * 0.45f, Pe, false); Pi.Volta();
		if (bSorte) Pi.Texto(TEXT("?"), Cx, Y + I.H / 2 - 14, Letra(EDKFonte::Metal, 110, Brasa, 0.5f));
		FDKLetra N = Letra(EDKFonte::Teko, 21, bAceso ? Branco : Nevoa, 0.5f); const FString S = Nome(i); N.Tam = FMath::Min(21.f, 21 * (I.W - 26) / FMath::Max(1.f, Pi.Mede(S, N))); Dito(Pi, S, Cx - 16, Y + I.H - 22, N);
		auto Placa = [&](const FString& T, float Yp) { const FDKLetra L = Letra(EDKFonte::RajdhaniForte, 16, Noite, 0.5f); const float W = Pi.Mede(T, L) + 20, Xp = I.X + (Y + I.H / 2 - Yp - 12) * 0.2126f; Lasca(Pi, Xp, Yp, W, 24, Osso); Pi.Texto(T, Xp + W / 2, Yp + 12, L); };
		if (b1) Placa(bDois ? TEXT("J1") : TEXT("VOCÊ"), Y); if (b2) Placa(bDois ? TEXT("J2") : TEXT("RIVAL"), Y + (b1 ? 28 : 0)); break;
	}
	case EDKEstilo::Opcao: case EDKEstilo::Torre: case EDKEstilo::Rodape:
		if (bFoco) Acesa(Pi, I.X + d, I.Y + d, I.W, I.H, Relogio); else Vazada(Pi, I.X + d, I.Y + d, I.W, I.H, 1.5f, bSobre ? Nevoa : Fio, bSobre ? Aco2 : Aco);
		Pi.Texto(I.Texto, Cx + d, Cy + d, I.Estilo == EDKEstilo::Torre ? Letra(EDKFonte::Teko, 19, bFoco ? Branco : Osso, 0.5f) : Letra(EDKFonte::RajdhaniForte, I.Estilo == EDKEstilo::Opcao ? 22 : 18, bFoco ? Branco : Osso, 0.5f)); break;
	case EDKEstilo::Comecar: case EDKEstilo::TorrePrincipal: case EDKEstilo::Padrao: case EDKEstilo::Leve:
	{
		const bool bGrande = I.Estilo == EDKEstilo::Comecar || I.Estilo == EDKEstilo::TorrePrincipal, bForte = I.Estilo != EDKEstilo::Leve;
		if (bFoco) Acesa(Pi, I.X + d, I.Y + d, I.W, I.H, Relogio); else Vazada(Pi, I.X + d, I.Y + d, I.W, I.H, 2, bForte ? bSobre ? Osso : Brasa.Com(0.8f) : bSobre ? Nevoa : Fio, bForte ? FDKCor("#2a1015") : bSobre ? Aco2 : Aco);
		Dito(Pi, DK::Maiusculas(I.Texto), Cx + d, Cy + d, Letra(EDKFonte::Teko, bGrande ? 28 : 20, bFoco ? Branco : Osso, 0.5f)); break;
	}
	case EDKEstilo::Miudo: // claro: é o valor em uso; brasa: é onde o cursor está
	{
		if (bFoco) { Acesa(Pi, I.X + d, I.Y + d, I.W, I.H, Relogio); if (I.bLigado) Vazada(Pi, I.X + 3 + d, I.Y + 3 + d, I.W - 6, I.H - 6, 0, Osso, Osso); } else if (I.bLigado) Lasca(Pi, I.X + d, I.Y + d, I.W, I.H, Osso); else Vazada(Pi, I.X + d, I.Y + d, I.W, I.H, 1.5f, bSobre ? Nevoa : Fio, bSobre ? Aco2 : Aco);
		Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::RajdhaniForte, 18, I.bLigado ? Noite : bFoco ? Branco : Osso, 0.5f)); break;
	}
	case EDKEstilo::Lateral: // a lista da pausa: o escolhido acende e avança um pouco
	{
		if (bFoco) { Acesa(Pi, I.X + d, I.Y + d, I.W, I.H, Relogio, true); Lasca(Pi, I.X + d, I.Y + d, 5, I.H, Osso); } else if (I.bLigado || bSobre) Lasca(Pi, I.X + d, I.Y + d, 4, I.H, I.bLigado ? Brasa : Fio);
		Dito(Pi, I.Texto, I.X + (bFoco ? 34 : 26) + d, Cy + d, Letra(EDKFonte::Teko, 27, bFoco ? Branco : I.bLigado ? Brasa : bSobre ? Osso : Osso.Com(0.8f))); break;
	}
	case EDKEstilo::Barra:
	{
		const float V = Aj.Vol[I.Id - 40], Xb = I.X + 8 + (I.W - 16) * V; Vazada(Pi, I.X, Cy - 7, I.W, 14, 1.5f, bFoco ? Nevoa : Fio, Noite); Pi.Inclina(Pende, Cy); const FDKParada G[2] = { { 0, Sangue }, { 1, Brasa } }, Q[2] = { { 0, Fio }, { 1, Nevoa } }; Pi.Degrade(I.X + 2, Cy - 5, FMath::Max(1.f, Xb - I.X - 2), 10, bFoco ? G : Q);
		if (bFoco) Pi.Brilho(Xb - 5, Cy - 13, 10, 26, 2, 14, Brasa); Pi.Ret(Xb - 7, Cy - 15, 14, 30, Noite); Pi.Ret(Xb - 5, Cy - 13, 10, 26, bFoco ? Branco : Osso); Pi.Volta(); break;
	}
	case EDKEstilo::Carta:
	{
		/* a torre inteira, com quem espera em cada andar */
		const int32 i = I.Id - 60; const dk::Subida& O = Ofertas[i]; if (!O.ativa()) break; const float Yb = I.Y + I.H - 90 - 10 * DKCurva::Suave(Ergue[i]) + d, A = 62; const int32 N = O.total(); ADKPalco* Palco = Modo->Palco;
		if (bFoco) Pi.Brilho(Cx - 118, Yb - (N - 1) * A, 236, (N - 1) * A, 0, 50, Brasa.Com(0.8f)); Pedra(Pi, Cx, Yb, 288, 22, 0);
		for (int32 k = 0; k + 1 < N; k++) { const float Y = Yb - (k + 1) * A; Pedra(Pi, Cx, Y, 246, A, bFoco ? 1 : 0); Vitral(Pi, Palco ? Palco->Retrato(DK::Texto(O.rivais[k])) : nullptr, Cx, Y + A / 2, 152, A - 16, bFoco ? Brasa : bSobre ? Osso : Metal, 2, bFoco ? 1.f : 0.75f); }
		Trono(Pi, Palco ? Palco->Retrato(O.sombra() ? TEXT("darkatos_raff") : TEXT("raff")) : nullptr, Cx, Yb - (N - 1) * A, 296, O.sombra() ? Brasa : Verde, bFoco, false);
		FDKLetra Lt = Letra(EDKFonte::Metal, 38, bFoco ? Branco : Osso.Com(0.8f), 0.5f); Lt.Tam = FMath::Min(38.f, 38 * (I.W + 20) / Pi.Mede(I.Texto, Lt)); Pi.Texto(I.Texto, Cx, I.Y + I.H - 38, Lt);
		Pi.Texto(FString::Printf(TEXT("%d lutas"), N), Cx, I.Y + I.H - 8, Letra(EDKFonte::RajdhaniForte, 21, bFoco ? Prata : Nevoa, 0.5f)); break;
	}
	}
}

/* ===== menu ===== */
void FDKTelas::DesenhaMenu(FDKPincel& Pi)
{
	const float W = Pi.Larg, Cx = W / 2; ADKPalco* Palco = Modo->Palco; const std::vector<dk::Ficha>& F = DK::Dados()->fichas; const bool bInicio = Etapa < 0;
	if (bInicio)
	{
		if (Palco) { Pi.Foto(Palco->Noite, 0, 0, W, 1080); if (Palco->LFoto[0] > 0) Pi.Foto(Palco->Fotos[0], Palco->XFoto[0], 0, Palco->LFoto[0], 1080, FBox2f(FVector2f(0.001f), FVector2f(0.999f)), 1.f, Palco->AlfaHeroi); Pi.Foto(Palco->Frente, 0, 0, W, 1080); }
	}
	else
	{
		const FDKParada Base[3] = { { 0, "#3a1a1e" }, { 0.55f, Aco }, { 1, Noite } }; Pi.Radial(0, 0, W, 1080, Cx, 430, 0.625f * W, 820, Base);
		for (int32 i = 0; i < 2; i++) { const int32 Q = MostraNoLado(i); if (!LutaMontada() && ((i == 1 && bEscolhaTorre && Etapa == 0) || Q >= Elenco())) continue; const FDKCor T = CorLado(i); const float A = LutaMontada() || i <= Etapa ? 0.42f : 0.16f; const FDKParada L[2] = { { 0, T.Com(A) }, { 1, T.Com(0) } }; Pi.Radial(0, 0, W, 1080, W * (i ? 0.8f : 0.2f), 430, W / 3, 700, L); }
		if (Palco) for (int32 i = 0; i < 2; i++) if (Palco->LFoto[i] > 0) { const float T = Cx / Palco->LFoto[i] / 2; Pi.Foto(Palco->Fotos[i], i ? Cx : 0, -40, Cx, 1080, FBox2f(FVector2f(0.5f - T, 0), FVector2f(0.5f + T, 1))); }
		const FDKParada Pe[3] = { { 0, Noite.Com(0) }, { 0.42f, Noite.Com(0.72f) }, { 1, Noite } }; Pi.Degrade(0, 470, W, 610, Pe, false);
	}
	if (Modo->Efeitos->Clarao > 0.02f) Pi.Ret(0, 0, W, 1080, Branco.Com(FMath::Min(1.f, Modo->Efeitos->Clarao)));
	const TArray<FDKItem> L = Itens(EDKJanela::Menu); const FDKLetra Dica = Letra(EDKFonte::Rajdhani, 20, Nevoa), Cap = Letra(EDKFonte::RajdhaniForte, 17, Noite, 0.5f);
	/* os botões que valem na tela; X negativo: no meio */
	auto Dicas = [&](float X)
	{
		using FPar = TPair<FString, FString>; const bool bPad = E->bControle; TArray<FPar> T; if (bPad) T = { FPar(TEXT("A"), TEXT("Escolher")) }; else T = { FPar(TEXT("Setas"), TEXT("Mover")), FPar(TEXT("Enter"), TEXT("Escolher")) }; if (!bInicio) T.Add(bPad ? FPar(TEXT("B"), TEXT("Voltar")) : FPar(TEXT("Esc"), TEXT("Voltar")));
		auto Tecla = [&](const FString& S) { return bPad ? DKBotoes::Botao(nullptr, S, 0, 0, MarcaPS()) : FMath::Max(26.f, Pi.Mede(S, Cap) + 18); }; auto Larga = [&](const FPar& K) { return Tecla(K.Key) + 9 + Pi.Mede(K.Value, Dica) + 28; };
		if (X < 0) { X = 28; for (const FPar& K : T) X -= Larga(K); X = Cx + X / 2; }
		for (const FPar& K : T) { const float Wc = Tecla(K.Key); if (bPad) DKBotoes::Botao(&Pi, K.Key, X, 1049.5f, MarcaPS()); else { Lasca(Pi, X, 1036.5f, Wc, 26, Osso); Pi.Texto(K.Key, X + Wc / 2, 1049.5f, Cap); } Pi.Texto(K.Value, X + Wc + 9, 1049.5f, Dica); X += Larga(K); }
	};
	const FDKParada Chao[2] = { { 0, Noite.Com(0) }, { 1, Noite.Com(0.92f) } };
	if (bInicio)
	{
		/* a esquerda escurece para o texto; a brasa corre até o escolhido */
		const FDKParada Lado[3] = { { 0, Noite.Com(0.72f) }, { 0.45f, Noite.Com(0.45f) }, { 1, Noite.Com(0) } }; Pi.Degrade(0, 0, FMath::Min(1000.f, W), 1080, Lado); Pi.Degrade(0, 1000, W, 80, Chao, false); Logo(Pi, 96, 142, 1, 0);
		const float Y = L[0].Y + (L[1].Y - L[0].Y) * FMath::Lerp(MarcaDe, Marca, DKCurva::Sai(MarcaT)); Acesa(Pi, -60, Y, 700, L[0].H, Relogio, true); Lasca(Pi, 66, Y, 6, L[0].H, Osso); for (const FDKItem& I : L) Item(Pi, I, EDKJanela::Menu);
		const TCHAR* Diz[] = { TEXT("Escolha seu lutador e encare o rival"), TEXT("Dois amigos na mesma tela"), Subida.ativa() ? TEXT("Continue a subida de onde parou") : TEXT("Suba andar por andar até o chefão"), TEXT("Treine golpes, cenas e transformações"), TEXT("Veja os comandos e os combos"), TEXT("Volumes, imagem e tela cheia"), TEXT("Até a próxima luta"), TEXT("Dois contra dois, com troca no meio do combo") };
		const float Yd = L.Last().Y + L.Last().H + 26; Pi.Ret(96, Yd, 46, 3, Brasa); Pi.Texto(Diz[FMath::Clamp(Foco(EDKJanela::Menu), 0, 7)], 96, Yd + 28, Letra(EDKFonte::Rajdhani, 25, Osso)); Dicas(96);
		return;
	}
	/* quem luta: placa, nome, estilo e poderes, na cor do lado */
	const float Wf = Cx - 72 - (Etapa == 2 ? 290 : 60), Desce = Etapa < 2 ? 0.f : 190.f;
	for (int32 i = 0; i < 2; i++)
	{
		if (i == 1 && bEscolhaTorre && Etapa == 0) continue; const int32 Q = MostraNoLado(i); FString N = Nome(Q), S = TEXT("Pode vir qualquer um"), Po; const dk::Ficha* X = LutaMontada() ? &Modo->Luta->l[i]->cfg : Q < Elenco() ? &F[Q] : nullptr; const FDKCor C = CorLado(i);
		if (X) { N = DK::Texto(X->nome); const std::string& H = !X->sopro.empty() ? X->sopro : !X->agarrao.empty() ? X->agarrao : X->trovao; S = DK::Texto(X->estilo) + (X->voa ? TEXT("  ·  voa") : TEXT("  ·  salta")); Po = FString::Printf(TEXT("%s  /  %s  /  %s"), *DK::Texto(X->raio), *DK::Texto(H), *(X->especialAlto.empty() ? DK::Texto(X->especial) : DK::Texto(X->especialAlto) + TEXT(" ou ") + DK::Texto(X->especial))); }
		if (bDupla && (i < Etapa || Vez == 1)) S = TEXT("Dupla com ") + (i < Etapa ? Nome(Par[i]) : Nome(this->P[i]));
		const float Xt = i ? W - 72 : 72, Y = 560 + Desce; Pi.Anda(0, 0, AlfaFaixa[i]); const FDKLetra Pl = Letra(EDKFonte::RajdhaniForte, 19, Noite, 0.5f); const FString Quem = bDois ? FString::Printf(TEXT("JOGADOR %d"), i + 1) : i ? TEXT("RIVAL") : TEXT("VOCÊ"); const float Wp = Pi.Mede(Quem, Pl) + 44, Xp = i ? Xt - Wp : Xt; Lasca(Pi, Xp, Y, Wp, 28, C.Mistura(Branco, 0.2f)); Pi.Texto(Quem, Xp + Wp / 2, Y + 14, Pl);
		FDKLetra Nl = Letra(EDKFonte::Metal, 104, Osso, i, 4); Nl.Tam = FMath::Min(104.f, 104 * Wf / Pi.Mede(N, Nl)); Nl.Halo = 18; Nl.CorHalo = C; Pi.Texto(N, Xt, Y + 82, Nl);
		const float X0 = i ? Xt - Wf : Xt; const FDKLetra Le = Letra(EDKFonte::Rajdhani, 26, Prata, i), Lp = Letra(EDKFonte::Rajdhani, 21, Nevoa, i); const float Ae = Pi.Bloco(S, X0, Y + 136, Wf, 30, Le); if (!Po.IsEmpty()) Pi.Bloco(Po, X0, Y + 138 + Ae, Wf, 26, Lp); Pi.Volta();
	}
	if (AlfaMoldura > 0.f)
	{
		Pi.Anda(0, 0, DKCurva::Suave(AlfaMoldura)); Cabecalho(Pi, DK::Maiusculas(bDupla && Etapa < 2 ? FString(Etapa ? TEXT("Dupla rival: ") : TEXT("Sua dupla: ")) + (Vez ? TEXT("escolha o parceiro") : TEXT("quem começa")) : Etapa == 0 ? bDois ? TEXT("Jogador 1, escolha") : TEXT("Escolha seu lutador") : Etapa == 1 ? bDois ? TEXT("Jogador 2, escolha") : TEXT("Escolha o rival") : TEXT("Prepare a luta")), Cx, 54);
		if (Etapa < 2) { for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Celula && I.Id - 100 != Cur) Item(Pi, I, EDKJanela::Menu); for (const FDKItem& I : L) if (I.Id - 100 == Cur) Item(Pi, I, EDKJanela::Menu); }
		else if (Etapa == 2)
		{
			const FDKItem* U = L.FindByPredicate([](const FDKItem& I) { return I.Id == 210; }); Quadro(Pi, Cx - 262, 138, 524, U->Y + U->H + 34 - 138); const FDKLetra R = Letra(EDKFonte::Rajdhani, 19, Nevoa);
			for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Opcao) { Pi.Texto(I.Id == 200 ? TEXT("Quem usa o quê") : I.Id == 201 ? TEXT("Rounds") : I.Id == 205 ? TEXT("Contra quem") : I.Id == 202 ? bDupla ? TEXT("Tempo da luta") : TEXT("Tempo do round") : TEXT("Arena"), I.X, I.Y - 14, R); }
			if (bDois) { FString S = Controles == TEXT("tt") ? TEXT("Jogador 1: W A S D, J soco, N chute, K rajada, L defesa, V ou Shift passo.\nJogador 2: setas e teclado numérico: 1 soco, 2 chute, 3 rajada, 4 defesa, 0 passo.") : Controles == TEXT("tc") ? TEXT("Jogador 1 no teclado.\nJogador 2 no controle.") : Controles == TEXT("ct") ? TEXT("Jogador 1 no controle.\nJogador 2 no teclado.") : Controles == TEXT("cc") ? TEXT("Jogador 1 no primeiro controle.\nJogador 2 no segundo.") : TEXT("Jogador 1 no segundo controle.\nJogador 2 no primeiro."); if (!E->Ligados()) S += TEXT("\nTem controle? Ligue e aperte um botão dele."); Pi.Bloco(S, Cx - 228, 251.1f, 456, 16.8f, Letra(EDKFonte::Rajdhani, 14, Osso)); }
			for (const FDKItem& I : L) if (I.Estilo != EDKEstilo::Rodape) Item(Pi, I, EDKJanela::Menu);
		}
		Dicas(-1); float Xn = 22;
		for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Rodape) { Item(Pi, I, EDKJanela::Menu); if (I.Id == 300) Xn = I.X + I.W + 8; }
		if (!bDois && !bEscolhaTorre) Pi.Texto(DK::Texto(DK::Dados()->nivel(DK::Simples(Aj.Nivel))->nome), Xn + 39, 1049.5f, Letra(EDKFonte::RajdhaniForte, 20, Osso, 0.5f));
		Pi.Volta();
	}
	if (Etapa == 3) // o corte de brasa separa os dois e o VS bate em cima
	{
		const float K = DKCurva::Entra(FMath::Clamp(TempoVS / 0.3f, 0.f, 1.f)), Desceu = 1160 * K; Pi.Inclina(Pende, 540); Pi.Brilho(Cx - 5, -40, 10, Desceu, 2, 40, Brasa); Pi.Ret(Cx - 7, -40, 14, Desceu, Brasa); Pi.Ret(Cx - 3, -40, 6, Desceu, Osso); Pi.Volta();
		FDKLetra T = Letra(EDKFonte::Metal, FMath::Min(400.f, 0.28f * W), Osso, 0.5f, 10); T.Halo = 24; T.CorHalo = Brasa; Pi.Aumenta(3 - 2 * K, Cx, 440, K); Pi.Texto(TEXT("VS"), Cx, 440, T); Pi.Volta();
		/* embaixo, onde e como vai ser a luta, e a linha que se enche do meio para os lados até ela começar */
		const dk::Partida& Q = *Modo->Luta; const int32 Tempo = FMath::RoundToInt(Q.op.tempo); FString S = Q.praca ? TEXT("Praça Sete") : TEXT("Ilha"); if (Q.treino) S += TEXT("   ·   Treino"); else { if (!Q.op.dupla()) S += FString(TEXT("   ·   ")) + DKOpcao::Mostra(DKOpcao::Rounds, Q.op.rounds); if (DKOpcao::Existe(DKOpcao::Tempo, Tempo)) S += FString(TEXT("   ·   ")) + DKOpcao::Mostra(DKOpcao::Tempo, Tempo); }
		const float Chega = DKCurva::Sai(FMath::Clamp((TempoVS - 0.25f) / 0.4f, 0.f, 1.f)), Wl = 560, Cheio = Wl * FMath::Clamp(TempoVS / DuraVS, 0.f, 1.f); const FDKParada Fx[3] = { { 0, Noite.Com(0) }, { 0.5f, Noite.Com(0.85f) }, { 1, Noite.Com(0) } }, Li[3] = { { 0, Sangue.Com(0.2f) }, { 0.5f, Rubro }, { 1, Sangue.Com(0.2f) } };
		Pi.Anda(0, (1 - Chega) * 24, Chega); Pi.Degrade(Cx - 620, 984, 1240, 64, Fx); Pi.Texto(DK::Maiusculas(S), Cx, 1010, Letra(EDKFonte::Teko, 32, Osso, 0.5f, 3, 60)); Pi.Ret(Cx - Wl / 2, 1038, Wl, 2, Fio); Pi.Degrade(Cx - Cheio / 2, 1037, Cheio, 4, Li); Pi.Volta();
	}
}

/* ===== torre ===== */
void FDKTelas::DesenhaTorre(FDKPincel& Pi)
{
	const float W = Pi.Larg, Cx = W / 2; const TArray<FDKItem> L = Itens(EDKJanela::Torre); CeuDaTorre(Pi, 300);
	if (TelaTorre == 1)
	{
		Cabecalho(Pi, TEXT("ESCOLHA SUA TORRE"), Cx, 90); const FDKLetra R = Letra(EDKFonte::Rajdhani, 19, Nevoa, 0.5f); Pi.Texto(TEXT("Rounds"), Cx - 127, 934, R); Pi.Texto(TEXT("Tempo do round"), Cx + 127, 934, R); for (const FDKItem& I : L) Item(Pi, I, EDKJanela::Torre); return;
	}
	if (!Subida.ativa()) return;
	ADKPalco* Palco = Modo->Palco; const int32 N = Subida.total(); const bool bGanhou = Subida.venceu(), bChefe = Subida.noChefe(), bSombra = Subida.sombra(); const FString Vilao = bSombra ? TEXT("Darkatos") : TEXT("Raff"); auto Fichas = [&](const std::string& Id) { return DK::Dados()->ficha(Id); };
	/* os dois lutadores, grandes, um de cada lado; a torre passa na frente dos ombros */
	const float Meia = 290, Xe = (Cx - Meia) / 2; for (int32 i = 0; i < (bGanhou ? 1 : 2); i++)
	{
		const float Xc = i ? W - Xe : Xe; const FDKCor C = i && bChefe && !bSombra ? Verde : CorLado(i); const FDKParada B[2] = { { 0, C.Com(0.34f) }, { 1, C.Com(0) } }; Pi.Radial(i ? Cx : 0, 0, Cx, 1080, Xc, 430, Cx * 0.62f, 560, B);
		if (Palco && Palco->LFoto[i] > 0) Pi.Foto(Palco->Fotos[i], Xc - Palco->LFoto[i] / 2, 0, Palco->LFoto[i], 1080);
	}
	const FDKParada Pe[3] = { { 0, Noite.Com(0) }, { 0.55f, Noite.Com(0.8f) }, { 1, Noite } }; Pi.Degrade(0, 640, W, 440, Pe, false);
	/* a torre: fica parada enquanto dá para ver tudo e rola quando a subida passa do segundo andar */
	const float A = 172, Wt = 520, Wr = 600, Base = 892, Todo = (N - 1) * A + Wr * AltTrono, RolaMax = FMath::Max(0.f, Todo - 868), K = DKCurva::Bezier(FMath::Clamp((TDesce - 0.9f) / 1.4f, 0.f, 1.f), .4f, 0.f, .2f, 1.f);
	const float Rola = FMath::Lerp(RolaMax, FMath::Clamp((Sobe - 1) * A, 0.f, RolaMax), K); static const TCHAR* Romano[] = { TEXT("I"), TEXT("II"), TEXT("III"), TEXT("IV"), TEXT("V"), TEXT("VI"), TEXT("VII"), TEXT("VIII"), TEXT("IX"), TEXT("X") };
	const int32 Aceso = bGanhou ? -1 : FMath::RoundToInt(Sobe); // na subida, a brasa passa de um andar para o outro no meio do caminho
	auto Andar = [&](int32 f)
	{
		const float Yb = Base + Rola - f * A; if (Yb < 0 || Yb - A - 60 > 1080) return; const bool bFoi = f < Subida.andar, bAtual = f == Aceso && !bFoi;
		if (f == N - 1) { Trono(Pi, Palco ? Palco->Retrato(bSombra ? TEXT("darkatos_raff") : TEXT("raff"), bFoi) : nullptr, Cx, Yb, Wr, bSombra ? Brasa : Verde, bAtual, bFoi); return; }
		const float G = bAtual ? 8.f : 0.f, Cy = Yb - A / 2, Wa = Wt + 5 * G; if (bAtual) Pi.Brilho(Cx - Wa / 2, Yb - A - G, Wa, A + 2 * G, 0, 46, Brasa); Pedra(Pi, Cx, Yb - A - G, Wa, A + 2 * G, bFoi ? 2 : bAtual ? 1 : 0);
		Vitral(Pi, Palco ? Palco->Retrato(DK::Texto(Subida.rivais[f]), bFoi) : nullptr, Cx, Cy, 290 + 2 * G, 138 + G, bAtual ? Brasa : Metal, bAtual ? 4 : 2, bFoi ? 0.3f : 1.f); if (bFoi) Pi.Xis(Cx, Cy, 52, 12, Brasa);
		for (int32 s : { -1, 1 }) Pi.Texto(Romano[FMath::Min(f, 9)], Cx + s * (Wa / 2 - 56), Cy + 2, Letra(EDKFonte::Teko, 46, bFoi ? Nevoa.Com(0.5f) : bAtual ? Branco : Prata, 0.5f));
	};
	Pedra(Pi, Cx, Base + Rola, Wt + 90, 300, 0); for (int32 f = 0; f < N; f++) if (f != Aceso) Andar(f); if (Aceso >= 0 && Aceso < N) Andar(Aceso);
	const FDKParada Chao[2] = { { 0, Noite.Com(0) }, { 1, Noite } }; Pi.Degrade(0, 880, W, 100, Chao, false); Pi.Ret(0, 980, W, 100, Noite);
	/* os textos nos cantos */
	const float Col = Cx - Meia - 90; auto Metal = [&](const FString& S, float X, float Y, float Tam, const FDKCor& C, float Lado) { FDKLetra M = Letra(EDKFonte::Metal, Tam, C, Lado, 3); M.Tam = FMath::Min(Tam, Tam * Col / FMath::Max(1.f, Pi.Mede(S, M))); Pi.Texto(S, X, Y, M); };
	auto Nota = [&](const FString& S, float X, float Y, const FDKCor& C, float Lado) { FDKLetra M = Letra(EDKFonte::RajdhaniForte, 25, C, Lado, 2); M.Tam = FMath::Min(25.f, 25 * Col / FMath::Max(1.f, Pi.Mede(S, M))); Pi.Texto(S, X, Y, M); };
	const dk::Ficha& Eu = *Fichas(Subida.eu); Metal(DK::Texto(Subida.t().nome), 64, 66, 50, Osso, 0); Nota(Subida.quedas ? FString::Printf(TEXT("Quedas: %d"), Subida.quedas) : FString(TEXT("Sem quedas")), 64, 112, Nevoa, 0);
	Metal(DK::Texto(Eu.nome), 64, 886, 78, Osso, 0); Nota(DK::Texto(Eu.estilo), 64, 942, Brasa.Mistura(Branco, 0.35f), 0);
	if (bGanhou)
	{
		const float X = Cx + Meia + 50, Lc = W - X - 40; const FDKLetra Lt = Letra(EDKFonte::Metal, 84, Osso, 0, 3), Lp = Letra(EDKFonte::RajdhaniForte, 27, Nevoa); float Y = 380; Y += Pi.Bloco(TEXT("Torre vencida!"), X, Y, Lc, 84, Lt) + 14;
		Y += Pi.Bloco(DK::Texto(Eu.nome) + (bSombra ? TEXT(" derrubou Darkatos e chegou ao topo.") : TEXT(" derrubou o Raff e chegou ao topo.")), X, Y, Lc, 34, Lp) + 8;
		Pi.Bloco(Subida.quedas ? FString::Printf(TEXT("Caiu %d %s no caminho."), Subida.quedas, Subida.quedas == 1 ? TEXT("vez") : TEXT("vezes")) : FString(TEXT("Sem perder nenhuma luta!")), X, Y, Lc, 34, Letra(EDKFonte::RajdhaniForte, 27, Prata));
	}
	else
	{
		const FString Rival = bChefe ? Vilao : DK::Texto(Fichas(Subida.rivais[Subida.andar])->nome); Metal(Rival, W - 64, 886, 78, Osso, 1);
		Nota(bChefe ? FString(TEXT("Último andar  /  O vilão")) : FString::Printf(TEXT("Andar %d de %d  /  %s"), Subida.andar + 1, N, *DK::Texto(DK::Dados()->nivel(Subida.t().andares[Subida.andar])->nome)), W - 64, 942, bChefe && !bSombra ? Verde.Mistura(Branco, 0.3f) : Prata, 1);
		if (!bChefe) { Nota(TEXT("NO TOPO"), W - 64, 56, bSombra ? Brasa : Verde.Mistura(Branco, 0.3f), 1); Metal(Vilao, W - 64, 98, 50, Osso, 1); }
	}
	for (const FDKItem& I : L) Item(Pi, I, EDKJanela::Torre);
}

/* ===== janelas: pausa, opções e resultado ===== */
float FDKTelas::LargJanela(EDKJanela J) const { return J != EDKJanela::Painel ? 720.f : 1580.f; }
FDKTelas::FMedida FDKTelas::Medida(EDKJanela J)
{
	FMedida M; M.K = 1; const bool bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; M.W = LargJanela(J);
	if (bFinal) { float B = 0; for (const TCHAR* S : { *BotaoFim, TEXT("Trocar lutadores"), TEXT("Menu principal") }) B += FDKPincel::Mede(DK::Maiusculas(S), Letra(EDKFonte::Teko, 20, Noite)) + 58 + 16; M.W = FMath::Max(B - 16, FDKPincel::Mede(TextoFim, Letra(EDKFonte::Rajdhani, 18, Noite))) + 56; }
	M.X = Larg / 2 - M.W / 2; M.H = Caixa(nullptr, nullptr, J, 0); M.K = FMath::Min3(1.f, (Larg - 32) / M.W, 1056 / M.H); M.Topo = bFinal ? 1080 - 43.2f - M.H : 540 - M.H / 2; return M;
}
float FDKTelas::Combos(FDKPincel* P, float X, float Y, float W, float Y0, float Y1)
{
	const bool bPad = VendoPad(), bPS = MarcaPS(), bNum = VendoNumerico(); const dk::Ficha& F = !bMenu ? Modo->Luta->l[CombosDe]->cfg : DK::Dados()->fichas[FMath::Min(this->P[0], Elenco() - 1)]; const dk::Estilo& S = DK::Dados()->estilos.at(F.golpes);
	const float Ini = Y, Alto = 50, Col = 350; auto Visto = [&](float H) { return P && Y + H > Y0 && Y < Y1; };
	auto Titulo = [&](const FString& T, const FString& Nota) { if (Visto(58)) Parte(*P, T, Nota, X, Y + 33, W); Y += 58; };
	auto Golpes = [&](const std::string& C, float Xg) { for (char c : C) { P->Aumenta(1.35f, Xg, Y + Alto / 2); const float Wg = Golpe(P, c, Xg, Y + Alto / 2, bPad, bPS, bNum, Aj.bClassico); P->Volta(); Xg += Wg * 1.35f + 7; } };
	int32 n = 0; auto Fundo = [&] { if (n++ % 2 == 0) P->Ret(X, Y, W, Alto, Osso.Com(0.035f)); };
	auto Lista = [&](const std::vector<dk::Combo>& C) { n = 0; for (const dk::Combo& K : C) { if (Visto(Alto)) { Fundo(); P->Texto(DK::Texto(K.nome), X + 18, Y + Alto / 2, Letra(EDKFonte::RajdhaniForte, 24, Osso)); Golpes(K.cmd, X + Col); P->Texto(FString::Printf(TEXT("%d golpes"), int32(K.cmd.size())), X + W - 18, Y + Alto / 2, Letra(EDKFonte::Rajdhani, 19, Nevoa, 1.f)); } else n++; Y += Alto; } };
	Titulo(TEXT("No chão"), TEXT("Aperte o próximo botão assim que o golpe acertar")); Lista(S.combos); Titulo(TEXT("No ar"), FString()); Lista(S.ar);
	if (F.lendario) { const dk::Estilo& Le = DK::Dados()->estilos.at("lendario"); Titulo(DK::Texto(F.transforma) + TEXT(", no chão"), TEXT("Transformado, ele luta de outro jeito")); Lista(Le.combos); Titulo(DK::Texto(F.transforma) + TEXT(", no ar"), FString()); Lista(Le.ar); }
	auto Caca = [&](const char* Id, const FString& De) // a sequência atrás do rival arremessado: um botão por etapa
	{
		const auto It = DK::Dados()->cacadas.find(Id); if (It == DK::Dados()->cacadas.end()) return; Titulo(De, TEXT("Um botão por etapa, soco ou chute")); n = 0;
		for (int32 i = 0; i < 2; i++) { const dk::Cacada& K = i ? It->second.chute : It->second.soco; if (Visto(Alto)) { int32 N = 0; for (const auto& E : K.etapas) N += int32(E.size()); Fundo(); P->Texto(DK::Texto(K.nome), X + 18, Y + Alto / 2, Letra(EDKFonte::RajdhaniForte, 24, Osso)); Golpes(std::string(K.etapas.size(), i ? 'c' : 's'), X + Col); P->Texto(FString::Printf(TEXT("%d golpes"), N), X + W - 18, Y + Alto / 2, Letra(EDKFonte::Rajdhani, 19, Nevoa, 1.f)); } else n++; Y += Alto; }
	};
	Caca(F.golpes.c_str(), TEXT("Com o rival voando")); if (F.soberano) Caca("soberano", TEXT("Com o rival voando, transformado")); if (F.lendario) Caca("lendario", TEXT("Com o rival voando, transformado"));
	Titulo(TEXT("Invente o seu"), TEXT("Até 5 golpes, na ordem que quiser")); n = 0;
	const TPair<const char*, const TCHAR*> R[] = { { "sc", TEXT("Misture soco e chute") }, { "fu", TEXT("Do 3º golpe em diante, joga o rival para cima") }, { "tb", TEXT("Do 3º golpe em diante, joga para baixo") }, { "k", F.chakra ? TEXT("Põe um poder no combo e gasta um pouco de chakra") : F.usaKi ? TEXT("Põe um poder no combo e gasta um pouco de ki") : TEXT("Põe um poder no combo e gasta concentração") } };
	for (const auto& Q : R) { if (Visto(Alto)) { Fundo(); Golpes(Q.Key, X + 18); P->Texto(Q.Value, X + Col, Y + Alto / 2, Letra(EDKFonte::Rajdhani, 22, Osso)); } else n++; Y += Alto; }
	return Y - Ini;
}
float FDKTelas::Comandos(FDKPincel* P, float X, float Y, float W, float Y0, float Y1)
{
	/* uma linha por comando, só com os botões do aparelho de quem abriu; na luta, com os nomes dos golpes do lutador dele */
	const bool bPad = VendoPad(), bPS = MarcaPS(), bNum = VendoNumerico(), C = Aj.bClassico, bDoisNoTeclado = !bMenu && Modo->Luta->op.dois && bTeclado[0] && bTeclado[1]; const dk::Ficha* F = bMenu ? nullptr : &Modo->Luta->l[CombosDe]->cfg;
	const FString De = C ? TEXT("LB") : TEXT("RB"), So = C ? TEXT("RB") : TEXT("LB"), Ds = C ? TEXT("RT") : TEXT("LT"), M = FString(C ? TEXT("LT") : TEXT("RT")) + TEXT(" mais ");
	const FString Hab = !F ? FString() : DK::Texto(!F->sopro.empty() ? F->sopro : !F->agarrao.empty() ? F->agarrao : F->trovao), Raio = F ? DK::Texto(F->raio) : FString(), Esp = !F ? FString() : F->especialAlto.empty() ? DK::Texto(F->especial) : DK::Texto(F->especialAlto) + TEXT(" ou ") + DK::Texto(F->especial);
	const float Ini = Y, Alto = 62, Col = 350; int32 n = 0; auto Visto = [&](float H) { return P && Y + H > Y0 && Y < Y1; };
	auto Titulo = [&](const TCHAR* T) { if (Visto(58)) Parte(*P, T, FString(), X, Y + 33, W); Y += 58; n = 0; };
	auto Um = [&](const FString& Nome, const FString& Nota, const FString& Tecla, const FString& Num, const FString& Pad, const FString& Custo = FString())
	{
		const FString& B = bPad ? Pad : bNum ? Num : Tecla; if (B.IsEmpty()) return;
		if (Visto(Alto))
		{
			const float Yc = Y + Alto / 2; if (n % 2 == 0) P->Ret(X, Y, W, Alto, Osso.Com(0.035f)); Botoes(*P, B, X + 18, Yc, bPad, bPS);
			P->Texto(Nome, X + Col, Nota.IsEmpty() ? Yc : Yc - 12, Letra(EDKFonte::RajdhaniForte, 25, Osso)); if (!Nota.IsEmpty()) P->Texto(Nota, X + Col, Yc + 14, Letra(EDKFonte::Rajdhani, 19, Nevoa)); if (!Custo.IsEmpty()) P->Texto(Custo, X + W - 18, Yc, Letra(EDKFonte::RajdhaniForte, 20, Prata, 1.f));
		}
		n++; Y += Alto;
	};
	auto Ou = [](const FString& Nome, const TCHAR* Padrao) { return Nome.IsEmpty() ? FString(Padrao) : Nome; }; auto Tipo = [](const FString& Nome, const TCHAR* Oque) { return Nome.IsEmpty() ? FString() : FString(Oque); }; const FString Energia = TEXT("Energia");
	Titulo(TEXT("Movimento"));
	Um(TEXT("Andar"), FString(), TEXT("W A S D"), TEXT("↑ ← ↓ →"), TEXT("LS"));
	Um(TEXT("Passo rápido"), TEXT("Segure para correr"), bDoisNoTeclado ? TEXT("Shift ou V") : TEXT("Shift"), TEXT("Num_0"), TEXT("A"), Energia);
	Um(TEXT("Subir e descer"), TEXT("Boris, Marcão e Mario não voam: pulam, também no ar e nas paredes, e caem com força"), TEXT("Espaço e C"), TEXT("Num_+ e Num_Enter"), So + TEXT(" e ") + Ds);
	Um(TEXT("Girar a câmera"), TEXT("Com ela livre, o mouse também gira"), TEXT("Q e E"), FString(), TEXT("RS"));
	Um(TEXT("Câmera livre ou no rival"), FString(), TEXT("T"), FString(), TEXT("CRUZ↓"));
	Titulo(TEXT("Ataque"));
	Um(TEXT("Soco"), TEXT("Segure para o golpe esmagador"), TEXT("J"), TEXT("Num_1"), TEXT("X"));
	Um(TEXT("Chute"), TEXT("Segure para o golpe esmagador"), TEXT("N"), TEXT("Num_2"), TEXT("B"));
	Um(TEXT("Rajada"), F && F->chamas ? TEXT("Segure para a Roda de Fogo, que devolve os tiros do rival") : F && F->metal ? TEXT("Segure para o Enxame de Lâminas: cada uma para um tiro do rival, e ao soltar todas partem") : TEXT("Segure para a versão forte"), TEXT("K"), TEXT("Num_3"), TEXT("Y"), Energia);
	Um(TEXT("Perseguir"), TEXT("Com o rival voando, uma vez por etapa da sequência"), TEXT("J ou N"), TEXT("Num_1 ou Num_2"), TEXT("X ou B"), Energia);
	Um(TEXT("Largar o combo"), TEXT("Batendo: para no meio e já defende, ou sai de lado com o passo"), TEXT("L ou Shift"), TEXT("Num_4 ou Num_0"), De + TEXT(" ou A"));
	Um(TEXT("Trocar de lutador"), TEXT("Nas duplas; acertando o rival, o parceiro emenda o combo"), TEXT("G"), TEXT("Num_-"), TEXT("CRUZ←"));
	Titulo(TEXT("Defesa"));
	Um(TEXT("Escapar do combo"), TEXT("Apanhando. Sem energia, ou logo depois de outra fuga, aperte várias vezes"), TEXT("Shift"), TEXT("Num_0"), TEXT("A"), Energia);
	Um(TEXT("Defender"), TEXT("No instante do golpe, vira Z Counter"), TEXT("L"), TEXT("Num_4"), De);
	Um(TEXT("Percepção"), TEXT("Desvia de golpes e poderes, menos do Ultimate"), TEXT("segure H"), TEXT("segure Num_8"), TEXT("segure L3"), Energia);
	Um(TEXT("Super Contra-ataque"), TEXT("Apanhando, na hora do golpe"), TEXT("W mais J"), TEXT("↑ mais Num_1"), TEXT("↑ mais X"));
	Um(TEXT("Escapar do agarrão"), FString(), TEXT("J várias vezes"), TEXT("Num_1 várias vezes"), TEXT("X várias vezes"));
	Um(TEXT("Vingança"), TEXT("Apanhando, a qualquer hora"), TEXT("F"), TEXT("Num_,"), TEXT("aperte R3"), TEXT("2 estoques"));
	Titulo(TEXT("Poderes"));
	Um(F && !F->usaKi ? TEXT("Concentrar") : F && F->chakra ? TEXT("Carregar chakra") : TEXT("Carregar ki"), TEXT("Enche a barra de energia"), TEXT("segure U"), TEXT("segure Num_5"), FString(TEXT("segure ")) + (C ? TEXT("LT") : TEXT("RT")));
	Um(Ou(Raio, TEXT("Raio especial")), Tipo(Raio, TEXT("Raio especial")), TEXT("I"), TEXT("Num_6"), M + TEXT("Y"), F && F->chamas ? TEXT("2 barras") : TEXT("3 barras"));
	Um(Ou(Hab, TEXT("Habilidade")), Tipo(Hab, TEXT("Habilidade")), TEXT("O"), TEXT("Num_7"), M + TEXT("X"), TEXT("1 estoque"));
	Um(Ou(Esp, TEXT("Ataque especial")), F && F->soberano ? TEXT("Uma vez por round. Com o rival nas últimas, é o Sem Escolha. Transformado, vira Fúria de Aço") : F && F->chamas ? TEXT("Uma vez por round. Transformado, vira Alvorada Escarlate") : F && F->metal ? TEXT("Uma vez por round. Transformado, vira Agulha do Mundo") : TEXT("Uma vez por round. No golpe que fecha a luta, vira Ultimate"), TEXT("P"), TEXT("Num_9"), M + TEXT("B"), TEXT("5 barras"));
	if (!F || !F->transforma.empty()) Um(F ? DK::Texto(F->transforma) : FString(TEXT("Transformação")), F ? TEXT("Transformação por até 25 s, sem estar apanhando") : TEXT("Só alguns lutadores, sem estar apanhando"), TEXT("F"), TEXT("Num_,"), TEXT("aperte R3"), TEXT("3 estoques"));
	Titulo(TEXT("Avançado"));
	Um(TEXT("Dragon Dash"), TEXT("Voa até o rival"), TEXT("U mais Shift"), TEXT("Num_5 mais Num_0"), M + TEXT("A"), Energia);
	Um(TEXT("Z Burst Dash"), TEXT("Surge atrás do rival"), TEXT("U mais Shift Shift"), TEXT("Num_5 mais Num_0 Num_0"), M + TEXT("A A"), TEXT("1 barra"));
	Um(TEXT("Investida Desaparecedora"), TEXT("Os dois botões juntos"), TEXT("J mais Shift"), TEXT("Num_1 mais Num_0"), TEXT("X mais A"), TEXT("1 estoque e ki"));
	Um(TEXT("Choque de socos"), TEXT("Quando os dois atacam ao mesmo tempo"), TEXT("o que aparecer, na hora em que o anel fechar"), TEXT("o que aparecer, na hora em que o anel fechar"), TEXT("o que aparecer, na hora em que o anel fechar"));
	Titulo(TEXT("Jogo"));
	Um(TEXT("Pausar"), FString(), TEXT("Esc ou Tab"), TEXT("Esc ou Tab"), TEXT("☰ ou CRUZ"));
	if (bMenu || Modo->Luta->treino) { Um(TEXT("Recomeçar o Treino"), FString(), TEXT("R"), FString(), TEXT("⧉")); Um(TEXT("Voltar à posição"), TEXT("Só no Treino: os dois, sem recomeçar"), TEXT("B"), FString(), TEXT("CRUZ→")); }
	return Y - Ini;
}
/** título, conteúdo e botões de uma janela clara; devolve a altura inteira */
float FDKTelas::Caixa(FDKPincel* P, TArray<FDKItem>* L, EDKJanela J, float Topo)
{
	const bool bPainelJ = J == EDKJanela::Painel, bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; const float W = LargJanela(J), Px = 38, Py = bPainelJ ? 28 : bFinal ? 18 : 30; float X = Larg / 2 - W / 2 + Px, Wi = W - 2 * Px, Y = Topo + Py;
	auto Tit = [&](const FString& S, float Depois) { if (P) Dito(*P, DK::Maiusculas(S), bFinal ? Larg / 2 : X, Y + 22, Letra(EDKFonte::Teko, bFinal ? 48 : 44, Osso, bFinal ? 0.5f : 0.f, bFinal ? 5 : 0, 20)); Y += 46 + Depois; };
	auto Miudo = [&](int32 Id, float Xb, const FString& S, bool bLigado, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.X = Xb; I.Y = Y; I.W = FDKPincel::Mede(S, Letra(EDKFonte::RajdhaniForte, 18, Osso)) + 42; I.H = 38; I.Estilo = EDKEstilo::Miudo; I.Texto = S; I.bLigado = bLigado; I.Ok = Ok; if (L) L->Add(I); return I.W; };
	struct FBt { int32 Id; FString S; bool bLeve; TFunction<void()> Ok; }; auto Fila = [&](TArray<FBt> B, float Antes) { Y += Antes; TArray<float> Ws; float Tot = -16; for (const FBt& b : B) { Ws.Add(FDKPincel::Mede(DK::Maiusculas(b.S), Letra(EDKFonte::Teko, 20, Osso)) + 58); Tot += Ws.Last() + 16; } float Xb = bFinal ? Larg / 2 - Tot / 2 : X; for (int32 i = 0; i < B.Num(); i++) { FDKItem I; I.Id = B[i].Id; I.X = Xb; I.Y = Y; I.W = Ws[i]; I.H = 55.6f; I.Estilo = B[i].bLeve ? EDKEstilo::Leve : EDKEstilo::Padrao; I.Texto = B[i].S; I.Ok = B[i].Ok; if (L) L->Add(I); Xb += Ws[i] + 16; } Y += 55.6f; };
	if (J == EDKJanela::Opcoes)
	{
		Tit(TEXT("Opções"), 18); static const TCHAR* N[] = { TEXT("Volume geral"), TEXT("Efeitos"), TEXT("Vozes"), TEXT("Música") }; const FDKLetra A = Letra(EDKFonte::Rajdhani, 20, Osso), V = Letra(EDKFonte::RajdhaniForte, 20, Osso, 1);
		for (int32 i = 0; i < 4; i++) { if (P) { P->Texto(N[i], X, Y + 21, A); P->Texto(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Aj.Vol[i] * 100)), X + Wi, Y + 21, V); } FDKItem I; I.Id = 40 + i; I.X = X + 144; I.Y = Y + 7; I.W = Wi - 214; I.H = 28; I.Estilo = EDKEstilo::Barra; I.Lado = [this, i](int32 d) { MexerVolume(i, Aj.Vol[i] + d * 0.05f); }; I.Ok = [] {}; if (L) L->Add(I); Y += 42; }
		Y += 4; if (P) P->Texto(TEXT("Imagem"), X, Y + 19, A); static const TCHAR* Q[] = { TEXT("Baixa"), TEXT("Média"), TEXT("Alta"), TEXT("Épica") }; float Xq = X + 144; for (int32 i = 0; i < 4; i++) Xq += Miudo(50 + i, Xq, Q[i], DKQualidade::Atual() == i, [this, i] { if (DKQualidade::Atual() != i) Modo->MudarQualidade(i); }) + 10; Y += 48;
		if (P) P->Texto(TEXT("Motion blur"), X, Y + 19, A); static const TCHAR* Bq[] = { TEXT("Desligado"), TEXT("Baixo"), TEXT("Médio"), TEXT("Alto") }; Xq = X + 144; for (int32 i = 0; i < 4; i++) Xq += Miudo(56 + i, Xq, Bq[i], Aj.Borrao == i, [this, i] { Aj.Borrao = i; Aj.Guardar(); }) + 10; Y += 48; // ADKModo::Borrar
		if (P) P->Texto(TEXT("Ki no treino"), X, Y + 19, A); auto Infinito = [this](bool b) { Aj.bKiInfinito = b; Aj.Guardar(); Modo->Luta->op.kiInfinito = b; }; Xq = X + 144; Xq += Miudo(54, Xq, TEXT("Gasta"), !Aj.bKiInfinito, [Infinito] { Infinito(false); }) + 10; Miudo(55, Xq, TEXT("Infinito"), Aj.bKiInfinito, [Infinito] { Infinito(true); }); Y += 48; // vale também para a concentração
		if (P) P->Texto(TEXT("Câmera"), X, Y + 19, A); Xq = X + 144; Xq += Miudo(62, Xq, TEXT("Segue o rival"), !Aj.bCamLivre, [this] { MudarCamera(false, false); }) + 10; Miudo(63, Xq, TEXT("Livre"), Aj.bCamLivre, [this] { MudarCamera(true, false); }); Y += 48;
		if (P) P->Texto(TEXT("Mostrar FPS"), X, Y + 19, A); auto Fps = [this](bool b) { Aj.bFps = b; Aj.Guardar(); }; Xq = X + 144; Xq += Miudo(66, Xq, TEXT("Ligado"), Aj.bFps, [Fps] { Fps(true); }) + 10; Miudo(67, Xq, TEXT("Desligado"), !Aj.bFps, [Fps] { Fps(false); }); Y += 38;
		Fila({ { 46, TEXT("Pronto"), false, [this] { bOpcoes = false; } }, { 47, TEXT("Tela cheia"), true, [this] { Modo->TelaCheia(); } } }, 20);
	}
	else if (J == EDKJanela::Fim)
	{
		Tit(TituloFim, bFinal ? 4 : 12); const FDKLetra T = Letra(EDKFonte::Rajdhani, 18, Osso, bFinal ? 0.5f : 0.f); const float Wt = bFinal ? 2000 : Wi; if (P) P->Bloco(TextoFim, bFinal ? Larg / 2 - 1000 : X, Y, Wt, 24.3f, T); Y += 24.3f * FDKPincel::Quebra(TextoFim, Wt, T).Num();
		TArray<FBt> B = { { 30, BotaoFim, false, [this] { Revanche(); } } }; if (!bLutaDaTorre) B.Add({ 31, TEXT("Trocar lutadores"), true, [this] { AbrirMenu(0); } }); B.Add({ 32, TEXT("Menu principal"), true, [this] { AbrirMenu(-1); } }); Fila(B, bFinal ? 10 : 20);
	}
	else
	{
		if (P && Modo->bPausado) { const dk::Partida& Lu = *Modo->Luta; P->Texto(DK::Texto(Lu.a.cfg.nome) + TEXT(" contra ") + DK::Texto(Lu.b.cfg.nome), X + Wi, Y + 24, Letra(EDKFonte::Rajdhani, 24, Nevoa, 1.f)); }
		Tit(TituloPainel, 10); if (P) P->Ret(X, Y, Wi, 1, Fio); Y += 20;
		const float YAlto = Y, Coluna = 270, Vao = 50; float Yl = Y; auto Escolha = [&](int32 Id, const TCHAR* S, bool bLigado, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.X = X; I.Y = Yl; I.W = Coluna; I.H = 54; I.Estilo = EDKEstilo::Lateral; I.Texto = S; I.bLigado = bLigado; I.Ok = Ok; if (L) L->Add(I); Yl += 60; };
		Escolha(20, Modo->bPausado ? TEXT("Continuar") : TEXT("Voltar"), false, [this] { Continuar(); }); if (Modo->bPausado && Modo->Luta->treino) Escolha(18, TEXT("Testes"), bAbaTreino, [this] { bAbaTreino = true; bAbaCombos = false; });
		Escolha(10, TEXT("Combos"), bAbaCombos, [this] { bAbaCombos = true; bAbaTreino = false; VoltarAoAlto(); }); Escolha(11, TEXT("Controles"), !bAbaCombos && !bAbaTreino, [this] { bAbaCombos = bAbaTreino = false; VoltarAoAlto(); });
		if (Modo->bPausado) { Escolha(21, TEXT("Opções"), false, [this] { AbrirOpcoes(); }); Escolha(22, bLutaDaTorre ? TEXT("Voltar à torre") : TEXT("Menu principal"), false, [this] { SairDaLuta(); }); }
		X += Coluna + Vao; Wi -= Coluna + Vao; const FDKLetra A = Letra(EDKFonte::Rajdhani, 18, Osso);
		if (bAbaTreino)
		{
			using dk::Prova; const dk::Partida& Lu = *Modo->Luta; const dk::Ficha& F = Lu.l[LadoProva]->cfg; const bool bTrans = !F.transforma.empty(); float x2 = 0; const float Col = X + 190;
			auto Linha = [&](const TCHAR* S) { if (P) P->Texto(S, X, Y + 19, A); x2 = Col; };
			auto Testa = [&](Prova Q, const TCHAR* S) { const int32 N = static_cast<int32>(Q); x2 += Miudo(80 + N, x2, S, UltimaProva == N, [this, Q] { Provar(Q); }) + 10; };
			auto Escolhe = [&](int32 Id, int32& V, std::initializer_list<const TCHAR*> N) { int32 i = 0; for (const TCHAR* S : N) { x2 += Miudo(Id + i, x2, S, V == i, [this, &V, i] { V = i; dk::Partida& Q = *Modo->Luta; const dk::RivalTreino Era = Q.op.rival; UsarTreino(Q.op); if (Q.op.rival != Era) Q.mudarRival(Q.op.rival); }) + 10; i++; } Y += 48; };
			Linha(TEXT("Quem ataca")); for (int32 i = 0; i < 2; i++) x2 += Miudo(100 + i, x2, FString(i ? TEXT("Rival: ") : TEXT("Você: ")) + DK::Texto(Lu.l[i]->cfg.nome), LadoProva == i, [this, i] { LadoProva = i; }) + 10; Y += 48;
			Linha(bTrans ? TEXT("Cenas: normal") : TEXT("Ver a cena")); Testa(Prova::especial, TEXT("Ataque especial")); Testa(Prova::ultimate, TEXT("Ultimate (acaba a luta)")); if (bTrans) Testa(Prova::transformar, TEXT("Transformação")); Y += 48;
			if (bTrans) { Linha(TEXT("Transformado")); Testa(Prova::especialTrans, TEXT("Ataque especial")); Testa(Prova::ultimateTrans, TEXT("Ultimate (acaba a luta)")); Testa(Prova::transformado, TEXT("Já transformado")); Y += 48; }
			Linha(TEXT("Começar com")); Testa(Prova::choque, TEXT("Clash de raios")); Testa(Prova::socos, TEXT("Choque de socos")); if (bTrans) { Testa(Prova::chamas, F.soberano ? TEXT("Raio ilimitado") : F.lendario ? TEXT("Canhão lendário") : F.chamas ? TEXT("Erupção Carmesim") : F.metal ? TEXT("Colosso de Ferro") : TEXT("Chamas Negras")); Testa(Prova::puxao, F.soberano ? TEXT("Palma Sônica") : F.lendario ? TEXT("Martelo") : F.chamas ? TEXT("Tigres Gêmeos") : F.metal ? TEXT("Espinhos de Ferro") : TEXT("Puxão")); } Y += 62;
			Linha(TEXT("O rival")); Escolhe(110, Aj.TreinoRival, { TEXT("Fica parado"), TEXT("Só defende"), TEXT("Solta raios"), TEXT("Luta") });
			Linha(TEXT("Rival no clash")); Escolhe(120, Aj.TreinoForca, { TEXT("Não aperta"), TEXT("Fraco"), TEXT("Normal"), TEXT("Forte") });
			Linha(TEXT("Velocidade")); Escolhe(130, Aj.TreinoVel, { TEXT("Normal"), TEXT("Metade"), TEXT("Bem lenta") });
			Linha(TEXT("Posição")); Miudo(145, x2, TEXT("Voltar os dois ao começo"), false, [this] { Continuar(); Reposicionar(); }); Y += 48;
			Linha(TEXT("Ki")); for (int32 i = 0; i < 2; i++) x2 += Miudo(140 + i, x2, i ? TEXT("Infinito") : TEXT("Gasta"), Aj.bKiInfinito == (i == 1), [this, i] { Aj.bKiInfinito = i == 1; Aj.Guardar(); Modo->Luta->op.kiInfinito = i == 1; }) + 10; Y += 38;
		}
		else
		{
			/* de quem e com que botões: já vem do aparelho de quem abriu, e dá para trocar */
			float x2 = X; const float Vista2 = 660;
			if (Modo->bPausado && Modo->Luta->op.dois) { for (int32 i = 0; i < 2; i++) x2 += Miudo(12 + i, x2, FString::Printf(TEXT("J%d %s"), i + 1, *DK::Texto(Modo->Luta->l[i]->cfg.nome)), CombosDe == i, [this, i] { CombosDe = i; VerPad = PadDe[i] >= 0 ? 1 : 0; VoltarAoAlto(); }) + 8; x2 += 22; }
			x2 += Miudo(14, x2, TEXT("Teclado"), !VendoPad() && !(bMenu && VendoNumerico()), [this] { VerPad = 0; }) + 8; if (bMenu) x2 += Miudo(19, x2, TEXT("Teclado do J2"), VendoNumerico(), [this] { VerPad = 2; }) + 8; x2 += Miudo(15, x2, MarcaPS() ? TEXT("PlayStation") : TEXT("Xbox"), VendoPad(), [this] { VerPad = 1; }) + 30;
			if (VendoPad() && !bAbaCombos) { auto Usa = [this](bool b) { Aj.bClassico = b; Aj.Guardar(); for (dk::Entrada& En : Modo->Luta->entradas) En.classico = b; }; x2 += Miudo(16, x2, TEXT("Gatilhos: padrão"), !Aj.bClassico, [Usa] { Usa(false); }) + 8; Miudo(17, x2, TEXT("Clássico"), Aj.bClassico, [Usa] { Usa(true); }); }
			Y += 52;
			const float Wl = Wi - 26, Tudo = bAbaCombos ? Combos(nullptr, X, Y, Wl, 0, 0) : Comandos(nullptr, X, Y, Wl, 0, 0); RoloMax = FMath::Max(0.f, Tudo + 12 - Vista2); FDKItem I; I.Id = LISTA; I.X = X; I.Y = Y; I.W = Wi; I.H = Vista2; I.bForaDoFoco = true; if (L) L->Add(I); // sem Ok: o mouse não a escolhe, só rola
			if (P)
			{
				const bool bNela = Foco(J) == LISTA && J == Janela(); const float R = FMath::Clamp(Rolo, 0.f, RoloMax); P->Ret(X - 1, Y - 1, Wi + 2, Vista2 + 2, bNela ? Brasa.Com(0.8f) : Fio); P->Ret(X, Y, Wi, Vista2, Noite);
				P->Corta(X, Y, Wi, Vista2); if (bAbaCombos) Combos(P, X + 8, Y - R, Wl - 8, Y, Y + Vista2); else Comandos(P, X + 8, Y - R, Wl - 8, Y, Y + Vista2); P->FimCorte();
				/* as pontas se apagam enquanto houver mais para ver, e a barra diz onde se está */
				const FDKParada Al[2] = { { 0, Noite }, { 1, Noite.Com(0) } }, Ba[2] = { { 0, Noite.Com(0) }, { 1, Noite } }; if (R > 1) P->Degrade(X, Y, Wl, 34, Al, false); if (R < RoloMax - 1) P->Degrade(X, Y + Vista2 - 46, Wl, 46, Ba, false);
				if (RoloMax > 0) { const float Xb = X + Wi - 16, Hb = Vista2 - 20, Ht = FMath::Max(60.f, Hb * Vista2 / (Vista2 + RoloMax)); P->Ret(Xb, Y + 10, 6, Hb, Aco2); P->Ret(Xb, Y + 10 + (Hb - Ht) * R / RoloMax, 6, Ht, bNela ? Brasa : Nevoa); }
				const float Yd = Y + Vista2 + 24; if (RoloMax > 0) { if (E->bControle) { const float Wb = DKBotoes::Botao(P, TEXT("RS"), X, Yd, E->EmUso().bPlaystation); P->Texto(TEXT("Rolar a lista"), X + Wb + 10, Yd, A); } else P->Texto(bNela ? TEXT("Role com ↑ ↓ ou com a roda do mouse") : TEXT("Role com a roda do mouse, ou → e depois ↑ ↓"), X, Yd, A); }
				FString S; for (const FDKPad& Q : E->Pads) if (Q.C.ligado) S += (S.IsEmpty() ? TEXT("") : TEXT(", ")) + Q.Nome; P->Texto(S.IsEmpty() ? FString(TEXT("Nenhum controle ligado")) : TEXT("Ligado: ") + S, X + Wi - 20, Yd, Letra(EDKFonte::Rajdhani, 18, Nevoa, 1.f));
			}
			Y += Vista2 + 38;
		}
		Y = FMath::Max(Y, Yl - 6); if (P) P->Ret(X - Vao / 2, YAlto, 1, Y - YAlto, Fio);
	}
	return Y + Py - Topo;
}
void FDKTelas::DesenhaJanela(FDKPincel& Pi, EDKJanela J)
{
	const FMedida M = Medida(J); const bool bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; const float K = J == Vista ? DKCurva::Sai(FMath::Min(TVista / 0.16f, 1.f)) : 1.f;
	if (!bFinal) Pi.Ret(0, 0, Pi.Larg, 1080, Noite.Com(0.76f * K));
	Pi.Aumenta(M.K * (0.95f + 0.05f * K), Pi.Larg / 2, 540, K); Quadro(Pi, M.X, M.Topo, M.W, M.H);
	TArray<FDKItem> L; Caixa(&Pi, &L, J, M.Topo); for (const FDKItem& I : L) if (I.Id != LISTA) Item(Pi, I, J); Pi.Volta(); // a lista já se desenhou em Caixa
}

/** a ordem das camadas do original, de baixo para cima */
void FDKTelas::Desenha(FDKPincel& Pi)
{
	if (!Modo->bPronto) { Carga.Desenha(Pi); return; }
	if (TelaTorre) DesenhaTorre(Pi); else if (bMenu) DesenhaMenu(Pi);
	else
	{
		Placar.Fundo(Pi, *Modo); if (Modo->Efeitos->Clarao > 0.02f) Pi.Ret(0, 0, Pi.Larg, 1080, Branco.Com(FMath::Min(1.f, Modo->Efeitos->Clarao)));
		Placar.Desenha(Pi, *Modo); if (!Modo->bPausado) Placar.Cena(Pi, *Modo);
	}
	if (bPainel) DesenhaJanela(Pi, EDKJanela::Painel); if (bFim) DesenhaJanela(Pi, EDKJanela::Fim); if (!bMenu && Modo->bPausado) Placar.Cena(Pi, *Modo); if (bOpcoes) DesenhaJanela(Pi, EDKJanela::Opcoes);
	if (const float R = 3.f - float(FPlatformTime::Seconds() - E->AvisoEm); R > 0 && !E->Aviso.IsEmpty()) { const float Op = FMath::Min(1.f, R * 3), W = Pi.Mede(E->Aviso, Letra(EDKFonte::RajdhaniForte, 24, Branco)) + 56, X = Pi.Larg / 2 - W / 2, Alto = bMenu || Modo->bPausado ? 24 : 150; Lasca(Pi, X, Alto, W, 48, Noite.Com(0.92f * Op)); Lasca(Pi, X, Alto, 5, 48, Brasa.Com(Op)); Pi.Texto(E->Aviso, Pi.Larg / 2, Alto + 24, Letra(EDKFonte::RajdhaniForte, 24, Branco.Com(Op), 0.5f)); }
	Carga.Cortina(Pi);
	if (Aj.bFps) { const int32 N = FMath::RoundToInt(Modo->Quadros); Pi.Texto(FString::Printf(TEXT("%d FPS"), N), 20, 13, Letra(EDKFonte::RajdhaniForte, 20, N >= 50 ? "#99ff99" : N >= 30 ? "#ffd866" : "#ff7a6b", 0.f, 4)); } // no canto, acima do retrato: verde, amarelo abaixo de 50 e vermelho abaixo de 30
}
