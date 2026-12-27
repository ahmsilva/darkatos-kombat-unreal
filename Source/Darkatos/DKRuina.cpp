#include "DKRuina.h"
#include "DKArena.h"
#include "DKPonte.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

// Por que não Chaos: a fratura pede autoria no editor, a queda sai diferente a cada vez e as regras não usam colisão. Aqui cada placa tem hora certa, a mesma da câmera e do som, e não custa processador

namespace
{
	constexpr float QueimaTudo = 400.f, RLava = 190.f; // metros: passam da ilha inteira, de qualquer ponto dela
	constexpr double RDisco = 15.5, Comp = 72, Larg = 25, Antes = 12; // metros: a roda de placas e a faixa, que começa Antes metros atrás da ponta da vala
	float Sv(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3 - 2 * T); }

	struct FMalha
	{
		TArray<FVector> P, N; TArray<FVector2D> U0, U1, U2, U3; TArray<int32> T;
		int32 Ponto(const FVector& Onde, const FVector& Face, const FVector2D& A, const FVector2D& B, const FVector2D& C = FVector2D::ZeroVector, const FVector2D& D = FVector2D::ZeroVector) { P.Add(Onde * 100); N.Add(Face); U0.Add(A); U1.Add(B); U2.Add(C); U3.Add(D); return P.Num() - 1; }
		void Vai(UProceduralMeshComponent* C, int32 Parte) const { C->CreateMeshSection_LinearColor(Parte, P, T, N, U0, U1, U2, U3, TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false); }
	};

	/** a parede do buraco sem forma: cada ponto só diz quem é, e M_Poco o leva ao lugar. As posições daqui servem para o Unreal saber até onde ela pode ir */
	void FazerPoco(UProceduralMeshComponent* C)
	{
		struct FColuna { double U, Ang; }; TArray<FColuna> Voltas; constexpr int32 Ponta = 80, Reta = 110;
		for (int32 i = 0; i <= Ponta; i++) Voltas.Add({ 0, UE_HALF_PI + UE_PI * i / Ponta });
		for (int32 i = 1; i <= Reta; i++) Voltas.Add({ i / double(Reta), UE_PI * 1.5 });
		for (int32 i = 1; i <= Ponta; i++) Voltas.Add({ 1, UE_PI * 1.5 + UE_PI * i / Ponta });
		for (int32 i = 1; i <= Reta; i++) Voltas.Add({ 1 - i / double(Reta), UE_PI * 2.5 });
		TArray<double> Aneis; for (int32 i = 0; i < 8; i++) Aneis.Add(0.2 * i / 8); for (int32 i = 0; i < 40; i++) Aneis.Add(0.2 + 0.6 * i / 40); for (int32 i = 0; i <= 10; i++) Aneis.Add(0.8 + 0.2 * i / 10);
		FMalha M; const int32 NV = Voltas.Num();
		for (const double S : Aneis) for (const FColuna& V : Voltas)
		{
			const double Co = FMath::Cos(V.Ang), Si = FMath::Sin(V.Ang), R = 4 + 20 * S; M.Ponto(FVector((V.U - 0.5) * 60 + Co * R, Si * R, S < 0.5 ? -24 : 0), FVector::UpVector, FVector2D(S, V.U), FVector2D(Co, Si));
		}
		for (int32 i = 0; i + 1 < Aneis.Num(); i++) for (int32 k = 0; k + 1 < NV; k++) { const int32 A = i * NV + k, B = A + NV; M.T.Append({ A, A + 1, B, A + 1, B + 1, B }); }
		M.Vai(C, 0);
	}

	/** chão cortado em pedaços de Voronoi; cada um leva no desenho a distância até o próprio meio e dois sorteios, e M_Placa o move inteiro. Meia: metade do tamanho; bRoda: só o que cabe no círculo */
	void FazerPlacas(UProceduralMeshComponent* C, FVector2D Meia, double Celula, bool bRoda, int32 Semente)
	{
		FRandomStream Sorte(Semente); const int32 NX = FMath::CeilToInt32(Meia.X * 2 / Celula), NY = FMath::CeilToInt32(Meia.Y * 2 / Celula); TArray<FVector2D> Meios;
		for (int32 y = -2; y < NY + 2; y++) for (int32 x = -2; x < NX + 2; x++) Meios.Add(FVector2D((x + 0.5 + Sorte.FRandRange(-0.42f, 0.42f)) * Celula - Meia.X, (y + 0.5 + Sorte.FRandRange(-0.42f, 0.42f)) * Celula - Meia.Y));
		FMalha Topo, Lado; const int32 Fila = NX + 4;
		for (int32 y = 0; y < NY; y++) for (int32 x = 0; x < NX; x++)
		{
			const int32 Eu = (y + 2) * Fila + x + 2; const FVector2D O = Meios[Eu]; if (bRoda && O.Size() > Meia.X) continue;
			TArray<FVector2D> F = { O + FVector2D(-1, -1) * Celula * 2, O + FVector2D(1, -1) * Celula * 2, O + FVector2D(1, 1) * Celula * 2, O + FVector2D(-1, 1) * Celula * 2 };
			for (int32 b = -2; b <= 2; b++) for (int32 a = -2; a <= 2; a++) if (a || b) // corta no meio do caminho até cada vizinho
			{
				const FVector2D Q = Meios[Eu + b * Fila + a], D = Q - O; const double Lim = FVector2D::DotProduct((Q + O) * 0.5, D); TArray<FVector2D> G;
				for (int32 i = 0; i < F.Num(); i++)
				{
					const FVector2D &P = F[i], &R = F[(i + 1) % F.Num()]; const double S = FVector2D::DotProduct(P, D) - Lim, T = FVector2D::DotProduct(R, D) - Lim;
					if (S <= 0) G.Add(P); if ((S < 0 && T > 0) || (S > 0 && T < 0)) G.Add(P + (R - P) * (S / (S - T)));
				}
				F = MoveTemp(G);
			}
			if (F.Num() < 3) continue;
			TArray<FVector2D> Beira; // a borda quebrada: o tremido só depende do lugar, então o vizinho treme igual e a fresta fica fina
			for (int32 i = 0; i < F.Num(); i++)
			{
				const FVector2D P = F[i], R = F[(i + 1) % F.Num()]; const int32 N = FMath::Max(1, FMath::RoundToInt32((R - P).Size() / 0.3));
				for (int32 k = 0; k < N; k++) { const FVector2D V = P + (R - P) * (double(k) / N); Beira.Add(V + FVector2D(FMath::PerlinNoise2D(V * 1.7 + 11.3), FMath::PerlinNoise2D(V * 1.7 + 57.9)) * 0.22 - O); }
			}
			const double A = Sorte.FRand(), B = Sorte.FRand(), Grossa = 0.5 + 0.6 * Sorte.FRand(), Tam = Beira[0].Size(); const int32 N = Beira.Num(); const FVector2D U3(B, Tam);
			auto Poe = [&](FMalha& M, const FVector2D& V, double Z, const FVector& Face) { return M.Ponto(FVector(O + V, Z), Face, V, V, FVector2D(Z, A), U3); };
			const int32 Centro = Poe(Topo, FVector2D::ZeroVector, 0, FVector::UpVector), T0 = Topo.P.Num(); for (const FVector2D& V : Beira) Poe(Topo, V * (1 - 0.02 / FMath::Max(V.Size(), 0.1)), 0, FVector::UpVector);
			for (int32 i = 0; i < N; i++) Topo.T.Append({ Centro, T0 + (i + 1) % N, T0 + i });
			const int32 L0 = Lado.P.Num(); constexpr int32 Alturas = 4; const double Encolhe[Alturas] = { 1, 0.97, 0.88, 0.62 }, Desce[Alturas] = { 0, 0.3, 0.7, 1 };
			for (int32 h = 0; h < Alturas; h++) for (int32 i = 0; i < N; i++)
			{
				const FVector2D V = Beira[i], G = (Beira[(i + 1) % N] - Beira[(i + N - 1) % N]).GetSafeNormal(); const double Torto = h ? FMath::PerlinNoise3D(FVector(V * 1.9, h * 1.3 + A * 40)) * 0.16 : 0;
				Poe(Lado, V * (Encolhe[h] + Torto) * (1 - 0.02 / FMath::Max(V.Size(), 0.1)), -Desce[h] * Grossa * (1 + Torto), FVector(G.Y, -G.X, -0.15 - 0.5 * Desce[h]).GetSafeNormal());
			}
			for (int32 h = 0; h + 1 < Alturas; h++) for (int32 i = 0; i < N; i++) { const int32 P = L0 + h * N + i, Q = L0 + h * N + (i + 1) % N; Lado.T.Append({ P, Q, P + N, Q, Q + N, P + N }); }
			const int32 Fim = Poe(Lado, FVector2D::ZeroVector, -Grossa * 1.1, FVector::DownVector), B0 = L0 + (Alturas - 1) * N; for (int32 i = 0; i < N; i++) Lado.T.Append({ Fim, B0 + i, B0 + (i + 1) % N });
		}
		Topo.Vai(C, 0); Lado.Vai(C, 1);
	}
}

