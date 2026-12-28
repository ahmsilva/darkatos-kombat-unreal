#include "DKPincel.h"
#include "SlateMaterialBrush.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

/* ===== cor ===== */
FDKCor::FDKCor(const char* H)
{
	if (*H == '#') H++;
	auto D = [](char C) { return C <= '9' ? C - '0' : (C | 32) - 'a' + 10; };
	const int32 N = FCStringAnsi::Strlen(H); float V[4] = { 0, 0, 0, 1 };
	if (N <= 4) for (int32 i = 0; i < N; i++) V[i] = D(H[i]) / 15.f; else for (int32 i = 0; i < N / 2; i++) V[i] = (D(H[i * 2]) * 16 + D(H[i * 2 + 1])) / 255.f;
	R = V[0]; G = V[1]; B = V[2]; A = V[3];
}
FDKCor FDKCor::Mistura(const FDKCor& O, float K) const
{
	const float a = FMath::Lerp(A, O.A, K); if (a <= 0.f) return FDKCor(R, G, B, 0.f);
	auto M = [&](float x, float y) { return FMath::Lerp(x * A, y * O.A, K) / a; }; return FDKCor(M(R, O.R), M(G, O.G), M(B, O.B), a);
}
FLinearColor FDKCor::Linear() const
{
	auto V = [](float c) { c = FMath::Clamp(c, 0.f, 1.f); return c <= 0.04045f ? c / 12.92f : FMath::Pow((c + 0.055f) / 1.055f, 2.4f); };
	return FLinearColor(V(R), V(G), V(B), A);
}
namespace
{
	FDKCor NoPonto(TArrayView<const FDKParada> P, float V)
	{
		if (V <= P[0].Onde) return P[0].Cor;
		for (int32 i = 1; i < P.Num(); i++) if (V <= P[i].Onde) return P[i - 1].Cor.Mistura(P[i].Cor, (V - P[i - 1].Onde) / FMath::Max(1e-6f, P[i].Onde - P[i - 1].Onde));
		return P.Last().Cor;
	}
	TUniquePtr<FDKTintas> GTintas;
	const TCHAR* Arquivos[4] = { TEXT("MetalMania-Regular.ttf"), TEXT("Teko-Bold.ttf"), TEXT("Rajdhani-SemiBold.ttf"), TEXT("Rajdhani-Bold.ttf") };
	/* cada letra tem o seu tamanho dentro do quadro: Escala iguala todas, Altura é a linha dela e Desce leva o meio das maiúsculas para o meio da linha */
	const float Escala[4] = { 1.f, 1.24f, 0.9f, 0.9f }, Altura[4] = { 0.942f + 0.296f, 1.24f * (0.958f + 0.475f), 0.9f * (0.93f + 0.346f), 0.9f * (0.93f + 0.346f) }, Desce[4] = { 0.f, 1.24f * 0.08f, 0.9f * 0.029f, 0.9f * 0.029f };
	/* as letras são pedidas no dobro do tamanho e desenhadas pela metade: assim o contorno pode ter meio ponto */
	FSlateFontInfo Letra(const FDKLetra& L, float Contorno, const FLinearColor& Cor)
	{
		const FDKTintas& T = FDKTintas::Pega(); const int32 i = int32(L.Fonte); const float Pt = L.Tam * 1.5f * Escala[i];
		FSlateFontInfo F = T.Fontes[i] ? FSlateFontInfo(T.Fontes[i], Pt) : FCoreStyle::GetDefaultFontStyle("Bold", Pt);
		F.LetterSpacing = FMath::RoundToInt(L.Espaco); F.OutlineSettings = FFontOutlineSettings(FMath::RoundToInt(Contorno), Cor); return F;
	}
}

float DKCurva::Bezier(float X, float X1, float Y1, float X2, float Y2)
{
	if (X <= 0.f) return 0.f; if (X >= 1.f) return 1.f;
	auto B = [](float t, float a, float b) { const float u = 1 - t; return 3 * u * u * t * a + 3 * u * t * t * b + t * t * t; };
	float A = 0.f, C = 1.f; for (int32 i = 0; i < 18; i++) { const float M = (A + C) / 2; (B(M, X1, X2) < X ? A : C) = M; }
	return B((A + C) / 2, Y1, Y2);
}

