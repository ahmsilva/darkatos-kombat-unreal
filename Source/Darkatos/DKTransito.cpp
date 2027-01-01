#include "DKTransito.h"
#include "Algo/BinarySearch.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "DKPonte.h"
#include "DKQualidade.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr float CICLO = 34.f, ABERTO = 13.f, AMARELO = 1.6f; // o semáforo, em segundos: cada fase fica ABERTO e depois os dois lados fecham, para o cruzamento esvaziar
constexpr int32 NUMEROS_CORPO = 6, NUMEROS_LUZ = 3; // o que cada cópia leva consigo: tinta (3), freio, luz da rua e farol; freio, seta e força das luzes
/** quantos andam e quantos ficam estacionados em cada qualidade */
int32 Andando() { static constexpr int32 N[] = { 160, 380, 720, 1000 }; return N[FMath::Clamp(DKQualidade::Atual(), 0, 3)] / (DKQualidade::Leve() ? 2 : 1); }
int32 Encostados() { static constexpr int32 N[] = { 250, 1000, 2400, 4000 }; return N[FMath::Clamp(DKQualidade::Atual(), 0, 3)] / (DKQualidade::Leve() ? 2 : 1); }
const FTransform Guardado(FQuat::Identity, FVector(0, 0, -9000), FVector(0.001));
struct FLeitor // o arquivo, número a número; bom vira falso se ele acabar antes da hora
{
	const uint8* P; const uint8* Fim; bool bBom = true;
	template <class T> T Le() { T V{}; if (Fim - P < static_cast<PTRINT>(sizeof(T))) { bBom = false; return V; } FMemory::Memcpy(&V, P, sizeof(T)); P += sizeof(T); return V; }
	int32 Conta(int32 Max) { const int32 N = Le<int32>(); if (N < 0 || N > Max) bBom = false; return bBom ? N : 0; }
};
}

