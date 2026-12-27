#pragma once
#include "CoreMinimal.h"

/**
 * Vento global da arena em tempo real (header-only, compartilhado entre DKArena, DKCapa e DKLutador).
 * A direção gira suavemente pelos quatro pontos cardeais (Norte, Sul, Leste e Oeste) com variação orgânica,
 * rajadas realistas e intensificação automática durante tempestades.
 */
namespace DKVento
{
	struct FEstado
	{
		FVector3f VetorAtual = FVector3f::ZeroVector;
		float ForcaAtual = 0.65f;

		FEstado() { Calcular(0.f, 0.f); }

		void Calcular(float Tempo, float Tempestade)
		{
			const float T = FMath::Max(Tempo, 0.f);
			const float Temp = FMath::Clamp(Tempestade, 0.f, 1.f);

			// Giro contínuo pelos 360° (~45 s por volta completa: Leste -> Norte -> Oeste -> Sul) + meandro orgânico
			const float Ang =
				T * 0.14f
				+ 0.48f * FMath::Sin(T * 0.37f + 0.6f)
				+ 0.22f * FMath::Sin(T * 0.89f + 2.1f)
				+ Temp * (0.35f * FMath::Sin(T * 1.15f) + 0.18f * FMath::Cos(T * 2.3f));

			// Brisa de fundo + duas cadências de rajadas + multiplicador de tempestade (faixa ~0.38 a 2.2)
			const float Base = 0.62f + 0.22f * FMath::Sin(T * 0.29f + 0.4f);
			const float Rajada1 = FMath::Pow(0.5f + 0.5f * FMath::Sin(T * 0.63f - 1.1f), 3.f) * 0.62f;
			const float Rajada2 = FMath::Pow(0.5f + 0.5f * FMath::Sin(T * 1.37f + 4.2f), 4.f) * 0.34f;
			const float Bruta = (Base + Rajada1 + Rajada2) * (1.f + Temp * 0.65f) + Temp * 0.28f;

			ForcaAtual = FMath::Clamp(Bruta, 0.38f, 2.2f);

			// Velocidade em m/s no espaço do mundo (XY horizontal N/S/L/O + leve componente vertical Z)
			const float Vel = ForcaAtual * 5.2f;
			const float ZOsc =
				0.08f * FMath::Sin(T * 1.1f + 0.7f)
				+ 0.05f * FMath::Cos(T * 2.4f)
				+ 0.10f * Temp * FMath::Sin(T * 3.1f);

			VetorAtual = FVector3f(
				FMath::Cos(Ang) * Vel,
				FMath::Sin(Ang) * Vel,
				ZOsc * Vel);
		}
	};

	inline FEstado& Estado()
	{
		static FEstado E;
		return E;
	}

	/** Atualiza o vento global (chamado por ADKArena a cada quadro). Tempestade em [0, 1]. */
	inline void Atualizar(float Tempo, float Tempestade = 0.f)
	{
		Estado().Calcular(Tempo, Tempestade);
	}

	/** Vetor do vento em metros/s no espaço do mundo (XY horizontal N/S/L/O + leve Z). Sempre válido. */
	inline FVector3f Vetor()
	{
		return Estado().VetorAtual;
	}

	/** Intensidade normalizada do vento (~0.3 brisa calma até 2.0 rajada de tempestade). Sempre válida. */
	inline float Forca()
	{
		return Estado().ForcaAtual;
	}
}
