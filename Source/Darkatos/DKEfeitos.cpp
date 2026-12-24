#include "DKEfeitos.h"
#include "DKPonte.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

ADKEfeitos::ADKEfeitos()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>("Raiz");
	for (int32 i = 0; i < 4; i++)
	{
		UPointLightComponent* L = CreateDefaultSubobject<UPointLightComponent>(*FString::Printf(TEXT("Luz%d"), i));
		L->SetupAttachment(RootComponent); L->SetCastShadows(false); L->SetAttenuationRadius(1200.f); L->SetIntensity(0.f); L->SetVisibility(false);
		Luzes.Add(L); LuzForca.Add(0.f);
	}
}

UStaticMeshComponent* ADKEfeitos::Peca(UStaticMesh* M, UMaterialInterface* Mat)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(RootComponent); C->SetStaticMesh(M); C->SetMaterial(0, Mat);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetCastShadow(false); C->SetVisibility(false);
	C->RegisterComponent();
	return C;
}

void ADKEfeitos::BeginPlay()
{
	Super::BeginPlay();
	auto Mat = [](const TCHAR* N) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materiais/%s.%s"), N, N)); };
	auto Forma = [](const TCHAR* N) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), N, N)); };
	UStaticMesh* Esfera = Forma(TEXT("Sphere")); UStaticMesh* Cubo = Forma(TEXT("Cube")); UStaticMesh* Cilindro = Forma(TEXT("Cylinder"));
	UMaterialInterface* Mats[Formas] = { Mat(TEXT("M_Energia")), Mat(TEXT("M_Casca")), Mat(TEXT("M_Poeira")), Mat(TEXT("M_Rocha")), Mat(TEXT("M_Energia")), Mat(TEXT("M_Poeira")) };
	UStaticMesh* Malhas[Formas] = { Esfera, Esfera, Esfera, Cubo, Cilindro, Esfera };
	for (int32 f = 0; f < Formas; f++) for (int32 i = 0; i < PorForma; i++)
	{
		FDKParte P;
		if (Mats[f]) P.Mat = UMaterialInstanceDynamic::Create(Mats[f], this);
		P.C = Peca(Malhas[f], P.Mat);
		Partes.Add(P);
	}
	if (UMaterialInterface* M = Mat(TEXT("M_Treva"))) MatTreva = UMaterialInstanceDynamic::Create(M, this);
	for (int32 i = 0; i < MaxTiros; i++) { UMaterialInstanceDynamic* M = Mats[Energia] ? UMaterialInstanceDynamic::Create(Mats[Energia], this) : nullptr; MatBolas.Add(M); Bolas.Add(Peca(Esfera, M)); }
}

void ADKEfeitos::Por(EForma F, const FVector& Onde, const FRotator& Giro, const FVector& De, const FVector& Ate, float Dura, const FLinearColor& Cor, float Forca, const FVector& Vel, float Cai)
{
	const int32 k = F * PorForma + Vez[F];
	Vez[F] = (Vez[F] + 1) % PorForma;
	if (!Partes.IsValidIndex(k)) return;
	FDKParte& P = Partes[k];
	P.De = De; P.Ate = Ate; P.Dura = Dura; P.T = 0.f; P.Forca = Forca; P.Vel = Vel; P.Cai = Cai;
	P.C->SetWorldLocationAndRotation(Onde, Giro); P.C->SetWorldScale3D(De.ComponentMax(FVector(0.001))); P.C->SetVisibility(true);
	if (P.Mat) { P.Mat->SetVectorParameterValue("Cor", Cor); P.Mat->SetScalarParameterValue("Forca", Forca); }
}

void ADKEfeitos::Puff(const FVector& Onde, const FVector& Vel, const FLinearColor& Cor, float De, float Ate, float Dura, float Forca) { Por(Poeira, Onde, FRotator::ZeroRotator, FVector(De), FVector(Ate), Dura, Cor, Forca, Vel); }