ADKRuina::ADKRuina()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	auto Malha = [this](const TCHAR* Nome, bool bMarcas) { UProceduralMeshComponent* C = CreateDefaultSubobject<UProceduralMeshComponent>(Nome); C->SetupAttachment(RootComponent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetReceivesDecals(bMarcas); C->bAffectDistanceFieldLighting = false; C->SetVisibility(false); return C; };
	Poco = Malha(TEXT("Poco"), false); Placas[0] = Malha(TEXT("Roda"), true); Placas[1] = Malha(TEXT("Faixa"), true); for (UProceduralMeshComponent* C : { Placas[0].Get(), Placas[1].Get() }) C->SetBoundsScale(1.3f);
	Rachas = CreateDefaultSubobject<UDecalComponent>("Rachas"); Rachas->SetupAttachment(RootComponent); Rachas->DecalSize = FVector(100); Rachas->SetRelativeRotation(FRotator(-90, 0, 0)); Rachas->SetFadeScreenSize(0.f); Rachas->SortOrder = 1000; Rachas->SetVisibility(false); // por cima das queimaduras comuns da arena
	Lava = CreateDefaultSubobject<UDecalComponent>("Lava"); Lava->SetupAttachment(RootComponent); Lava->DecalSize = FVector(100); Lava->SetRelativeRotation(FRotator(-90, 0, 0)); Lava->SetFadeScreenSize(0.f); Lava->SortOrder = 999; Lava->SetVisibility(false);
	for (int32 i = 0; i < 3; i++) // uma no fundo, uma no meio e uma na boca; na vala, ao longo dela
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i)); L->SetupAttachment(RootComponent); L->SetMobility(EComponentMobility::Movable); L->SetCastShadows(false); L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(0.f); L->SetVisibility(false); L->SetIndirectLightingIntensity(0.f); L->SetSourceRadius(60.f); L->SetSpecularScale(0.2f); Luzes.Add(L);
	}
}

