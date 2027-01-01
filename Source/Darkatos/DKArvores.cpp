#include "DKArvores.h"
#include "DKArena.h"
#include "DKEfeitos.h"
#include "DKPonte.h"
#include "DKSom.h"
#include "DKVento.h"
#include "DKVisao.h"
#include "Regras/Cena.h"
#include "Regras/Regras.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	constexpr int32 MaxCaidas = 20;
	constexpr int32 MaxFolhas = 140;
	constexpr double GravidadeArvore = 12.5; // m/s²

	/** menor distância ao quadrado entre segmento AB e ponto P em 2D (XY), devolvendo t em [0, 1] */
	double DistSegPonto2D(const FVector& A, const FVector& B, const FVector& P, double& OutT)
	{
		const double Dx = B.X - A.X, Dy = B.Y - A.Y;
		const double Den = Dx * Dx + Dy * Dy;
		OutT = Den > 1e-8 ? FMath::Clamp(((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / Den, 0.0, 1.0) : 0.0;
		const double Qx = A.X + Dx * OutT - P.X, Qy = A.Y + Dy * OutT - P.Y;
		return Qx * Qx + Qy * Qy;
	}

	void BaseOrtogonal(const FVector& N, FVector& U, FVector& V)
	{
		const FVector Ref = FMath::Abs(N.Z) < 0.92 ? FVector::UpVector : FVector::ForwardVector;
		U = FVector::CrossProduct(Ref, N).GetSafeNormal();
		V = FVector::CrossProduct(N, U).GetSafeNormal();
	}

	FVector Normal2D(const FVector& V, const FVector& Padrao = FVector::ForwardVector)
	{
		const FVector N = V.GetSafeNormal2D();
		return N.IsNearlyZero() ? Padrao : N;
	}
}

ADKArvores::ADKArvores()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Meio");
	MalhaFolhas = CreateDefaultSubobject<UProceduralMeshComponent>("FolhasSoltas");
	MalhaFolhas->SetupAttachment(RootComponent);
	MalhaFolhas->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MalhaFolhas->SetReceivesDecals(false);
	MalhaFolhas->SetCastShadow(false);
	MalhaFolhas->bAffectDistanceFieldLighting = false;
}

void ADKArvores::GarantirMateriais()
{
	if (!MatTroncoFixo)
	{
		if (UMaterialInterface* M = DK::Material(TEXT("M_Tronco")))
		{
			MatTroncoFixo = UMaterialInstanceDynamic::Create(M, this);
			MatTroncoFixo->SetScalarParameterValue("Fixa", 1.f);
			MatTroncoCaido = UMaterialInstanceDynamic::Create(M, this);
			MatTroncoCaido->SetScalarParameterValue("Fixa", 0.f);
		}
	}
	if (!MatFolhaFixa)
	{
		if (UMaterialInterface* M = DK::Material(TEXT("M_Folha")))
		{
			MatFolhaFixa = UMaterialInstanceDynamic::Create(M, this);
			MatFolhaFixa->SetScalarParameterValue("Fixa", 1.f);
			MatFolhaCaida = UMaterialInstanceDynamic::Create(M, this);
			MatFolhaCaida->SetScalarParameterValue("Fixa", 0.25f);
		}
	}
	if (MalhaFolhas && !MalhaFolhas->GetMaterial(0))
	{
		if (UMaterialInterface* M = DK::Material(TEXT("M_FolhaSolta"))) MalhaFolhas->SetMaterial(0, M);
	}
}

UProceduralMeshComponent* ADKArvores::CriarComp(bool bCaido)
{
	UProceduralMeshComponent* C = NewObject<UProceduralMeshComponent>(this);
	C->SetupAttachment(RootComponent);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetReceivesDecals(false);
	C->bAffectDistanceFieldLighting = false;
	C->BoundsScale = 1.4f;
	C->RegisterComponent();
	if (UMaterialInstanceDynamic* MT = bCaido ? MatTroncoCaido.Get() : MatTroncoFixo.Get()) C->SetMaterial(0, MT);
	if (UMaterialInstanceDynamic* MF = bCaido ? MatFolhaCaida.Get() : MatFolhaFixa.Get()) C->SetMaterial(1, MF);
	return C;
}

/** Curvatura graciosa de coqueiro: arco natural mais pronunciado no terço superior */
FVector ADKArvores::CentroTronco(const FArvore& A, float Z) const
{
	const float T = FMath::Clamp(Z / FMath::Max(A.HTronco, 0.5f), 0.f, 1.15f);
	const float Curva = FMath::Pow(T, 1.65f);
	return FVector(A.CurvaX * Curva, A.CurvaY * Curva, Z);
}

bool ADKArvores::TampaArvore(const FArvore& A, const FDKVisao& Visao) const
{
	const float Alto = A.bEmPe ? A.HTronco : A.TocoZ;
	if (!Visao.bAtiva || Alto <= 0.f) return false;
	for (float Z = 0.f; Z < Alto; Z += 1.2f) if (Visao.Tampa(A.BaseM + CentroTronco(A, Z), 0.8)) return true;
	return A.bEmPe && Visao.Tampa(A.BaseM + CentroTronco(A, A.HTronco), 3.6); // a copa
}

/** Fuste esguio de coqueiro com base levemente alargada e anelamento orgânico */
float ADKArvores::RaioTronco(const FArvore& A, float Z) const
{
	const float T = FMath::Clamp(Z / FMath::Max(A.HTronco, 0.5f), 0.f, 1.f);
	float R = FMath::Lerp(A.RaioBase, A.RaioTopo, FMath::Pow(T, 0.72f));
	if (Z < 1.35f)
	{
		const float Base = FMath::Clamp(1.f - Z / 1.35f, 0.f, 1.f);
		R *= 1.f + 0.42f * Base * Base;
	}
	else
	{
		// Anelamento sutil característico do tronco de coqueiro
		R *= 1.f + 0.042f * FMath::Sin(Z * 10.5f);
	}
	return R;
}

