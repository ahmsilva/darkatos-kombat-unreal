#include "DKCena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr int32 Aneis = 110, Gomos = 12, NTubo = (Aneis + 1) * (Gomos + 1); // corpo do dragão
	constexpr double RCeu = 880; // estrelas: por dentro do céu da arena
	FTransform Encaixe(const dk::Eixos& E) { return FTransform(FMatrix(DK::Dir(E.x), DK::Dir(E.z), DK::Dir(E.y), DK::Lugar(E.o))); }
}

ADKCena::ADKCena()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	auto Preparar = [this](UPrimitiveComponent* C) { C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetReceivesDecals(false); C->bAffectDistanceFieldLighting = false; C->bAffectDynamicIndirectLighting = false; C->SetVisibility(false); };
	for (int32 i = 0; i < NPecas; i++) { UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Peca%d"), i)); Preparar(C); Pecas.Add(C); }
	auto Poe = [this](int32 i, double Tam, double Z = 0, int32 Ordem = 0) { Pecas[i]->SetRelativeScale3D(FVector(Tam)); Pecas[i]->SetRelativeLocation(DK::Lugar({ 0, 0, Z })); Pecas[i]->SetTranslucentSortPriority(Ordem); };
	using dk::Cena;
	Poe(Estrelas, RCeu); Poe(Terra, Cena::RT); Poe(Cascalho, Cena::RT); Poe(Halo, Cena::RT * 3, -8, -2); Poe(FogoTerra, Cena::RT * 4, 0, 3); Poe(Anel, Cena::RT * 7, 0, 4); Pecas[Anel]->SetRelativeRotation(Encaixe(dk::Eixos::de({}, -1.25, 0.22)).GetRotation());
	Poe(Lua, Cena::RL); Poe(ClaraoLua, Cena::RL * 4, -Cena::RL, -2); Poe(Sol, Cena::RS); Poe(Coroa, Cena::RS * 3, -4, -2); Poe(JatoSol, Cena::RS * 4, 0, 3);
	Pecas[Terra]->SetBoundsScale(6.f); Pecas[Cascalho]->SetBoundsScale(6.f); Pecas[Sol]->SetBoundsScale(6.f);
	LuzSol = CreateDefaultSubobject<UPointLightComponent>("LuzSol"); LuzSol->SetupAttachment(RootComponent); LuzSol->SetMobility(EComponentMobility::Movable); LuzSol->SetCastShadows(false); LuzSol->SetIntensityUnits(ELightUnits::Candelas); LuzSol->SetIntensity(0.f);
	LuzSol->SetRelativeLocation(DK::Lugar({ -10, 16, 160 })); LuzSol->SetAttenuationRadius(9000.f); LuzSol->SetSourceRadius(900.f); LuzSol->SetVisibility(false); // perto de quem desce em frente ao sol (z = 188), e grande, para o contorno ficar macio
	Poe(LuaPartida, Cena::RL); Poe(CascalhoLua, Cena::RL); Poe(FogoLua, Cena::RL * 4, 0, 3); Pecas[LuaPartida]->SetBoundsScale(6.f); Pecas[CascalhoLua]->SetBoundsScale(6.f); // os mesmos pedaços da Terra, no tamanho da lua
	for (int32 i = Sol; i <= FogoLua; i++) { const int32 R = i + SolRaff - Sol; Pecas[R]->SetRelativeTransform(Pecas[i]->GetRelativeTransform()); Pecas[R]->SetTranslucentSortPriority(Pecas[i]->TranslucencySortPriority); Pecas[R]->SetBoundsScale(Pecas[i]->BoundsScale); } // cópias que ardem em verde, na mesma ordem
	Poe(Saturno, 8); Poe(AnelSaturno, 8 * 2.35, 0, 1); Poe(Galaxia, Cena::GALAXIA, 0, -2);
	Corpo = CreateDefaultSubobject<UProceduralMeshComponent>("Dragao"); Preparar(Corpo); Corpo->SetUsingAbsoluteLocation(true); Corpo->SetUsingAbsoluteRotation(true); Corpo->SetUsingAbsoluteScale(true);
}