void ADKRuina::BeginPlay()
{
	Super::BeginPlay();
	FazerPoco(Poco); FazerPlacas(Placas[0], FVector2D(RDisco, RDisco), 1.7, true, 7); FazerPlacas(Placas[1], FVector2D(Comp, Larg) * 0.5, 1.9, false, 19);
	auto Mat = [this](const TCHAR* Nome) -> UMaterialInstanceDynamic* { UMaterialInterface* X = DK::Material(Nome); if (!X) { Faltando++; return nullptr; } UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(X, this); Mats.Add(M); return M; };
	UMaterialInstanceDynamic *Fundo = Mat(TEXT("M_Poco")), *Topo = Mat(TEXT("M_Placa")), *Lado = Mat(TEXT("M_Placa_Lado")), *Racha = Mat(TEXT("M_Racha"));
	Poco->SetMaterial(0, Fundo); for (UProceduralMeshComponent* C : { Placas[0].Get(), Placas[1].Get() }) { C->SetMaterial(0, Topo); C->SetMaterial(1, Lado); } Rachas->SetDecalMaterial(Racha);
	if (UMaterialInterface* X = DK::Material(TEXT("M_Racha"))) { MatLava = UMaterialInstanceDynamic::Create(X, this); Lava->SetDecalMaterial(MatLava); }
}

