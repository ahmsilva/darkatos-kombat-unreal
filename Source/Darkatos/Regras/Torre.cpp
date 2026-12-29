// Tradução das regras de src/torre.js.
#include "Torre.h"
#include <algorithm>
#include <sstream>

namespace dk
{
const std::vector<TipoTorre>& torres()
{
	static const std::vector<TipoTorre> T = {
		{ "novato", "Torre do Novato", { "facil", "facil", "normal", "normal" }, 0.85, 0.9 },
		{ "guerreiro", "Torre do Guerreiro", { "facil", "normal", "normal", "dificil", "dificil", "normal" }, 0.95, 0.88 },
		{ "campeao", "Torre do Campeão", { "normal", "normal", "normal", "dificil", "dificil", "dificil", "dificil", "dificil" }, 0.95, 0.85 } };
	return T;
}
const TipoTorre* torre(const std::string& id) { for (const TipoTorre& t : torres()) if (t.id == id) return &t; return nullptr; }

std::vector<std::string> rivais(const std::vector<std::string>& ids, const std::string& eu, int n, const std::function<double()>& ale)
{
	std::vector<std::string> L, saco; if (ids.empty()) return L;
	while (static_cast<int>(L.size()) < n)
	{
		if (saco.empty())
		{
			saco = ids; for (int i = static_cast<int>(saco.size()) - 1; i > 0; i--) std::swap(saco[i], saco[std::min(i, static_cast<int>(ale() * (i + 1)))]);
			if (L.empty()) std::stable_partition(saco.begin(), saco.end(), [&](const std::string& x) { return x == eu; }); // a luta contra si mesmo nunca é a primeira
			if (!L.empty() && saco.back() == L.back() && saco.size() > 1) std::rotate(saco.begin(), saco.end() - 1, saco.end());
		}
		L.push_back(saco.back()); saco.pop_back();
	}
	return L;
}

void Subida::comeca(const std::vector<std::string>& ids, const std::string& quem, const std::string& qual, const std::function<double()>& ale) 
{
	eu = quem; tipo = qual; andar = quedas = 0;
	std::vector<std::string> comuns; for (const std::string& x : ids) if (x != "raff") comuns.push_back(x); // o vilão só aparece no topo
	rivais = dk::rivais(comuns, quem, total() - 1, ale);
}
void Subida::prepara(Opcoes& op) const
{
	const TipoTorre& T = t(); const int k = std::min(andar, total() - 1); const bool c = k == total() - 1;
	op.p1 = eu; op.p2 = c ? "raff" : rivais[k]; op.nivel = T.andares[k]; op.chefe = c; op.bate = c ? T.bate : -1; op.couro = c ? T.couro : 1; op.dois = false;
}
std::string Subida::guarda() const
{
	if (!ativa() || venceu()) return "";
	std::string s = eu + " " + tipo + " " + std::to_string(andar) + " " + std::to_string(quedas); for (const std::string& r : rivais) s += " " + r; return s;
}
bool Subida::abre(const std::string& linha, const std::vector<std::string>& ids)
{
	Subida s; std::istringstream i(linha); if (!(i >> s.eu >> s.tipo >> s.andar >> s.quedas) || !torre(s.tipo)) return false;
	for (std::string r; i >> r;) s.rivais.push_back(r);
	auto ok = [&](const std::string& id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); };
	if (!ok(s.eu) || static_cast<int>(s.rivais.size()) != s.total() - 1 || !std::all_of(s.rivais.begin(), s.rivais.end(), ok) || s.andar < 0 || s.andar >= s.total() || s.quedas < 0) return false;
	for (size_t k = 0; k < s.rivais.size(); k++) if (s.rivais[k] == "raff") // subida guardada de antes de o vilão ficar só no topo
		for (const std::string& x : ids) if (x != "raff" && (!k || s.rivais[k - 1] != x) && (k + 1 >= s.rivais.size() || s.rivais[k + 1] != x)) { s.rivais[k] = x; break; }
	*this = s; return true;
}
}
