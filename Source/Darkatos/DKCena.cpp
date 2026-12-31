#include "DKCena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKVisao.h"
#include "Async/ParallelFor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
THIRD_PARTY_INCLUDES_START
#include "Terceiros/FastNoiseLite.h"
THIRD_PARTY_INCLUDES_END

namespace
{
	constexpr int32 Aneis = 240, Gomos = 28, NTubo = (Aneis + 1) * (Gomos + 1); // corpo do dragão
	constexpr int32 NCacos = 44; // estilhaços do Tengai Shinsei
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
	for (int32 i : { LuaPartidaRaff, CascalhoLuaRaff, FogoLuaRaff }) Pecas[i]->SetRelativeScale3D(FVector(Cena::RLUA * (i == FogoLuaRaff ? 4 : 1))); // a dele é do tamanho de uma lua
	Poe(Massa, 5, 0, 5); Poe(Marte, Cena::RMARTE); Poe(MartePartido, Cena::RMARTE); Poe(CascalhoMarte, Cena::RMARTE); Poe(FogoMarte, Cena::RMARTE * 4, 0, 3); Pecas[MartePartido]->SetBoundsScale(8.f); Pecas[CascalhoMarte]->SetBoundsScale(8.f);
	Poe(Orbitas, 400, 0, -1); Pecas[Orbitas]->SetRelativeRotation(FQuat(FVector(1, 0, 0), UE_HALF_PI)); Poe(CeuMarte, RCeu - 20); for (int32 i = Mundo; i < NPecas; i++) Poe(i, 1);
	Poe(Saturno, 12); Poe(AnelSaturno, 12 * 2.35, 0, 1); Poe(Galaxia, Cena::GALAXIA, 0, -2); Poe(Orbita, RCeu);
	for (int32 i = 0; i < 2; i++) { UProceduralMeshComponent* C = CreateDefaultSubobject<UProceduralMeshComponent>(*FString::Printf(TEXT("Meteoro%d"), i)); Preparar(C); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); Rochas.Add(C); }
	auto Solta = [&](const FString& Nome) { UProceduralMeshComponent* C = CreateDefaultSubobject<UProceduralMeshComponent>(*Nome); Preparar(C); C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); return C; };
	Cratera = Solta(TEXT("Cratera")); ChaoMarte = Solta(TEXT("ChaoMarte")); for (int32 i = 0; i < NCacos; i++) { Cacos.Add(Solta(FString::Printf(TEXT("Caco%d"), i))); Cacos[i]->SetCastShadow(true); }
	Corpo = CreateDefaultSubobject<UProceduralMeshComponent>("Dragao"); Preparar(Corpo); Corpo->SetUsingAbsoluteLocation(true); Corpo->SetUsingAbsoluteRotation(true); Corpo->SetUsingAbsoluteScale(true);
}

