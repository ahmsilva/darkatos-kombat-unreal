#include "DKPedras.h"
#include "Regras/Regras.h"
#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKSom.h"
#include "DKVisao.h"
#include "Regras/Cena.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace { constexpr int32 MaxCacos = 44; constexpr double Peso = 13.0; } // metros por segundo ao quadrado: um pouco mais que o de verdade, para a queda ter força

ADKPedras::ADKPedras() { RootComponent = CreateDefaultSubobject<USceneComponent>("Meio"); }

UProceduralMeshComponent* ADKPedras::Nova()
{
	UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->SetVisibility(false); C->RegisterComponent();
	if (UMaterialInterface* M = DK::Material(TEXT("M_Pedra_Quebrada"))) C->SetMaterial(0, UMaterialInstanceDynamic::Create(M, this)); else Faltando++;
	return C;
}

/** Base: o que somar aos pontos para achar o lugar deles na pedra inteira, em metros das regras; Origem: onde a pedra fica */
void ADKPedras::Vestir(UProceduralMeshComponent* C, const dk::GradePedra& G, const FVector& Base, const FVector& Origem, const FLinearColor& Cor, TArray<FVector>* Apoios)
{
	dk::MalhaPedra M; G.malha(M); const int32 N = static_cast<int32>(M.pos.size()); TArray<FVector> P, F; TArray<FVector2D> U0, U1, U2; TArray<FLinearColor> K; TArray<int32> T; P.Reserve(N); F.Reserve(N); U0.Reserve(N); U1.Reserve(N); U2.Reserve(N); K.Reserve(N); T.Reserve(M.tri.size());
	for (int32 i = 0; i < N; i++)
	{
		const dk::V &p = M.pos[i], &n = M.nor[i]; P.Add(DK::Lugar(p)); F.Add(DK::Dir(n)); U0.Add(FVector2D(p.x + Base.X, p.y + Base.Y)); U1.Add(FVector2D(p.z + Base.Z, n.x)); U2.Add(FVector2D(n.y, n.z)); K.Add(FLinearColor(M.corte[i], FMath::Clamp(M.calor[i], 0.f, 1.f), M.queima[i], 1.f));
	}
	for (const int32 i : M.tri) T.Add(i);
	const bool bPraca = Arena && Arena->NaPraca(); if (UMaterialInterface* M = DK::Material(bPraca ? TEXT("M_Pedra_Quebrada_Praca") : TEXT("M_Pedra_Quebrada")); M && (!C->GetMaterial(0) || C->GetMaterial(0)->GetMaterial() != M->GetMaterial())) C->SetMaterial(0, UMaterialInstanceDynamic::Create(M, this)); // na praça, o mesmo concreto do Pirulito inteiro
	C->ClearAllMeshSections(); if (N) C->CreateMeshSection_LinearColor(0, P, T, F, U0, U1, U2, TArray<FVector2D>(), K, TArray<FProcMeshTangent>(), false);
	if (UMaterialInstanceDynamic* X = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) { X->SetVectorParameterValue("Origem", FLinearColor(Origem.X, Origem.Y, Origem.Z)); X->SetVectorParameterValue("Cor", Cor); X->SetScalarParameterValue("Esfria", 1.f); }
	if (!Apoios || !N) return;
	for (int32 a = -1; a <= 1; a++) for (int32 b = -1; b <= 1; b++) for (int32 c = -1; c <= 1; c++) if (a || b || c) // as pontas que tocam o chão, em metros
	{
		const FVector D(a, b, c); int32 Vai = 0; double Longe = -1e9; for (int32 i = 0; i < N; i++) if (const double S = FVector::DotProduct(P[i], D); S > Longe) { Longe = S; Vai = i; }
		Apoios->AddUnique(P[Vai] / 100.0);
	}
}

void ADKPedras::Largar(int32 i) { Pecas[Cacos[i].Peca]->SetVisibility(false); Pecas[Cacos[i].Peca]->ClearAllMeshSections(); Livres.Add(Cacos[i].Peca); Cacos.RemoveAt(i); }

void ADKPedras::Limpar()
{
	while (Cacos.Num()) Largar(Cacos.Num() - 1);
	for (UProceduralMeshComponent* C : Inteiras) if (C) { C->SetVisibility(false); C->ClearAllMeshSections(); }
	Vistas.Reset(); if (Arena) for (TObjectPtr<UPrimitiveComponent>& T : Arena->Trocas) T = nullptr;
}

