#pragma once
#include "CoreMinimal.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Regras/Rocha.h"

/** A regra das cenas: nada do cenário fica entre a câmera e quem ela filma. ADKModo a refaz a cada quadro; pedras, pedaços, coqueiros e lascas perguntam a ela se devem sumir.
 *  Em qualquer Ultimate (bForte), do primeiro ao último trecho, sai tudo o que aparece na frente, em toda a largura da imagem perto da câmera, e o que saiu só volta no próximo corte. Vale para o que está solto (escombro, bloco, caco, lasca, folha), para pedra, árvore, monte de entulho e para o prédio que ficar no caminho.
 *  A exceção é bAcao: os trechos em que o rival é jogado contra pedras e prédios. Neles o que está de pé fica, porque é a própria cena; o que se solta continua saindo da frente.
 *  Tudo em metros, nos eixos do Unreal. */
struct FDKVisao
{
	bool bAtiva = false, bForte = false, bPerto = false, bAcao = false; // bPerto: há um lutador perto da câmera, e então até uma lasca tampa
	const dk::Lutador* Berra = nullptr; // quem está virando Lendário agora
	int32 Tomada = 1; FVector De = FVector::ZeroVector;

	void Olhar(const dk::Partida& P, const FVector& Camera, const FVector& Frente, float Abertura, bool bCortou)
	{
		const dk::Cena* C = P.cena.get(); Berra = nullptr; if (!C && P.fase == dk::Fase::luta) for (const dk::Lutador* L : P.l) if (L->cfg.lendario && L->estado == dk::Est::transformando) Berra = L; // a transformação do Raff também tem câmera de cena
		const bool bSim = Berra || (C && (C->espaco == dk::Espaco::nenhum || C->espaco == dk::Espaco::noite)), bEra = bForte; // no espaço não há cenário
		bForte = bSim && C; bAcao = bForte && !C->final && ((C->qual == dk::Cena::aco && C->i <= 1) || (C->qual == dk::Cena::flash && C->i == 1));
		if (bCortou || bSim != bAtiva || bForte != bEra) Tomada++;
		bAtiva = bSim; bPerto = false; Alvos.Reset(); Gente.Reset(); if (!bSim) return;
		De = Camera / 100.0; Abre = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(Abertura, 5.f, 150.f)) / 2); const double Canto = 1 / FMath::Sqrt(1 + FMath::Square(Abre * 1.15));
		if (Berra) { const FVector A = DK::Dir(Berra->pos) + FVector(0, 0, Berra->cfg.altura * 0.6); Alvos.Add(A); Alvos.Add(A + FVector(0, 0, Berra->cfg.altura * 0.35)); bPerto = true; return; }
		Alvos.Add(DK::Dir(C->cam.olha)); if (C->ruina.viva && (C->final || (C->qual == dk::Cena::aco && C->i >= 4))) Alvos.Add(DK::Dir(C->ruina.b));
		for (const dk::Lutador* L : P.l) if (C->visivel[L->lado]) // só quem está na imagem
		{
			const FVector A = DK::Dir(L->pos) + FVector(0, 0, L->cfg.altura * 0.5), D = A - De; const double S = D.Size(); if (S < 0.1 || FVector::DotProduct(D / S, Frente) < Canto) continue;
			Alvos.Add(A); if (S < 40) Gente.Add({ A, L->pos.y }); bPerto |= S < 25;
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
	/** o mesmo para uma peça solta: bola de raio R em P, com o ponto mais alto em Topo. O entulho baixo que aparece abaixo dos pés de quem luta fica: é o chão da cena */
	bool TampaSolto(const FVector& P, double R, double Topo) const
	{
		if (!bAtiva) return false;
		if (Topo < 0.4) { bool bBaixo = true; for (const FGente& Q : Gente) { const FVector2D D = FVector2D(Q.Meio) - FVector2D(De); const double U = FMath::Clamp(FVector2D::DotProduct(FVector2D(P) - FVector2D(De), D) / FMath::Max(D.SizeSquared(), 0.01), 0.0, 1.0); bBaixo &= Topo < FMath::Lerp(De.Z, Q.Pe + 0.3, U); } if (bBaixo) return false; }
		if (!bPerto && R < 0.07 * Abre * FVector::Dist(P, De)) return false; // numa tomada de longe, o que é miúdo na imagem não tampa nada
		return Tampa(P, R);
	}
	/** o mesmo para um pedaço de prédio que continua de pé: só o que está no caminho até quem luta, porque a rua em volta faz parte da imagem */
	bool TampaDePe(const FVector& P, double R) const
	{
		if (bForte && !bAcao) for (const FGente& Q : Gente)
		{
			const FVector D = Q.Meio - De; const double L = D.Size(); if (L < 0.1) continue; const FVector U = D / L; const double S = FVector::DotProduct(P - De, U); if (S < -R || S - R * 0.6 > L - FMath::Min(1.0, L * 0.3)) continue;
			if (FVector::Dist(P, De + U * FMath::Clamp(S, 0.0, L)) < R * 0.7 + FMath::Min(Largo(S, L), 3.0)) return true;
		}
		return false;
	}
	/** alguma linha da câmera até quem luta passa por dentro? Dentro(x, y, z) responde em metros. bDeFora: só quando a câmera está fora dele, porque parede vista por dentro não se desenha */
	template <class F> bool Cruza(F&& Dentro, bool bDeFora) const
	{
		if (!bForte || bAcao || (bDeFora && Dentro(De))) return false;
		for (const FGente& Q : Gente) for (int32 i = 1; i <= 24; i++) if (Dentro(FMath::Lerp(De, Q.Meio, 0.9 * i / 24))) return true;
		return false;
	}
	/** o mesmo para uma pedra inteira, que é uma coluna de pé no chão */
	bool TampaPedra(const dk::Pedra& Q) const
	{
		const FVector2D M(Q.x, Q.z), C(De); const bool bTudo = bForte && !bAcao; const double R = bTudo ? FMath::Max(Q.r * 1.15, Q.forma ? Q.forma->rmax : 0.0) : Q.r * 1.15;
		if (bAtiva) for (const FVector& A : Alvos)
		{
			const FVector2D D = FVector2D(A) - C; const double L = D.Size(), S = L > 0.01 ? FVector2D::DotProduct(M - C, D / L) : 0.0; if (bTudo && S - R * 0.7 > L) continue;
			const double T = L > 0.01 ? FMath::Clamp(S / L, 0.0, 1.0) : 0.0, Larg = bTudo ? Largo(T * L, L) : 0.5; if (FVector2D::Distance(C + D * T, M) > R + Larg) continue;
			if (A.Z > Q.h + 0.3) { if (FMath::Lerp(De.Z, A.Z, T) < Q.h - 0.6) return true; continue; } // ele está em cima dela, ou mais alto: só some se a linha passa por dentro
			const double Meio = bTudo && L > 0.01 ? R / L : 0.0, Z = FMath::Min(FMath::Lerp(De.Z, A.Z, FMath::Max(0.0, T - Meio)), FMath::Lerp(De.Z, A.Z, FMath::Min(1.0, T + Meio))); // a linha desce enquanto passa por cima da pedra
			if (Z < Q.h + 1.0 + (bTudo ? Larg * 0.4 : 0.0)) return true;
		}
		return false;
	}
	/** some agora? Vista é a memória de cada peça: no Ultimate, o que saiu da frente não volta no meio da tomada */
	struct FGente { FVector Meio; double Pe; }; TArray<FGente, TInlineAllocator<2>> Gente; // quem luta e aparece na imagem, a até 40 m
	bool Some(int32& Vista, bool bTampa) const { if (!bAtiva) return false; if (!bForte) return bTampa; if (bTampa) Vista = Tomada; return Vista == Tomada; }
private:
	TArray<FVector, TInlineAllocator<4>> Alvos; double Abre = 1;
	/** meia largura do caminho que fica livre, a S metros da câmera: a imagem inteira perto dela, e só o corpo quando chega nele */
	double Largo(double S, double L) const { return bForte ? FMath::Max(1.2, FMath::Min(Abre * S, 9.0 * (1 - S / FMath::Max(L, 0.01)) + 1.2)) : 0.5; }
};
