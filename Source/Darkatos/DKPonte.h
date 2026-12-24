#pragma once
// Passagem entre as regras (metros, Y para cima, pasta Regras) e o Unreal (centímetros, Z para cima)
#include "CoreMinimal.h"
#include "Regras/Regras.h"

namespace DK
{
	inline FVector Dir(const dk::V& V) { return FVector(V.x, V.z, V.y); }
	inline FVector Lugar(const dk::V& V) { return Dir(V) * 100.0; }
	inline dk::V DeLugar(const FVector& V) { return dk::V(V.X / 100.0, V.Z / 100.0, V.Y / 100.0); }
	inline FString Texto(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	/** maiúsculas com acento: o ToUpper do Unreal só troca letras sem acento */
	inline FString Maiusculas(FString S) { for (TCHAR& C : S) if ((C >= TEXT('a') && C <= TEXT('z')) || (C >= 0xE0 && C <= 0xFE && C != 0xF7)) C -= 0x20; return S; }
	inline std::string Simples(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
	/** "#ff2414" vira cor linear */
	FLinearColor Cor(const std::string& Hex);
	/** amortecimento que não depende da taxa de quadros */
	inline float Amort(float K, float Dt) { return 1.f - FMath::Exp(-K * Dt); }
	/** números de Content/Dados, lidos uma vez; nulo se houver erro (sai no log) */
	const dk::Dados* Dados();
}