/** corpo rígido simples: as pontas batem no chão e no que sobrou da pedra, com quique curto e atrito */
void ADKPedras::Cair(FCaco& C, float Dt)
{
	C.V.Z -= Peso * Dt; C.P += C.V * Dt; if (const double G = C.W.Size(); G > 1e-4) C.Q = (FQuat(C.W / G, G * Dt) * C.Q).GetNormalized();
	const double InvI = 1.0 / (0.4 * C.Raio * C.Raio); double Fundo = 0, Batida = 0; FVector Sai = FVector::ZeroVector, Onde = C.P; int32 Toques = 0;
	for (const FVector& A : C.Apoios)
	{
		const FVector R = C.Q.RotateVector(A), X = C.P + R; double F = -X.Z; FVector N = FVector::UpVector;
		if (C.De && C.Idade > 0.05f) // a pedra de onde saiu
		{
			const dk::V L(X.X - C.Pe.X, X.Z, X.Y - C.Pe.Y); if (const double K = C.De->campo(L); K > FMath::Max(F, 0.0)) { const double E = 0.3; const FVector D(C.De->campo(L + dk::V(-E, 0, 0)) - C.De->campo(L + dk::V(E, 0, 0)), C.De->campo(L + dk::V(0, 0, -E)) - C.De->campo(L + dk::V(0, 0, E)), C.De->campo(L + dk::V(0, -E, 0)) - C.De->campo(L + dk::V(0, E, 0))); F = FMath::Min(K, 0.6); N = D.GetSafeNormal(1e-9, FVector::UpVector); }
		}
		if (F <= 0) continue; Toques++; if (F > Fundo) { Fundo = F; Sai = N; Onde = X; }
		const FVector Vp = C.V + FVector::CrossProduct(C.W, R); const double Vn = FVector::DotProduct(Vp, N); if (Vn >= 0) continue; Batida = FMath::Max(Batida, -Vn);
		const FVector Rn = FVector::CrossProduct(R, N); const double J = -(1 + (Vn < -2.5 ? 0.22 : 0.0)) * Vn / (1 + Rn.SizeSquared() * InvI); FVector I = N * J; const FVector Vt = Vp - N * Vn; if (const double S = Vt.Size(); S > 1e-3) { const FVector T = Vt / S, Rt = FVector::CrossProduct(R, T); I -= T * FMath::Min(0.65 * J, S / (1 + Rt.SizeSquared() * InvI)); }
		C.V += I; C.W += FVector::CrossProduct(R, I) * InvI;
	}
	if (Toques) { C.P += Sai * FMath::Min(Fundo * 0.6, 0.25); const double Freia = FMath::Exp(-Dt * (C.bTorre ? 0.12 : 1.6)); /* em pé sobre o toco, nada segura o tombo dela */ C.W *= Freia; C.V.X *= Freia; C.V.Y *= Freia; } C.W = C.W.GetClampedToMaxSize(9.0); if (C.bTorre && Batida > 4.5 && Onde.Z < 0.7 && (C.Q.GetUpVector().Z < 0.62 || Batida > 11)) C.bParte = true; // a torre só se parte deitando no chão
	if (Batida > 3.5 && Efeitos) // levanta poeira e solta lascas conforme o tamanho e a força
	{
		const FVector3f Q(Onde); const float F = FMath::Clamp(static_cast<float>(Batida) / 10.f, 0.3f, 1.2f), Gd = FMath::Min(2.4f, C.Raio); Efeitos->Pedra(Q, FMath::RoundToInt32(2 + 4 * Gd * F), Gd * 0.5f, 2.5f + 3.f * F);
		if (Onde.Z < 0.5 && !C.bBateu) { const FLinearColor Terra = DK::Cor(Arena && Arena->NaPraca() ? "#8f8c86" : "#a98663"); Efeitos->Po(Q, 0.6f + Gd * F); if (C.Volume > 5.f) { Efeitos->PoRasteiro(Q, Terra, 1.5f + Gd * 1.6f, 1.f); if (Arena) Arena->Marcar(Onde * 100, Gd * 0.9f, DK::Cor("#6e4a2c")); } }
		if (Sossego <= 0.f && Som) { Sossego = 0.09f; Som->Quebra(C.Volume > 10.f && !C.bBateu ? TEXT("laje") : C.Volume > 0.6f ? TEXT("bloco") : TEXT("entulho"), static_cast<float>(Batida) / 14.f, C.P * 100); }
		C.bBateu |= Onde.Z < 0.5;
	}
	C.Parado = Toques && C.V.Size() < 0.45 && C.W.Size() < (C.bTorre ? 0.02 : 0.5) ? C.Parado + Dt : 0.f; if (C.Parado > 0.5f || (C.Idade > (C.bTorre ? 14.f : 8.f) && Toques)) { C.bDorme = true; C.Parado = 0.f; }
}

