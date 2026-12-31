#include "DKTombo.h"
#include "DKEstruturas.h"
#include "DKPonte.h"
#include "Regras/Cena.h"
#include "Regras/Rocha.h"
#include "Chaos/Box.h"
#include "Chaos/Capsule.h"
#include "Chaos/PBDJointConstraintTypes.h"
#include "Physics/ImmediatePhysics/ImmediatePhysicsActorHandle.h"
#include "Physics/ImmediatePhysics/ImmediatePhysicsJointHandle.h"
#include "Physics/ImmediatePhysics/ImmediatePhysicsSimulation.h"

namespace
{
	using Es = FDKEsqueleto; namespace IP = ImmediatePhysics;
	const FVector Ex(1, 0, 0), Ey(0, 1, 0), Ez(0, 0, 1); // no modelo: X é a esquerda do lutador, Y a frente, Z para cima
	constexpr double PASSO = 1.0 / 120.0, GRAVIDADE = 900.0, LARGO = 150.0, GROSSO = 100.0; // a física anda sempre no mesmo passo: em câmera lenta ou a 30 quadros, o tombo é o mesmo
	FQuat Gx(double G) { return FQuat(Ex, FMath::DegreesToRadians(G)); }
	FQuat Gy(double G) { return FQuat(Ey, FMath::DegreesToRadians(G)); }
	FVector Eixo(const FQuat& Q) { FQuat R = Q; if (R.W < 0) R = FQuat(-R.X, -R.Y, -R.Z, -R.W); return R.ToRotationVector(); }
	double Suave(double A, double B, double X) { return FMath::SmoothStep(A, B, X); }
	/** a parte que perde velocidade por segundo vira a parte que perde num passo */
	double Em(double PorSegundo, double H) { return 1.0 - FMath::Exp(-PorSegundo * H); }
}

double FDKTijolo::Longe(const FVector& P, FVector& Fora) const
{
	const FVector D = P - C; double L[3], Dentro = -1e9; int32 Qual = 0; FVector Sai = FVector::ZeroVector; bool bFora = false;
	for (int32 i = 0; i < 3; i++)
	{
		L[i] = D | A[i]; const double S = FMath::Abs(L[i]) - M[i]; if (S > Dentro) { Dentro = S; Qual = i; }
		if (S > 0) { bFora = true; Sai += A[i] * (L[i] < 0 ? -S : S); }
	}
	if (!bFora) { Fora = A[Qual] * (L[Qual] < 0 ? -1.0 : 1.0); return Dentro; }
	const double T = Sai.Size(); Fora = T > 1e-3 ? Sai / T : A[Qual] * (L[Qual] < 0 ? -1.0 : 1.0); return T;
}

struct FDKTombo::FFisica
{
	IP::FSimulation Sim; IP::FActorHandle* C[Corpos] = {}; IP::FActorHandle* P[Corpos][Planos] = {}; bool bLonge[Corpos][Planos] = {};
};

namespace
{
	/** de quem cada parte nasce, que osso ela é e quanto pesa, em quilos */
	constexpr int32 PAI[] = { -1, 0, 1, 2, 2, 4, 2, 6, 0, 8, 9, 0, 11, 12 };
	constexpr int32 OSSO[] = { Es::Quadril, Es::Coluna1, Es::Coluna2, Es::Cabeca, Es::BracoD, Es::AnteD, Es::BracoE, Es::AnteE, Es::CoxaD, Es::PernaD, Es::PeD, Es::CoxaE, Es::PernaE, Es::PeE };
	constexpr double PESO[] = { 14, 12, 20, 6, 2.8, 2.2, 2.8, 2.2, 10, 4.5, 1.6, 10, 4.5, 1.6 };
	/** cotovelo e joelho só dobram num eixo */
	bool Dobradica(int32 i) { return i == 5 || i == 7 || i == 9 || i == 12; }
}

FDKTombo::FDKTombo() { for (int32 i = 0; i < Corpos; i++) Quer[i] = Rola[i] = Antes.Q[i] = Agora.Q[i] = FQuat::Identity; }
FDKTombo::~FDKTombo() = default;
void FDKTombo::Parar() { bVivo = bDorme = false; Peso = Mole = Quieto = 0.f; Sobra = 0.0; }

int32 FDKTombo::Deitou() const
{
	if (!bVivo || Peso < 0.3f) return 0; const double Z = Agora.Q[Peito].RotateVector(Ey).Z; return Z > 0.45 ? 1 : Z < -0.45 ? 2 : 3;
}