/* ===== letras e materiais ===== */
FDKTintas& FDKTintas::Pega() { if (!GTintas) GTintas.Reset(new FDKTintas()); return *GTintas; }
void FDKTintas::Larga() { GTintas.Reset(); }
FDKTintas::FDKTintas()
{
	bFontes = true;
	for (int32 i = 0; i < 4; i++)
	{
		const FString A = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Fontes") / Arquivos[i]);
		if (IFileManager::Get().FileExists(*A)) Fontes[i] = MakeShared<FCompositeFont>(FName(Arquivos[i]), A, EFontHinting::None, EFontLoadingPolicy::LazyLoad); else bFontes = false;
		const FString R = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Fontes/BarlowCondensed-Bold.ttf")); // o que faltar nela (o º, por exemplo) sai nesta
		if (Fontes[i] && IFileManager::Get().FileExists(*R)) { const TSharedRef<FCompositeFont> C = MakeShared<FCompositeFont>(*Fontes[i]); C->FallbackTypeface.Typeface.AppendFont(TEXT("Reserva"), R, EFontHinting::None, EFontLoadingPolicy::LazyLoad); Fontes[i] = C; }
	}
	UE_LOG(LogTemp, Display, TEXT("Darkatos: letras das telas: %s"), bFontes ? TEXT("as quatro abertas") : TEXT("faltou alguma, usando a do Unreal"));
	Tinta = Para(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Tinta.M_Tinta"))); Riscos = Para(LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materiais/M_Riscos.M_Riscos")));
}
TSharedPtr<FSlateBrush> FDKTintas::Para(UMaterialInterface* M)
{
	if (!M) return nullptr;
	if (const TSharedPtr<FSlateBrush>* B = Outros.Find(M)) return *B;
	Mats.AddUnique(M); return Outros.Add(M, MakeShared<FSlateMaterialBrush>(*M, FVector2f(64, 64)));
}
void FDKTintas::AddReferencedObjects(FReferenceCollector& C) { C.AddReferencedObjects(Mats); }

/* ===== folha ===== */
FDKPincel::FDKPincel(const FGeometry& InG, FSlateWindowElementList& InL, int32 InCamada) : Camada(InCamada), G(InG), L(InL)
{
	const FVector2f T = G.GetLocalSize(); E = FMath::Max(0.01f, T.Y / Alt); Larg = T.X / E; Pilha.Add({ FTransform2D(), 1.f });
}
void FDKPincel::Entra(const FTransform2D& T, float Alfa) { const FPonto P = Pilha.Last(); Pilha.Add({ T.Concatenate(P.T), P.Alfa * Alfa }); }
void FDKPincel::Inclina(float Graus, float Yc, float Alfa) { const float K = FMath::Tan(FMath::DegreesToRadians(Graus)); Entra(FTransform2D(FMatrix2x2(1.f, 0.f, K, 1.f), FVector2D(-K * Yc, 0)), Alfa); }
void FDKPincel::Aumenta(float K, float Xc, float Yc, float Alfa) { Entra(FTransform2D(K, FVector2D(Xc * (1 - K), Yc * (1 - K))), Alfa); }
void FDKPincel::Roda(float Graus, float Xc, float Yc, float Alfa)
{
	const float R = FMath::DegreesToRadians(Graus), C = FMath::Cos(R), S = FMath::Sin(R);
	Entra(FTransform2D(FMatrix2x2(C, S, -S, C), FVector2D(Xc - Xc * C + Yc * S, Yc - Xc * S - Yc * C)), Alfa);
}
float FDKPincel::Pixel() const { float a, b, c, d; Pilha.Last().T.GetMatrix().GetMatrix(a, b, c, d); return 1.f / FMath::Max(0.01f, E * G.Scale * FMath::Sqrt(FMath::Abs(a * d - b * c))); }
void FDKPincel::Ponto(const FVector2f& P, const FDKCor& C)
{
	const FPonto& T = Pilha.Last(); const FVector2D Q = T.T.TransformPoint(FVector2D(P)) * E;
	Vert.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(), FVector2f(Q), FVector4f(C.R, C.G, C.B, C.A * T.Alfa), FVector2f::ZeroVector, FColor::White));
}
void FDKPincel::Despeja()
{
	if (Ind.Num() && Agora) FSlateDrawElement::MakeCustomVerts(L, Camada++, FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Agora), Vert, Ind, nullptr, 0, 0);
	Vert.Reset(); Ind.Reset();
}
void FDKPincel::Corta(float X, float Y, float W, float H)
{
	Despeja(); const FVector2D A = Pilha.Last().T.TransformPoint(FVector2D(X, Y)) * E, B = Pilha.Last().T.TransformPoint(FVector2D(X + W, Y + H)) * E;
	L.PushClip(FSlateClippingZone(G.ToPaintGeometry(FVector2f(B - A), FSlateLayoutTransform(FVector2f(A)))));
}
void FDKPincel::FimCorte() { Despeja(); L.PopClip(); }