void ADKEfeitos::Labareda(const FVector& Onde, float Raio, const FVector& Vel, int32 Quantas)
{
	for (int32 i = 0; i < Quantas; i++)
	{
		const float S = Raio * FMath::FRandRange(0.7f, 1.2f);
		Por(Fogo, Onde + FMath::VRand() * Raio * FMath::FRandRange(20.f, 80.f), FRotator::ZeroRotator, FVector(S), FVector(S * 0.3f), FMath::FRandRange(0.2f, 0.42f), FLinearColor(FMath::FRandRange(6.f, 12.f), FMath::FRandRange(1.f, 2.4f), 0.15f), 0.5f, Vel * 0.1f + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(1.f, 3.f)) * 100.f);
	}
}

void ADKEfeitos::Luz(const FVector& Onde, const FLinearColor& Cor, float Forca)
{
	UPointLightComponent* L = Luzes[VezLuz];
	L->SetWorldLocation(Onde + FVector(0, 0, 30)); L->SetLightColor(Cor); L->SetVisibility(true); LuzForca[VezLuz] = Forca;
	VezLuz = (VezLuz + 1) % Luzes.Num();
}

void ADKEfeitos::Soltar(dk::Fx Qual, const FVector& Onde, const FVector& Ate, const FLinearColor& Cor, float Tam, float Outro)
{
	const FRotator Reto = FRotator::ZeroRotator; const FLinearColor Terra(0.36f, 0.25f, 0.15f), Branco = FLinearColor::White;
	auto Traco = [&](const FVector& A, const FVector& B, float Grosso, float Dura) { const FVector D = B - A; if (D.Size() > 1.f) Por(Risco, (A + B) * 0.5f, FRotationMatrix::MakeFromZ(D).Rotator(), FVector(Grosso, Grosso, D.Size() / 100.f), FVector(0.005f, 0.005f, D.Size() / 100.f), Dura, Cor, 30.f); };
	auto Fagulhas = [&](int32 N, float Raio, float Dura) { for (int32 i = 0; i < N; i++) { const FVector D = FMath::VRand(); Traco(Onde + D * Raio * 15.f, Onde + D * Raio * FMath::FRandRange(50.f, 110.f), 0.02f + Raio * 0.012f, Dura); } };
	switch (Qual)
	{
	case dk::Fx::Impacto:
		Por(Energia, Onde, Reto, FVector(0.15f + Tam * 0.3f), FVector(0.03f), 0.12f, Branco, 12.f);
		Por(Casca, Onde, Reto, FVector(0.2f), FVector(0.5f + Tam * 1.5f), 0.2f, Cor, 9.f);
		if (Tam > 0.2f) { Fagulhas(FMath::Clamp(FMath::RoundToInt32(4 + Tam * 6), 4, 12), 0.6f + Tam, 0.16f); Luz(Onde, Cor, Tam); }
		break;
	case dk::Fx::Onda: Por(Casca, Onde, Reto, FVector(Tam * 0.2f), FVector(Tam * 2.f), FMath::Max(Outro, 0.2f), Cor, Cor.GetLuminance() > 0.6f ? 1.5f : 6.f); break; // a branca é a barreira do som
	case dk::Fx::Explosao:
		Por(Energia, Onde, Reto, FVector(Tam * 0.5f), FVector(Tam * 1.1f), 0.22f, Cor, 5.f); Por(Casca, Onde, Reto, FVector(Tam * 0.5f), FVector(Tam * 3.2f), 0.4f, Cor, 6.f);
		for (int32 i = 0; i < 6; i++) Puff(Onde + FMath::VRand() * Tam * 25.f, FMath::VRand() * Tam * 120.f, Terra * 0.7f, Tam * 0.4f, Tam * 1.3f, FMath::FRandRange(0.5f, 0.9f), 0.45f);
		Luz(Onde, Cor, Tam * 2.f); break;
	case dk::Fx::Po:
		for (int32 i = 0, N = FMath::Clamp(FMath::RoundToInt32(3 + Tam * 3), 3, 12); i < N; i++) { const float G = i * UE_TWO_PI / N + FMath::FRand(); Puff(FVector(Onde.X, Onde.Y, FMath::Max(Onde.Z, 10.f)), FVector(FMath::Cos(G), FMath::Sin(G), 0.25f) * (120.f + Tam * 130.f), Terra, 0.2f + Tam * 0.1f, 0.6f + Tam * 0.4f, FMath::FRandRange(0.5f, 0.9f), 0.35f); }
		break;
	case dk::Fx::Pedra: for (int32 i = 0; i < FMath::Min(FMath::RoundToInt32(Outro), 14); i++) { const float S = FMath::FRandRange(0.06f, 0.2f) * FMath::Max(Tam, 0.6f); Por(Pedra, Onde, FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0), FVector(S), FVector(S * 0.6f), 1.f, Branco, 1.f, FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(0.8f, 1.8f)) * 450.f, 1500.f); } break;
	case dk::Fx::Quebrar: // Onde = meio da pedra, Tam = raio, Outro = altura
		for (int32 i = 0; i < 26; i++) { const float S = FMath::FRandRange(0.15f, 0.4f) * Tam; Por(Pedra, Onde + FVector(FMath::FRandRange(-1.f, 1.f) * Tam, FMath::FRandRange(-1.f, 1.f) * Tam, FMath::FRandRange(-0.5f, 0.5f) * Outro) * 90.f, FRotator(FMath::FRand() * 360.f, FMath::FRand() * 360.f, 0), FVector(S), FVector(S * 0.7f), 1.6f, Branco, 1.f, FMath::VRand() * 700.f + FVector(0, 0, 400.f), 1500.f); }
		for (int32 i = 0; i < 8; i++) Puff(Onde + FMath::VRand() * Tam * 80.f, FMath::VRand() * 250.f, Terra, Tam * 0.7f, Tam * 2.f, FMath::FRandRange(0.8f, 1.4f), 0.5f);
		break;
	case dk::Fx::Sumico: Por(Casca, Onde + FVector(0, 0, 90), Reto, FVector(0.8f, 0.8f, 2.f), FVector(0.1f, 0.1f, 2.6f), 0.22f, Cor, 10.f); for (int32 i = 0; i < 5; i++) { const FVector P = Onde + FVector(FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(-40.f, 40.f), FMath::FRandRange(10.f, 160.f)); Traco(P, P + FVector(0, 0, 90), 0.02f, 0.2f); } break;
	case dk::Fx::Corte: { const FVector D = FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), FMath::Sin(Outro)).GetSafeNormal() * Tam * 60.f; Traco(Onde - D, Onde + D, 0.06f, 0.2f); Luz(Onde, Cor, 1.f); break; }
	case dk::Fx::Faiscas: Fagulhas(FMath::Clamp(FMath::RoundToInt32(3 + Outro * 2), 3, 14), Tam, 0.18f); break;
	case dk::Fx::Relampago: // risco quebrado; Tam = grossura em metros, Outro = duração
	{
		const int32 N = FMath::Clamp(FMath::RoundToInt32(FVector::Dist(Onde, Ate) / 60.0), 2, 5); FVector A = Onde;
		for (int32 i = 1; i <= N; i++) { const FVector B = FMath::Lerp(Onde, Ate, i / double(N)) + (i < N ? FMath::VRand() * FVector::Dist(Onde, Ate) * 0.07 : FVector::ZeroVector); Traco(A, B, Tam, Outro); A = B; }
		break;
	}
	case dk::Fx::OlhosGolpe: Traco(Onde, Ate, 0.07f, 0.18f); break;
	case dk::Fx::FogoGolpe: Por(Energia, Onde, Reto, FVector(0.4f), FVector(Tam), 0.25f, FLinearColor(1.f, 0.35f, 0.05f), 4.f); Labareda(Onde, Tam * 0.7f, FVector::ZeroVector, 14); Luz(Onde, FLinearColor(1.f, 0.35f, 0.05f), 2.f); break;
	case dk::Fx::GeloQuebra: for (int32 i = 0; i < 16; i++) Por(Energia, Onde + FMath::VRand() * 50.f, Reto, FVector(FMath::FRandRange(0.05f, 0.14f)), FVector(0.02f), 0.7f, FLinearColor(0.4f, 0.8f, 1.f), 1.5f, FMath::VRand() * 350.f + FVector(0, 0, 200), 900.f); break;
	case dk::Fx::Clarao: Clarao = FMath::Max(Clarao, Tam); break;
	default: break;
	}
}