void ADKCena::BeginPlay()
{
	Super::BeginPlay();
	const TCHAR* Formas[NPecas] = { TEXT("SM_Bola"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Placa"), TEXT("SM_Bola"), TEXT("SM_Terra"), TEXT("SM_Cascalho"), TEXT("SM_Placa"), TEXT("SM_Placa"), TEXT("SM_Bola") };
	const TCHAR* Nomes[NPecas] = { TEXT("M_Estrelas"), TEXT("M_Terra"), TEXT("M_Cascalho"), TEXT("M_Halo"), TEXT("M_Fogo_Terra"), TEXT("M_Anel"), TEXT("M_Lua"), TEXT("M_Clarao_Lua"), TEXT("M_Sol"), TEXT("M_Coroa"), TEXT("M_Jato_Sol"), TEXT("M_Lua_Partida"), TEXT("M_Cascalho_Lua"), TEXT("M_Fogo_Lua"), TEXT("M_Saturno"), TEXT("M_Saturno_Anel"), TEXT("M_Galaxia"), TEXT("M_Sol_Raff"), TEXT("M_Coroa_Raff"), TEXT("M_Jato_Sol_Raff"), TEXT("M_Lua_Partida_Raff"), TEXT("M_Cascalho_Lua_Raff"), TEXT("M_Fogo_Lua_Raff"), TEXT("M_Orbita"), TEXT("M_Massa"), TEXT("M_Marte"), TEXT("M_Marte_Partido"), TEXT("M_Cascalho_Marte"), TEXT("M_Fogo_Marte"), TEXT("M_Orbitas"), TEXT("M_Marte_Ceu") };
	for (int32 i = 0; i < NPecas; i++)
	{
		UStaticMesh* M = DK::Forma(i < Mundo ? Formas[i] : TEXT("SM_Bola")); UMaterialInterface* X = DK::Material(i < Mundo ? Nomes[i] : TEXT("M_Planeta")); Faltando += !M + !X; Pecas[i]->SetStaticMesh(M);
		Mats.Add(X ? UMaterialInstanceDynamic::Create(X, this) : nullptr); if (Mats[i]) Pecas[i]->SetMaterial(0, Mats[i]);
	}

	// os planetas do sistema solar, na ordem de Cena::fSistema: duas cores, e quanto de faixas (gás) em vez de manchas (rocha)
	const struct { FLinearColor A, B; float Faixas; } Tintas[dk::Cena::MUNDOS] = { { { 0.30f, 0.25f, 0.21f }, { 0.13f, 0.11f, 0.10f }, 0.f }, { { 0.85f, 0.62f, 0.30f }, { 0.55f, 0.32f, 0.13f }, 0.35f }, { { 0.03f, 0.13f, 0.42f }, { 0.75f, 0.80f, 0.85f }, 0.1f }, { { 0.72f, 0.50f, 0.32f }, { 0.36f, 0.17f, 0.09f }, 1.f }, { { 0.38f, 0.74f, 0.80f }, { 0.28f, 0.60f, 0.70f }, 0.7f }, { { 0.07f, 0.20f, 0.72f }, { 0.12f, 0.38f, 0.85f }, 0.8f } };
	for (int32 i = 0; i < dk::Cena::MUNDOS; i++) if (UMaterialInstanceDynamic* M = Mats[Mundo + i]) { M->SetVectorParameterValue("corA", Tintas[i].A); M->SetVectorParameterValue("corB", Tintas[i].B); M->SetScalarParameterValue("faixas", Tintas[i].Faixas); M->SetScalarParameterValue("sorte", i * 7.3f); }
	FazerMeteoros(); FazerCratera(); FazerMarte();
	// o dragão: o arquivo traz as peças; o tubo do corpo, com escamas em cima e placas na barriga, vem depois delas
	TArray<uint8> B; const FString Arquivo = FPaths::ProjectContentDir() / TEXT("Dados/fera.bin");
	if (!FFileHelper::LoadFileToArray(B, *Arquivo) || B.Num() < 12) { Faltando++; UE_LOG(LogTemp, Error, TEXT("Não consegui ler %s"), *Arquivo); return; }
	const uint32* Cab = reinterpret_cast<const uint32*>(B.GetData()); const int32 N = Cab[0], NI = Cab[1];
	if (B.Num() != 12 + N * 44 + NI * 4 || Cab[2] != 2) { Faltando++; UE_LOG(LogTemp, Error, TEXT("%s está com o tamanho errado"), *Arquivo); return; }
	const FVector3f* P = reinterpret_cast<const FVector3f*>(Cab + 3); const FVector4f* X = reinterpret_cast<const FVector4f*>(P + 2 * N); const uint32* G = reinterpret_cast<const uint32*>(X + N); // X: dobra, calor, volta e fileira, como fera.hlsl explica
	auto Ponto = [this](const FVector3f& Q, int32 Tipo, float Dobra, float Calor, float Volta, float Fila) { const double Z = FMath::FloorToDouble(Q.Z); Uv0.Add(FVector2D(Q.X, Q.Y)); Uv1.Add(FVector2D(Z, Q.Z - Z)); Uv2.Add(FVector2D(Tipo + Dobra * 0.49f, Calor)); Uv3.Add(FVector2D(Volta, Fila)); }; // z em duas partes: a placa de vídeo guarda poucas casas
	for (int32 i = 0; i < N; i++) { Lugar.Add(P[i]); Face.Add(P[N + i]); Dono.Add(G[i] & 255); FVector4f Q; FMemory::Memcpy(&Q, X + i, sizeof Q); Ponto(P[i], G[i] >> 8, Q.X, Q.Y, Q.Z, Q.W); }
	for (int32 i = 0; i < NI; i += 3) for (int32 k : { 0, 2, 1 }) Tri.Add(G[N + i + k]);
	double Fila = 0; for (int32 i = 0; i <= Aneis; i++) // a escama é do tamanho da grossura dele naquele ponto: miúda no pescoço e na cauda
	{
		const double S = i / double(Aneis) * dk::Fera::COMP, Inteira = FMath::FloorToDouble(Fila);
		for (int32 k = 0; k <= Gomos; k++)
		{
			const float V = k / float(Gomos) * 2 - 1, A = V * UE_PI; Ponto(FVector3f(FMath::Sin(A) * 0.35f, FMath::Cos(A) * 0.35f, -S), 6, 1, Fila - Inteira, V, Inteira);
			if (i < Aneis && k < Gomos) { const int32 I = N + i * (Gomos + 1) + k, J = I + Gomos + 1; Tri.Append({ I, J, I + 1, J, J + 1, I + 1 }); }
		}
		Fila += dk::Fera::COMP / Aneis / (dk::Fera::grossura(S) * 0.40);
	}
	Pontos.SetNumZeroed(N + NTubo); Faces.SetNumZeroed(N + NTubo);
	Corpo->CreateMeshSection_LinearColor(0, Pontos, Tri, Faces, Uv0, Uv1, Uv2, Uv3, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
	if (UMaterialInterface* X = DK::Material(TEXT("M_Fera_Fogo"))) { MatCorpo = UMaterialInstanceDynamic::Create(X, this); Corpo->SetMaterial(0, MatCorpo); } else Faltando++;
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
	ParallelFor(TEXT("Dragao"), Lugar.Num(), 4096, [&](int32 i)
	{
		constexpr int32 FIO = dk::Fera::PRESOS + 2; const int32 D = Dono[i]; const Eixos& Q = E[D]; const FVector3f &P = Lugar[i], &N = Face[i]; V O = Q.ponto({ P.X, P.Y, P.Z });
		if (D >= FIO && D < FIO + 18) // o bigode é uma corda só: perto da emenda, cada gomo cede metade para o vizinho
		{
			const int32 g = (D - FIO) % 9; const double z = FMath::Clamp(P.Z / 0.34, 0.0, 1.0), w = (z < 0.5 ? FMath::SmoothStep(0.0, 1.0, 1 - z) : FMath::SmoothStep(0.0, 1.0, z)) - 0.5; const int32 Viz = z < 0.5 ? -1 : 1;
			if (g + Viz >= 0 && g + Viz < 9 && w > 0) O.rumo(E[D + Viz].ponto({ P.X, P.Y, P.Z - Viz * 0.34 }), w);
		}
		Pontos[i] = DK::Lugar(O) - Meio; Faces[i] = DK::Dir(Q.dir({ N.X, N.Y, N.Z })).GetSafeNormal();
	});
	for (int32 i = 0, j = Lugar.Num(); i <= Aneis; i++)
	{
		const double S = i / double(Aneis) * dk::Fera::COMP, R = dk::Fera::grossura(S); const V A = F.espinha(S); V Fr = A - F.espinha(S + 0.05); Fr.normaliza(); V L = V(0, 1, 0).cruz(Fr); L.normaliza(); const V C = Fr.cruz(L);
		for (int32 k = 0; k <= Gomos; k++, j++) { const double W = (k / double(Gomos) * 2 - 1) * UE_DOUBLE_PI, Cs = std::cos(W), Sn = std::sin(W); const V N = L * Sn + C * Cs; Pontos[j] = DK::Lugar(Raiz.ponto(A + (L * Sn + C * (Cs > 0 ? Cs * 1.1 * (1 + 0.13 * std::pow(Cs, 6)) : Cs * (0.98 - 0.1 * Cs * Cs))) * R)) - Meio; /* mais alto que largo, com quilha nas costas e a barriga achatada */ Faces[j] = DK::Dir(Raiz.dir(N)).GetSafeNormal(); }
	}
	Corpo->SetWorldLocation(Meio); Corpo->UpdateMeshSection_LinearColor(0, Pontos, Faces, TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>());
	MatCorpo->SetScalarParameterValue("t", F.t); MatCorpo->SetScalarParameterValue("a", F.a); MatCorpo->SetScalarParameterValue("nasce", F.nasce); MatCorpo->SetVectorParameterValue("Cor", Cor);
}

void ADKCena::Mostrar(const dk::Cena* C, double Entre, const FDKOrbita* O)
{
	using dk::Espaco;
	const Espaco E = C ? C->espaco : Espaco::nenhum; const bool bTerra = E == Espaco::terra, bLua = C && E != Espaco::nenhum && C->astro.lua, bSol = C && E != Espaco::nenhum && C->astro.sol, bParte = bLua && C->astro.racha > 0, bFoi = bParte && C->astro.ex > 0, bFora = C && E != Espaco::nenhum, bPlaneta = bFora && C->planeta.ativo, bSaturno = bPlaneta && C->planeta.anel, bRacha = bPlaneta && !bSaturno && C->planeta.racha > 0, bMarte = bFora && C->marte.ativo;
	bool bVe[NPecas] = { E != Espaco::nenhum && !bMarte, bTerra, bTerra && (C->terra.ex > 0 || C->terra.racha > 0.05), bTerra && C->terra.ex <= 0.001, bTerra && (C->terra.ex > 0 || C->terra.entra + C->terra.sai + C->terra.vaza > 0.001), bTerra && C->terra.onda > 0 && C->terra.onda < 0.999, bLua && !bParte, bLua && C->astro.clarao, bSol, bSol, bSol && C->astro.desde > 0 && C->astro.apaga < 0.999, bParte, bParte && (bFoi || C->astro.racha > 0.05), bFoi, bSaturno, bSaturno && C->planeta.quebra < 1.24, bFora && C->galaxia.ativo };
	bVe[Massa] = C && C->massa.ativo && C->massa.r > 0.01; bVe[Marte] = bPlaneta && !bSaturno && !bRacha; bVe[MartePartido] = bRacha; bVe[CascalhoMarte] = bRacha && (C->planeta.ex > 0 || C->planeta.racha > 0.05); bVe[FogoMarte] = bRacha && C->planeta.ex > 0;
	bVe[Orbitas] = bFora && C->orbitas.ativo; bVe[CeuMarte] = bMarte; for (int32 i = 0; i < dk::Cena::MUNDOS; i++) bVe[Mundo + i] = bFora && C->mundos[i].ativo; if (ChaoMarte->IsVisible() != bMarte) ChaoMarte->SetVisibility(bMarte);
	const int32 V = C && C->qual == dk::Cena::meteoro ? SolRaff - Sol : 0; if (V) for (int32 i = Sol; i <= FogoLua; i++) { bVe[i + V] = bVe[i]; bVe[i] = false; } // o Raff usa as cópias dele
	if (O && !C && O->bVolta) // a Volta ao Mundo do Soberano: a Terra inteira, como nas cenas, sem nada quebrado
	{
		bVe[Estrelas] = bVe[Terra] = bVe[Halo] = true; SetActorLocation(O->Centro); Numero(Estrelas, "t", O->T); Numero(Estrelas, "brilho", 1); Numero(Estrelas, "puxa", 0); Numero(Terra, "t", O->T);
		for (const TCHAR* N : { TEXT("fogo"), TEXT("racha"), TEXT("ex"), TEXT("sai") }) Numero(Terra, N, 0); Numero(Terra, "giro", dk::Cena::GIRO_VOLTA); Numero(Halo, "racha", 0); Numero(Halo, "ex", 0);
		const FVector Para = (O->Olho - O->Centro).GetSafeNormal(1e-6, FVector(0, 1, 0)); Pecas[Halo]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromYZ(Para, FVector::UpVector).ToQuat(), O->Centro - Para * 800, FVector(dk::Cena::RT * 3)));
	}
	if (bVe[Orbita] = O && (!C || C->subida.ativo) && !O->bVolta; bVe[Orbita]) { SetActorLocation(O->Centro); Numero(Orbita, "t", O->T); Numero(Orbita, "carga", O->Carga); Numero(Orbita, "altura", O->Altura); Numero(Orbita, "noite", O->bNoite ? 1 : 0); Numero(Orbita, "furo", O->Furo); if (Mats[Orbita]) { Mats[Orbita]->SetVectorParameterValue("sol", FLinearColor(O->Sol.X, O->Sol.Z, O->Sol.Y)); Mats[Orbita]->SetVectorParameterValue("solDia", FLinearColor(O->Dia.X, O->Dia.Z, O->Dia.Y)); } } // a bola anda com a câmera: a Terra, o sol e as estrelas são só direções
	for (int32 i = 0; i < NPecas; i++) if (Pecas[i]->IsVisible() != bVe[i]) Pecas[i]->SetVisibility(bVe[i]);
	const bool bFera = C && C->fera.visivel; if (Corpo->IsVisible() != bFera) Corpo->SetVisibility(bFera);
	if (LuzSol->IsVisible() != bSol) LuzSol->SetVisibility(bSol);
	Meteoros(C, Entre); Destrocos(C, Entre);
	if (!C) return;
	if (bFera) Dragao(dk::Fera::entre(C->feraAntes, C->fera, Entre), C->qual == dk::Cena::dragao ? DK::Cor("#ff1e0a") : DK::Cor(C->a.cfg.corRaio));
	if (E != Espaco::nenhum)
	{
		SetActorLocation(DK::Lugar(C->centro)); const double Falta = (1 - Entre) / 60; // o espaço anda liso entre dois passos
		Numero(Estrelas, "t", bTerra ? C->terra.t : C->astro.t); Numero(Estrelas, "brilho", bTerra ? 1 - 0.95 * C->terra.golpe : C->astro.brilho); Numero(Estrelas, "puxa", bTerra ? 0 : C->astro.poco); if (Mats[Estrelas]) Mats[Estrelas]->SetVectorParameterValue("poco", FLinearColor(C->astro.paraOnde.x, C->astro.paraOnde.y, C->astro.paraOnde.z));
		if (bTerra)
		{
			const auto& T = C->terra; const double Ex = T.ex > 0 ? FMath::Max(T.ex - Falta, 0.002) : 0; // segundos desde a explosão
			for (int32 i : { Terra, Cascalho, FogoTerra }) { Numero(i, "t", T.t - Falta); Numero(i, "fogo", T.fogo); }
			for (int32 i : { Terra, Cascalho, Halo }) { Numero(i, "racha", T.racha); Numero(i, "ex", Ex); }
			for (int32 i : { Terra, Cascalho }) Numero(i, "giro", T.giro);
			{ // o ar em volta da Terra: a placa acompanha a câmera, senão de lado aparece cortado ao meio
				// de perto, a beira que se vê da bola fica maior do que a placa: no Tengai Shinsei, que é filmado assim, ela cresce junto
				dk::V Olho = C->cam.posAntes; Olho.rumo(C->cam.pos, Entre); const double Dist = FMath::Max((Olho - C->centro).tam(), dk::Cena::RT * 1.2), Abre = C->qual == dk::Cena::tengai ? FMath::Max(1.0, (Dist + 8) / FMath::Sqrt(Dist * Dist - dk::Cena::RT * dk::Cena::RT) / 1.09) : 1.0; const FVector Onde = DK::Lugar(C->centro), Para = (DK::Lugar(Olho) - Onde).GetSafeNormal(1e-6, FVector(0, 1, 0));
				Pecas[Halo]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromYZ(Para, FVector::UpVector).ToQuat(), Onde - Para * 800, FVector(dk::Cena::RT * 3 * Abre)));
			}
			Numero(FogoTerra, "ex", Ex); Numero(FogoTerra, "raioF", T.raioF); Numero(Anel, "onda", T.onda);
			Numero(FogoTerra, "entra", T.entra); Numero(FogoTerra, "sai", T.sai); Numero(FogoTerra, "vaza", T.vaza); Numero(Terra, "sai", T.sai); Numero(Terra, "inteira", C->qual == dk::Cena::aco ? 1 : 0); for (int32 i : { Terra, FogoTerra }) Numero(i, "golpe", T.golpe); Numero(FogoTerra, "ar", T.ar); Numero(FogoTerra, "nucleo", C->qual == dk::Cena::aco && T.ex > 0 ? dk::Cena::NUCLEO : 0); if (Mats[FogoTerra]) Mats[FogoTerra]->SetVectorParameterValue("eixo", FLinearColor(T.eixo.x, T.eixo.y, T.eixo.z)); // o ponto em brasa da entrada, o jorro da saída e a luz das rachaduras
		}
		Numero(Lua, "giro", C->astro.giro); if (bLua) { const double R = V ? dk::Cena::RLUA : dk::Cena::RL; Pecas[Lua]->SetRelativeScale3D(FVector(R)); Pecas[ClaraoLua]->SetRelativeScale3D(FVector(R * 4)); Pecas[ClaraoLua]->SetRelativeLocation(DK::Lugar({ 0, 0, -R })); }
		if (bSol)
		{
			const auto& A = C->astro; const double Desde = A.desde > 0 ? FMath::Max(A.desde - Falta, 0.002) : 0; // segundos desde que o raio bateu
			for (int32 i : { Sol + V, Coroa + V, JatoSol + V }) { Numero(i, "t", A.t - Falta); Numero(i, "desde", Desde); Numero(i, "apaga", A.apaga); }
			for (int32 i : { Sol + V, JatoSol + V }) if (Mats[i]) Mats[i]->SetVectorParameterValue("alvo", FLinearColor(A.alvo.x, A.alvo.y, A.alvo.z));
			if (V) for (int32 i : { SolRaff, CoroaRaff, JatoSolRaff }) { Numero(i, "verde", A.verde); Numero(i, "tam", A.tam); Numero(i, "bico", A.bico); Pecas[i]->SetRelativeScale3D(FVector((i == SolRaff ? 1 : i == CoroaRaff ? 3 : 4) * dk::Cena::RS * A.tam)); }
			const float Vivo = FMath::Square(1 - A.apaga); LuzSol->SetIntensity(10500.f * (0.05f + 0.95f * Vivo)); LuzSol->SetLightColor(FMath::Lerp(FLinearColor(1.f, 0.2f, 0.05f), FLinearColor(1.f, 0.6f, 0.26f), Vivo));
		}
		auto Vetor = [this](int32 i, FName Nome, const dk::V& P) { if (Mats[i]) Mats[i]->SetVectorParameterValue(Nome, FLinearColor(P.x, P.y, P.z)); };
		if (bPlaneta)
		{
			const dk::Cena::Planeta &Y = C->planeta, &X = C->planetaAntes.ativo && C->planetaAntes.anel == Y.anel && !C->cam.corte ? C->planetaAntes : Y; FTransform G; G.Blend(Encaixe(X.e), Encaixe(Y.e), Entre); const double R = FMath::Lerp(X.r, Y.r, Entre), Giro = FMath::Lerp(X.giro, Y.giro, Entre); const FVector Polo = G.GetRotation().GetUpVector(); // o que é y nas regras é o Z daqui: o polo
			if (bSaturno)
			{
				Pecas[Saturno]->SetWorldTransform(FTransform(G.GetRotation(), G.GetLocation(), FVector(R, R, R * 0.92))); Pecas[AnelSaturno]->SetWorldTransform(FTransform(G.GetRotation() * FQuat(FVector(1, 0, 0), UE_HALF_PI), G.GetLocation(), FVector(R * 2.35)));
				Numero(Saturno, "giro", Giro); Numero(AnelSaturno, "giro", Giro); Numero(AnelSaturno, "quebra", FMath::Lerp(X.quebra, Y.quebra, Entre));
			}
			else { Pecas[Marte]->SetWorldTransform(FTransform(G.GetRotation(), G.GetLocation(), FVector(R))); Numero(Marte, "giro", Giro); }
			for (int32 i : { Saturno, AnelSaturno, Marte }) if (bVe[i]) { Numero(i, "luzBola", Y.luz); Vetor(i, "bola", Y.bola); if (Mats[i]) Mats[i]->SetVectorParameterValue("eixo", FLinearColor(Polo.X, Polo.Z, Polo.Y)); }
			if (bRacha) // os pedaços: o meio do planeta é o meio da cena
			{
				const double Ex = Y.ex > 0 ? FMath::Max(FMath::Lerp(X.ex, Y.ex, Entre), 0.002) : 0;
				for (int32 i : { MartePartido, CascalhoMarte, FogoMarte }) { Numero(i, "t", C->astro.t - Falta); Numero(i, "ex", Ex); Numero(i, "fogo", Y.fogo); Numero(i, "verde", 1); }
				for (int32 i : { MartePartido, CascalhoMarte }) { Numero(i, "racha", FMath::Lerp(X.racha, Y.racha, Entre)); Numero(i, "suga", FMath::Lerp(X.suga, Y.suga, Entre)); Vetor(i, "poco", (C->massa.p - Y.e.o) * (1 / Y.r)); }
				if (Mats[MartePartido]) Mats[MartePartido]->SetVectorParameterValue("eixo", FLinearColor(Polo.X, Polo.Z, Polo.Y)); Numero(MartePartido, "roda", Giro); Numero(FogoMarte, "raioF", Y.raioF);
			}
		}
		for (int32 i = 0; i < dk::Cena::MUNDOS; i++) if (bVe[Mundo + i])
		{
			const auto &Y = C->mundos[i], &X = C->mundosAntes[i].ativo ? C->mundosAntes[i] : Y; dk::V P = X.p; P.rumo(Y.p, Entre); Pecas[Mundo + i]->SetWorldLocation(DK::Lugar(P)); Pecas[Mundo + i]->SetWorldScale3D(FVector(FMath::Max(0.01, FMath::Lerp(X.r, Y.r, Entre))));
			Numero(Mundo + i, "t", C->astro.t); Vetor(Mundo + i, "luz", C->centro - P); Vetor(Mundo + i, "bola", C->massa.p - P); // quem os ilumina é o sol, no meio da cena; e, de verde, a massa
		}
		if (bVe[Orbitas]) { Numero(Orbitas, "puxa", C->orbitas.puxa); Vetor(Orbitas, "poco", C->orbitas.poco); }
		if (bMarte)
		{
			Numero(CeuMarte, "t", C->astro.t); Numero(CeuMarte, "gira", C->marte.gira); Numero(CeuMarte, "vel", C->marte.vel); const dk::V Ela = C->massa.p - C->centro; Vetor(CeuMarte, "bola", Ela); ChaoMarte->SetWorldLocation(DK::Lugar(C->centro));
			if (MatChaoMarte) { MatChaoMarte->SetScalarParameterValue("t", C->astro.t); MatChaoMarte->SetScalarParameterValue("crava", C->marte.crava); MatChaoMarte->SetVectorParameterValue("bola", FLinearColor(Ela.x, Ela.y, Ela.z)); }
		}
		if (C->galaxia.ativo) { FTransform G = Encaixe(C->galaxia.e); G.SetScale3D(FVector(dk::Cena::GALAXIA)); Pecas[Galaxia]->SetWorldTransform(G); Numero(Galaxia, "t", C->galaxia.t - Falta); Numero(Galaxia, "onda", C->galaxia.onda); Numero(Galaxia, "puxa", C->galaxia.puxa); }
		if (bParte)
		{
			const auto& A = C->astro; const double Ex = bFoi ? FMath::Max(A.ex - Falta, 0.002) : 0;
			for (int32 i : { LuaPartida + V, CascalhoLua + V, FogoLua + V }) { Numero(i, "t", A.t - Falta); Numero(i, "fogo", A.fogo); Numero(i, "ex", Ex); Numero(i, "verde", A.verde); }
			for (int32 i : { LuaPartida + V, CascalhoLua + V }) { Numero(i, "racha", A.racha); Numero(i, "giro", A.giro); }
			Numero(FogoLua + V, "raioF", A.raioF); Numero(LuaPartida + V, "raios", A.raios);
			if (V) for (int32 i : { LuaPartidaRaff, CascalhoLuaRaff }) { Numero(i, "suga", A.suga); Vetor(i, "poco", (C->massa.p - C->centro) * (1 / dk::Cena::RLUA)); } // os pedaços caindo na massa
		}
	}
	if (bVe[Massa]) // no espaço ou em cima da ilha. A placa só diz onde calcular: fica sempre de frente para a câmera
	{
		const auto &Y = C->massa, &X = C->massaAntes.ativo ? C->massaAntes : Y; dk::V P = X.p, Olho = C->cam.posAntes; P.rumo(Y.p, Entre); Olho.rumo(C->cam.pos, Entre); const double R = FMath::Lerp(X.r, Y.r, Entre); const FVector Onde = DK::Lugar(P), Para = (DK::Lugar(Olho) - Onde).GetSafeNormal(1e-6, FVector(0, 1, 0));
		Pecas[Massa]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromYZ(Para, FVector::UpVector).ToQuat(), Onde, FVector(R * 5))); Numero(Massa, "t", C->astro.t - (1 - Entre) / 60); Numero(Massa, "raio", R); Numero(Massa, "forca", Y.forca);
		if (Efeitos)
		{
			const FVector3f Verde(0.35f, 1.f, 0.3f); if (E == Espaco::nenhum) Efeitos->Luz(FVector3f(Onde / 100), Verde, static_cast<float>(3.0 * R * R), static_cast<float>(R * 6)); // na Terra ela é o sol da ilha
			else for (const dk::Lutador* Q : { &C->a, &C->v }) if (C->visivel[Q->lado]) { const FVector Ele = DK::Lugar(Q->pos) + FVector(0, 0, 110); Efeitos->Luz(FVector3f((Ele + (Onde - Ele).GetSafeNormal() * 420) / 100), Verde, 26.f * FMath::Max(0.45f, static_cast<float>(Y.forca)), 12.f); } // o contorno dos dois aceso por ela
		}
	}
	if (!Efeitos) return;
	const FLinearColor Cor = DK::Cor(C->a.cfg.corRaio); float Sorteio = 0.2f;
	for (const auto* R : { &C->rv, &C->rv2 }) { if (R->ativo) Efeitos->Raio(FVector3f(DK::Dir(R->orig)), FVector3f(DK::Dir(R->dir)), R->comp, R->larg, R->t, Cor, Sorteio, -1.f, C->final && C->qual == dk::Cena::aco); Sorteio += 0.5f; } // o do Dedos é a mesma coluna cheia que sai dos olhos dele no chão
	if (C->esfera.ativo) { const dk::Cena::Globo &X = C->esferaAntes.ativo ? C->esferaAntes : C->esfera, &Y = C->esfera; dk::V P = X.p; P.rumo(Y.p, Entre); Efeitos->Esfera(FVector3f(DK::Dir(P)), FMath::Lerp(X.r, Y.r, Entre), Cor); }
}