/* ===== formas ===== */
template<class F> void FDKPincel::Grade(const TArray<float, TInlineAllocator<40>>& Xs, const TArray<float, TInlineAllocator<40>>& Ys, F Cor)
{
	Usa(FDKTintas::Pega().Tinta.Get()); const int32 B = Vert.Num(), N = Xs.Num();
	for (int32 j = 0; j < Ys.Num(); j++) for (int32 i = 0; i < N; i++) { FDKCor C = Cor(Xs[i], Ys[j]); if (i == 0 || j == 0 || i == N - 1 || j == Ys.Num() - 1) C.A = 0.f; Ponto(FVector2f(Xs[i], Ys[j]), C); }
	for (int32 j = 0; j + 1 < Ys.Num(); j++) for (int32 i = 0; i + 1 < N; i++) { const int32 a = B + j * N + i; Tri(a, a + 1, a + N); Tri(a + 1, a + N + 1, a + N); }
}
void FDKPincel::Ret(float X, float Y, float W, float H, const FDKCor& C) { if (W <= 0.f || H <= 0.f || C.A <= 0.f) return; const float f = FMath::Min3(Pixel() * 0.5f, W / 2, H / 2); Grade({ X - f, X + f, X + W - f, X + W + f }, { Y - f, Y + f, Y + H - f, Y + H + f }, [&](float, float) { return C; }); }
void FDKPincel::Borda(float X, float Y, float W, float H, float Es, const FDKCor& C) { Ret(X, Y, W, Es, C); Ret(X, Y + H - Es, W, Es, C); Ret(X, Y + Es, Es, H - 2 * Es, C); Ret(X + W - Es, Y + Es, Es, H - 2 * Es, C); }
void FDKPincel::Degrade(float X, float Y, float W, float H, TArrayView<const FDKParada> P, bool bDeitado)
{
	if (W <= 0.f || H <= 0.f) return;
	const float f = FMath::Min3(Pixel() * 0.5f, W / 2, H / 2); const float O = bDeitado ? X : Y, T = bDeitado ? W : H; TArray<float, TInlineAllocator<40>> A = { O - f, O + f }, B;
	for (const FDKParada& S : P) if (const float V = O + T * S.Onde; V > A.Last() + f && V < O + T - 2 * f) A.Add(V);
	A.Add(O + T - f); A.Add(O + T + f); if (bDeitado) B = { Y - f, Y + f, Y + H - f, Y + H + f }; else B = { X - f, X + f, X + W - f, X + W + f };
	if (bDeitado) Grade(A, B, [&](float x, float) { return NoPonto(P, (x - X) / W); }); else Grade(B, A, [&](float, float y) { return NoPonto(P, (y - Y) / H); });
}
void FDKPincel::Radial(float X, float Y, float W, float H, float Cx, float Cy, float Rx, float Ry, TArrayView<const FDKParada> P, TFunctionRef<float(float)> AlfaY)
{
	const float f = Pixel() * 0.5f; TArray<float, TInlineAllocator<40>> Xs = { X - f }, Ys = { Y - f }; const int32 N = FMath::Clamp(FMath::CeilToInt(FMath::Max(W, H) / 14.f), 10, 37);
	for (int32 i = 0; i <= N; i++) { Xs.Add(FMath::Lerp(X + f, X + W - f, float(i) / N)); Ys.Add(FMath::Lerp(Y + f, Y + H - f, float(i) / N)); }
	Xs.Add(X + W + f); Ys.Add(Y + H + f); Grade(Xs, Ys, [&](float x, float y) { return NoPonto(P, FMath::Sqrt(FMath::Square((x - Cx) / Rx) + FMath::Square((y - Cy) / Ry))).Com(AlfaY(y)); });
}
void FDKPincel::Brilho(float X, float Y, float W, float H, float Espalha, float Borra, const FDKCor& C)
{
	X -= Espalha; Y -= Espalha; W += 2 * Espalha; H += 2 * Espalha; const float S = Borra * 0.5f * UE_SQRT_2;
	auto Erf = [](float x) { const float a = FMath::Abs(x), t = 1.f + a * (0.278393f + a * (0.230389f + a * (0.000972f + a * 0.078108f))); const float v = 1.f - 1.f / (t * t * t * t); return x < 0 ? -v : v; };
	auto Eixo = [&](float O, float T) { TArray<float, TInlineAllocator<40>> A; for (int32 i = 0; i <= 14; i++) if (const float V = O - Borra + 2 * Borra * i / 14; V < O + T / 2) A.Add(V); const int32 N = A.Num(); for (int32 i = N - 1; i >= 0; i--) A.Add(2 * O + T - A[i]); return A; };
	Grade(Eixo(X, W), Eixo(Y, H), [&](float x, float y) { return C.Com(0.25f * (Erf((x - X) / S) - Erf((x - X - W) / S)) * (Erf((y - Y) / S) - Erf((y - Y - H) / S))); });
}
/** faixa ao longo de uma linha, da distância A até a B do lado esquerdo dela */
void FDKPincel::Tira(TArrayView<const FVector2f> P, bool bFecha, float A, float B, const FDKCor& Ca, const FDKCor& Cb)
{
	const int32 N = P.Num(), Ini = Vert.Num();
	for (int32 i = 0; i < N; i++)
	{
		const FVector2f D0 = (P[i] - P[bFecha ? (i + N - 1) % N : FMath::Max(0, i - 1)]).GetSafeNormal(), D1 = (P[bFecha ? (i + 1) % N : FMath::Min(N - 1, i + 1)] - P[i]).GetSafeNormal();
		const FVector2f N0 = D0.IsNearlyZero() ? D1 : D0, N1 = D1.IsNearlyZero() ? D0 : D1; FVector2f M = FVector2f(N0.Y + N1.Y, -N0.X - N1.X).GetSafeNormal(); if (M.IsNearlyZero()) M = FVector2f(N0.Y, -N0.X);
		M /= FMath::Max(0.35f, M.X * N0.Y - M.Y * N0.X); Ponto(P[i] + M * A, Ca); Ponto(P[i] + M * B, Cb);
	}
	for (int32 i = 0; i < (bFecha ? N : N - 1); i++) { const int32 a = Ini + i * 2, b = Ini + ((i + 1) % N) * 2; Tri(a, a + 1, b); Tri(b, a + 1, b + 1); }
}
void FDKPincel::Forma(TArrayView<const FVector2f> P, const FDKCor& C)
{
	if (P.Num() < 3) return; Usa(FDKTintas::Pega().Tinta.Get()); const float f = Pixel() * 0.5f; float Area = 0.f; for (int32 i = 0; i < P.Num(); i++) Area += FVector2f::CrossProduct(P[i], P[(i + 1) % P.Num()]);
	const float S = Area > 0 ? 1.f : -1.f; const int32 B = Vert.Num(); Tira(P, true, -f * S, f * S, C, C.Com(0.f)); for (int32 i = 1; i + 1 < P.Num(); i++) Tri(B, B + i * 2, B + i * 2 + 2);
}
void FDKPincel::Linha(TArrayView<const FVector2f> P, float Es, const FDKCor& C, bool bFecha)
{
	if (P.Num() < 2) return; Usa(FDKTintas::Pega().Tinta.Get()); const float f = Pixel() * 0.5f, M = FMath::Max(Es * 0.5f, f); const FDKCor K = C.Com(FMath::Min(1.f, Es * 0.5f / f)), Z = K.Com(0.f);
	if (M - f > 0.f) Tira(P, bFecha, -(M - f), M - f, K, K);
	Tira(P, bFecha, M - f, M + f, K, Z); Tira(P, bFecha, -(M - f), -(M + f), K, Z);
}
void FDKPincel::Redondo(float X, float Y, float W, float H, const FVector4f& R, const FDKCor& C)
{
	TArray<FVector2f, TInlineAllocator<48>> P; const FVector2f Q[4] = { { X + R.X, Y + R.X }, { X + W - R.Y, Y + R.Y }, { X + W - R.Z, Y + H - R.Z }, { X + R.W, Y + H - R.W } };
	for (int32 k = 0; k < 4; k++) { const float r = R[k]; const int32 N = r <= 0.f ? 0 : 8; for (int32 i = 0; i <= N; i++) { const float A = UE_PI + UE_HALF_PI * (k + (N ? float(i) / N : 0.f)); P.Add(Q[k] + FVector2f(FMath::Cos(A), FMath::Sin(A)) * r); } }
	Forma(P, C);
}
void FDKPincel::Circulo(float Cx, float Cy, float R, const FDKCor& C) { TArray<FVector2f, TInlineAllocator<64>> P; const int32 N = FMath::Clamp(int32(R * 1.5f), 16, 64); for (int32 i = 0; i < N; i++) P.Add(FVector2f(Cx, Cy) + FVector2f(FMath::Cos(UE_TWO_PI * i / N), FMath::Sin(UE_TWO_PI * i / N)) * R); Forma(P, C); }
void FDKPincel::Anel(float Cx, float Cy, float R, float Es, const FDKCor& C) { TArray<FVector2f, TInlineAllocator<64>> P; const int32 N = FMath::Clamp(int32(R * 1.5f), 20, 64); for (int32 i = 0; i < N; i++) P.Add(FVector2f(Cx, Cy) + FVector2f(FMath::Cos(UE_TWO_PI * i / N), FMath::Sin(UE_TWO_PI * i / N)) * R); Linha(P, Es, C, true); }

