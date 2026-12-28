// O desenho dos menus: medidas e cores de index.html, style.css e src/torre.js, na folha de 1080 de altura.
#include "DKTelas.h"
#include "DKBotoes.h"
#include "DKEfeitos.h"
#include "DKModo.h"
#include "DKPalco.h"
#include "DKPincel.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "Regras/Cena.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FDKCor Tinta("#17142b"), Ouro("#d9a441"), Claro("#ffe9b0"), Bronze("#7a4f17"), Brasa("#ff4a33"), Ceu("#56c4ff"), Vinho("#2a0d0b"), VinhoVivo("#5a1a12"), Branco("#ffffff"), Preto("#000000"), Creme("#f3e6cb"), Fio("#d9a44138");
	FDKLetra Letra(EDKFonte F, float Tam, const FDKCor& C, float Lado = 0.f, float Contorno = 0.f) { FDKLetra L; L.Fonte = F; L.Tam = Tam; L.Cor = C; L.Contorno = Contorno; L.Lado = Lado; return L; }
	FDKLetra Titulo(float Tam, float Sombra, float Halo, float Lado) { FDKLetra L = Letra(EDKFonte::Metal, Tam, Ouro, Lado); L.SombraY = Sombra; L.CorSombra = "#4a2206"; L.Halo = Halo; return L; }
	void Moldura(FDKPincel& Pi, float X, float Y, float W, float H) { Pi.Brilho(X, Y, W, H, 0, 50, Preto); Pi.Ret(X - 5, Y - 5, W + 10, H + 10, Bronze); Pi.Ret(X - 4, Y - 4, W + 8, H + 8, "#070304"); Pi.Ret(X, Y, W, H, Ouro); Pi.Ret(X + 3, Y + 3, W - 6, H - 6, "#1a0606"); }
	const char* Lamina = "M30 78C8 62 6 36 26 20 20 40 28 52 42 58 46 34 62 14 88 4 72 22 62 46 54 78Z";
	const char* Lamina2 = "M42 58C40 40 44 26 52 14 52 30 54 40 58 50Z";
	const TCHAR* TeclaCombo(TCHAR C, bool bNum)
	{
		switch (C) { case 's': return bNum ? TEXT("Num 1") : TEXT("J"); case 'f': return bNum ? TEXT("↑+1") : TEXT("W+J"); case 't': return bNum ? TEXT("↓+1") : TEXT("S+J"); case 'c': return bNum ? TEXT("Num 2") : TEXT("N"); case 'u': return bNum ? TEXT("↑+2") : TEXT("W+N"); case 'b': return bNum ? TEXT("↓+2") : TEXT("S+N"); case 'k': return bNum ? TEXT("Num 3") : TEXT("K"); default: return bNum ? TEXT("Num 7") : TEXT("O"); }
	}
	FDKCor CorCombo(TCHAR C) { switch (C) { case 's': return "#e9e6f5"; case 'f': case 't': return "#bfe4ff"; case 'c': return "#ffd9c2"; case 'u': case 'b': return "#ffab78"; case 'k': return "#ffe36b"; default: return "#c9a6ff"; } }
	/** um golpe do combo: tecla numa caixinha colorida ou os botões do controle; devolve a largura */
	float Golpe(FDKPincel* P, TCHAR C, float X, float Yc, bool bPad, bool bPS, bool bNum, bool bClassico)
	{
		if (bPad)
		{
			TArray<FString> B; switch (C) { case 's': B = { TEXT("X") }; break; case 'f': B = { TEXT("↑"), TEXT("X") }; break; case 't': B = { TEXT("↓"), TEXT("X") }; break; case 'c': B = { TEXT("B") }; break; case 'u': B = { TEXT("↑"), TEXT("B") }; break; case 'b': B = { TEXT("↓"), TEXT("B") }; break; case 'k': B = { TEXT("Y") }; break; default: B = { bClassico ? TEXT("LT") : TEXT("RT"), TEXT("X") }; }
			float W = 0; for (const FString& S : B) W += DKBotoes::Botao(P, S, X + W, Yc, bPS) + 1; return W + 4;
		}
		const FDKLetra L = Letra(EDKFonte::BarlowForte, 16, Tinta, 0.5f); const FString S = TeclaCombo(C, bNum); const float W = FMath::Max(26.f, FDKPincel::Mede(S, L) + 12);
		if (P) { P->Redondo(X, Yc - 13, W, 26, FVector4f(4, 4, 4, 4), CorCombo(C).Mistura(Tinta, 0.25f)); P->Redondo(X + 1, Yc - 12, W - 2, 24, FVector4f(3, 3, 3, 3), CorCombo(C)); P->Texto(S, X + W / 2, Yc, L); } return W;
	}
	struct FTabela { const TCHAR* Titulo; TArray<float> Col; TArray<TArray<FString>> Linhas; };
	float Tabela(FDKPincel* P, const FTabela& T, float X, float Y, float W, bool bPS)
	{
		const float Y0 = Y; if (P) P->Texto(T.Titulo, X, Y + 12.5f, Letra(EDKFonte::BarlowForte, 22, Ouro)); Y += 25;
		for (int32 l = 0; l < T.Linhas.Num(); l++)
		{
			const TArray<FString>& Li = T.Linhas[l]; float Alto = l ? 38 : 28, Xc = X; TArray<TArray<FString>> C;
			for (int32 c = 0; c < Li.Num(); c++) { C.Add(FDKPincel::Quebra(Li[c], W * T.Col[c] - 12, Letra(l && !c ? EDKFonte::Barlow : EDKFonte::BarlowForte, 16, l ? Creme : Ouro))); Alto = FMath::Max(Alto, C[c].Num() * 20 + 8.f); }
			for (int32 c = 0; P && c < Li.Num(); c++) { for (int32 k = 0; k < C[c].Num(); k++) { const float Yk = Y + Alto / 2 + (k - (C[c].Num() - 1) * 0.5f) * 20; const FDKLetra L = Letra(l && !c ? EDKFonte::Barlow : EDKFonte::BarlowForte, 16, l ? Creme : Ouro); if (l && c == Li.Num() - 1 && T.Col.Num() > 2) DKBotoes::Frase(P, C[c][k], Xc + 6, Yk, L, bPS); else P->Texto(C[c][k], Xc + 6, Yk, L); } Xc += W * T.Col[c]; }
			if (P) P->Ret(X, Y + Alto, W, 1, Fio); Y += Alto + 2;
		}
		return Y - Y0;
	}
	void Anel(FDKPincel& Pi, const FDKItem& I, float Es, float Fora, const FDKCor& C) { Pi.Borda(I.X - Fora - Es, I.Y - Fora - Es, I.W + 2 * (Fora + Es), I.H + 2 * (Fora + Es), Es, C); }
}

bool FDKTelas::VendoPad() const { return VerPad < 0 ? E->bControle : VerPad == 1; }
bool FDKTelas::MarcaPS() const { const bool bDele = !bMenu && Modo->bPausado && Modo->Luta->op.dois && PadDe[CombosDe] >= 0; return (bDele ? E->Pads[PadDe[CombosDe]] : E->EmUso()).bPlaystation; } // na pausa de dois, a do controle de quem pausou

