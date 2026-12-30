#include "DKPonte.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FLinearColor DK::Cor(const std::string& Hex) { return FLinearColor(FColor::FromHex(Texto(Hex))); }

UMaterialInterface* DK::Material(const TCHAR* Nome) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materiais/%s.%s"), Nome, Nome)); }
UStaticMesh* DK::Forma(const TCHAR* Nome) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Arena/%s.%s"), Nome, Nome)); }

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
	if (FString S; !FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Dados/formas_pedras.json"))) || !Novo->lerFormas(Simples(S))) UE_LOG(LogTemp, Error, TEXT("Sem a forma das pedras: elas vão quebrar inteiras"));
	if (FString S; !FFileHelper::LoadFileToString(S, *(FPaths::ProjectContentDir() / TEXT("Dados/praca.json"))) || !Novo->lerPraca(Simples(S))) { UE_LOG(LogTemp, Error, TEXT("Sem Dados/praca.json: a Praça Sete fica de fora")); }
	else if (TArray<uint8> B; !FFileHelper::LoadFileToArray(B, *(FPaths::ProjectContentDir() / TEXT("Dados/predios.bin"))) || !Novo->lerEstruturas(B.GetData(), B.Num())) { Novo->estruturas.clear(); Novo->qualEstrutura.clear(); UE_LOG(LogTemp, Error, TEXT("Sem Dados/predios.bin: os prédios da praça não abrem por dentro")); }
	if (TArray<uint8> E; Novo->temPraca && (!FFileHelper::LoadFileToArray(E, *(FPaths::ProjectContentDir() / TEXT("Dados/entorno.bin"))) || !Novo->lerEntorno(E.GetData(), E.Num()))) UE_LOG(LogTemp, Error, TEXT("Sem Dados/entorno.bin: a Praça Sete fica do tamanho antigo"));
	D = MoveTemp(Novo);
	return D.Get();
}
