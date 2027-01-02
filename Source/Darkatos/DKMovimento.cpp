#include "DKMovimento.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "DKPonte.h"

using namespace dkp;

namespace
{
	float Suave(float A, float B, float X) { X = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return X * X * (3.f - 2.f * X); }
	/** cadeia cinemática em segundos: quadril inicia o movimento, tronco e ombros seguem e punhos/pés chicoteiam por último (peso estilo Jump Force) */
	float Adianta(int32 i)
	{
		if (i < TroncoFrente) return 0.028f;
		if (i < CabecaFrente) return 0.015f;
		if (i < OmbroSobe) return -0.010f;
		const int32 k = (i - OmbroSobe) % PorLado + OmbroSobe;
		return k <= OmbroFrente ? 0.008f : k <= BracoTorce ? -0.004f : k == Cotovelo ? -0.014f : k <= MaoDobra ? -0.022f : k <= CoxaTorce ? 0.014f : k <= Pe ? -0.012f : 0.024f;
	}
	TSharedPtr<FJsonObject> Json(const TCHAR* Nome)
	{
		FString T; TSharedPtr<FJsonObject> J;
		if (FFileHelper::LoadFileToString(T, *(FPaths::ProjectContentDir() / TEXT("Dados") / Nome))) FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), J);
		if (!J) UE_LOG(LogTemp, Error, TEXT("Falta ler %s"), Nome);
		return J;
	}
	float Volta(float G) { return FMath::UnwindDegrees(G); }
	/** um quadro inteiro de captura: quadril, tronco e cabeça seguidos e, de cada lado, ombro, braço, perna solta, pé no chão e quanto ele está preso. Com mais cinco números vêm os dois pulsos (torce, dobra) e quanto a esquerda segura o cabo */
	bool Inteira(const TArray<TSharedPtr<FJsonValue>>& V, FDKPose& P)
	{
		static const int32 Lugar[17] = { OmbroSobe, OmbroFrente, BracoFrente, BracoAbre, BracoTorce, Cotovelo, CoxaFrente, CoxaAbre, CoxaTorce, Joelho, Pe, PlantaX, PlantaY, PlantaZ, PlantaGira, PlantaPonta, Planta };
		if (V.Num() < 47) return false;
		for (int32 i = 0; i < 13; i++) P[QuadrilX + i] = V[i]->AsNumber();
		for (int32 l = 0; l < 2; l++) for (int32 i = 0; i < 17; i++) P[Lugar[i] + l * PorLado] = V[13 + l * 17 + i]->AsNumber();
		if (V.Num() >= 52) { for (int32 l = 0; l < 2; l++) { P[MaoTorce + l * PorLado] = V[47 + l * 2]->AsNumber(); P[MaoDobra + l * PorLado] = V[48 + l * 2]->AsNumber(); } P[Duas] = V[51]->AsNumber(); }
		return true;
	}
}

/* ---------- acervo ---------- */
void FDKSequencia::Fechar()
{
	const int32 N = Chaves.Num(); Rampa.SetNum(N);
	auto Passo = [this](int32 a, int32 k) { return (Chaves[a + 1].P[k] - Chaves[a].P[k]) / FMath::Max(0.001f, Chaves[a + 1].T - Chaves[a].T); };
	for (int32 i = 1; i + 1 < N; i++) for (int32 k = 0; k < Total; k++) // curva que nunca passa das chaves por conta própria
	{
		const float A = Passo(i - 1, k), B = Passo(i, k);
		if (A * B > 0.f) Rampa[i].V[k] = FMath::Sign(A) * FMath::Min(FMath::Abs((A + B) * 0.5f), 2.f * FMath::Min(FMath::Abs(A), FMath::Abs(B)));
	}
}

FDKPose FDKSequencia::Em(float T) const
{
	FDKPose S; const int32 N = Chaves.Num(); if (!N) return S;
	for (int32 k = 0; k < Total; k++)
	{
		const float t = FMath::Clamp(T + Adianta(k), Chaves[0].T, Chaves[N - 1].T); int32 i = 0; while (i + 2 < N && t > Chaves[i + 1].T) i++;
		if (N == 1) { S[k] = Chaves[0].P[k]; continue; }
		const float H = FMath::Max(0.001f, Chaves[i + 1].T - Chaves[i].T), u = (t - Chaves[i].T) / H, u2 = u * u, u3 = u2 * u;
		S[k] = (2 * u3 - 3 * u2 + 1) * Chaves[i].P[k] + (u3 - 2 * u2 + u) * H * Rampa[i][k] + (3 * u2 - 2 * u3) * Chaves[i + 1].P[k] + (u3 - u2) * H * Rampa[i + 1][k];
	}
	S.Limita(); return S;
}

FDKPose FDKReacao::Em(float T) const
{
	FDKPose S; const float x = T * 30.f; const int32 i = FMath::FloorToInt32(x); if (i < 0 || i + 1 >= Quadros.Num()) return S;
	S = Quadros[i]; S.Rumo(Quadros[i + 1], x - i); return S; // em linha reta entre um quadro e outro: suavizar aqui parava o corpo 30 vezes por segundo
}

FDKPose FDKReacao::Ciclo(float T) const
{
	const int32 N = Quadros.Num(); if (N < 2) return N ? Quadros[0] : FDKPose();
	const float Fim = static_cast<float>(N - 1), x = FMath::Fmod(FMath::Fmod(T * 30.f, Fim) + Fim, Fim);
	const int32 i = FMath::Clamp(FMath::FloorToInt32(x), 0, N - 2);
	FDKPose S = Quadros[i]; S.Rumo(Quadros[i + 1], x - i); return S;
}

FDKPose FDKGolpeCaptura::Em(float T, float Bate, float DurGolpe, bool bSegue) const
{
	const int32 N = Quadros.Num(); if (!N) return FDKPose(); if (N == 1) return Quadros[0];
	const float B = FMath::Max(Bate, 0.01f), D = FMath::Max(DurGolpe, B + 0.02f);
	float tCap = 0.f;
	if (T <= B) tCap = FMath::Pow(FMath::Clamp(T / B, 0.f, 1.f), bSegue ? 1.35f : 1.15f) * Impacto;
	else tCap = Impacto + FMath::Pow(FMath::Clamp((T - B) / (D - B), 0.f, 1.f), bSegue ? 1.25f : 1.f) * FMath::Max(0.01f, Dur - Impacto);
	const float x = FMath::Clamp(tCap * 30.f, 0.f, static_cast<float>(N - 1));
	const int32 i = FMath::Min(FMath::FloorToInt32(x), N - 2);
	FDKPose S = Quadros[i]; S.Rumo(Quadros[i + 1], x - i);
	if (bSegue && T > B) // o peso continua depois da batida: primeiro o quadril, logo atrás o tronco e a cabeça, e tudo volta
	{
		const float u = FMath::Clamp((T - B) / (D - B), 0.f, 1.f); auto Onda = [u](float De, float Ate) { return FMath::Square(FMath::Sin(PI * FMath::Clamp((u - De) / (Ate - De), 0.f, 1.f))); };
		S[QuadrilY] += 5.f * Onda(0.f, 0.6f); S[QuadrilZ] -= 2.f * Onda(0.f, 0.6f); S[TroncoFrente] += 6.f * Onda(0.05f, 0.75f); S[CabecaFrente] += 3.5f * Onda(0.12f, 0.85f);
	}
	S.Limita(); return S;
}

const FDKGolpeCaptura* FDKAcervo::GolpeCap(const FString& Id) const
{
	if (const FDKGolpeCaptura* G = GolpesCap.Find(Id)) return G;
	if (Id.EndsWith(TEXT("_m"))) if (const FDKGolpeCaptura* Base = GolpesCap.Find(Id.LeftChop(2)))
	{
		FDKGolpeCaptura Esp; Esp.Impacto = Base->Impacto; Esp.Dur = Base->Dur; Esp.Quadros.Reserve(Base->Quadros.Num());
		for (const FDKPose& P : Base->Quadros) Esp.Quadros.Add(P.Espelho());
		return &GolpesCap.Add(Id, MoveTemp(Esp));
	}
	return nullptr;
}

const FDKAcervo& FDKAcervo::Pegar() { static FDKAcervo A; static bool bLido = false; if (!bLido) { bLido = true; A.Ler(); } return A; }

const FDKPose& FDKAcervo::Pose(const FString& Nome) const
{
	if (const FDKPose* P = Poses.Find(Nome)) return *P;
	if (Nome.EndsWith(TEXT("_m"))) if (const FDKPose* P = Poses.Find(Nome.LeftChop(2))) { const FDKPose E = P->Espelho(); return Poses.Add(Nome, E); }
	UE_LOG(LogTemp, Error, TEXT("Falta a pose %s em movimentos.json"), *Nome); const_cast<FDKAcervo*>(this)->Faltando++;
	return Poses.Add(Nome, FDKPose());
}

FDKPose FDKAcervo::Passada(int32 Tipo, int32 Lado, float F) const
{
	if (Lado > 0 && Lado < 4) return Passada(Tipo, 8 - Lado, F + 0.5f).Espelho(); // a direita é o espelho da esquerda: os dois lados andam iguais
	const TArray<FDKPose>& Q = Passos[Tipo][Lado].Quadros; if (!Q.Num()) return FDKPose();
	F = (F - FMath::FloorToFloat(F)) * Q.Num(); const int32 i = FMath::FloorToInt32(F) % Q.Num(); FDKPose P = Q[i]; P.Rumo(Q[(i + 1) % Q.Num()], F - FMath::FloorToFloat(F)); return P;
}