/** o pedaço em queda contra o corpo de cada lutador, pela forma de verdade do pedaço */
void ADKPedras::Acertar(FCaco& C, dk::Partida& P)
{
	if (C.bDorme || C.Idade < 0.15f || C.V.Size() < 3.0 || !C.Forma) return; const dk::V Onde(C.P.X, C.P.Z, C.P.Y), Vel(C.V.X, C.V.Z, C.V.Y);
	for (dk::Lutador* L : P.l)
	{
		bool bPega = false; for (const double A : { 0.2, 0.55, 0.9 })
		{
			const FVector X = C.Q.UnrotateVector(FVector(L->pos.x, L->pos.z, L->pos.y + L->cfg.altura * A) - C.P); if (C.Forma->g.campo(dk::V(X.X, X.Z, X.Y)) > -0.4) { bPega = true; break; }
		}
		if (bPega && P.esmagar(*L, Onde, Vel, C.Volume)) C.V *= 0.7;
	}
}

/** veste o pedaço com a malha dele e acha as pontas que tocam o chão */
bool ADKPedras::Vestido(FCaco& C, const FLinearColor& Cor)
{
	if (!Livres.Num()) { Pecas.Add(Nova()); Livres.Add(Pecas.Num() - 1); } C.Peca = Livres.Pop(); C.Apoios.Reset(); Vestir(Pecas[C.Peca], C.Forma->g, C.Base, C.Pe, Cor, &C.Apoios); if (!C.Apoios.Num()) { Livres.Add(C.Peca); return false; }
	double Soma = 0; for (const FVector& A : C.Apoios) Soma += A.Size(); C.Raio = FMath::Max(0.25, Soma / C.Apoios.Num()); return true;
}
/** a torre deitou no chão: vira blocos, cada um com a velocidade do ponto em que estava */
void ADKPedras::Partir(int32 i)
{
	const FCaco C = Cacos[i]; dk::Rocha R(C.Forma->g); std::vector<dk::CacoPedra> Sai = R.despedacar(-99, FMath::Clamp(FMath::RoundToInt32(FMath::Pow(C.Volume, 1.f / 3.f) * 1.8f), 3, 8)); if (Sai.empty()) { Cacos[i].bParte = Cacos[i].bTorre = false; return; } Largar(i);
	for (dk::CacoPedra& Q : Sai)
	{
		while (Cacos.Num() >= MaxCacos) Largar(0); FCaco N; N.De = C.De; N.Pe = C.Pe; N.Volume = Q.volume; const FVector M(Q.meio.x, Q.meio.z, Q.meio.y), Braco = C.Q.RotateVector(M); N.Base = C.Base + FVector(Q.meio.x, Q.meio.y, Q.meio.z); N.Forma = std::make_shared<dk::CacoPedra>(std::move(Q)); N.Q = C.Q; N.P = C.P + Braco; N.Quente = C.Quente;
		N.V = (C.V + FVector::CrossProduct(C.W, Braco)) * 0.55 + FMath::VRand() * 1.8; N.V.Z = FMath::Max(N.V.Z * 0.3, 0.0) + FMath::FRandRange(0.5, 3.0); N.W = C.W * 0.5 + FMath::VRand() * 1.8; if (Vestido(N, FLinearColor::White)) Cacos.Add(MoveTemp(N));
	}
	if (Efeitos) { const FVector3f O(C.P.X, C.P.Y, 0.2f); Efeitos->PoRasteiro(O, DK::Cor("#8f8c86"), 9.f, 1.8f); Efeitos->Pedra(O, 24, 2.4f, 6.f); if (Arena) { Arena->Poeirar(FVector(C.P.X, C.P.Y, 1.5) * 100, 1.f); Arena->Abalar(FVector(C.P.X, C.P.Y, 0) * 100, 1.2f); } } if (Som) Som->Quebra(TEXT("laje"), 1.f, C.P * 100);
}