namespace
{
	/** malha de rocha para o material M_Pedra_Quebrada (Ferramentas/materiais/pedra_quebrada.hlsl diz o que vai em cada U) */
	struct FRocha
	{
		TArray<FVector> P, F; TArray<FVector2D> U0, U1, U2; TArray<FLinearColor> K; TArray<int32> T;
		void Ponto(const FVector& Onde, const FVector& N, const FVector& Foto, double Ardor, double Queima) { P.Add(Onde); F.Add(N); U0.Add(FVector2D(Foto.X, Foto.Z)); U1.Add(FVector2D(Foto.Y, N.X)); U2.Add(FVector2D(N.Z, N.Y)); K.Add(FLinearColor(1.f, Ardor, Queima, 1.f)); }
		void Face(int32 A, int32 B, int32 C, const FVector& Fora) { const bool bVira = FVector::DotProduct(FVector::CrossProduct(P[B] - P[A], P[C] - P[A]), Fora) > 0; T.Append({ A, bVira ? C : B, bVira ? B : C }); }
		/** bola de raio 1 m com o relevo de Alto(direção); Foto = metros de foto da rocha em cada raio */
		void Fazer(int32 N, double Foto, TFunctionRef<double(const FVector&)> Alto, TFunctionRef<double(const FVector&)> Ardor)
		{
			for (int32 l = 0; l < 6; l++)
			{
				const FVector Z = l < 2 ? FVector(l ? -1 : 1, 0, 0) : l < 4 ? FVector(0, l == 3 ? -1 : 1, 0) : FVector(0, 0, l == 5 ? -1 : 1), X = FVector(Z.Y, Z.Z, Z.X), Y = FVector::CrossProduct(Z, X); const int32 Base = P.Num();
				for (int32 j = 0; j <= N; j++) for (int32 i = 0; i <= N; i++)
				{
					const FVector D = (Z + X * FMath::Tan((i * 2.0 / N - 1) * UE_PI / 4) + Y * FMath::Tan((j * 2.0 / N - 1) * UE_PI / 4)).GetSafeNormal(); FVector A, B; D.FindBestAxisVectors(A, B); constexpr double E = 0.012;
					const FVector DA = (D + A * E).GetSafeNormal(), DB = (D + B * E).GetSafeNormal(), O = D * Alto(D), OA = DA * Alto(DA) - O, OB = DB * Alto(DB) - O; FVector Vira = FVector::CrossProduct(OA, OB).GetSafeNormal(); if (FVector::DotProduct(Vira, D) < 0) Vira = -Vira;
					Ponto(O * 100, Vira, O * Foto, Ardor(D), 0.42 + 0.3 * FMath::Clamp(FMath::PerlinNoise3D(D * 2.0 + FVector(5.0)) * 1.4, -1.0, 1.0));
				}
				for (int32 j = 0; j < N; j++) for (int32 i = 0; i < N; i++) { const int32 A = Base + j * (N + 1) + i, B = A + 1, C = A + N + 1, D = C + 1; Face(A, B, C, P[A]); Face(B, D, C, P[B]); }
			}
		}
		void Por(UProceduralMeshComponent* C, UMaterialInterface* M) const { C->CreateMeshSection_LinearColor(0, P, T, F, U0, U1, U2, TArray<FVector2D>(), K, TArray<FProcMeshTangent>(), false); if (M) C->SetMaterial(0, M); }
	};
	/** a casca do meteoro partida em placas: células do FastNoise Lite (Terceiros), com as beiras entortadas para não saírem retas. Tudo por direção, na bola de raio 1 */
	struct FPlacas
	{
		FastNoiseLite Grande{ 41 }, Miuda{ 97 }, Torce{ 7 }, Onde{ 3 };
		FPlacas()
		{
			for (FastNoiseLite* N : { &Grande, &Miuda }) { N->SetNoiseType(FastNoiseLite::NoiseType_Cellular); N->SetCellularDistanceFunction(FastNoiseLite::CellularDistanceFunction_Euclidean); N->SetCellularReturnType(FastNoiseLite::CellularReturnType_Distance2Sub); }
			Grande.SetFrequency(2.6f); Miuda.SetFrequency(6.f); Torce.SetFrequency(4.f); Torce.SetDomainWarpAmp(0.07f); Onde.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2); Onde.SetFrequency(1.3f);
		}
		/** distância até a beira da placa mais perto, em raios. O ruído dá a diferença até os dois miolos vizinhos; dividida pelo quanto ela cresce ali, vira distância e a racha fica da mesma largura em toda parte */
		double Beira(const FastNoiseLite& N, const FVector& D) const
		{
			auto Em = [&](FVector X) -> double { Torce.DomainWarp(X.X, X.Y, X.Z); return N.GetNoise(X.X, X.Y, X.Z) + 1.0; };
			constexpr double E = 0.002; FVector A, B; D.FindBestAxisVectors(A, B); const double F = Em(D); return F * E / FMath::Max(FMath::Sqrt(FMath::Square(Em(D + A * E) - F) + FMath::Square(Em(D + B * E) - F)), E * 0.6);
		}
		double Racha(const FVector& D) const { return 1 - FMath::SmoothStep(0.007, 0.036, Beira(Grande, D)); } // mais fina que isto, some entre um ponto e outro da malha
		/** as trincas finas dentro das placas, só em alguns lugares */
		double Trinca(const FVector& D) const { const double K = FMath::SmoothStep(-0.1, 0.35, static_cast<double>(Onde.GetNoise(D.X, D.Y, D.Z))); return K > 0 ? K * (1 - FMath::SmoothStep(0.004, 0.026, Beira(Miuda, D))) : 0; }
	};
	UMaterialInstanceDynamic* Pintura(UMaterialInterface* M, UObject* Dono) { if (!M) return nullptr; UMaterialInstanceDynamic* X = UMaterialInstanceDynamic::Create(M, Dono); X->SetVectorParameterValue("Origem", FLinearColor(0, 0, 0, 0)); X->SetVectorParameterValue("Cor", DK::Cor("#ff2a08")); return X; }
}

