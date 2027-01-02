#include "DKSom.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Sound/SoundSubmix.h"
#include "Sound/SoundWave.h"

/* volumes da mesa de som do original (MIX, em src/som.js); o que o navegador soma sozinho em cada compressor está em Mesa() */
namespace { constexpr float MixGeral = 0.6f, MixEfeitos = 0.62f, MixVozes = 1.1f, MixMusica = 2.3f, GanhoVoz = 1.9f, GanhoUltimate = 2.4f, EfeitosNaFala = 0.6f; }
namespace
{
/** o que quebra. Vao: a espera, em segundos, até outro igual poder tocar; Juntos: quantos iguais cabem ao mesmo tempo; Alcance: a quantos metros da câmera ele já perdeu metade do volume */
struct FTipoEstrago { const TCHAR* Nome; float Vao; int32 Juntos; float Volume, Alcance; };
const FTipoEstrago TiposEstrago[] = {
	{ TEXT("entulho"), 0.11f, 2, 0.45f, 14.f }, { TEXT("bloco"), 0.17f, 3, 0.62f, 22.f }, { TEXT("laje"), 0.45f, 2, 0.85f, 45.f }, { TEXT("parede"), 0.15f, 3, 0.8f, 32.f }, { TEXT("vidraca"), 0.24f, 2, 0.62f, 24.f },
	{ TEXT("lata"), 0.13f, 2, 0.72f, 22.f }, { TEXT("batida"), 0.30f, 2, 0.85f, 34.f }, { TEXT("estouro"), 0.35f, 2, 1.f, 70.f }, { TEXT("desmorona"), 1.6f, 2, 0.95f, 110.f } };
}

void UDKSom::Preparar(UObject* Mundo)
{
	Onde = Mundo;
	MesaGeral = Mesa(TEXT("Geral"), nullptr, true, -6, 6, 14, 2, 150, 2.19f); MesaEfeitos = Mesa(TEXT("Efeitos"), MesaGeral, true, -18, 12, 3, 8, 200, 4.8f, 900, 2.19f, -4);
	MesaVozes = Mesa(TEXT("Vozes"), MesaGeral, false, 0, 0, 1, 1, 1, 0); MesaMusica = Mesa(TEXT("Musica"), MesaGeral, false, 0, 0, 1, 1, 1, 0, 50, 2.6f, -3);
	FString S; TSharedPtr<FJsonObject> J;
	if (!FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Dados/sons.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S), J) || !J) { UE_LOG(LogTemp, Error, TEXT("Não consegui ler sons.json")); return; }
	for (const auto& P : J->GetObjectField(TEXT("sons"))->Values) Sons.Add(FString(P.Key), static_cast<int32>(P.Value->AsNumber()));
	for (const auto& P : J->GetObjectField(TEXT("lacos"))->Values) Lacos.Add(FString(P.Key), static_cast<float>(P.Value->AsNumber()));
	const TSharedPtr<FJsonObject>* G = nullptr; if (J->TryGetObjectField(TEXT("ganhos"), G)) for (const auto& P : (*G)->Values) Ganhos.Add(FString(P.Key), static_cast<float>(P.Value->AsNumber()));
	for (const auto& Q : J->GetObjectField(TEXT("falas"))->Values)
		for (const auto& P : Q.Value->AsObject()->Values)
		{
			const TSharedPtr<FJsonObject> O = P.Value->AsObject(); FRegra R;
			R.Chance = O->GetNumberField(TEXT("chance")); R.Prio = O->GetIntegerField(TEXT("prio")); R.Espera = O->GetNumberField(TEXT("espera"));
				O->TryGetStringField(TEXT("de"), R.De); const TArray<TSharedPtr<FJsonValue>>* Q2 = nullptr; if (O->TryGetArrayField(TEXT("quais"), Q2)) for (const auto& N : *Q2) R.Quais.Add(static_cast<int32>(N->AsNumber()));
			Falas.FindOrAdd(FString(Q.Key)).Add(FString(P.Key), R);
		}
	Estragos.SetNum(MaxEstragos); NoArEstragos.SetNum(MaxEstragos); for (const FTipoEstrago& E : TiposEstrago) for (int32 i = 1, N = Sons.FindRef(E.Nome); i <= N; i++) Abrir(FString::Printf(TEXT("%s_%d"), E.Nome, i)); Abrir(TEXT("escombros_laco")); Abrir(TEXT("chuva_laco")); // já carregados: o primeiro prédio que cai não engasga
}

