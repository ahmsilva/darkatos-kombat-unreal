#pragma once
#include "CoreMinimal.h"
#include "DKPonte.h"

/** Câmera da luta: tradução de camera() de src/main.js, em metros. Na tela dividida há uma para cada jogador. */
struct FDKCamera
{
	/** devolve lugar, giro e abertura (graus na horizontal, para a proporção da tela) */
	void Atualizar(dk::Partida& P, int32 Quem, float Dt, float Proporcao, bool bDividida);
	void Soltar() { bPronta = false; }
	/** round novo: esquece para onde olhava, senão a câmera começa de lado e gira até o rival */
	void Zerar(int32 Quem) { bPronta = bClose = false; Falando = -1; Yaw = Quem ? 0.0 : UE_PI; GiroOlho = Alto = 0; }
	double TTremor = 0;
	FVector Lugar = FVector::ZeroVector; FRotator Giro = FRotator::ZeroRotator; float Abertura = 80.f;
	bool bCortou = false; // a imagem pulou: nada de rastro entre o quadro velho e o novo
private:
	double Yaw = UE_PI, GiroOlho = 0, Alto = 0, Fov = 58; int32 Falando = -1; dk::V Pos, Olha; bool bPronta = false, bClose = false, bCena = false; int32 Plano = 0; // Plano: qual tomada da transformação está no ar; 0 é nenhuma
};
