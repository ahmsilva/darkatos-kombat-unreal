#include "DKPacotes.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void UDKPacotes::Ler()
{
	auto Acha = [](const TCHAR* Pasta, const TCHAR* Nome, TArray<TObjectPtr<UNiagaraSystem>>& Onde)
	{
		const FString Pacote = FString(Pasta) + Nome; if (!FPackageName::DoesPackageExist(Pacote)) return;
		if (UNiagaraSystem* S = LoadObject<UNiagaraSystem>(nullptr, *(Pacote + TEXT(".") + Nome))) Onde.Add(S);
	};
	const TCHAR* Fogo = TEXT("/Game/Vefects/Free_Fire/Shared/Particles/"); const TCHAR* Tinta = TEXT("/Game/Vefects/Easy_Impact_Frames/VFX/Frames/Particles/");
	Fogos.Reset(); Quadros.Reset(); for (const TCHAR* N : { TEXT("NS_Fire_Floor_01"), TEXT("NS_Fire_Floor_02") }) Acha(Fogo, N, Fogos);
	for (const TCHAR* N : { TEXT("NS_Impact_Frame_Advanced_01_Always"), TEXT("NS_Impact_Frame_Advanced_04_Always") }) Acha(Tinta, N, Quadros);
}

UNiagaraComponent* UDKPacotes::Soltar(UNiagaraSystem* Qual, const FVector& P, float Escala, float Dura, float Some)
{
	if (Pecas.Num() >= MaxPecas) Tirar(0);
	UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Qual, P, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), FVector(Escala), false, false, ENCPoolMethod::None, false); if (!C) return nullptr;
	C->SetAllowScalability(false); FVivo V; V.Dura = Dura; V.Some = Some; Pecas.Add(C); Vivos.Add(V); return C;
}

void UDKPacotes::Tirar(int32 i)
{
	if (UNiagaraComponent* C = Pecas[i]) C->DestroyComponent();
	Pecas.RemoveAt(i); Vivos.RemoveAt(i);
}

void UDKPacotes::Queimar(const FVector& Chao, float Raio, float Dura)
{
	if (!Fogos.Num()) return;
	const int32 Volta = Raio >= 4.f ? 4 : Raio >= 3.f ? 3 : 2; const float Vira = FMath::FRandRange(0.f, UE_TWO_PI);
	for (int32 i = 0; i <= Volta; i++) // um no meio e os outros espalhados, menores, que apagam antes
	{
		const float A = Vira + UE_TWO_PI * (i + FMath::FRandRange(-0.25f, 0.25f)) / Volta, D = i ? Raio * 100.f * FMath::FRandRange(0.35f, 0.65f) : 0.f;
		UNiagaraComponent* C = Soltar(Fogos[i % Fogos.Num()], Chao + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 3.0), (i ? FMath::FRandRange(0.5f, 0.8f) : 1.f) * FMath::Clamp(0.55f + Raio * 0.15f, 0.8f, 1.6f), Dura * (i ? FMath::FRandRange(0.5f, 0.85f) : 1.f), 1.5f); if (!C) continue;
		if (i) for (const TCHAR* N : { TEXT("NE_Lights"), TEXT("NE_Heat") }) C->SetEmitterEnable(N, false); // só o do meio ilumina e entorta o ar: é o que pesa, e o ar entortado de vários, um por cima do outro, não se nota
		C->Activate(true);
	}
}

void UDKPacotes::Quadro(const FVector& P, const FVector& Olho)
{
	if (!Quadros.Num()) return;
	Desde = 0.f; const FVector D = P - Olho; const FVector Perto = Olho + D * FMath::Min(1.0, 3000.0 / FMath::Max(D.Size(), 1.0)); // a tinta tem 100 metros: de muito longe (as cenas no espaço) não encheria a tela
	UNiagaraComponent* C = Soltar(Quadros[Vez++ % Quadros.Num()], Perto, 1.f, DuraQuadro, 0.05f); if (!C) return;
	Vivos.Last().bQuadro = true; C->SetVariableFloat(TEXT("User.Lifetime"), DuraQuadro); C->Activate(true);
}

void UDKPacotes::Aquecer(const FVector& P)
{
	if (Pecas.Num()) return;
	for (UNiagaraSystem* S : Fogos) if (UNiagaraComponent* C = Soltar(S, P, 1.f, 1.f, 0.2f)) C->Activate(true);
	for (UNiagaraSystem* S : Quadros) if (UNiagaraComponent* C = Soltar(S, P, 1.f, 1.f, 0.2f)) { C->SetVariableFloat(TEXT("User.Lifetime"), 0.5f); C->Activate(true); }
	for (FVivo& V : Vivos) V.bEnsaio = true;
}

void UDKPacotes::Passo(float Dt)
{
	Desde += Dt; if (!Pecas.Num()) return;
	const float Mundo = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f, RitmoLuta = Mundo > 0.f ? FMath::Min(Dt / Mundo, 4.f) : 0.f;
	for (int32 i = Pecas.Num() - 1; i >= 0; i--)
	{
		FVivo& V = Vivos[i]; UNiagaraComponent* C = Pecas[i];
		if (V.bEnsaio) { V.T += Mundo; if (Dt > 0.f || !C || V.T > V.Dura + V.Some) Tirar(i); continue; } // anda com a luta parada e some assim que ela começa
		const float Ritmo = V.bQuadro && Dt > 0.f ? 1.f : RitmoLuta; V.T += V.bQuadro && Dt > 0.f ? Mundo : Dt; if (!C || V.T > V.Dura + V.Some) { Tirar(i); continue; }
		C->SetPaused(Ritmo <= 0.001f); if (Ritmo > 0.001f) C->SetCustomTimeDilation(Ritmo);
		if (!V.bApagou && V.T >= V.Dura) { V.bApagou = true; C->Deactivate(); } // para de nascer chama; as que existem terminam
	}
}

void UDKPacotes::Limpar() { while (Pecas.Num()) Tirar(Pecas.Num() - 1); Desde = 99.f; }