double UDKSom::Agora() const { return Onde && Onde->GetWorld() ? Onde->GetWorld()->GetRealTimeSeconds() : 0.0; }

USoundBase* UDKSom::Abrir(const FString& Nome)
{
	if (const TObjectPtr<USoundBase>* A = Abertos.Find(Nome)) return *A;
	const FString Pacote = TEXT("/Game/Sons/") + Nome;
	USoundBase* S = FPackageName::DoesPackageExist(Pacote) ? LoadObject<USoundBase>(nullptr, *(Pacote + TEXT(".") + Nome)) : nullptr;
	if (USoundWave* W = Cast<USoundWave>(S)) { const bool bFala = Nome.StartsWith(TEXT("narrador_")) || Nome.StartsWith(TEXT("dedos_")) || Nome.StartsWith(TEXT("marcao_")) || Nome.StartsWith(TEXT("boris_")) || Nome.StartsWith(TEXT("raff_")) || Nome.StartsWith(TEXT("mario_")) || Nome.StartsWith(TEXT("roveda_")); W->SoundSubmixObject = (bFala ? MesaVozes : MesaEfeitos).Get(); }
	Abertos.Add(Nome, S);
	return S;
}

TArray<USoundBase*> UDKSom::Versoes(const FString& Nome)
{
	TArray<USoundBase*> L;
	if (USoundBase* S = Abrir(Nome)) L.Add(S);
	const bool bVoz = Falas.Contains(Nome.Left(Nome.Find(TEXT("_")))); // na voz pode faltar uma do meio: cada um grava as que quiser
	for (int32 i = 1; i < 9; i++) { if (USoundBase* S = Abrir(FString::Printf(TEXT("%s_%d"), *Nome, i))) L.Add(S); else if (!bVoz) break; }
	return L;
}

TArray<USoundBase*> UDKSom::Gravacoes(const FString& Quem, const FString& Evento, const FRegra& R)
{
	TArray<USoundBase*> Dele = Versoes(Quem + TEXT("_") + Evento); if (R.De.IsEmpty() ? !R.Quais.Num() : Dele.Num() > 0) return Dele; // a gravação feita para o momento vale mais que a emprestada
	const FString& Nome = R.De.IsEmpty() ? Evento : R.De;
	TArray<USoundBase*> L; for (const int32 i : R.Quais) if (USoundBase* S = Abrir(i ? FString::Printf(TEXT("%s_%s_%d"), *Quem, *Nome, i) : Quem + TEXT("_") + Nome)) L.Add(S); // 0: a que não tem número
	return L.Num() || !R.De.IsEmpty() ? L : Dele;
}

int32 UDKSom::FSaco::Tirar(int32 Quantos)
{
	if (!Restam.Num()) { for (int32 k = 0; k < Quantos; k++) Restam.Add(k); for (int32 k = Quantos - 1; k > 0; k--) Restam.Swap(k, FMath::RandRange(0, k)); if (Quantos > 1 && Restam.Last() == Ultima) Restam.Swap(0, Quantos - 1); }
	return Ultima = Restam.Pop();
}