void ADKEfeitos::Atualizar(float Dt)
{
	const APlayerController* PC = GetWorld()->GetFirstPlayerController(); const FVector Olho = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector(1e9);
	for (int32 k = 0; k < Partes.Num(); k++)
	{
		FDKParte& P = Partes[k];
		if (P.Dura <= 0.f) continue;
		P.T += Dt; const float U = P.T / P.Dura;
		if (U >= 1.f) { P.Dura = 0.f; P.C->SetVisibility(false); continue; }
		P.Vel.Z -= P.Cai * Dt; FVector L = P.C->GetComponentLocation() + P.Vel * Dt;
		if (P.Cai > 0.f && L.Z < 4.f) { L.Z = 4.f; P.Vel *= 0.4f; P.Vel.Z = FMath::Abs(P.Vel.Z); }
		P.C->SetWorldLocation(L); P.C->SetWorldScale3D(FMath::Lerp(P.De, P.Ate, FMath::Sqrt(U)).ComponentMax(FVector(0.001)));
		// bola em que a câmera está entrando some, senão ela pinta a tela inteira
		const float Longe = k / PorForma == Risco ? 1.f : FMath::Clamp((FVector::Dist(L, Olho) - P.C->GetComponentScale().GetMax() * 50.f) / 150.f, 0.f, 1.f);
		if (P.Mat) P.Mat->SetScalarParameterValue("Forca", P.Forca * (1.f - U) * Longe);
	}
	for (int32 i = 0; i < Luzes.Num(); i++) { LuzForca[i] *= FMath::Exp(-Dt * 9.f); const bool bAcesa = LuzForca[i] > 0.02f; Luzes[i]->SetVisibility(bAcesa); if (bAcesa) Luzes[i]->SetIntensity(LuzForca[i] * 10000.f); }
}