void ADKCena::FazerMeteoros()
{
	constexpr int32 N = 96; FRandomStream Sorte(41); struct FCova { FVector D; double R, F; }; TArray<FCova> Covas;
	for (int32 i = 0; i < 34; i++) { const double R = 0.09 + 0.3 * FMath::Pow(Sorte.FRand(), 2.2f); Covas.Add({ FVector(Sorte.GetUnitVector()), R, R * 0.17 }); }
	auto Ruido = [](const FVector& X, int32 Oitavas) { double S = 0, A = 1, F = 1; for (int32 i = 0; i < Oitavas; i++, A *= 0.5, F *= 2.07) S += A * FMath::PerlinNoise3D(X * F + FVector(7.3 * i + 3.1, 1.7 * i, 4.9 * i)); return S; };
	const FPlacas Placas;
	auto Liso = [](const FVector& D) { return FMath::SmoothStep(-0.95, -0.6, D.Z); }; // 0 embaixo, onde o rival põe as mãos
	auto Alto = [&](const FVector& D)
	{
		double H = 0.085 * Ruido(D * 1.5, 4) + 0.05 * (0.5 - FMath::Abs(Ruido(D * 3.4 + FVector(19.0), 3))) + 0.02 * Ruido(D * 13.0, 3);
		for (const FCova& Q : Covas) { const double X = FVector::Dist(D, Q.D) / Q.R; if (X < 1.35) H += X < 1 ? Q.F * (X * X * 1.25 - 1) : Q.F * 0.25 * FMath::Square((1.35 - X) / 0.35); } // cratera com a beira erguida
		H -= 0.018 * Placas.Racha(D); // a racha afunda entre as placas
		return 1.0 + H * FMath::Lerp(0.015, 1.0, Liso(D));
	};
	FRocha Q; Q.Fazer(96, 55.0, Alto, [&](const FVector& D) { const double Racha = FMath::Max(Placas.Racha(D), 0.5 * Placas.Trinca(D)); return FMath::Clamp(Racha * (0.55 + 0.45 * (1 - Liso(D))) + 0.2 * (1 - Liso(D)), 0.0, 1.0); });
	UMaterialInterface* M = DK::Material(TEXT("M_Pedra_Quebrada")); Faltando += !M; for (UProceduralMeshComponent* C : Rochas) Q.Por(C, Pintura(M, this));

	// os estilhaços: uma bola cortada por planos tortos, que dá pedra lascada, com faces e quinas de tamanhos diferentes
	MatCacos = Pintura(M, this); FRocha Formas[4]; for (int32 f = 0; f < 4; f++)
	{
		TArray<FVector4> Planos; for (int32 i = 0; i < 15; i++) { const FVector N(Sorte.GetUnitVector()); Planos.Add(FVector4(N, Sorte.FRandRange(0.5f, 1.f))); } const FVector Estica(1.0, Sorte.FRandRange(0.55f, 0.85f), Sorte.FRandRange(0.45f, 0.8f)), Onde(f * 9.7, 3.0, 1.0);
		auto Lasca = [&](const FVector& D) { double R = 1.25; for (const FVector4& X : Planos) if (const double C = FVector::DotProduct(D, FVector(X)); C > 0.05) R = FMath::Min(R, X.W / C); return (R + 0.05 * Ruido(D * 3.0 + Onde, 3)) / FMath::Sqrt(FMath::Square(D.X / Estica.X) + FMath::Square(D.Y / Estica.Y) + FMath::Square(D.Z / Estica.Z)); };
		Formas[f].Fazer(18, 6.0, Lasca, [&](const FVector& D) { return FMath::Clamp(0.75 - 5.0 * FMath::Abs(Ruido(D * 1.7 + Onde, 2)), 0.0, 1.0); });
	}
	for (int32 i = 0; i < Cacos.Num(); i++) Formas[i % 4].Por(Cacos[i], MatCacos);
}

