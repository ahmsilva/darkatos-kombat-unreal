#include "DKPonte.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FLinearColor DK::Cor(const std::string& Hex) { return FLinearColor(FColor::FromHex(Texto(Hex))); }

const dk::Dados* DK::Dados()
{
	static TUniquePtr<dk::Dados> D;
	if (D) return D.Get();
	std::string T[3]; const TCHAR* Nomes[] = { TEXT("regras.json"), TEXT("golpes.json"), TEXT("personagens.json") };
	for (int32 i = 0; i < 3; i++)
	{
		FString S; const FString Caminho = FPaths::ProjectContentDir() / TEXT("Dados") / Nomes[i];
		if (!FFileHelper::LoadFileToString(S, *Caminho)) { UE_LOG(LogTemp, Error, TEXT("Não consegui ler %s"), *Caminho); return nullptr; }
		T[i] = Simples(S);
	}
	TUniquePtr<dk::Dados> Novo = MakeUnique<dk::Dados>();
	const std::string Erro = Novo->ler(T[0], T[1], T[2]);
	if (!Erro.empty()) { UE_LOG(LogTemp, Error, TEXT("Dados da luta: %s"), *Texto(Erro)); return nullptr; }
	D = MoveTemp(Novo);
	return D.Get();
}
