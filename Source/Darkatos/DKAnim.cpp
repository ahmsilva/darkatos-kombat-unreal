#include "DKAnim.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"

void UDKAnim::Tocar(UAnimSequence* Anim, bool bLaco, float Mistura, float Ritmo, bool bMesmoPasso)
{
	if (!Anim) return;
	bMao = false;
	if (Camadas.Num() && Camadas.Last().Anim == Anim && bLaco && Camadas.Last().bLaco) { Camadas.Last().Ritmo = Ritmo; return; }
	FDKCamada C;
	C.Anim = Anim; C.bLaco = bLaco; C.Ritmo = Ritmo; C.Mistura = FMath::Max(Mistura, 0.001f); C.Peso = Camadas.Num() && Mistura > 0.f ? 0.f : 1.f;
	if (bMesmoPasso && Camadas.Num() && Camadas.Last().Anim) C.Tempo = Camadas.Last().Tempo / FMath::Max(0.01f, Camadas.Last().Anim->GetPlayLength()) * Anim->GetPlayLength();
	Camadas.Add(C);
	if (Camadas.Num() > 6) Camadas.RemoveAt(0);
}

void UDKAnim::Marcar(UAnimSequence* Anim, float Tempo, float Mistura, bool bDoZero)
{
	if (!Anim) return;
	if (bDoZero || !Camadas.Num() || Camadas.Last().Anim != Anim || Camadas.Last().bLaco) Tocar(Anim, false, Mistura, 0.f);
	Camadas.Last().Tempo = Tempo; Camadas.Last().Ritmo = 0.f;
}

void UDKAnim::NativeUpdateAnimation(float Dt)
{
	Super::NativeUpdateAnimation(Dt);
	int32 Cheia = 0;
	for (int32 i = 0; i < Camadas.Num(); i++)
	{
		FDKCamada& C = Camadas[i];
		const float Dur = C.Anim ? C.Anim->GetPlayLength() : 1.f;
		C.Tempo += Dt * C.Ritmo;
		C.Tempo = C.bLaco ? FMath::Fmod(C.Tempo, Dur) : FMath::Min(C.Tempo, Dur);
		if (C.Tempo < 0.f) C.Tempo += Dur;
		C.Peso = FMath::Min(1.f, C.Peso + Dt / C.Mistura);
		if (C.Peso >= 1.f) Cheia = i;
	}
	if (Cheia > 0) Camadas.RemoveAt(0, Cheia); // o que está embaixo de uma camada cheia não aparece mais
}

void FDKAnimProxy::PreUpdate(UAnimInstance* Dono, float Dt)
{
	FAnimInstanceProxy::PreUpdate(Dono, Dt);
	const UDKAnim* A = CastChecked<UDKAnim>(Dono); Camadas = A->Camadas; Mao = A->Mao; Alvos[0] = A->Alvos[0]; Alvos[1] = A->Alvos[1]; Molde = A->Molde; bMao = A->bMao; bSeco = A->bSeco; bLamina = A->bLamina; Piso = A->Piso; this->Dt = Dt; if (A->Esqueleto.Valido()) Esqueleto = A->Esqueleto;
	bMaos = A->bMaos; if (bMaos) { Dedos = A->Dedos; Maos[0] = A->Maos[0]; Maos[1] = A->Maos[1]; }
	Armadura = A->Armadura; if (MusculoVisto != A->MusculoVersao) { MusculoVisto = A->MusculoVersao; Musculo = A->Musculo; } if (Colisao.Versao != A->Colisao.Versao) Colisao = A->Colisao;
}

bool FDKAnimProxy::Evaluate(FPoseContext& Saida)
{
	Saida.ResetToRefPose();
	bool bPrimeira = true;
	if (bMao && Esqueleto.Valido()) { if (!bLamina) Alivio = FQuat::Identity; Esqueleto.Aplicar(Mao, Piso, Alvos, Molde, Saida.Pose, bLamina ? &Alivio : nullptr, Dt); }
	else for (const FDKCamada& C : Camadas)
	{
		if (!C.Anim) continue;
		FPoseContext Nova(this);
		Nova.ResetToRefPose();
		FAnimationPoseData DadosNova(Nova);
		C.Anim->GetAnimationPose(DadosNova, FAnimExtractContext(static_cast<double>(C.Tempo), false, FDeltaTimeRecord(), C.bLaco));
		if (bPrimeira) { Saida = Nova; bPrimeira = false; continue; }
		FPoseContext Mistura(this);
		Mistura.ResetToRefPose();
		FAnimationPoseData DadosAntes(Saida), DadosMistura(Mistura);
		const float P = C.Peso * C.Peso * (3.f - 2.f * C.Peso);
		FAnimationRuntime::BlendTwoPosesTogether(DadosAntes, DadosNova, 1.f - P, DadosMistura);
		Saida = Mistura;
	}
	// troca entre clipe e pose à mão: sai da pose que estava na tela e chega à nova em 0,18 s. Misturar as duas poses, e não somar a diferença:
	// um clipe pode mudar muito logo nos primeiros quadros, e a diferença velha somada à pose nova torce os braços
	const int32 N = Saida.Pose.GetNumBones(); if (Ultima.Num() != N) { Ultima.SetNum(N); Antes.SetNum(N); Passou = 9.f; for (int32 i = 0; i < N; i++) Ultima[i] = Saida.Pose[FCompactPoseBoneIndex(i)]; bMaoAntes = bMao; }
	if (bMao != bMaoAntes) { bMaoAntes = bMao; Passou = bSeco ? 9.f : 0.f; Antes = Ultima; }
	else Passou += Dt;
	if (Passou < 0.18f)
	{
		const float U = Passou / 0.18f, K = 1.f - U * U * (3.f - 2.f * U);
		for (int32 i = 0; i < N; i++) { FTransform& A = Saida.Pose[FCompactPoseBoneIndex(i)]; A.SetRotation(FQuat::Slerp(A.GetRotation(), Antes[i].GetRotation(), K).GetNormalized()); A.SetTranslation(FMath::Lerp(A.GetTranslation(), Antes[i].GetTranslation(), K)); }
	}
	for (int32 i = 0; i < N; i++) Ultima[i] = Saida.Pose[FCompactPoseBoneIndex(i)];
	if (bMaos) Dedos.Aplicar(Maos, Saida.Pose); // as molas dos dedos já fazem a passagem deles
	if (Colisao.Tem()) { const float Livre[2] = { bMao ? 1.f - FMath::Clamp(Alvos[0].Peso, 0.f, 1.f) : 1.f, bMao ? 1.f - FMath::Clamp(Alvos[1].Peso, 0.f, 1.f) : 1.f }; Colisao.Aplicar(Saida.Pose, GetComponentTransform(), Livre, Dt, bSeco); } // braço nenhum entra no corpo, e as pontas da faixa caem
	Armadura.Aplicar(Saida.Pose); // por último: as peças soltas seguem os braços e as coxas que vão para a tela
	Musculo.Aplicar(Saida.Pose, Saida.Curve); // e a carne segue os ossos
	return true;
}
