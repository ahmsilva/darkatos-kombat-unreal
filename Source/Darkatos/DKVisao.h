#pragma once
#include "CoreMinimal.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Regras/Rocha.h"

/** A regra das cenas: nada do cenário fica entre a câmera e quem ela filma. ADKModo a refaz a cada quadro; pedras, pedaços, coqueiros e lascas perguntam a ela se devem sumir.
 *  Nos Ultimates (bForte) sai tudo o que aparece na frente, em toda a largura da imagem perto da câmera, e o que saiu só volta no próximo corte. No resto dos especiais sai só o que cruza a linha até o lutador, porque lá as pedras fazem parte da cena.
 *  Tudo em metros, nos eixos do Unreal. */
struct FDKVisao
{
	bool bAtiva = false, bForte = false, bPerto = false; // bPerto: há um lutador perto da câmera, e então até uma lasca tampa
	const dk::Lutador* Berra = nullptr; // quem está virando Lendário agora
	int32 Tomada = 1; FVector De = FVector::ZeroVector;

	void Olhar(const dk::Partida& P, const FVector& Camera, const FVector& Frente, float Abertura, bool bCortou)
	{
		const dk::Cena* C = P.cena.get(); Berra = nullptr; if (!C && P.fase == dk::Fase::luta) for (const dk::Lutador* L : P.l) if (L->cfg.lendario && L->estado == dk::Est::transformando) Berra = L; // a transformação do Raff também tem câmera de cena
		const bool bSim = Berra || (C && (C->espaco == dk::Espaco::nenhum || C->espaco == dk::Espaco::noite)), bEra = bForte; // no espaço não há cenário
		bForte = bSim && C && (C->final || (C->qual == dk::Cena::aco && C->i >= 4)); // no Dedos vale desde que os olhos acendem: é o mesmo raio, e o rival afunda nele
		if (bCortou || bSim != bAtiva || bForte != bEra) Tomada++;
		bAtiva = bSim; bPerto = false; Alvos.Reset(); if (!bSim) return;
		De = Camera / 100.0; Abre = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Abertura, 5.f, 150.f)) / 2); const double Canto = 1 / FMath::Sqrt(1 + FMath::Square(Abre * 1.15));
		if (Berra) { const FVector A = DK::Dir(Berra->pos) + FVector(0, 0, Berra->cfg.altura * 0.6); Alvos.Add(A); Alvos.Add(A + FVector(0, 0, Berra->cfg.altura * 0.35)); bPerto = true; return; }
		Alvos.Add(DK::Dir(C->cam.olha)); if (C->ruina.viva && bForte) Alvos.Add(DK::Dir(C->ruina.b));
		for (const dk::Lutador* L : P.l) if (C->visivel[L->lado]) // só quem está na imagem
		{
			const FVector A = DK::Dir(L->pos) + FVector(0, 0, L->cfg.altura * 0.5), D = A - De; const double S = D.Size(); if (S < 0.1 || FVector::DotProduct(D / S, Frente) < Canto) continue;
			Alvos.Add(A); bPerto |= S < 25;
		}
	}
	/** uma bola de raio R em P está na frente? */
	bool Tampa(const FVector& P, double R) const
	{
		if (bAtiva) for (const FVector& A : Alvos)
		{
			const FVector D = A - De; const double L = D.Size(); if (L < 0.1) continue; const FVector U = D / L; const double S = FVector::DotProduct(P - De, U);
			if (S < -R || S - R * (Berra && L < 4 ? 1.0 : 0.6) > L - (Berra && L < 4 ? 0.0 : FMath::Min(0.8, L * 0.3))) continue; // atrás da câmera, ou atrás de quem ela filma. No rosto do Raff vale até encostar nele
			const double T = FMath::Clamp(S, 0.0, L); if (FVector::Dist(P, De + U * T) < R + Largo(T, L)) return true;
		}
		return false;
	}
	/** o mesmo para uma pedra inteira, que é uma coluna de pé no chão */
	bool TampaPedra(const dk::Pedra& Q) const
	{
		const FVector2D M(Q.x, Q.z), C(De); const double R = bForte ? FMath::Max(Q.r * 1.15, Q.forma ? Q.forma->rmax : 0.0) : Q.r * 1.15;
		if (bAtiva) for (const FVector& A : Alvos)
		{
			const FVector2D D = FVector2D(A) - C; const double L = D.Size(), S = L > 0.01 ? FVector2D::DotProduct(M - C, D / L) : 0.0; if (bForte && S - R * 0.7 > L) continue;
			const double T = L > 0.01 ? FMath::Clamp(S / L, 0.0, 1.0) : 0.0, Larg = Largo(T * L, L); if (FVector2D::Distance(C + D * T, M) > R + Larg) continue;
			if (A.Z > Q.h + 0.3) { if (FMath::Lerp(De.Z, A.Z, T) < Q.h - 0.6) return true; continue; } // ele está em cima dela, ou mais alto: só some se a linha passa por dentro
			const double Meio = bForte && L > 0.01 ? R / L : 0.0, Z = FMath::Min(FMath::Lerp(De.Z, A.Z, FMath::Max(0.0, T - Meio)), FMath::Lerp(De.Z, A.Z, FMath::Min(1.0, T + Meio))); // a linha desce enquanto passa por cima da pedra
			if (Z < Q.h + 1.0 + (bForte ? Larg * 0.4 : 0.0)) return true;
		}
		return false;
	}
	/** some agora? Vista é a memória de cada peça: no Ultimate, o que saiu da frente não volta no meio da tomada */
	bool Some(int32& Vista, bool bTampa) const { if (!bAtiva) return false; if (!bForte) return bTampa; if (bTampa) Vista = Tomada; return Vista == Tomada; }
private:
	TArray<FVector, TInlineAllocator<4>> Alvos; double Abre = 1;
	/** meia largura do caminho que fica livre, a S metros da câmera: a imagem inteira perto dela, e só o corpo quando chega nele */
	double Largo(double S, double L) const { return bForte ? FMath::Max(1.2, FMath::Min(Abre * S, 9.0 * (1 - S / FMath::Max(L, 0.01)) + 1.2)) : 0.5; }
};
