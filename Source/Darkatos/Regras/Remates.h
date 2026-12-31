#pragma once
// O golpe final do choque de socos, um para cada lutador. Aqui fica só a partitura: onde cada um está, em que pose e de onde a câmera olha; o que estoura e o que soa está em Partida::passoRemateProprio.
#include <vector>
namespace dk
{
struct Ficha;
struct Remate
{
	/** alturas a partir do meio dos dois; de CHAO para cima, a partir do chão (CHAO + 1 é um metro acima dele) */
	static constexpr double CHAO = -99;
	/** f: metros para a frente de quem venceu; lado -1: ele passou para trás do rival e olha para cá; reto: chega aqui sem suavizar. Duas chaves coladas são um sumiço */
	struct Lugar { double t, gf, gy, qf, qy; int lado = 1; bool reto = false; };
	struct Pose { double t; const char* nome; double gira = 0, tomba = 0; };
	/** g: graus para o lado; z: distância; alto e olha: da câmera e do alvo; vai: quanto chega perto por segundo; segue: 0 o meio, 1 a meio caminho do rival, 2 o rival, 3 o chão embaixo dele, 4 quem venceu */
	struct Plano { double t, g, z, alto, olha, fov, rola, vai; int segue; };
	struct Risco { double de, ate; };
	double fim = 0; std::vector<Lugar> lugar; std::vector<Pose> eu, ele; std::vector<Plano> cam;
	double espada = 0; std::vector<Risco> risca; // até quando a espada fica fora da bainha, e quando a lâmina deixa rastro
	/** o deste lutador; nulo: quem ainda não tem um usa o de todos, Partida::passoRemate */
	static const Remate* de(const Ficha& f);
};
}
