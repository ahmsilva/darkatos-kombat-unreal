#include "DKVisual.h"

FDKLetra DKVisual::Letra(EDKFonte F, float Tam, const FDKCor& C, float Lado, float Contorno, float Espaco)
{
	FDKLetra L; L.Fonte = F; L.Tam = Tam; L.Cor = C; L.Lado = Lado; L.Contorno = Contorno; L.CorContorno = Noite; L.Espaco = Espaco; return L;
}

void DKVisual::Lasca(FDKPincel& P, float X, float Y, float W, float H, const FDKCor& C) { P.Inclina(Pende, Y + H / 2); P.Ret(X, Y, W, H, C); P.Volta(); }

void DKVisual::Vazada(FDKPincel& P, float X, float Y, float W, float H, float Es, const FDKCor& Beira, const FDKCor& Dentro)
{
	P.Inclina(Pende, Y + H / 2); P.Ret(X, Y, W, H, Beira); P.Ret(X + Es, Y + Es, W - 2 * Es, H - 2 * Es, Dentro); P.Volta();
}

void DKVisual::Acesa(FDKPincel& P, float X, float Y, float W, float H, float Relogio, bool bSome)
{
	const float Pulsa = 0.5f + 0.5f * FMath::Sin(Relogio * 3.5f), Fim = bSome ? 0.7f : 1.f;
	P.Inclina(Pende, Y + H / 2); P.Brilho(X, Y, W * (bSome ? 0.72f : 1.f), H, 0, FMath::Min(34.f, H * 0.5f), Brasa.Com(0.4f + 0.2f * Pulsa));
	if (bSome) { const FDKParada G[4] = { { 0, Sangue }, { 0.42f, Brasa }, { 0.68f, Rubro }, { 1, Rubro.Com(0) } }; P.Degrade(X, Y, W, H, G); }
	else { const FDKParada G[3] = { { 0, Sangue }, { 0.6f, Brasa }, { 1, Rubro } }; P.Degrade(X, Y, W, H, G); }
	P.Ret(X, Y, W * (bSome ? 0.6f : 1.f), 2, Branco.Com(0.35f));
	/* o reflexo corre só por dentro da placa */
	const float Lr = FMath::Min(90.f, W * 0.3f), U = FMath::Fmod(Relogio, 2.6f) / 0.9f; if (U < 1.f)
	{
		const float De = X - Lr + (W * Fim + Lr) * U, A = FMath::Max(De, X), B = FMath::Min(De + Lr, X + W * Fim), F = 0.32f * FMath::Sin(U * UE_PI);
		if (B > A) { const FDKParada R[3] = { { 0, Branco.Com(0) }, { 0.5f, Branco.Com(F) }, { 1, Branco.Com(0) } }; P.Degrade(A, Y, B - A, H, R); }
	}
	P.Volta();
}

float DKVisual::Dito(FDKPincel& P, const FString& S, float X, float Yc, const FDKLetra& L) { P.Inclina(PendeLetra, Yc); const float W = P.Texto(S, X, Yc, L); P.Volta(); return W; }

void DKVisual::Quadro(FDKPincel& P, float X, float Y, float W, float H)
{
	P.Brilho(X, Y, W, H, 4, 60, Preto.Com(0.9f)); P.Ret(X - 1, Y - 1, W + 2, H + 2, Fio);
	const FDKParada Fundo[3] = { { 0, Aco2 }, { 0.3f, Aco }, { 1, Noite } }; P.Degrade(X, Y, W, H, Fundo, false);
	const float Al = FMath::Min(H, 260.f); const FDKParada Luz[2] = { { 0, Brasa.Com(0.2f) }, { 1, Brasa.Com(0) } }; P.Radial(X, Y, W, Al, X + FMath::Min(160.f, W * 0.3f), Y, FMath::Min(700.f, W * 0.7f), Al, Luz);
	const FDKParada Risco[3] = { { 0, Brasa }, { 0.5f, Sangue }, { 1, Sangue.Com(0) } }; P.Degrade(X, Y, W, 4, Risco);
	const float C = FMath::Min(46.f, H * 0.12f); const FVector2f Canto[3] = { { X + W - C, Y }, { X + W, Y }, { X + W, Y + C } }; P.Forma(Canto, Brasa);
}

void DKVisual::Logo(FDKPincel& P, float X, float Yc, float K, float Lado)
{
	FDKLetra M = Letra(EDKFonte::Metal, 150 * K, Osso, 0, 3 * K); M.CorContorno = "#1a0703"; M.Halo = 10 * K; M.CorHalo = Brasa;
	const FString Nome = TEXT("DARKATOS"), Baixo = TEXT("KOMBAT"); const float W = FDKPincel::Mede(Nome, M), X0 = X - W * Lado, Cx = X0 + W / 2;
	const FDKParada Luz[3] = { { 0, Brasa.Com(0.38f) }, { 0.45f, Brasa.Com(0.14f) }, { 1, Brasa.Com(0) } }; P.Radial(X0 - 140 * K, Yc - 190 * K, W + 280 * K, 380 * K, Cx, Yc, W / 2 + 140 * K, 190 * K, Luz);
	P.Brilho(X0 + 40 * K, Yc - 34 * K, W - 80 * K, 68 * K, 0, 80 * K, Brasa.Com(0.62f)); P.Texto(Nome, X0, Yc, M); // o brilho é uma mancha só, macia
	/* a segunda linha se abre até tomar 60% da primeira, com um risco de cada lado */
	FDKLetra O = Letra(EDKFonte::Teko, 42 * K, Brasa, 0, 2 * K); O.CorContorno = "#1a0703"; float Wl = 0; for (TCHAR C : Baixo) Wl += FDKPincel::Mede(FString::Chr(C), O); const float Vl = FMath::Max(0.f, (W * 0.58f - Wl) / (Baixo.Len() - 1)); // letra por letra: o Unreal não abre o espaço sozinho
	const float Y = Yc + 108 * K, Wk = Wl + Vl * (Baixo.Len() - 1), Xk = Cx - Wk / 2, Vao = 24 * K; float Xl = Xk; for (TCHAR C : Baixo) Xl += Dito(P, FString::Chr(C), Xl, Y, O) + Vl;
	const FDKParada E[2] = { { 0, Brasa.Com(0) }, { 1, Brasa } }, D[2] = { { 0, Brasa }, { 1, Brasa.Com(0) } }; P.Degrade(X0, Y - 1.5f * K, Xk - X0 - Vao, 3 * K, E); P.Degrade(Xk + Wk + Vao, Y - 1.5f * K, X0 + W - Xk - Wk - Vao, 3 * K, D);
}

void DKVisual::Cabecalho(FDKPincel& P, const FString& S, float Cx, float Yc)
{
	const FDKLetra L = Letra(EDKFonte::Teko, 36, Osso, 0.5f, 0, 60); const float W = FMath::Max(840.f, FDKPincel::Mede(S, L) + 260); const FDKParada G[4] = { { 0, Noite.Com(0) }, { 0.2f, Noite.Com(0.85f) }, { 0.8f, Noite.Com(0.85f) }, { 1, Noite.Com(0) } }; P.Inclina(Pende, Yc); P.Degrade(Cx - W / 2, Yc - 28, W, 56, G); P.Volta();
	const FDKParada R[3] = { { 0, Brasa.Com(0) }, { 0.5f, Brasa }, { 1, Brasa.Com(0) } }; P.Degrade(Cx - W * 0.3f, Yc + 27, W * 0.6f, 2, R); Dito(P, S, Cx, Yc, L);
}