void UDKSom::Tocar(const FString& Nome)
{
	if (bMudo) return; const double T = Agora();
	if (const float* Dura = Lacos.Find(Nome)) // som contínuo: segue enquanto for pedido
	{
		FimLaco.Add(Nome, T + *Dura);
		TObjectPtr<UAudioComponent>& C = Tocando.FindOrAdd(Nome);
		if (C && C->IsPlaying() && C->GetPlayState() != EAudioComponentPlayState::FadingOut) return;
		FString Base = Nome; const float Volume = Base.RemoveFromEnd(TEXT("_fundo")) ? 0.4f : 1.f; // "_fundo": o mesmo laço, baixo, para segurar uma cena inteira sem cobrir o resto
		USoundBase* S = Abrir(Base + TEXT("_laco"));
		if (USoundWave* W = Cast<USoundWave>(S)) W->bLooping = true;
		if (C) C->Stop();
		C = S ? UGameplayStatics::CreateSound2D(Onde, S, Volume, 1.f, 0.f, nullptr, false, false) : nullptr;
		if (C) C->FadeIn(0.05f, 1.f, S->GetDuration() < 100.f ? FMath::FRand() * S->GetDuration() : 0.f);
		return;
	}
	if (Nome == TEXT("astro_terra") || Nome == TEXT("astro_planeta")) FimAbafado = -9.0; // o silêncio de antes acaba de uma vez: voltando aos poucos, ele comia o golpe da explosão
	const int32* Quantos = Sons.Find(Nome);
	const double Vao = Nome == TEXT("explosao") || Nome == TEXT("brasa_explosao") || Nome == TEXT("brasa_forte") || Nome == TEXT("brasa_coluna") || Nome == TEXT("pouso") || Nome == TEXT("pouso_forte") ? 0.1 : Nome == TEXT("estrondo") || Nome == TEXT("tremor") ? 0.22 : 0.04; // os compridos e de poucas gravações, um em cima do outro, viravam metralhadora
	if (!Quantos || T - Quando.FindOrAdd(Nome, -9.0) < Vao) return; // dois iguais no mesmo instante só somam volume
	if (Nome == TEXT("menu") && T - FMath::Max(Quando.FindRef(TEXT("volta")), Quando.FindRef(TEXT("escolhe"))) < 0.1 && (Quando.Contains(TEXT("volta")) || Quando.Contains(TEXT("escolhe")))) return; // o foco que muda sozinho depois de confirmar ou voltar
	Quando[Nome] = T;
	FSaco& Saco = Sacos.FindOrAdd(Nome); const int32 i = Saco.Tirar(*Quantos);
	const bool bSoco = Nome.StartsWith(TEXT("punho")), bFixo = Nome == TEXT("brasa_sobe") || Nome == TEXT("menu") || Nome == TEXT("escolhe") || Nome == TEXT("volta") || Nome == TEXT("gongo") || Nome.StartsWith(TEXT("flash_")) || Nome.StartsWith(TEXT("tempestade_")) || Nome.StartsWith(TEXT("astro_")) || Nome.StartsWith(TEXT("lenda_"));
	if (USoundBase* S = Abrir(FString::Printf(TEXT("%s_%d"), *Nome, i + 1))) UGameplayStatics::PlaySound2D(Onde, S, bSoco ? FMath::FRandRange(0.86f, 1.f) : 1.f, bFixo ? 1.f : bSoco ? FMath::FRandRange(0.93f, 1.07f) : FMath::FRandRange(0.95f, 1.05f)); // no soco varia mais: mão nenhuma bate igual duas vezes
}

