// A mesa de som e as músicas dos lutadores: src/som.js e a função reger de src/main.js.
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "DKModo.h"
#include "DKPonte.h"
#include "DKSom.h"
#include "DKTelas.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Regras/Cena.h"
#include "Sound/SoundSubmix.h"
#include "Sound/SoundWave.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#include "SubmixEffects/AudioMixerSubmixEffectEQ.h"

/** um canal da mesa, com o compressor e o corte de frequência do navegador; tempos em milissegundos, o resto em dB */
USoundSubmix* UDKSom::Mesa(const TCHAR* Nome, USoundSubmix* Mae, bool bAperto, float Limiar, float Joelho, float Razao, float Ataque, float Solta, float Ganho, float Freq, float Banda, float Corte)
{
	FAudioDevice* A = Onde && Onde->GetWorld() ? Onde->GetWorld()->GetAudioDeviceRaw() : nullptr; if (!A) return nullptr;
	USoundSubmix* M = NewObject<USoundSubmix>(this, FName(FString(TEXT("Mesa")) + Nome)); if (Mae) { M->ParentSubmix = Mae; Mae->ChildSubmixes.AddUnique(M); }
	if (bAperto)
	{
		USubmixEffectDynamicsProcessorPreset* P = NewObject<USubmixEffectDynamicsProcessorPreset>(M); FSubmixEffectDynamicsProcessorSettings C; C.DynamicsProcessorType = ESubmixEffectDynamicsProcessorType::Compressor; C.PeakMode = ESubmixEffectDynamicsPeakMode::Peak;
		C.ThresholdDb = Limiar + Joelho / 2; C.KneeBandwidthDb = Joelho; C.Ratio = Razao; C.AttackTimeMsec = Ataque; C.ReleaseTimeMsec = Solta; C.LookAheadMsec = 6.f; C.OutputGainDb = Ganho; P->SetSettings(C); M->SubmixEffectChain.Add(P); // no navegador o joelho começa no limiar; aqui fica em volta dele
	}
	if (Freq > 0.f) { USubmixEffectSubmixEQPreset* P = NewObject<USubmixEffectSubmixEQPreset>(M); FSubmixEffectSubmixEQSettings C; FSubmixEffectEQBand B; B.bEnabled = true; B.Frequency = Freq; B.Bandwidth = Banda; B.GainDb = Corte; C.EQBands.Add(B); P->SetSettings(C); M->SubmixEffectChain.Add(P); }
	A->RegisterSoundSubmix(M, true); return M;
}

/** a música própria da transformação (transformacao_): quantos dB ela tem a mais que as outras, e quanto sobra dos efeitos durante a cena e da batida no chão em diante. O ganho entra no compressor dela porque o Unreal não deixa o volume de um canal da mesa passar de 1 */
namespace { constexpr float SobeTrans = 5.f, EfeitosTrans = 0.45f, EfeitosBatida = 0.7f; const TCHAR* const PROPRIA = TEXT("transformacao_"); }

namespace
{
	const TCHAR* const DoMenu = TEXT("menu"); // começa quando o menu abre, com tudo carregado
	/** as que embalam a luta: cada uma sorteia a sua. Para pôr mais uma, o .ogg em Fonte/Musicas, importar.py musicas e o nome aqui */
	const TCHAR* const DeBatalha[] = { TEXT("batalha_rock"), TEXT("batalha_colosso") };
}
void UDKSom::OutraBatalha()
{
	TArray<FString> Ha; for (const TCHAR* N : DeBatalha) if (TemMusica(N)) Ha.Add(N);
	Fundo = Ha.Num() ? Ha[SacoFundo.Tirar(Ha.Num())] : FString(); bFundoNovo = true;
}

bool UDKSom::TemMusica(const FString& Nome) { return !Nome.IsEmpty() && FPackageName::DoesPackageExist(TEXT("/Game/Musicas/") + Nome); }

void UDKSom::Buscar(const FString& Nome, float Segundos)
{
	FFaixa& F = Faixas[Nome]; F.Onde = Segundos; F.bParada = F.bAcabou = false; if (UAudioComponent* C = Musicos.FindRef(Nome)) { C->Stop(); C->Play(Segundos); }
}