namespace
{
	/** desenho em texto SVG para listas de pontos */
	void Desenrola(const char* D, TArray<TArray<FVector2f>>& Sai, TArray<bool>& Fechada)
	{
		auto Pula = [&D] { while (*D == ' ' || *D == ',' || *D == '\n') D++; };
		auto Num = [&] { Pula(); const char* I = D; if (*D == '-') D++; bool bPonto = false; while ((*D >= '0' && *D <= '9') || (*D == '.' && !bPonto)) { bPonto |= *D == '.'; D++; } ANSICHAR N[24]; FCStringAnsi::Strncpy(N, I, FMath::Min<int32>(24, int32(D - I) + 1)); return FCStringAnsi::Atof(N); };
		char C = 0; FVector2f P(0, 0), Ini(0, 0);
		for (Pula(); *D; Pula())
		{
			if (FCharAnsi::IsAlpha(*D)) C = *D++;
			const bool bRel = FCharAnsi::IsLower(C); const FVector2f O = bRel ? P : FVector2f(0, 0);
			auto Par = [&] { const float x = Num(), y = Num(); return O + FVector2f(x, y); };
			switch (FCharAnsi::ToUpper(C))
			{
			case 'M': P = Ini = Par(); Sai.AddDefaulted_GetRef().Add(P); Fechada.Add(false); C = bRel ? 'l' : 'L'; break;
			case 'L': P = Par(); Sai.Last().Add(P); break;
			case 'H': P.X = O.X + Num(); Sai.Last().Add(P); break;
			case 'V': P.Y = O.Y + Num(); Sai.Last().Add(P); break;
			case 'C': { const FVector2f A = P, B = Par(), K = Par(), F = Par(); for (int32 i = 1; i <= 14; i++) { const float t = i / 14.f, u = 1 - t; Sai.Last().Add(A * (u * u * u) + B * (3 * u * u * t) + K * (3 * u * t * t) + F * (t * t * t)); } P = F; break; }
			case 'Q': { const FVector2f A = P, B = Par(), F = Par(); for (int32 i = 1; i <= 10; i++) { const float t = i / 10.f, u = 1 - t; Sai.Last().Add(A * (u * u) + B * (2 * u * t) + F * (t * t)); } P = F; break; }
			case 'A': { const float R = Num(); Num(); Num(); Num(); const bool bHora = Num() > 0.5f; const FVector2f A = P, F = Par(), M = (A + F) / 2, De = F - A; const float H = FMath::Sqrt(FMath::Max(0.f, R * R - De.SizeSquared() / 4)); // só arcos de círculo de até meia volta
				const FVector2f Q = M + FVector2f(-De.Y, De.X).GetSafeNormal() * (bHora ? H : -H); const float a0 = FMath::Atan2(A.Y - Q.Y, A.X - Q.X); float a1 = FMath::Atan2(F.Y - Q.Y, F.X - Q.X); if (bHora && a1 <= a0) a1 += UE_TWO_PI; if (!bHora && a1 >= a0) a1 -= UE_TWO_PI;
				for (int32 i = 1; i <= 24; i++) { const float a = FMath::Lerp(a0, a1, i / 24.f); Sai.Last().Add(Q + FVector2f(FMath::Cos(a), FMath::Sin(a)) * R); } P = F; break; }
			case 'Z': Fechada.Last() = true; P = Ini; break;
			default: return;
			}
		}
	}
}
void FDKPincel::Caminho(const char* D, const FTransform2D& T, TArrayView<const FDKParada> Cheio, float Traco, const FDKCor& CorTraco)
{
	Usa(FDKTintas::Pega().Tinta.Get()); TArray<TArray<FVector2f>> Partes; TArray<bool> Fechada; Desenrola(D, Partes, Fechada);
	for (TArray<FVector2f>& P : Partes) { for (FVector2f& V : P) V = FVector2f(T.TransformPoint(FVector2D(V))); for (int32 i = P.Num() - 1; i > 0; i--) if (P[i].Equals(P[i - 1], 0.01f)) P.RemoveAt(i); if (P.Num() > 2 && P[0].Equals(P.Last(), 0.01f)) P.Pop(); }
	if (Cheio.Num())
	{
		FBox2f Cx(ForceInit); for (const auto& P : Partes) for (const FVector2f& V : P) Cx += V;
		auto Cor = [&](float x) { return NoPonto(Cheio, (x - Cx.Min.X) / FMath::Max(0.01f, Cx.Max.X - Cx.Min.X)); };
		for (const TArray<FVector2f>& P : Partes)
		{
			float Area = 0.f; for (int32 i = 0; i < P.Num(); i++) Area += FVector2f::CrossProduct(P[i], P[(i + 1) % P.Num()]);
			TArray<int32> R; for (int32 i = 0; i < P.Num(); i++) R.Add(i); const float S = Area > 0 ? 1.f : -1.f; int32 Falhas = 0;
			auto Lado = [S](const FVector2f& a, const FVector2f& b, const FVector2f& c) { return FVector2f::CrossProduct(b - a, c - a) * S; };
			for (int32 i = 0; R.Num() >= 3 && Falhas <= R.Num(); i++)
			{
				const int32 n = R.Num(), k = i % n; const FVector2f a = P[R[(k + n - 1) % n]], b = P[R[k]], c = P[R[(k + 1) % n]]; bool bOrelha = Lado(a, b, c) > 0;
				for (int32 j = 0; bOrelha && j < n; j++) { const FVector2f& q = P[R[j]]; if (q != a && q != b && q != c && Lado(a, b, q) >= 0 && Lado(b, c, q) >= 0 && Lado(c, a, q) >= 0) bOrelha = false; }
				if (!bOrelha) { if (Lado(a, b, c) == 0 && n > 3) { R.RemoveAt(k); Falhas = 0; } else Falhas++; continue; }
				/* o degradê muda de rumo em cada parada: corta o triângulo ali */
				TArray<float, TInlineAllocator<6>> Xs = { -1e6f }; for (const FDKParada& Q : Cheio) Xs.Add(FMath::Lerp(Cx.Min.X, Cx.Max.X, Q.Onde)); Xs.Add(1e6f);
				for (int32 m = 0; m + 1 < Xs.Num(); m++)
				{
					TArray<FVector2f, TInlineAllocator<8>> Q = { a, b, c };
					for (int32 l = 0; l < 2; l++) { TArray<FVector2f, TInlineAllocator<8>> N; const float X = Xs[m + l], s = l ? -1.f : 1.f; for (int32 j = 0; j < Q.Num(); j++) { const FVector2f u = Q[j], v = Q[(j + 1) % Q.Num()]; const float du = (u.X - X) * s, dv = (v.X - X) * s; if (du >= 0) N.Add(u); if ((du >= 0) != (dv >= 0)) N.Add(FMath::Lerp(u, v, du / (du - dv))); } Q = N; }
					const int32 B = Vert.Num(); for (const FVector2f& V : Q) Ponto(V, Cor(V.X)); for (int32 j = 1; j + 1 < Q.Num(); j++) Tri(B, B + j, B + j + 1);
				}
				R.RemoveAt(k); Falhas = 0; i--;
			}
			if (Traco <= 0.f) Linha(P, 1.f * Pixel(), Cor((Cx.Min.X + Cx.Max.X) / 2).Com(0.5f), true); // alisa a beirada
		}
	}
	if (Traco > 0.f) for (int32 i = 0; i < Partes.Num(); i++) Linha(Partes[i], Traco, CorTraco, Fechada[i] || Cheio.Num());
}