/** faz as partes e as juntas na medida deste modelo */
void FDKTombo::Montar(const FDKEsqueleto& E, double Tamanho)
{
	Fis = MakeUnique<FFisica>(); Tam = Tamanho; auto R = [&E](int32 i) { return E.Repouso(i); };
	auto Poe = [&](int32 i, const FVector& A, const FVector& B, double Raio, const FVector& Junta) { FMedida& M = Med[i]; M.Meio = (A + B) * 0.5 * Tam; M.Ponta = (B - A) * 0.5 * Tam; M.Raio = Raio * Tam; M.Junta = Junta * Tam; M.Peso = PESO[i] * Tam; };
	Poe(Bacia, R(Es::CoxaD), R(Es::CoxaE), 12.5, R(Es::Quadril)); // a "junta" dela é o próprio osso, que é por onde as regras a levam
	{ const FVector M = (R(Es::Coluna1) + R(Es::Coluna2)) * 0.5; Poe(Barriga, M - Ex * 5, M + Ex * 5, 12, (R(Es::Coluna) + R(Es::Coluna1)) * 0.5); }
	{ const FVector M = (R(Es::Coluna2) + R(Es::Pescoco)) * 0.5, L = Ex * ((R(Es::BracoE).X - R(Es::BracoD).X) * 0.27); Poe(Peito, M - L, M + L, 12.5, R(Es::Coluna2)); }
	{ const FVector M = R(Es::Cabeca) + FVector(0, 2, 8); Poe(Cabeca, M - Ez * 3, M + Ez * 3, 9.5, (R(Es::Pescoco) + R(Es::Cabeca)) * 0.5); }
	for (int32 l = 0; l < 2; l++)
	{
		const int32 b = l ? BracoE : BracoD, c = l ? CoxaE : CoxaD, B = l ? Es::BracoE : Es::BracoD, C = l ? Es::CoxaE : Es::CoxaD;
		Poe(b, R(B), R(B + 1), 5.2, R(B)); Poe(b + 1, R(B + 1), R(B + 2) + (R(B + 2) - R(B + 1)).GetSafeNormal() * 9, 4.5, R(B + 1)); // o antebraço leva a mão junto
		Poe(c, R(C) + (R(C + 1) - R(C)).GetSafeNormal() * 4, R(C + 1), 7.5, R(C)); Poe(c + 1, R(C + 1), R(C + 2), 5.5, R(C + 1));
		const FVector Calcanhar(R(C + 2).X, R(C + 2).Y - 3, 4), Dedos(R(C + 3).X, R(C + 3).Y + 5, 3.5); Poe(c + 2, Calcanhar, Dedos, 3.5, R(C + 2));
	}

	for (int32 i = 0; i < Corpos; i++)
	{
		const FMedida& M = Med[i]; IP::FActorSetup S; S.ActorType = IP::EActorType::DynamicActor; S.Geometry = MakeImplicitObjectPtr<Chaos::FCapsule>(-M.Ponta, M.Ponta, M.Raio);
		S.Material = MakeUnique<Chaos::FChaosPhysicsMaterial>(); S.Material->Friction = 0.75; S.Material->Restitution = 0.05;
		const double L = M.Ponta.Size() * 2 + M.Raio, R2 = M.Raio * M.Raio, Lado = M.Peso * (3 * R2 + L * L) / 12, Fino = FMath::Max(M.Peso * R2 * 0.5, Lado * 0.4); // fino demais no próprio eixo, ele giraria feito um lápis
		S.Mass = M.Peso; S.Inertia = FVector(Lado, Lado, Fino); S.CoMTransform = FTransform(FQuat::FindBetweenVectors(Ez, M.Ponta)); S.LinearDamping = i > Cabeca ? 0.35 : 0.1; S.AngularDamping = 0.6; // o ar segura braço e perna mais do que o tronco
		Fis->C[i] = Fis->Sim.CreateActor(MoveTemp(S));
	}
	for (int32 i = 0; i < Corpos; i++) for (int32 k = 0; k < Planos; k++)
	{
		IP::FActorSetup S; S.ActorType = IP::EActorType::StaticActor; S.Geometry = MakeImplicitObjectPtr<Chaos::TBox<Chaos::FReal, 3>>(Chaos::FVec3(-LARGO, -LARGO, -GROSSO), Chaos::FVec3(LARGO, LARGO, GROSSO)); S.Mass = 0;
		S.Material = MakeUnique<Chaos::FChaosPhysicsMaterial>(); S.Material->Friction = 0.75; S.Material->Restitution = 0.05; S.Transform = FTransform(FVector(0, 0, -1e6)); Fis->P[i][k] = Fis->Sim.CreateActor(MoveTemp(S)); Fis->bLonge[i][k] = true;
	}

	/* as juntas. Reto: o quadro da junta com o membro pendurado, X no eixo em que ele torce; Meio_: para onde ele aponta no meio do que consegue dobrar; os limites, em graus para cada lado */
	auto Prende = [&](int32 i, const FQuat& Reto, const FQuat& Meio_, double Torce, double Dobra, double Abre)
	{
		using namespace Chaos; const int32 p = PAI[i]; FPBDJointSettings J; const FQuat Ap = E.Reto(OSSO[p]), Ac = E.Reto(OSSO[i]);
		J.ConnectorTransforms[0] = FRigidTransform3(Med[i].Junta - Med[i].Meio, (Ac.Inverse() * Reto).GetNormalized()); J.ConnectorTransforms[1] = FRigidTransform3(Med[i].Junta - Med[p].Meio, (Ap.Inverse() * Meio_ * Reto).GetNormalized());
		auto Limite = [&J](EJointAngularConstraintIndex Q, double G) { const int32 k = static_cast<int32>(Q); J.AngularMotionTypes[k] = G >= 180 ? EJointMotionType::Free : G <= 0 ? EJointMotionType::Locked : EJointMotionType::Limited; J.AngularLimits[k] = G > 0 && G < 180 ? FMath::DegreesToRadians(G) : 0.0; };
		Limite(EJointAngularConstraintIndex::Twist, Torce); Limite(EJointAngularConstraintIndex::Swing1, Dobra); Limite(EJointAngularConstraintIndex::Swing2, Abre); // Swing1 gira no Z do quadro, Swing2 no Y
		J.bCollisionEnabled = false; J.bProjectionEnabled = true; J.LinearProjection = 1; J.TeleportDistance = J.TeleportAngle = -1; J.Sanitize(); Fis->Sim.CreateJoint(IP::FJointSetup(J, Fis->C[i], Fis->C[p]));
	};
	const FQuat EmPe = FRotationMatrix::MakeFromXZ(Ez, Ex).ToQuat(), Pende = FRotationMatrix::MakeFromXZ(-Ez, Ex).ToQuat(), Eixo_ = FQuat::Identity; // EmPe: o tronco; Pende: ombro e coxa; Eixo_: o que dobra em volta do X
	Prende(Barriga, EmPe, Gx(-8), 24, 38, 24); Prende(Peito, EmPe, Gx(-6), 24, 32, 22); Prende(Cabeca, EmPe, Gx(-4), 78, 50, 38);
	for (int32 l = 0; l < 2; l++)
	{
		const double S = l ? 1 : -1; const int32 b = l ? BracoE : BracoD, c = l ? CoxaE : CoxaD;
		Prende(b, Pende, FQuat::FindBetweenVectors(-Ez, FVector(S * 0.6, 0.75, -0.15)), 180, 108, 108); Prende(b + 1, Eixo_, Gx(75), 74, 0, 0);
		Prende(c, Pende, Gx(38) * Gy(-S * 12), 48, 88, 46); Prende(c + 1, Eixo_, Gx(-76), 75, 0, 0); Prende(c + 2, Eixo_, Gx(-20), 44, 12, 12);
	}

	/* quem bate em quem: cada parte só nas superfícies dela; do próprio corpo, uma perna na outra e os antebraços no tronco */
	TArray<IP::FSimulation::FIgnorePair> Ignora; auto Bate = [](int32 a, int32 b) { return (a == PernaD && b == PernaE) || (a == CoxaD && b == PernaE) || (a == PernaD && b == CoxaE) || (a == PeD && b == PeE) || ((b == AnteD || b == AnteE) && (a == Barriga || a == Peito || a == Bacia)); };
	for (int32 a = 0; a < Corpos; a++)
	{
		for (int32 b = a + 1; b < Corpos; b++) if (!Bate(a, b)) Ignora.Add({ Fis->C[a], Fis->C[b] });
		for (int32 b = 0; b < Corpos; b++) if (a != b) for (int32 k = 0; k < Planos; k++) Ignora.Add({ Fis->C[a], Fis->P[b][k] });
	}
	Fis->Sim.SetIgnoreCollisionPairTable(Ignora); TArray<int32> Todos; for (int32 i = 0; i < Corpos; i++) Todos.Add(i); Fis->Sim.SetNumActiveBodies(Corpos, Todos); // nascem desligados
	Fis->Sim.SetSolverSettings(PASSO, 3, 450, 1, 8, 2, 1, -1);
}