void UDKSom::Quebra(const FString& Que, float Forca, const FVector& P)
{
	const FTipoEstrago* E = nullptr; for (const FTipoEstrago& X : TiposEstrago) if (Que == X.Nome) { E = &X; break; }
	const int32 Quantos = Sons.FindRef(Que); if (bMudo || !E || Quantos < 1 || Estragos.Num() != MaxEstragos) return; Forca = FMath::Clamp(Forca, 0.f, 1.f);
	const double T = Agora(); const float Chega = Perto(P, E->Alcance), Alto = E->Volume * (0.35f + 0.65f * Forca) * Chega; if (Alto < 0.03f) return;
	FEstragoVez& V = VezEstragos.FindOrAdd(Que); if (T < V.Livre && (Alto < V.Alto * 1.6f || T < V.Quando + 0.05)) return; // na espera só entra um bem mais forte que o último
	int32 Vaga = -1, Fraco = -1, FracoIgual = -1, Iguais = 0; float Menos = 1e9f, MenosIgual = 1e9f;
	for (int32 i = 0; i < MaxEstragos; i++)
	{
		const FEstragoNoAr& Q = NoArEstragos[i]; if (T >= Q.Fim || !Estragos[i] || !Estragos[i]->IsPlaying()) { if (Vaga < 0) Vaga = i; continue; }
		const float Resta = Q.Alto * static_cast<float>((Q.Fim - T) / FMath::Max(0.05, Q.Fim - Q.Inicio)); if (Resta < Menos) { Menos = Resta; Fraco = i; } if (Q.Que == Que) { Iguais++; if (Resta < MenosIgual) { MenosIgual = Resta; FracoIgual = i; } } // o que está acabando já se ouve pouco
	}
	int32 i = Vaga; if (Iguais >= E->Juntos) { if (MenosIgual > Alto * 0.8f) return; i = FracoIgual; } else if (i < 0) { if (Menos > Alto * 0.8f) return; i = Fraco; }
	USoundBase* S = Abrir(FString::Printf(TEXT("%s_%d"), *Que, V.Saco.Tirar(Quantos) + 1)); if (!S) return;
	const float Tom = FMath::Lerp(1.12f, 0.90f, Forca) * FMath::FRandRange(0.93f, 1.07f), Volume = Alto * FMath::FRandRange(0.85f, 1.f); // o grande é mais grave
	TObjectPtr<UAudioComponent>& C = Estragos[i]; if (IsValid(C)) { C->Stop(); C->SetSound(S); C->SetVolumeMultiplier(Volume); C->SetPitchMultiplier(Tom); } else C = UGameplayStatics::CreateSound2D(Onde, S, Volume, Tom, 0.f, nullptr, false, false); if (!C) return;
	C->SetLowPassFilterEnabled(Chega < 0.9f); C->SetLowPassFilterFrequency(FMath::Lerp(1100.f, 18000.f, FMath::Pow(Chega, 0.8f))); C->Play(); // o ar come o agudo de quem está longe
	V.Alto = Alto; V.Quando = T; V.Livre = T + E->Vao * FMath::FRandRange(0.7f, 1.6f); FEstragoNoAr& Q = NoArEstragos[i]; Q.Que = Que; Q.Alto = Alto; Q.Inicio = T; Q.Fim = T + S->GetDuration() / Tom; // sem compasso certo
}

void UDKSom::Escombros(float Quanto, const FVector& P) { Caindo += FMath::Min(Quanto, 3.f) * Perto(P, 26.f); }

void UDKSom::Laco(const FString& Nome, float Nivel, float Volume)
{
	if (Nivel <= 0.04f) return; FimLaco.Add(Nome, Agora() + 0.3); TObjectPtr<UAudioComponent>& C = Tocando.FindOrAdd(Nome);
	if (!C || !C->IsPlaying() || C->GetPlayState() == EAudioComponentPlayState::FadingOut)
	{
		if (C) C->Stop(); USoundBase* S = Abrir(Nome + TEXT("_laco")); if (USoundWave* W = Cast<USoundWave>(S)) W->bLooping = true;
		C = S ? UGameplayStatics::CreateSound2D(Onde, S, Volume * Nivel, 1.f, 0.f, nullptr, false, false) : nullptr; if (C) C->FadeIn(0.12f, 1.f, FMath::FRand() * S->GetDuration());
	}
	if (C) C->SetVolumeMultiplier(Volume * Nivel);
}