/* ===== um item ===== */
void FDKTelas::Item(FDKPincel& Pi, const FDKItem& I, EDKJanela J)
{
	const bool bFoco = !I.bForaDoFoco && Foco(J) == I.Id && J == Janela(), bSobre = Sobre == I.Id && J == Janela(), bBaixo = bSobre && Apertado == I.Id; const float Cx = I.X + I.W / 2, Cy = I.Y + I.H / 2; const float d = bBaixo ? 3.f : 0.f;
	switch (I.Estilo)
	{
	case EDKEstilo::Lista:
	{
		const bool bAtivo = bFoco || (Foco(J) == I.Id);
		const float Corte = 24.f, X0 = I.X + d, Y0 = I.Y + d, W0 = I.W, H0 = I.H;
		const FVector2f Trap[4] = { FVector2f(X0, Y0), FVector2f(X0 + W0, Y0), FVector2f(X0 + W0 - Corte, Y0 + H0), FVector2f(X0, Y0 + H0) };
		if (bAtivo)
		{
			const float Pulsa = 0.78f + 0.22f * FMath::Sin(Relogio * 6.5f);
			Pi.Brilho(X0 - 4, Y0 - 2, W0 - 8, H0 + 4, 4, 24, FDKCor("#ff2a12").Com(0.72f * Pulsa));
			Pi.Forma(Trap, FDKCor("#2a0605e8"));
			const FDKParada Inc[4] = {
				{ 0.0f, FDKCor("#520806f0") },
				{ 0.35f, FDKCor("#b81d0ef2") },
				{ 0.78f, FDKCor("#e83d16f2") },
				{ 1.0f, FDKCor("#ff7b36e0") }
			};
			Pi.Corta(X0, Y0, W0, H0);
			Pi.Degrade(X0, Y0, W0, H0, Inc);
			Pi.FimCorte();
			// Borda incandescente + ponta brilhante
			Pi.Linha(Trap, 2.4f, FDKCor("#ff9b54").Com(0.92f), true);
			// Chevron brilhante à esquerda
			const FVector2f SetaL[3] = { FVector2f(X0 + 18, Cy - 11 + d), FVector2f(X0 + 30, Cy + d), FVector2f(X0 + 18, Cy + 11 + d) };
			Pi.Linha(SetaL, 3.2f, FDKCor("#ffe7b0"));
			// Raios elétricos animados correndo por cima do botão selecionado (100% visual, sem som)
			const float Passo = FMath::FloorToFloat(Relogio * 18.f);
			auto Hash = [](float n) { return FMath::Frac(FMath::Sin(n * 127.1f + 311.7f) * 43758.5453f); };
			for (int32 r = 0; r < 2; r++)
			{
				TArray<FVector2f, TInlineAllocator<16>> Pts;
				const int32 Segs = 12;
				const float YBase = r == 0 ? (Y0 + 7.f) : (Y0 + H0 - 7.f);
				for (int32 s = 0; s <= Segs; s++)
				{
					const float u = s / float(Segs);
					const float Xr = X0 + 10.f + u * (W0 - Corte - 14.f);
					const float Env = FMath::Sin(u * UE_PI);
					const float Jit = (Hash(Passo * 13.7f + s * 3.1f + r * 41.3f) - 0.5f) * 20.f * Env;
					Pts.Add(FVector2f(Xr, YBase + Jit));
				}
				Pi.Linha(Pts, 4.8f, FDKCor("#ff4a1c").Com(0.55f * Pulsa));
				Pi.Linha(Pts, 1.8f, FDKCor("#fff4d8").Com(0.95f));
			}
		}
		else
		{
			Pi.Forma(Trap, bSobre ? FDKCor("#1a1524e0") : FDKCor("#0a0a12d6"));
			Pi.Linha(Trap, 1.5f, bSobre ? FDKCor("#c78b4699") : FDKCor("#6e5b4866"), true);
		}
		FDKLetra L = Letra(EDKFonte::Metal, 34, bAtivo ? FDKCor("#ffffff") : bSobre ? FDKCor("#ffe9b0") : FDKCor("#d6cfc2"), 0, bAtivo ? 3.5f : 2.f);
		L.CorContorno = "#080408"; L.Espaco = 26;
		Pi.Texto(DK::Maiusculas(I.Texto), X0 + (bAtivo ? 48.f : 34.f), Cy + d, L);
		break;
	}
	case EDKEstilo::Celula:
	{
		const int32 i = I.Id - 100; const bool bVazia = i > Elenco(); const int32 M1 = Etapa == 0 ? Cur : this->P[0], M2 = Etapa == 0 ? -1 : Etapa == 1 ? Cur : this->P[1]; const bool b1 = M1 == i && !bVazia, b2 = M2 == i && !bVazia, bVivo = (Etapa == 0 && b1) || (Etapa == 1 && b2);
		const float K = bVivo ? 1 + 0.35f * DKCurva::Bezier(1 - FMath::Abs(FMath::Fmod(Relogio / 0.7f, 2.f) - 1), .42f, 0, .58f, 1) : 1.f; auto Acende = [K](const FDKCor& C) { return FDKCor(FMath::Min(1.f, C.R * K), FMath::Min(1.f, C.G * K), FMath::Min(1.f, C.B * K), C.A); };
		if (b1 || b2) { const FDKCor V = Acende(b2 ? Brasa : Ceu); Pi.Brilho(I.X, I.Y, I.W, I.H, 3, 18, V); Pi.Ret(I.X - 3, I.Y - 3, I.W + 6, I.H + 6, V); }
		Pi.Ret(I.X, I.Y, I.W, I.H, bVazia ? FDKCor("#3b2410") : b1 ? Acende(Ceu) : b2 ? Acende(Brasa) : Bronze); const float X = I.X + 2, Y = I.Y + 2, T = I.W - 4;
		if (bVazia) { Pi.Ret(X, Y, T, T, "#120506"); break; }
		const FDKParada F[3] = { { 0, Acende("#7c2a1a") }, { 0.8f, Acende("#230a0a") }, { 1, Acende("#230a0a") } }; Pi.Radial(X, Y, T, T, X + T / 2, Y + T * 0.35f, T * 0.7071f, T * 0.9192f, F);
		if (i == Elenco()) Pi.Texto(TEXT("?"), Cx, Cy, Letra(EDKFonte::Metal, 93, Acende(Ouro), 0.5f)); else if (Modo->Palco) if (UMaterialInterface* R = Modo->Palco->Retrato(DK::Texto(DK::Dados()->fichas[i].id))) Pi.Foto(R, X, Y, T, T, FBox2f(FVector2f(0.1f, 0), FVector2f(0.9f, 1)), K);
		auto Placa = [&](const FString& S, bool bD) { const FDKLetra L = Letra(EDKFonte::BarlowForte, 15, "#12060a", 0.5f); const float W = Pi.Mede(S, L) + 12, Xp = bD ? X + T - W : X; Pi.Ret(Xp, Y, W, 21.5f, Acende(bD ? Brasa : Ceu)); Pi.Texto(S, Xp + W / 2, Y + 10.75f, L); };
		if (b1) Placa(bDois ? TEXT("J1") : TEXT("Você"), false); if (b2) Placa(bDois ? TEXT("J2") : TEXT("Rival"), true); break;
	}
	case EDKEstilo::Opcao: Pi.Ret(I.X + d, I.Y + d, I.W, I.H, bFoco ? Claro : Bronze); Pi.Ret(I.X + 2 + d, I.Y + 2 + d, I.W - 4, I.H - 4, bFoco || bSobre ? VinhoVivo : Vinho); Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::BarlowForte, 21, Claro, 0.5f)); break;
	case EDKEstilo::Comecar: case EDKEstilo::TorrePrincipal: if (bFoco) Anel(Pi, I, 3, I.Estilo == EDKEstilo::Comecar ? 0.f : 0.f, Brasa); Pi.Ret(I.X + d, I.Y + d, I.W, I.H, bFoco ? Claro : Ouro); Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::Metal, I.Estilo == EDKEstilo::Comecar ? 28 : 34, "#1a0606", 0.5f)); break;
	case EDKEstilo::Rodape: Pi.Ret(I.X + d, I.Y + d, I.W, I.H, Ouro); Pi.Ret(I.X + 1 + d, I.Y + 1 + d, I.W - 2, I.H - 2, bSobre ? VinhoVivo : Vinho); Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::BarlowForte, 18, Claro, 0.5f)); break;
	case EDKEstilo::Torre: Pi.Ret(I.X + d, I.Y + d, I.W, I.H, bFoco ? Claro : Bronze); Pi.Ret(I.X + 2 + d, I.Y + 2 + d, I.W - 4, I.H - 4, bFoco ? VinhoVivo : Vinho); Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::Oswald, 19, Claro, 0.5f)); break;
	case EDKEstilo::Padrao: case EDKEstilo::Leve:
	{
		const bool bOuro = I.Estilo == EDKEstilo::Padrao, bAceso = bFoco || bSobre; const FVector4f R(8, 8, 8, 8); if (bFoco) Pi.Brilho(I.X, I.Y, I.W, I.H, 2, 20, Brasa.Com(0.85f)); Pi.Redondo(I.X + d, I.Y + d, I.W, I.H, R, bFoco ? Branco : bOuro ? Claro : Bronze);
		Pi.Redondo(I.X + 2 + d, I.Y + 2 + d, I.W - 4, I.H - 4, FVector4f(6, 6, 6, 6), bOuro ? bAceso ? FDKCor("#f2c364") : Ouro : bAceso ? VinhoVivo : Vinho); Pi.Texto(DK::Maiusculas(I.Texto), Cx + d, Cy + d, Letra(EDKFonte::Oswald, 20, bOuro ? FDKCor("#1a0606") : Claro, 0.5f)); break;
	}
	case EDKEstilo::Miudo:
	{
		const FVector4f R(19, 19, 19, 19), R2(17, 17, 17, 17); if (bFoco) Pi.Brilho(I.X, I.Y, I.W, I.H, 1, 16, Brasa.Com(0.9f)); Pi.Redondo(I.X + d, I.Y + d, I.W, I.H, R, bFoco ? Branco : I.bLigado ? Claro : Bronze);
		Pi.Redondo(I.X + 2 + d, I.Y + 2 + d, I.W - 4, I.H - 4, R2, I.bLigado ? Ouro : bFoco || bSobre ? VinhoVivo : FDKCor("#1c0a09")); Pi.Texto(I.Texto, Cx + d, Cy + d, Letra(EDKFonte::BarlowForte, 18, I.bLigado ? FDKCor("#1a0606") : bFoco ? Branco : Creme, 0.5f)); break;
	}
	case EDKEstilo::Lateral: // a lista da pausa: o escolhido acende e avança um pouco
	{
		const float Anda = bFoco ? 10.f : 0.f, Pulsa = 0.5f + 0.5f * FMath::Sin(Relogio * 4.f); if (bFoco) { const FDKParada G[3] = { { 0, Brasa.Com(0.62f + 0.16f * Pulsa) }, { 0.6f, Brasa.Com(0.2f) }, { 1, Brasa.Com(0) } }; Pi.Degrade(I.X, I.Y, I.W, I.H, G); } else if (I.bLigado || bSobre) { const FDKParada G[2] = { { 0, Ouro.Com(0.2f) }, { 1, Ouro.Com(0) } }; Pi.Degrade(I.X, I.Y, I.W, I.H, G); }
		if (bFoco || I.bLigado) Pi.Ret(I.X, I.Y, 5, I.H, bFoco ? Claro : Ouro); FDKLetra L = Letra(EDKFonte::Metal, 30, bFoco ? Branco : I.bLigado ? Ouro : Creme.Com(0.82f), 0, bFoco ? 4 : 0); L.CorContorno = "#1a0606"; Pi.Texto(I.Texto, I.X + 20 + Anda + d, Cy + d, L); break;
	}
	case EDKEstilo::Barra:
	{
		const float V = Aj.Vol[I.Id - 40], Xb = I.X + 8 + (I.W - 16) * V; const FVector4f R(6, 6, 6, 6); Pi.Redondo(I.X, Cy - 6, I.W, 12, R, bFoco ? Claro : Bronze); Pi.Redondo(I.X + 1.5f, Cy - 4.5f, I.W - 3, 9, FVector4f(4, 4, 4, 4), "#120506"); Pi.Redondo(I.X + 1.5f, Cy - 4.5f, FMath::Max(9.f, Xb - I.X), 9, FVector4f(4, 4, 4, 4), Ouro);
		if (bFoco) Pi.Brilho(Xb - 9, Cy - 9, 18, 18, 2, 14, Brasa); Pi.Circulo(Xb, Cy, bFoco ? 13 : 11, "#1a0606"); Pi.Circulo(Xb, Cy, bFoco ? 11 : 9, bFoco ? Branco : Claro); break;
	}
	case EDKEstilo::Carta:
	{
		const int32 i = I.Id - 60; const dk::TipoTorre& T = dk::torres()[i]; const float Y = I.Y - 6 * DKCurva::Suave(Ergue[i]) + d; if (bFoco) Pi.Brilho(I.X, Y, I.W, I.H, 0, 30, "#ff4a3380"); Pi.Borda(I.X, Y, I.W, I.H, 2, bFoco ? Claro : Bronze);
		if (bFoco) Pi.Ret(I.X + 2, Y + 2, I.W - 4, I.H - 4, VinhoVivo); else { const FDKParada F[2] = { { 0, Vinho.Com(0) }, { 1, Vinho } }; Pi.Degrade(I.X + 2, Y + 2, I.W - 4, I.H - 4, F, false); }
		float Yb = Y + I.H - 14; Pi.Texto(FString::Printf(TEXT("%d lutas"), int32(T.andares.size())), Cx, Yb - 12, Letra(EDKFonte::BarlowForte, 18, "#d8b98a", 0.5f)); Yb -= 24.3f + 2; const float Tam = FMath::Min(28.f, 28.f * (I.W - 24) / Pi.Mede(I.Texto, Letra(EDKFonte::Metal, 28, Claro))); Pi.Texto(I.Texto, Cx, Yb - 15, Letra(EDKFonte::Metal, Tam, Claro, 0.5f)); Yb -= 30 + 8;
		const FDKParada Pedra[3] = { { 0, "#1b0f0d" }, { 0.45f, "#6d4a2c" }, { 1, "#1b0f0d" } }; auto Bloco = [&](float W) { Yb -= 28; Pi.Ret(Cx - W / 2, Yb, W, 28, "#0b0505"); Pi.Degrade(Cx - W / 2 + 1, Yb + 1, W - 2, 24, Pedra); };
		Bloco(132); for (int32 k = 0; k + 1 < int32(T.andares.size()); k++) Bloco(92); Yb -= 84; Pi.Ret(Cx - 56, Yb, 112, 84, Ouro); Pi.Ret(Cx - 54, Yb + 2, 108, 80, "#7a1206");
		if (Modo->Palco) if (UMaterialInterface* R = Modo->Palco->Retrato(Aj.P[0])) Pi.Foto(R, Cx - 54, Yb + 2, 108, 80, FBox2f(FVector2f(0, 0.037f), FVector2f(1, 0.963f)), 0.f); break;
	}
	}
}

