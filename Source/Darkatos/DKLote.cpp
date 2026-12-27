#include "DKLote.h"
#include "DynamicMeshBuilder.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "PrimitiveSceneProxy.h"
#include "RenderingThread.h"
#include "SceneInterface.h"
#include "SceneManagement.h"
#include "SceneView.h"

namespace
{
	using ETipo = FDKPeca::ETipo; using V3 = FVector3f; using V2 = FVector2f;
	uint8 Byte(float X) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(X * 255.f), 0, 255)); }
	/** a cor vai em raiz quadrada, para os tons escuros não perderem passos; o material eleva de volta */
	FColor CorV(const V3& C) { return FColor(Byte(FMath::Sqrt(FMath::Max(C.X, 0.f))), Byte(FMath::Sqrt(FMath::Max(C.Y, 0.f))), Byte(FMath::Sqrt(FMath::Max(C.Z, 0.f)))); }

	/** cortinas e labaredas da aura: lado, fundo, largura, altura | fase, inclinação, força, tipo (1 = contorno) */
	constexpr float AurasA[9][4] = { { 0, -0.5f, 3.3f, 3.7f }, { -0.42f, -0.42f, 1.7f, 2.5f }, { 0.42f, -0.42f, 1.7f, 2.6f }, { 0, -0.46f, 1.9f, 3.1f }, { -0.72f, -0.2f, 1.25f, 1.9f }, { 0.72f, -0.2f, 1.25f, 1.8f }, { -0.36f, 0.5f, 1.f, 1.15f }, { 0.38f, 0.5f, 1.f, 1.25f }, { 0, 0.55f, 1.1f, 0.95f } };
	constexpr float AurasB[9][4] = { { 0, 0, 1, 1 }, { 0.13f, -0.3f, 0.9f, 0 }, { 0.61f, 0.3f, 0.9f, 0 }, { 0.37f, 0, 0.75f, 0 }, { 0.82f, -0.55f, 0.8f, 0 }, { 0.27f, 0.55f, 0.8f, 0 }, { 0.48f, -0.35f, 0.5f, 0 }, { 0.93f, 0.35f, 0.5f, 0 }, { 0.71f, 0, 0.42f, 0 } };

	/** monta os vértices de um olhar */
	struct FMonta
	{
		FDynamicMeshBuilder& B; V3 Olho, Dir, Cima, Frente;
		float Longe(const V3& P) const { return V3::DotProduct(P - Olho, Frente); }
		/** quatro cantos: centro + a*X + b*Y; q vai de Q0 a Q1 nos dois sentidos */
		void Placa(const V3& C, const V3& X, const V3& Y, float Q0, const FColor& Cor, const V2 (&U)[7])
		{
			FDynamicMeshVertex V(C); V.Color = Cor; for (int32 i = 0; i < 7; i++) V.TextureCoordinate[i + 1] = U[i];
			int32 I[4]; const float K[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
			for (int32 i = 0; i < 4; i++) { V.Position = C + X * K[i][0] + Y * K[i][1]; V.TextureCoordinate[0] = V2(K[i][0] < 0 ? Q0 : 1.f, K[i][1] < 0 ? Q0 : 1.f); I[i] = B.AddVertex(V); }
			B.AddTriangle(I[0], I[1], I[2]); B.AddTriangle(I[0], I[2], I[3]);
		}
		void Peca(const FDKPeca& P)
		{
			const FColor Cor = CorV(P.Cor); const V3& H = P.Quente; const float* N = P.N; const float Z = Longe(P.P);
			switch (P.Tipo)
			{
			case ETipo::Ponto: case ETipo::Sombra: // N0 = alfa; Tam = diâmetro. Perto da câmera o ponto para de crescer
			{
				if (Z < 5.f) return;
				const float Raio = FMath::Min(P.Tam, 0.42f * FMath::Max(Z, 30.f)) * 0.5f, Grande = FMath::Clamp(Raio * 2.f / Z * 5.f, 0.f, 1.f); const V2 U[7] = { V2(P.Tipo == ETipo::Sombra, Grande), V2(N[0], 0) };
				Placa(P.P, Dir * Raio, Cima * Raio, -1.f, Cor, U); return;
			}
			case ETipo::Poeira: // N0 = alfa, N1 = sorteio
			{
				if (Z < 5.f) return;
				const float Raio = FMath::Min(P.Tam, 0.6f * FMath::Max(Z, 30.f)) * 0.5f; const V2 U[7] = { V2(0, 0), V2(N[0], 5), V2(0, N[1]), V2(P.P.Z * 0.01f, P.Tam * 0.01f), V2(Z * 0.01f, 0) };
				Placa(P.P, Dir * Raio, Cima * Raio, 0.f, Cor, U); return;
			}
			case ETipo::Filme: // N = avanço, giro, alfa, tipo, brilho, idade, espelho, dentro de um buraco
			{
				if (Z < 5.f) return;
				const float S = FMath::Sin(N[1]), C = FMath::Cos(N[1]), R = P.Tam * 0.5f; V3 X = (Dir * C + Cima * S) * R, Y = (Cima * C - Dir * S) * R;
				if (const float E = P.Q.Size(); E > 0.f) // vapor em jato: deita no rumo em que corre e se estica, menos quando vem de frente para a câmera
				{ const V2 D(V3::DotProduct(P.Q, Dir) / E, V3::DotProduct(P.Q, Cima) / E); if (const float L = D.Size(); L > 0.02f) { const V3 Vai = (Dir * D.X + Cima * D.Y) / L; X = Vai * R * (1.f + (E - 1.f) * L); Y = V3::CrossProduct(Vai, Frente) * -R; } }
				FDynamicMeshVertex V(P.P); V.Color = Cor; const V2 U[8] = { V2(0, 0), V2(N[0], N[1]), V2(N[2], N[3]), V2(N[4], N[5]), V2(0, P.Tam * 0.01f), V2(Z * 0.01f, H.X), V2(H.Y, H.Z), V2(N[6], N[7]) };
				for (int32 i = 0; i < 8; i++) V.TextureCoordinate[i] = U[i];
				int32 I[4]; const float K[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
				for (int32 i = 0; i < 4; i++) { V.Position = P.P + X * K[i][0] + Y * K[i][1]; V.TextureCoordinate[0] = V2(K[i][0] * 0.5f + 0.5f, K[i][1] * 0.5f + 0.5f); V.TextureCoordinate[4].X = V.Position.Z * 0.01f; I[i] = B.AddVertex(V); }
				B.AddTriangle(I[0], I[1], I[2]); B.AddTriangle(I[0], I[2], I[3]); return;
			}
			case ETipo::Fagulha: // Q = velocidade, Tam = meia largura, N0 = brilho. Riscos do tamanho do caminho andado
			{
				const V3 A = P.P, T = P.P - P.Q * 0.03f; const float ZA = Longe(A), ZT = Longe(T); if (ZA < 5.f || ZT < 5.f) return;
				const V3 a = A - Olho, b = T - Olho; V2 D(V3::DotProduct(a, Dir) / ZA - V3::DotProduct(b, Dir) / ZT, V3::DotProduct(a, Cima) / ZA - V3::DotProduct(b, Cima) / ZT); const float L = D.Size(); D = L > 1e-5f ? D / L : V2(0, 1);
				const float W = FMath::Max(P.Tam, ZA * 0.0011f); const V3 Lado = (Dir * -D.Y + Cima * D.X) * W, Vai = (Dir * D.X + Cima * D.Y) * W;
				FDynamicMeshVertex V(A); V.Color = Cor; V.TextureCoordinate[1] = V2(2, 0); V.TextureCoordinate[2] = V2(N[0], V3::Dist(A + Vai, T - Vai) / W); int32 I[4]; const float K[4][2] = { { -1, 0 }, { 1, 0 }, { 1, 1 }, { -1, 1 } };
				for (int32 i = 0; i < 4; i++) { V.Position = (K[i][1] > 0 ? A + Vai : T - Vai) + Lado * K[i][0]; V.TextureCoordinate[0] = V2(K[i][0], K[i][1]); I[i] = B.AddVertex(V); }
				B.AddTriangle(I[0], I[1], I[2]); B.AddTriangle(I[0], I[2], I[3]); return;
			}
			case ETipo::Corte: // N = ângulo, meio comprimento, meia altura, opacidade, brilho: um losango fino
			{
				const float S = FMath::Sin(N[0]), C = FMath::Cos(N[0]); const V3 X = (Dir * C + Cima * S) * N[1], Y = (Cima * C - Dir * S) * N[2];
				FDynamicMeshVertex V(P.P); V.Color = Cor; V.TextureCoordinate[1] = V2(4, N[4]); V.TextureCoordinate[2] = V2(N[3], 0); int32 I[4]; const V3 K[4] = { P.P - X, P.P + Y, P.P + X, P.P - Y };
				for (int32 i = 0; i < 4; i++) { V.Position = K[i]; I[i] = B.AddVertex(V); }
				B.AddTriangle(I[0], I[2], I[1]); B.AddTriangle(I[0], I[3], I[2]); return;
			}
			case ETipo::Onda: { const V2 U[7] = { V2(5, N[0]), V2(N[1], N[2]), V2(N[3], N[4]), V2(N[5], Z * 0.01f) }; Placa(P.P, Dir * P.Tam, Cima * P.Tam, -1.f, Cor, U); return; } // N = força, idade, sorteio, branca. No ar que vibra: força, tempo, sorteio, nada, sentido, raio em metros
			case ETipo::Bola: { const V2 U[7] = { V2(N[0], 0), V2(0, 0), V2(0, 0), V2(0, 0), V2(0, H.X), V2(H.Y, H.Z) }; Placa(P.P - Frente * P.Tam * 0.5f, Dir * P.Tam * 2.3f, Cima * P.Tam * 2.3f, -1.f, Cor, U); return; } // Tam = raio
			case ETipo::Aura: // N = tempo, quanto acende, preta; Tam = tamanho do corpo; Q = puxão do movimento, em metros
			{
				V3 F = Olho - P.P; F.Z = 0; F = F.GetSafeNormal(1e-6f, V3(1, 0, 0)); const V3 Lado(F.Y, -F.X, 0); const float E = P.Tam * 100.f, Luz = N[1];
				for (int32 k = 0; k < 9; k++)
				{
					const float *A = AurasA[k], *C = AurasB[k]; const float M = FMath::Frac(C[0] * 31.f) > 0.5f ? -1.f : 1.f;
					FDynamicMeshVertex V(P.P); V.Color = Cor; const V2 U[8] = { V2(0, 0), V2(C[0], C[2]), V2(C[3], M), V2(N[0], Luz), V2(N[2], H.X), V2(H.Y, H.Z) }; for (int32 i = 0; i < 8; i++) V.TextureCoordinate[i] = U[i];
					int32 I[4]; const float K[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
					for (int32 i = 0; i < 4; i++) { const float y = K[i][1] * A[3] * (0.55f + 0.45f * Luz), x = (K[i][0] - 0.5f) * A[2] * (0.7f + 0.3f * Luz) + C[1] * y * 0.42f; V.Position = P.P + (Lado * (A[0] + x) + F * A[1] + V3(0, 0, y - 0.1f) + P.Q * K[i][1]) * E; V.TextureCoordinate[0] = V2(K[i][0], K[i][1]); I[i] = B.AddVertex(V); }
					B.AddTriangle(I[0], I[1], I[2]); B.AddTriangle(I[0], I[2], I[3]);
				}
				return;
			}
			case ETipo::Solar: // N = tempo, quanto acende, carga, puxão do movimento (x, y, z); Q = do meio do corpo até a cabeça. Fica atrás do corpo, no mesmo lugar da tela, e ele e a capa tampam o miolo
			{
				if (Z < 30.f) return;
				const V3 Vai = (P.P - Olho).GetSafeNormal(1e-6f, Frente); const float K = (Z + 120.f) / Z; const V3 Puxa(N[3], N[4], N[5]); const V2 U[7] = { V2(V3::DotProduct(P.Q, Dir), V3::DotProduct(P.Q, Cima)) * 0.01f, V2(P.Tam * 0.01f, N[0]), V2(N[1], N[2]), V2(Z * 0.01f, 0), V2(V3::DotProduct(Puxa, Dir), V3::DotProduct(Puxa, Cima)) };
				Placa(P.P + Vai * (120.f / FMath::Max(V3::DotProduct(Vai, Frente), 0.2f)), Dir * P.Tam * K, Cima * P.Tam * K, -1.f, Cor, U); return;
			}
			case ETipo::Raio: // N = tempo, raio, começo, fim, alfa, sinais, sorteio (metros); Q = direção. Só as faces de trás da caixa, para valer também com a câmera dentro
			{
				const V3 Zz = P.Q; V3 X, Y; Zz.FindBestAxisVectors(X, Y); const V3 O = Olho - P.P, L = V3(V3::DotProduct(O, X), V3::DotProduct(O, Y), V3::DotProduct(O, Zz)) * 0.01f;
				const float Casco = (static_cast<int32>(N[5]) & 4) ? N[1] * 5.f + 0.2f : N[1] * 6.f + 0.22f; const V3 Min(-Casco, -Casco, N[2] - Casco), Max(Casco, Casco, N[3] + Casco);
				FDynamicMeshVertex V(P.P); V.Color = Cor; const V2 U[8] = { V2(0, 0), V2(0, L.X), V2(L.Y, L.Z), V2(N[0], N[1]), V2(N[2], N[3]), V2(N[4], N[5]), V2(N[6], H.X), V2(H.Y, H.Z) }; for (int32 i = 0; i < 8; i++) V.TextureCoordinate[i] = U[i];
				for (int32 Eixo = 0; Eixo < 3; Eixo++) for (int32 Lado = 0; Lado < 2; Lado++)
				{
					const float Onde = Lado ? Max[Eixo] : Min[Eixo]; if (Lado ? L[Eixo] > Onde : L[Eixo] < Onde) continue; // esta face olha para a câmera
					const int32 E1 = (Eixo + 1) % 3, E2 = (Eixo + 2) % 3; int32 I[4]; const bool K[4][2] = { { false, false }, { true, false }, { true, true }, { false, true } };
					for (int32 i = 0; i < 4; i++) { V3 Q; Q[Eixo] = Onde; Q[E1] = K[i][0] ? Max[E1] : Min[E1]; Q[E2] = K[i][1] ? Max[E2] : Min[E2]; V.Position = P.P + (X * Q.X + Y * Q.Y + Zz * Q.Z) * 100.f; V.TextureCoordinate[0] = V2(Q.X, Q.Y); V.TextureCoordinate[1].X = Q.Z; I[i] = B.AddVertex(V); }
					B.AddTriangle(I[0], I[1], I[2]); B.AddTriangle(I[0], I[2], I[3]);
				}
				return;
			}
			}
		}
		/** primeiro os pontos do caminho, depois os galhos, todos do mesmo comprimento */
		void Fio(const FDKFio& F)
		{
			const int32 NR = F.Tronco, PG = F.Galho; const bool bGrande = NR != 33 && !F.bVeu; const int32 NT = F.P.Num(); FDynamicMeshVertex V(V3::ZeroVector); V.Color = CorV(F.Cor);
			V.TextureCoordinate[1] = V2(3, F.bVeu ? 2.f : F.bPreto ? 1.f : 0.f); V.TextureCoordinate[2] = V2(F.Alfa, 0); V.TextureCoordinate[5] = V2(0, F.Quente.X); V.TextureCoordinate[6] = V2(F.Quente.Y, F.Quente.Z); int32 Era = 0;
			for (int32 i = 0; i < NT; i++)
			{
				const bool g = i >= NR; const int32 k = g ? (i - NR) % PG : i, n = g ? PG : NR; const V3 Vai = F.P[k < n - 1 ? i + 1 : i] - F.P[k ? i - 1 : i];
				const float W = FMath::Max(F.Larg * 3.2f, V3::Dist(F.P[i], Olho) * 0.006f) * (g ? 0.55f * (1.f - 0.7f * k / n) * (bGrande ? 0.35f + 0.65f * F.F[i] : 1.f) : FMath::Min(1.f, 0.3f + FMath::Min(k, n - 1 - k) * 0.25f));
				const V3 Y = V3::CrossProduct(Olho - F.P[i], Vai).GetSafeNormal() * W; V.Position = F.P[i] + Y; V.TextureCoordinate[0] = V2(1, F.F[i]); const int32 A = B.AddVertex(V); V.Position = F.P[i] - Y; V.TextureCoordinate[0].X = -1; B.AddVertex(V);
				if (k) { B.AddTriangle(Era, Era + 1, A); B.AddTriangle(Era + 1, A + 1, A); } Era = A;
			}
		}
	};

	class FProxy final : public FPrimitiveSceneProxy
	{
	public:
		explicit FProxy(const UDKLote* C) : FPrimitiveSceneProxy(C), Mat(C->GetMaterial(0) ? C->GetMaterial(0) : UMaterial::GetDefaultMaterial(MD_Surface)), Relevancia(Mat->GetRelevance_Concurrent(GetScene().GetShaderPlatform())) {}
		virtual SIZE_T GetTypeHash() const override { static size_t Unico; return reinterpret_cast<size_t>(&Unico); }
		virtual uint32 GetMemoryFootprint() const override { return sizeof(*this) + Pecas.GetAllocatedSize(); }
		void Receber(TArray<FDKPeca>&& P, TArray<FDKFio>&& F) { Pecas = MoveTemp(P); Fios = MoveTemp(F); }
		virtual void GetDynamicMeshElements(const TArray<const FSceneView*>& Views, const FSceneViewFamily&, uint32 Mapa, FMeshElementCollector& Coletor) const override
		{
			if (Pecas.IsEmpty() && Fios.IsEmpty()) return;
			for (int32 v = 0; v < Views.Num(); v++)
			{
				if (!(Mapa & (1 << v))) continue;
				const FSceneView* Vi = Views[v]; FDynamicMeshBuilder B(Vi->GetFeatureLevel(), 8, 0, false); B.ReserveVertices(Pecas.Num() * 4 + Fios.Num() * 160); B.ReserveTriangles(Pecas.Num() * 2 + Fios.Num() * 160);
				FMonta M{ B, V3(Vi->ViewMatrices.GetViewOrigin()), V3(Vi->GetViewRight()), V3(Vi->GetViewUp()), V3(Vi->GetViewDirection()) };
				// do mais longe para o mais perto; o que só soma luz não precisa de ordem, mas também não atrapalha
				TArray<TPair<float, int32>> Ordem; Ordem.Reserve(Pecas.Num()); for (int32 i = 0; i < Pecas.Num(); i++) Ordem.Emplace(M.Longe(Pecas[i].P), i);
				Ordem.Sort([](const TPair<float, int32>& a, const TPair<float, int32>& b) { return a.Key > b.Key; });
				for (const TPair<float, int32>& O : Ordem) M.Peca(Pecas[O.Value]);
				for (const FDKFio& F : Fios) M.Fio(F);
				B.GetMesh(FMatrix::Identity, Mat->GetRenderProxy(), SDPG_World, true, false, v, Coletor);
			}
		}
		virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* Vi) const override
		{
			FPrimitiveViewRelevance R; R.bDrawRelevance = IsShown(Vi) && (Pecas.Num() || Fios.Num()); R.bDynamicRelevance = true; R.bRenderInMainPass = ShouldRenderInMainPass(); R.bShadowRelevance = false;
			Relevancia.SetPrimitiveViewRelevance(R); return R;
		}
		virtual bool CanBeOccluded() const override { return false; }
	private:
		UMaterialInterface* Mat; FMaterialRelevance Relevancia; TArray<FDKPeca> Pecas; TArray<FDKFio> Fios;
	};
}

UDKLote::UDKLote(const FObjectInitializer& Init) : Super(Init)
{
	SetUsingAbsoluteLocation(true); SetUsingAbsoluteRotation(true); SetUsingAbsoluteScale(true); SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CastShadow = false; bReceivesDecals = false; bUseAsOccluder = false; bAffectDynamicIndirectLighting = false; bAffectDistanceFieldLighting = false; SetGenerateOverlapEvents(false); PrimaryComponentTick.bCanEverTick = false;
}

void UDKLote::Usar(UMaterialInterface* M, int32 Ordem) { Mat = M; TranslucencySortPriority = Ordem; MarkRenderStateDirty(); }
void UDKLote::Mandar(TArray<FDKPeca>&& P, TArray<FDKFio>&& F) { const bool bNada = P.IsEmpty() && F.IsEmpty(); if (bNada && bVazio) return; bVazio = bNada; Pecas = MoveTemp(P); Fios = MoveTemp(F); MarkRenderDynamicDataDirty(); }
FPrimitiveSceneProxy* UDKLote::CreateSceneProxy() { return new FProxy(this); }

void UDKLote::SendRenderDynamicData_Concurrent()
{
	Super::SendRenderDynamicData_Concurrent();
	if (!SceneProxy) return;
	FProxy* Px = static_cast<FProxy*>(SceneProxy);
	ENQUEUE_RENDER_COMMAND(DKLote)([Px, P = MoveTemp(Pecas), F = MoveTemp(Fios)](FRHICommandListBase&) mutable { Px->Receber(MoveTemp(P), MoveTemp(F)); });
	Pecas.Reset(); Fios.Reset();
}