namespace
{
	/** altura do chão da cratera, em metros, com o relevo; no meio fica plano, porque é onde os lutadores ficam */
	double Relevo(double X, double Y)
	{
		const double R = FMath::Sqrt(X * X + Y * Y), A = FMath::Atan2(Y, X), K = FMath::SmoothStep(17.0, 70.0, R); auto N = [](double U, double V, double W) -> double { return FMath::PerlinNoise3D(FVector(U, V, W)); };
		const double Grosso = N(X * 0.013 + 3.1, Y * 0.013, 0.5) * 16 + N(X * 0.041, Y * 0.041 + 7.7, 1.5) * 7 + N(X * 0.13, Y * 0.13, 2.5) * 2.6, Raiz = (0.5 - FMath::Abs(N(FMath::Cos(A) * 7, FMath::Sin(A) * 7, R * 0.004))) * 14 * FMath::SmoothStep(60.0, 200.0, R); // sulcos que saem do meio, do que foi cuspido para fora
		return dk::Cena::alturaCratera(R) + (Grosso + Raiz) * K + N(X * 0.4, Y * 0.4, 3.5) * 0.12 * (1 - K);
	}
}
void ADKCena::FazerCratera()
{
	constexpr int32 Aros = 170, Gomo = 240; FRocha Q; Q.P.Reserve((Aros + 1) * (Gomo + 1));
	for (int32 i = 0; i <= Aros; i++) for (int32 k = 0; k <= Gomo; k++)
	{
		const double R = 870 * FMath::Square(double(i) / Aros), G = (k % Gomo) * UE_DOUBLE_TWO_PI / Gomo, X = R * FMath::Cos(G), Y = R * FMath::Sin(G), E = 0.3 + R * 0.006, H = Relevo(X, Y); const FVector N = FVector(H - Relevo(X + E, Y), H - Relevo(X, Y + E), E).GetSafeNormal();
		const double Racha = 1 - FMath::SmoothStep(0.0, 0.06, FMath::Abs(FMath::PerlinNoise3D(FVector(X * 0.045, Y * 0.045, 9.5)) + 0.35 * FMath::PerlinNoise3D(FVector(X * 0.13, Y * 0.13, 4.5)))), Quente = Racha * FMath::SmoothStep(3.0, 14.0, R) * (1 - FMath::SmoothStep(90.0, 250.0, R));
		Q.Ponto(FVector(X, Y, H) * 100, N, FVector(X, Y, H) * 0.35, Quente, 0.55 - 0.3 * FMath::SmoothStep(120.0, 400.0, R));
	}
	for (int32 i = 0; i < Aros; i++) for (int32 k = 0; k < Gomo; k++) { const int32 A = i * (Gomo + 1) + k, B = A + 1, C = A + Gomo + 1, D = C + 1; Q.Face(A, B, C, FVector::UpVector); Q.Face(B, D, C, FVector::UpVector); }
	Q.Por(Cratera, Pintura(DK::Material(TEXT("M_Pedra_Quebrada")), this));
}