void ADKRuina::Preparar(ADKArena* Arena)
{
	TInlineComponentArray<UPrimitiveComponent*> Todas(Arena); int32 Achei = 0;
	for (UPrimitiveComponent* C : Todas) for (int32 i = 0; i < C->GetNumMaterials(); i++)
	{
		UMaterialInterface* X = C->GetMaterial(i); FLinearColor V; if (!X || !X->GetVectorParameterValue(FHashedMaterialParameterInfo(FName("Buraco0")), V)) continue;
		UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(X); Chaos.Add(M ? M : C->CreateDynamicMaterialInstance(i)); Achei++;
	}
	if (!Achei) Faltando++; // sem isso o chão ficaria inteiro por cima da cratera
}

void ADKRuina::Apagar(bool bFica)
{
	for (UPrimitiveComponent* C : { static_cast<UPrimitiveComponent*>(Poco), static_cast<UPrimitiveComponent*>(Placas[0]), static_cast<UPrimitiveComponent*>(Placas[1]) }) if (C->IsVisible()) C->SetVisibility(false);
	for (UPointLightComponent* L : Luzes) if (L->IsVisible()) L->SetVisibility(false);
	if (Rachas->IsVisible() != bFica) Rachas->SetVisibility(bFica); Oco.Corte = 0.f;
}

/** passa a ruína para os materiais e põe cada peça no lugar; Rumo: para onde a vala corre */
void ADKRuina::Aplicar(const dk::Ruina& R, const FVector& Rumo)
{
	// assentar: as placas descem, o fundo sobe, a boca estreita e o chão inteiro volta por cima, de fora para dentro
	const float F = R.fecha, Regiao = R.regiao * (1 - Sv(0.55f, 1.f, F)), Corte = R.corte * (1 - Sv(0.35f, 0.9f, F)), Fundo = R.fundura(), Calma = 1 - Sv(0.f, 0.5f, F), Calor = R.calor * (1 - Sv(0.f, 0.7f, F));
	const bool bAberto = Regiao > 0.05f, bVala = R.raso < 1; const FVector A = DK::Lugar(R.a), B = DK::Lugar(R.b), Meio = (A + B) * 0.5; const FVector Torto = DK::Dir(R.tomba), Eixo = bVala ? Rumo.GetSafeNormal2D(1e-6, FVector::ForwardVector) : FVector::ForwardVector;
	const FLinearColor Buraco[4] = { FLinearColor(A.X / 100, A.Y / 100, B.X / 100, B.Y / 100), FLinearColor(bAberto ? Regiao : 0.f, Corte, Fundo, R.semente), FLinearColor(R.queima, R.queimado, R.arranca * Calma, R.ergue * Calma), FLinearColor(Torto.X, Torto.Y, R.piso, R.raso) };
	static const FName Nomes[4] = { "Buraco0", "Buraco1", "Buraco2", "Buraco3" };
	auto Poe = [&](UMaterialInstanceDynamic* M) { for (int32 i = 0; i < 4; i++) M->SetVectorParameterValue(Nomes[i], Buraco[i]); };
	for (UMaterialInstanceDynamic* M : Chaos) if (M) { Poe(M); if (bDevasta) M->SetVectorParameterValue("Buraco2", FLinearColor(QueimaTudo, 1, Buraco[2].B, Buraco[2].A)); } bQueimou = false; // no mapa destruído o capim não volta
	const FLinearColor Cor = DK::Cor(R.cor), Quente = Cor.R > 0.9f && Cor.G < 0.1f ? FLinearColor(1.f, 0.36f, 0.07f) : FMath::Lerp(Cor, FLinearColor::White, 0.5f); // fogo amarela; energia clareia
	const TPair<FName, float> Numeros[] = { { "t", Relogio }, { "Calor", Calor }, { "Racha", R.racha }, { "Acende", R.acende * Resfria }, { "Queimado", R.queimado }, { "Vidro", R.vidro }, { "Eletrico", R.eletrico } };
	for (UMaterialInstanceDynamic* M : Mats) { Poe(M); M->SetVectorParameterValue("Cor", Cor); M->SetVectorParameterValue("Quente", Quente); M->SetVectorParameterValue("Giro", FLinearColor(Eixo.X, Eixo.Y, 0)); for (const auto& N : Numeros) M->SetScalarParameterValue(N.Key, N.Value); }

	Poco->SetWorldLocationAndRotation(bVala ? A + Eixo * 2400 : A, Eixo.Rotation()); Placas[0]->SetWorldLocationAndRotation(A, FRotator::ZeroRotator); Placas[1]->SetWorldLocationAndRotation(A + Eixo * (Comp * 0.5 - Antes) * 100, Eixo.Rotation());
	if (Poco->IsVisible() != bAberto) Poco->SetVisibility(bAberto); for (int32 i = 0; i < 2; i++) if (const bool bSim = bAberto && (i == 1) == bVala; Placas[i]->IsVisible() != bSim) Placas[i]->SetVisibility(bSim);
	const double Alcance = FMath::Max(R.corte + R.racha * 1.3, R.queima + 2) + (B - A).Size2D() / 200; Rachas->SetWorldLocation(FVector(Meio.X, Meio.Y, 0)); Rachas->SetWorldScale3D(FVector(4.5, Alcance, Alcance)); if (!Rachas->IsVisible()) Rachas->SetVisibility(true); // a caixa alcança as placas erguidas
	for (int32 i = 0; i < Luzes.Num(); i++)
	{
		const double U = bVala ? 0.25 + 0.3 * i : 0, Desce = bVala ? 0.45 : 0.85 - 0.42 * i; const float Forca = Calor * (bVala ? 90.f : i == 2 ? 70.f : 160.f) * FMath::Clamp(Corte / 3, 0.f, 1.f) * (0.92f + 0.08f * FMath::Sin(Relogio * (9 + i * 2) + i)) * (R.eletrico > 0.5 ? 0.6f + 0.6f * FMath::FRand() : 1.f);
		UPointLightComponent* L = Luzes[i]; const bool bTem = bAberto && Forca > 0.5f; if (L->IsVisible() != bTem) L->SetVisibility(bTem); if (!bTem) continue;
		L->SetWorldLocation(FMath::Lerp(A, B, U) + (Torto * Desce + FVector(0, 0, -Fundo * Desce)) * 100 + FVector(0, 0, 60)); L->SetLightColor(FMath::Lerp(Cor, Quente, 0.35f)); L->SetIntensity(Forca); L->SetAttenuationRadius((9 + Corte * 1.5f) * 100);
	}
	Oco.A = FVector2f(A.X, A.Y) / 100; Oco.B = FVector2f(B.X, B.Y) / 100; Oco.Torto = FVector2f(Torto.X, Torto.Y); Oco.Corte = bAberto ? Corte : 0.f; Oco.Base = R.piso; Oco.Fundo = Fundo; Oco.Raso = R.raso;
}