void ADKArvores::ConstruirFatia(
	UProceduralMeshComponent* C, const FArvore& A,
	float ZMin, float ZMax, bool bTampaBaixo, bool bTampaCima, bool bComCopa,
	const FVector& OrigemM, TArray<FVector>* OutApoios) const
{
	if (!C) return;
	C->ClearAllMeshSections();

	// ---- Seção 0: Tronco anelado + tampas de corte + cacho de cocos (M_Tronco) ----
	TArray<FVector> V0, N0; TArray<FVector2D> U00, U01; TArray<FLinearColor> K0; TArray<int32> T0;
	const float InvH = 1.f / FMath::Max(A.HTotal, 1.f);

	auto AddTubo = [&](const TArray<FVector>& Centros, const TArray<float>& Raios, int32 SegR, bool bCapB, bool bCapC)
	{
		const int32 Aneis = Centros.Num();
		if (Aneis < 2) return;
		const int32 BaseV = V0.Num();
		const int32 Cols = SegR + 1;
		for (int32 r = 0; r < Aneis; r++)
		{
			const FVector P = Centros[r];
			const FVector Tang = (r == 0 ? Centros[1] - Centros[0] : (r == Aneis - 1 ? Centros[r] - Centros[r - 1] : Centros[r + 1] - Centros[r - 1])).GetSafeNormal(1e-6, FVector::UpVector);
			FVector Ex, Ey; BaseOrtogonal(Tang, Ex, Ey);
			const float ZRel = P.Z;
			for (int32 s = 0; s <= SegR; s++)
			{
				const float Frac = static_cast<float>(s) / SegR;
				const float Ang = Frac * UE_TWO_PI + A.Giro;
				const FVector DirR = Ex * FMath::Cos(Ang) + Ey * FMath::Sin(Ang);
				const FVector PosM = P + DirR * Raios[r];
				V0.Add((PosM - OrigemM) * 100.0);
				N0.Add(DirR);
				U00.Add(FVector2D(Frac * 2.f, ZRel * 0.45f));
				U01.Add(FVector2D(FMath::Clamp(ZRel * InvH, 0.f, 1.f), 0.f));
				K0.Add(FLinearColor(1.f, 1.f, 1.f, 1.f)); // casca (a = 1)
			}
		}
		for (int32 r = 0; r < Aneis - 1; r++)
		{
			for (int32 s = 0; s < SegR; s++)
			{
				const int32 i0 = BaseV + r * Cols + s;
				const int32 i1 = i0 + 1;
				const int32 i2 = i0 + Cols;
				const int32 i3 = i2 + 1;
				T0.Add(i0); T0.Add(i2); T0.Add(i1);
				T0.Add(i1); T0.Add(i2); T0.Add(i3);
			}
		}
		auto AddTampa = [&](int32 Anel, bool bCima)
		{
			const FVector P = Centros[Anel];
			const FVector Tang = (Anel == 0 ? Centros[1] - Centros[0] : Centros[Anel] - Centros[Anel - 1]).GetSafeNormal(1e-6, FVector::UpVector);
			const FVector Nor = bCima ? Tang : -Tang;
			FVector Ex, Ey; BaseOrtogonal(Tang, Ex, Ey);
			const int32 IdxC = V0.Num();
			V0.Add((P - OrigemM) * 100.0); N0.Add(Nor);
			U00.Add(FVector2D(0.5f, 0.5f)); U01.Add(FVector2D(FMath::Clamp(P.Z * InvH, 0.f, 1.f), 0.f));
			K0.Add(FLinearColor(1.f, 1.f, 1.f, 0.f)); // madeira recém-cortada (a = 0)
			for (int32 s = 0; s <= SegR; s++)
			{
				const float Ang = static_cast<float>(s) / SegR * UE_TWO_PI + A.Giro;
				const FVector DirR = Ex * FMath::Cos(Ang) + Ey * FMath::Sin(Ang);
				const FVector PosM = P + DirR * Raios[Anel];
				V0.Add((PosM - OrigemM) * 100.0); N0.Add(Nor);
				U00.Add(FVector2D(0.5f + 0.5f * FMath::Cos(Ang), 0.5f + 0.5f * FMath::Sin(Ang)));
				U01.Add(FVector2D(FMath::Clamp(P.Z * InvH, 0.f, 1.f), 0.f));
				K0.Add(FLinearColor(1.f, 1.f, 1.f, 0.f));
			}
			for (int32 s = 0; s < SegR; s++)
			{
				if (bCima) { T0.Add(IdxC); T0.Add(IdxC + 2 + s); T0.Add(IdxC + 1 + s); }
				else { T0.Add(IdxC); T0.Add(IdxC + 1 + s); T0.Add(IdxC + 2 + s); }
			}
		};
		if (bCapB) AddTampa(0, false);
		if (bCapC) AddTampa(Aneis - 1, true);
	};

	// Tronco principal de coqueiro (10 segs radiais x até 18 anéis verticais para anelamento suave)
	if (ZMax > ZMin + 0.05f)
	{
		const int32 SegZ = FMath::Clamp(FMath::RoundToInt32((ZMax - ZMin) * 1.4f), 6, 18);
		TArray<FVector> Centros; TArray<float> Raios;
		Centros.Reserve(SegZ + 1); Raios.Reserve(SegZ + 1);
		for (int32 r = 0; r <= SegZ; r++)
		{
			const float Z = FMath::Lerp(ZMin, ZMax, static_cast<float>(r) / SegZ);
			Centros.Add(CentroTronco(A, Z));
			Raios.Add(RaioTronco(A, Z));
		}
		AddTubo(Centros, Raios, 10, bTampaBaixo, bTampaCima);
		if (OutApoios)
		{
			OutApoios->Add(Centros[0] - OrigemM);
			OutApoios->Add(Centros.Last() - OrigemM);
		}
	}

	// Cacho de 4–5 cocos sob a copa (M_Tronco com VertexColor marrom/verde-coco, a = 1)
	if (bComCopa && A.Cocos.Num())
	{
		const FVector Topo = CentroTronco(A, A.HTronco);
		constexpr int32 LatN = 4, LonN = 6;
		for (const FCoco& Co : A.Cocos)
		{
			const FVector Centro = Topo + Co.Offset;
			const int32 Base = V0.Num();
			for (int32 ia = 0; ia <= LatN; ia++)
			{
				const float Phi = static_cast<float>(ia) / LatN * UE_PI;
				const float SP = FMath::Sin(Phi), CP = FMath::Cos(Phi);
				for (int32 io = 0; io <= LonN; io++)
				{
					const float Th = static_cast<float>(io) / LonN * UE_TWO_PI;
					const FVector Dir(SP * FMath::Cos(Th), SP * FMath::Sin(Th), CP * 1.15f);
					const FVector PosM = Centro + Dir * Co.Raio;
					V0.Add((PosM - OrigemM) * 100.0);
					N0.Add(Dir.GetSafeNormal());
					U00.Add(FVector2D(static_cast<float>(io) / LonN, static_cast<float>(ia) / LatN));
					U01.Add(FVector2D(FMath::Clamp(PosM.Z * InvH, 0.f, 1.f), 0.f));
					K0.Add(Co.Cor);
				}
			}
			const int32 Cols = LonN + 1;
			for (int32 ia = 0; ia < LatN; ia++)
			{
				for (int32 io = 0; io < LonN; io++)
				{
					const int32 i0 = Base + ia * Cols + io;
					const int32 i1 = i0 + 1;
					const int32 i2 = i0 + Cols;
					const int32 i3 = i2 + 1;
					T0.Add(i0); T0.Add(i2); T0.Add(i1);
					T0.Add(i1); T0.Add(i2); T0.Add(i3);
				}
			}
		}
	}

	if (V0.Num())
	{
		C->CreateMeshSection_LinearColor(0, V0, T0, N0, U00, U01, TArray<FVector2D>(), TArray<FVector2D>(), K0, TArray<FProcMeshTangent>(), false);
	}

	// ---- Seção 1: 14–16 folhas de coqueiro (fronds) 3D arqueadas em 3 camadas (M_Folha) ----
	if (bComCopa && A.Palmas.Num())
	{
		const FVector Topo = CentroTronco(A, A.HTronco);
		constexpr int32 Segs = 10; // 10 segmentos suaves ao longo do comprimento x 3 colunas em "V" invertido
		TArray<FVector> V1, N1; TArray<FVector2D> U10, U11; TArray<FLinearColor> K1; TArray<int32> T1;
		V1.Reserve(A.Palmas.Num() * (Segs + 1) * 3);
		T1.Reserve(A.Palmas.Num() * Segs * 12);

		for (int32 pi = 0; pi < A.Palmas.Num(); pi++)
		{
			const FPalma& P = A.Palmas[pi];
			const FVector Raiz = Topo + FVector(0, 0, P.DeslocZ);
			const FVector DirH(FMath::Cos(P.Azimute), FMath::Sin(P.Azimute), 0.0);
			const FVector Lat0(-DirH.Y, DirH.X, 0.0);
			const FVector Lat = (Lat0 * FMath::Cos(P.Rolagem) + FVector::UpVector * FMath::Sin(P.Rolagem)).GetSafeNormal();
			const int32 Base = V1.Num();

			FVector PontaM = Raiz;
			for (int32 s = 0; s <= Segs; s++)
			{
				const float T = static_cast<float>(s) / Segs; // 0 na base presa ao tronco -> 1 na ponta livre
				const float Horiz = P.Comp * T * FMath::Cos(P.ElevIni * (1.f - 0.35f * T));
				const float Vert = P.Comp * T * FMath::Sin(P.ElevIni) - P.Queda * FMath::Pow(T, 2.05f);
				const FVector Espinha = Raiz + DirH * Horiz + FVector(0, 0, Vert);
				if (s == Segs) PontaM = Espinha;

				// Tangente aproximada ao longo do talo para normal limpa
				const float Tn = FMath::Min(1.f, T + 0.05f);
				const float Hn = P.Comp * Tn * FMath::Cos(P.ElevIni * (1.f - 0.35f * Tn));
				const float Vn = P.Comp * Tn * FMath::Sin(P.ElevIni) - P.Queda * FMath::Pow(Tn, 2.05f);
				const FVector Tang = ((Raiz + DirH * Hn + FVector(0, 0, Vn)) - Espinha).GetSafeNormal(1e-5, DirH);
				const FVector UpF = FVector::CrossProduct(Lat, Tang).GetSafeNormal(1e-5, FVector::UpVector);

				// Perfil de largura da folha de coqueiro (afina na base e na ponta, cheia no meio)
				const float EnvLarg = 0.22f + 0.78f * FMath::Sin(FMath::Pow(T, 0.78f) * UE_PI);
				const float MeiaLarg = P.Larg * 0.5f * EnvLarg;
				const float QuedaV = 0.16f * MeiaLarg * (0.35f + 0.65f * T); // perfil em "V" invertido suave
				const FLinearColor CorT = FMath::Lerp(P.CorBase, P.CorPonta, T);
				const float VCoord = 1.f - T; // UV0.y = 1.0 na base (talo preso) -> 0.0 na ponta livre

				for (int32 col = 0; col < 3; col++)
				{
					const float Sx = static_cast<float>(col - 1); // -1, 0, +1
					const float UCoord = static_cast<float>(col) * 0.5f; // 0.0, 0.5, 1.0
					const FVector PosM = Espinha + Lat * (Sx * MeiaLarg) - UpF * (FMath::Abs(Sx) * QuedaV);
					const FVector Nor = (UpF + Lat * (Sx * 0.28f)).GetSafeNormal();
					V1.Add((PosM - OrigemM) * 100.0);
					N1.Add(Nor);
					U10.Add(FVector2D(UCoord, VCoord));
					U11.Add(FVector2D(FMath::Clamp(PosM.Z * InvH, 0.f, 1.f), P.Fase));
					K1.Add(CorT);
				}
			}

			for (int32 s = 0; s < Segs; s++)
			{
				for (int32 col = 0; col < 2; col++)
				{
					const int32 i0 = Base + s * 3 + col;
					const int32 i1 = i0 + 1;
					const int32 i2 = i0 + 3;
					const int32 i3 = i2 + 1;
					T1.Add(i0); T1.Add(i2); T1.Add(i1);
					T1.Add(i1); T1.Add(i2); T1.Add(i3);
				}
			}

			// Apoios de colisão nas pontas de 4 palmas espaçadas para tombamento realista
			if (OutApoios && (pi % 3 == 0)) OutApoios->Add(PontaM - OrigemM);
		}

		if (V1.Num())
		{
			C->CreateMeshSection_LinearColor(1, V1, T1, N1, U10, U11, TArray<FVector2D>(), TArray<FVector2D>(), K1, TArray<FProcMeshTangent>(), false);
		}
	}
}

