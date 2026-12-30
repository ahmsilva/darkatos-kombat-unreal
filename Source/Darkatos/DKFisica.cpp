#include "DKFisica.h"

using namespace dkp;

namespace
{
	enum EParte { Tronco, Cabeca, BracoD, BracoE, PernaD, PernaE }; // o que vai junto quando a junta gira
	struct FJunta
	{
		int32 Qual; EParte Parte;
		float Ganho;  // graus por segundo para cada metro de alavanca e cada unidade de força
		float Massa;  // quanto o corpo, ao ser empurrado inteiro, deixa esta parte para trás
		float Rigida, Freia; // da mola: frequência (rad/s) e amortecimento (1 = não balança)
		float Limite; // graus
	};
	const FJunta Juntas[] = {
		{ TroncoFrente, Tronco, 800.f, 0.9f, 12.f, 0.42f, 24.f }, { TroncoGira, Tronco, 900.f, 0.5f, 12.f, 0.42f, 26.f }, { TroncoLado, Tronco, 560.f, 0.9f, 12.f, 0.42f, 16.f },
		{ CabecaFrente, Cabeca, 3500.f, 0.5f, 16.f, 0.34f, 32.f }, { CabecaGira, Cabeca, 4200.f, 0.4f, 15.f, 0.36f, 38.f }, { CabecaLado, Cabeca, 2600.f, 0.5f, 15.f, 0.34f, 24.f },
		{ D(BracoFrente), BracoD, 420.f, 1.f, 9.f, 0.34f, 26.f }, { D(BracoAbre), BracoD, 420.f, 1.f, 9.f, 0.34f, 22.f }, { D(Cotovelo), BracoD, 500.f, 1.f, 11.f, 0.36f, 24.f },
		{ E(BracoFrente), BracoE, 420.f, 1.f, 9.f, 0.34f, 26.f }, { E(BracoAbre), BracoE, 420.f, 1.f, 9.f, 0.34f, 22.f }, { E(Cotovelo), BracoE, 500.f, 1.f, 11.f, 0.36f, 24.f },
		{ D(CoxaFrente), PernaD, 260.f, 1.f, 8.f, 0.4f, 22.f }, { D(CoxaAbre), PernaD, 220.f, 1.f, 8.f, 0.4f, 14.f }, { D(Joelho), PernaD, 420.f, 1.f, 10.f, 0.4f, 26.f },
		{ E(CoxaFrente), PernaE, 260.f, 1.f, 8.f, 0.4f, 22.f }, { E(CoxaAbre), PernaE, 220.f, 1.f, 8.f, 0.4f, 14.f }, { E(Joelho), PernaE, 420.f, 1.f, 10.f, 0.4f, 26.f } };
	/** o centro do que a junta carrega */
	FVector Centro(const FDKEsqueleto::FCorpo& C, EParte Parte)
	{
		using Es = FDKEsqueleto;
		switch (Parte)
		{
		case Tronco: return C.L[Es::Cabeca] * 0.35 + C.L[Es::Coluna2] * 0.35 + (C.L[Es::AnteD] + C.L[Es::AnteE]) * 0.15;
		case Cabeca: return C.L[Es::Cabeca] + C.G[Es::Cabeca].RotateVector(FVector(0, 2, 8));
		case BracoD: return (C.L[Es::AnteD] + C.L[Es::MaoD]) * 0.5;
		case BracoE: return (C.L[Es::AnteE] + C.L[Es::MaoE]) * 0.5;
		case PernaD: return (C.L[Es::PernaD] + C.L[Es::PeD]) * 0.5;
		default: return (C.L[Es::PernaE] + C.L[Es::PeE]) * 0.5;
		}
	}
	constexpr float RigidoQuadril = 11.f, FreiaQuadril = 0.62f, LimiteQuadril = 9.f; // o corpo cede inteiro, em cm, com os pés no lugar
	float Macio(float V, float Limite) { return Limite * FMath::Tanh(V / Limite); }
}

void FDKFisica::Parar() { Lugar = Vel = FDKPose(); Peso = 1.f; bMexe = false; }

