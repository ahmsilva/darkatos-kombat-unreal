#pragma once
// Modo Torre: sobe andar por andar contra o elenco e, no topo, enfrenta o chefão. Traduzido de src/torre.js; as telas ficam em DKTelas.cpp.
#include "Regras.h"

namespace dk
{
struct TipoTorre { std::string id, nome; std::vector<std::string> andares; double bate, couro; }; // andares de baixo para cima: o nível do computador; o último é o chefão
const std::vector<TipoTorre>& torres();
const TipoTorre* torre(const std::string& id);

/** os rivais dos andares comuns: roda o elenco inteiro antes de repetir e nunca põe o mesmo duas vezes seguidas */
std::vector<std::string> rivais(const std::vector<std::string>& ids, const std::string& eu, int n, const std::function<double()>& ale);

/** a subida em andamento */
struct Subida
{
	std::string eu, tipo; std::vector<std::string> rivais; int andar = 0, quedas = 0;
	bool ativa() const { return !tipo.empty(); }
	const TipoTorre& t() const { return *torre(tipo); }
	int total() const { return static_cast<int>(t().andares.size()); }
	bool venceu() const { return andar >= total(); }
	bool noChefe() const { return andar == total() - 1; }
	bool sombra() const { return eu == "raff"; } // quem está no topo: o Raff ou, se é ele quem sobe, a sombra dele
	void comeca(const std::vector<std::string>& ids, const std::string& quem, const std::string& qual, const std::function<double()>& ale);
	/** ganhou: sobe um andar; perdeu: conta a queda e fica onde está */
	void resultado(bool ganhou) { if (ganhou) andar++; else quedas++; }
	/** preenche quem luta e com que força */
	void prepara(Opcoes& op) const;
	/** uma linha para guardar em disco; vazia quando não há o que guardar */
	std::string guarda() const;
	/** só aceita uma subida que ainda faça sentido */
	bool abre(const std::string& linha, const std::vector<std::string>& ids);
};
}