void ADKCena::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Formas[NPecas] = { TEXT("SM_Bola"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa") };
	const TCHAR* Nomes[NPecas] = { TEXT("M_Estrelas"), TEXT("M_Terra"), TEXT("M_Cascalho"), TEXT("M_Halo"), TEXT("M_Fogo_Terra"), TEXT("M_Anel"), TEXT("M_Lua"), TEXT("M_Clarao_Lua"), TEXT("M_Sol"), TEXT("M_Coroa"), TEXT("M_Jato_Sol"), TEXT("M_Lua_Partida"), TEXT("M_Cascalho_Lua"), TEXT("M_Fogo_Lua"), TEXT("M_Saturno"), TEXT("M_Saturno_Anel"), TEXT("M_Galaxia"), TEXT("M_Sol_Raff"), TEXT("M_Coroa_Raff"), TEXT("M_Jato_Sol_Raff"), TEXT("M_Lua_Partida_Raff"), TEXT("M_Cascalho_Lua_Raff"), TEXT("M_Fogo_Lua_Raff") };
	for (int32 i = 0; i < NPecas; i++)
	{
		UStaticMesh* M = DK::Forma(Formas[i]); UMaterialInterface* X = DK::Material(Nomes[i]); Faltando += !M + !X; Pecas[i]->SetStaticMesh(M);
		Mats.Add(X ? UMaterialInstanceDynamic::Create(X, this) : nullptr); if (Mats[i]) Pecas[i]->SetMaterial(0, Mats[i]);
	}

	// o dragão: o arquivo traz as peças; o tubo do corpo, com escamas em cima e placas na barriga, vem depois delas
	TArray<uint8> B; const FString Arquivo = FPaths::ProjectContentDir() / TEXT("Dados/fera.bin");
	if (!FFileHelper::LoadFileToArray(B, *Arquivo) || B.Num() < 12) { Faltando++; UE_LOG(LogTemp, Error, TEXT("Não consegui ler %s"), *Arquivo); return; }
	const uint32* Cab = reinterpret_cast<const uint32*>(B.GetData()); const int32 N = Cab[0], NI = Cab[1];
	if (B.Num() != 12 + N * 28 + NI * 4) { Faltando++; UE_LOG(LogTemp, Error, TEXT("%s está com o tamanho errado"), *Arquivo); return; }
	const FVector3f* P = reinterpret_cast<const FVector3f*>(Cab + 3); const uint32* G = reinterpret_cast<const uint32*>(P + 2 * N);
	auto Ponto = [this](const FVector3f& Q, int32 Tipo) { const double Z = FMath::FloorToDouble(Q.Z); Uv0.Add(FVector2D(Q.X, Q.Y)); Uv1.Add(FVector2D(Z, Q.Z - Z)); Uv2.Add(FVector2D(Tipo, 0)); }; // z em duas partes: a placa de vídeo guarda poucas casas
	for (int32 i = 0; i < N; i++) { Lugar.Add(P[i]); Face.Add(P[N + i]); Dono.Add(G[i] & 255); Ponto(P[i], G[i] >> 8); }
	for (int32 i = 0; i < NI; i += 3) for (int32 k : { 0, 2, 1 }) Tri.Add(G[N + i + k]);
	for (int32 i = 0; i <= Aneis; i++) for (int32 k = 0; k <= Gomos; k++)
	{
		const float A = k / float(Gomos) * 6.2832f + 3.1416f; Ponto(FVector3f(FMath::Sin(A) * 0.35f, FMath::Cos(A) * 0.35f, -i / float(Aneis) * dk::Fera::COMP), 3);
		if (i < Aneis && k < Gomos) { const int32 X = N + i * (Gomos + 1) + k, Y = X + Gomos + 1; Tri.Append({ X, Y, X + 1, Y, Y + 1, X + 1 }); }
	}
	Pontos.SetNumZeroed(N + NTubo); Faces.SetNumZeroed(N + NTubo);
	Corpo->CreateMeshSection_LinearColor(0, Pontos, Tri, Faces, Uv0, Uv1, Uv2, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	if (UMaterialInterface* X = DK::Material(TEXT("M_Fera"))) { MatCorpo = UMaterialInstanceDynamic::Create(X, this); Corpo->SetMaterial(0, MatCorpo); } else Faltando++;
}

void ADKCena::Numero(int32 Qual, FName Nome, double V) { if (Mats[Qual]) Mats[Qual]->SetScalarParameterValue(Nome, V); }

void ADKCena::Dragao(const dk::Fera& F, const FLinearColor& Cor)
{
	if (!MatCorpo) return;
	using dk::Eixos; using dk::V;
	const Eixos Raiz = F.raiz(), Cranio = Raiz * F.cranio(); Eixos E[80]; int32 n = 0;
	for (int32 i = 0; i < dk::Fera::PRESOS; i++) E[n++] = Raiz * F.preso(i);
	E[n++] = Cranio; E[n++] = Cranio * F.boca();
	for (int32 l : { 1, -1 }) { Eixos R = Cranio; for (int32 i = 0; i < 9; i++) E[n++] = R = R * F.fio(l, i); }
	for (int32 i = 0; i < 4; i++) E[n++] = E[dk::Fera::ESPINHOS + i] * F.coxa(i);
	for (int32 i = 0; i < 4; i++, n++) E[n] = E[n - 4] * F.canela(i);
	const FVector Meio = DK::Lugar(Raiz.o); // os pontos ficam em relação ao dragão, para não perder precisão longe do centro
	for (int32 i = 0; i < Lugar.Num(); i++)
	{
		const Eixos& Q = E[Dono[i]]; const FVector3f &P = Lugar[i], &N = Face[i];
		Pontos[i] = DK::Lugar(Q.ponto({ P.X, P.Y, P.Z })) - Meio; Faces[i] = DK::Dir(Q.dir({ N.X, N.Y, N.Z })).GetSafeNormal();
	}
	for (int32 i = 0, j = Lugar.Num(); i <= Aneis; i++)
	{
		const double S = i / double(Aneis) * dk::Fera::COMP, R = dk::Fera::grossura(S); const V A = F.espinha(S); V Fr = A - F.espinha(S + 0.05); Fr.normaliza(); V L = V(0, 1, 0).cruz(Fr); L.normaliza(); const V C = Fr.cruz(L);
		for (int32 k = 0; k <= Gomos; k++, j++) { const double W = k / double(Gomos) * 6.2832 + 3.1416; const V N = L * std::sin(W) + C * std::cos(W); Pontos[j] = DK::Lugar(Raiz.ponto(A + N * R)) - Meio; Faces[j] = DK::Dir(Raiz.dir(N)).GetSafeNormal(); }
	}
	Corpo->SetWorldLocation(Meio); Corpo->UpdateMeshSection_LinearColor(0, Pontos, Faces, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>());
	MatCorpo->SetScalarParameterValue("t", F.t); MatCorpo->SetScalarParameterValue("a", F.a); MatCorpo->SetScalarParameterValue("nasce", F.nasce); MatCorpo->SetVectorParameterValue("Cor", Cor);
}

void ADKCena::Mostrar(const dk::Cena* C, double Entre)
{
	using dk::Espaco;
	const Espaco E = C ? C->espaco : Espaco::nenhum; const bool bTerra = E == Espaco::terra, bLua = C && E != Espaco::nenhum && C->astro.lua, bSol = C && E != Espaco::nenhum && C->astro.sol, bParte = bLua && C->astro.racha > 0, bFoi = bParte && C->astro.ex > 0, bFora = C && E != Espaco::nenhum, bSaturno = bFora && C->saturno.ativo && C->saturno.r > 0.01;
	bool bVe[NPecas] = { E != Espaco::nenhum, bTerra, bTerra && (C->terra.ex > 0 || C->terra.racha > 0.05), bTerra && C->terra.ex <= 0.001, bTerra && C->terra.ex > 0, bTerra && C->terra.onda > 0 && C->terra.onda < 0.999, bLua && !bParte, bLua && C->astro.clarao, bSol, bSol, bSol && C->astro.desde > 0 && C->astro.apaga < 0.999, bParte, bParte && (bFoi || C->astro.racha > 0.05), bFoi, bSaturno, bSaturno, bFora && C->galaxia.ativo };
	const int32 V = C && C->qual == dk::Cena::meteoro ? SolRaff - Sol : 0; if (V) for (int32 i = Sol; i <= FogoLua; i++) { bVe[i + V] = bVe[i]; bVe[i] = false; } // o Raff usa as cópias dele
	for (int32 i = 0; i < NPecas; i++) if (Pecas[i]->IsVisible() != bVe[i]) Pecas[i]->SetVisibility(bVe[i]);
	const bool bFera = C && C->fera.visivel; if (Corpo->IsVisible() != bFera) Corpo->SetVisibility(bFera);
	if (LuzSol->IsVisible() != bSol) LuzSol->SetVisibility(bSol);
	if (!C) return;
	if (bFera) Dragao(dk::Fera::entre(C->feraAntes, C->fera, Entre), DK::Cor(C->a.cfg.corRaio));
	if (E != Espaco::nenhum)
	{
		SetActorLocation(DK::Lugar(C->centro)); const double Falta = (1 - Entre) / 60; // o espaço anda liso entre dois passos
		Numero(Estrelas, "t", bTerra ? C->terra.t : C->astro.t); Numero(Estrelas, "brilho", bTerra ? 1 : C->astro.brilho);
		if (bTerra)
		{
			const auto& T = C->terra; const double Ex = T.ex > 0 ? FMath::Max(T.ex - Falta, 0.002) : 0; // segundos desde a explosão
			for (int32 i : { Terra, Cascalho, FogoTerra }) { Numero(i, "t", T.t - Falta); Numero(i, "fogo", T.fogo); }
			for (int32 i : { Terra, Cascalho, Halo }) { Numero(i, "racha", T.racha); Numero(i, "ex", Ex); }
			for (int32 i : { Terra, Cascalho }) Numero(i, "giro", T.giro);
			Numero(FogoTerra, "ex", Ex); Numero(FogoTerra, "raioF", T.raioF); Numero(Anel, "onda", T.onda);
		}
		Numero(Lua, "giro", C->astro.giro);
		if (bSol)
		{
			const auto& A = C->astro; const double Desde = A.desde > 0 ? FMath::Max(A.desde - Falta, 0.002) : 0; // segundos desde que o raio bateu
			for (int32 i : { Sol + V, Coroa + V, JatoSol + V }) { Numero(i, "t", A.t - Falta); Numero(i, "desde", Desde); Numero(i, "apaga", A.apaga); }
			for (int32 i : { Sol + V, JatoSol + V }) if (Mats[i]) Mats[i]->SetVectorParameterValue("alvo", FLinearColor(A.alvo.x, A.alvo.y, A.alvo.z));
			if (V) for (int32 i : { SolRaff, CoroaRaff, JatoSolRaff }) { Numero(i, "verde", A.verde); Numero(i, "tam", A.tam); Pecas[i]->SetRelativeScale3D(FVector((i == SolRaff ? 1 : i == CoroaRaff ? 3 : 4) * dk::Cena::RS * A.tam)); }
			const float Vivo = FMath::Square(1 - A.apaga); LuzSol->SetIntensity(10500.f * (0.05f + 0.95f * Vivo)); LuzSol->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.2f, 0.05f), FLinearColor(1.f, 0.6f, 0.26f), Vivo));
		}
		if (bSaturno)
		{
			const dk::Cena::Planeta &Y = C->saturno, &X = C->saturnoAntes.ativo ? C->saturnoAntes : Y; FTransform G; G.Blend(Encaixe(X.e), Encaixe(Y.e), Entre); const double R = FMath::Lerp(X.r, Y.r, Entre); // o que é y nas regras é o Z daqui: o polo
			Pecas[Saturno]->SetWorldTransform(FTransform(G.GetRotation(), G.GetLocation(), FVector(R, R, R * 0.92))); Pecas[AnelSaturno]->SetWorldTransform(FTransform(G.GetRotation() * FQuat(FVector(1, 0, 0), UE_HALF_PI), G.GetLocation(), FVector(R * 2.35)));
			const FVector Polo = G.GetRotation().GetUpVector(); Numero(Saturno, "giro", C->astro.t * 0.5);
			for (int32 i : { Saturno, AnelSaturno }) { Numero(i, "luzBola", Y.luz); if (Mats[i]) { Mats[i]->SetVectorParameterValue("eixo", FLinearColor(Polo.X, Polo.Z, Polo.Y)); Mats[i]->SetVectorParameterValue("bola", FLinearColor(Y.bola.x, Y.bola.y, Y.bola.z)); } }
		}
		if (C->galaxia.ativo) { FTransform G = Encaixe(C->galaxia.e); G.SetScale3D(FVector(dk::Cena::GALAXIA)); Pecas[Galaxia]->SetWorldTransform(G); Numero(Galaxia, "t", C->galaxia.t - Falta); Numero(Galaxia, "onda", C->galaxia.onda); }
		if (bParte)
		{
			const auto& A = C->astro; const double Ex = bFoi ? FMath::Max(A.ex - Falta, 0.002) : 0;
			for (int32 i : { LuaPartida + V, CascalhoLua + V, FogoLua + V }) { Numero(i, "t", A.t - Falta); Numero(i, "fogo", A.fogo); Numero(i, "ex", Ex); Numero(i, "verde", A.verde); }
			for (int32 i : { LuaPartida + V, CascalhoLua + V }) { Numero(i, "racha", A.racha); Numero(i, "giro", A.giro); }
			Numero(FogoLua + V, "raioF", A.raioF); Numero(LuaPartida + V, "raios", A.raios);
		}
	}
	if (!Efeitos) return;
	const FLinearColor Cor = DK::Cor(C->a.cfg.corRaio); float Sorteio = 0.2f;
	for (const auto* R : { &C->rv, &C->rv2 }) { if (R->ativo) Efeitos->Raio(FVector3f(DK::Dir(R->orig)), FVector3f(DK::Dir(R->dir)), R->comp, R->larg, R->t, Cor, Sorteio); Sorteio += 0.5f; }
	if (C->esfera.ativo) { const dk::Cena::Globo &X = C->esferaAntes.ativo ? C->esferaAntes : C->esfera, &Y = C->esfera; dk::V P = X.p; P.rumo(Y.p, Entre); Efeitos->Esfera(FVector3f(DK::Dir(P)), FMath::Lerp(X.r, Y.r, Entre), Cor); }
}

void ADKCena::Aquecer(const FVector& Olho, const FVector& Frente)
{
	SetActorLocation(Olho + Frente * 3000.f); for (UStaticMeshComponent* C : Pecas) C->SetVisibility(true);
	dk::Fera F; F.pos = DK::DeLugar(Olho + Frente * 3000.f); Dragao(F, FLinearColor::White); Corpo->SetVisibility(true);
}