/** o que a pose pede de cada junta, já sem o que a junta não faz */
void FDKTombo::Mirar(const FDKEsqueleto& E, const FDKEsqueleto::FCorpo& C, const FQuat& Modelo)
{
	FQuat G[Corpos]; G[Bacia] = C.G[Es::Quadril]; Quer[Bacia] = (Modelo * G[Bacia]).GetNormalized();
	for (int32 i = 1; i < Corpos; i++)
	{
		const int32 p = PAI[i]; G[i] = C.G[OSSO[i]];
		if (Dobradica(i))
		{
			const FQuat Ap = E.Reto(OSSO[p]), Ac = E.Reto(OSSO[i]), Pai = G[p] * Ap.Inverse(), H = Pai.Inverse() * (G[i] * Ac.Inverse()); const FVector V = H.RotateVector(Ez); double A = FMath::Atan2(-V.Y, V.Z);
			const bool bJoelho = i >= CoxaD; A = bJoelho ? FMath::Clamp(A, FMath::DegreesToRadians(-150.0), FMath::DegreesToRadians(-2.0)) : FMath::Clamp(A, FMath::DegreesToRadians(2.0), FMath::DegreesToRadians(148.0));
			const FQuat Dobra(Ex, A), K = Dobra.Inverse() * H; const FQuat Volta = FQuat(0, 0, K.Z, K.W).GetNormalized(); G[i] = (Pai * Dobra * Ac).GetNormalized(); Rola[i] = (Ac.Inverse() * Volta * Ac).GetNormalized();
		}
		Quer[i] = (G[p].Inverse() * G[i]).GetNormalized();
	}
}