/* ===== menu ===== */
void FDKTelas::DesenhaMenu(FDKPincel& Pi)
{
	const float W = Pi.Larg, Cx = W / 2; ADKPalco* Palco = Modo->Palco; const std::vector<dk::Ficha>& F = DK::Dados()->fichas; const bool bInicio = Etapa < 0;
	if (bInicio)
	{
		if (Palco) { Pi.Foto(Palco->Noite, 0, 0, W, 1080); for (int32 i = 1; i >= 0; i--) if (Palco->LFoto[i] > 0 && Palco->Fotos[i]) Pi.Foto(Palco->Fotos[i], Palco->XFoto[i], 0, Palco->LFoto[i], 1080, FBox2f(FVector2f(0.001f), FVector2f(0.999f))); /* Raff atrás, Boris na frente */ }
	}
	else
	{
		const FDKParada Base[4] = { { 0, "#8d1a10" }, { 0.38f, "#4a0c0a" }, { 0.72f, "#160507" }, { 1, "#070304" } }; Pi.Radial(0, 0, W, 1080, Cx, 496.8f, 0.46f * W, 810, Base);
		for (int32 i = 1; i >= 0; i--) { const int32 Q = MostraNoLado(i); const FDKCor T = LutaMontada() && i == 1 ? FDKCor(Modo->Luta->b.cfg.corMenu.c_str()) : Q < Elenco() ? FDKCor(F[Q].corMenu.c_str()) : Preto; const FDKParada L[3] = { { 0, T.Com(0.34f) }, { 0.75f, T.Com(0) }, { 1, T.Com(0) } }; Pi.Radial(0, 0, W, 1080, W * (i ? 0.8f : 0.2f), 648, 0.3f * W, 648, L); }
		const float L = Etapa == 3 ? Cx : (W - 490) / 2 + 40; if (Palco) for (int32 i = 0; i < 2; i++) if (Palco->LFoto[i] > 0) { const float T = L / Palco->LFoto[i] / 2; Pi.Foto(Palco->Fotos[i], i ? W - L : 0, 0, L, 1080, FBox2f(FVector2f(0.5f - T, 0), FVector2f(0.5f + T, 1))); }
	}
	if (Modo->Efeitos->Clarao > 0.02f) Pi.Ret(0, 0, W, 1080, Branco.Com(FMath::Min(1.f, Modo->Efeitos->Clarao)));
	const TArray<FDKItem> L = Itens(EDKJanela::Menu); const FDKLetra Dica = Letra(EDKFonte::Barlow, 18, Claro), Cap = Letra(EDKFonte::BarlowForte, 16, "#12060a", 0.5f);
	auto Dicas = [&]
	{
		using FPar = TPair<FString, FString>; const bool bPad = E->bControle; TArray<FPar> T; if (bPad) T = { FPar(TEXT("A"), TEXT("Escolher")), FPar(TEXT("B"), TEXT("Voltar")) }; else T = { FPar(TEXT("Setas"), TEXT("Mover")), FPar(TEXT("Enter"), TEXT("Escolher")), FPar(TEXT("Esc"), TEXT("Voltar")) };
		auto Larga = [&](const FPar& X) { return 19 + (bPad ? DKBotoes::Botao(nullptr, X.Key, 0, 0, MarcaPS()) : Pi.Mede(X.Key, Cap) + 14) + Pi.Mede(X.Value, Dica); }; float Tot = 0; for (const FPar& X : T) Tot += Larga(X); float X = Cx - Tot / 2;
		for (const FPar& K : T) { float x = X + 14; if (bPad) x += DKBotoes::Botao(&Pi, K.Key, x, 1049.5f, MarcaPS()); else { const float Wc = Pi.Mede(K.Key, Cap) + 14; Pi.Redondo(x, 1038, Wc, 23.6f, FVector4f(4, 4, 4, 4), Claro); Pi.Texto(K.Key, x + Wc / 2, 1049.8f, Cap); x += Wc; } Pi.Texto(K.Value, x + 5, 1049.5f, Dica); X += Larga(K); }
	};
	if (bInicio)
	{
		const FDKParada Esc[2] = { { 0, Preto.Com(0) }, { 1, Preto.Com(0.82f) } }; Pi.Degrade(0, 1018, W, 62, Esc, false); Dicas();
		// Logo esculpido em 2 linhas no topo esquerdo (estilo vulcânico metálico/dourado)
		FDKLetra T1 = Titulo(96, 5, 32, 0.5f); T1.Cor = FDKCor("#f0b84c"); T1.CorHalo = FDKCor("#ff4214"); T1.Contorno = 4.f; T1.CorContorno = FDKCor("#1c0704");
		FDKLetra T2 = Titulo(84, 5, 28, 0.5f); T2.Cor = FDKCor("#d98b2c"); T2.CorHalo = FDKCor("#ff360e"); T2.Contorno = 4.f; T2.CorContorno = FDKCor("#1c0704");
		Pi.Texto(TEXT("DARKATOS"), 285.f, 122.f, T1);
		Pi.Texto(TEXT("KOMBAT"), 285.f, 212.f, T2);
		// Linha metálica sutil separando o título dos botões de obsidiana
		const FDKParada Div[3] = { { 0, FDKCor("#d99a4e").Com(0.85f) }, { 0.65f, FDKCor("#7a4f17").Com(0.55f) }, { 1, FDKCor("#7a4f17").Com(0.0f) } };
		Pi.Degrade(56.f, 296.f, 460.f, 2.f, Div);
		for (const FDKItem& I : L) Item(Pi, I, EDKJanela::Menu);
		return;
	}
	/* faixas com os nomes */
	const float Wf = Cx - 1.5f * 150 - 34;
	for (int32 i = 0; i < 2; i++)
	{
		if (i == 1 && bEscolhaTorre && Etapa == 0) continue; const int32 Q = MostraNoLado(i); FString N = Nome(Q), S = TEXT("Pode vir qualquer um"); const dk::Ficha* X = LutaMontada() ? (i ? &Modo->Luta->b.cfg : &Modo->Luta->a.cfg) : Q < Elenco() ? &F[Q] : nullptr;
		if (X) { N = DK::Texto(X->nome); const std::string& H = !X->sopro.empty() ? X->sopro : !X->agarrao.empty() ? X->agarrao : X->trovao; S = FString::Printf(TEXT("%s. %s, %s, %s"), *DK::Texto(X->estilo), *DK::Texto(X->raio), *DK::Texto(H), *DK::Texto(X->especial)); }
		const FDKLetra T = Letra(EDKFonte::Barlow, 18, Claro, i); const float Alt = 24.3f * Pi.Quebra(S, Wf - 52, T).Num(), Topo = 1006 - 8 - Alt - 64 - 6, X0 = i ? W - Wf : 0; Pi.Anda(0, 0, AlfaFaixa[i]);
		Pi.Ret(X0, Topo, Wf, 2, Ouro); FDKParada G[3] = { { 0, Preto.Com(0.816f) }, { 0.7f, Preto.Com(0.627f) }, { 1, Preto.Com(0) } }; const FDKParada Gi[3] = { { 0, Preto.Com(0) }, { 0.3f, Preto.Com(0.627f) }, { 1, Preto.Com(0.816f) } }; if (i) Pi.Degrade(X0, Topo + 2, Wf, 1004 - Topo, Gi); else Pi.Degrade(X0, Topo + 2, Wf, 1004 - Topo, G);
		FDKLetra Nl = Letra(EDKFonte::Metal, 64, Claro, i); Nl.SombraY = 3; Nl.CorSombra = "#4a2206"; Pi.Texto(N, i ? W - 26 : 26, Topo + 6 + 32, Nl); Pi.Bloco(S, X0 + 26, Topo + 70, Wf - 52, 24.3f, T); Pi.Volta();
	}
	if (AlfaMoldura > 0.f)
	{
		Pi.Anda(0, 0, DKCurva::Suave(AlfaMoldura)); const FTransform2D T(0.9667f, FVector2D(Cx - 193.3f, 10)); const FDKParada O[1] = { { 0, Ouro } };
		Pi.Caminho("M4 58H128Q150 58 156 44M396 58H272Q250 58 244 44M160 58A40 40 0 0 1 240 58", T, {}, 2.9f, Ouro); Pi.Caminho("M172 58A28 28 0 0 1 228 58", T, {}, 1.93f, Ouro); Pi.Caminho("M200 2l5 15h-10zM176 8l11 11-9 5zM224 8l-11 11 9 5zM158 24l15 5-6 8zM242 24l-15 5 6 8zM200 34l12 24h-24z", T, O);
		Pi.Texto(TEXT("Darkatos Kombat"), Cx, 92, Titulo(56, 2, 18, 0.5f)); Pi.Texto(Etapa == 0 ? bDois ? TEXT("Jogador 1, escolha") : TEXT("Escolha seu lutador") : Etapa == 1 ? bDois ? TEXT("Jogador 2, escolha") : TEXT("Escolha o rival") : TEXT("Prepare a luta"), Cx, 137, Letra(EDKFonte::Metal, 26, Claro, 0.5f));
		if (Etapa < 2) { Moldura(Pi, Cx - 245, 157.8f, 490, 634); for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Celula && I.Id - 100 != Cur) Item(Pi, I, EDKJanela::Menu); for (const FDKItem& I : L) if (I.Id - 100 == Cur) Item(Pi, I, EDKJanela::Menu); }
		else if (Etapa == 2)
		{
			const FDKItem* U = L.FindByPredicate([](const FDKItem& I) { return I.Id == 210; }); Moldura(Pi, Cx - 245, 157.8f, 490, U->Y + 54 + 17 - 157.8f); const FDKLetra R = Letra(EDKFonte::Barlow, 18, Claro);
			for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Opcao) { Pi.Texto(I.Id == 200 ? TEXT("Quem usa o quê") : I.Id == 201 ? TEXT("Rounds") : I.Id == 202 ? TEXT("Tempo do round") : TEXT("Música de fundo"), I.X, I.Y - 14, R); }
			if (bDois) { FString S = Controles == TEXT("tt") ? TEXT("Jogador 1: W A S D, J soco, N chute, K rajada, L defesa, V ou Shift passo.\nJogador 2: setas e teclado numérico: 1 soco, 2 chute, 3 rajada, 4 defesa, 0 passo.") : Controles == TEXT("tc") ? TEXT("Jogador 1 no teclado.\nJogador 2 no controle.") : Controles == TEXT("ct") ? TEXT("Jogador 1 no controle.\nJogador 2 no teclado.") : Controles == TEXT("cc") ? TEXT("Jogador 1 no primeiro controle.\nJogador 2 no segundo.") : TEXT("Jogador 1 no segundo controle.\nJogador 2 no primeiro."); if (!E->Ligados()) S += TEXT("\nTem controle? Ligue e aperte um botão dele."); Pi.Bloco(S, Cx - 228, 251.1f, 456, 16.8f, Letra(EDKFonte::Barlow, 14, Claro)); }
			for (const FDKItem& I : L) if (I.Estilo != EDKEstilo::Rodape) Item(Pi, I, EDKJanela::Menu);
		}
		Pi.Ret(0, 1018, W, 62, "#070304e0"); Pi.Ret(0, 1018, W, 1, Bronze); Dicas(); float Xn = 22;
		for (const FDKItem& I : L) if (I.Estilo == EDKEstilo::Rodape) { Item(Pi, I, EDKJanela::Menu); if (I.Id == 300) Xn = I.X + I.W + 8; }
		if (!bDois && !bEscolhaTorre) Pi.Texto(DK::Texto(DK::Dados()->nivel(DK::Simples(Aj.Nivel))->nome), Xn + 39, 1049.5f, Letra(EDKFonte::Barlow, 20, Claro, 0.5f));
		Pi.Volta();
	}
	if (Etapa == 3) { const float K = DKCurva::Entra(FMath::Clamp(TempoVS / 0.3f, 0.f, 1.f)); FDKLetra T = Titulo(FMath::Min(432.f, 0.3f * W), 6, 60, 0.5f); T.CorHalo = "#ff3a1c"; Pi.Aumenta(3 - 2 * K, Cx, 475.2f, K); Pi.Texto(TEXT("VS"), Cx, 475.2f, T); Pi.Volta(); }
}