void UDKSom::Aprontar(const FString& Nome)
{
	if (Nome.IsEmpty() || Faixas.Contains(Nome)) return;
	USoundWave* W = LoadObject<USoundWave>(nullptr, *FString::Printf(TEXT("/Game/Musicas/%s.%s"), *Nome, *Nome)); FFaixa& F = Faixas.Add(Nome); F.Dura = W ? W->Duration : 0.f; if (!W) return; // GetDuration de um som em laço é infinito
	W->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; USoundSubmix* M = MesaMusica ? Mesa(*(TEXT("_") + Nome), MesaMusica, true, -34, 10, 3, 20, 400, 11.68f + (Nome.StartsWith(PROPRIA) ? SobeTrans : 0.f)) : nullptr; if (M) { Mesas.Add(Nome, M); W->SoundSubmixObject = M; }
	if (UAudioComponent* C = UGameplayStatics::CreateSound2D(Onde, W, 1.f, 1.f, 0.f, nullptr, false, false)) { C->bIsUISound = true; Musicos.Add(Nome, C); }
}

bool UDKSom::Musica(const FString& Nome, float Nivel, bool bContinua, bool bDeNovo, bool bUmaVez)
{
	if (Nome != Ativa) { if (FFaixa* F = Faixas.Find(Ativa)) { F->Alvo = 0.f; F->Tau = 0.25f; F->Calada = Agora() + 1.2; } Ativa.Reset(); }
	if (Nome.IsEmpty()) return true;
	if (Ativa.IsEmpty())
	{
		Aprontar(Nome); if (Faixas[Nome].bNova) { Faixas[Nome].bNova = false; if (const UAudioComponent* C = Musicos.FindRef(Nome)) if (USoundWave* W = Cast<USoundWave>(C->Sound)) W->bLooping = !bUmaVez; }
		Ativa = Nome; Faixas[Nome].bUmaVez = bUmaVez; if (!bContinua) bDeNovo = true;
	}
	FFaixa& F = Faixas[Nome]; if (bDeNovo) Buscar(Nome, 0.f); else if (F.bUmaVez && F.bAcabou) return false; else if (F.bParada) Buscar(Nome, F.Onde);
	F.Alvo = Nivel; F.Tau = 0.35f; return true;
}

void UDKSom::Adiantar(float S) { if (const FFaixa* F = Faixas.Find(Ativa)) if (F->Onde < S) Buscar(Ativa, S); }

