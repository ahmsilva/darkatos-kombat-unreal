#include "DKSom.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundWave.h"

namespace { constexpr float VolEfeito = 0.55f, VolVoz = 1.1f; }

void UDKSom::Preparar(UObject* Mundo)
{
	Onde = Mundo;
	FString S; TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Dados/sons.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) || !J) { UE_LOG(LogTemp, Error, TEXT("Não consegui ler sons.json")); return; }
	for (const auto& P : J->GetObjectField(TEXT("sons"))->Values) Sons.Add(FString(P.Key), static_cast<int32>(P.Value->AsNumber()));
	for (const auto& P : J->GetObjectField(TEXT("lacos"))->Values) Lacos.Add(FString(P.Key), static_cast<float>(P.Value->AsNumber()));
	for (const auto& Q : J->GetObjectField(TEXT("falas"))->Values)
		for (const auto& P : Q.Value->AsObject()->Values)
		{
			const TSharedPtr<FJsonObject> O = P.Value->AsObject(); FRegra R;
			R.Chance = O->GetNumberField(TEXT("chance")); R.Prio = O->GetIntegerField(TEXT("prio")); R.Espera = O->GetNumberField(TEXT("espera"));
			Falas.FindOrAdd(FString(Q.Key)).Add(FString(P.Key), R);
		}
}

double UDKSom::Agora() const { return Onde && Onde->GetWorld() ? Onde->GetWorld()->GetRealTimeSeconds() : 0.0; }

USoundBase* UDKSom::Abrir(const FString& Nome)
{
	if (const TObjectPtr<USoundBase>* A = Abertos.Find(Nome)) return *A;
	const FString Pacote = TEXT("/Game/Sons/") + Nome;
	USoundBase* S = FPackageName::DoesPackageExist(Pacote) ? LoadObject<USoundBase>(nullptr, *(Pacote + TEXT(".") + Nome)) : nullptr;
	Abertos.Add(Nome, S);
	return S;
}

TArray<USoundBase*> UDKSom::Versoes(const FString& Nome)
{
	TArray<USoundBase*> L;
	if (USoundBase* S = Abrir(Nome)) L.Add(S);
	for (int32 i = 1; i < 9; i++) { if (USoundBase* S = Abrir(FString::Printf(TEXT("%s_%d"), *Nome, i))) L.Add(S); else break; }
	return L;
}

void UDKSom::Tocar(const FString& Nome)
{
	const double T = Agora();
	if (const float* Dura = Lacos.Find(Nome)) // som contínuo: segue enquanto for pedido
	{
		FimLaco.Add(Nome, T + *Dura);
		TObjectPtr<UAudioComponent>& C = Tocando.FindOrAdd(Nome);
		if (C && C->IsPlaying() && C->GetPlayState() != EAudioComponentPlayState::FadingOut) return;
		USoundBase* S = Abrir(Nome + TEXT("_laco"));
		if (USoundWave* W = Cast<USoundWave>(S)) W->bLooping = true;
		if (C) C->Stop();
		C = S ? UGameplayStatics::CreateSound2D(Onde, S, VolEfeito * Volume(), 1.f, 0.f, nullptr, false, false) : nullptr;
		if (C) C->FadeIn(0.05f, 1.f, S->GetDuration() < 100.f ? FMath::FRand() * S->GetDuration() : 0.f);
		return;
	}
	const int32* Quantos = Sons.Find(Nome);
	if (!Quantos || T - Quando.FindOrAdd(Nome, -9.0) < 0.04) return; // dois iguais no mesmo instante só somam volume
	Quando[Nome] = T;
	int32 i = FMath::RandRange(0, *Quantos - 1);
	int32& U = Ultimo.FindOrAdd(Nome, -1);
	if (*Quantos > 1 && i == U) i = (i + 1) % *Quantos;
	U = i;
	if (USoundBase* S = Abrir(FString::Printf(TEXT("%s_%d"), *Nome, i + 1))) UGameplayStatics::PlaySound2D(Onde, S, VolEfeito * Volume(), Nome == TEXT("gongo") ? 1.f : FMath::FRandRange(0.95f, 1.05f));
}

void UDKSom::Tick()
{
	const double T = Agora();
	for (auto& P : Tocando) if (P.Value && P.Value->IsPlaying() && P.Value->GetPlayState() != EAudioComponentPlayState::FadingOut && T > FimLaco.FindRef(P.Key)) P.Value->FadeOut(0.15f, 0.f);
}