/** dunas, pedras e mesas de Marte. No meio é plano, porque é onde o Raff crava as mãos, e longe o chão cai: o planeta é pequeno */
void ADKCena::FazerMarte()
{
	auto N = [](double U, double V, double W) -> double { return FMath::PerlinNoise3D(FVector(U, V, W)); };
	FRandomStream Sorte(17); struct FCova { double X, Y, R; }; TArray<FCova> Covas; for (int32 i = 0; i < 16; i++) { const double A = Sorte.FRandRange(0.f, UE_TWO_PI), D = Sorte.FRandRange(38.f, 300.f), R = Sorte.FRandRange(6.f, 14.f) + D * 0.08; if (D > R * 1.6 + 14) Covas.Add({ FMath::Cos(A) * D, FMath::Sin(A) * D, R }); }
	auto Alto = [&](double X, double Y)
	{
		const double R = FMath::Sqrt(X * X + Y * Y), K = FMath::SmoothStep(5.0, 40.0, R); double H = N(X * 0.017 + 9.3, Y * 0.017, 0.5) * 9 + (0.5 - FMath::Abs(N(X * 0.045 + Y * 0.012, Y * 0.02, 2.5))) * 3.4 + N(X * 0.16, Y * 0.16, 4.5) * 0.9;
		H += 62 * FMath::SmoothStep(0.14, 0.24, N(X * 0.0065 + 2.7, Y * 0.0065 + 5.1, 7.5)) * FMath::SmoothStep(170.0, 330.0, R); // as mesas no horizonte
		for (const FCova& Q : Covas) { const double D = FMath::Sqrt(FMath::Square(X - Q.X) + FMath::Square(Y - Q.Y)) / Q.R; if (D < 1.4) H += D < 1 ? Q.R * 0.26 * (D * D * 1.3 - 1) : Q.R * 0.08 * FMath::Square((1.4 - D) / 0.4); }
		return H * K + N(X * 0.9, Y * 0.9, 6.5) * 0.09 * FMath::SmoothStep(0.8, 5.0, R) - R * R / 7000;
	};
	constexpr int32 Aros = 180, Gomo = 260; FRocha Q; Q.P.Reserve((Aros + 1) * (Gomo + 1));
	for (int32 i = 0; i <= Aros; i++) for (int32 k = 0; k <= Gomo; k++)
	{
		const double R = 840 * FMath::Pow(double(i) / Aros, 2.2), G = (k % Gomo) * UE_DOUBLE_TWO_PI / Gomo, X = R * FMath::Cos(G), Y = R * FMath::Sin(G), E = 0.15 + R * 0.006, H = Alto(X, Y); Q.Ponto(FVector(X, Y, H) * 100, FVector(H - Alto(X + E, Y), H - Alto(X, Y + E), E).GetSafeNormal(), FVector::ZeroVector, 0, 0);
	}
	for (int32 i = 0; i < Aros; i++) for (int32 k = 0; k < Gomo; k++) { const int32 A = i * (Gomo + 1) + k, B = A + 1, C = A + Gomo + 1, D = C + 1; Q.Face(A, B, C, FVector::UpVector); Q.Face(B, D, C, FVector::UpVector); }
	if (UMaterialInterface* M = DK::Material(TEXT("M_Marte_Chao"))) MatChaoMarte = UMaterialInstanceDynamic::Create(M, this); else Faltando++; Q.Por(ChaoMarte, MatChaoMarte);
}