void ADKArvores::ConstruirTora(UProceduralMeshComponent* C, float Comp, float Raio, float HTotal, TArray<FVector>* OutApoios) const
{
	if (!C) return;
	C->ClearAllMeshSections();
	FArvore Fake;
	Fake.HTronco = Comp; Fake.HTotal = FMath::Max(HTotal, Comp);
	Fake.RaioBase = Raio; Fake.RaioTopo = Raio * 0.88f;
	ConstruirFatia(C, Fake, 0.f, Comp, true, true, false, FVector(0, 0, Comp * 0.5f), OutApoios);
}

void ADKArvores::Montar(const dk::Partida& P)
{
	Limpar();
	if (P.praca) return; // coqueiro, só na ilha
	GarantirMateriais();

	FRandomStream Rng(71923);
	auto LivreDePedras = [&](const FVector2D& XY, float MargemArv) -> bool
	{
		for (const dk::Pedra& Q : P.pedras)
		{
			if (!Q.viva) continue;
			const float Dist = FVector2D::Distance(XY, FVector2D(Q.x, Q.z));
			if (Dist < 4.5f + static_cast<float>(Q.r)) return false;
		}
		for (const FArvore& E : Arvores)
		{
			if (FVector2D::Distance(XY, FVector2D(E.BaseM.X, E.BaseM.Y)) < MargemArv) return false;
		}
		return true;
	};

	auto CriarCoqueiro = [&](const FVector2D& XY, bool bCombate)
	{
		FArvore A;
		A.BaseM = FVector(XY.X, XY.Y, 0.0);
		// Coqueiros majestosos bem mais altos (11.0..17.5 m)
		A.HTronco = bCombate ? Rng.FRandRange(11.0f, 14.2f) : Rng.FRandRange(13.2f, 17.5f);
		A.HTotal = A.HTronco + Rng.FRandRange(2.4f, 3.3f);
		A.RaioBase = bCombate ? Rng.FRandRange(0.32f, 0.42f) : Rng.FRandRange(0.36f, 0.48f);
		A.RaioTopo = A.RaioBase * Rng.FRandRange(0.42f, 0.50f);
		A.Giro = Rng.FRandRange(0.f, UE_TWO_PI);

		// Curvatura graciosa de coqueiro (1.2..2.6 m de deslocamento no topo)
		const float AngCurva = Rng.FRandRange(0.f, UE_TWO_PI);
		const float MagCurva = Rng.FRandRange(1.15f, 2.55f);
		A.CurvaX = FMath::Cos(AngCurva) * MagCurva;
		A.CurvaY = FMath::Sin(AngCurva) * MagCurva;

		// Cacho de 4 a 5 cocos sob a copa
		const int32 NumCocos = Rng.RandRange(4, 5);
		for (int32 c = 0; c < NumCocos; c++)
		{
			FCoco Co;
			const float Az = A.Giro + (static_cast<float>(c) / NumCocos) * UE_TWO_PI + Rng.FRandRange(-0.2f, 0.2f);
			const float Dist = A.RaioTopo * 1.15f + Rng.FRandRange(0.03f, 0.09f);
			Co.Offset = FVector(FMath::Cos(Az) * Dist, FMath::Sin(Az) * Dist, -Rng.FRandRange(0.32f, 0.56f));
			Co.Raio = Rng.FRandRange(0.15f, 0.19f);
			const float Tom = Rng.FRandRange(0.f, 1.f);
			Co.Cor = FMath::Lerp(FLinearColor(0.36f, 0.34f, 0.15f, 1.f), FLinearColor(0.46f, 0.26f, 0.13f, 1.f), Tom);
			A.Cocos.Add(Co);
		}

		// 14 a 16 folhas de coqueiro (fronds) em 3 camadas naturais (externas longas, médias, topo ao sol)
		const int32 NumExt = Rng.RandRange(5, 6);
		const int32 NumMed = Rng.RandRange(5, 6);
		const int32 NumTop = 4;
		A.Palmas.Reserve(NumExt + NumMed + NumTop);

		for (int32 i = 0; i < NumExt; i++)
		{
			FPalma F;
			F.Azimute = A.Giro + (static_cast<float>(i) / NumExt) * UE_TWO_PI + Rng.FRandRange(-0.18f, 0.18f);
			F.ElevIni = Rng.FRandRange(0.16f, 0.38f);
			F.Comp = Rng.FRandRange(4.6f, 6.2f);
			F.Larg = Rng.FRandRange(1.75f, 2.35f);
			F.Queda = Rng.FRandRange(1.85f, 2.65f);
			F.Rolagem = Rng.FRandRange(-0.18f, 0.18f);
			F.Fase = Rng.FRandRange(0.f, 1.f);
			F.DeslocZ = Rng.FRandRange(-0.22f, -0.04f);
			F.CorBase = FLinearColor(0.45f, 0.64f, 0.34f, 1.f);
			F.CorPonta = FLinearColor(0.82f, 0.95f, 0.64f, 1.f);
			A.Palmas.Add(F);
		}
		for (int32 i = 0; i < NumMed; i++)
		{
			FPalma F;
			F.Azimute = A.Giro + (static_cast<float>(i) + 0.45f) / NumMed * UE_TWO_PI + Rng.FRandRange(-0.18f, 0.18f);
			F.ElevIni = Rng.FRandRange(0.45f, 0.72f);
			F.Comp = Rng.FRandRange(4.0f, 5.4f);
			F.Larg = Rng.FRandRange(1.65f, 2.15f);
			F.Queda = Rng.FRandRange(1.25f, 1.85f);
			F.Rolagem = Rng.FRandRange(-0.15f, 0.15f);
			F.Fase = Rng.FRandRange(0.f, 1.f);
			F.DeslocZ = Rng.FRandRange(-0.02f, 0.14f);
			F.CorBase = FLinearColor(0.54f, 0.74f, 0.40f, 1.f);
			F.CorPonta = FLinearColor(0.92f, 1.02f, 0.72f, 1.f);
			A.Palmas.Add(F);
		}
		for (int32 i = 0; i < NumTop; i++)
		{
			FPalma F;
			F.Azimute = A.Giro + (static_cast<float>(i) + 0.25f) / NumTop * UE_TWO_PI + Rng.FRandRange(-0.22f, 0.22f);
			F.ElevIni = Rng.FRandRange(0.80f, 1.15f);
			F.Comp = Rng.FRandRange(3.0f, 4.2f);
			F.Larg = Rng.FRandRange(1.35f, 1.85f);
			F.Queda = Rng.FRandRange(0.65f, 1.10f);
			F.Rolagem = Rng.FRandRange(-0.12f, 0.12f);
			F.Fase = Rng.FRandRange(0.f, 1.f);
			F.DeslocZ = Rng.FRandRange(0.12f, 0.30f);
			F.CorBase = FLinearColor(0.62f, 0.82f, 0.48f, 1.f);
			F.CorPonta = FLinearColor(0.98f, 1.06f, 0.78f, 1.f);
			A.Palmas.Add(F);
		}

		UProceduralMeshComponent* Comp = nullptr;
		for (int32 i = 0; i < CompsArvores.Num(); i++)
		{
			if (CompsArvores[i] && !CompsArvores[i]->IsVisible()) { Comp = CompsArvores[i]; A.CompIdx = i; break; }
		}
		if (!Comp)
		{
			Comp = CriarComp(false);
			A.CompIdx = CompsArvores.Add(Comp);
		}
		ConstruirFatia(Comp, A, -0.35f, A.HTronco, false, true, true, FVector::ZeroVector, nullptr);
		Comp->SetWorldLocationAndRotation(A.BaseM * 100.0, FQuat::Identity);
		Comp->SetVisibility(true);
		Arvores.Add(MoveTemp(A));
	};

	// 4 coqueiros acessíveis na zona de combate (raio 15..25 m)
	for (int32 i = 0; i < 4; i++)
	{
		const float AngBase = (static_cast<float>(i) / 4.f) * UE_TWO_PI + 0.52f;
		for (int32 Tent = 0; Tent < 28; Tent++)
		{
			const float Ang = AngBase + Rng.FRandRange(-0.42f, 0.42f);
			const float Raio = Rng.FRandRange(15.2f, 24.5f);
			const FVector2D XY(FMath::Cos(Ang) * Raio, FMath::Sin(Ang) * Raio);
			if (LivreDePedras(XY, 8.0f)) { CriarCoqueiro(XY, true); break; }
		}
	}

	// 6 coqueiros no perímetro (raio 32..50 m)
	for (int32 i = 0; i < 6; i++)
	{
		const float AngBase = (static_cast<float>(i) / 6.f) * UE_TWO_PI + 0.18f;
		for (int32 Tent = 0; Tent < 28; Tent++)
		{
			const float Ang = AngBase + Rng.FRandRange(-0.30f, 0.30f);
			const float Raio = Rng.FRandRange(32.5f, 49.5f);
			const FVector2D XY(FMath::Cos(Ang) * Raio, FMath::Sin(Ang) * Raio);
			if (LivreDePedras(XY, 10.5f)) { CriarCoqueiro(XY, false); break; }
		}
	}

	bMontadas = true;
}