/* ===== fotos ===== */
void FDKPincel::Foto(UMaterialInterface* M, float X, float Y, float W, float H, const FBox2f& Uv, float Claro, float Alfa)
{
	const TSharedPtr<FSlateBrush> B = FDKTintas::Pega().Para(M); if (!B) return; Despeja(); Agora = B.Get(); const int32 I = Vert.Num(); const FPonto T = Pilha.Last();
	for (int32 i = 0; i < 4; i++) Ponto(FVector2f(X + W * (i & 1), Y + H * (i >> 1)), FDKCor(i & 1 ? Uv.Max.X : Uv.Min.X, i >> 1 ? Uv.Max.Y : Uv.Min.Y, Claro, Alfa));
	Tri(I, I + 1, I + 2); Tri(I + 1, I + 3, I + 2); Despeja();
}
void FDKPincel::Riscos(float X, float Y, float W, float H, float Alfa)
{
	Despeja(); Agora = FDKTintas::Pega().Riscos.Get(); const float P = W / FMath::Max(1.f, H); const int32 I = Vert.Num(); // os cantos fazem 0,7 do meio em cada direção
	for (int32 i = 0; i < 4; i++) { Ponto(FVector2f(X + W * (i & 1), Y + H * (i >> 1)), FDKCor(float(i & 1), float(i >> 1), Alfa, 1.f)); Vert.Last().TexCoords[3] = P; }
	Tri(I, I + 1, I + 2); Tri(I + 1, I + 3, I + 2); Despeja();
}