/** o corpo físico aparece na pose de agora, com a velocidade que as regras dão ao lutador. Quadril: onde está o osso */
void FDKTombo::Nascer(const FVector& Quadril, const FVector& Vel)
{
	FEstado& S = Agora; S.Q[Bacia] = Quer[Bacia]; S.X[Bacia] = Quadril + S.Q[Bacia].RotateVector(Med[Bacia].Meio - Med[Bacia].Junta); S.Falta = FVector::ZeroVector;
	for (int32 i = 1; i < Corpos; i++) { const int32 p = PAI[i]; S.Q[i] = (S.Q[p] * Quer[i]).GetNormalized(); S.X[i] = S.X[p] + S.Q[p].RotateVector(Med[i].Junta - Med[p].Meio) - S.Q[i].RotateVector(Med[i].Junta - Med[i].Meio); }
	for (int32 i = 0; i < Corpos; i++) { Fis->C[i]->InitWorldTransform(FTransform(S.Q[i], S.X[i])); Fis->C[i]->SetLinearVelocity(Vel); Fis->C[i]->SetAngularVelocity(FVector::ZeroVector); }
	Antes = Agora; Sobra = 0.0; bVivo = true; bDorme = false; Mole = Quieto = 0.f;
}

/** o que há por perto, uma vez por quadro. Meio: o quadril, em cm */
void FDKTombo::Olhar(const FAgora& A, const FVector& Meio)
{
	Perto.Caixas.Reset(); Perto.Pedras.Reset(); Perto.bMuro = false; Perto.Tronco = nullptr; dk::Lutador& L = *A.L; dk::Partida& J = L.jogo; if (L.vara.ativo) return; // atravessando um prédio, ninguém o segura
	const dk::V M = DK::DeLugar(Meio);
	for (int32 i = 0; i < static_cast<int32>(J.pedras.size()); i++) { const dk::Pedra& Q = J.pedras[i]; if (Q.viva && dk::hipo(M.x - Q.x, M.z - Q.z) < (Q.forma ? Q.forma->rmax : Q.r) + 1.8 && M.y < Q.h + 3) Perto.Pedras.Add(i); }
	if (!J.praca) return;
	Perto.Tronco = J.troncoPerto(M, 1.8); const int32 Aberto = J.predioAberto(M, 2.4); Perto.bMuro = Aberto >= 0 || J.muroNo(M, 0.2) < 2.4;
	auto Longe = [&Meio](const FDKTijolo& T) { FVector N; return T.Longe(Meio, N) > 170; };
	if (Aberto >= 0) // pilares, divisórias e móveis do andar em que ele está
	{
		const dk::Estrutura& Q = *J.estrutura(Aberto); const dk::Predio& P = J.D.predios[Aberto]; const size_t N = Q.nivelDe(M.y);
		if (N < Q.porNivel.size()) for (const uint16_t k : Q.porNivel[N])
		{
			const dk::Estrutura::Peca& W = Q.pecas[k]; FDKTijolo T; T.C = DK::Lugar(dk::V(W.x + P.x, W.y, W.z + P.z)); if (FVector::DistSquared(T.C, Meio) > 600.0 * 600.0) continue;
			T.A[0] = DK::Dir(dk::V(W.co, 0, W.se)); T.A[1] = DK::Dir(dk::V(-W.se, 0, W.co)); T.M[0] = W.mx * 100; T.M[1] = W.mz * 100; T.M[2] = W.my * 100; if (!Longe(T) && J.emPe(Aberto, k)) Perto.Caixas.Add(T);
		}
	}
	for (const dk::Carro& C : J.carros)
	{
		FDKTijolo T; T.C = DK::Lugar(C.pos); if (FVector::DistSquared(T.C, Meio) > 1000.0 * 1000.0) continue; const dk::V U(C.q[0], C.q[1], C.q[2]), E[3] = { dk::V(1, 0, 0), dk::V(0, 0, 1), dk::V(0, 1, 0) };
		for (int32 i = 0; i < 3; i++) { const dk::V G = U.cruz(E[i]) * 2; T.A[i] = DK::Dir(E[i] + G * C.q[3] + U.cruz(G)); } // o giro do carro, na conta de Carros.cpp
		const dk::V& H = C.meia(); T.M[0] = H.x * 100; T.M[1] = H.z * 100; T.M[2] = H.y * 100; if (!Longe(T)) Perto.Caixas.Add(T);
	}
	if (A.Estruturas) A.Estruturas->Entulho(Meio, 170, 48, Perto.Caixas);
}