void ADKArvores::LiberarCaida(int32 Idx)
{
	const int32 CI = Caidas[Idx].CompIdx;
	if (CompsCaidas.IsValidIndex(CI) && CompsCaidas[CI])
	{
		CompsCaidas[CI]->SetVisibility(false);
		CompsCaidas[CI]->ClearAllMeshSections();
		LivresCaidas.Add(CI);
	}
	Caidas.RemoveAt(Idx);
}

void ADKArvores::Limpar()
{
	while (Caidas.Num()) LiberarCaida(Caidas.Num() - 1);
	for (UProceduralMeshComponent* C : CompsArvores)
	{
		if (C) { C->SetVisibility(false); C->ClearAllMeshSections(); }
	}
	Arvores.Reset();
	Folhas.Reset();
	if (MalhaFolhas) MalhaFolhas->ClearAllMeshSections();
	bMontadas = false;
}

void ADKArvores::SoltarFolhas(const FVector& CentroM, float RaioM, int32 N, const FVector& ImpulsoM)
{
	for (int32 i = 0; i < N; i++)
	{
		if (Folhas.Num() >= MaxFolhas) Folhas.RemoveAt(0);
		FFolhaSolta F;
		F.P = CentroM + FMath::VRand() * FMath::FRandRange(0.25f, RaioM);
		F.P.Z = FMath::Max(0.25, F.P.Z);
		F.V = ImpulsoM * FMath::FRandRange(0.45f, 1.25f) + FMath::VRand() * FMath::FRandRange(0.8f, 2.5f) + FVector(0, 0, FMath::FRandRange(0.3f, 2.0f));
		F.Eixo = FMath::VRand().GetSafeNormal(1e-4, FVector::UpVector);
		F.Ang = FMath::FRandRange(0.f, UE_TWO_PI);
		F.VelAng = FMath::FRandRange(2.5f, 7.2f) * (FMath::RandBool() ? 1.f : -1.f);
		F.Tam = FMath::FRandRange(0.16f, 0.25f);
		F.Vida = FMath::FRandRange(5.f, 9.f);
		F.Fase = FMath::FRandRange(0.f, UE_TWO_PI);
		const float Tom = FMath::FRandRange(0.f, 1.f);
		F.Cor = FMath::Lerp(FLinearColor(0.48f, 0.68f, 0.36f, 1.f), FLinearColor(0.92f, 0.98f, 0.64f, 1.f), Tom);
		Folhas.Add(F);
	}
}