/* ===== letras ===== */
bool FDKPincel::EhSimbolo(TCHAR C) { return FCString::Strchr(TEXT("∞◂▸✕○□△↑↓←→☰⧉♛"), C) != nullptr; }
float FDKPincel::Mede(const FString& S, const FDKLetra& L)
{
	if (S.IsEmpty()) return 0.f; const TSharedRef<FSlateFontMeasure> M = FSlateApplication::Get().GetRenderer()->GetFontMeasureService(); const FSlateFontInfo F = Letra(L, 0.f, FLinearColor::Black);
	FString Limpo; float W = 0.f; for (TCHAR C : S) if (EhSimbolo(C)) W += L.Tam * (C == TEXT('∞') ? 0.8f : 0.62f); else Limpo += C;
	if (Limpo.EndsWith(TEXT(" "))) return W + float(M->Measure(Limpo + TEXT("|"), F).X - M->Measure(TEXT("|"), F).X) * 0.5f; // o Unreal não conta os espaços do fim
	return W + (Limpo.IsEmpty() ? 0.f : float(M->Measure(Limpo, F).X) * 0.5f);
}
void FDKPincel::Escreve(const FString& S, float X, float Yc, const FDKLetra& T)
{
	Despeja(); const FPonto& P = Pilha.Last(); const float H = (Altura[int32(T.Fonte)] - 2 * Desce[int32(T.Fonte)]) * T.Tam; const FVector2f Folha(Larg * 2, Alt * 2);
	const FGeometry F = G.MakeChild(Folha, FSlateLayoutTransform(E * 0.5f), FSlateRenderTransform(P.T.GetMatrix(), P.T.GetTranslation() * 2.0), FVector2f::ZeroVector);
	// o Unreal empurra a letra para a direita e para baixo na grossura do contorno: a mancha volta esse tanto, para ficar centrada
	auto Passa = [&](float Dy, float Contorno, const FDKCor& Borda, const FDKCor& Dentro) { FSlateDrawElement::MakeText(L, Camada++, F.ToPaintGeometry(Folha, FSlateLayoutTransform(FVector2f(X * 2 - (Contorno - T.Contorno), (Yc - H / 2 + Dy) * 2 - (Contorno - T.Contorno)))), S, Letra(T, Contorno, Borda.Com(P.Alfa).Linear()), ESlateDrawEffect::None, Dentro.Com(P.Alfa).Linear()); };
	if (T.Halo > 12.f) for (float K : { 1.f, 0.72f, 0.46f, 0.22f }) Passa(0, T.Contorno + T.Halo * K, T.CorHalo.Com(0.13f), T.CorHalo.Com(0.13f)); // mancha grande: mais voltas, cada uma mais fraca, para a beira sair macia
	else if (T.Halo > 0.f) for (float K : { 0.95f, 0.45f }) Passa(0, T.Contorno + T.Halo * K, T.CorHalo.Com(0.28f), T.CorHalo.Com(0.28f));
	if (T.SombraY != 0.f) Passa(T.SombraY, T.Contorno, T.CorSombra, T.CorSombra);
	Passa(0, T.Contorno, T.CorContorno, T.Cor);
}
float FDKPincel::Texto(const FString& S, float X, float Yc, const FDKLetra& T)
{
	const float W = Mede(S, T); X -= W * T.Lado; FDKLetra N = T; N.Lado = 0; FString Trecho;
	auto Solta = [&] { if (Trecho.IsEmpty()) return; Escreve(Trecho, X, Yc, N); X += Mede(Trecho, N); Trecho.Reset(); };
	for (TCHAR C : S) if (EhSimbolo(C)) { Solta(); X += Simbolo(C, X, Yc, N, true); } else Trecho += C;
	Solta(); return W;
}
TArray<FString> FDKPincel::Quebra(const FString& S, float W, const FDKLetra& T)
{
	TArray<FString> Linhas, Saem; S.ParseIntoArray(Linhas, TEXT("\n"), false);
	for (const FString& Li : Linhas) { TArray<FString> Ps; Li.ParseIntoArray(Ps, TEXT(" ")); FString A; for (const FString& P : Ps) { const FString N = A.IsEmpty() ? P : A + TEXT(" ") + P; if (!A.IsEmpty() && Mede(N, T) > W + 0.5f) { Saem.Add(A); A = P; } else A = N; } Saem.Add(A); }
	return Saem;
}
float FDKPincel::Bloco(const FString& S, float X, float Y, float W, float AltLinha, const FDKLetra& T)
{
	const TArray<FString> Saem = Quebra(S, W, T); for (int32 i = 0; i < Saem.Num(); i++) Texto(Saem[i], X + W * T.Lado, Y + AltLinha * (i + 0.5f), T);
	return AltLinha * Saem.Num();
}
/* ===== símbolos ===== */
void FDKPincel::Seta(float Cx, float Cy, float T, int32 Lado, const FDKCor& C)
{
	const float a = T / 2, b = T * 0.6f; TArray<FVector2f, TInlineAllocator<3>> P; const FVector2f O(Cx, Cy);
	if (Lado < 2) { const float s = Lado ? 1.f : -1.f; P = { O + FVector2f(s * a, 0), O + FVector2f(-s * a, -b), O + FVector2f(-s * a, b) }; } else { const float s = Lado == 3 ? 1.f : -1.f; P = { O + FVector2f(0, s * a), O + FVector2f(-b, -s * a), O + FVector2f(b, -s * a) }; }
	Forma(P, C);
}
void FDKPincel::Xis(float Cx, float Cy, float T, float Es, const FDKCor& C) { const float a = T / 2; const FVector2f P[2] = { { Cx - a, Cy - a }, { Cx + a, Cy + a } }, Q[2] = { { Cx + a, Cy - a }, { Cx - a, Cy + a } }; Linha(P, Es, C); Linha(Q, Es, C); }
void FDKPincel::Coroa(float Cx, float Cy, float T, const FDKCor& C) { const float u = T / 20.f; const FDKParada P[1] = { { 0.f, C } }; Caminho("M1 5L6 11 10 2 14 11 19 5 17 16H3ZM3 17.5H17V19H3Z", FTransform2D(u, FVector2D(Cx - 10 * u, Cy - 10 * u)), P); }
float FDKPincel::Simbolo(TCHAR C, float X, float Yc, const FDKLetra& T, bool bDesenha)
{
	const float W = T.Tam * (C == TEXT('∞') ? 0.8f : 0.62f), S = T.Tam, Cx = X + W / 2, Es = S * 0.11f;
	auto Faz = [&](const FDKCor& K, float M)
	{
		switch (C)
		{
		case TEXT('◂'): case TEXT('▸'): Seta(Cx, Yc, S * 0.34f + M, C == TEXT('▸'), K); break;
		case TEXT('✕'): Xis(Cx, Yc, S * 0.5f, Es + M, K); break;
		case TEXT('○'): Anel(Cx, Yc, S * 0.27f, Es + M, K); break;
		case TEXT('□'): { const float a = S * 0.25f; const FVector2f P[4] = { { Cx - a, Yc - a }, { Cx + a, Yc - a }, { Cx + a, Yc + a }, { Cx - a, Yc + a } }; Linha(P, Es + M, K, true); break; }
		case TEXT('△'): { const float a = S * 0.29f; const FVector2f P[3] = { { Cx, Yc - a }, { Cx + a, Yc + a * 0.75f }, { Cx - a, Yc + a * 0.75f } }; Linha(P, Es + M, K, true); break; }
		case TEXT('↑'): case TEXT('↓'): { const float s = C == TEXT('↑') ? -1.f : 1.f; const FVector2f P[2] = { { Cx, Yc - s * S * 0.3f }, { Cx, Yc + s * S * 0.1f } }; Linha(P, Es + M, K); Seta(Cx, Yc + s * S * 0.17f, S * 0.32f + M, s > 0 ? 3 : 2, K); break; }
		case TEXT('←'): case TEXT('→'): { const float s = C == TEXT('←') ? -1.f : 1.f; const FVector2f P[2] = { { Cx - s * S * 0.3f, Yc }, { Cx + s * S * 0.1f, Yc } }; Linha(P, Es + M, K); Seta(Cx + s * S * 0.17f, Yc, S * 0.32f + M, s > 0 ? 1 : 0, K); break; }
		case TEXT('☰'): for (int32 i = -1; i < 2; i++) Ret(Cx - S * 0.28f, Yc + i * S * 0.2f - Es / 2, S * 0.56f, Es, K); break;
		case TEXT('⧉'): { const float a = S * 0.3f, b = S * 0.4f; Borda(Cx - a, Yc - a, b, b, Es * 0.8f, K); Borda(Cx + a - b, Yc + a - b, b, b, Es * 0.8f, K); break; }
		case TEXT('♛'): Coroa(Cx, Yc, S * 0.75f, K); break;
		case TEXT('∞'): { TArray<FVector2f, TInlineAllocator<48>> P; for (int32 i = 0; i < 48; i++) { const float t = UE_TWO_PI * i / 48, d = 1 + FMath::Square(FMath::Sin(t)); P.Add(FVector2f(Cx + S * 0.34f * FMath::Cos(t) / d, Yc + S * 0.42f * FMath::Sin(t) * FMath::Cos(t) / d)); } Linha(P, Es + M, K, true); break; }
		default: break;
		}
	};
	if (bDesenha) { if (T.Contorno > 0.f) Faz(T.CorContorno, T.Contorno); Faz(T.Cor, 0.f); }
	return W;
}