/** os músculos e as regras: cada junta gira para o que a pose pede, com a força de agora, e o quadril vai para onde o lutador está */
void FDKTombo::Puxar(const FForca& F, const FVector& Alvo, const FVector& Vel, double H)
{
	const FEstado& S = Agora; FVector V[Corpos], W[Corpos]; const FVector VelQ = Fis->C[Bacia]->GetLinearVelocity();
	const double Calma = F.bMorto ? FMath::Exp(-H * 7.0 * Suave(0.9, 2.4, F.T)) : 1.0; // sem vida, o balanço acaba
	for (int32 i = 0; i < Corpos; i++) { V[i] = VelQ + (Fis->C[i]->GetLinearVelocity() - VelQ).GetClampedToMaxSize(1300.0) * Calma; W[i] = Fis->C[i]->GetAngularVelocity().GetClampedToMaxSize(i > Cabeca ? 24.0 : 13.0) * Calma; }

	/* as juntas, do quadril para as pontas */
	const double Cola = 3.0 * FMath::Pow(30.0, static_cast<double>(F.Membros)), Rumo = 2.5 + 27.0 * F.Membros;
	{
		const double K = 3.0 * FMath::Pow(30.0, static_cast<double>(F.Quadril)) * Suave(0.0, 0.1, F.Quadril), R = 2.5 + 25.0 * F.Quadril; W[Bacia] += (Eixo(Quer[Bacia] * S.Q[Bacia].Inverse()) * R - W[Bacia]) * Em(K, H);
	}
	for (int32 i = 1; i < Corpos; i++)
	{
		const int32 p = PAI[i]; const FVector Erro = Eixo(S.Q[p] * Quer[i] * S.Q[i].Inverse()), D = (W[p] + Erro * Rumo - W[i]) * Em(Cola, H);
		W[i] += D; V[i] += D ^ S.Q[i].RotateVector(Med[i].Meio - Med[i].Junta); // gira em volta da junta, e não do próprio meio
	}

	/* o quadril */
	const FVector Onde = S.X[Bacia] + S.Q[Bacia].RotateVector(Med[Bacia].Junta - Med[Bacia].Meio); FVector Falta = Alvo - Onde, U = V[Bacia];
	if (F.bCaido)
	{
		FVector Lado(Falta.X, Falta.Y, 0); const double D = Lado.Size(), Folga = F.bMorto ? 24 : 6; Lado = D > Folga ? Lado * ((D - Folga) / D) : FVector::ZeroVector; // sem vida, fica onde escorregou
		const FVector Vai = FVector(Vel.X, Vel.Y, 0) + (Lado * 6.0).GetClampedToMaxSize(300.0); const double K = Em(F.bMorto ? 5.0 : 12.0, H); U.X += (Vai.X - U.X) * K; U.Y += (Vai.Y - U.Y) * K;
		if (!F.bMorto) U.Z += (Vel.Z * 0.5 + FMath::Clamp(Falta.Z * 9.0, -400.0, 250.0) - U.Z) * Em(FMath::Lerp(4.0, 26.0, Suave(0.15, 0.5, F.T)), H); // o peso o leva ao chão; quem vai se levantar já volta à altura certa
		else if (F.T < 0.3f) U.Z += (FMath::Clamp(Falta.Z * 9.0, -400.0, 0.0) - U.Z) * Em(4.0, H);
	}
	else U += (Vel + (Falta * 14.0).GetClampedToMaxSize(700.0) - U) * Em(30.0, H);
	V[Bacia] = U; for (int32 i = 0; i < Corpos; i++) { Fis->C[i]->SetLinearVelocity(V[i]); Fis->C[i]->SetAngularVelocity(W[i]); }
}

/** põe, encostada na superfície, a face de cima de uma laje grossa; só esta parte do corpo bate nela */
void FDKTombo::Plano(int32 i, int32 Qual, const FVector& Ponto, const FVector& Normal, bool bUsa)
{
	bool& bLonge = Fis->bLonge[i][Qual]; if (!bUsa) { if (!bLonge) Fis->P[i][Qual]->InitWorldTransform(FTransform(FVector(0, 0, -1e6))); bLonge = true; return; }
	bLonge = false; Fis->P[i][Qual]->InitWorldTransform(FTransform(FQuat::FindBetweenNormals(Ez, Normal), Ponto - Normal * GROSSO));
}