void ADKArvores::CortarArvore(FArvore& A, float CorteZ, const FVector& DirCorte)
{
	A.bEmPe = false;
	A.TocoZ = CorteZ;

	// 1. Reconstrói o coqueiro em pé apenas como toco inferior (-0.35..CorteZ) com tampa de madeira clara (a = 0)
	if (CompsArvores.IsValidIndex(A.CompIdx) && CompsArvores[A.CompIdx])
	{
		ConstruirFatia(CompsArvores[A.CompIdx], A, -0.35f, CorteZ, false, true, false, FVector::ZeroVector, nullptr);
	}

	// 2. Cria peça rígida com a metade superior inteira + cocos + todas as folhas de coqueiro
	while (Caidas.Num() >= MaxCaidas) LiberarCaida(0);
	if (!LivresCaidas.Num()) { LivresCaidas.Add(CompsCaidas.Add(CriarComp(true))); }
	FCaida C;
	C.CompIdx = LivresCaidas.Pop();
	C.bComCopa = true;
	const float ZCM = FMath::Lerp(CorteZ, A.HTronco, 0.56f);
	const FVector OrigemLocal = CentroTronco(A, ZCM);
	C.P = A.BaseM + OrigemLocal;
	ConstruirFatia(CompsCaidas[C.CompIdx], A, CorteZ, A.HTronco, true, true, true, OrigemLocal, &C.Apoios);
	C.Raio = FMath::Max(1.6f, (A.HTotal - CorteZ) * 0.38f);

	const FVector DirH = Normal2D(DirCorte);
	C.V = DirH * FMath::FRandRange(1.7f, 2.6f) + FVector(0, 0, 0.35);
	C.W = FVector::CrossProduct(FVector::UpVector, DirH) * FMath::FRandRange(0.95f, 1.45f);
	CompsCaidas[C.CompIdx]->SetWorldLocationAndRotation(C.P * 100.0, C.Q);
	CompsCaidas[C.CompIdx]->SetVisibility(true);
	Caidas.Add(MoveTemp(C));

	// 3. Efeitos do corte: lascas, flash de corte, poeira, som e 35 folhas voando
	const FVector3f PontoCorte(A.BaseM + CentroTronco(A, CorteZ));
	if (Efeitos)
	{
		Efeitos->Corte(PontoCorte, DK::Cor("#fff2cc"), FMath::FRandRange(-0.4f, 0.4f), 2.1f, 0.16f);
		Efeitos->Pedra(PontoCorte, 10, 0.45f, 4.2f);
		Efeitos->Po(PontoCorte, 0.9f);
	}
	if (Som) { Som->Tocar(TEXT("esp")); Som->Tocar(TEXT("quebrar")); }
	SoltarFolhas(A.BaseM + CentroTronco(A, A.HTronco), 3.6f, 35, DirH * 3.0 + FVector(0, 0, 1.2));
}

void ADKArvores::QuebrarArvore(FArvore& A, float QuebraZ, const FVector& DirImp, float ForcaImp)
{
	A.bEmPe = false;
	A.TocoZ = QuebraZ;

	// 1. Toco quebrado
	if (CompsArvores.IsValidIndex(A.CompIdx) && CompsArvores[A.CompIdx])
	{
		ConstruirFatia(CompsArvores[A.CompIdx], A, -0.35f, QuebraZ, false, true, false, FVector::ZeroVector, nullptr);
	}

	const FVector DirH = Normal2D(DirImp);
	const float F = FMath::Clamp(ForcaImp, 0.8f, 2.f);

	// 2. Metade superior arremessada voando e girando
	while (Caidas.Num() >= MaxCaidas) LiberarCaida(0);
	if (!LivresCaidas.Num()) { LivresCaidas.Add(CompsCaidas.Add(CriarComp(true))); }
	{
		FCaida C;
		C.CompIdx = LivresCaidas.Pop();
		C.bComCopa = true;
		const float ZCM = FMath::Lerp(QuebraZ, A.HTronco, 0.56f);
		const FVector OrigemLocal = CentroTronco(A, ZCM);
		C.P = A.BaseM + OrigemLocal;
		ConstruirFatia(CompsCaidas[C.CompIdx], A, QuebraZ, A.HTronco, true, true, true, OrigemLocal, &C.Apoios);
		C.Raio = FMath::Max(1.6f, (A.HTotal - QuebraZ) * 0.38f);
		C.V = DirH * FMath::FRandRange(6.5f, 11.f) * F + FVector(0, 0, FMath::FRandRange(3.f, 5.2f) * F);
		C.W = FVector::CrossProduct(FVector::UpVector, DirH) * FMath::FRandRange(2.4f, 4.2f) + FMath::VRand() * 1.4;
		CompsCaidas[C.CompIdx]->SetWorldLocationAndRotation(C.P * 100.0, C.Q);
		CompsCaidas[C.CompIdx]->SetVisibility(true);
		Caidas.Add(MoveTemp(C));
	}

	// 3. 2 toras menores voando da região do impacto
	for (int32 t = 0; t < 2; t++)
	{
		while (Caidas.Num() >= MaxCaidas) LiberarCaida(0);
		if (!LivresCaidas.Num()) { LivresCaidas.Add(CompsCaidas.Add(CriarComp(true))); }
		FCaida Tora;
		Tora.CompIdx = LivresCaidas.Pop();
		Tora.bComCopa = false;
		const float CompT = FMath::FRandRange(1.2f, 2.0f);
		const float RaioT = RaioTronco(A, QuebraZ) * FMath::FRandRange(0.60f, 0.90f);
		Tora.P = A.BaseM + CentroTronco(A, QuebraZ) + FVector(FMath::FRandRange(-0.4f, 0.4f), FMath::FRandRange(-0.4f, 0.4f), 0.3f + t * 0.5f);
		ConstruirTora(CompsCaidas[Tora.CompIdx], CompT, RaioT, A.HTotal, &Tora.Apoios);
		Tora.Raio = CompT * 0.5f;
		const FVector Lat = FVector::CrossProduct(FVector::UpVector, DirH) * (t == 0 ? 1.0 : -1.0);
		Tora.V = (DirH * FMath::FRandRange(5.5f, 9.5f) + Lat * FMath::FRandRange(2.f, 4.5f)) * F + FVector(0, 0, FMath::FRandRange(3.5f, 6.5f));
		Tora.W = FMath::VRand() * FMath::FRandRange(4.f, 7.5f);
		CompsCaidas[Tora.CompIdx]->SetWorldLocationAndRotation(Tora.P * 100.0, Tora.Q);
		CompsCaidas[Tora.CompIdx]->SetVisibility(true);
		Caidas.Add(MoveTemp(Tora));
	}

	// 4. Explosão de 45 folhas + lascas + poeira + som quebrar
	const FVector3f Ponto(A.BaseM + CentroTronco(A, QuebraZ));
	if (Efeitos)
	{
		Efeitos->Pedra(Ponto, 16, 0.8f, 6.5f);
		Efeitos->Po(Ponto, 1.8f);
		Efeitos->PoRasteiro(FVector3f(A.BaseM.X, A.BaseM.Y, 0.05f), DK::Cor("#a98663"), 2.6f, 1.1f);
	}
	if (Som) Som->Tocar(TEXT("quebrar"));
	SoltarFolhas(A.BaseM + CentroTronco(A, A.HTronco), 4.0f, 45, DirH * 6.5 * F + FVector(0, 0, 3.2));
}