/* ===== torre ===== */
void FDKTelas::DesenhaTorre(FDKPincel& Pi)
{
	const float W = Pi.Larg, Cx = W / 2; const FDKParada Fundo[4] = { { 0, "#6b1408" }, { 0.45f, "#1c0605" }, { 0.8f, "#080203" }, { 1, "#080203" } }; auto PintaFundo = [&](TFunctionRef<float(float)> A) { Pi.Radial(0, 0, W, 1080, 0.3f * W, 0, 0.99f * W, 1527.4f, Fundo, A); }; PintaFundo([](float) { return 1.f; }); const TArray<FDKItem> L = Itens(EDKJanela::Torre);
	if (TelaTorre == 1)
	{
		Pi.Texto(TEXT("Escolha sua torre"), Cx, 240.4f, Titulo(70, 2, 0, 0.5f)); const FDKLetra R = Letra(EDKFonte::BarlowForte, 17, Claro, 0.5f); Pi.Texto(TEXT("Rounds"), Cx - 127, 754, R); Pi.Texto(TEXT("Tempo do round"), Cx + 127, 754, R); for (const FDKItem& I : L) Item(Pi, I, EDKJanela::Torre); return;
	}
	if (!Subida.ativa()) return;
	const float A = 150, Xt = Cx - 560 + 32.1f, Wt = 470.8f; const int32 N = Subida.total(); const std::vector<dk::Ficha>& F = DK::Dados()->fichas; auto Fichas = [&](const std::string& Id) { return DK::Dados()->ficha(Id); };
	const FDKParada Pedra[3] = { { 0, "#140a08" }, { 0.45f, "#4b3220" }, { 1, "#140a08" } }, Viva[3] = { { 0, "#3a0f08" }, { 0.45f, "#8a3414" }, { 1, "#3a0f08" } }; const float Base = 540 + (Sobe + 0.5f) * A;
	Pi.Ret(Xt - 23.5f, Base, Wt + 47, 8, "#7a5a3a"); Pi.Degrade(Xt - 23.5f, Base + 8, Wt + 47, 640, Pedra);
	auto Andar = [&](int32 f)
	{
		const bool bChefe = f == N - 1, bAtual = f == Subida.andar, bFoi = f < Subida.andar; const float Cy = 540 + (Sobe - f) * A, Y = Cy - A / 2, X = bChefe ? Xt - 14.1f : Xt, Wa = bChefe ? Wt + 28.2f : Wt; if (Y > 1080 || Y + A < 0) return;
		if (bAtual) Pi.Brilho(X, Y, Wa, A, 0, 34, Brasa); Pi.Ret(X, Y, Wa, A, "#0b0505"); Pi.Degrade(X + 2, Y + 2, Wa - 4, A - 9, bAtual ? Viva : Pedra); Pi.Ret(X, Y + A - 7, Wa, 7, "#7a5a3a"); if (bChefe) Pi.Ret(X, Y, Wa, 6, Ouro); if (bAtual) Pi.Borda(X + 2, Y + (bChefe ? 6 : 2), Wa - 4, A - 9 - (bChefe ? 4 : 0), 3, Claro);
		const float Xf = Xt + 10, Yf = Cy - 62.5f; Pi.Ret(Xf, Yf, 156.25f, 125, "#0b0505"); const bool bVeChefe = bChefe && bFotoChefe && (bAtual || bFoi); Pi.Ret(Xf + 2, Yf + 2, 152.25f, 121, bChefe && !bVeChefe ? "#8a1608" : "#3a0f0a");
		if (Modo->Palco) if (UMaterialInterface* R = Modo->Palco->Retrato(bChefe ? (bVeChefe ? TEXT("darkatos_") : TEXT("")) + DK::Texto(Subida.eu) : DK::Texto(Subida.rivais[f]), bFoi)) Pi.Foto(R, Xf + 2, Yf + 2, 152.25f, 121, FBox2f(FVector2f(0, 0), FVector2f(1, 1)), bChefe && !bVeChefe ? 0.f : bFoi ? 0.2f : 1.f);
		if (bFoi) Pi.Xis(Xf + 78, Cy, 38, 9, "#ff2a1c"); const FDKCor T = bAtual ? Branco : bFoi ? FDKCor("#a08c78") : FDKCor("#d8c2a0"); const FString Nm = bChefe ? FString(TEXT("Darkatos")) : DK::Texto(Fichas(Subida.rivais[f])->nome);
		const float Xn = Xf + 172, Cabe = X + Wa - 56 - Xn, Tam = FMath::Min(38.f, 38 * Cabe / Pi.Mede(Nm, Letra(EDKFonte::Metal, 38, T))); Pi.Texto(Nm, Xn, Cy - 13, Letra(EDKFonte::Metal, Tam, T)); Pi.Texto(bFoi ? FString(TEXT("Derrotado")) : bChefe ? FString(TEXT("Chefão")) : DK::Texto(DK::Dados()->nivel(Subida.t().andares[f])->nome), Xn, Cy + 20, Letra(EDKFonte::BarlowForte, 18, T));
		if (bChefe) Pi.Coroa(Xt + Wt - 32, Cy, 28, Ouro); else Pi.Texto(FString::FromInt(f + 1), Xt + Wt - 18, Cy, Letra(EDKFonte::Oswald, 28, Ouro, 1));
	};
	for (int32 f = 0; f < N; f++) if (f != Subida.andar) Andar(f); if (Subida.andar < N) Andar(Subida.andar);
	Pi.Corta(0, 0, Cx, 1080); PintaFundo([](float y) { return 1 - FMath::Clamp(FMath::Min(y, 1080 - y) / 129.6f, 0.f, 1.f); }); Pi.FimCorte(); // a torre some nas pontas de cima e de baixo
	/* texto ao lado, centrado na altura junto com os botões */
	const float X = Cx + 25, Col = FMath::Min(535.f, W - X - 20); const FString Eu = DK::Texto(Fichas(Subida.eu)->nome); const bool bGanhou = Subida.venceu(); const FString Tit = bGanhou ? FString(TEXT("Torre vencida!")) : DK::Texto(Subida.t().nome); const FDKLetra Lt = Titulo(70, 2, 0, 0), Lp = Letra(EDKFonte::BarlowForte, 24, Claro);
	float AltB = 0; for (const FDKItem& I : L) AltB = FMath::Max(AltB, I.Y + I.H - YBotoes); const float At = 70 * Pi.Quebra(Tit, Col, Lt).Num(); const FString Frase = bGanhou ? Eu + TEXT(" derrubou Darkatos e chegou ao topo.") : Subida.noChefe() ? FString(TEXT("Último andar")) : FString::Printf(TEXT("Andar %d de %d"), Subida.andar + 1, N);
	const FString Q = bGanhou ? Subida.quedas ? FString::Printf(TEXT("Caiu %d %s no caminho."), Subida.quedas, Subida.quedas == 1 ? TEXT("vez") : TEXT("vezes")) : FString(TEXT("Sem perder nenhuma luta!")) : Subida.quedas ? FString::Printf(TEXT("Quedas: %d"), Subida.quedas) : FString();
	const float Af = 30 * Pi.Quebra(Frase, Col, Lp).Num(); float Y = 540 - (At + 8 + Af + 8 + (bGanhou ? 0 : 54) + (Q.IsEmpty() ? 0 : 38) + AltB) / 2; Pi.Bloco(Tit, X, Y, Col, 70, Lt); Y += At + 8; Pi.Bloco(Frase, X, Y, Col, 30, Lp); Y += Af + 8;
	if (!bGanhou) { const FString R = Subida.noChefe() ? FString(TEXT("Darkatos")) : DK::Texto(Fichas(Subida.rivais[Subida.andar])->nome); FDKLetra V = Letra(EDKFonte::Metal, 40, Branco); const float Tot = Pi.Mede(Eu + TEXT(" contra ") + R, V); V.Tam = FMath::Min(40.f, 40 * Col / Tot); float x = X; x += Pi.Texto(Eu, x, Y + 23, V); V.Cor = Claro; x += Pi.Texto(TEXT(" contra "), x, Y + 23, V); V.Cor = Branco; Pi.Texto(R, x, Y + 23, V); Y += 54; }
	if (!Q.IsEmpty()) { Pi.Texto(Q, X, Y + 15, Lp); Y += 38; }
	const float Desce = Y - YBotoes; YBotoes = Y; for (FDKItem I : L) { I.Y += Desce; Item(Pi, I, EDKJanela::Torre); }
}