/** o cenário em volta de cada parte, pelas contas das regras: assim o corpo bate exatamente onde o lutador bateria */
void FDKTombo::Encostar(dk::Partida& J, const FForca& F, double H)
{
	const FEstado& S = Agora;
	auto Solo = [&](double X, double Y, double Z) -> double
	{
		const dk::V P = DK::DeLugar(FVector(X, Y, Z)); if (!F.bRapido) return J.pisoEm(P) * 100.0;
		double A = J.terraEm(P.x, P.z); if (J.praca) A = FMath::Max3(A, J.monteEm(P.x, P.z), FMath::Max(J.telhadoEm(P), J.pisoDoPredio(P))); return A * 100.0; // a toda, ele vara a pedra em vez de pousar nela
	};
	for (int32 i = 0; i < Corpos; i++)
	{
		const FVector Meio = S.X[i], Meia = S.Q[i].RotateVector(Med[i].Ponta), P[3] = { Meio - Meia, Meio, Meio + Meia }; const double R = Med[i].Raio, Alcance = 12.0 + Fis->C[i]->GetLinearVelocity().Size() * H * 1.5;

		/* o chão: a rampa que passa por baixo das duas pontas; na beira de um degrau ela só desce até certo ponto, e a perna fica pendurada */
		{
			FVector U(Meia.X, Meia.Y, 0); const double L = U.Size(), D = FMath::Max(L, 14.0); U = L > 1.0 ? U / L : Ex; const FVector V(-U.Y, U.X, 0); const double Baixo = FMath::Min(P[0].Z, P[2].Z), Za = L > 10.0 ? P[0].Z : Baixo, Zb = L > 10.0 ? P[2].Z : Baixo;
			const FVector A = Meio - U * D, B = Meio + U * D; const double Ha = Solo(A.X, A.Y, Za), Hb = Solo(B.X, B.Y, Zb);
			if (FMath::Min(P[0].Z - Ha, P[2].Z - Hb) < R + 60.0 + Alcance)
			{
				const FVector C1 = Meio + V * 14.0, C2 = Meio - V * 14.0; const double Zm = FMath::Min(Za, Zb), Su = FMath::Clamp((Hb - Ha) / (2 * D), -1.2, 1.2), Sv = FMath::Clamp((Solo(C1.X, C1.Y, Zm) - Solo(C2.X, C2.Y, Zm)) / 28.0, -0.8, 0.8);
				const FVector N = (Ez - U * Su - V * Sv).GetSafeNormal(); const FVector Q = Hb > Ha ? FVector(B.X, B.Y, Hb) : FVector(A.X, A.Y, Ha); Plano(i, Chao, Meio + N * (N | (Q - Meio)), N, true);
			}
			else Plano(i, Chao, Ez, Ez, false);
		}

		/* parede, pedra e tronco: a superfície mais perto de qualquer ponto da parte */
		{
			double Menor = R + Alcance; FVector N = Ez, Q = Ez; bool bTem = false;
			auto Ve = [&](double D, const FVector& Fora, const FVector& De) { if (D < Menor && D > -50.0) { Menor = D; N = Fora; Q = De - Fora * D; bTem = true; } };
			for (const FVector& X : P)
			{
				const dk::V M = DK::DeLugar(X);
				if (Perto.bMuro)
				{
					if (const int32 k = J.predioAberto(M, 0.6); k >= 0) // já furado: só segura a peça de fachada que ainda está lá
					{
						const dk::Estrutura& E = *J.estrutura(k); const dk::Estrutura::Perto O = E.perto(M.x - J.D.predios[k].x, M.z - J.D.predios[k].z);
						if (O.f > -E.fundo - 0.5 && J.emPe(k, E.naFachada(O.s, M.y))) { const FVector Fora = DK::Dir(O.n); if (O.f > -E.fundo * 0.5) Ve(O.f * 100, Fora, X); else Ve(-(O.f + E.fundo) * 100, -Fora, X); }
					}
					else if (const double D = J.muroNo(M, 0.2) * 100; D < Menor) Ve(D, DK::Dir(J.muroSai(M, 0.2)), X);
				}
				if (!F.bRapido) for (const int32 k : Perto.Pedras)
				{
					const dk::Pedra& O = J.pedras[k]; const double D = -J.fundoNaPedra(O, M) * 100; if (D >= Menor) continue; constexpr double e = 0.12; auto C = [&](double x, double y, double z) { return J.fundoNaPedra(O, M + dk::V(x, y, z)); };
					const FVector G = DK::Dir(dk::V(C(-e, 0, 0) - C(e, 0, 0), C(0, -e, 0) - C(0, e, 0), C(0, 0, -e) - C(0, 0, e))); if (G.SizeSquared() > 1e-8) Ve(D, G.GetSafeNormal(), X);
				}
				if (const dk::Tronco* T = static_cast<const dk::Tronco*>(Perto.Tronco); T && M.y < T->h) { const FVector G(M.x - T->x, M.z - T->z, 0); if (const double L = G.Size(); L > 1e-3) Ve((L - T->r) * 100, G / L, X); }
			}
			Plano(i, Parede, Q, N, bTem);
		}

		/* entulho, móveis e carros: as duas caixas mais perto que não empurram para o mesmo lado */
		double D1 = R + Alcance, D2 = D1; FVector N1 = Ez, N2 = Ez, Q1 = Ez, Q2 = Ez; bool b1 = false, b2 = false;
		for (const FDKTijolo& T : Perto.Caixas)
		{
			double D = 1e9; FVector N = Ez, Q = Ez; for (const FVector& X : P) { FVector Fora; if (const double E = T.Longe(X, Fora); E < D) { D = E; N = Fora; Q = X - Fora * E; } }
			if (D < D1) { if (b1 && (N | N1) < 0.7) { D2 = D1; N2 = N1; Q2 = Q1; b2 = true; } D1 = D; N1 = N; Q1 = Q; b1 = true; if (b2 && (N1 | N2) >= 0.7) { b2 = false; D2 = R + Alcance; } }
			else if (D < D2 && (N | N1) < 0.7) { D2 = D; N2 = N; Q2 = Q; b2 = true; }
		}
		Plano(i, Caixa1, Q1, N1, b1); Plano(i, Caixa2, Q2, N2, b2);
	}
}