void ADKArvores::SimularCaida(FCaida& C, float Dt)
{
	C.V.Z -= GravidadeArvore * Dt;
	C.P += C.V * Dt;
	if (const double G = C.W.Size(); G > 1e-4) C.Q = (FQuat(C.W / G, G * Dt) * C.Q).GetNormalized();

	const double InvI = 1.0 / (0.45 * C.Raio * C.Raio);
	double Fundo = 0.0, Batida = 0.0;
	FVector Onde = C.P;
	int32 Toques = 0;

	for (const FVector& A : C.Apoios)
	{
		const FVector R = C.Q.RotateVector(A);
		const FVector X = C.P + R;
		const double F = -X.Z;
		if (F <= 0.0) continue;
		Toques++;
		if (F > Fundo) { Fundo = F; Onde = X; }
		const FVector Vp = C.V + FVector::CrossProduct(C.W, R);
		const double Vn = Vp.Z;
		if (Vn >= 0.0) continue;
		Batida = FMath::Max(Batida, -Vn);
		const FVector N = FVector::UpVector;
		const FVector Rn = FVector::CrossProduct(R, N);
		const double Rest = Vn < -2.2 ? 0.16 : 0.0;
		const double J = -(1.0 + Rest) * Vn / (1.0 + Rn.SizeSquared() * InvI);
		FVector Imp = N * J;
		const FVector Vt(Vp.X, Vp.Y, 0.0);
		if (const double S = Vt.Size(); S > 1e-3)
		{
			const FVector T = Vt / S;
			const FVector Rt = FVector::CrossProduct(R, T);
			Imp -= T * FMath::Min(0.72 * J, S / (1.0 + Rt.SizeSquared() * InvI));
		}
		C.V += Imp;
		C.W += FVector::CrossProduct(R, Imp) * InvI;
	}

	if (Toques)
	{
		C.P.Z += FMath::Min(Fundo * 0.65, 0.25);
		const double Freia = FMath::Exp(-Dt * 2.0);
		C.W *= Freia; C.V.X *= Freia; C.V.Y *= Freia;
	}
	C.W = C.W.GetClampedToMaxSize(7.5);

	if (Batida > 3.0)
	{
		const FVector3f Q(Onde);
		const float F = FMath::Clamp(static_cast<float>(Batida) / 10.f, 0.35f, 1.3f);
		if (Efeitos)
		{
			Efeitos->Pedra(Q, C.bComCopa ? 8 : 4, 0.5f, 3.f + 2.5f * F);
			if (!C.bBateu)
			{
				Efeitos->Po(Q, C.bComCopa ? 1.5f * F : 0.7f * F);
				if (C.bComCopa) Efeitos->PoRasteiro(FVector3f(Onde.X, Onde.Y, 0.05f), DK::Cor("#a98663"), 2.4f * F, 1.f);
			}
		}
		if (!C.bBateu && C.bComCopa)
		{
			if (Arena) Arena->Marcar(FVector(Onde.X * 100.0, Onde.Y * 100.0, 0.0), 1.8f, DK::Cor("#6e4a2c"));
			SoltarFolhas(Onde + FVector(0, 0, 1.0), 2.6f, 20, FVector(0, 0, 1.8));
		}
		if (SossegoSom <= 0.f && Som)
		{
			SossegoSom = 0.12f;
			Som->Tocar(C.bComCopa ? TEXT("pouso_forte") : TEXT("pouso"));
		}
		C.bBateu = true;
	}

	C.Parado = Toques && C.V.Size() < 0.38 && C.W.Size() < 0.42 ? C.Parado + Dt : 0.f;
	if (C.Parado > 0.6f || (C.Idade > 7.5f && Toques)) { C.bDorme = true; C.Parado = 0.f; }
}

void ADKArvores::AtualizarFolhas(float Dt, bool bLonge)
{
	if (!MalhaFolhas) return;
	if (bLonge)
	{
		if (MalhaFolhas->IsVisible()) MalhaFolhas->SetVisibility(false);
		return;
	}
	if (!MalhaFolhas->IsVisible()) MalhaFolhas->SetVisibility(true);

	const FVector VentoW(DKVento::Vetor());
	const float ForcaW = DKVento::Forca();

	// Solta folhas ambientes suavemente dos coqueiros em pé acompanhando o vento global
	TempoFolha -= Dt * (0.65f + ForcaW * 0.85f);
	if (TempoFolha <= 0.f && Arvores.Num())
	{
		TempoFolha = FMath::FRandRange(0.22f, 0.44f);
		const int32 Start = FMath::RandRange(0, Arvores.Num() - 1);
		for (int32 k = 0; k < Arvores.Num(); k++)
		{
			const FArvore& A = Arvores[(Start + k) % Arvores.Num()];
			if (!A.bEmPe) continue;
			const FVector Topo = A.BaseM + CentroTronco(A, A.HTronco);
			SoltarFolhas(Topo, 3.2f, 1, VentoW * 0.35);
			break;
		}
	}

	for (int32 i = Folhas.Num() - 1; i >= 0; i--)
	{
		FFolhaSolta& F = Folhas[i];
		F.Idade += Dt;
		if (F.Idade >= F.Vida || F.P.Z < -0.2) { Folhas.RemoveAtSwap(i); continue; }

		const FVector AlvoV = VentoW * 0.72 + FVector(
			FMath::Sin(Relogio * 2.4f + F.Fase) * 0.85,
			FMath::Cos(Relogio * 2.1f + F.Fase * 1.3f) * 0.85,
			-0.68 + FMath::Sin(Relogio * 3.3f + F.Fase) * 0.35);
		F.V += (AlvoV - F.V) * FMath::Min(1.f, Dt * 2.4f);
		F.P += F.V * Dt;
		if (F.P.Z < 0.04)
		{
			F.P.Z = 0.04;
			F.V.Z = 0.0;
			F.V.X *= FMath::Exp(-Dt * 4.0);
			F.V.Y *= FMath::Exp(-Dt * 4.0);
			F.VelAng *= FMath::Exp(-Dt * 3.5);
		}
		F.Ang += F.VelAng * Dt;
	}

	if (!Folhas.Num()) { MalhaFolhas->ClearAllMeshSections(); return; }

	TArray<FVector> Pos, Nor; TArray<FVector2D> UV0; TArray<FLinearColor> Cor; TArray<int32> Tri;
	Pos.Reserve(Folhas.Num() * 4); Nor.Reserve(Folhas.Num() * 4);
	UV0.Reserve(Folhas.Num() * 4); Cor.Reserve(Folhas.Num() * 4); Tri.Reserve(Folhas.Num() * 6);

	for (const FFolhaSolta& F : Folhas)
	{
		const FQuat Rot(F.Eixo, F.Ang);
		const FVector Ex = Rot.RotateVector(FVector::ForwardVector) * (F.Tam * 50.0);
		const FVector Ey = Rot.RotateVector(FVector::RightVector) * (F.Tam * 50.0);
		const FVector N = Rot.RotateVector(FVector::UpVector);
		const FVector C = F.P * 100.0;
		const int32 B = Pos.Num();
		Pos.Add(C - Ex - Ey); Pos.Add(C + Ex - Ey); Pos.Add(C + Ex + Ey); Pos.Add(C - Ex + Ey);
		Nor.Add(N); Nor.Add(N); Nor.Add(N); Nor.Add(N);
		UV0.Add(FVector2D(0, 0)); UV0.Add(FVector2D(1, 0)); UV0.Add(FVector2D(1, 1)); UV0.Add(FVector2D(0, 1));
		Cor.Add(F.Cor); Cor.Add(F.Cor); Cor.Add(F.Cor); Cor.Add(F.Cor);
		Tri.Add(B); Tri.Add(B + 1); Tri.Add(B + 2);
		Tri.Add(B); Tri.Add(B + 2); Tri.Add(B + 3);
	}
	MalhaFolhas->CreateMeshSection_LinearColor(0, Pos, Tri, Nor, UV0, TArray<FVector2D>(), TArray<FVector2D>(), TArray<FVector2D>(), Cor, TArray<FProcMeshTangent>(), false);
}

