#pragma once
#include "CoreMinimal.h"
#include "DKPonte.h"

/** Câmera da luta: tradução de camera() de src/main.js, em metros. A tela dividida entra na etapa dos modos. */
struct FDKCamera
{
	/** devolve lugar, giro e abertura (graus na horizontal, para a proporção da tela) */
	void Atualizar(dk::Partida& P, float Dt, float Proporcao);
	void Soltar() { bPronta = false; }
	FVector Lugar = FVector::ZeroVector; FRotator Giro = FRotator::ZeroRotator; float Abertura = 80.f;
	bool bCortou = false; // a imagem pulou: nada de rastro entre o quadro velho e o novo
private:
	double Yaw = UE_PI, GiroOlho = 0, Alto = 0, Fov = 58, TTremor = 0; dk::V Pos, Olha; bool bPronta = false, bClose = false, bCena = false;
};