void UDKSom::Calar()
{
	for (auto& P : Tocando) if (P.Value) P.Value->Stop();
	FimAbafado = -9.0; CalarVozes();
}

void UDKSom::CalarVozes()
{
	for (auto& P : Boca) if (P.Value) P.Value->Stop();
	for (auto& P : Vozes) P.Value.Fim = -1.0;
}

float UDKSom::DuracaoFala(const FString& Quem, const FString& Rival, const FString& Evento)
{
	const FString Dele = Evento + TEXT("_") + Rival; const TMap<FString, FRegra>* F = Falas.Find(Quem); TArray<USoundBase*> L;
	if (F && F->Contains(Dele)) L = Versoes(Quem + TEXT("_") + Dele);
	if (!L.Num()) L = Versoes(Quem + TEXT("_") + Evento);
	float D = 0.f; for (const USoundBase* S : L) D = FMath::Max(D, S->GetDuration());
	return D;
}

float UDKSom::RestaFala(const FString& Quem) const { const FVoz* V = Vozes.Find(Quem); return V ? FMath::Max(0.0, V->Fim - Agora()) : 0.f; }

bool UDKSom::Dizer(const FString& Quem, const FString& Evento, const FRegra& R)
{
	const TArray<USoundBase*> L = Versoes(Quem + TEXT("_") + Evento);
	if (!L.Num()) return false;
	FVoz& V = Vozes.FindOrAdd(Quem); const double T = Agora(); const bool bFalando = T < V.Fim;
	if (bFalando && R.Prio <= V.Prio && !(R.Prio == V.Prio && R.Prio >= 3)) return false;
	if (T - (V.Ultima.Contains(Evento) ? V.Ultima[Evento] : -99.0) < R.Espera || FMath::FRand() > R.Chance) return false;
	// "Olha bem pra mim..." e "QUEIMA!" são uma frase só: a segunda espera a primeira acabar, se faltar pouco
	const bool bContinua = (Evento == TEXT("raio_fogo") && V.Evento == TEXT("raio_carga")) || (Evento == TEXT("habilidade_acerto") && V.Evento == TEXT("habilidade"));
	const double Resta = bFalando && bContinua ? V.Fim - T : 0.0, Emenda = Resta < 0.7 ? Resta : 0.0;
	V.Ultima.Add(Evento, T);
	int32& Vez = V.Vez.FindOrAdd(Evento, FMath::RandRange(0, L.Num() - 1)); Vez = (Vez + 1) % L.Num();
	TObjectPtr<UAudioComponent>& C = Boca.FindOrAdd(Quem);
	if (Emenda <= 0.0 && C) C->Stop();
	C = UGameplayStatics::CreateSound2D(Onde, L[Vez], VolVoz, 1.f, 0.f, nullptr, false, false);
	if (Emenda > 0.0 && Onde && C) { FTimerHandle H; TWeakObjectPtr<UAudioComponent> W = C; Onde->GetWorld()->GetTimerManager().SetTimer(H, FTimerDelegate::CreateLambda([W] { if (W.IsValid()) W->Play(); }), static_cast<float>(Emenda), false); }
	else if (C) C->Play();
	V.Evento = Evento; V.Prio = R.Prio; V.Fim = T + Emenda + L[Vez]->GetDuration();
	return true;
}

bool UDKSom::Falar(const FString& Quem, const FString& Rival, const FString& Evento)
{
	const TMap<FString, FRegra>* F = Falas.Find(Quem);
	if (!F) return false;
	// a fala feita para este rival, se existir; senão a comum
	const FString Dele = Evento + TEXT("_") + Rival;
	if (const FRegra* R = F->Find(Dele)) if (!(Evento == TEXT("provocacao") && FMath::FRand() < 0.4f) && Versoes(Quem + TEXT("_") + Dele).Num()) return Dizer(Quem, Dele, *R);
	const FRegra* R = F->Find(Evento);
	return R && Dizer(Quem, Evento, *R);
}

void UDKSom::Narrar(const FString& Evento)
{
	FRegra R; R.Prio = 3;
	Dizer(TEXT("narrador"), Evento, R);
}

float UDKSom::DuracaoNarrador(const FString& Evento)
{
	USoundBase* S = Abrir(TEXT("narrador_") + Evento);
	return S ? S->GetDuration() : 0.f;
}
