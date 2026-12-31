#include "DKBotoes.h"

namespace { const TCHAR* Nomes[] = { TEXT("CRUZ↓"), TEXT("CRUZ←"), TEXT("CRUZ→"), TEXT("CRUZ"), TEXT("LB"), TEXT("RB"), TEXT("LT"), TEXT("RT"), TEXT("LS"), TEXT("RS"), TEXT("L3"), TEXT("R3"), TEXT("A"), TEXT("B"), TEXT("X"), TEXT("Y"), TEXT("↑"), TEXT("↓"), TEXT("☰"), TEXT("⧉") }; }

float DKBotoes::Botao(FDKPincel* P, const FString& Q, float X, float Yc, bool bPS)
{
	FDKLetra L; L.Fonte = EDKFonte::RajdhaniForte; L.Tam = 17; L.Lado = 0.5f; FDKCor Fundo("#2b2b33"); FString T = Q; float W = 26, H = 26; int32 Tipo = 0; // 0 redondo, 1 ombro, 2 gatilho, 3 alavanca, 4 cruz
	if (Q == TEXT("A")) { if (bPS) { T = TEXT("✕"); L.Cor = "#8fb4ff"; } else Fundo = "#107c10"; }
	else if (Q == TEXT("B")) { if (bPS) { T = TEXT("○"); L.Cor = "#ff7b7b"; } else Fundo = "#d13438"; }
	else if (Q == TEXT("X")) { if (bPS) { T = TEXT("□"); L.Cor = "#f59ad6"; } else Fundo = "#0f6cbd"; }
	else if (Q == TEXT("Y")) { if (bPS) { T = TEXT("△"); L.Cor = "#4fe0b8"; } else { Fundo = "#ffc20e"; L.Cor = "#17142b"; } }
	else if (Q == TEXT("LB") || Q == TEXT("RB")) { Tipo = 1; W = 36; H = 22; L.Tam = 15; if (bPS) T = Q.Left(1) + TEXT("1"); }
	else if (Q == TEXT("LT") || Q == TEXT("RT")) { Tipo = 2; W = 32; L.Tam = 15; if (bPS) T = Q.Left(1) + TEXT("2"); }
	else if (Q == TEXT("LS") || Q == TEXT("RS") || Q == TEXT("L3") || Q == TEXT("R3")) { Tipo = 3; L.Tam = 14; T = Q.Left(1); }
	else if (Q == TEXT("↑") || Q == TEXT("↓")) { Tipo = 3; L.Tam = 14; }
	else if (Q.StartsWith(TEXT("CRUZ"))) Tipo = 4;
	else { L.Tam = 13; if (bPS) { T = Q == TEXT("☰") ? TEXT("Options") : TEXT("Create"); Tipo = 1; W = FDKPincel::Mede(T, L) + 14; H = 22; } }
	if (!P) return W;
	const float Cx = X + W / 2, Y = Yc - H / 2;
	if (Tipo == 0) { P->Circulo(Cx, Yc, 13, Fundo.Mistura("#000000", 0.27f)); P->Circulo(Cx, Yc - 1, 12.6f, Fundo.Mistura("#ffffff", 0.25f)); P->Circulo(Cx, Yc + 0.2f, 12.2f, Fundo); }
	else if (Tipo == 1 || Tipo == 2) { const FVector4f R = Tipo == 1 ? FVector4f(10, 10, 4, 4) : FVector4f(12, 12, 5, 5); P->Redondo(X, Y, W, H, R, Fundo.Mistura("#000000", 0.27f)); P->Redondo(X, Y, W, H - 2, R, Fundo.Mistura("#ffffff", 0.25f)); P->Redondo(X, Y + 2, W, H - 4, R, Fundo); }
	else if (Tipo == 3) { if (Q.EndsWith(TEXT("3"))) P->Anel(Cx, Yc, 14, 2, "#ff4a5c"); P->Circulo(Cx, Yc, 13, "#1b1b22"); P->Circulo(Cx, Yc, 10, "#4a4a55"); }
	else { P->Redondo(X, Y, W, H, FVector4f(4, 4, 4, 4), Fundo); P->Ret(Cx - 4.5f, Y + 3, 9, 20, "#1b1b22"); P->Ret(X + 3, Yc - 4.5f, 20, 9, "#1b1b22"); const TCHAR Lado = Q.Len() > 4 ? Q[4] : TEXT('↑'); if (Lado == TEXT('←')) P->Seta(Cx - 8, Yc, 8, 0, "#ff4a5c"); else if (Lado == TEXT('→')) P->Seta(Cx + 8, Yc, 8, 1, "#ff4a5c"); else if (Lado == TEXT('↓')) P->Seta(Cx, Yc + 8, 8, 3, "#ff4a5c"); else P->Seta(Cx, Yc - 8, 8, 2, "#ff4a5c"); return W; }
	P->Texto(T, Cx, Yc, L); return W;
}

float DKBotoes::Frase(FDKPincel* P, const FString& S, float X, float Yc, const FDKLetra& L, bool bPS)
{
	const float X0 = X; FString Trecho; auto Solta = [&] { if (!Trecho.IsEmpty()) { X += P ? P->Texto(Trecho, X, Yc, L) : FDKPincel::Mede(Trecho, L); Trecho.Reset(); } };
	auto Junto = [&S](int32 i) { return S.IsValidIndex(i) && FChar::IsAlnum(S[i]); };
	for (int32 i = 0; i < S.Len();)
	{
		const TCHAR* Achou = nullptr; for (const TCHAR* N : Nomes) { const int32 T = FCString::Strlen(N); if (S.Mid(i, T).Equals(N, ESearchCase::CaseSensitive) && !Junto(i - 1) && !Junto(i + T)) { Achou = N; break; } }
		if (Achou) { Solta(); X += Botao(P, Achou, X, Yc, bPS); i += FCString::Strlen(Achou); } else Trecho += S[i++];
	}
	Solta(); return X - X0;
}
