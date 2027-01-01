#pragma once
#include "CoreMinimal.h"
#include "DKPonte.h"

/** Câmera da luta: tradução de camera() de src/main.js, em metros. As pedras nunca somem na luta: quem desvia delas é a câmera. Na tela dividida há uma para cada jogador. */
struct FDKCamera
{
	/** devolve lugar, giro e abertura (graus na horizontal, para a proporção da tela) */
	void Atualizar(dk::Partida& P, int32 Quem, float Dt, float Proporcao, bool bDividida);
	void Soltar() { bPronta = false; }
	/** round novo: esquece para onde olhava, senão a câmera começa de lado e gira até o rival */
	void Zerar(int32 Quem) { bPronta = bClose = false; Falando = -1; Pressa = Embalo = Inclina = 0; bCorria = false; Vento = FVector::ZeroVector; Yaw = Quem ? 0.0 : UE_PI; GiroCombo = SeqRola = 0; SeqVez = -1; GiroOlho = Alto = GiroPedra = QuerGiro = TMexeu = 0; Livre = 1; Sobe = 0.2; Rato = FVector2D::ZeroVector; }
	FVector2D Rato = FVector2D::ZeroVector; // quanto o mouse andou desde o último quadro, em pixels: gira a câmera livre
	double TTremor = 0; double RolaTroca = 0; int32 Troca = -1; // a etapa do choque de socos que está na tela: em cada uma a câmera pula
	dk::V Soco, SocoVel; double GeloAntes = 0; // o tranco da pancada: a câmera vai um pouco para onde o golpe foi e volta, como quem filma de perto
	double Foco = 0, Borrao = 0; // o anel de foco desta câmera, em cm, e o quanto o fundo borra (ADKModo::Focar)
	FVector Lugar = FVector::ZeroVector; FRotator Giro = FRotator::ZeroRotator; float Abertura = 80.f;
	double Pressa = 0; // de 0 a 1, o quanto quem se segue está voando depressa
	FVector Vento = FVector::ZeroVector; // a velocidade dele nos eixos desta câmera (direita, cima, frente), em m/s, já pesada por Pressa: é por ela que o fundo borra (ADKModo::Borrar)
	bool bCortou = false; // a imagem pulou: nada de rastro entre o quadro velho e o novo
private:
	bool DeEntrada(const dk::Partida& P, dk::V& qPos, dk::V& qOlha, double& fov, double& k, bool& corte);
	bool DeVitoria(const dk::Partida& P, const dk::Lutador& v, const dk::V& W, dk::V& qPos, dk::V& qOlha, double& fov, double& k, bool& corte);
	double SeqGiro = 0, SeqAlto = 0, SeqRola = 0, SeqT = 0, GiroCombo = 0; int32 SeqVez = -1, SeqQual = 0; // a câmera das sequências: de que lado dos dois ela está, a que altura, quanto deita, há quanto tempo está neste ângulo e em que passo. GiroCombo: a volta que ela dá nos combos comuns
	double Sobe = 0.2, TMexeu = 0; // câmera livre: quanto ela olha de cima, em radianos, e há quanto tempo ninguém mexe nela
	double Yaw = UE_PI, GiroOlho = 0, Alto = 0, Fov = 58, Rola = 0; int32 Falando = -1; dk::V Pos, Olha; bool bPronta = false, bClose = false, bCena = false; int32 Plano = 0, Choque = 0; double GiroPedra = 0, QuerGiro = 0, Livre = 1; double Embalo = 0, Inclina = 0; bool bCorria = false; // Embalo: o tranco da arrancada, que passa logo; Inclina: graus que a câmera deita na curva. GiroPedra: quanto a câmera deu a volta para uma pedra não tapar o lutador; Livre: até onde ela pode recuar; Choque: de que lado filma a disputa de raios. Plano: qual tomada da transformação está no ar; 0 é nenhuma
};