/* ===== janelas: pausa, opções e resultado ===== */
bool FDKTelas::TresTabelas() const { return !Modo->bPausado || Modo->Luta->op.dois; }
float FDKTelas::LargJanela(EDKJanela J) const { return J != EDKJanela::Painel ? 720.f : bAbaCombos || bAbaTreino ? 1580.f : TresTabelas() ? 2160.f : 1840.f; }
FDKTelas::FMedida FDKTelas::Medida(EDKJanela J)
{
	FMedida M; M.K = 1; const bool bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; M.W = LargJanela(J);
	if (bFinal) { float B = 0; for (const TCHAR* S : { *BotaoFim, TEXT("Trocar lutadores"), TEXT("Menu principal") }) B += FDKPincel::Mede(DK::Maiusculas(S), Letra(EDKFonte::Oswald, 20, Tinta)) + 58 + 16; M.W = FMath::Max(B - 16, FDKPincel::Mede(TextoFim, Letra(EDKFonte::Barlow, 18, Tinta))) + 56; }
	M.X = Larg / 2 - M.W / 2; M.H = Caixa(nullptr, nullptr, J, 0); M.K = FMath::Min3(1.f, (Larg - 32) / M.W, 1056 / M.H); M.Topo = bFinal ? 1080 - 43.2f - M.H : 540 - M.H / 2; return M;
}
float FDKTelas::Combos(FDKPincel* P, float X, float Y)
{
	const bool bLuta = !bMenu, bPad = VendoPad(), bPS = MarcaPS(), bNum = bLuta && Modo->Luta->op.dois && CombosDe == 1 && bTeclado[0] && bTeclado[1]; const dk::Ficha& F = bLuta ? Modo->Luta->l[CombosDe]->cfg : DK::Dados()->fichas[FMath::Min(this->P[0], Elenco() - 1)]; const dk::Estilo& S = DK::Dados()->estilos.at(F.golpes);
	if (P)
	{
		const FDKLetra A = Letra(EDKFonte::Barlow, 18, Creme), B = Letra(EDKFonte::BarlowForte, 18, Creme), T = Letra(EDKFonte::BarlowForte, 22, Ouro); float x = X; x += P->Texto(TEXT("Combos de "), x, Y + 12, A); x += P->Texto(DK::Texto(F.nome), x, Y + 12, B); P->Texto(TEXT(". Aperte cada botão enquanto o golpe anterior acerta."), x, Y + 12, A);
		auto Lista = [&](const std::vector<dk::Combo>& C, const TCHAR* Tit, float Xl, float Yl, float Wl) { P->Texto(Tit, Xl, Yl + 14, T); Yl += 28; for (const dk::Combo& K : C) { P->Texto(DK::Texto(K.nome), Xl + 4, Yl + 16, B); float Wt = 0; for (char c : K.cmd) Wt += Golpe(nullptr, c, 0, 0, bPad, bPS, bNum, Aj.bClassico) + 3; float xg = Xl + Wl - 4 - Wt; for (char c : K.cmd) xg += Golpe(P, c, xg, Yl + 16, bPad, bPS, bNum, Aj.bClassico) + 3; P->Ret(Xl, Yl + 32, Wl, 1, Fio); Yl += 34; } };
		const float Yl = Y + 32.3f; Lista(S.combos, TEXT("No chão"), X, Yl, 602.4f); Lista(S.ar, TEXT("No ar"), X + 636.4f, Yl, 547.6f); float Yr = Yl + 221; const float Xr = X + 636.4f; P->Texto(TEXT("Para inventar os seus"), Xr, Yr + 14, T); Yr += 28;
		const TPair<const char*, const TCHAR*> R[] = { { "sc", TEXT("Soco e chute: misture na ordem que quiser, até 5 golpes") }, { "fu", TEXT("Do 3º golpe em diante, jogam o rival para cima") }, { "tb", TEXT("Do 3º golpe em diante, jogam para baixo") }, { "k", F.usaKi ? TEXT("Fecha com ki (gasta um pouco)") : TEXT("Fecha com o olhar (gasta um pouco da concentração)") }, { "sc", TEXT("Com o rival voando, vai atrás e bate de novo (até 3 vezes)") } };
		for (const auto& Q : R) { float xg = Xr + 4; for (const char* c = Q.Key; *c; c++) xg += Golpe(P, *c, xg, Yr + 16, bPad, bPS, bNum, Aj.bClassico) + 3; P->Texto(Q.Value, FMath::Max(Xr + 4 + 78, xg) + 9, Yr + 16, Letra(EDKFonte::Barlow, 16, Creme)); P->Ret(Xr, Yr + 32, 547.6f, 1, Fio); Yr += 34; }
	}
	return 32.3f + 470;
}
float FDKTelas::Comandos(FDKPincel* P, float X, float Y, float W)
{
	const bool bPS = MarcaPS(), C = Aj.bClassico; const FString Ap = bPS ? TEXT("PlayStation") : TEXT("Xbox"), De = C ? TEXT("LB") : TEXT("RB"), So = C ? TEXT("RB") : TEXT("LB"), Ds = C ? TEXT("RT") : TEXT("LT"), M = C ? TEXT("LT") : TEXT("RT");
	const FTabela B = { TEXT("Básico"), { 0.42f, 0.2f, 0.38f }, { { TEXT("Ação"), TEXT("Teclado"), Ap }, { TEXT("Mover"), TEXT("W A S D"), TEXT("LS") }, { TEXT("Câmera"), TEXT(""), TEXT("RS") }, { TEXT("Soco e chute. Cada golpe que acerta abre um caminho: veja a aba Combos"), TEXT("J e N"), TEXT("X e B") }, { TEXT("Golpe esmagador (cima = alto, baixo = baixo)"), TEXT("segure J ou N"), TEXT("segure X ou B") },
		{ TEXT("Rajada. Segurada: laser contínuo dos olhos, que gasta muita concentração (Dedos), várias seguidas (Marcão), bola de fogo gigante (Boris), esfera que cresce na mão, andando (Raff) ou fênix de fogo (Mario)"), TEXT("K"), TEXT("Y") }, { TEXT("Passo. Segurado corre, gastando energia"), TEXT("Shift"), TEXT("A") }, { TEXT("Defesa (cima = alta, baixo = baixa)"), TEXT("L"), De }, { TEXT("Percepção: desvia dos golpes e joga os poderes para o lado, menos o Ultimate. Gasta energia"), TEXT("segure H"), TEXT("segure L3 (aperte o analógico)") }, { TEXT("Subir / descer"), TEXT("Espaço / C"), So + TEXT(" / ") + Ds }, { TEXT("Carregar ki ou concentrar (Dedos): enche a barra de energia"), TEXT("U"), M }, { TEXT("Pausa, com a lista de combos"), TEXT("Esc ou Tab"), TEXT("☰ ou CRUZ") }, { TEXT("Recomeçar o Treino"), TEXT("R"), TEXT("⧉") } } };
	const FTabela T = { TEXT("Técnicas"), { 0.42f, 0.16f, 0.17f, 0.25f }, { { TEXT("Golpe"), TEXT("Custo"), TEXT("Teclado"), Ap }, { TEXT("Ataque especial, com cena (Fúria de Aço, Final Flash, Tempestade Final, Meteoro Colossal, Purgatório Carmesim). No round que fecha a luta, vira Ultimate"), TEXT("5 barras, 1 por round"), TEXT("P"), M + TEXT(" + B") }, { TEXT("Raio especial"), TEXT("3 barras"), TEXT("I"), M + TEXT(" + Y") }, { TEXT("Habilidade: Sopro Congelante (Dedos), Agarrão (Marcão), Passo do Trovão (Boris), Arrastão (Raff) ou Passo da Brasa (Mario)"), TEXT("1 estoque"), TEXT("O"), M + TEXT(" + X") },
		{ TEXT("Dragon Dash: voa até o rival"), TEXT("energia"), TEXT("U + Shift"), M + TEXT(" + A") }, { TEXT("Z Burst Dash: surge atrás do rival"), TEXT("1 barra"), TEXT("U + Shift Shift"), M + TEXT(" + A A") }, { TEXT("Investida Desaparecedora"), TEXT("1 estoque e um pouco de ki"), TEXT("J + Shift juntos"), TEXT("X + A juntos") }, { TEXT("Perseguir o rival arremessado"), TEXT("energia"), TEXT("J ou N"), TEXT("X ou B") }, { TEXT("Z Counter: defesa no instante do golpe"), TEXT("energia"), TEXT("L"), De },
		{ TEXT("Super Contra-ataque: apanhando, na hora do golpe"), TEXT("grátis"), TEXT("W + J"), TEXT("↑ + X") }, { TEXT("Choque de socos: os dois atacam juntos. Aperte o botão que aparecer"), TEXT("grátis"), TEXT("o da tela"), TEXT("o da tela") }, { TEXT("Escapar do agarrão"), TEXT("grátis"), TEXT("J várias vezes"), TEXT("X várias vezes") }, { TEXT("Vingança: apanhando, a qualquer hora"), TEXT("2 estoques"), TEXT("F"), TEXT("R3 (aperte o analógico)") }, { TEXT("Transformação do Boris, sem estar apanhando. O raio vira Chamas Negras e a habilidade vira Puxão"), TEXT("3 estoques"), TEXT("F"), TEXT("R3 (aperte o analógico)") } } };
	const FTabela J = { TEXT("Jogador 2, com os dois no teclado"), { 0.5f, 0.5f }, { { TEXT("Ação"), TEXT("Teclado numérico") }, { TEXT("Mover"), TEXT("Setas") }, { TEXT("Soco, chute e rajada"), TEXT("1, 2 e 3") }, { TEXT("Passo"), TEXT("0") }, { TEXT("Defesa"), TEXT("4") }, { TEXT("Carregar ki ou concentrar"), TEXT("5") }, { TEXT("Raio especial"), TEXT("6") }, { TEXT("Habilidade"), TEXT("7") }, { TEXT("Percepção"), TEXT("8") }, { TEXT("Ataque especial"), TEXT("9") }, { TEXT("Subir e descer"), TEXT("+ e Enter") }, { TEXT("Vingança"), TEXT("vírgula (Del)") } } };
	if (!TresTabelas()) { const float V = W - 30; return FMath::Max(Tabela(P, B, X, Y, V * 0.45f, bPS), Tabela(P, T, X + V * 0.45f + 30, Y, V * 0.55f, bPS)); }
	const float U = (W - 52) / 100; return FMath::Max3(Tabela(P, B, X, Y, 35 * U, bPS), Tabela(P, T, X + 35 * U + 26, Y, 42 * U, bPS), Tabela(P, J, X + 77 * U + 52, Y, 23 * U, bPS));
}
/** título, conteúdo e botões de uma janela clara; devolve a altura inteira */
float FDKTelas::Caixa(FDKPincel* P, TArray<FDKItem>* L, EDKJanela J, float Topo)
{
	const bool bPainelJ = J == EDKJanela::Painel, bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; const float W = LargJanela(J), Px = 38, Py = bPainelJ ? 28 : bFinal ? 18 : 30; float X = Larg / 2 - W / 2 + Px, Wi = W - 2 * Px, Y = Topo + Py;
	auto Tit = [&](const FString& S, float Depois) { if (P) P->Texto(S, bFinal ? Larg / 2 : X, Y + 22, Titulo(44, 2, 0, bFinal ? 0.5f : 0.f)); Y += 46 + Depois; };
	auto Miudo = [&](int32 Id, float Xb, const FString& S, bool bLigado, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.X = Xb; I.Y = Y; I.W = FDKPincel::Mede(S, Letra(EDKFonte::BarlowForte, 18, Creme)) + 42; I.H = 38; I.Estilo = EDKEstilo::Miudo; I.Texto = S; I.bLigado = bLigado; I.Ok = Ok; if (L) L->Add(I); return I.W; };
	struct FBt { int32 Id; FString S; bool bLeve; TFunction<void()> Ok; }; auto Fila = [&](TArray<FBt> B, float Antes) { Y += Antes; TArray<float> Ws; float Tot = -16; for (const FBt& b : B) { Ws.Add(FDKPincel::Mede(DK::Maiusculas(b.S), Letra(EDKFonte::Oswald, 20, Creme)) + 58); Tot += Ws.Last() + 16; } float Xb = bFinal ? Larg / 2 - Tot / 2 : X; for (int32 i = 0; i < B.Num(); i++) { FDKItem I; I.Id = B[i].Id; I.X = Xb; I.Y = Y; I.W = Ws[i]; I.H = 55.6f; I.Estilo = B[i].bLeve ? EDKEstilo::Leve : EDKEstilo::Padrao; I.Texto = B[i].S; I.Ok = B[i].Ok; if (L) L->Add(I); Xb += Ws[i] + 16; } Y += 55.6f; };
	if (J == EDKJanela::Opcoes)
	{
		Tit(TEXT("Opções"), 18); static const TCHAR* N[] = { TEXT("Volume geral"), TEXT("Efeitos"), TEXT("Vozes"), TEXT("Música") }; const FDKLetra A = Letra(EDKFonte::Barlow, 20, Creme), V = Letra(EDKFonte::BarlowForte, 20, Creme, 1);
		for (int32 i = 0; i < 4; i++) { if (P) { P->Texto(N[i], X, Y + 21, A); P->Texto(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Aj.Vol[i] * 100)), X + Wi, Y + 21, V); } FDKItem I; I.Id = 40 + i; I.X = X + 144; I.Y = Y + 7; I.W = Wi - 214; I.H = 28; I.Estilo = EDKEstilo::Barra; I.Lado = [this, i](int32 d) { MexerVolume(i, Aj.Vol[i] + d * 0.05f); }; I.Ok = [] {}; if (L) L->Add(I); Y += 42; }
		Y += 4; if (P) P->Texto(TEXT("Imagem"), X, Y + 19, A); static const TCHAR* Q[] = { TEXT("Baixa"), TEXT("Média"), TEXT("Alta"), TEXT("Épica") }; float Xq = X + 144; for (int32 i = 0; i < 4; i++) Xq += Miudo(50 + i, Xq, Q[i], DKQualidade::Atual() == i, [this, i] { if (DKQualidade::Atual() != i) Modo->MudarQualidade(i); }) + 10; Y += 48;
		if (P) P->Texto(TEXT("Ki no treino"), X, Y + 19, A); auto Infinito = [this](bool b) { Aj.bKiInfinito = b; Aj.Guardar(); Modo->Luta->op.kiInfinito = b; }; Xq = X + 144; Xq += Miudo(54, Xq, TEXT("Gasta"), !Aj.bKiInfinito, [Infinito] { Infinito(false); }) + 10; Miudo(55, Xq, TEXT("Infinito"), Aj.bKiInfinito, [Infinito] { Infinito(true); }); Y += 38; // vale também para a concentração
		Fila({ { 46, TEXT("Pronto"), false, [this] { bOpcoes = false; } }, { 47, TEXT("Tela cheia"), true, [this] { Modo->TelaCheia(); } } }, 20);
	}
	else if (J == EDKJanela::Fim)
	{
		Tit(TituloFim, bFinal ? 4 : 12); const FDKLetra T = Letra(EDKFonte::Barlow, 18, Creme, bFinal ? 0.5f : 0.f); const float Wt = bFinal ? 2000 : Wi; if (P) P->Bloco(TextoFim, bFinal ? Larg / 2 - 1000 : X, Y, Wt, 24.3f, T); Y += 24.3f * FDKPincel::Quebra(TextoFim, Wt, T).Num();
		TArray<FBt> B = { { 30, BotaoFim, false, [this] { Revanche(); } } }; if (!bLutaDaTorre) B.Add({ 31, TEXT("Trocar lutadores"), true, [this] { AbrirMenu(0); } }); B.Add({ 32, TEXT("Menu principal"), true, [this] { AbrirMenu(-1); } }); Fila(B, bFinal ? 10 : 20);
	}
	else
	{
		if (P && Modo->bPausado) { const dk::Partida& Lu = *Modo->Luta; P->Texto(DK::Texto(Lu.a.cfg.nome) + TEXT(" contra ") + DK::Texto(Lu.b.cfg.nome), X + Wi, Y + 24, Letra(EDKFonte::Metal, 26, Creme.Com(0.8f), 1.f)); }
		Tit(TituloPainel, 10); if (P) { const FDKParada G[2] = { { 0, Ouro }, { 1, Ouro.Com(0.1f) } }; P->Degrade(X, Y, Wi, 2, G); } Y += 20;
		const float YAlto = Y, Coluna = 270, Vao = 50; float Yl = Y; auto Escolha = [&](int32 Id, const TCHAR* S, bool bLigado, TFunction<void()> Ok) { FDKItem I; I.Id = Id; I.X = X; I.Y = Yl; I.W = Coluna; I.H = 54; I.Estilo = EDKEstilo::Lateral; I.Texto = S; I.bLigado = bLigado; I.Ok = Ok; if (L) L->Add(I); Yl += 60; };
		Escolha(20, Modo->bPausado ? TEXT("Continuar") : TEXT("Voltar"), false, [this] { Continuar(); }); if (Modo->bPausado && Modo->Luta->treino) Escolha(18, TEXT("Testes"), bAbaTreino, [this] { bAbaTreino = true; bAbaCombos = false; });
		Escolha(10, TEXT("Combos"), bAbaCombos, [this] { bAbaCombos = true; bAbaTreino = false; }); Escolha(11, TEXT("Comandos"), !bAbaCombos && !bAbaTreino, [this] { bAbaCombos = bAbaTreino = false; });
		if (Modo->bPausado) { Escolha(21, TEXT("Opções"), false, [this] { AbrirOpcoes(); }); Escolha(22, bLutaDaTorre ? TEXT("Voltar à torre") : TEXT("Menu principal"), false, [this] { SairDaLuta(); }); }
		X += Coluna + Vao; Wi -= Coluna + Vao; const FDKLetra A = Letra(EDKFonte::Barlow, 18, Creme);
		auto Rotulo = [&](const TCHAR* S) { if (P) P->Texto(S, X, Y + 19, A); return X + FDKPincel::Mede(S, A) + 14; }; const TCHAR* Marca2 = MarcaPS() ? TEXT("PlayStation") : TEXT("Xbox");
		if (bAbaTreino)
		{
			using dk::Prova; const dk::Partida& Lu = *Modo->Luta; const dk::Ficha& F = Lu.l[LadoProva]->cfg; const bool bTrans = !F.transforma.empty(); float x2 = 0; const float Col = X + 190;
			auto Linha = [&](const TCHAR* S) { if (P) P->Texto(S, X, Y + 19, A); x2 = Col; };
			auto Testa = [&](Prova Q, const TCHAR* S) { const int32 N = static_cast<int32>(Q); x2 += Miudo(80 + N, x2, S, UltimaProva == N, [this, Q] { Provar(Q); }) + 10; };
			auto Escolhe = [&](int32 Id, int32& V, std::initializer_list<const TCHAR*> N) { int32 i = 0; for (const TCHAR* S : N) { x2 += Miudo(Id + i, x2, S, V == i, [this, &V, i] { V = i; dk::Partida& Q = *Modo->Luta; const dk::RivalTreino Era = Q.op.rival; UsarTreino(Q.op); if (Q.op.rival != Era) Q.mudarRival(Q.op.rival); }) + 10; i++; } Y += 48; };
			Linha(TEXT("Quem ataca")); for (int32 i = 0; i < 2; i++) x2 += Miudo(100 + i, x2, FString(i ? TEXT("Rival: ") : TEXT("Você: ")) + DK::Texto(Lu.l[i]->cfg.nome), LadoProva == i, [this, i] { LadoProva = i; }) + 10; Y += 48;
			Linha(bTrans ? TEXT("Cenas: normal") : TEXT("Ver a cena")); Testa(Prova::especial, TEXT("Ataque especial")); Testa(Prova::ultimate, TEXT("Ultimate (acaba a luta)")); if (bTrans) Testa(Prova::transformar, TEXT("Transformação")); Y += 48;
			if (bTrans) { Linha(TEXT("Transformado")); Testa(Prova::especialTrans, TEXT("Ataque especial")); Testa(Prova::ultimateTrans, TEXT("Ultimate (acaba a luta)")); Testa(Prova::transformado, TEXT("Já transformado")); Y += 48; }
			Linha(TEXT("Começar com")); Testa(Prova::choque, TEXT("Clash de raios")); Testa(Prova::socos, TEXT("Choque de socos")); if (bTrans) { Testa(Prova::chamas, F.soberano ? TEXT("Raio ilimitado") : TEXT("Chamas Negras")); Testa(Prova::puxao, F.soberano ? TEXT("Palma Sônica") : TEXT("Puxão")); if (F.soberano) Testa(Prova::mundo, TEXT("Volta ao Mundo")); } Y += 62;
			Linha(TEXT("O rival")); Escolhe(110, Aj.TreinoRival, { TEXT("Fica parado"), TEXT("Só defende"), TEXT("Solta raios"), TEXT("Luta") });
			Linha(TEXT("Rival no clash")); Escolhe(120, Aj.TreinoForca, { TEXT("Não aperta"), TEXT("Fraco"), TEXT("Normal"), TEXT("Forte") });
			Linha(TEXT("Velocidade")); Escolhe(130, Aj.TreinoVel, { TEXT("Normal"), TEXT("Metade"), TEXT("Bem lenta") });
			Linha(TEXT("Ki")); for (int32 i = 0; i < 2; i++) x2 += Miudo(140 + i, x2, i ? TEXT("Infinito") : TEXT("Gasta"), Aj.bKiInfinito == (i == 1), [this, i] { Aj.bKiInfinito = i == 1; Aj.Guardar(); Modo->Luta->op.kiInfinito = i == 1; }) + 10; Y += 38;
		}
		else if (bAbaCombos)
		{
			if (Modo->bPausado && Modo->Luta->op.dois) { float x2 = Rotulo(TEXT("Combos de:")); for (int32 i = 0; i < 2; i++) x2 += Miudo(12 + i, x2, FString::Printf(TEXT("J%d %s"), i + 1, *DK::Texto(Modo->Luta->l[i]->cfg.nome)), CombosDe == i, [this, i] { CombosDe = i; VerPad = PadDe[i] >= 0 ? 1 : 0; }) + 10; Y += 46; }
			float x2 = Rotulo(TEXT("Mostrar botões de:")); x2 += Miudo(14, x2, TEXT("Teclado"), !VendoPad(), [this] { VerPad = 0; }) + 10; Miudo(15, x2, Marca2, VendoPad(), [this] { VerPad = 1; }); Y += 46; Y += Combos(P, X, Y) - 8;
		}
		else { float x2 = Rotulo(TEXT("Controle:")); auto Usa = [this](bool b) { Aj.bClassico = b; Aj.Guardar(); for (dk::Entrada& En : Modo->Luta->entradas) En.classico = b; }; x2 += Miudo(16, x2, TEXT("Padrão"), !Aj.bClassico, [Usa] { Usa(false); }) + 10; Miudo(17, x2, TEXT("Clássico"), Aj.bClassico, [Usa] { Usa(true); }); if (P) { FString S; for (const FDKPad& Q : E->Pads) if (Q.C.ligado) S += (S.IsEmpty() ? TEXT("") : TEXT(", ")) + Q.Nome; FDKLetra D = Letra(EDKFonte::BarlowForte, 18, Creme); D.Lado = 1; P->Texto(S.IsEmpty() ? TEXT("Nenhum controle ligado") : TEXT("Ligado: ") + S, X + Wi, Y + 19, D); } Y += 46; Y += Comandos(P, X, Y, Wi); }
		Y = FMath::Max(Y, Yl - 6); if (P) P->Ret(X - Vao / 2, YAlto, 1, Y - YAlto, Fio);
	}
	return Y + Py - Topo;
}
void FDKTelas::DesenhaJanela(FDKPincel& Pi, EDKJanela J)
{
	const FMedida M = Medida(J); const bool bFinal = J == EDKJanela::Fim && Modo->Luta->cena && Modo->Luta->cena->final; const float K = J == Vista ? DKCurva::Sai(FMath::Min(TVista / 0.16f, 1.f)) : 1.f;
	if (!bFinal) { const FDKParada G[3] = { { 0, FDKCor("#0a0304").Com(0.82f * K) }, { 0.5f, FDKCor("#0a0304").Com(0.6f * K) }, { 1, FDKCor("#0a0304").Com(0.88f * K) } }; Pi.Degrade(0, 0, Pi.Larg, 1080, G, false); }
	Pi.Aumenta(M.K * (0.95f + 0.05f * K), Pi.Larg / 2, 540, K); const float X = M.X, Y = M.Topo, W = M.W, H = M.H; Pi.Brilho(X, Y, W, H, 4, 60, Preto); Pi.Ret(X - 2, Y - 2, W + 4, H + 4, Bronze);
	const FDKParada Fundo[3] = { { 0, "#34100d" }, { 0.35f, "#1b0908" }, { 1, "#0e0506" } }; Pi.Degrade(X, Y, W, H, Fundo, false); const FDKParada Luz[2] = { { 0, Brasa.Com(0.22f) }, { 1, Brasa.Com(0) } }; Pi.Radial(X, Y, W, FMath::Min(H, 260.f), X + 200, Y, 620, 260, Luz);
	Pi.Borda(X + 7, Y + 7, W - 14, H - 14, 1, Ouro.Com(0.5f)); for (int32 i = 0; i < 4; i++) { const float Xc = i & 1 ? X + W - 1 : X + 1, Yc = i & 2 ? Y + H - 1 : Y + 1; Pi.Roda(45, Xc, Yc); Pi.Ret(Xc - 9, Yc - 9, 18, 18, Bronze); Pi.Ret(Xc - 6, Yc - 6, 12, 12, Ouro); Pi.Volta(); }
	TArray<FDKItem> L; Caixa(&Pi, &L, J, M.Topo); for (const FDKItem& I : L) Item(Pi, I, J); Pi.Volta();
}