void FDKAcervo::Ler()
{
	const TSharedPtr<FJsonObject> J = Json(TEXT("movimentos.json")), A = Json(TEXT("passadas.json")); const dk::Dados* D = DK::Dados(); if (!J || !A || !D) { Faltando++; return; }
	Poses.Reserve(1024); // Pose() devolve referência: a tabela não pode mudar de lugar
	const TSharedPtr<FJsonObject> Tudo = J->GetObjectField(TEXT("poses"));
	if (const TSharedPtr<FJsonObject> Mo = Json(TEXT("mortos.json"))) // os corpos sem vida entram como poses comuns; em que queda cada um serve fica junto das dores: morto_costas, morto_lado, morto_brucos, morto_pedra
	{
		for (const auto& Par : Mo->GetObjectField(TEXT("poses"))->Values) Tudo->SetObjectField(FString(Par.Key), Par.Value->AsObject());
		for (const auto& Par : Mo->GetObjectField(TEXT("usos"))->Values) { TArray<FString>& L = QuaisDores.Add(TEXT("morto_") + FString(Par.Key)); for (const TSharedPtr<FJsonValue>& N : Par.Value->AsArray()) L.Add(N->AsString()); }
	}
	else Faltando++;
	struct FCampo { const TCHAR* Nome; int32 Onde[6]; int32 N; int32 Pisa; };
	static const FCampo Campos[] = {
		{ TEXT("t"), { TroncoFrente, TroncoGira, TroncoLado }, 3, -1 }, { TEXT("c"), { CabecaFrente, CabecaGira, CabecaLado }, 3, -1 },
		{ TEXT("o"), { OmbroSobe, OmbroFrente }, 2, -1 }, { TEXT("b"), { BracoFrente, BracoAbre, BracoTorce, Cotovelo }, 4, -1 }, { TEXT("m"), { MaoTorce, MaoDobra, MaoVira }, 3, -1 },
		{ TEXT("p"), { CoxaFrente, CoxaAbre, CoxaTorce, Joelho, Pe }, 5, 0 }, { TEXT("i"), { PlantaX, PlantaY, PlantaZ, PlantaGira, PlantaPonta }, 5, 1 } };
	TFunction<const FDKPose&(const FString&)> Montar = [&](const FString& Nome) -> const FDKPose&
	{
		if (const FDKPose* P = Poses.Find(Nome)) return *P;
		const TSharedPtr<FJsonObject>* O; if (!Tudo->TryGetObjectField(Nome, O)) return Pose(Nome);
		FDKPose P; FString De; if ((*O)->TryGetStringField(TEXT("de"), De)) P = Montar(De);
		const TArray<TSharedPtr<FJsonValue>>* L; double F;
		if ((*O)->TryGetNumberField(TEXT("fio"), F)) P[Fio] = F;
		if ((*O)->TryGetNumberField(TEXT("duas"), F)) P[Duas] = F;
		if ((*O)->TryGetArrayField(TEXT("q"), L)) for (int32 i = 0; i < L->Num() && i < 7; i++) P[QuadrilX + i] = (*L)[i]->AsNumber();
		for (const FCampo& C : Campos)
		{
			const bool bDois = C.Nome[0] != 't' && C.Nome[0] != 'c';
			for (int32 l = 0; l < (bDois ? 2 : 1); l++)
			{
				if (!(*O)->TryGetArrayField(bDois ? FString(C.Nome) + (l ? TEXT("e") : TEXT("d")) : FString(C.Nome), L)) continue;
				for (int32 i = 0; i < C.N && i < L->Num(); i++) P[C.Onde[i] + l * PorLado] = (*L)[i]->AsNumber();
				// 'i' planta o pé; 'p' solta a perna, a não ser que a mesma pose também diga onde o pé pisa
				if (C.Pisa == 1 || (C.Pisa == 0 && !(*O)->HasField(l ? TEXT("ie") : TEXT("id")))) P[Planta + l * PorLado] = C.Pisa;
			}
		}
		return Poses.Add(Nome, P);
	};
	for (const auto& Par : Tudo->Values) Montar(FString(Par.Key));
	auto Chave = [&](const TArray<TSharedPtr<FJsonValue>>& K, float T) { FDKChave C; C.T = T; C.P = Pose(K[1]->AsString()); if (K.Num() > 2) C.P[QuadrilGira] += K[2]->AsNumber(); if (K.Num() > 3) C.P[QuadrilFrente] += K[3]->AsNumber(); return C; };
	for (const auto& Par : J->GetObjectField(TEXT("sequencias"))->Values)
	{
		FDKSequencia S; for (const TSharedPtr<FJsonValue>& K : Par.Value->AsArray()) S.Chaves.Add(Chave(K->AsArray(), K->AsArray()[0]->AsNumber()));
		S.Fechar(); Seqs.Add(FString(Par.Key), S);
	}
	for (const auto& Par : J->GetObjectField(TEXT("golpes"))->Values)
	{
		const FString Nome(Par.Key); const std::string Id = DK::Simples(Nome); const auto It = D->golpes.find(Id); const bool bInv = Nome == TEXT("investida"); if (It == D->golpes.end() && !bInv) continue;
		const dk::Golpe& G = bInv ? D->investida : It->second; const float Bate = G.bateAnim, Dur = G.durAnim; const TSharedPtr<FJsonObject> O = Par.Value->AsObject();
		double Passa = 0.1, Segura = 0.0; O->TryGetNumberField(TEXT("passa"), Passa); O->TryGetNumberField(TEXT("segura"), Segura); bool bLivre = false; O->TryGetBoolField(TEXT("livre"), bLivre);
		FDKSequencia S; for (const TSharedPtr<FJsonValue>& K : O->GetArrayField(TEXT("k"))) { const double t = K->AsArray()[0]->AsNumber(); S.Chaves.Add(Chave(K->AsArray(), t <= 1.0 ? t * (Bate - 0.01f) : Bate + (t - 1.0) * (Dur - Bate))); }
		const FDKChave Fim = S.Chaves.Last(), Arma = S.Chaves.Num() > 1 ? S.Chaves[S.Chaves.Num() - 2] : Fim; const float Voltas = FMath::RoundToFloat(Fim.P[QuadrilGira] / 360.f) * 360.f, Tomba = FMath::RoundToFloat(Fim.P[QuadrilFrente] / 360.f) * 360.f;
		FDKPose G0 = Pose(TEXT("g")); G0[QuadrilGira] += Voltas; G0[QuadrilFrente] += Tomba;
		if (!bLivre)
		{
			// passa do ponto com limite seguro (evita esticar/travar juntas), assenta e só então volta: é onde se vê o peso
			const float PassaLim = FMath::Clamp(static_cast<float>(Passa), 0.f, 0.14f);
			FDKChave M = Fim; M.T = Bate + 0.045f;
			for (int32 k = 0; k < Total; k++) if (k < QuadrilX + 3 || (k - OmbroSobe) % PorLado < Planta - OmbroSobe || k < OmbroSobe)
			{
				const float MaxDelta = k < QuadrilGira ? 4.5f : 14.f;
				M.P[k] += FMath::Clamp((Fim.P[k] - Arma.P[k]) * PassaLim, -MaxDelta, MaxDelta);
			}
			M.P.Limita(); S.Chaves.Add(M);
			FDKChave Q = Fim; Q.T = Bate + 0.045f + FMath::Max(0.05f, (Dur - Bate) * (0.22f + static_cast<float>(Segura))); Q.P.Rumo(G0, 0.12f); S.Chaves.Add(Q);
		}
		FDKChave R; R.T = FMath::Max(Dur + (bLivre ? 0.02f : 0.f), S.Chaves.Last().T + 0.08f); R.P = S.Chaves.Last().P; R.P.Rumo(G0, 0.8f); S.Chaves.Add(R);
		R.T += 0.2f; R.P = G0; S.Chaves.Add(R); S.Fechar(); Golpes.Add(Nome, S);
	}
	// passadas
	static const TCHAR* Lados[8] = { TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"), TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left") };
	const TSharedPtr<FJsonObject> Pa = A->GetObjectField(TEXT("passadas"));
	for (int32 Tipo = 0; Tipo < 3; Tipo++) for (int32 l = 0; l < 8; l++)
	{
		const bool bFrente = l == 0 || l == 1 || l == 7; const FString N = Tipo == Correndo && bFrente && l == 0 ? FString(TEXT("Corrida")) : FString(Tipo == Andando ? TEXT("Passo_") : TEXT("Trote_")) + Lados[l];
		const TSharedPtr<FJsonObject>* O; if (!Pa->TryGetObjectField(N, O)) { Faltando++; UE_LOG(LogTemp, Error, TEXT("Falta a passada %s"), *N); continue; }
		FPassada& X = Passos[Tipo][l]; X.Avanca = (*O)->GetNumberField(TEXT("avanca"));
		for (const TSharedPtr<FJsonValue>& Q : (*O)->GetArrayField(TEXT("quadros")))
		{
			const TArray<TSharedPtr<FJsonValue>>& V = Q->AsArray(); auto N0 = [&V](int32 i) { return static_cast<float>(V[i]->AsNumber()); }; FDKPose P;
			for (int32 i = 0; i < 6; i++) P[QuadrilX + i] = N0(i); for (int32 i = 0; i < 3; i++) P[TroncoFrente + i] = N0(6 + i);
			for (int32 s = 0; s < 2; s++) { const int32 b = 9 + s * 9, o = s * PorLado; for (int32 i = 0; i < 4; i++) P[BracoFrente + o + i] = N0(b + i); P[Planta + o] = 1.f; for (int32 i = 0; i < 5; i++) P[PlantaX + o + i] = N0(b + 4 + i); }
			X.Quadros.Add(P);
		}
	}
	// as que só acontecem uma vez, no mesmo formato; o lado direito é o espelho do esquerdo, com o outro pé
	if (const TSharedPtr<FJsonObject>* Es; A->TryGetObjectField(TEXT("especiais"), Es))
	{
		static const TCHAR* Tipos[QuantasUnicas] = { TEXT("Sai"), TEXT("Vira"), TEXT("Pousa"), TEXT("Tomba") };
		for (int32 Tipo = 0; Tipo < QuantasUnicas; Tipo++) for (int32 l = 0; l < 8; l++) for (int32 Pe = 0; Pe < 2; Pe++)
		{
			const TArray<TSharedPtr<FJsonValue>>* L = nullptr; if ((l > 0 && l < 4) || !(*Es)->TryGetArrayField(FString::Printf(TEXT("%s_%s_%s"), Tipos[Tipo], Lados[l], Pe ? TEXT("E") : TEXT("D")), L)) continue;
			for (const TSharedPtr<FJsonValue>& Q : *L)
			{
				const TArray<TSharedPtr<FJsonValue>>& V = Q->AsArray(); if (V.Num() < 27) { Faltando++; break; } auto N0 = [&V](int32 i) { return static_cast<float>(V[i]->AsNumber()); }; FDKPose P;
				for (int32 i = 0; i < 6; i++) P[QuadrilX + i] = N0(i); for (int32 i = 0; i < 3; i++) P[TroncoFrente + i] = N0(6 + i);
				for (int32 s = 0; s < 2; s++) { const int32 b = 9 + s * 9, o = s * PorLado; for (int32 i = 0; i < 4; i++) P[BracoFrente + o + i] = N0(b + i); P[Planta + o] = 1.f; for (int32 i = 0; i < 5; i++) P[PlantaX + o + i] = N0(b + 4 + i); }
				Unicas[Tipo][l][Pe].Add(P); if (l > 4) Unicas[Tipo][8 - l][1 - Pe].Add(P.Espelho());
			}
		}
	}
	// reações: cada quadro é uma diferença, na ordem quadril, tronco, cabeça e, de cada lado, ombro, braço e pé
	const TSharedPtr<FJsonObject> Re = Json(TEXT("reacoes.json")); if (!Re) { Faltando++; return; }
	static const int32 Lugar[11] = { OmbroSobe, OmbroFrente, BracoFrente, BracoAbre, BracoTorce, Cotovelo, PlantaX, PlantaY, PlantaZ, PlantaGira, PlantaPonta }, Parte[11] = { 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5 };
	for (const auto& Par : Re->GetObjectField(TEXT("capturas"))->Values)
	{
		const TSharedPtr<FJsonObject> O = Par.Value->AsObject(); float Ganho[6]; const TArray<TSharedPtr<FJsonValue>>& Ga = O->GetArrayField(TEXT("ganho")); for (int32 i = 0; i < 6; i++) Ganho[i] = Ga.IsValidIndex(i) ? static_cast<float>(Ga[i]->AsNumber()) : 1.f;
		FDKReacao R; for (const TSharedPtr<FJsonValue>& Q : O->GetArrayField(TEXT("quadros")))
		{
			const TArray<TSharedPtr<FJsonValue>>& V = Q->AsArray(); if (V.Num() < 34) { Faltando++; break; } FDKPose P;
			for (int32 i = 0; i < 12; i++) P[QuadrilX + (i < 6 ? i : i - 6 + TroncoFrente)] = V[i]->AsNumber() * Ganho[i < 6 ? 0 : i < 9 ? 1 : 2];
			for (int32 l = 0; l < 2; l++) for (int32 i = 0; i < 11; i++) P[Lugar[i] + l * PorLado] = V[12 + l * 11 + i]->AsNumber() * Ganho[Parte[i]];
			R.Quadros.Add(P);
		}
		Reacoes.Add(FString(Par.Key), R);
	}
	// poses inteiras (levantar) e o ciclo do voo mole
	if (const TSharedPtr<FJsonObject>* In; Re->TryGetObjectField(TEXT("inteiras"), In)) for (const auto& Par : (*In)->Values)
	{
		FDKReacao R; for (const TSharedPtr<FJsonValue>& Q : Par.Value->AsObject()->GetArrayField(TEXT("quadros")))
		{
			FDKPose P; if (!Inteira(Q->AsArray(), P)) { Faltando++; break; } R.Quadros.Add(P);
		}
		Reacoes.Add(FString(Par.Key), R);
	}
	for (const auto& Par : Re->GetObjectField(TEXT("dor"))->Values)
	{
		TArray<FString>& L = QuaisDores.Add(FString(Par.Key));
		for (const TSharedPtr<FJsonValue>& N : Par.Value->AsArray()) { if (Reacoes.Contains(N->AsString())) L.Add(N->AsString()); else { Faltando++; UE_LOG(LogTemp, Error, TEXT("Falta a captura %s em reacoes.json"), *N->AsString()); } }
	}
	// golpes capturados a 30 fps (opcional: se ausente, cai no movimentos.json). Os da Quaternius vêm depois e passam na frente: sem a linha de um golpe, volta o de antes
	GolpesCap.Reserve(256); // GolpeCap() devolve ponteiro: com os espelhados, a tabela não pode mudar de lugar
	LerGolpes(TEXT("capturas_golpes.json")); LerGolpes(TEXT("capturas_quaternius.json"));
}