void ADKCena::Destrocos(const dk::Cena* C, double Entre)
{
	const bool bBuraco = C && C->cratera.ativa, bVe = C && C->cacos.ativo; if (Cratera->IsVisible() != bBuraco) Cratera->SetVisibility(bBuraco); if (bBuraco) Cratera->SetWorldLocation(DK::Lugar(C->cratera.p));
	for (UProceduralMeshComponent* X : Cacos) if (X->IsVisible() != bVe) X->SetVisibility(bVe); if (!bVe) return;
	const auto& Y = C->cacos; const double T = FMath::Max(0.0, Y.t - (1 - Entre) / 60); const FVector Meio = DK::Lugar(Y.p), Lado = DK::Dir(Y.n); if (MatCacos) MatCacos->SetScalarParameterValue("Esfria", FMath::Exp(-T * (Y.noEspaco ? 0.12 : 0.06)));
	for (int32 i = 0; i < Cacos.Num(); i++) // cada um tem o caminho sorteado pelo número dele: basta o tempo para saber onde está
	{
		FRandomStream S(977 * i + 13); const double Q = FMath::Pow(S.FRand(), 2.4f); const FRotator Giro(S.FRandRange(0.f, 360.f), S.FRandRange(0.f, 360.f), S.FRandRange(0.f, 360.f)); const FVector Eixo(S.GetUnitVector()); const double Roda = S.FRandRange(0.5f, 2.6f) / (1 + Q * 2); FVector P; double R, Hora = T;
		if (Y.noEspaco) { R = 0.25 + 2 * Q; const FVector D = (Lado + FVector(S.GetUnitVector()) * 0.95).GetSafeNormal(); P = Meio + D * (R + T * S.FRandRange(6.f, 28.f) / (1 + Q)) * 100; }
		else
		{
			R = 1 + 12 * Q; const double G = S.FRandRange(0.f, UE_TWO_PI), Longe = 27 + R * 1.7 + 190 * FMath::Pow(S.FRand(), 1.3f), Voo = S.FRandRange(1.9f, 4.2f), Alto = S.FRandRange(35.f, 120.f), U = FMath::Min(T / Voo, 1.0), X = FMath::Cos(G) * Longe, Z = FMath::Sin(G) * Longe; Hora = FMath::Min(T, Voo);
			P = Meio + FVector(X * U, Z * U, (Relevo(X, Z) + R * 0.2) * U + 4 * Alto * U * (1 - U)) * 100;
		}
		Cacos[i]->SetWorldLocationAndRotation(P, FQuat(Eixo, Roda * Hora) * Giro.Quaternion()); Cacos[i]->SetWorldScale3D(FVector(R));
		if (Visao && !Y.noEspaco) { SomeCaco.SetNumZeroed(Cacos.Num()); if (const bool b = !Visao->Some(SomeCaco[i], Visao->TampaSolto(P / 100, R, P.Z / 100 + R)); Cacos[i]->IsVisible() != b) Cacos[i]->SetVisibility(b); }
	}
}

