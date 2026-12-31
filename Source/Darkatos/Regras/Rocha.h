#pragma once
// Pedra que se quebra onde o golpe pega. Guardada como volume: cada ponto de uma grade sabe quanto está para dentro da rocha.
// Cavar é tirar volume; o que fica sem apoio, ou apoiado em pouca pedra, se solta e cai em pedaços. Nada do Unreal aqui.
#include "Regras.h"

namespace dk
{
/** a forma de fábrica de uma pedra: raio por ângulo e altura (Content/Dados/formas_pedras.json). Lugares contados do pé da pedra, no meio dela */
struct FormaPedra
{
	int lados = 0, niveis = 0; double y0 = 0, y1 = 0, centro = 0, rmax = 0, cel = 0.3; bool inteira = false; std::vector<float> raio, borda; // inteira: o que se solta tomba numa peça só, como torre; borda: altura da beira do topo; centro: a do meio; cel: o passo da grade em que ela quebra
	/** metros para dentro da rocha; negativo: fora */
	double campo(const V& p) const;
};
/** a malha de uma grade, na mesma orientação do original (sentido anti-horário visto de fora, Y para cima) */
struct MalhaPedra { std::vector<V> pos, nor; std::vector<float> corte, calor, queima; std::vector<int> tri; };
struct GradePedra
{
	int nx = 0, ny = 0, nz = 0; double cel = 0.3; V o; std::vector<float> f, calor; std::vector<uint8_t> corte, queima;
	size_t em(int x, int y, int z) const { return static_cast<size_t>(x) + nx * (z + static_cast<size_t>(nz) * y); }
	V lugar(int x, int y, int z) const { return { o.x + x * cel, o.y + y * cel, o.z + z * cel }; }
	void abre(int x, int y, int z) { nx = x; ny = y; nz = z; const size_t n = static_cast<size_t>(x) * y * z; f.assign(n, -1.f); calor.assign(n, 0.f); corte.assign(n, 0); queima.assign(n, 0); }
	double campo(const V& p) const;
	void malha(MalhaPedra& m) const;
};
/** um pedaço que se soltou; a grade conta do próprio meio */
struct CacoPedra { GradePedra g; V meio; double volume = 0; };

class Rocha
{
public:
	explicit Rocha(const FormaPedra& f); explicit Rocha(const GradePedra& caco); // o segundo: um pedaço que vai se partir de novo
	double campo(const V& p) const { return g.campo(p); }
	/** para que lado sai da rocha, na horizontal */
	V saida(const V& p) const;
	/** tira o que está a até `raio` da linha de a até b; calor de 0 a 1 deixa a beira em brasa. Devolve quantos metros cúbicos saíram */
	double cavar(const V& a, const V& b, double raio, double calor);
	/** solta o que perdeu o apoio; apoio: com menos do que isto da largura de fábrica numa altura, o que está em cima não se segura. Pancada forte pede mais pedra embaixo */
	std::vector<CacoPedra> romper(double apoio = 0.55);
	/** a pedra inteira, da altura y para cima, vira pedaços */
	std::vector<CacoPedra> despedacar(double y, int n);
	double altura() const; double volume() const { return vol; }
	void passo(double dt) { quente *= expo(-dt * 0.55); }

	GradePedra g; int versao = 1; double quente = 1; std::string cor = "#ffffff"; // quente: quanto da brasa do último golpe ainda resta
private:
	std::vector<int> area0; double vol = 0; bool inteira = false; V sal; // sal: de onde sai o ruído deste golpe
	void contar(std::vector<int>& area);
	void partir(std::vector<float>& solto, std::vector<CacoPedra>& sai, int n);
	bool cortarEm(double y, double torto, std::vector<CacoPedra>& sai, int n);
};
}