void ADKRuina::Mostrar(const dk::Cena* C, double Entre, float Dt)
{
	Relogio += Dt;
	if (C && C->espaco != dk::Espaco::nenhum) { if (bMarca || bSujo) Limpar(); return; } // nas cenas finais o chão ficou para trás
	if (C && C->ruina.viva)
	{
		Ult = dk::Ruina::entre(C->ruinaAntes, C->ruina, Entre); bMarca = true; bSujo = false; Resfria = 1.f; Aplicar(Ult, DK::Dir(C->dir)); return;
	}
	if (bMarca) // a luta voltou: chão firme, e a marca esfria aos poucos
	{
		if (Resfria <= 0.f && !bSujo) return;
		Ult.fecha = 1; Resfria = Resfria < 0.02f ? 0.f : Resfria * FMath::Exp(-Dt * 0.5f); Aplicar(Ult, FVector::ForwardVector); bSujo = false; return;
	}
	if (bSujo) Limpar();
}

void ADKRuina::Devastar(const dk::Partida& P)
{
	const dk::Cena* C = P.cena.get(); bDevasta = P.lava.ativo; const bool bVe = bDevasta && !(C && (C->espaco != dk::Espaco::nenhum || C->cratera.ativa));
	if (Lava->IsVisible() != bVe) Lava->SetVisibility(bVe); if (!bVe || !MatLava) return;
	const FVector A = DK::Lugar(P.lava.centro); const FLinearColor Buraco0(A.X / 100, A.Y / 100, A.X / 100, A.Y / 100);
	if (!bQueimou && !(C && C->ruina.viva)) // durante uma cena quem manda no chão é a ruína dela (Aplicar)
	{
		bQueimou = true; for (UMaterialInstanceDynamic* M : Chaos) if (M) { M->SetVectorParameterValue("Buraco0", Buraco0); M->SetVectorParameterValue("Buraco1", FLinearColor(0, 0, 0, 0)); M->SetVectorParameterValue("Buraco2", FLinearColor(QueimaTudo, 1, 0, 0)); M->SetVectorParameterValue("Buraco3", FLinearColor(0, 0, 1, 1)); }
	}
	Lava->SetWorldLocation(FVector(A.X, A.Y, 0)); Lava->SetWorldScale3D(FVector(4.5, RLava, RLava));
	MatLava->SetVectorParameterValue("Buraco0", Buraco0); MatLava->SetVectorParameterValue("Buraco1", FLinearColor(0, 0.01f, 0, P.lava.semente)); MatLava->SetVectorParameterValue("Buraco2", FLinearColor(RLava * 0.95f, 0.9f, 0, 0)); MatLava->SetVectorParameterValue("Buraco3", FLinearColor(0, 0, 1, 1));
	MatLava->SetVectorParameterValue("Cor", DK::Cor("#ff3a0a")); MatLava->SetVectorParameterValue("Quente", FLinearColor(1.f, 0.36f, 0.07f));
	MatLava->SetScalarParameterValue("t", Relogio); MatLava->SetScalarParameterValue("Racha", RLava); MatLava->SetScalarParameterValue("Queimado", 0.9f); MatLava->SetScalarParameterValue("Acende", 0.8f + 0.12f * FMath::Sin(Relogio * 0.8f)); // a lava respira devagar
}