void FDKAcervo::LerGolpes(const TCHAR* Arquivo)
{
	if (!FPaths::FileExists(FPaths::ProjectContentDir() / TEXT("Dados") / Arquivo)) return;
	const TSharedPtr<FJsonObject> Gc = Json(Arquivo); if (!Gc) return; const TSharedPtr<FJsonObject>* Lista;
	if (Gc->TryGetObjectField(TEXT("inteiras"), Lista)) for (const auto& Par : (*Lista)->Values)
	{
		FDKReacao R; for (const TSharedPtr<FJsonValue>& Q : Par.Value->AsObject()->GetArrayField(TEXT("quadros"))) { FDKPose P; if (!Inteira(Q->AsArray(), P)) { Faltando++; break; } R.Quadros.Add(P); }
		if (R.Quadros.Num() > 1) Reacoes.Add(FString(Par.Key), R);
	}
	if (Gc->TryGetObjectField(TEXT("golpes"), Lista)) for (const auto& Par : (*Lista)->Values)
	{
		const TSharedPtr<FJsonObject> O = Par.Value->AsObject(); if (!O) continue;
		FDKGolpeCaptura G; double D = 0.5, Imp = 0.25, FioV = 0.0, DuasV = 0.0;
		O->TryGetNumberField(TEXT("dur"), D); O->TryGetNumberField(TEXT("impacto"), Imp);
		O->TryGetNumberField(TEXT("fio"), FioV); O->TryGetNumberField(TEXT("duas"), DuasV);
		float Md0 = 0.f, Md1 = 0.f;
		if (const TArray<TSharedPtr<FJsonValue>>* Md; O->TryGetArrayField(TEXT("md"), Md) && Md->Num() >= 2) { Md0 = (*Md)[0]->AsNumber(); Md1 = (*Md)[1]->AsNumber(); }
		G.Dur = static_cast<float>(D); G.Impacto = static_cast<float>(Imp);
		for (const TSharedPtr<FJsonValue>& Q : O->GetArrayField(TEXT("quadros")))
		{
			FDKPose P; P[Fio] = static_cast<float>(FioV); P[Duas] = static_cast<float>(DuasV); P[MaoTorce] = Md0; P[MaoDobra] = Md1;
			if (!Inteira(Q->AsArray(), P)) { Faltando++; break; } G.Quadros.Add(P);
		}
		if (G.Quadros.Num()) GolpesCap.Add(FString(Par.Key), MoveTemp(G));
	}
}

const TArray<FDKAmostra>& FDKAcervo::Mostruario()
{
	static TArray<FDKAmostra> Tudo; static bool bLido = false; if (bLido) return Tudo; bLido = true;
	const TSharedPtr<FJsonObject> J = Json(TEXT("mostruario.json")); const TSharedPtr<FJsonObject>* L; if (!J || !J->TryGetObjectField(TEXT("animacoes"), L)) return Tudo;
	for (const auto& Par : (*L)->Values)
	{
		const TSharedPtr<FJsonObject> O = Par.Value->AsObject(); if (!O) continue; FDKAmostra M; M.Id = FString(Par.Key); O->TryGetStringField(TEXT("nome"), M.Nome); O->TryGetBoolField(TEXT("ciclo"), M.bCiclo); O->TryGetBoolField(TEXT("espada"), M.bEspada); double F = 0.0; O->TryGetNumberField(TEXT("fio"), F);
		if (const TArray<TSharedPtr<FJsonValue>>* U; O->TryGetArrayField(TEXT("uso"), U)) for (const TSharedPtr<FJsonValue>& N : *U) { FString Qual = N->AsString(), De; if (Qual.Split(TEXT("@"), &Qual, &De)) Qual += TEXT(" (") + De + TEXT(")"); M.Uso += (M.Uso.IsEmpty() ? TEXT("") : TEXT(", ")) + Qual; }
		for (const TSharedPtr<FJsonValue>& Q : O->GetArrayField(TEXT("quadros"))) { FDKPose P; P[Fio] = static_cast<float>(F); if (!Inteira(Q->AsArray(), P)) break; P.Limita(); M.Corpo.Quadros.Add(P); }
		if (M.Corpo.Quadros.Num() > 1) Tudo.Add(MoveTemp(M));
	}
	return Tudo;
}

/* ---------- vida e consertos ---------- */
void FDKMovimento::Vestir(const FString& Id) { Quem = Id; FDKAcervo::Pegar(); Reiniciar(); Tempo = GetTypeHash(Id) % 100; }

void FDKMovimento::Mudar(const FString& Id) { if (Quem == Id) return; Quem = Id; PoseVoo = Minha(TEXT("paira")); bVeloz = FDKAcervo::Pegar().Tem(TEXT("veloz_lado_") + Id) && FDKAcervo::Pegar().Tem(TEXT("veloz_tras_") + Id); }

void FDKMovimento::Reiniciar()
{
	const FString Q = Quem; const float T = Tempo; *this = FDKMovimento(); Quem = Q; Tempo = T; if (Q.IsEmpty()) return;
	PoseVoo = Minha(TEXT("paira")); bVeloz = FDKAcervo::Pegar().Tem(TEXT("veloz_lado_") + Q) && FDKAcervo::Pegar().Tem(TEXT("veloz_tras_") + Q);
}

void FDKMovimento::Vida(FDKPose& P, float K, float Cruzados) const
{
	const float R = FMath::Sin(Tempo * 1.9f) + 0.16f * FMath::Sin(Tempo * 3.8f - 0.5f), R2 = FMath::Sin(Tempo * 1.9f - 0.7f), A = FMath::Sin(Tempo * 0.83f + 1.f), B = FMath::Sin(Tempo * 0.57f), C = FMath::Sin(Tempo * 1.31f + 2.f);
	P[TroncoFrente] -= R * 1.9f * K; P[CabecaFrente] += R2 * 1.55f * K; P[QuadrilZ] += (R * 0.55f - 0.5f) * K; P[QuadrilX] += A * 1.35f * K; P[QuadrilLado] += A * 0.95f * K; P[TroncoLado] -= A * 1.25f * K; P[TroncoGira] += B * 2.25f * K; P[CabecaGira] -= B * 2.65f * K;
	for (int32 l = 0; l < 2; l++) { const int32 o = l * PorLado; const float S = l ? 1.f : -1.f; const float KB = K * (1.f - Cruzados); P[OmbroSobe + o] += R * 1.7f * K; P[BracoFrente + o] += (R2 * 1.9f + C * S * 1.65f) * KB; P[Cotovelo + o] += (C * 2.1f - R * S * 1.45f) * KB; P[BracoAbre + o] += R * 1.05f * KB; }
}

void FDKMovimento::PernasNoAr(FDKPose& P) const
{
	for (int32 l = 0; l < 2; l++)
	{
		const int32 o = l * PorLado; const float K = P[Planta + o]; if (K <= 0.f) continue;
		// a perna de apoio dobra e fica para trás; o balanço dela é o do voo
		const float Tras = P[PlantaY + o] < 0.f ? 1.f : 0.f, Quer[5] = { FMath::Lerp(24.f, -14.f, Tras), 7.f, 4.f, FMath::Lerp(56.f, 40.f, Tras), 42.f };
		for (int32 i = 0; i < 5; i++) P[CoxaFrente + o + i] = FMath::Lerp(P[CoxaFrente + o + i], Quer[i] + (PoseVoo[CoxaFrente + o + i] - Quer[i]) * 0.25f, K);
		P[Planta + o] = 0.f;
	}
}

void FDKMovimento::Tronco(FDKPose& P, const FDKPose& De, float K)
{
	for (int32 i = TroncoFrente; i < OmbroSobe; i++) P[i] += (De[i] - P[i]) * K;
	for (int32 l = 0; l < 2; l++) for (int32 i = OmbroSobe; i <= MaoDobra; i++) P[i + l * PorLado] += (De[i + l * PorLado] - P[i + l * PorLado]) * K;
	// o tronco de lá foi feito sobre um quadril virado de outro jeito
	P[TroncoGira] += (De[QuadrilGira] - Volta(P[QuadrilGira])) * K * 0.8f;
}