/** a primeira regra que servir vale */
void UDKSom::Reger(const ADKModo& M)
{
	const FString Menu = TemMusica(DoMenu) ? FString(DoMenu) : FString(); if (M.Abrindo() || !M.Luta) { QuerRecuo = 1.f; Aprontar(Menu); return; } // o jogo ainda está carregando: a do menu só fica pronta, e começa do início quando ele abre. Pedida no primeiro quadro, com o arquivo ainda sendo preparado, ela podia falhar calada
	const FDKTelas& T = *M.Telas; const dk::Partida& L = *M.Luta; const bool bMenu = T.NoMenu(), bFim = L.fase == dk::Fase::fim; const dk::Cena* C = bMenu ? nullptr : L.cena.get(); const float Pausa = M.bPausado ? 0.3f : 1.f; QuerRecuo = 1.f;
	if (!bMenu) if (FFaixa* F = Faixas.Find(DoMenu); F && F->bParada) F->Onde = 0.f; // depois de uma luta a do menu começa de novo; entre as telas do menu, volta de onde parou
	/* o som da transformação do Lendário é uma trilha só, montada em cima dos cortes da cena. Entra no ponto em que a cena está, então volta certo de uma pausa; se pularem a cena ou ela acabar, UDKSom::Tick a apaga */
	if (!bMenu && !C && !M.bPausado && !bMudo) for (const dk::Lutador* Q : { &L.a, &L.b }) if (Q->cfg.lendario && Q->estado == dk::Est::transformando && Q->t < Q->transHora())
	{
		const FString Cena = TEXT("lenda_cena"); FimLaco.Add(Cena, Agora() + 0.1); TObjectPtr<UAudioComponent>& Som = Tocando.FindOrAdd(Cena); if (Som && Som->IsPlaying() && Som->GetPlayState() != EAudioComponentPlayState::FadingOut) break;
		if (Som) Som->Stop(); USoundBase* S = Abrir(Cena); Som = S ? UGameplayStatics::CreateSound2D(Onde, S, 1.f, 1.f, 0.f, nullptr, false, false) : nullptr; if (Som) Som->FadeIn(0.02f, 1.f, static_cast<float>(Q->t)); break;
	}
	auto Dele = [](const TCHAR* Tipo, const dk::Lutador& Q) { return FString(Tipo) + TEXT("_") + DK::Texto(Q.cfg.id); };
	if (C && C->qual == dk::Cena::tengai && C->i <= 0 && !C->final) { MusicaEsp.Reset(); MusicaTrans.Reset(); Musica(FString()); return; } // Tengai Shinsei: silêncio só no selo. A música entra com a pedra no espaço e vai até o fim, com ele contemplando a cidade
	if (C && (C->final || C->qual == dk::Cena::tengai) && TemMusica(Dele(TEXT("ultimate"), C->a))) { MusicaEsp.Reset(); Musica(Dele(TEXT("ultimate"), C->a), bFim ? 0.6f * Pausa : Pausa); return; }
	/* cada especial pode ter a sua: especial_quem_cena vale antes de especial_quem. Essa entra com a cena e segue até o fim dela, sem procurar a virada. A do Roveda é uma só para os dois Ultimates e também entra com a cena: começa na pancada da música */
	const FString DaCena = C ? Dele(TEXT("especial"), C->a) + TEXT("_") + UTF8_TO_TCHAR(C->nomeCena()) : FString(); const bool bDaCena = TemMusica(DaCena) || (C && C->a.cfg.metal); const FString NomeEsp = TemMusica(DaCena) ? DaCena : C ? Dele(TEXT("especial"), C->a) : FString();
	/* o especial do Dedos: entra com a cena, a virada cai na explosão, e some em dois segundos e meio depois dela */
	bool bEntra = false; if (C) FimCena = L.t; else CineMusica = nullptr; // a próxima cena pode nascer no mesmo lugar da memória
	if (C && C != CineMusica && !bDaCena && TemMusica(NomeEsp)) if (const double Espera = C->batidaEm - 10.5; C->real < Espera) { MusicaEsp.Reset(); MusicaTrans.Reset(); Musica(FString()); return; } // a câmera lenta esticou a cena: abre em silêncio, e a música entra na hora de a virada cair na explosão
	if (C && C != CineMusica && TemMusica(NomeEsp)) { CineMusica = C; bBatida = bDaCena; MusicaEsp = NomeEsp; bEntra = true; }
	if (!MusicaEsp.IsEmpty() && !bMenu)
	{
		const float Some = 1.f - static_cast<float>(L.t - FimCena) / 2.5f;
		if (Some > 0.f && (!C || C == CineMusica) && Musica(MusicaEsp, Some * Pausa * (bFim ? 0.6f : 1.f), true, bEntra, true)) { if (FFaixa* F = bEntra && C && C->a.cfg.metal ? Faixas.Find(MusicaEsp) : nullptr) F->Nivel = F->Alvo; /* sem subir aos poucos, que comeria a pancada */ if (C && !bBatida && ((C->qual == dk::Cena::pescoco ? C->i > dk::Cena::pEstrondo || C->doEstalo() >= 0 : C->qual == dk::Cena::aviso ? C->i > dk::Cena::aImpacto || (C->i == dk::Cena::aImpacto && C->t >= dk::Cena::CHEGA) : C->i >= 6) || C->final)) { bBatida = true; Adiantar(10.7f); } return; }
	}
	MusicaEsp.Reset();
	/* a transformação toca a música feita para ela (transformacao_), que entra junto com a cena; sem essa, a do Ultimate de quem se transforma. Some em três segundos depois */
	const dk::Lutador* Tr = bMenu || C || L.fase != dk::Fase::luta ? nullptr : L.a.estado == dk::Est::transformando ? &L.a : L.b.estado == dk::Est::transformando ? &L.b : nullptr;
	const TCHAR* const DaTrans = Tr && TemMusica(Dele(TEXT("transformacao"), *Tr)) ? TEXT("transformacao") : Tr && Tr->cfg.soberano && TemMusica(Dele(TEXT("especial"), *Tr)) ? TEXT("especial") : TEXT("ultimate"); // no Soberano sem música própria, a virada do especial (10,7 s) cai na hora em que ele bate no chão: soberRaio
	const double Espera = Tr && DaTrans[0] == TEXT('e') ? FMath::Max(0.0, Tr->transHora() - 10.7) : 0.0; if (Tr && Tr->t < Espera) { MusicaTrans.Reset(); Musica(FString()); return; } // só com a do especial: até lá, a raiva e o salto são em silêncio, e a música entra com ele no céu
	if (Tr && TemMusica(Dele(DaTrans, *Tr)))
	{
		const bool bNova = MusicaTrans.IsEmpty() || L.t - FimTrans > 0.2; MusicaTrans = Dele(DaTrans, *Tr); FimTrans = L.t; Musica(MusicaTrans, (Tr->cfg.lendario ? 0.8f : 1.f) * Pausa, true, bNova);
		if (MusicaTrans.StartsWith(PROPRIA) && !M.bPausado) QuerRecuo = (Tr->t < Tr->transHora() ? EfeitosTrans : EfeitosBatida) * (Tr->cfg.lendario ? 0.75f : 1.f); // a trilha do Lendário é cheia do começo ao fim: recua mais, para o solo aparecer por baixo do grito
		if (const FFaixa* F = Faixas.Find(Ativa); F && Tr->t >= Tr->transHora() && F->Onde < Tr->transHora() - Espera - 0.6) Buscar(Ativa, Tr->transHora() - Espera); return; // pulou a cena: a música vai junto
	}
	/* a do Dedos, a do Raff e a do Boris não acabam com a cena: seguem na luta, mais baixas, até a forma se desfazer. A cena do rival toca a dela, e esta volta de onde parou. Com os dois transformados, vale a de quem se transformou por último */
	auto DaForma = [&](const dk::Lutador& Q) { return !Q.transformado() ? FString() : Q.cfg.lendario || Q.cfg.soberano ? Dele(TEXT("transformacao"), Q) : Q.cfg.id == "boris" ? Dele(TemMusica(Dele(TEXT("transformacao"), Q)) ? TEXT("transformacao") : TEXT("ultimate"), Q) : FString(); };
	const dk::Lutador* Forma = nullptr; if (!bMenu && L.fase == dk::Fase::luta) for (const dk::Lutador* Q : { &L.a, &L.b }) if (TemMusica(DaForma(*Q)) && (!Forma || Q->tTrans > Forma->tTrans)) Forma = Q;
	if (Forma && (!C || &C->a == Forma))
	{
		MusicaTrans = DaForma(*Forma); FimTrans = L.t; Musica(MusicaTrans, 0.6f * Pausa, true);
		if (Forma->cfg.lendario && !C && !M.bPausado) QuerRecuo = FMath::Clamp(0.35f + 0.65f * static_cast<float>(L.R.transDura - Forma->tTrans) / 4.f, 0.35f, 1.f); return; // o que desabou na cena ainda está caindo: os efeitos voltam aos poucos
	}
	if (!MusicaTrans.IsEmpty() && !bMenu && !C) if (const float Some = 1.f - static_cast<float>(L.t - FimTrans) / 3.f; Some > 0.f && L.t >= FimTrans) { Musica(MusicaTrans, Some * Pausa, true); return; }
	MusicaTrans.Reset();
	/* provando o volume da música nas Opções; no menu, a prova é a dele mesmo, que já está tocando */
	const FString Prova = T.ProvandoMusica() && !(bMenu && !Menu.IsEmpty()) ? FString(TEXT("marcao")) : FString(); const bool bNova = Prova != Provando; Provando = Prova; if (TemMusica(Prova)) { Musica(Prova, 1.f, true, bNova); return; }
	if (bMenu)
	{
		const auto& F = DK::Dados()->fichas; TArray<int32> Quem; if (T.Etapa == 0) Quem = { T.Cur }; else if (T.Etapa < 0) Quem.Reset(); else if (T.Etapa == 1) Quem = { T.Cur, T.P[0] }; else Quem = { T.P[1] };
		for (int32 i : Quem) if (F.size() > size_t(i)) { const FString N = TEXT("escolha_") + DK::Texto(F[i].id); if (TemMusica(N)) { Musica(N); return; } }
		Musica(Menu, 1.f, true); return; // o menu, e na escolha quem não tem tema próprio
	}
	const bool bIntro = L.fase == dk::Fase::intro; const dk::Lutador* Dono = C ? &C->a : bIntro ? (L.quemFala >= 0 ? L.l[L.quemFala] : nullptr) : !L.empate && (bFim || (L.fase == dk::Fase::ko && L.tFase > 2)) ? L.vencedor : nullptr;
	if (Dono)
	{
		if (bIntro && TemMusica(Dele(TEXT("entrada"), *Dono))) { Musica(Dele(TEXT("entrada"), *Dono), 0.6f * Pausa); return; }
		if (Dono->cfg.sombra.empty() && TemMusica(DK::Texto(Dono->cfg.id))) { Musica(DK::Texto(Dono->cfg.id), M.bPausado ? 0.3f : C && !C->final ? 0.7f : 0.5f); return; } // o tema do Marcão
		if (bIntro && TemMusica(Dele(TEXT("escolha"), *Dono))) { Musica(Dele(TEXT("escolha"), *Dono), 0.6f * Pausa); return; }
	}
	/* a música sorteada para esta luta: começa baixinha e sobe volume + pitch conforme a intensidade */
	if (Fundo.IsEmpty()) OutraBatalha();
	if (L.fase == dk::Fase::luta && !C && !Fundo.IsEmpty())
	{
		const float MinVida = static_cast<float>(FMath::Min(L.a.vida / L.a.cfg.vida, L.b.vida / L.b.cfg.vida));
		const float Perigo = FMath::Clamp((0.85f - MinVida) / 0.65f, 0.f, 1.f);
		const int32 MaxCombo = FMath::Max(FMath::Max(L.a.comboTomado, L.b.comboTomado), FMath::Max(L.a.nCorrente, L.b.nCorrente));
		const float ComboF = FMath::Clamp(static_cast<float>(MaxCombo) / 8.f, 0.f, 1.f);
		const float Intensidade = FMath::Clamp(Perigo * 0.65f + (L.a.transformado() || L.b.transformado() ? 0.35f : 0.f) + (L.a.furioso || L.b.furioso ? 0.30f : 0.f) + ComboF * 0.25f, 0.f, 1.f);
		Musica(Fundo, FMath::Lerp(0.30f, 0.78f, Intensidade) * Pausa, true, bFundoNovo); bFundoNovo = false; // luta nova: do começo; de um round para o outro, de onde parou
		if (UAudioComponent* Comp = Musicos.FindRef(Fundo)) Comp->SetPitchMultiplier(M.bPausado ? 1.f : FMath::Lerp(1.f, 1.06f, Intensidade));
		return;
	}
	Musica(FString());
}

void UDKSom::Gravar(bool bLiga)
{
	FAudioDevice* A = Onde && Onde->GetWorld() ? Onde->GetWorld()->GetAudioDeviceRaw() : nullptr; if (!A || !MesaGeral) return;
	if (!bLiga) { MesaGeral->StopRecordingOutput(Onde, EAudioRecordingExportType::WavFile, TEXT("som"), FString()); return; }
	A->SetSubmixOutputVolume(&A->GetMainSubmixObject(), 0.f); MesaGeral->StartRecordingOutput(Onde, 120.f);
}