void ADKRuina::Limpar()
{
	bDevasta = bQueimou = false; if (Lava->IsVisible()) Lava->SetVisibility(false);
	bMarca = bSujo = false; Resfria = 1.f; Ult = dk::Ruina(); for (UMaterialInstanceDynamic* M : Chaos) if (M) for (const TCHAR* N : { TEXT("Buraco0"), TEXT("Buraco1"), TEXT("Buraco2"), TEXT("Buraco3") }) M->SetVectorParameterValue(N, FLinearColor(0, 0, 0, 0));
	Apagar(false);
}

void ADKRuina::Aquecer(const FVector& Olho, const FVector& Frente)
{
	const FVector P = Olho + Frente.GetSafeNormal2D(1e-6, FVector::ForwardVector) * 1500; dk::Ruina R; R.viva = true; R.a = R.b = DK::DeLugar(FVector(P.X, P.Y, 0)); R.regiao = 8; R.corte = 3; R.fundo = 3; R.piso = 2; R.calor = R.acende = R.queimado = 1; R.racha = 8; R.queima = 8; R.ergue = 0.5;
	bSujo = true; Aplicar(R, FVector::ForwardVector); Placas[1]->SetVisibility(true);
}

float ADKRuina::Piso(float X, float Y) const
{
	if (Oco.Corte < 0.05f) return 0.f;
	const FVector2f P(X, Y), D = Oco.B - Oco.A; const float U = FMath::Clamp(FVector2f::DotProduct(P - Oco.A, D) / FMath::Max(D.SizeSquared(), 1e-4f), 0.f, 1.f); const FVector2f V = P - Oco.A - D * U;
	const float R = Oco.Corte * FMath::Lerp(FMath::Lerp(Oco.Raso, 1.f, 0.3f), 1.f, Sv(0.f, 0.35f, U)); if (V.SizeSquared() >= R * R) return 0.f;
	const float F = FMath::Max(0.5f, Oco.Fundo * FMath::Lerp(Oco.Raso, 1.f, Sv(0.f, 0.45f, U))), R0 = FMath::Min(Oco.Base, R * 0.8f);
	for (int32 i = 1; i <= 12; i++) // desce em linha reta até bater na parede, que vai fechando e entortando
	{
		const float K = i / 12.f, Raio = FMath::Lerp(R0, R, FMath::Pow(1 - K, 1.6f)); if ((V - Oco.Torto * K).SizeSquared() > Raio * Raio) return -FMath::Lerp(0.5f, F, K - 0.5f / 12);
	}
	return -F;
}