ADKTransito::ADKTransito() { PrimaryActorTick.bCanEverTick = false; RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Raiz")); for (int32 i = 0; i < 8; i++) Entra[i] = Sai[i] = INDEX_NONE; }

FLinearColor ADKTransito::Tinta(int32 Tipo, int32 Cor)
{
	static const char* Tintas[] = { "#e4e3df", "#e4e3df", "#dcdbd6", "#9a9da0", "#a8abad", "#5c6063", "#17181a", "#1c1d20", "#8f1512", "#a51d17", "#23324a", "#5a4a3a" }; static const char* Linhas[] = { "#1d4f94", "#c9cdd0", "#c47a1c", "#2b7a4a" };
	return DK::Cor(Tipo == 3 ? Linhas[Cor % 4] : Tintas[Cor % 12]);
}

bool ADKTransito::Ler()
{
	TArray<uint8> B; if (!FFileHelper::LoadFileToArray(B, *(FPaths::ProjectContentDir() / TEXT("Dados/transito.bin"))) || B.Num() < 12 || FMemory::Memcmp(B.GetData(), "DKT1", 4)) return false; FLeitor F{ B.GetData() + 4, B.GetData() + B.Num() };
	for (int32 i = 0, N = F.Conta(20000); i < N && F.bBom; i++) Atrasos.Add(F.Le<float>());
	const int32 NT = F.Conta(200000); Trechos.SetNum(NT);
	for (FTrecho& T : Trechos)
	{
		T.Tipo = F.Le<int32>(); T.No = F.Le<int32>(); T.Fase = F.Le<int32>(); T.Porta = F.Le<int32>(); T.Borda = F.Le<int32>(); T.Esq = F.Le<int32>(); T.Dir = F.Le<int32>(); T.V = F.Le<float>();
		const int32 NP = F.Conta(5000); if (NP < 2) return false; float L = 0; for (int32 k = 0; k < NP && F.bBom; k++) { const float X = F.Le<float>(), Y = F.Le<float>(), Z = F.Le<float>(); const FVector3f Q(X, Z, Y); if (k) L += FVector3f::Dist(Q, T.P.Last()); T.P.Add(Q); T.Ate.Add(L); } T.L = FMath::Max(L, 0.1f);
		for (int32 k = 0, N = F.Conta(64); k < N && F.bBom; k++) { const int32 Q = F.Le<int32>(); const float Peso = F.Le<float>(); if (Q < 0 || Q >= NT) return false; T.Segue.Emplace(Q, Peso); }
		for (int32 k = 0, N = F.Conta(64); k < N && F.bBom; k++) { const int32 Q = F.Le<int32>(); if (Q < 0 || Q >= NT) return false; T.Cede.Add(Q); }
		if (!F.bBom || T.No >= Atrasos.Num() || T.Esq >= NT || T.Dir >= NT) return false;
	}
	for (int32 i = 0, N = F.Conta(100000); i < N && F.bBom; i++) { FParado& Q = Parados.AddDefaulted_GetRef(); const float X = F.Le<float>(), Y = F.Le<float>(), Z = F.Le<float>(), A = F.Le<float>(), C = F.Le<float>(), D = F.Le<float>(); Q.Onde = FVector3f(X, Z, Y); Q.Rumo = FVector3f(A, D, C); Q.Tipo = FMath::Clamp(F.Le<int32>(), 0, TIPOS - 1); Q.Cor = FMath::Max(0, F.Le<int32>()); }
	if (!F.bBom) return false;
	for (int32 i = 0; i < NT; i++) { const FTrecho& T = Trechos[i]; if (T.Porta >= 0 && T.Porta < 8) Entra[T.Porta] = i; else if (T.Porta >= 16 && T.Porta < 24) Sai[T.Porta - 16] = i; if (T.Borda == 1) Nascem.Add(i); if (!T.Tipo) for (const TPair<int32, float>& Q : T.Segue) Trechos[Q.Key].Origem = i; }
	TMultiMap<int32, int32> Caem; for (int32 i = 0; i < NT; i++) if (Trechos[i].Tipo) { if (Trechos[i].Segue.IsEmpty()) return false; Caem.Add(Trechos[i].Segue[0].Key, i); } for (int32 i = 0; i < NT; i++) if (Trechos[i].Tipo) { Caem.MultiFind(Trechos[i].Segue[0].Key, Trechos[i].Irmas); Trechos[i].Irmas.Remove(i); }
	for (int32 i = 0; i < 8; i++) if (Entra[i] < 0 || Sai[i] < 0) return false; return !Nascem.IsEmpty();
}

bool ADKTransito::Preparar(const FVector& Pirulito)
{
	Meio = Pirulito; SetActorLocation(Meio); bPronto = Ler(); if (!bPronto) { UE_LOG(LogTemp, Error, TEXT("Sem Dados/transito.bin: a cidade fica sem trânsito")); return false; }
	UMaterialInterface* const MCorpo = DK::Material(TEXT("M_Transito")); UMaterialInterface* const MLuz = DK::Material(TEXT("M_Transito_Luz")); Sorte.Initialize(FMath::Rand());
	for (int32 i = 0; i < TIPOS && bPronto; i++)
	{
		UStaticMesh* const F = DK::Forma(*FString::Printf(TEXT("SM_Transito_%d"), i)); UStaticMesh* const L = DK::Forma(*FString::Printf(TEXT("SM_Transito_Luz_%d"), i)); UTexture* const A = LoadObject<UTexture>(nullptr, *FString::Printf(TEXT("/Game/Arena/T_Carro_%d.T_Carro_%d"), i, i)); if (!F || !L || !A || !MCorpo || !MLuz) { bPronto = false; break; }
		UMaterialInstanceDynamic* const M = UMaterialInstanceDynamic::Create(MCorpo, this); M->SetTextureParameterValue("tA", A);
		auto Um = [&](UStaticMesh* Malha, UMaterialInterface* Mat, int32 Numeros) // longe demais para sombra, luz indireta, mancha ou colisão
		{
			UInstancedStaticMeshComponent* X = NewObject<UInstancedStaticMeshComponent>(this); X->SetupAttachment(RootComponent); X->SetMobility(EComponentMobility::Movable); X->SetCollisionEnabled(ECollisionEnabled::NoCollision); X->SetGenerateOverlapEvents(false); X->SetCanEverAffectNavigation(false); X->SetCastShadow(false); X->SetReceivesDecals(false); X->bAffectDistanceFieldLighting = false; X->bAffectDynamicIndirectLighting = false; X->bDisableCollision = true;
			X->SetStaticMesh(Malha); X->SetMaterial(0, Mat); X->SetNumCustomDataFloats(Numeros); X->SetVisibility(false); X->RegisterComponent(); return X;
		};
		Moveis.Add(Um(F, M, NUMEROS_CORPO)); Luzes.Add(Um(L, MLuz, NUMEROS_LUZ)); Fixos.Add(Um(F, M, NUMEROS_CORPO));
	}
	if (!bPronto) UE_LOG(LogTemp, Error, TEXT("Faltam os modelos ou os materiais do trânsito: importar.py transito")); return bPronto;
}

/** refaz as cópias para a qualidade de agora e espalha os carros pelas ruas */
void ADKTransito::Povoar()
{
	Nivel = DKQualidade::Atual(); const int32 N = Andando(); static constexpr float Parte[TIPOS] = { 0.22f, 0.22f, 0.15f, 0.08f, 0.25f, 0.08f };
	for (int32 i = 0; i < TIPOS; i++)
	{
		FCopias& C = Copias[i]; C.N = FMath::CeilToInt32(N * Parte[i] * 1.3f) + 8; const int32 T = C.N + REGRAS; C.Livres.Reset(); for (int32 k = C.N - 1; k >= 0; k--) C.Livres.Add(k); C.Agora.Init(Guardado, T); C.Era = C.Agora; C.Corpo.Init(0.f, T * NUMEROS_CORPO); C.Luz.Init(0.f, T * NUMEROS_LUZ); C.bCorpo = true;
		for (UInstancedStaticMeshComponent* X : { Moveis[i].Get(), Luzes[i].Get() }) { X->ClearInstances(); X->SetHasPerInstancePrevTransforms(false); X->AddInstances(C.Agora, false, false, false); X->SetHasPerInstancePrevTransforms(true); }
		TArray<FTransform> Q; TArray<float> Cores; for (int32 k = 0, M = FMath::Min(Encostados(), Parados.Num()); k < M; k++) if (const FParado& E = Parados[k]; E.Tipo == i)
		{
			const FVector D = FVector(E.Rumo).GetSafeNormal(1e-6, FVector(1, 0, 0)); const FQuat G = FRotationMatrix::MakeFromXZ(D, FVector::UpVector).ToQuat(); Q.Emplace(G, FVector(E.Onde) * 100 + G.GetUpVector() * dk::Carro::TIPOS[i].meia.y * 100, FVector(dk::Carro::ESCALA)); const FLinearColor T_ = Tinta(i, E.Cor); Cores.Append({ T_.R, T_.G, T_.B, 0.f, 1.f, 0.f });
		}
		UInstancedStaticMeshComponent* const X = Fixos[i]; X->ClearInstances(); if (!Q.IsEmpty()) { X->AddInstances(Q, false, false, false); X->SetCustomData(0, Q.Num() - 1, TConstArrayView<float>(Cores), true); }
	}
	// quanto mais larga e mais perto a rua, mais gente nela
	TArray<float> Soma; float Total = 0; for (const FTrecho& T : Trechos) { const float D = T.P[T.P.Num() / 2].Size2D(); if (!T.Tipo && T.Porta < 0) Total += T.L * (T.V > 11.f ? 2.4f : 0.8f) * (D < 900.f ? 1.8f : 1.f); Soma.Add(Total); }
	Gente.Reset(); Gente.SetNum(N); Ordenar(); TMap<int32, TArray<float>> Ja;
	for (FMotorista& C : Gente)
	{
		const float K = Sorte.FRand(); Vestir(C, K < 0.25f ? 4 : K < 0.47f ? 0 : K < 0.69f ? 1 : K < 0.84f ? 2 : K < 0.92f ? 5 : 3, Sorte.RandHelper(1000)); C.Pressa = Sorte.FRandRange(0.82f, 1.14f); C.Torto = Sorte.FRandRange(-0.28f, 0.28f); C.TMuda = Sorte.FRandRange(1.f, 9.f);
		for (int32 Vez = 0; Vez < 30; Vez++)
		{
			const int32 T = FMath::Min(Algo::UpperBound(Soma, Sorte.FRand() * Total), Trechos.Num() - 1); const float S = Sorte.FRand() * Trechos[T].L; TArray<float>& Q = Ja.FindOrAdd(T); if (Trechos[T].Tipo || Trechos[T].Porta >= 0 || Q.ContainsByPredicate([&](float X) { return FMath::Abs(X - S) < 17.f; })) continue;
			Q.Add(S); C.Trecho = T; C.S = S; C.V = Trechos[T].V * 0.6f; C.Depois = Escolhe(C); break;
		}
	}
	for (int32 q = 0; q < 8; q++) for (int32 k = 0; k < 3; k++) if (FMotorista& C = Gente[FMath::Min(q * 3 + k, N - 1)]; C.Trecho >= 0 && Trechos[Entra[q]].L > 24.f + k * 14.f) { C.Trecho = Entra[q]; C.S = Trechos[Entra[q]].L - k * 14.f; C.V = 0; C.Depois = INDEX_NONE; } // já há fila em cada entrada da praça
	bQuieto = false;
}

bool ADKTransito::Vestir(FMotorista& C, int32 Tipo, int32 Cor)
{
	if (C.Vaga >= 0 && C.Tipo == Tipo && C.Cor == Cor) return true;
	if (C.Vaga < 0 || C.Tipo != Tipo)
	{
		int32 T = Tipo; if (Copias[T].Livres.IsEmpty()) { if (C.Vaga >= 0) return false; for (T = 0; T < TIPOS && Copias[T].Livres.IsEmpty(); T++) {} if (T == TIPOS) return false; } // as cópias deste modelo acabaram
		if (C.Vaga >= 0) { Copias[C.Tipo].Agora[C.Vaga] = Guardado; Copias[C.Tipo].Livres.Add(C.Vaga); } C.Tipo = T; C.Vaga = Copias[T].Livres.Pop(EAllowShrinking::No); C.bNovo = true;
	}
	C.Cor = Cor; const FLinearColor X = Tinta(C.Tipo, Cor); float* const Q = &Copias[C.Tipo].Corpo[C.Vaga * NUMEROS_CORPO]; Q[0] = X.R; Q[1] = X.G; Q[2] = X.B; Q[4] = 1.f; Q[5] = 1.f; Copias[C.Tipo].bCorpo = true; return true;
}

/** quem está em cada trecho, do mais adiantado para o último */
void ADKTransito::Ordenar()
{
	Primeiro.Init(0, Trechos.Num()); Quantos.Init(0, Trechos.Num()); Ordem.Reset(); for (int32 i = 0; i < Gente.Num(); i++) if (Gente[i].Trecho >= 0) Ordem.Add(i);
	Ordem.Sort([this](int32 A, int32 B) { const FMotorista &X = Gente[A], &Y = Gente[B]; return X.Trecho != Y.Trecho ? X.Trecho < Y.Trecho : X.S != Y.S ? X.S > Y.S : A < B; });
	for (int32 k = 0; k < Ordem.Num(); k++) { const int32 T = Gente[Ordem[k]].Trecho; if (!Quantos[T]++) Primeiro[T] = k; }
}

FVector3f ADKTransito::Ponto(int32 T, float S) const
{
	const FTrecho& Q = Trechos[T]; const int32 k = FMath::Clamp(Algo::UpperBound(Q.Ate, S), 1, Q.P.Num() - 1); const float D = Q.Ate[k] - Q.Ate[k - 1]; return Q.P[k - 1] + (Q.P[k] - Q.P[k - 1]) * (D > 1e-4f ? (S - Q.Ate[k - 1]) / D : 0.f); // antes do começo e depois do fim, segue reto
}
FVector3f ADKTransito::Onde(const FMotorista& C, float S) const
{
	if (S < 0.f && C.Antes >= 0) return Ponto(C.Antes, FMath::Max(0.f, Trechos[C.Antes].L + S)); if (const float L = Trechos[C.Trecho].L; S > L && C.Depois >= 0) return Ponto(C.Depois, FMath::Min(S - L, Trechos[C.Depois].L)); return Ponto(C.Trecho, S);
}
/** as duas pontas do carro correm em cima da linha: na esquina ele vira como um carro, e o ônibus abre a curva */
FTransform ADKTransito::Pose(const FMotorista& C) const
{
	const float H = Meia(C.Tipo) * 0.6f; const FVector3f F = Onde(C, C.S + H), B = Onde(C, C.S - H); FVector3f D = (F - B).GetSafeNormal(1e-6f, FVector3f(1, 0, 0)); const FVector3f Dir = FVector3f(-D.Y, D.X, 0).GetSafeNormal();
	float Lado = C.Torto; if (C.TLado < 3.2f) { const float U = C.TLado / 3.2f; Lado += C.LadoDe * (1 - U * U * (3 - 2 * U)); D = (D - Dir * (C.LadoDe * 6 * U * (1 - U) / 3.2f / FMath::Max(C.V, 4.f))).GetSafeNormal(); }
	const FQuat G = FRotationMatrix::MakeFromXZ(FVector(D), FVector::UpVector).ToQuat(); return FTransform(G, FVector((F + B) * 0.5f + Dir * Lado) * 100 + G.GetUpVector() * dk::Carro::TIPOS[C.Tipo].meia.y * 100, FVector(dk::Carro::ESCALA));
}

bool ADKTransito::Verde(int32 No, int32 Fase, bool* bAmarelo) const
{
	if (Fase < 0 || No < 0) return true; const double T = FMath::Fmod(Relogio - Atrasos[No] * CICLO * 1.7 + CICLO * 64, double(CICLO)) - Fase * CICLO * 0.5; if (bAmarelo) *bAmarelo = T >= ABERTO && T < ABERTO + AMARELO; return T >= 0 && T < ABERTO;
}
/** dá para entrar no cruzamento? Quem vira à esquerda espera quem vem de frente, e ninguém fecha o cruzamento com a rua seguinte cheia */
bool ADKTransito::CaminhoLivre(const FMotorista& C) const
{
	const FTrecho& X = Trechos[C.Depois]; const int32 Alvo = X.Segue.IsEmpty() ? INDEX_NONE : X.Segue[0].Key;
	if (const int32 U = UltimoDe(Alvo); U >= 0) { const FMotorista& Q = Gente[U]; if (Q.V < 3.f && Q.S - Meia(Q.Tipo) < 2 * Meia(C.Tipo) + 2.5f + Quantos[C.Depois] * 6.5f) return false; }
	for (const int32 q : X.Cede)
	{
		if (Quantos[q]) return false; const int32 De = Trechos[q].Origem; if (De < 0 || !Quantos[De] || !Verde(Trechos[De].No, Trechos[De].Fase)) continue; const FMotorista& O = Gente[Ordem[Primeiro[De]]]; if (O.Depois == q && Trechos[De].L - O.S < 9.f + O.V * 3.2f) return false;
	}
	return true;
}
int32 ADKTransito::Escolhe(const FMotorista& C, int32 Evita)
{
	const FTrecho& T = Trechos[C.Trecho]; if (T.Segue.IsEmpty()) return INDEX_NONE; if (T.Segue.Num() == 1) return T.Segue[0].Key; float Pesos[64], Total = 0;
	for (int32 k = 0; k < T.Segue.Num(); k++)
	{
		const int32 q = T.Segue[k].Key, Alvo = Trechos[q].Segue.IsEmpty() ? q : Trechos[q].Segue[0].Key; float P = T.Segue[k].Value; if (q == Evita) P *= 0.02f; if (Trechos[Alvo].Porta >= 0 && Trechos[Alvo].Porta < 8 && Quantos[Alvo] + Quantos[q] > 3) P *= 0.01f; else if (Trechos[Alvo].Porta >= 0 && Trechos[Alvo].Porta < 8) P *= Quantos[Alvo] + Quantos[q] < 2 ? 5.f : 1.5f; else P /= 1.f + Quantos[Alvo] * 12.f / Trechos[Alvo].L; if (C.Tipo == 3 && Trechos[Alvo].V < 11.f) P *= 0.08f; // a entrada da praça tem sempre alguém na fila, mas ninguém a entope, e o ônibus evita a rua estreita
		Total += P; Pesos[k] = Total;
	}
	const float K = Sorte.FRand() * Total; for (int32 k = 0; k < T.Segue.Num(); k++) if (K < Pesos[k]) return T.Segue[k].Key; return T.Segue.Last().Key;
}
/** na avenida, quem está preso atrás de um lento passa para a faixa do lado, se couber */
void ADKTransito::Muda(FMotorista& C, float Livre)
{
	const FTrecho& T = Trechos[C.Trecho]; C.TMuda = Sorte.FRandRange(2.5f, 7.f); if (C.S < 12.f || T.L - C.S < 45.f || Livre > 24.f || C.TLado < 3.2f || (T.Porta >= 0 && T.Porta < 8)) return; const int32 Lados[2] = { Sorte.FRand() < 0.6f ? T.Esq : T.Dir, Sorte.FRand() < 0.5f ? T.Esq : T.Dir };
	for (const int32 q : Lados)
	{
		if (q < 0) continue; const FTrecho& X = Trechos[q]; const float S = C.S * X.L / T.L, H = Meia(C.Tipo); bool bCabe = true; for (int32 e = 0; e < Quantos[q] && bCabe; e++) { const FMotorista& O = Gente[Ordem[Primeiro[q] + e]]; const float D = O.S - S; bCabe = D > 0 ? D > H + Meia(O.Tipo) + FMath::Max(Livre + 6.f, 9.f) : -D > H + Meia(O.Tipo) + 4.f + FMath::Max(0.f, O.V - C.V) * 2.5f + O.V * 0.6f; } if (!bCabe) continue;
		const FVector3f A = Ponto(C.Trecho, C.S), B = Ponto(q, S), D = (Ponto(q, S + 1) - B).GetSafeNormal(); C.LadoDe = (A - B) | FVector3f(-D.Y, D.X, 0); C.TLado = 0.f; C.Seta = q == T.Dir ? 1 : -1; C.Trecho = q; C.S = S; C.Antes = INDEX_NONE; C.Depois = Escolhe(C); return;
	}
}
/** entra de novo na cidade, pela beira do mapa, onde ninguém vê */
bool ADKTransito::Nasce(FMotorista& C)
{
	C.Trecho = INDEX_NONE;
	for (int32 Vez = 0; Vez < 6; Vez++)
	{
		const int32 T = Nascem[Sorte.RandHelper(Nascem.Num())]; if (Trechos[T].V < 11.f && Sorte.FRand() < 0.7f) continue; if (Gente.ContainsByPredicate([&](const FMotorista& O) { return O.Trecho == T && O.S < 24.f; })) continue;
		C.Trecho = T; C.Antes = INDEX_NONE; C.S = 0.f; C.V = Trechos[T].V * 0.7f; C.TLado = 9.f; C.Seta = 0; C.Espera = C.Parado = 0.f; C.bNovo = true; C.Depois = Escolhe(C); return true;
	}
	return false;
}

/** um passo de todos os motoristas. Cada um olha o da frente e o sinal, e acelera pela conta do motorista inteligente (Treiber): a distância que ele quer cresce com a velocidade e com a pressa de chegar perto */
void ADKTransito::Andar(float Dt)
{
	Relogio += Dt; int32 Voltam = 3; for (FMotorista& C : Gente) if (C.Trecho < 0 && Voltam-- > 0) Nasce(C); Ordenar();
	for (int32 k = 0; k < Ordem.Num(); k++)
	{
		const int32 i = Ordem[k]; FMotorista& C = Gente[i]; const int32 T0 = C.Trecho; const FTrecho& T = Trechos[T0]; const float H = Meia(C.Tipo), Falta = T.L - C.S; float Livre = 1e4f, VFrente = 0.f, Quer = T.V * C.Pressa * (C.Tipo == 3 ? 0.82f : 1.f); const bool bPorta = T.Porta >= 0 && T.Porta < 8;
		if (k > Primeiro[T0]) { const FMotorista& O = Gente[Ordem[k - 1]]; if (O.Trecho == T0) { Livre = O.S - C.S - Meia(O.Tipo) - H; VFrente = O.V; } } // o da frente pode ter acabado de sair deste trecho: no próximo quadro ele já conta no outro
		else
		{
			float Longe = Falta; int32 X = C.Depois; for (int32 h = 0; h < 2 && X >= 0 && Longe < 70.f; h++) { if (const int32 U = UltimoDe(X); U >= 0 && U != i) { const FMotorista& O = Gente[U]; if (O.Trecho == X) { Livre = Longe + O.S - Meia(O.Tipo) - H; VFrente = O.V; break; } } Longe += Trechos[X].L; X = Trechos[X].Segue.Num() == 1 ? Trechos[X].Segue[0].Key : INDEX_NONE; }
			for (const int32 q : T.Irmas) for (int32 e = 0; e < Quantos[q]; e++) if (const FMotorista& O = Gente[Ordem[Primeiro[q] + e]]; O.Trecho == q) if (const float F = Trechos[q].L - O.S; F < Falta || (F == Falta && q < T0)) if (const float G = Falta - F - Meia(O.Tipo) - H; G < Livre) { Livre = G; VFrente = O.V; } // quem está mais perto de onde as duas conversões se juntam vai na frente
			if (bPorta) { if (Falta + 2.f < Livre) { Livre = Falta + 2.f; VFrente = 0.f; } } // espera a vez de entrar na praça
			else if (!T.Tipo && C.Depois >= 0 && Falta < 75.f)
			{
				bool bAmarelo = false, bPara = !Verde(T.No, T.Fase, &bAmarelo); const float Ate = Falta - H + 1.f; if (bPara && bAmarelo && C.V * C.V > 2 * 4.5f * FMath::Max(Ate - 2.f, 0.1f)) bPara = false; // já não dá para parar
				if (!bPara && Falta < 26.f && !CaminhoLivre(C)) { bPara = true; if (C.V < 1.f && (C.Espera += Dt) > 7.f) { C.Espera = 0.f; C.Depois = Escolhe(C, C.Depois); } } if (bPara && Ate < Livre) { Livre = Ate; VFrente = 0.f; }
			}
		}
		if (!T.Tipo && C.Depois >= 0) if (const FTrecho& X = Trechos[C.Depois]; X.Tipo > 1) { Quer = FMath::Min(Quer, FMath::Sqrt(X.V * X.V + 2 * 2.2f * FMath::Max(0.f, Falta))); if (Falta < 48.f) C.Seta = X.Tipo == 2 ? 1 : -1; } // chega devagar na esquina e dá seta
		if (!T.Tipo && (T.Esq >= 0 || T.Dir >= 0) && (C.TMuda -= Dt) < 0.f) { Muda(C, Livre); if (C.Trecho != T0) { C.S += C.V * Dt; continue; } }
		const float Sobe = C.Tipo == 3 ? 1.1f : 2.1f, S0 = 2.f, Deseja = S0 + FMath::Max(0.f, C.V * 1.15f + C.V * (C.V - VFrente) / (2 * FMath::Sqrt(Sobe * 3.2f))), Perto = Deseja / FMath::Max(Livre, 0.15f);
		const float A = FMath::Clamp(Sobe * (1 - FMath::Pow(C.V / FMath::Max(Quer, 0.5f), 4.f) - Perto * Perto), -8.f, Sobe); C.V = FMath::Max(0.f, C.V + A * Dt); if (C.V < 0.05f && A < 0.05f) C.V = 0.f; C.S += C.V * Dt; C.TLado += Dt; if (C.TLado > 3.2f && C.TLado - Dt <= 3.2f) C.Seta = 0;
		const bool bPisa = A < -0.9f || C.V < 0.25f; C.TFreio = bPisa ? 0.25f : C.TFreio - Dt; C.bFreia = C.TFreio > 0.f; C.Parado = C.V < 0.3f ? C.Parado + Dt : 0.f;
		if (bPorta) { if (C.S > T.L) { C.S = T.L; C.V = 0.f; } continue; }
		if (C.Parado > 75.f && T.P[0].Size2D() > 600.f) { Nasce(C); continue; } // um nó que ninguém desata: some de longe e volta pela beira
		for (int32 Volta = 0; Volta < 4 && C.Trecho >= 0 && C.S > Trechos[C.Trecho].L; Volta++)
		{
			const FTrecho& De = Trechos[C.Trecho]; if (C.Depois < 0) { Nasce(C); break; } const bool bVirou = De.Tipo > 1; C.S -= De.L; C.Antes = C.Trecho; C.Trecho = C.Depois; if (bVirou) C.Seta = 0; const FTrecho& Ja = Trechos[C.Trecho]; C.Depois = Ja.Tipo ? Ja.Segue[0].Key : Escolhe(C); C.Espera = 0.f; if (Ja.Porta >= 0 && Ja.Porta < 8) { C.S = FMath::Min(C.S, Ja.L); break; }
		}
	}
}

/** a troca com as regras, a 270 m do Pirulito: o carro que some daqui é o que aparece lá, e o que sai da praça segue viagem na cidade */
void ADKTransito::Portas(const dk::Partida& P)
{
	constexpr double L = dk::Partida::CARRO_LONGE; const int32 N = static_cast<int32>(P.carros.size()); const bool bOutra = P.fila != Fila || Vistos.Num() != N; if (bOutra) { Fila = P.fila; Vistos.Reset(); Vistos.SetNum(N); }
	for (int32 i = 0; i < N; i++)
	{
		const dk::Carro& Q = P.carros[i]; FVisto& V = Vistos[i]; const int32 Porta = FMath::Clamp(Q.via * 2 + Q.pista, 0, 7);
		if (!bOutra && Q.vez != V.Vez)
		{
			int32 Solto = INDEX_NONE; if (const int32 T = Entra[Porta]; Q.s < -L + 30) { float Melhor = -1.f; for (int32 k = 0; k < Gente.Num(); k++) if (Gente[k].Trecho == T && Gente[k].S > Melhor) { Melhor = Gente[k].S; Solto = k; } if (Solto >= 0 && Trechos[T].L - Melhor > 16.f) Solto = INDEX_NONE; if (Solto >= 0) Gente[Solto].Trecho = INDEX_NONE; } // o primeiro da fila entrou
			if (V.bInteiro && V.S > L - 12)
			{
				int32 Quem = Solto; if (Quem < 0) Quem = Gente.IndexOfByPredicate([](const FMotorista& C) { return C.Trecho < 0; }); if (Quem < 0) Quem = Gente.IndexOfByPredicate([&](const FMotorista& C) { return Trechos[C.Trecho].Borda == 2 && Trechos[C.Trecho].L - C.S < 200.f; });
				if (Quem >= 0) { FMotorista& C = Gente[Quem]; if (Vestir(C, V.Tipo, V.Cor)) { C.Trecho = Sai[V.Porta]; C.Antes = INDEX_NONE; C.S = FMath::Clamp(V.S - L, 0.0, 12.0); C.V = V.V; C.Torto = 0.f; C.TLado = 9.f; C.Seta = 0; C.Espera = C.Parado = 0.f; C.bNovo = true; C.Depois = Escolhe(C); } }
			}
		}
		V = { Q.vez, Porta, Q.tipo, Q.cor, Q.s, Q.v, !Q.solto && Q.dano <= 0 };
	}
	for (int32 q = 0; q < 8 && N; q++) // quem está na fila já tem a cara do que as regras vão sortear
	{
		TArray<int32, TInlineAllocator<16>> Na; for (int32 k = 0; k < Gente.Num(); k++) if (Gente[k].Trecho == Entra[q]) Na.Add(k); Na.Sort([this](int32 A, int32 B) { return Gente[A].S > Gente[B].S; });
		for (int32 k = 0; k < Na.Num(); k++) { int Tipo = 0, Cor = 0; dk::Partida::daFila(Fila, q, P.entrou[q] + k, Tipo, Cor); Vestir(Gente[Na[k]], Tipo, Cor); }
	}
}

void ADKTransito::Mostrar(const dk::Partida& P, bool bCarros)
{
	for (FCopias& C : Copias) { Swap(C.Era, C.Agora); for (FTransform& X : C.Agora) X = Guardado; for (int32 k = 0; k < C.Luz.Num(); k += NUMEROS_LUZ) C.Luz[k + 2] = 0.f; }
	auto Poe = [this](int32 Tipo, int32 Vaga, const FTransform& X, bool bNovo, bool bFreia, int32 Seta, float Rua)
	{
		FCopias& C = Copias[Tipo]; C.Agora[Vaga] = X; if (bNovo || C.Era[Vaga].GetLocation().Z < -8900) C.Era[Vaga] = X; float* const Q = &C.Corpo[Vaga * NUMEROS_CORPO]; const float F = bFreia ? 1.f : 0.f; if (Q[3] != F || Q[4] != Rua) { Q[3] = F; Q[4] = Rua; C.bCorpo = true; } float* const Z = &C.Luz[Vaga * NUMEROS_LUZ]; Z[0] = F; Z[1] = Seta; Z[2] = 1.f;
	};
	for (FMotorista& C : Gente) if (C.Trecho >= 0 && C.Vaga >= 0) { Poe(C.Tipo, C.Vaga, Pose(C), C.bNovo, C.bFreia, C.Seta, 1.f); C.bNovo = false; }
	for (int32 i = 0; i < Longes.Num() && bCarros; i++) if (Longes[i]) // os das regras que estão inteiros e longe da câmera
	{
		const dk::Carro& Q = P.carros[i]; FCopias& C = Copias[Q.tipo]; const int32 Vaga = C.N + i; const FQuat G = FQuat(-Q.q[0], -Q.q[2], -Q.q[1], Q.q[3]).GetNormalized(); const FVector Onde = DK::Lugar(Q.pos + Q.vel * (P.entre * dk::Partida::PASSO)) - Meio; const FLinearColor T = Tinta(Q.tipo, Q.cor); float* const B = &C.Corpo[Vaga * NUMEROS_CORPO];
		if (B[0] != T.R || B[1] != T.G || B[2] != T.B || B[5] != 1.f) { B[0] = T.R; B[1] = T.G; B[2] = T.B; B[5] = 1.f; C.bCorpo = true; } const double D = Onde.Size2D() / 100; Poe(Q.tipo, Vaga, FTransform(G, Onde, FVector(dk::Carro::ESCALA)), FVector::DistSquared(C.Era[Vaga].GetLocation(), Onde) > 250000.0, Q.freia, 0, FMath::SmoothStep(90.0, 150.0, D)); // perto do Pirulito os postes são luz de verdade
	}
	for (int32 i = 0; i < TIPOS; i++)
	{
		FCopias& C = Copias[i]; Moveis[i]->BatchUpdateInstancesTransforms(0, C.Agora, C.Era, false, false, true); Luzes[i]->BatchUpdateInstancesTransforms(0, C.Agora, C.Era, false, false, true);
		const int32 Fim = C.Agora.Num() - 1; if (C.bCorpo) { C.bCorpo = false; Moveis[i]->SetCustomData(0, Fim, TConstArrayView<float>(C.Corpo), false); } Luzes[i]->SetCustomData(0, Fim, TConstArrayView<float>(C.Luz), false);
	}
}

void ADKTransito::Atualizar(const dk::Partida& P, bool bVe, bool bCarros, TArrayView<const FVector> Cameras)
{
	if (!bPronto) return; bVe &= P.praca; if (bVe != bVisivel) { bVisivel = bVe; for (const TArray<TObjectPtr<UInstancedStaticMeshComponent>>* L : { &Moveis, &Luzes, &Fixos }) for (UInstancedStaticMeshComponent* X : *L) X->SetVisibility(bVe); bQuieto = false; } if (!bVe) { Longes.Reset(); return; } // sem ninguém vendo, o trânsito não custa nada
	if (Nivel != DKQualidade::Atual()) Povoar();
	const double Agora = P.t + P.entre * dk::Partida::PASSO; float Dt = FMath::Clamp(Agora - Ultimo, 0.0, 0.25); Ultimo = Agora; const int32 N = static_cast<int32>(P.carros.size()); Longes.SetNumZeroed(N);
	bool bTrocou = false; for (int32 i = 0; i < N; i++) { const dk::Carro& Q = P.carros[i]; double D = 1e9; for (const FVector& C : Cameras) D = FMath::Min(D, FVector::Dist(C, DK::Lugar(Q.pos)) / 100); const bool b = bCarros && !Q.solto && Q.dano <= 0 && Q.queimado <= 0 && !Q.falta && D > (Longes[i] ? 50.0 : 56.0); bTrocou |= Longes[i] != b; Longes[i] = b; }
	if (Dt <= 0.f && bQuieto && !bTrocou) return; bQuieto = Dt <= 0.f && !bTrocou; // parado na pausa: um quadro a mais para zerar a velocidade, e depois nada
	Portas(P); while (Dt > 1e-5f) { const float D = FMath::Min(Dt, 0.05f); Andar(D); Dt -= D; } Mostrar(P, bCarros);
}