/* ---------- a cada quadro ---------- */
void FDKMovimento::Passo(float Dt, const FDKSituacao& Agora)
{
	S = Agora; if (Dt <= 0.f) return;
	Tempo += Dt;
	const FVector Bruta = (S.Vel - VelAntes) / Dt; VelAntes = S.Vel;
	Acel += (Bruta.GetClampedToMaxSize(320.f) - Acel) * DK::Amort(16.f, Dt); VelMacia += (S.Vel - VelMacia) * DK::Amort(22.f, Dt);
	const float Chato = FVector2D(S.Vel).Size(); const float W = Chato > 5.f ? Volta(S.RumoMundo - RumoAntes) / Dt : 0.f; RumoAntes = S.RumoMundo;
	Curva += (FMath::Clamp(W, -260.f, 260.f) - Curva) * DK::Amort(9.f, Dt);
	Voar(Dt); Andar(Dt);
}

void FDKMovimento::Voar(float Dt)
{
	const FVector& V = VelMacia; const float R = V.Size(), Chato = FVector2D(V).Size();
	if (S.bEsquiva && !bEraRapido) { DirEsquiva = S.Vel.GetSafeNormal(); if (S.Vel.Size() < 1.f) DirEsquiva = FVector(0, 1, 0); }
	if (S.bEsquiva && S.Vel.Size() > 8.f) DirEsquiva = S.Vel.GetSafeNormal();
	Esquiva += ((S.bEsquiva ? 1.f : 0.f) - Esquiva) * DK::Amort(S.bEsquiva ? 30.f : 9.f, Dt);
	const bool bLonge = S.bRapido && !S.bEsquiva;
	if (bLonge && TRapido <= 0.f && Cruza < 0.4f) Arranca = 0.f;
	TRapido = bLonge ? TRapido + Dt : 0.f; Arranca += Dt;
	if (bEraRapido && !bLonge && Cruza > 0.35f) { Freio = 1.f; FreioReto = Frontal; DirFreio = Chato > 1.f ? FVector2D(V.X, V.Y) / Chato : FVector2D(0, 1); } bEraRapido = bLonge;
	Freio = bLonge ? Freio * FMath::Exp(-Dt * 14.f) : Freio * FMath::Exp(-Dt * (Chato > 4.f ? 2.2f : 4.2f));
	const float QuerCruza = bLonge && Arranca > 0.06f ? 1.f : 0.f; Cruza += (QuerCruza - Cruza) * DK::Amort(QuerCruza > Cruza ? 17.f : 9.f, Dt);
	Turbo += ((S.bTurbo ? 1.f : bLonge ? Suave(0.45f, 1.1f, TRapido) : 0.f) - Turbo) * DK::Amort(6.f, Dt);
	const float M = Suave(1.f, 11.f, R), C = Cruza, F = Freio * (1.f - C);

	// quanto do voo é para a frente: até a diagonal é cruzeiro; de lado e de ré valem as poses do voo devagar, mais fortes. Subir e descer reto também é cruzeiro
	float Reto = 1.f;
	if (bVeloz)
	{
		Reto = 1.f - Suave(55.f, 85.f, FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(V.X), V.Y)));
		if (R > 4.f) Frontal += (FMath::Lerp(Reto, 1.f, Suave(0.75f, 0.95f, FMath::Abs(V.Z) / R)) - Frontal) * DK::Amort(C < 0.2f ? 40.f : 11.f, Dt); // quase parado, invertendo o lado, fica como estava
	}
	const float Cf = C * Frontal, Cl = C - Cf;

	// para onde o corpo aponta: parado encara o rival; no voo rápido a cabeça vai na frente. Quem sabe voar de lado e de ré continua encarando
	float QuerAz = 360.f * FMath::RoundToFloat(Azimute / 360.f);
	const float Rumo = Chato > 1.f ? FMath::RadiansToDegrees(FMath::Atan2(V.X, V.Y)) : 0.f;
	if (bVeloz && bLonge) QuerAz = Chato > 6.f ? FMath::Lerp(FMath::Clamp(static_cast<float>(V.X) * 1.5f, -20.f, 20.f), Rumo, Reto) : 0.f;
	else if (bLonge && Chato > 6.f) QuerAz = Azimute + Volta(Rumo - Azimute); else if (!bLonge) QuerAz += FMath::Clamp(V.X * 1.5f, -20.f, 20.f) * M;
	const float AzAntes = Azimute; Azimute += (QuerAz - Azimute) * DK::Amort(bLonge ? 9.f : 7.5f, Dt); const float GiraAz = (Azimute - AzAntes) / Dt;

	const FDKPose Paira = Minha(TEXT("paira")); FDKPose P = Paira, Veloz; const bool bMagnata = Quem == TEXT("roveda"); // ele não nada no ar: quem o carrega é o campo, e o corpo vai em pé
	auto DoPulo = [this](const TCHAR* Nome) -> const FDKPose& { const FDKAcervo& A = FDKAcervo::Pegar(); const FString Meu = FString(Nome) + TEXT("_") + Quem; return A.Pose(A.Tem(Meu) ? Meu : FString(Nome)); }; // a pose dele, se tiver; senão, a de todos
	{ // devagar: mistura as poses de cada direção pela parte que cada uma tem na velocidade
		const float Fr = FMath::Max(0.f, V.Y), Tr = FMath::Max(0.f, -V.Y), D = FMath::Max(0.f, V.X), E = FMath::Max(0.f, -V.X), Sb = FMath::Max(0.f, V.Z), Dc = FMath::Max(0.f, -V.Z), Soma = FMath::Max(0.01f, Fr + Tr + D + E + Sb + Dc);
		const FDKPose& Lado = DoPulo(TEXT("voo_lado")); const FDKPose LadoE = Lado.Espelho(); FDKPose Vai;
		Vai.Soma(DoPulo(TEXT("voo_frente")), Fr / Soma); Vai.Soma(DoPulo(TEXT("voo_tras")), Tr / Soma); Vai.Soma(Lado, D / Soma); Vai.Soma(LadoE, E / Soma); Vai.Soma(DoPulo(TEXT("voo_sobe")), Sb / Soma); Vai.Soma(DoPulo(TEXT("voo_desce")), Dc / Soma);
		P.Rumo(Vai, M * 0.85f);
		if (Cl > 0.f)
		{
			const FDKPose& L = Minha(TEXT("veloz_lado")); Veloz.Soma(L, D / Soma); Veloz.Soma(L.Espelho(), E / Soma); Veloz.Soma(Minha(TEXT("veloz_tras")), Tr / Soma);
			Veloz.Soma(DoPulo(TEXT("voo_frente")), Fr / Soma); Veloz.Soma(DoPulo(TEXT("voo_sobe")), Sb / Soma); Veloz.Soma(DoPulo(TEXT("voo_desce")), Dc / Soma);
		}
	}
	Cai += ((S.bQueda ? 1.f : 0.f) - Cai) * DK::Amort(S.bQueda ? 26.f : 12.f, Dt);
	if (S.bSalta) // quem não voa: joelho para cima subindo, encolhido no alto, braços abertos caindo
	{
		P = DoPulo(TEXT("pulo_topo")); P.Rumo(DoPulo(TEXT("pulo_sobe")), Suave(3.f, 13.f, V.Z)); P.Rumo(DoPulo(TEXT("pulo_cai")), Suave(3.f, 14.f, -V.Z));
	}
	// perto do chão e descendo, as pernas procuram o chão
	if (V.Z < -1.f && S.Altura < 3.2f) P.Rumo(DoPulo(TEXT("chega_no_chao")), Suave(3.2f, 0.6f, S.Altura) * (1.f - C) * (1.f - Cai));
	const float Pitch0 = P[QuadrilFrente], Gira0 = P[QuadrilGira] * (1.f - M * 0.6f);
	FDKPose Cruz = Minha(TEXT("cruzeiro")); Cruz.Rumo(Minha(TEXT("turbo")), Turbo);
	const bool bRasante = !S.bAr && !S.bHeroi; if (bRasante && !bMagnata) Cruz = Pose(TEXT("rasante")); else if (S.bSalta) Cruz = DoPulo(TEXT("pulo_bote"));
	if (Cl > 0.f) { Veloz.Rumo(Cruz, Frontal); P.Rumo(Veloz, C * FMath::Lerp(M, 1.f, Frontal)); } else P.Rumo(Cruz, C);
	P.Rumo(DoPulo(TEXT("freia")), (S.bSalta ? 0.4f : 1.f) * FMath::Min(1.f, F * 1.15f) * FMath::Lerp(0.35f, 1.f, FreioReto)); // os braços abertos à frente freiam quem ia para a frente
	if (Cai > 0.01f) P.Rumo(DoPulo(TEXT("queda")), Cai);
	const float Encolhe = Arranca < 0.15f ? FMath::Sin(FMath::Min(1.f, Arranca / 0.15f) * PI) : 0.f; P.Rumo(Pose(TEXT("recolhe")), Encolhe * (bMagnata ? 0.22f : 0.85f) * FMath::Lerp(0.5f, 1.f, Frontal));
	if (Esquiva > 0.01f)
	{
		static const FDKPose Le = Pose(TEXT("esquiva_lado")).Espelho(); FDKPose Q; const FVector D = DirEsquiva; const float X = FMath::Abs(D.X), Y = FMath::Abs(D.Y), Z = FMath::Abs(D.Z) * 0.6f, N = FMath::Max(0.01f, X + Y + Z);
		Q.Soma(D.X > 0.f ? Pose(TEXT("esquiva_lado")) : Le, X / N); Q.Soma(Pose(D.Y > 0.f ? TEXT("esquiva_frente") : TEXT("esquiva_tras")), Y / N); Q.Soma(Pose(TEXT("recolhe")), Z / N); P.Rumo(Q, Esquiva);
	}

	// inclinação do corpo inteiro
	const float Sobe = FMath::RadiansToDegrees(FMath::Atan2(V.Z, FMath::Max(Chato, 0.5f))), A1 = 1.f / 140.f; const FVector A(Acel * A1); // aceleração em partes de 140 m/s²
	const float Leve = Pitch0 + FMath::Clamp(V.Y * 2.1f, -24.f, 34.f) * M * (S.bSalta ? 0.55f : bMagnata ? 0.5f : 1.f) + FMath::Clamp(A.Y * 16.f, -20.f, 16.f), Deitado = bRasante && !bMagnata ? 50.f : S.bSalta ? 40.f - FMath::Clamp(Sobe * 0.35f, -22.f, 22.f) : FMath::Clamp((bMagnata ? 34.f + 14.f * Turbo : Quem == TEXT("raff") || Quem == TEXT("lendario") ? 58.f + 14.f * Turbo : 84.f) - (bMagnata ? 0.4f : 1.f) * Sobe, 4.f, bMagnata ? 70.f : 168.f); // o Raff voa de peito erguido, quase em pé, e só no turbo se joga de ombro
	// rápido de lado ou de ré: o corpo se deita para onde vai. A conta é no rumo do rival e o quadril pode estar um pouco virado
	const float Giro = bVeloz ? Azimute * C : 0.f, Sn = FMath::Sin(FMath::DegreesToRadians(Giro)), Cs = FMath::Cos(FMath::DegreesToRadians(Giro));
	const float CaiF = FMath::Clamp(V.Y * 1.2f, -40.f, 40.f) * M + FMath::Clamp(A.Y * 16.f, -20.f, 16.f), CaiL = FMath::Clamp(V.X * 1.2f, -42.f, 42.f) * M + FMath::Clamp(A.X * 13.f, -14.f, 14.f), VelozF = Pitch0 + CaiF * Cs + CaiL * Sn, VelozL = CaiL * Cs - CaiF * Sn;
	const float FreiaF = 34.f * FreioReto + 12.f * DirFreio.Y * (1.f - FreioReto), FreiaL = 10.f * DirFreio.X * (1.f - FreioReto); // na freada o corpo joga o peso contra o movimento
	const float Frente = Leve * (1.f - C) + Deitado * Cf + VelozF * Cl - F * FreiaF + Encolhe * 12.f * Frontal, Lado = (FMath::Clamp(V.X * 1.75f, -25.f, 25.f) * M + FMath::Clamp(A.X * 13.f, -14.f, 14.f)) * (1.f - C) + VelozL * Cl - F * FreiaL;
	const float Banca = FMath::Clamp(Curva * 0.52f + GiraAz * 0.1f, -66.f, 66.f) * Cf * (bRasante ? 0.45f : 1.f);
	if (Esquiva < 0.5f) { P[QuadrilFrente] = Frente; P[QuadrilLado] += Lado; P[QuadrilGira] = Gira0 * (1.f - C) + Giro; P[QuadrilTorce] = -Banca; }
	else P[QuadrilTorce] = 0.f;

	// o que é leve fica para trás: braços e pernas arrastam conforme a aceleração e o giro
	const float Solto = 1.f - C * 0.45f; const FVector Puxa(FMath::Clamp(A.X, -1.3f, 1.3f) * Solto, FMath::Clamp(A.Y, -1.3f, 1.3f) * Solto, FMath::Clamp(A.Z, -1.3f, 1.3f) * Solto); const float Gz = FMath::Clamp(GiraAz / 500.f, -1.f, 1.f);
	P[TroncoFrente] += Puxa.Y * 7.f; P[TroncoLado] += Puxa.X * 9.f; P[TroncoGira] += Gz * 20.f + (Cf * FMath::Clamp(Curva * 0.12f, -16.f, 16.f)); P[CabecaGira] += Gz * 24.f + Cf * FMath::Clamp(Curva * 0.16f, -24.f, 24.f); P[CabecaLado] -= Lado * 0.45f; P[CabecaFrente] -= Puxa.Y * 6.f;
	P[CabecaGira] -= Giro * Cl * 0.8f; P[CabecaFrente] -= VelozF * Cl * 0.4f; // de lado e de ré os olhos ficam no rival
	for (int32 l = 0; l < 2; l++)
	{
		const int32 o = l * PorLado; const float X = l ? -1.f : 1.f; // 1 na direita
		P[CoxaFrente + o] -= Puxa.Y * 20.f; P[Joelho + o] += FMath::Abs(Puxa.Y) * 14.f - Puxa.Z * 14.f; P[CoxaAbre + o] -= Puxa.X * X * 17.f + Gz * X * 10.f; P[BracoFrente + o] -= Puxa.Y * 24.f * (1.f - Cf); P[BracoAbre + o] -= Puxa.X * X * 16.f + Puxa.Z * 16.f; P[CoxaTorce + o] += Gz * X * 8.f;
		// a perna de dentro da curva recolhe
		P[Joelho + o] += FMath::Max(0.f, Banca * X) * 0.45f; P[BracoAbre + o] += FMath::Abs(Banca) * 0.12f * C;
	}

	// nunca parado: boia e respira devagar no lugar, treme com o vento na velocidade
	const float t = Tempo, Bo = S.bSalta ? 0.f : (1.f - C) * (1.f - M * 0.6f), Ve = C; // quem pula não boia
	P[QuadrilZ] += (FMath::Sin(t * 1.55f) * 4.2f + FMath::Sin(t * 0.71f + 1.f) * 2.4f) * Bo; P[QuadrilX] += FMath::Sin(t * 0.93f + 0.4f) * 3.6f * Bo; P[QuadrilY] += FMath::Sin(t * 0.67f + 2.f) * 2.6f * Bo;
	P[QuadrilFrente] += FMath::Sin(t * 1.55f - 0.9f) * 2.1f * Bo + FMath::Sin(t * 7.3f) * 0.9f * Ve; P[QuadrilLado] += FMath::Sin(t * 0.93f - 0.5f) * 2.4f * Bo; P[QuadrilTorce] += FMath::Sin(t * 0.51f) * 3.f * Bo + (FMath::Sin(t * 3.1f) * 2.4f + FMath::Sin(t * 8.3f) * 0.8f) * Ve;
	for (int32 l = 0; l < 2; l++)
	{
		const int32 o = l * PorLado; const float d = l * 1.9f;
		P[CoxaFrente + o] += FMath::Sin(t * 1.55f - 1.6f - d) * 5.f * Bo + FMath::Sin(t * 9.1f + d * 1.6f) * 1.9f * Ve; P[Joelho + o] += FMath::Sin(t * 1.55f - 2.3f - d) * 7.f * Bo + (FMath::Sin(t * 9.1f - 0.9f + d * 1.6f) * 3.f + 1.f) * Ve; P[CoxaAbre + o] += FMath::Sin(t * 0.93f + d) * 1.8f * Bo; P[Pe + o] += FMath::Sin(t * 1.21f - d) * 5.f * Bo;
		P[BracoFrente + o] += FMath::Sin(t * 1.55f - 1.1f + d) * 4.2f * Bo + FMath::Sin(t * 6.7f + d) * 1.f * Ve; P[BracoAbre + o] += FMath::Sin(t * 1.55f - 0.6f) * 3.f * Bo; P[Cotovelo + o] += FMath::Sin(t * 1.17f + d) * 5.f * Bo;
	}
	Vida(P, 0.7f * (1.f - C));
	P[QuadrilZ] += S.bAr ? 0.f : 6.f * (bRasante ? Cl : C); // o rasante já vai rente ao chão; de lado e de ré as pernas pendem e o corpo sobe um pouco

	// uma mola para cada ângulo. Quadril firme, tronco logo atrás, braços e pernas mais soltos: peso e fluidez aérea sem oscilar
	const float H = FMath::Min(Dt, 0.05f) * 0.5f;
	for (int32 n = 0; n < 2; n++) for (int32 k = 0; k < Total; k++)
	{
		const int32 b = k < OmbroSobe ? k : (k - OmbroSobe) % PorLado + OmbroSobe; const bool bQ = b < TroncoFrente, bT = b < CabecaFrente, bCab = b < OmbroSobe, bBr = b <= MaoDobra;
		const float W0 = (bQ ? 15.5f : bT ? 13.5f : bCab ? 16.5f : b == Cotovelo || b == Joelho ? 11.f : bBr ? 12.5f : 11.5f) * (1.f + 0.7f * Esquiva + 0.5f * FMath::Clamp(1.f - Arranca * 2.2f, 0.f, 1.f)), Z0 = bQ ? 0.86f : bT ? 0.78f : bCab ? 0.88f : 0.66f;
		VelVoo[k] += ((P[k] - PoseVoo[k]) * W0 * W0 - VelVoo[k] * 2.f * Z0 * W0) * H; PoseVoo[k] += VelVoo[k] * H;
	}
	// o rumo já foi amaciado: entra direto, senão a mola giraria pelo caminho errado
	for (int32 l = 0; l < 2; l++) PoseVoo[Planta + l * PorLado] = 0.f;
	Mexido = M;
}