void UDKSom::Tick(float Dt)
{
	const double T = Agora();
	{
		const float Quer = bMudo ? 0.f : 1.f - FMath::Exp(-Caindo / 5.f); Caindo = 0.f; NivelEscombros += (Quer - NivelEscombros) * (1.f - FMath::Exp(-Dt / (Quer > NivelEscombros ? 0.15f : 0.6f)));
		Laco(TEXT("escombros"), NivelEscombros, 0.7f); // um som só, por mais pedaços que caiam
		NivelChuva += ((bMudo ? 0.f : Chovendo) - NivelChuva) * (1.f - FMath::Exp(-Dt / 0.3f)); Chovendo = 0.f; Laco(TEXT("chuva"), NivelChuva, 0.42f); // a tempestade do Boris: fica por baixo dos golpes e das vozes
	}
	for (auto& P : Tocando) if (P.Value && P.Value->IsPlaying() && P.Value->GetPlayState() != EAudioComponentPlayState::FadingOut && T > FimLaco.FindRef(P.Key)) P.Value->FadeOut(0.15f, 0.f);
	for (int32 i = Emendas.Num() - 1; i >= 0; i--) if (T >= Emendas[i].Quando) { if (UAudioComponent* C = Boca.FindRef(Emendas[i].Quem)) C->Play(); Emendas.RemoveAt(i); }
	/* música: sobe e desce pela mesma curva do navegador; a que saiu do ar para, guardando o lugar, depois de sumir */
	Recuo += (QuerRecuo - Recuo) * (1.f - FMath::Exp(-Dt / 0.15f));
	const bool bFala = T >= EspacoDe && T < EspacoAte; if (T >= EspacoDe) Espaco += ((bFala ? 0.7f : 1.f) - Espaco) * (1.f - FMath::Exp(-Dt / (bFala ? 0.08f : 0.3f)));
	for (auto& P : Faixas)
	{
		FFaixa& F = P.Value; if (F.bParada) continue; F.Nivel += (F.Alvo - F.Nivel) * (1.f - FMath::Exp(-Dt / F.Tau)); F.Onde += Dt; UAudioComponent* C = Musicos.FindRef(P.Key);
		if (F.bUmaVez && F.Onde >= F.Dura) { F.bAcabou = F.bParada = true; F.Nivel = 0.f; } else if (!F.bUmaVez && F.Dura > 0.f) F.Onde = FMath::Fmod(F.Onde, F.Dura);
		if (P.Key != Ativa && T > F.Calada) { F.bParada = true; if (C) C->Stop(); }
		else if (P.Key == Ativa && C && !F.bUmaVez && !F.bParada && !C->IsPlaying() && T > F.Tentou + 1.0) { F.Tentou = T; UE_LOG(LogTemp, Warning, TEXT("SOM: a música %s caiu, toquei de novo"), *P.Key); C->Play(F.Onde); } // em laço ela nunca acaba sozinha: se parou, o Unreal não conseguiu tocar
	}
	const bool bFrente = T >= FrenteDe && T < FrenteAte; Frente += ((bFrente ? EfeitosNaFala : 1.f) - Frente) * (1.f - FMath::Exp(-Dt / (bFrente ? 0.06f : 0.3f)));
	FAudioDevice* A = Onde && Onde->GetWorld() ? Onde->GetWorld()->GetAudioDeviceRaw() : nullptr; if (!A || !MesaGeral) return;
	A->SetSubmixOutputVolume(MesaGeral, bMudo ? 0.f : MixGeral * Vol[0]); A->SetSubmixOutputVolume(MesaEfeitos, MixEfeitos * Vol[1] * Abafado() * Recuo * Frente); A->SetSubmixOutputVolume(MesaVozes, MixVozes * Vol[2]); A->SetSubmixOutputVolume(MesaMusica, MixMusica * Vol[3] * Espaco);
	for (const auto& P : Faixas) if (USoundSubmix* M = Mesas.FindRef(P.Key)) A->SetSubmixOutputVolume(M, P.Value.bParada ? 0.f : P.Value.Nivel);
}

void UDKSom::Calar()
{
	for (auto& P : Tocando) if (P.Value) P.Value->Stop();
	for (const TObjectPtr<UAudioComponent>& C : Estragos) if (C) C->Stop(); for (FEstragoNoAr& Q : NoArEstragos) Q.Fim = -9.0; Caindo = NivelEscombros = Chovendo = NivelChuva = 0.f;
	FimAbafado = -9.0; CalarVozes(); NovaLuta();
}

void UDKSom::CalarVozes()
{
	for (auto& P : Boca) if (P.Value) P.Value->Stop();
	for (auto& P : Vozes) P.Value.Fim = -1.0;
	Emendas.Reset(); AbrirEspaco(0.f, 0.f); FrenteDe = FrenteAte = FimFrase = -9.0;
}

void UDKSom::CalarUm(const FString& Quem)
{
	const bool bNaFila = Emendas.RemoveAll([&Quem](const FEspera& X) { return X.Quem == Quem; }) > 0;
	FVoz* V = Vozes.Find(Quem); if (!V || Agora() >= V->Fim) return;
	if (UAudioComponent* C = Boca.FindRef(Quem)) { if (bNaFila) C->Stop(); else C->FadeOut(0.07f, 0.f); }
	V->Fim = FimFrase = -1.0;
}

namespace
{
/** som de esforço ou de dor, sem palavra que faça falta: pode ser cortado por uma fala */
bool Gemido(const FString& Evento) { return Evento.StartsWith(TEXT("dano")) || Evento.StartsWith(TEXT("ataque")) || Evento.StartsWith(TEXT("defesa")) || Evento.StartsWith(TEXT("tiro")) || Evento.StartsWith(TEXT("agonia")) || Evento == TEXT("ki"); }
}