/** Partículas atmosféricas sutis de pólen/poeira dourada iluminada pelo sol flutuando na direção de DKVento */
void ADKArvores::AtualizarPolen(float Dt, bool bLonge)
{
	if (bLonge || !Efeitos || Dt <= 0.f) return;
	TempoPolen -= Dt;
	if (TempoPolen > 0.f) return;
	TempoPolen = FMath::FRandRange(0.16f, 0.28f);

	const FVector3f VentoW = DKVento::Vetor();
	const float Ang = FMath::FRandRange(0.f, UE_TWO_PI);
	const float Rd = FMath::Sqrt(FMath::FRandRange(0.05f, 1.f)) * 28.f;
	const FVector3f Pos(FMath::Cos(Ang) * Rd, FMath::Sin(Ang) * Rd, FMath::FRandRange(0.8f, 9.5f));
	const FVector3f Vel = VentoW * FMath::FRandRange(0.32f, 0.55f) + FVector3f(
		FMath::FRandRange(-0.25f, 0.25f),
		FMath::FRandRange(-0.25f, 0.25f),
		FMath::FRandRange(-0.08f, 0.22f));
	static const FLinearColor PolenSol = DK::Cor("#ffebb8") * 0.42f;
	Efeitos->Brilho(Pos, Vel, PolenSol, FMath::FRandRange(0.032f, 0.058f), FMath::FRandRange(2.8f, 4.4f));
}