/** começa pelo lado para onde o corpo já vai; sem captura para o pé pedido, sai com o outro */
void FDKMovimento::Comecar(int32 Tipo, int32 Pe, float Forca)
{
	const FDKAcervo& A = FDKAcervo::Pegar(); if (Forca < 0.02f) return;
	const int32 Lado = (FMath::RoundToInt32(FMath::RadiansToDegrees(FMath::Atan2(RumoChao.X, RumoChao.Y)) / 45.f) + 8) % 8;
	if (Tipo == FDKAcervo::Tombando && !A.Unica(Tipo, Lado, 0).Num() && !A.Unica(Tipo, Lado, 1).Num()) Tipo = FDKAcervo::Pousando;
	if (!A.Unica(Tipo, Lado, Pe).Num()) Pe = 1 - Pe; if (!A.Unica(Tipo, Lado, Pe).Num()) return;
	Unica = Tipo; UnicaPe = Pe; UnicaVai = 0.f; UnicaForca = Forca; for (int32 i = 0; i < 8; i++) UnicaLado[i] = i == Lado ? 1.f : 0.f;
	Fase = Pe ? 0.f : 0.5f; // o pé de apoio acabou de pisar: o outro chega em meio ciclo
}

void FDKMovimento::Pousar(bool bPesado, float Forca)
{
	if (Quem.IsEmpty() || S.bPasseio || FVector2D(S.Vel).Size() < 3.f) return;
	Comecar(bPesado ? FDKAcervo::Tombando : FDKAcervo::Pousando, Fase < 0.5f ? 1 : 0, Forca);
}