/** o que a física fez; falso: algo saiu do lugar, e é melhor largar */
bool FDKTombo::Ler()
{
	double Anda = 0, Gira = 0;
	for (int32 i = 0; i < Corpos; i++)
	{
		const FTransform T = Fis->C[i]->GetWorldTransform(); Agora.X[i] = T.GetLocation(); Agora.Q[i] = T.GetRotation(); if (T.ContainsNaN() || FVector::DistSquared(Agora.X[i], Agora.X[Bacia]) > FMath::Square(220.0 * Tam)) return false;
		Anda = FMath::Max(Anda, Fis->C[i]->GetLinearVelocity().SizeSquared()); Gira = FMath::Max(Gira, Fis->C[i]->GetAngularVelocity().SizeSquared());
	}
	Quieto = Anda < 64.0 && Gira < 0.1 ? Quieto + static_cast<float>(PASSO) : 0.f; return true;
}

void FDKTombo::Passo(const FDKEsqueleto& E, const FDKPose& P, float Piso, const FAgora& A, float Dt, FDKMolde& Sai)
{
	using dk::Est; Sai.Peso = 0.f; if (!A.L || !A.Modelo || !E.Valido()) { Parar(); return; }
	dk::Lutador& L = *A.L; dk::Partida& J = L.jogo; const Est Agora_ = L.estado; if (Agora_ == Est::cine || J.cena || L.pulou()) { Parar(); return; } // nas cenas mandam as poses
	const FVector Lugar = A.Lugar.GetLocation(); const float T = A.T; const bool bMorto = L.derrotado(), bVoa = Agora_ == Est::arremessado, bCaido = Agora_ == Est::caido && !L.naPedra, bQuer = (bVoa && T >= 0.08f) || (bCaido && (bMorto || T < 0.32f)); // o instante da batida é todo da pose, que faz par com o golpe
	if (A.Modelo != Feito || FMath::Abs(A.Lugar.GetScale3D().X - Tam) > 1e-3) { Parar(); Feito = nullptr; } // trocou de corpo
	if (!bVivo && (!bVoa || !bQuer || Dt <= 0.f)) { Ator = Lugar; return; }
	const bool bAndou = Dt > 1e-5f; FDKEsqueleto::FCorpo C; E.Resolver(P, Piso, C); Mirar(E, C, A.Lugar.GetRotation());

	/* onde as regras querem o quadril. Voando rente ao chão ele vai mais baixo: o corpo arrasta e bate, em vez de planar deitado na altura da cintura */
	const FVector DaPose = A.Lugar.TransformPosition(C.L[Es::Quadril]); FVector Alvo = DaPose; if (bVoa) Alvo.Z -= 48.0 * Tam * Suave(0.2, 0.5, T) * (1.0 - Suave(0.1, 1.5, L.pos.y - L.chao()));
	{ const FVector Era = DoAtor; DoAtor = Alvo - Lugar; if (bVivo) { Antes.Falta -= DoAtor - Era; Agora.Falta -= DoAtor - Era; } } // a pose mudou o alvo de lugar: o corpo fica onde estava e vai até ele
	if (!bVivo)
	{
		if (!Feito) { Montar(E, A.Lugar.GetScale3D().X); Feito = A.Modelo; } VelRegra = (DK::Dir(L.vel) * 100.0).GetClampedToMaxSize(7000.0); Peso = 0.f; Nascer(Alvo, VelRegra); Ator = Lugar;
	}
	else if (bAndou)
	{
		const FVector V = ((Lugar - Ator) / Dt).GetClampedToMaxSize(7000.0); if (bVoa && T > 0.2f && (V - VelRegra).SizeSquared() > 400.0 * 400.0) Mole = 1.f; // quicou ou bateu: por um instante ele perde a força
		if (bDorme && (Lugar - Ator).SizeSquared() > 1.0) { bDorme = false; Quieto = 0.f; } VelRegra = V; Ator = Lugar;
	}
	Mole *= FMath::Exp(-Dt * 5.f);
	const float Vai = bQuer ? 1.f / 0.16f : bVoa || Agora_ == Est::preso ? -1.f / 0.05f : bCaido ? -1.f / 0.28f : -1.f / 0.1f; Peso = FMath::Clamp(Peso + Dt * Vai, 0.f, 1.f); if (Peso <= 0.f && !bQuer) { Parar(); return; }

	if (bAndou)
	{
		FForca F; F.T = T; F.bCaido = bCaido; F.bMorto = bCaido && bMorto; F.bRapido = bVoa && L.vel.tam() > 12;
		if (F.bMorto) { F.Membros = 0.16f * (1.f - Suave(0.0, 0.9, T)); F.Quadril = 0.2f * (1.f - Suave(0.0, 0.6, T)); }
		else if (bCaido) { F.Membros = FMath::Lerp(0.12f, 1.f, static_cast<float>(Suave(0.05, 0.55, T))); F.Quadril = FMath::Lerp(0.15f, 1.f, static_cast<float>(Suave(0.05, 0.5, T))); }
		else if (bVoa) { const float D = static_cast<float>(Suave(0.14, 0.42, T)); F.Membros = FMath::Lerp(1.f, 0.3f, D) * (1.f - 0.8f * Mole); F.Quadril = FMath::Lerp(1.f, 0.45f, D) * (1.f - 0.6f * Mole); }
		const int32 Tinha = Perto.Caixas.Num(); Olhar(A, Agora.X[Bacia]); if (bDorme && (Perto.Caixas.Num() != Tinha || !F.bMorto)) { bDorme = false; Quieto = 0.f; } // caiu mais entulho em volta
		if (!bDorme)
		{
			Sobra += FMath::Min(static_cast<double>(Dt), 0.06); const int32 N = FMath::FloorToInt32(Sobra / PASSO); Sobra -= N * PASSO;
			for (int32 i = 0; i < N; i++)
			{
				Antes = Agora; const FVector La = Alvo - VelRegra * (Sobra + (N - 1 - i) * PASSO); // onde o quadril deveria estar na hora deste passo
				Puxar(F, La, VelRegra, PASSO); Encostar(J, F, PASSO); Fis->Sim.Simulate(PASSO, PASSO, 1, FVector(0, 0, -GRAVIDADE)); if (!Ler()) { Parar(); Feito = nullptr; return; }
				Agora.Falta = Agora.X[Bacia] + Agora.Q[Bacia].RotateVector(Med[Bacia].Junta - Med[Bacia].Meio) - La;
			}
			if (F.bMorto && T > 1.4f && Quieto > 0.4f) { bDorme = true; Antes = Agora; Sobra = 0.0; }
		}
		else Antes.Falta = Agora.Falta = Agora.X[Bacia] + Agora.Q[Bacia].RotateVector(Med[Bacia].Junta - Med[Bacia].Meio) - Alvo;
		if (Agora.Falta.SizeSquared() > FMath::Square(190.0 * Tam)) { Parar(); return; } // ficou preso para trás
	}

	/* a imagem fica entre os dois últimos passos */
	const double U = FMath::Clamp(Sobra / PASSO, 0.0, 1.0); const FQuat Volta = A.Lugar.GetRotation().Inverse(); FQuat G[Corpos]; for (int32 i = 0; i < Corpos; i++) G[i] = (Volta * FQuat::Slerp(Antes.Q[i], Agora.Q[i], U) * Rola[i]).GetNormalized();
	Sai.Desvio = A.Lugar.InverseTransformVector(Alvo + FMath::Lerp(Antes.Falta, Agora.Falta, U) - DaPose);
	for (int32 i = 0; i < Corpos; i++) Sai.G[OSSO[i]] = G[i]; Sai.G[Es::Coluna] = FQuat::Slerp(G[Bacia], G[Barriga], 0.45).GetNormalized(); Sai.G[Es::Pescoco] = FQuat::Slerp(G[Peito], G[Cabeca], 0.45).GetNormalized();
	static constexpr int32 SEGUE[][2] = { { Es::OmbroD, Es::Coluna2 }, { Es::OmbroE, Es::Coluna2 }, { Es::MaoD, Es::AnteD }, { Es::MaoE, Es::AnteE }, { Es::DedoD, Es::PeD }, { Es::DedoE, Es::PeE }, { Es::EspadaMao, Es::MaoD } };
	for (const int32 (&Q)[2] : SEGUE) Sai.G[Q[0]] = (Sai.G[Q[1]] * C.G[Q[1]].Inverse() * C.G[Q[0]]).GetNormalized(); // o que não tem corpo próprio vai com o vizinho
	Sai.Peso = Peso * Peso * (3.f - 2.f * Peso);
}