void ADKEfeitos::Tiros(const dk::Partida& P)
{
	for (int32 i = 0; i < Bolas.Num(); i++)
	{
		const bool bTem = i < static_cast<int32>(P.projeteis.size());
		Bolas[i]->SetVisibility(bTem);
		if (!bTem) continue;
		const dk::Projetil& T = P.projeteis[i]; dk::V Onde = T.antes; Onde.rumo(T.pos, P.entre);
		const float R = T.bola > 0 ? (T.fogo ? 0.3f + T.bola * 0.5f : 0.3f + T.bola * 0.35f) : T.fogo ? 0.24f : T.laser ? 0.05f : 0.16f;
		Bolas[i]->SetWorldLocationAndRotation(DK::Lugar(Onde), FRotationMatrix::MakeFromX(DK::Dir(T.vel)).ToQuat());
		Bolas[i]->SetWorldScale3D(FVector(T.fogo ? R * 2.f : T.laser ? 1.6f : R * 5.f, R * 2.f, R * 2.f));
		const bool bPreta = !T.fogo && DK::Preta(T.de->cfg.corRaio); Bolas[i]->SetMaterial(0, bPreta ? MatTreva : MatBolas[i]);
		if (MatBolas[i]) { MatBolas[i]->SetVectorParameterValue("Cor", T.fogo ? FLinearColor(1.f, 0.3f, 0.04f) : DK::Cor(T.de->cfg.corRaio)); MatBolas[i]->SetScalarParameterValue("Forca", T.bola > 0 ? 3.f : T.fogo ? 6.f : 40.f); }
		if (T.fogo && P.gelo <= 0) Labareda(DK::Lugar(Onde), R, DK::Dir(T.vel) * 100.0, T.bola > 0 ? 2 : 1);
	}
}

void ADKEfeitos::Limpar() { for (FDKParte& P : Partes) { P.Dura = 0.f; P.C->SetVisibility(false); } for (float& F : LuzForca) F = 0.f; Clarao = 0.f; }