void FDKMovimento::Andar(float Dt)
{
	const FDKAcervo& A = FDKAcervo::Pegar(); const FVector2D V(S.Vel.X, S.Vel.Y); const float R = V.Size(), Vinha = Anda; // Vinha: quanto já andava antes deste quadro
	Anda += (Suave(S.bPasseio ? 0.25f : 0.7f, S.bPasseio ? 1.5f : 3.2f, R) - Anda) * DK::Amort(17.f, Dt); Corre += (Suave(6.5f, 9.5f, R) - Corre) * DK::Amort(10.f, Dt);
	Trota = Anda < 0.05f ? Suave(2.f, 5.f, R) : Trota + (Suave(2.f, 5.f, R) - Trota) * DK::Amort(11.f, Dt); // parar ou inverter não troca trote por passo num quadro só
	const bool bPisa = Atual == TEXT("chao") && !S.bAr && !S.bRapido && !S.bEsquiva; bool bVirou = false; Pico = FMath::Max(R, Pico * FMath::Exp(-4.f * Dt));
	if (R > 0.8f)
	{
		const FVector Novo(V.X / R, V.Y / R, 0.f); if (Anda > 0.02f && Atual == TEXT("chao") && (Novo | RumoChao) < 0.3f) { MeiaVida = 0.06f; bTroca = true; bVirou = Vinha > 0.25f && (Novo | RumoChao) < -0.3f; } // inverteu o rumo: troca de passada sem pulo
		RumoChao = Novo;
	}
	float G = FMath::RadiansToDegrees(FMath::Atan2(RumoChao.X, RumoChao.Y)) / 45.f; if (G < 0.f) G += 8.f; const int32 a = FMath::FloorToInt32(G) % 8, b = (a + 1) % 8; const float u = G - FMath::FloorToFloat(G);
	float Passada = 0.f; for (int32 i = 0; i < 8; i++) { const float Q = i == a ? 1.f - u : i == b ? u : 0.f; PesoLado[i] = Anda < 0.05f ? Q : PesoLado[i] + (Q - PesoLado[i]) * DK::Amort(13.f, Dt); Passada += PesoLado[i] * FMath::Lerp(A.Avanco(FDKAcervo::Andando, i), A.Avanco(FDKAcervo::Trotando, i), Trota); }
	// arrancada e inversão de rumo: a primeira passada é outra
	if (bPisa && !S.bPasseio && R > 0.8f)
	{
		if (bVirou) Comecar(FDKAcervo::Virando, Fase < 0.5f ? 1 : 0, Suave(4.f, 8.f, Pico)); // empurra o chão com o pé que está nele
		else if (RAntes <= 0.8f && Vinha <= 0.25f) // sai com o pé que ficou para trás. A força vem da velocidade a que ele vai chegar (as regras aceleram com amortecimento 11)
		{
			const FVector Para = S.Ator.TransformVectorNoScale(FVector(RumoChao.Y, RumoChao.X, 0.f)); const bool bEsq = Pisa[0].bPreso && Pisa[1].bPreso && (Pisa[1].Lugar | Para) < (Pisa[0].Lugar | Para);
			Comecar(FDKAcervo::Saindo, bEsq ? 1 : 0, Suave(4.f, 8.f, R / DK::Amort(11.f, FMath::Max(Dt, 1.f / 60.f))));
		}
	}
	RAntes = R;
	// mais depressa que a captura: metade vira passada maior, metade vira ritmo
	const float Nat = FMath::Max(100.f, Passada) * S.Escala, Quer = R * 100.f / Nat; Estica = S.bPasseio && R < 4.f ? FMath::Clamp(FMath::Pow(Quer / 0.94f, 0.5f), 0.55f, 1.25f) * (S.bMarcha ? 1.1f : 1.f) : FMath::Clamp(FMath::Pow(Quer / 1.75f, 0.55f), 0.55f, 1.5f); Ritmo = Quer / Estica; Fase += Ritmo * Dt; Fase -= FMath::FloorToFloat(Fase);
	if (Anda < 0.03f && R < 0.5f) Fase = 0.f;
	if (Unica >= 0)
	{
		UnicaVai += Ritmo * Dt; for (int32 i = 0; i < 8; i++) UnicaLado[i] += ((i == a ? 1.f - u : i == b ? u : 0.f) - UnicaLado[i]) * DK::Amort(13.f, Dt);
		UnicaPeso = UnicaForca * (1.f - Suave(0.65f, 1.4f, UnicaVai)) * FMath::Lerp(1.f, Suave(3.f, 6.f, R), Suave(0.f, 0.35f, UnicaVai)); // some dentro da passada comum; se ele nem chega a correr, some antes
		if (UnicaVai >= FDKAcervo::UnicaFim || S.bAr || S.bRapido || S.bEsquiva || (Anda < 0.03f && R < 0.5f)) { Unica = -1; UnicaPeso = 0.f; }
	}
}

FDKPose FDKMovimento::Descanso(float K) const
{
	FDKPose G = Minha(TEXT("guarda"));
	if (Quem == TEXT("marcao") || Quem == TEXT("lee")) if (const FDKReacao* Gl = FDKAcervo::Pegar().Reacao(TEXT("Guarda_Luta"))) G = Gl->Ciclo(Tempo);
	// quem tem a guarda e o repouso capturados respira, troca o peso de perna e mexe os braços como gente; o giro do pulso, que a captura não traz, é o da pose feita à mão
	auto Viva = [this](const TCHAR* Qual, const FDKPose& Base) { const FDKReacao* C = FDKAcervo::Pegar().Reacao(FString(Qual) + Quem); if (!C) return Base; FDKPose Q = C->Ciclo(Tempo); Q[Fio] = Base[Fio]; Q[Duas] = Base[Duas]; for (int32 l = 0; l < 2; l++) for (int32 i = MaoTorce; i <= MaoDobra; i++) Q[i + l * PorLado] = Base[i + l * PorLado]; return Q; };
	G = Viva(TEXT("Guarda_"), G); const FDKPose R = Viva(TEXT("Repouso_"), Minha(TEXT("repouso"))); FDKPose P = G; P.Rumo(R, K);
	if (!CruzaBracos()) return P;
	// o esquerdo entra primeiro, junto ao peito, e o direito fecha por cima: fechando juntos, uma luva atravessa a outra
	const float Vai[2] = { FMath::SmoothStep(0.3f, 1.f, K), FMath::SmoothStep(0.f, 0.65f, K) }, Volteia = FMath::Square(FMath::Sin(PI * FMath::Clamp(K, 0.f, 1.f)));
	for (int32 l = 0; l < 2; l++) for (int32 i = OmbroSobe; i <= MaoDobra; i++) { const int32 k = i + l * PorLado; P[k] = FMath::Lerp(G[k], R[k], Vai[l]); }
	P[BracoFrente] += 30.f * Volteia; P[BracoTorce] -= 12.f * Volteia; return P;
}

float FDKMovimento::CorridaNinja() const
{
	if (Quem != TEXT("lee") && Quem != TEXT("marcao")) return 0.f;
	if (S.bAr || S.bRapido || S.bEsquiva) return 0.f;
	return Anda * FMath::SmoothStep(0.12f, 0.72f, Trota) * FMath::SmoothStep(0.18f, 0.58f, static_cast<float>(RumoChao.Y));
}

/** o passo capturado pisa quase numa linha só e joga o quadril 6 graus para cada lado, com o tronco compensando: no corpo do Boris, rebola. Aqui os pés vão na largura do quadril, com a ponta para fora; o quadril e os ombros mal se mexem, o peito fica aberto e quem anda são as pernas */
static void Marchar(FDKPose& C)
{
	C[QuadrilX] *= 0.5f; C[QuadrilLado] *= 0.12f; C[QuadrilGira] *= 0.35f; C[QuadrilFrente] *= 0.5f;
	C[TroncoLado] *= 0.12f; C[TroncoGira] = (C[TroncoGira] - 2.7f) * 0.4f; C[TroncoFrente] = -4.f + (C[TroncoFrente] + 3.f) * 0.25f; // 2,7 e -3: o meio de cada balanço na captura
	static constexpr float MeioX[2] = { 10.9f, 2.f }, MeioGira[2] = { 2.f, 3.f };
	for (int32 l = 0; l < 2; l++)
	{
		const int32 o = l * PorLado; C[PlantaX + o] = 13.5f + (C[PlantaX + o] - MeioX[l]) * 0.3f; C[PlantaGira + o] = 9.f + (C[PlantaGira + o] - MeioGira[l]) * 0.3f;
		C[OmbroFrente + o] = -5.f; C[BracoFrente + o] *= 0.65f; C[BracoAbre + o] = 11.f + (C[BracoAbre + o] - 6.f) * 0.3f; C[BracoTorce + o] = 6.f; C[Cotovelo + o] = 20.f + (C[Cotovelo + o] - 20.f) * 0.3f; // o braço balança do ombro, pesado, sem o cotovelo dobrar a cada passo
	}
}