void ADKPedras::Mostrar(dk::Partida& P, float Dt, const FDKVisao& Visao)
{
	if (bAquecendo) { bAquecendo = false; Pecas[0]->SetVisibility(false); }
	const int32 N = static_cast<int32>(P.pedras.size()); if (Vistas.Num() != N) Vistas.SetNum(N); if (Inteiras.Num() < N) Inteiras.SetNum(N); if (Arena && Arena->Trocas.Num() < N) Arena->Trocas.SetNum(N);
	int32 Refeitas = 0;
	for (int32 i = 0; i < N; i++)
	{
		const dk::Pedra& Q = P.pedras[i]; FVistaPedra& Vi = Vistas[i]; const dk::Rocha* R = Q.viva ? Q.rocha.get() : nullptr;
		if (!R) { if (Vi.Quem) { Vi = FVistaPedra(); Inteiras[i]->SetVisibility(false); if (Arena) Arena->Trocas[i] = nullptr; } continue; }
		if (!Inteiras[i]) Inteiras[i] = Nova(); UProceduralMeshComponent* C = Inteiras[i];
		if (Vi.Quem != R || (Vi.Versao != R->versao && Refeitas < 2)) { Refeitas++; Vi.Quem = R; Vi.Versao = R->versao; Vestir(C, R->g, FVector::ZeroVector, FVector(Q.x, 0, Q.z), DK::CorLuz(R->cor), nullptr); }
		C->SetRelativeLocation(FVector(Q.x, Q.z, 0) * 100.0); if (UMaterialInstanceDynamic* X = Cast<UMaterialInstanceDynamic>(C->GetMaterial(0))) X->SetScalarParameterValue("Esfria", R->quente);
		if (Arena) Arena->Trocas[i] = C;
	}
	for (const dk::Partida::Queda& K : P.quedas)
	{
		while (Cacos.Num() >= MaxCacos) Largar(0);
		FCaco C; C.De = K.de; C.Forma = K.caco; C.Pe = DK::Dir(K.pe); C.P = DK::Dir(K.pe + K.caco->meio); C.V = DK::Dir(K.vel); C.Volume = K.caco->volume; const dk::V& M = K.caco->meio;
		C.Base = FVector(M.x, M.y, M.z); if (!Vestido(C, DK::CorLuz(K.cor))) continue;
		const FVector Tomba = FVector::CrossProduct(FVector::UpVector, C.V.GetSafeNormal2D()); C.W = (Tomba * FMath::Min(2.5, C.V.Size2D() * 0.6) + FMath::VRand() * 1.6) / FMath::Max(0.7f, C.Raio); // tomba para onde foi empurrado
		if (K.tomba.tam2() > 0.1) { C.bTorre = true; C.W = FVector::CrossProduct(FVector::UpVector, DK::Dir(K.tomba)) * 0.42; if (Som) Som->Quebra(TEXT("desmorona"), 0.35f, C.P * 100); } // a torre começa devagar e a gravidade faz o resto
		Cacos.Add(MoveTemp(C));
	}
	P.quedas.clear(); Sossego -= Dt; const bool bLonge = P.cena && P.cena->espaco != dk::Espaco::nenhum && P.cena->espaco != dk::Espaco::noite; // as cenas no espaço não veem a ilha
	for (int32 i = Cacos.Num() - 1; i >= 0; i--) if (Cacos[i].bParte) { Partir(i); break; }
	for (int32 i = Cacos.Num() - 1; i >= 0; i--)
	{
		FCaco& C = Cacos[i]; UProceduralMeshComponent* M = Pecas[C.Peca]; C.Idade += Dt; C.Quente *= FMath::Exp(-Dt * 0.55f);
		if (!C.bDorme) { const int32 Passos = FMath::Clamp(FMath::CeilToInt32(Dt * 90.f), 0, 6); for (int32 k = 0; k < Passos && !C.bDorme; k++) Cair(C, Dt / Passos); Acertar(C, P); if (Som && Dt > 0.f && C.V.SizeSquared() > 4.0) Som->Escombros(FMath::Min(2.f, C.Raio), C.P * 100); }
		else if ((C.Parado += Dt) > (P.praca ? 28.f : 9.f)) { C.P.Z -= Dt * (0.25 + C.Raio * 0.35); if (C.P.Z < -C.Raio * 1.6 - 0.3) { Largar(i); continue; } } // a terra engole
		M->SetWorldLocationAndRotation(C.P * 100.0, C.Q); if (UMaterialInstanceDynamic* X = Cast<UMaterialInstanceDynamic>(M->GetMaterial(0))) X->SetScalarParameterValue("Esfria", C.Quente);
		const bool bSome = Visao.Some(C.Some, Visao.TampaSolto(C.P, C.Raio * 1.15, C.P.Z + C.Raio)) || bLonge; if (M->IsVisible() == bSome) M->SetVisibility(!bSome);
	}
}

void ADKPedras::Aquecer(const FVector& Olho, const FVector& Frente)
{
	const dk::Dados* D = DK::Dados(); if (!D || D->formas.empty()) return; if (!Pecas.Num()) { Pecas.Add(Nova()); Livres.Add(0); }
	UProceduralMeshComponent* C = Pecas[0]; if (!C->GetNumSections()) { dk::Rocha R(D->formas[18 % D->formas.size()]); R.cavar(dk::V(-6, 2, 0), dk::V(6, 2, 0), 1, 1); Vestir(C, R.g, FVector::ZeroVector, FVector::ZeroVector, FLinearColor::White, nullptr); }
	C->SetWorldLocation(Olho + Frente * 1400 - FVector(0, 0, 200)); C->SetVisibility(true); bAquecendo = true;
}
