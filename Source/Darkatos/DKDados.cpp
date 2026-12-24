#include "DKDados.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool FDKDados::Carregar(const FString& Arquivo)
{
	FString Texto;
	const FString Caminho = FPaths::ProjectContentDir() / TEXT("Dados") / Arquivo;
	if (!FFileHelper::LoadFileToString(Texto, *Caminho) || !FJsonObjectConverter::JsonObjectStringToUStruct(Texto, this, 0, 0))
	{
		UE_LOG(LogTemp, Error, TEXT("Não consegui ler %s"), *Caminho);
		return false;
	}
	return Golpes.Num() > 0 && Combo.Num() > 0 && ComboChute.Num() > 0;
}