FDKPose FDKMovimento::Chao(const FDKPose& Parado, float Cruzados) const
{
	FDKPose P = Parado; Vida(P, 1.f, Cruzados);
	if (Anda <= 0.001f) return P;
	const FDKAcervo& A = FDKAcervo::Pegar(); const float R = FVector2D(S.Vel).Size(); FDKPose C; float Soma = 0.f;
	for (int32 i = 0; i < 8; i++)
	{
		if (PesoLado[i] < 0.004f) continue;
		FDKPose Q = A.Passada(FDKAcervo::Andando, i, Fase); if (Trota > 0.f) { FDKPose T = A.Passada(FDKAcervo::Trotando, i, Fase); if (i == 0 && Corre > 0.f) T.Rumo(A.Passada(FDKAcervo::Correndo, i, Fase), Corre); Q.Rumo(T, Trota); }
		C.Soma(Q, PesoLado[i]); Soma += PesoLado[i];
	}
	for (int32 k = 0; k < Total; k++) C[k] /= FMath::Max(Soma, 0.01f);
	if (S.bMarcha) Marchar(C);
	float Uma = 0.f;
	if (Unica >= 0 && UnicaPeso > 0.001f) // a arrancada, a virada ou o pouso entram no lugar da passada, no mesmo ponto dela
	{
		FDKPose Q; float Tem = 0.f; for (int32 i = 0; i < 8; i++) if (UnicaLado[i] > 0.004f) if (const TArray<FDKPose>& F = A.Unica(Unica, i, UnicaPe); F.Num() > 1)
		{
			const float x = FMath::Clamp(UnicaVai / FDKAcervo::UnicaFim, 0.f, 1.f) * (F.Num() - 1); const int32 k = FMath::Min(FMath::FloorToInt32(x), F.Num() - 2); FDKPose T = F[k]; T.Rumo(F[k + 1], x - k); Q.Soma(T, UnicaLado[i]); Tem += UnicaLado[i];
		}
		if (Tem > 0.01f) { for (float& V : Q.V) V /= Tem; Uma = UnicaPeso * Suave(0.f, 0.5f, Tem); C.Rumo(Q, Uma); }
	}
	const FVector2D U(RumoChao.X, RumoChao.Y);
	for (int32 l = 0; l < 2; l++) // a passada cresce só na direção em que o corpo anda
	{
		const int32 o = l * PorLado; const float X = l ? -1.f : 1.f; const float F = (C[PlantaX + o] * X * U.X + C[PlantaY + o] * U.Y) * (Estica - 1.f); C[PlantaX + o] += F * U.X * X; C[PlantaY + o] += F * U.Y; C[PlantaZ + o] = FMath::Max(0.f, C[PlantaZ + o]);
	}
	C[QuadrilZ] -= FMath::Max(0.f, Estica - 1.f) * 16.f;
	// o quadril vira para onde corre; o peito e a cabeça continuam no rival
	const float Vira = C[QuadrilGira]; C[TroncoGira] -= Vira * 0.42f; C[CabecaGira] = FMath::Clamp(-(Vira + C[TroncoGira]), -74.f, 74.f); C[CabecaFrente] = -(C[QuadrilFrente] + C[TroncoFrente]) * 0.7f;
	// cai para onde acelera: a conta é no rumo do lutador e o quadril está virado
	const FVector Ac = Acel / 140.f * (1.f - 0.8f * Uma); // a captura da arrancada já vem inclinada
	const float ParaFrente = Corre * 5.f * FMath::Max(0.f, static_cast<float>(RumoChao.Y)) + FMath::Clamp(static_cast<float>(Ac.Y) * 13.f, -15.f, 13.f), ParaLado = FMath::Clamp(static_cast<float>(Ac.X) * 13.f + static_cast<float>(S.Vel.X) * 0.35f, -11.f, 11.f), Sn = FMath::Sin(FMath::DegreesToRadians(Vira)), Cs = FMath::Cos(FMath::DegreesToRadians(Vira));
	C[QuadrilFrente] += ParaFrente * Cs + ParaLado * Sn; C[QuadrilLado] += ParaLado * Cs - ParaFrente * Sn;
	if (Quem == TEXT("boris")) { const FDKPose& G = Minha(TEXT("guarda")); for (int32 i = E(OmbroSobe); i <= E(MaoDobra); i++) C[i] += (G[i] - C[i]) * 0.8f; } // corre com a mão na bainha
	else if (Quem == TEXT("lee") || Quem == TEXT("marcao"))
	{
		// Corrida Ninja fiel ao anime (Naruto / Might Guy): tronco inclinado à frente e braços baixos/juntos à lateral das costas, levemente erguidos atrás do quadril (sem abrir feito avião!)
		const float Ninja = FMath::SmoothStep(0.14f, 0.75f, Trota) * FMath::SmoothStep(0.22f, 0.62f, static_cast<float>(RumoChao.Y));
		if (Ninja > 0.005f)
		{
			const float Sprint = FMath::Clamp(Corre, 0.f, 1.f);
			const float OndaPasso = FMath::Sin(Fase * 2.f * UE_TWO_PI); // 2 batidas suaves por ciclo de passada
			const float BalancoAlt = FMath::Sin(Fase * UE_TWO_PI);      // leve alternância natural D/E
			C[QuadrilZ] -= (4.5f + 2.5f * Sprint) * Ninja - OndaPasso * 1.2f * Ninja;
			C[QuadrilFrente] = FMath::Lerp(C[QuadrilFrente], 13.f + 5.f * Sprint + OndaPasso * 1.2f, Ninja);
			C[TroncoFrente] = FMath::Lerp(C[TroncoFrente], 19.f + 5.f * Sprint - OndaPasso * 1.0f, Ninja);
			C[TroncoGira] *= (1.f - 0.55f * Ninja);
			C[TroncoLado] *= (1.f - 0.35f * Ninja);
			C[CabecaFrente] = -(C[QuadrilFrente] + C[TroncoFrente]) * 0.88f; // olhos cravados no rival à frente
			for (int32 l = 0; l < 2; l++)
			{
				const int32 o = l * PorLado;
				const float Sgn = l ? -1.f : 1.f;
				const float VentoBr = OndaPasso * (1.8f + 1.2f * Sprint) + BalancoAlt * Sgn * 2.4f;
				// Com o tronco inclinado ~35°-42°, BracoFrente em -20°..-28° posiciona os braços rente à lateral das costas/quadril, levemente inclinados para trás/cima (estilo Naruto!)
				C[OmbroSobe + o] = FMath::Lerp(C[OmbroSobe + o], -5.f + OndaPasso * 1.0f, Ninja);
				C[OmbroFrente + o] = FMath::Lerp(C[OmbroFrente + o], -9.f - 3.f * Sprint, Ninja);
				C[BracoFrente + o] = FMath::Lerp(C[BracoFrente + o], -18.f - 9.f * Sprint + VentoBr, Ninja);
				C[BracoAbre + o] = FMath::Lerp(C[BracoAbre + o], 9.f + 3.f * Sprint + FMath::Abs(OndaPasso) * 1.2f, Ninja);
				C[BracoTorce + o] = FMath::Lerp(C[BracoTorce + o], 6.f, Ninja);
				C[Cotovelo + o] = FMath::Lerp(C[Cotovelo + o], 16.f - 3.f * Sprint + FMath::Sin(Fase * 2.f * UE_TWO_PI - 0.7f + l * 0.8f) * 3.0f, Ninja);
				C[MaoTorce + o] = FMath::Lerp(C[MaoTorce + o], 0.f, Ninja);
				C[MaoDobra + o] = FMath::Lerp(C[MaoDobra + o], 0.f, Ninja);
			}
		}
	}
	else if (Quem == TEXT("raff") || Quem == TEXT("lendario")) for (int32 l = 0; l < 2; l++) { C[BracoAbre + l * PorLado] += 9.f; C[BracoFrente + l * PorLado] *= 1.15f; C[OmbroSobe + l * PorLado] += FMath::Abs(C[TroncoGira]) * 0.25f; if (!l) { C[TroncoGira] *= 1.3f; C[TroncoLado] *= 1.35f; C[QuadrilLado] *= 1.3f; } } // pesado: os ombros e o quadril balançam com a passada, e os braços vão soltos, um pouco afastados do corpo
	if (Quem == TEXT("mario")) // de espada na mão: no passo de luta as duas seguram o cabo; correndo, ela vai solta para trás e só a esquerda balança
	{
		const FDKPose &G = Minha(TEXT("guarda")), &B = Minha(TEXT("corre")); const float Solta = FMath::SmoothStep(0.35f, 0.9f, Trota) * FMath::Max(0.f, static_cast<float>(RumoChao.Y)); FDKPose Q = G; Q.Rumo(B, Solta);
		for (int32 i = E(OmbroSobe); i <= E(MaoDobra); i++) Q[i] = FMath::Lerp(G[i], FMath::Lerp(B[i], C[i], 0.75f), Solta);
		C[Fio] = Q[Fio]; C[Duas] = Q[Duas]; for (int32 l = 0; l < 2; l++) for (int32 i = OmbroSobe; i <= MaoDobra; i++) { const int32 k = i + l * PorLado; C[k] += (Q[k] - C[k]) * (l ? 1.f : FMath::Lerp(1.f, 0.85f, Solta)); }
	}
	P.Rumo(C, Anda); return P;
}

void FDKMovimento::Mostra(const FString& Chave, const FDKPose& Novo, float Meia, bool bDeNovo)
{
	Alvo = Novo; if (Chave != Atual || bDeNovo) { Atual = Chave; MeiaVida = FMath::Max(0.016f, Meia); bTroca = true; }
}

const FDKPose& FDKMovimento::Fim(float Dt, bool bNoChao)
{
	FDKPose P = Alvo;
	if (bTroca && bTem)
	{
		// herda a diferença e a velocidade com freio orgânico para evitar esticamento ou pulo seco entre golpes
		for (int32 k = 0; k < Total; k++)
		{
			float D = Saida[k] - P[k]; if (k == QuadrilGira || k == QuadrilFrente || k == QuadrilTorce) D = Volta(D);
			Resto[k] = D;
			const float MaxV = k < QuadrilGira ? 180.f : 520.f;
			float V = Dt > 0.f ? FMath::Clamp((Saida[k] - SaidaAntes[k]) / Dt, -MaxV, MaxV) * 0.35f : 0.f;
			if (k <= QuadrilTorce && FMath::Abs(Saida[k] - SaidaAntes[k]) > 90.f) V = 0.f;
			if (V * D > 0.f) V *= 0.45f; // velocidade afastando do novo alvo freia antes de virar
			RestoVel[k] = V;
		}
	}
	else if (!bTem) { Resto = FDKPose(); RestoVel = FDKPose(); }
	if (bTroca && MeiaVida <= 0.018f) for (float& R : Resto.V) R *= 0.45f; // pancada: aparece firme no impacto sem quebrar a fluidez
	bTroca = false; bTem = true;
	if (Dt > 0.f) // mola crítica orgânica em 3 cadeias (centro firme -> tronco/ombros -> membros/cabeça com follow-through humano)
	{
		const float Passo = FMath::Min(Dt, 0.05f), Base = FMath::Max(0.018f, MeiaVida);
		const float YQuadril = 1.32f / Base, YTronco = 1.15f / Base, YMembro = 0.96f / Base;
		const float ExQ = FMath::Exp(-YQuadril * Passo), ExT = FMath::Exp(-YTronco * Passo), ExM = FMath::Exp(-YMembro * Passo);
		for (int32 k = 0; k < Total; k++)
		{
			const bool bQ = k < TroncoFrente, bT = k < CabecaFrente;
			const float Y = bQ ? YQuadril : bT ? YTronco : YMembro;
			const float Ex = bQ ? ExQ : bT ? ExT : ExM;
			const float J = RestoVel[k] + Resto[k] * Y; Resto[k] = Ex * (Resto[k] + J * Passo); RestoVel[k] = Ex * (RestoVel[k] - J * Y * Passo);
		}
	}
	P.Soma(Resto, 1.f);
	// micro-respiração e maleabilidade humana sutil em poses sustentadas (evita boneco congelado/duro ao carregar ki ou poder)
	if (Atual != TEXT("chao") && Atual != TEXT("voo") && Atual != TEXT("soberano3")) // no espaço o Dedos tem a respiração própria, lenta
	{
		const float Pulso = FMath::Sin(Tempo * 3.4f) * 0.55f + FMath::Sin(Tempo * 7.8f) * 0.25f;
		P[TroncoFrente] += Pulso * 1.1f;
		P[CabecaFrente] -= Pulso * 0.8f;
		for (int32 l = 0; l < 2; l++)
		{
			const int32 o = l * PorLado;
			P[OmbroSobe + o] += Pulso * 1.2f;
			P[Cotovelo + o] += FMath::Sin(Tempo * 4.2f + l * 1.4f) * 1.1f;
		}
	}
	if (Dt > 0.f || !bTem) SaidaAntes = Saida;
	Saida = P; Saida.Limita(); // a passagem herda daqui, antes dos pés
	FDKPose& Fora = Alvo; Fora = Saida; Pes(Dt, Fora, bNoChao); return Fora;
}