void ADKArvores::Mostrar(dk::Partida& P, float Dt, const FDKVisao& Visao)
{
	if (!bMontadas) return;
	Relogio += Dt;
	SossegoSom = FMath::Max(0.f, SossegoSom - Dt);

	// 1. Atualiza vento global (DKVento) nos materiais de tronco e folhas
	const FVector3f V = DKVento::Vetor();
	const float F = DKVento::Forca();
	float Sopro = 0.f; if (const dk::Cena* C = P.cena.get(); C && C->doEstalo() > 0) { const float t = static_cast<float>(C->doEstalo()); Sopro = FMath::SmoothStep(0.05f, 0.25f, t) * FMath::Exp(-t * 0.9f); } // a onda sonora do Dedos verga as árvores da ilha inteira
	const FLinearColor ParamVento(V.X * (1.f + Sopro), V.Y * (1.f + Sopro), V.Z, FMath::Max(F, 2.2f * Sopro));
	for (UMaterialInstanceDynamic* M : { MatTroncoFixo.Get(), MatFolhaFixa.Get(), MatTroncoCaido.Get(), MatFolhaCaida.Get() })
	{
		if (M) M->SetVectorParameterValue("Vento", ParamVento);
	}

	const bool bLonge = P.cena && ((P.cena->espaco != dk::Espaco::nenhum && P.cena->espaco != dk::Espaco::noite) || (P.cena->qual == dk::Cena::tengai && !P.cena->final && P.cena->i >= dk::Cena::tSegura)); // debaixo da pedra do Tengai Shinsei não cabe nenhuma
	if (P.semArvores() && (Folhas.Num() || Caidas.Num() || Arvores.ContainsByPredicate([](const FArvore& A) { return A.bEmPe || A.TocoZ > 0.f; }))) // o fogo levou tudo: nem toco sobra
	{
		while (Caidas.Num()) LiberarCaida(Caidas.Num() - 1); Folhas.Reset();
		for (FArvore& A : Arvores) { A.bEmPe = false; A.TocoZ = 0.f; if (CompsArvores.IsValidIndex(A.CompIdx) && CompsArvores[A.CompIdx]) CompsArvores[A.CompIdx]->ClearAllMeshSections(); }
	}
	for (FArvore& A : Arvores)
	{
		if (CompsArvores.IsValidIndex(A.CompIdx) && CompsArvores[A.CompIdx])
		{
			const bool bSome = Visao.Some(A.Some, TampaArvore(A, Visao)) || bLonge; // nas cenas, coqueiro na frente da câmera sai
			if (CompsArvores[A.CompIdx]->IsVisible() == bSome) CompsArvores[A.CompIdx]->SetVisibility(!bSome);
		}
	}

	// 2. Detecção de corte por espada (Boris) e quebra por poderes/impactos
	if (!bLonge && Dt > 0.f && !P.cena)
	{
		for (dk::Lutador* L : P.l)
		{
			if (!L) continue;

			// 2a. Corte de espada (Boris em Est::ataque ou Est::trovao)
			if (L->cfg.espada && (L->estado == dk::Est::ataque || L->estado == dk::Est::trovao))
			{
				const bool bJanelaAtaque = L->estado == dk::Est::ataque && L->golpe && L->t >= L->golpe->bate * 0.55 && L->t <= L->golpe->dur * 0.92;
				const bool bJanelaTrovao = L->estado == dk::Est::trovao && L->golpeT && L->golpeT->fase >= 1;
				if (bJanelaAtaque || bJanelaTrovao)
				{
					FVector Cabo = L->corpo ? DK::Dir(L->corpo->cabo()) : FVector::ZeroVector;
					FVector Ponta = L->corpo ? DK::Dir(L->corpo->ponta()) : FVector::ZeroVector;
					if ((Ponta - Cabo).SizeSquared() < 0.04)
					{
						Cabo = DK::Dir(L->pos + dk::V(0, 1.15, 0));
						Ponta = DK::Dir(L->pos + L->dir * 2.5 + dk::V(0, 1.15, 0));
					}
					const FVector DirLamina = Normal2D(Ponta - Cabo, Normal2D(DK::Dir(L->dir)));
					for (FArvore& A : Arvores)
					{
						if (!A.bEmPe) continue;
						double TSeg = 0.0;
						const double D2 = DistSegPonto2D(Cabo, Ponta, A.BaseM, TSeg);
						const double Lim = A.RaioBase + 0.65;
						if (D2 <= Lim * Lim)
						{
							const double HitZ = FMath::Lerp(Cabo.Z, Ponta.Z, TSeg);
							if (HitZ >= 0.15 && HitZ <= A.HTronco + 0.4)
							{
								const float CorteZ = FMath::Clamp(static_cast<float>(HitZ), 0.65f, A.HTronco - 0.35f);
								CortarArvore(A, CorteZ, DirLamina);
							}
						}
					}
				}
			}

			// 2b. Raios e lasers (L->raio / L->laser)
			auto TestarFeixe = [&](const dk::FeixeE* Fx)
			{
				if (!Fx || Fx->comp <= 0.5) return;
				const FVector Orig = DK::Dir(Fx->orig);
				const FVector Fim = Orig + DK::Dir(Fx->dir) * Fx->comp;
				const FVector DirF = DK::Dir(Fx->dir);
				for (FArvore& A : Arvores)
				{
					if (!A.bEmPe) continue;
					double TSeg = 0.0;
					const double D2 = DistSegPonto2D(Orig, Fim, A.BaseM, TSeg);
					const double Lim = A.RaioBase + 1.45;
					if (D2 <= Lim * Lim)
					{
						const double HitZ = FMath::Lerp(Orig.Z, Fim.Z, TSeg);
						if (HitZ >= -0.5 && HitZ <= A.HTotal + 0.5)
						{
							QuebrarArvore(A, FMath::Clamp(static_cast<float>(HitZ), 0.65f, A.HTronco * 0.68f), DirF, 1.6f);
						}
					}
				}
			};
			if (L->raio) TestarFeixe(L->raio.get());
			if (L->laser) TestarFeixe(L->laser.get());

			// 2c. Onda explosiva / explosão de transformação
			const bool bExplosao = (L->estado == dk::Est::onda && L->soltou) || (L->estado == dk::Est::transformando && L->t >= L->transHora() && L->t < L->transHora() + 0.45);
			if (bExplosao)
			{
				const FVector Orig = DK::Dir(L->pos);
				for (FArvore& A : Arvores)
				{
					if (!A.bEmPe) continue;
					const FVector Delta = A.BaseM - Orig;
					if (Delta.SizeSquared2D() <= 9.5 * 9.5)
					{
						QuebrarArvore(A, FMath::Clamp(A.HTronco * 0.24f, 0.8f, 2.8f), Delta.GetSafeNormal2D(), 1.5f);
					}
				}
			}

			// 2d. Lutador arremessado atravessando o coqueiro (velocidade > 8 m/s)
			if (L->estado == dk::Est::arremessado)
			{
				const FVector VelU = DK::Dir(L->vel);
				if (VelU.Size() > 8.0)
				{
					const FVector PosU = DK::Dir(L->pos);
					for (FArvore& A : Arvores)
					{
						if (!A.bEmPe) continue;
						const double Lim = A.RaioBase + 1.15;
						if (FVector::DistSquared2D(PosU, A.BaseM) <= Lim * Lim && PosU.Z < A.HTotal)
						{
							QuebrarArvore(A, FMath::Clamp(static_cast<float>(PosU.Z) + 0.9f, 0.7f, A.HTronco * 0.70f), VelU, 1.35f);
						}
					}
				}
			}
			// 2f. Colisão sólida dos coqueiros (e tocos) com os lutadores: impede atravessar o tronco
			if (L->estado != dk::Est::cine)
			{
				for (const FArvore& A : Arvores)
				{
					const float H = A.bEmPe ? A.HTronco : A.TocoZ;
					if (H <= 0.1f || L->pos.y >= static_cast<double>(H) + 0.25) continue;
					const float ZAtual = FMath::Clamp(static_cast<float>(L->pos.y), 0.f, H);
					const FVector Centro = A.BaseM + CentroTronco(A, ZAtual);
					const double Dx = L->pos.x - Centro.X;
					const double Dz = L->pos.z - Centro.Y;
					const double MinDist = static_cast<double>(RaioTronco(A, ZAtual)) + 0.60;
					const double Dist2 = Dx * Dx + Dz * Dz;
					if (Dist2 < MinDist * MinDist)
					{
						const double Dist = FMath::Sqrt(Dist2);
						const double Nx = Dist > 1e-4 ? Dx / Dist : 1.0;
						const double Nz = Dist > 1e-4 ? Dz / Dist : 0.0;
						L->pos.x = Centro.X + Nx * MinDist;
						L->pos.z = Centro.Y + Nz * MinDist;
						const double Vn = L->vel.x * Nx + L->vel.z * Nz;
						if (Vn < 0.0) { L->vel.x -= Nx * Vn; L->vel.z -= Nz * Vn; }
					}
				}
			}
		}

		// 2e. Projéteis (bolas de fogo, rajadas, esferas, lasers)
		for (const dk::Projetil& Pr : P.projeteis)
		{
			const FVector PosA = DK::Dir(Pr.antes);
			const FVector PosB = DK::Dir(Pr.pos);
			const FVector VelP = DK::Dir(Pr.vel);
			const double LimExtra = 1.05 + Pr.bola * 0.55;
			for (FArvore& A : Arvores)
			{
				if (!A.bEmPe) continue;
				double TSeg = 0.0;
				const double D2 = DistSegPonto2D(PosA, PosB, A.BaseM, TSeg);
				const double Lim = A.RaioBase + LimExtra;
				if (D2 <= Lim * Lim)
				{
					const double HitZ = FMath::Lerp(PosA.Z, PosB.Z, TSeg);
					if (HitZ >= -0.3 && HitZ <= A.HTotal + 0.5)
					{
						QuebrarArvore(A, FMath::Clamp(static_cast<float>(HitZ), 0.65f, A.HTronco * 0.70f), VelP, Pr.bola > 0.2 ? 1.55f : 1.15f);
					}
				}
			}
		}
	}

	// 3. Simula peças caídas (metade superior tombando + toras voando)
	for (int32 i = Caidas.Num() - 1; i >= 0; i--)
	{
		FCaida& C = Caidas[i];
		UProceduralMeshComponent* M = CompsCaidas[C.CompIdx];
		C.Idade += Dt;
		if (!C.bDorme && Dt > 0.f)
		{
			const int32 Passos = FMath::Clamp(FMath::CeilToInt32(Dt * 90.f), 1, 6);
			for (int32 k = 0; k < Passos && !C.bDorme; k++) SimularCaida(C, Dt / Passos);
		}
		else if (C.bDorme && (C.Parado += Dt) > 10.f)
		{
			C.P.Z -= Dt * (0.22 + C.Raio * 0.22);
			if (C.P.Z < -C.Raio * 1.5 - 0.5) { LiberarCaida(i); continue; }
		}
		M->SetWorldLocationAndRotation(C.P * 100.0, C.Q);
		bool bTampa = Visao.Tampa(C.P, C.Raio * 0.5); if (Visao.bAtiva) for (int32 k = 0; k < C.Apoios.Num() && !bTampa; k++) bTampa = Visao.Tampa(C.P + C.Q.RotateVector(C.Apoios[k]), 0.8); // é comprida: valem também as pontas
		const bool bSome = Visao.Some(C.Some, bTampa) || bLonge;
		if (M->IsVisible() == bSome) M->SetVisibility(!bSome);
	}

	// 4. Folhas individuais voando no vento + pólen dourado atmosférico
	AtualizarFolhas(Dt, bLonge || Visao.bForte); // no Ultimate, nem folha passa na frente da câmera
	AtualizarPolen(Dt, bLonge || Visao.bForte);
}