void FDKFisica::Empurrar(const FDKEsqueleto& Es, const FDKPose& P, float Piso, const TFunctionRef<FVector(const FDKEsqueleto::FCorpo&)>* Onde, const FVector& Forca)
{
	constexpr float Grau = 4.f; // graus: gira só um pouco cada junta e vê para onde o ponto anda
	FDKEsqueleto::FCorpo C; Es.Resolver(P, Piso, C, true); const FVector Ponto = Onde ? (*Onde)(C) : FVector::ZeroVector; FVector Centros[PernaE + 1]; for (int32 i = 0; i <= PernaE; i++) Centros[i] = Centro(C, static_cast<EParte>(i));
	for (const FJunta& J : Juntas)
	{
		if ((J.Parte == PernaD && P[Planta] > 0.5f) || (J.Parte == PernaE && P[Planta + PorLado] > 0.5f)) continue; // o pé no chão segura a perna
		FDKPose Q = P; Q[J.Qual] += Grau; Es.Resolver(Q, Piso, C, true);
		const FVector Anda = ((Onde ? (*Onde)(C) - Ponto : FVector::ZeroVector) - (Centro(C, J.Parte) - Centros[J.Parte]) * J.Massa) / (100.0 * FMath::DegreesToRadians(Grau)); // metros por radiano
		const float V = static_cast<float>(Anda | Forca) * J.Ganho, Teto = J.Limite * J.Rigida * 1.8f; Vel[J.Qual] = FMath::Clamp(Vel[J.Qual] + V, -Teto, Teto); Lugar[J.Qual] += V * 0.012f; // um tanto já aparece na imagem que congela
	}
	bMexe = true;
}

void FDKFisica::Bater(const FDKEsqueleto& Es, const FDKPose& P, float Piso, TFunctionRef<FVector(const FDKEsqueleto::FCorpo&)> Onde, const FVector& Forca)
{
	Empurrar(Es, P, Piso, &Onde, Forca);
	Vel[QuadrilX] = FMath::Clamp(Vel[QuadrilX] - static_cast<float>(Forca.X) * 60.f, -150.f, 150.f); Vel[QuadrilY] = FMath::Clamp(Vel[QuadrilY] + static_cast<float>(Forca.Y) * 70.f, -150.f, 150.f); // X do modelo é a esquerda
}

void FDKFisica::Tranco(const FDKEsqueleto& Es, const FDKPose& P, float Piso, const FVector& Muda)
{
	Empurrar(Es, P, Piso, nullptr, (Muda * 0.11).GetClampedToMaxSize(1.9));
}

void FDKFisica::Passo(FDKPose& P, float Dt, float QuerPeso)
{
	if (!bMexe) { Peso = QuerPeso; return; }
	Peso += (QuerPeso - Peso) * (1.f - FMath::Exp(-14.f * Dt));
	float Resta = FMath::Min(Dt, 0.1f), Vivo = 0.f;
	while (Resta > 1e-5f) // passos curtos: a mola não estoura quando o jogo engasga
	{
		const float H = FMath::Min(Resta, 1.f / 120.f); Resta -= H; float Tr = 0.f; // Tr: o tronco acelera, e o que está preso nele fica para trás
		for (const FJunta& J : Juntas)
		{
			float A = -J.Rigida * J.Rigida * Lugar[J.Qual] - 2.f * J.Freia * J.Rigida * Vel[J.Qual];
			if (J.Qual == TroncoFrente) Tr = A; else if (J.Qual == CabecaFrente) A -= Tr * 0.4f; else if (J.Qual == D(BracoFrente) || J.Qual == E(BracoFrente)) A += Tr * 0.5f;
			Vel[J.Qual] += A * H; Lugar[J.Qual] += Vel[J.Qual] * H;
		}
		for (int32 i : { static_cast<int32>(QuadrilX), static_cast<int32>(QuadrilY) }) { Vel[i] += (-RigidoQuadril * RigidoQuadril * Lugar[i] - 2.f * FreiaQuadril * RigidoQuadril * Vel[i]) * H; Lugar[i] += Vel[i] * H; }
	}
	for (const FJunta& J : Juntas)
	{
		float Q = P[J.Qual] + Macio(Lugar[J.Qual], J.Limite) * Peso; if (J.Qual == CabecaGira) { const float Teto = FMath::Max(FMath::Abs(P[CabecaGira]), 76.f); Q = FMath::Clamp(Q, -Teto, Teto); } // o rosto não passa do ombro
		P[J.Qual] = Q; Vivo = FMath::Max(Vivo, FMath::Abs(Lugar[J.Qual]) + FMath::Abs(Vel[J.Qual]) * 0.05f);
	}
	for (int32 i : { static_cast<int32>(QuadrilX), static_cast<int32>(QuadrilY) }) { P[i] += Macio(Lugar[i], LimiteQuadril) * Peso; Vivo = FMath::Max(Vivo, FMath::Abs(Lugar[i])); }
	P.Limita();
	if (Dt > 0.f && Vivo < 0.05f) Parar();
}