/** cada pé no seu chão: numa cratera, no entulho ou numa pedra, um fica mais alto que o outro e a sola deita na ladeira. O quadril desce o que faltar de perna. No plano não muda nada */
void FDKMovimento::Relevar(float Dt, FDKPose& P, const bool* bPlanta, const float* Ergue)
{
	const float Yaw = S.Ator.Rotator().Yaw, Teto = 45.f * S.Escala; const FVector2D Frente(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw))), Direita(-Frente.Y, Frente.X); float Menor = 1e9f, Falta = 0.f; const float Z0 = P[QuadrilZ];
	for (int32 l = 0; l < 2; l++)
	{
		FPe& F = Pisa[l]; const int32 o = l * PorLado; const float X = l ? -1.f : 1.f; if (!bPlanta[l] || !S.Relevo) { F.bSolo = false; continue; }
		const FVector2D Aqui(F.Lugar.X, F.Lugar.Y); F.Idade += Dt;
		if (!F.bSolo || F.Idade > 0.2f || FVector2D::DistSquared(Aqui, F.Onde) > 1.0) // pé parado não mede de novo a cada quadro, mas o chão dele pode quebrar
		{
			if (F.bSolo) { if (FVector2D::DistSquared(Aqui, F.Onde) > 3600.0) F.bSolo = false; else F.Solo += F.MedeSobe | (Aqui - F.Onde); } // correndo na ladeira, o chão sobe junto com o pé: o amaciado é só para lasca e degrau
			// degrau, beirada de telhado e parede não são ladeira: ali o pé fica na altura do corpo, como antes
			const double H = S.Relevo(Aqui.X, Aqui.Y), Q = H - S.Solo; F.MedeSolo = S.Solo + Q * (1.f - Suave(Teto, Teto * 1.35f, FMath::Abs(Q))); F.Onde = Aqui; F.Idade = 0.f;
			constexpr double Passo = 11.0; const double Xa = S.Relevo(Aqui.X - Passo, Aqui.Y), Xb = S.Relevo(Aqui.X + Passo, Aqui.Y), Ya = S.Relevo(Aqui.X, Aqui.Y - Passo), Yb = S.Relevo(Aqui.X, Aqui.Y + Passo);
			const double Pulo = FMath::Max(FMath::Max(FMath::Abs(Xa - H), FMath::Abs(Xb - H)), FMath::Max(FMath::Abs(Ya - H), FMath::Abs(Yb - H)));
			F.MedeSobe = Pulo > 18.0 || FMath::Abs(Q) > Teto ? FVector2D::ZeroVector : (FVector2D(Xb - Xa, Yb - Ya) / (Passo * 2.0)).GetClampedToMaxSize(0.6); // até uns 30 graus: mais que isso o tornozelo não dobra
		}
		if (!F.bSolo) { F.bSolo = true; F.Solo = F.MedeSolo; F.Sobe = F.MedeSobe; }
		F.Solo += (F.MedeSolo - F.Solo) * DK::Amort(36.f, Dt); F.Sobe += (F.MedeSobe - F.Sobe) * DK::Amort(18.f, Dt);
		const float Q = static_cast<float>(F.Solo - S.Solo) / S.Escala, Deita = 1.f - Suave(3.f, 14.f, Ergue[l]); // no balanço o pé volta ao natural
		P[ChaoFora + o] = static_cast<float>(F.Sobe | Direita) * X * Deita; P[ChaoFrente + o] = static_cast<float>(F.Sobe | Frente) * Deita;
		const float Fx = P[PlantaX + o] * X - P[QuadrilX] - X * 11.f, Fy = P[PlantaY + o] - P[QuadrilY], Cabe = FMath::Sqrt(FMath::Max(0.f, FMath::Square(S.Perna * 0.98f) - Fx * Fx - Fy * Fy)), Alto = S.Anca + Z0 - P[PlantaZ + o];
		P[PlantaZ + o] += Q; const float Corpo = static_cast<float>(S.Ator.GetLocation().Z - S.Solo) / S.Escala; // o corpo pode estar um nada acima do chão, entre um passo das regras e outro
		Falta = FMath::Max(Falta, FMath::Max(0.f, Alto - Q + Corpo - Cabe) - FMath::Max(0.f, Alto + Corpo - Cabe)); // só a perna que falta por causa do relevo
		Menor = FMath::Min(Menor, Q);
	}
	const float Quer = Menor > 1e8f ? 0.f : FMath::Clamp(FMath::Min(Menor * 0.6f, -Falta), -38.f, 20.f);
	Baixa += (Quer - Baixa) * DK::Amort(15.f, Dt); if (FMath::Abs(Baixa) > 0.01f) P[QuadrilZ] += Baixa; else Baixa = 0.f;
}

void FDKMovimento::Pes(float Dt, FDKPose& P, bool bNoChao)
{
	const double Subiu = S.Ator.GetLocation().Z - AtorZ; AtorZ = S.Ator.GetLocation().Z; for (FPe& F : Pisa) if (F.bPreso) { F.Lugar.Z += Subiu; F.De.Z += Subiu; } // a altura do pé é contada do corpo; o relevo entra no fim
	bool bPlanta[2] = {}; float Ergue[2] = {};
	const float Yaw = S.Ator.Rotator().Yaw; const bool bBote = Atual != TEXT("chao") && FVector2D(S.Vel).Size() > 13.f, bAndando = bBote || (Anda > 0.45f && Atual == TEXT("chao")); // no bote e no empurrão forte os pés vão com o corpo, rente ao chão; mais devagar que isso, ele dá passos
	for (int32 l = 0; l < 2; l++)
	{
		FPe& F = Pisa[l]; const int32 o = l * PorLado; const float X = l ? -1.f : 1.f;
		if (!bNoChao || P[Planta + o] < 0.5f) { F.bPreso = F.bTrava = false; F.T = -1.f; F.Ponta = 0.f; F.Sobra = FVector::ZeroVector; continue; }
		// o lugar que a pose pede, no mundo. No ator: X frente, Y direita
		const FVector Quer = S.Ator.TransformPositionNoScale(FVector(P[PlantaY + o], P[PlantaX + o] * X, P[PlantaZ + o]) * S.Escala); const float GiroQuer = Yaw + X * P[PlantaGira + o];
		if (!F.bPreso || FVector::Dist2D(F.Lugar, Quer) > 170.f) { F.Lugar = Quer; F.Giro = GiroQuer; F.bPreso = true; F.bTrava = false; F.T = -1.f; F.Ponta = 0.f; F.Sobra = FVector::ZeroVector; }
		else if (bAndando)
		{
			const float Vai = P[PlantaX + o] * X * RumoChao.X + P[PlantaY + o] * RumoChao.Y;
			if (F.T != -2.f) { F.Sobra = F.Lugar - Quer; F.T = -2.f; F.Vai = Vai; F.bTrava = !bBote && F.Sobra.Size2D() < 40.f * S.Escala; } // começou a andar: o pé parte de onde estava
			const float Mexeu = Dt > 0.f ? Vai - F.Vai : 0.f; if (Dt > 0.f) F.Vai = Vai; // na passada, o pé apoiado anda para trás do corpo e o que balança vem para a frente
			if (!bBote && !F.bTrava && Mexeu < -0.01f && P[PlantaZ + o] < 4.5f) F.bTrava = true; // pisou: daqui em diante quem anda é o corpo, e o pé fica
			float Rola = 0.f;
			if (F.bTrava)
			{
				const FVector N = S.Ator.InverseTransformPositionNoScale(F.Lugar) / S.Escala; const float Fx = N.Y - P[QuadrilX] - X * 11.f, Fy = N.X - P[QuadrilY], Frente = Fx * RumoChao.X + Fy * RumoChao.Y; // do encaixe da coxa até o pé
				const float Alto = S.Anca + P[QuadrilZ] + Baixa - P[PlantaZ + o] - (F.bSolo ? static_cast<float>(F.Solo - S.Solo) / S.Escala : 0.f), Passa = FMath::Sqrt(Fx * Fx + Fy * Fy) - FMath::Sqrt(FMath::Max(0.f, FMath::Square(S.Perna * 0.99f) - Alto * Alto)); // quanto falta de perna, com o pé inteiro no chão
				if (bBote || P[PlantaZ + o] > 10.f || (Mexeu > 0.01f && Frente < 5.f) || Passa > 14.f) { F.bTrava = false; F.Sobra = F.Lugar - Quer; }
				else if (Frente < 0.f) Rola = FMath::Clamp((Passa + 5.f) * 2.8f, 0.f, 52.f); // a perna de trás chega ao fim: o calcanhar sobe e ele empurra o chão com a ponta
			}
			F.Ponta += (Rola - F.Ponta) * DK::Amort(Rola > F.Ponta ? 40.f : 16.f, Dt);
			if (F.bTrava) { F.Lugar.Z += (Quer.Z - F.Lugar.Z) * DK::Amort(25.f, Dt); if (const float G = Volta(GiroQuer - F.Giro); FMath::Abs(G) > 38.f) F.Giro += (G - FMath::Sign(G) * 38.f) * DK::Amort(20.f, Dt); } // só gira no lugar se o corpo já virou demais
			else { F.Sobra *= FMath::Exp(-Dt * 14.f); F.Lugar = Quer + F.Sobra; if (bBote) F.Lugar.Z = FMath::Max(F.Lugar.Z, S.Ator.GetLocation().Z + 5.f); F.Giro += Volta(GiroQuer - F.Giro) * DK::Amort(30.f, Dt); }
		}
		else
		{
			if (F.T == -2.f) F.T = -1.f; F.bTrava = false; F.Ponta *= FMath::Exp(-Dt * 16.f);
			const float Erro = FVector::Dist2D(F.Lugar, Quer), Torto = FMath::Abs(Volta(GiroQuer - F.Giro)); const FPe& Outro = Pisa[1 - l]; const float Outra = Outro.bPreso && Outro.T < 0.f ? FVector::Dist2D(Outro.Lugar, S.Ator.TransformPositionNoScale(FVector(P[PlantaY + (1 - l) * PorLado], -X * P[PlantaX + (1 - l) * PorLado], 0.f) * S.Escala)) : 0.f;
			// passo: sai o pé mais longe do lugar; os dois juntos só se o corpo foi muito longe
			if (F.T < 0.f && (Erro > 8.f || Torto > 28.f) && ((Outro.T < 0.f && Erro >= Outra) || Erro > 32.f)) { F.T = 0.f; F.De = F.Lugar; F.GiroDe = F.Giro; F.Dura = FMath::Lerp(0.17f, 0.1f, Suave(15.f, 60.f, Erro)); }
			if (F.T >= 0.f)
			{
				F.T += Dt / F.Dura; const float u = FMath::Min(1.f, F.T), k = u * u * (3.f - 2.f * u); F.Lugar = FMath::Lerp(F.De, Quer, k); F.Lugar.Z = FMath::Max(Quer.Z, S.Ator.GetLocation().Z + FMath::Sin(u * PI) * FMath::Min(11.f, 3.f + FVector::Dist2D(F.De, Quer) * 0.22f)); F.Giro = F.GiroDe + Volta(GiroQuer - F.GiroDe) * k; if (u >= 1.f) F.T = -1.f;
			}
			else F.Lugar.Z += (Quer.Z - F.Lugar.Z) * DK::Amort(25.f, Dt);
		}
		const FVector N = S.Ator.InverseTransformPositionNoScale(F.Lugar) / S.Escala; P[PlantaY + o] = N.X; P[PlantaX + o] = N.Y * X; P[PlantaZ + o] = FMath::Max(0.f, N.Z); P[PlantaGira + o] = X * Volta(F.Giro - Yaw); if (F.Ponta > 1.f) P[PlantaPonta + o] = FMath::Max(P[PlantaPonta + o], F.Ponta);
		bPlanta[l] = true; Ergue[l] = P[PlantaZ + o];
	}
	Relevar(Dt, P, bPlanta, Ergue);
}