void FDKTelas::DesenhaEspera(FDKPincel& Pi)
{
	const float Cx = Pi.Larg / 2, W = 690, Feito = Modo->MaisFaltam > 0 ? 1.f - float(DKQualidade::Faltam()) / Modo->MaisFaltam : 1.f; const FDKParada Base[4] = { { 0, "#8d1a10" }, { 0.38f, "#4a0c0a" }, { 0.72f, "#160507" }, { 1, "#070304" } }; Pi.Radial(0, 0, Pi.Larg, 1080, Cx, 496.8f, 0.46f * Pi.Larg, 810, Base);
	Pi.Texto(TEXT("Darkatos Kombat"), Cx, 470, Titulo(110, 4, 22, 0.5f)); Pi.Texto(TEXT("Preparando os efeitos visuais. Demora só na primeira vez em cada PC."), Cx, 580, Letra(EDKFonte::Barlow, 28, Claro, 0.5f)); Pi.Ret(Cx - W / 2 - 2, 628, W + 4, 14, Bronze); Pi.Ret(Cx - W / 2, 630, W, 10, "#1a0606"); Pi.Ret(Cx - W / 2, 630, W * FMath::Clamp(Feito, 0.f, 1.f), 10, Ouro);
}

/** a ordem das camadas do original, de baixo para cima */
void FDKTelas::Desenha(FDKPincel& Pi)
{
	if (!Modo->bPronto) { DesenhaEspera(Pi); return; }
	if (TelaTorre) DesenhaTorre(Pi); else if (bMenu) DesenhaMenu(Pi);
	else
	{
		Placar.Fundo(Pi, *Modo); if (Modo->Efeitos->Clarao > 0.02f) Pi.Ret(0, 0, Pi.Larg, 1080, Branco.Com(FMath::Min(1.f, Modo->Efeitos->Clarao)));
		Placar.Desenha(Pi, *Modo); if (!Modo->bPausado) Placar.Cena(Pi, *Modo);
	}
	if (bPainel) DesenhaJanela(Pi, EDKJanela::Painel); if (bFim) DesenhaJanela(Pi, EDKJanela::Fim); if (!bMenu && Modo->bPausado) Placar.Cena(Pi, *Modo); if (bOpcoes) DesenhaJanela(Pi, EDKJanela::Opcoes);
	if (const float R = 3.f - float(FPlatformTime::Seconds() - E->AvisoEm); R > 0 && !E->Aviso.IsEmpty()) { const float Op = FMath::Min(1.f, R * 3), W = Pi.Mede(E->Aviso, Letra(EDKFonte::BarlowForte, 24, Branco)) + 56, X = Pi.Larg / 2 - W / 2, Alto = bMenu || Modo->bPausado ? 24 : 150; Pi.Redondo(X, Alto, W, 48, FVector4f(24, 24, 24, 24), Tinta.Com(0.9f * Op)); Pi.Texto(E->Aviso, Pi.Larg / 2, Alto + 24, Letra(EDKFonte::BarlowForte, 24, Branco.Com(Op), 0.5f)); }
	if (Modo->bMostraQuadros) { FDKLetra L = Letra(EDKFonte::BarlowForte, 24, "#99ff99", 0.5f, 4); Pi.Texto(FString::Printf(TEXT("%.0f quadros por segundo"), Modo->Quadros), Pi.Larg / 2, 118, L); }
}