void ADKCena::Meteoros(const dk::Cena* C, double Entre)
{
	const double Hora = C ? C->mostrador(Entre) : 0, Passou = FMath::Clamp(Hora - HoraVista, 0.0, 0.05); HoraVista = Hora; // parado na pausa: não solta chama
	for (int32 i = 0; i < 2; i++)
	{
		UProceduralMeshComponent* Q = Rochas[i]; const bool bVe = C && C->meteoros[i].ativo; if (Q->IsVisible() != bVe) Q->SetVisibility(bVe); if (!bVe) continue;
		const auto &X = C->meteorosAntes[i].ativo ? C->meteorosAntes[i] : C->meteoros[i], &Y = C->meteoros[i]; dk::V L = X.p; L.rumo(Y.p, Entre); const double R = FMath::Lerp(X.r, Y.r, Entre);
		Q->SetWorldLocationAndRotation(DK::Lugar(L), FRotator(0, FMath::RadiansToDegrees(FMath::Lerp(X.giro, Y.giro, Entre)), 0)); Q->SetWorldScale3D(FVector(R)); if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(Q->GetMaterial(0))) M->SetScalarParameterValue("Esfria", Y.calor);
		const bool bLonge = C->espaco != dk::Espaco::nenhum; if (!Efeitos || (R < 30 && !bLonge)) continue;
		// fogo negro em toda a beirada que a câmera vê, puxado para trás da queda
		const FVector3f P(DK::Dir(L)), D = (FVector3f(DK::Dir(C->cam.pos)) - P).GetSafeNormal(1e-6f, FVector3f(1, 0, 0)), Vai = FVector3f(DK::Dir(Y.p - X.p)) * 60.f; FVector3f A, B; D.FindBestAxisVectors(A, B);
		const double Quantas = (bLonge ? 60.0 : 45.0) * Passou; for (int32 n = FMath::FloorToInt32(Quantas) + (FMath::FRand() < FMath::Frac(Quantas)); n > 0; n--)
		{
			const float G = FMath::FRandRange(0.f, UE_TWO_PI); const FVector3f F = A * FMath::Cos(G) + B * FMath::Sin(G), Vel = F * FMath::FRandRange(3.f, 9.f) + FVector3f(0, 0, FMath::FRandRange(5.f, 12.f)) - Vai.GetClampedToMaxSize(60.f) * 0.25f;
			Efeitos->Negra(P + F * R * 0.93f + D * R * 0.12f + Vai * 0.02f, Vel, R * FMath::FRandRange(0.16f, 0.36f), FMath::FRandRange(0.7f, 1.3f), 1.2f);
		}
	}
}

void ADKCena::Aquecer(const FVector& Olho, const FVector& Frente)
{
	SetActorLocation(Olho + Frente * 3000.f); for (UStaticMeshComponent* C : Pecas) C->SetVisibility(true);
	dk::Fera F; F.pos = DK::DeLugar(Olho + Frente * 3000.f); Dragao(F, FLinearColor::White); Corpo->SetVisibility(true);
}
