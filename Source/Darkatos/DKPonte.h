#pragma once
// Passagem entre as regras (metros, Y para cima, pasta Regras) e o Unreal (centímetros, Z para cima)
#include "CoreMinimal.h"
#include "Regras/Regras.h"

class UMaterialInterface;
class UStaticMesh;

/** o espaço da transformação do Soberano, para DKCena e DKArena. Sol: para onde ele fica; T: há quanto tempo a cena está em órbita; Carga: de 0 a 1, quanto o sol se acende. bVolta: não é ela, é a Volta ao Mundo, que mostra a Terra das cenas em volta de Centro, filmada de Olho. Para a subida até lá: Dia, de onde vem o sol da arena; bNoite: é a Praça Sete; Furo: o raio, em km, do buraco que ele deixa nas nuvens */
struct FDKOrbita { FVector Centro = FVector::ZeroVector, Sol = FVector::ForwardVector; float T = 0.f, Carga = 0.f, Altura = 1.f; bool bVolta = false; FVector Olho = FVector::ZeroVector, Dia = FVector::UpVector; bool bNoite = false; float Furo = 0.1f; };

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
	/** energia preta (a do Marcão): não dá para somar luz preta: os efeitos usam a cor pura (FDKPaleta) e o resto usa este roxo */
	inline bool Preta(const std::string& Hex) { const FLinearColor C = Cor(Hex); return C.R + C.G + C.B < 0.03f; }
	UMaterialInterface* Material(const TCHAR* Nome); // de Content/Materiais
	UStaticMesh* Forma(const TCHAR* Nome); // de Content/Arena
	inline FLinearColor CorLuz(const std::string& Hex) { return Preta(Hex) ? FLinearColor(0.2f, 0.08f, 0.62f) : Cor(Hex); }
	/** amortecimento que não depende da taxa de quadros */
	inline float Amort(float K, float Dt) { return 1.f - FMath::Exp(-K * Dt); }
	/** números de Content/Dados, lidos uma vez; nulo se houver erro (sai no log) */
	const dk::Dados* Dados();
}