double UDKSom::Espera(const FString& Quem, const FString& Evento, int32 Prio, TArray<FString>& Corta) const
{
	const double T = Agora(); double Fila = 0.0; const bool bNarrador = Quem == TEXT("narrador");
	for (const auto& P : Vozes)
	{
		const FVoz& X = P.Value; const double Resta = X.Fim - T; if (Resta <= 0.0) continue;
		// "Olha bem pra mim..." e "QUEIMA!" são uma frase só: a segunda espera a primeira acabar. E quem perde ou ganha espera o narrador
		const bool bContinua = P.Key == Quem && ((Evento == TEXT("raio_fogo") && X.Evento == TEXT("raio_carga")) || (Evento == TEXT("habilidade_acerto") && X.Evento == TEXT("habilidade")));
		const double Paciencia = Prio >= 6 && !bNarrador ? 3.0 : Evento.StartsWith(TEXT("entrada")) ? 2.0 : bContinua || (Prio >= 4 && P.Key == Quem) ? 0.8 : Prio >= 3 ? 0.4 : 0.0;
		const bool bManda = Prio >= 4 && Prio > X.Prio && P.Key != TEXT("narrador"); // especial, transformação e grito de cena passam por cima de quem ainda tem muito a dizer; o resto fica calado
		if (Resta <= Paciencia && !(Gemido(X.Evento) && Prio >= 3)) Fila = FMath::Max(Fila, Resta);
		else if (bNarrador || bManda || (Prio >= 3 && Gemido(X.Evento))) Corta.Add(P.Key);
		else return -1.0;
	}
	return Fila;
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

float UDKSom::NivelFala(const FString& Quem) const
{
	const float Resta = RestaFala(Quem);
	if (Resta <= 0.02f) return 0.f;
	const TObjectPtr<UAudioComponent>* C = Boca.Find(Quem);
	if (!C || !(*C) || !(*C)->IsPlaying()) return 0.f;
	const FVoz* V = Vozes.Find(Quem);
	const double T = Agora();
	const float Passou = V ? FMath::Max(0.f, static_cast<float>(T - V->Inicio)) : 0.2f;
	const float Entra = FMath::Clamp(Passou / 0.06f, 0.f, 1.f);
	const float Sai = FMath::Clamp((Resta - 0.02f) / 0.14f, 0.f, 1.f);
	const float t = static_cast<float>(T);
	// ritmo silábico orgânico com picos de fala e micro-pausas naturais
	const float Silaba = 0.5f + 0.5f * FMath::Sin(t * 27.f + 0.7f * FMath::Sin(t * 7.3f));
	const float Cadencia = 0.5f + 0.5f * FMath::Sin(t * 11.4f + 1.9f);
	const float Pausa = FMath::SmoothStep(0.14f, 0.34f, 0.5f + 0.5f * FMath::Sin(t * 4.6f + 0.8f * FMath::Cos(t * 2.1f)));
	const float Env = FMath::Clamp((0.18f + 0.82f * FMath::Pow(Silaba, 1.35f) * (0.55f + 0.45f * Cadencia)) * Pausa, 0.f, 1.f);
	return Env * Entra * Sai;
}

bool UDKSom::Dizer(const FString& Quem, const FString& Evento, const FRegra& R, bool bExata)
{
	TArray<USoundBase*> L; if (USoundBase* S = bExata ? Abrir(Quem + TEXT("_") + Evento) : nullptr) L.Add(S); else L = Gravacoes(Quem, Evento, R); // exata: só a gravação que casa com a legenda
	if (!L.Num() || bMudo) return false;
	FVoz& V = Vozes.FindOrAdd(Quem); const double T = Agora(); TArray<FString> Corta; const double Emenda = Espera(Quem, Evento, R.Prio, Corta);
	if (Emenda < 0.0 || (R.Prio <= 1 && !Gemido(Evento) && T < FimFrase + 1.5)) return false; // comentário de luta não emenda em outra frase: deixa respirar
	if (T - (V.Ultima.Contains(Evento) ? V.Ultima[Evento] : -99.0) < R.Espera || FMath::FRand() > R.Chance) return false;
	for (const FString& X : Corta) CalarUm(X);
	V.Ultima.Add(Evento, T);
	int32& Vez = V.Vez.FindOrAdd(Evento, FMath::RandRange(0, L.Num() - 1)); Vez = (Vez + 1) % L.Num();
	TObjectPtr<UAudioComponent>& C = Boca.FindOrAdd(Quem);
	Emendas.RemoveAll([&Quem](const FEspera& X) { return X.Quem == Quem; });
	C = UGameplayStatics::CreateSound2D(Onde, L[Vez], (Evento == TEXT("ultimate") ? GanhoUltimate : GanhoVoz) * Ganhos.FindRef(L[Vez]->GetName(), 1.f), 1.f, 0.f, nullptr, false, false);
	if (C) { C->bOverridePriority = true; C->Priority = 10.f; } // com muitos sons ao mesmo tempo, quem fica de fora é um efeito, nunca a fala
	if (Emenda > 0.0 && C) Emendas.Add({ Quem, T + Emenda });
	else if (C) C->Play();
	AbrirEspaco(L[Vez]->GetDuration(), Emenda); V.Evento = Evento; V.Prio = R.Prio; V.Inicio = T + Emenda; V.Fim = V.Inicio + L[Vez]->GetDuration(); if (!Gemido(Evento)) FimFrase = V.Fim;
	if (R.Prio >= 3 && Quem != TEXT("narrador")) { FrenteDe = V.Inicio; FrenteAte = V.Fim; }
	return true;
}

bool UDKSom::Falar(const FString& Quem, const FString& Rival, const FString& Evento)
{
	const TMap<FString, FRegra>* F = Falas.Find(Quem);
	if (!F) return false;
	// falas que nasceram de outra: enquanto não têm gravação própria, sai a de antes
	static const TMap<FString, FString> Antes = { { TEXT("transforma"), TEXT("vinganca") }, { TEXT("furia"), TEXT("vinganca") }, { TEXT("palma"), TEXT("forte") }, { TEXT("volta"), TEXT("forte") } };
	if (const FString* A = Antes.Find(Evento)) if (!Versoes(Quem + TEXT("_") + Evento).Num()) return Falar(Quem, Rival, *A);
	// a fala feita para este rival, se existir; senão a comum
	const FString Dele = Evento + TEXT("_") + Rival;
	if (const FRegra* R = F->Find(Dele)) if (!(Evento == TEXT("provocacao") && FMath::FRand() < 0.4f) && Versoes(Quem + TEXT("_") + Dele).Num()) return Dizer(Quem, Dele, *R);
	const FRegra* R = F->Find(Evento);
	if (R && !R->De.IsEmpty() && !Gravacoes(Quem, Evento, *R).Num()) return Falar(Quem, Rival, R->De);
	return R && Dizer(Quem, Evento, *R);
}

void UDKSom::Narrar(const FString& Evento)
{
	FRegra R; R.Prio = 5; if (const TMap<FString, FRegra>* F = Falas.Find(TEXT("narrador"))) if (const FRegra* X = F->Find(Evento)) R = *X;
	Dizer(TEXT("narrador"), Evento, R);
}

float UDKSom::DuracaoExata(const FString& Quem, const FString& Evento) { if (const USoundBase* S = Abrir(Quem + TEXT("_") + Evento)) return S->GetDuration(); float D = 0.f; for (const USoundBase* S : Versoes(Quem + TEXT("_") + Evento)) D = FMath::Max(D, S->GetDuration()); return D; }
bool UDKSom::FalarExata(const FString& Quem, const FString& Evento) { const TMap<FString, FRegra>* F = Falas.Find(Quem); const FRegra* R = F ? F->Find(Evento) : nullptr; if (F && !R && Evento.Len() > 2 && Evento[Evento.Len() - 2] == TEXT('_')) R = F->Find(Evento.LeftChop(2)); /* "entrada_1" segue a regra de "entrada" */ return R && Dizer(Quem, Evento, *R, true); }

float UDKSom::DuracaoNarrador(const FString& Evento)
{
	USoundBase* S = Abrir(TEXT("narrador_") + Evento);
	return S ? S->GetDuration() : 0.f;
}
