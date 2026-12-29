// Lê os números da luta: Content/Dados/regras.json, golpes.json e personagens.json.
#include "Regras.h"
#include "Rocha.h"
#include <cstdlib>

namespace dk
{
double V::angulo(const V& o) const
{
	const double d = std::sqrt(tam2() * o.tam2());
	if (d == 0) return 3.14159265358979323846 / 2;
	return arco(std::fmax(-1.0, std::fmin(1.0, ponto(o) / d)));
}
uint64_t novoObj() { static uint64_t n = 1000; return ++n; }

namespace
{
struct Json // só o necessário: objeto, lista, texto, número e verdadeiro/falso
{
	enum { Nada, Num, Texto, Lista, Objeto } tipo = Nada;
	double num = 0; std::string txt; std::vector<Json> lista; std::vector<std::pair<std::string, Json>> obj;
	const Json* tem(const char* k) const { for (const auto& p : obj) if (p.first == k) return &p.second; return nullptr; }
	const Json& operator[](const char* k) const { static const Json vazio; const Json* j = tem(k); return j ? *j : vazio; }
	double n(const char* k, double padrao = 0) const { const Json* j = tem(k); return j && j->tipo == Num ? j->num : padrao; }
	bool b(const char* k) const { return n(k) != 0; }
	std::string s(const char* k, const char* padrao = "") const { const Json* j = tem(k); return j && j->tipo == Texto ? j->txt : padrao; }
};
struct Leitor
{
	const char* p; const char* fim; bool ruim = false;
	void pula() { while (p < fim && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
	bool come(char c) { pula(); if (p < fim && *p == c) { p++; return true; } return false; }
	std::string texto()
	{
		std::string s; if (!come('"')) { ruim = true; return s; }
		while (p < fim && *p != '"')
		{
			if (*p == '\\' && p + 1 < fim) { p++; if (*p == 'n') s += '\n'; else if (*p == 't') s += '\t'; else s += *p; p++; }
			else s += *p++;
		}
		if (p < fim) p++; else ruim = true;
		return s;
	}
	Json valor()
	{
		Json j; pula(); if (p >= fim) { ruim = true; return j; }
		if (*p == '{') { p++; j.tipo = Json::Objeto; if (come('}')) return j; do { std::string k = (pula(), texto()); if (!come(':')) ruim = true; if (ruim) return j; j.obj.emplace_back(k, valor()); } while (!ruim && come(',')); if (!come('}')) ruim = true; return j; }
		if (*p == '[') { p++; j.tipo = Json::Lista; if (come(']')) return j; do j.lista.push_back(valor()); while (!ruim && come(',')); if (!come(']')) ruim = true; return j; }
		if (*p == '"') { j.tipo = Json::Texto; j.txt = texto(); return j; }
		if (*p == 't') { p += 4; j.tipo = Json::Num; j.num = 1; return j; }
		if (*p == 'f') { p += 5; j.tipo = Json::Num; return j; }
		if (*p == 'n') { p += 4; return j; }
		char* q = nullptr; j.num = std::strtod(p, &q); j.tipo = Json::Num; if (q == p) ruim = true; else p = q; return j;
	}
};
bool abrir(const std::string& s, Json& j) { Leitor L{ s.data(), s.data() + s.size() }; if (s.size() > 2 && static_cast<unsigned char>(s[0]) == 0xEF) L.p += 3; j = L.valor(); return !L.ruim; }

Golpe golpe(const std::string& id, const Json& j)
{
	Golpe g; g.id = id; g.obj = novoObj();
	g.bate = j.n("bate"); g.dur = j.n("dur"); g.dano = j.n("dano"); g.lanca = j.n("lanca"); g.altura = static_cast<int>(j.n("altura"));
	g.bateAnim = g.bate; g.durAnim = g.dur; if (g.lanca) { g.bate += 0.05; g.dur += 0.07; } // o golpe que arremessa arma mais: é o que dá peso a ele
	g.gira = j.n("gira"); g.alcance = j.n("alcance"); g.carga = j.n("carga"); g.risco = j.n("risco"); g.fio = j.n("fio", 50);
	g.efeito = j.s("efeito"); g.esp = j.b("esp"); g.inteiro = j.b("inteiro");
	g.vezes = std::max(1, static_cast<int>(j.n("vezes", 1))); g.passo = j.n("passo"); g.some = j.b("some");
	g.zona = j.s("zona", "corpo"); g.membro = j.s("membro"); g.lado = static_cast<int>(j.n("lado", 1)); g.varre = j.b("varre");
	return g;
}
}

Dados::Dados() = default;
Dados::~Dados() = default;
bool Dados::lerFormas(const std::string& texto)
{
	Json j; if (!abrir(texto, j) || j["pedras"].lista.size() != pedras.size()) return false;
	const int lados = static_cast<int>(j.n("lados")), niveis = static_cast<int>(j.n("niveis")); std::vector<FormaPedra> novas;
	for (const Json& p : j["pedras"].lista)
	{
		FormaPedra f; f.lados = lados; f.niveis = niveis; f.y0 = p.n("y0"); f.y1 = p.n("y1"); f.centro = p.n("centro"); for (const Json& x : p["borda"].lista) f.borda.push_back(static_cast<float>(x.num)); for (const Json& x : p["raio"].lista) { f.raio.push_back(static_cast<float>(x.num)); f.rmax = std::fmax(f.rmax, x.num); }
		if (lados < 3 || niveis < 2 || f.borda.size() != static_cast<size_t>(lados) || f.raio.size() != static_cast<size_t>(lados) * niveis) return false; novas.push_back(std::move(f));
	}
	formas = std::move(novas); for (size_t i = 0; i < pedras.size(); i++) pedras[i].forma = &formas[i]; return true;
}

std::string Dados::ler(const std::string& regras, const std::string& golpesJson, const std::string& personagens)
{
	Json r, g, p; std::string erro;
	if (!abrir(regras, r)) return "regras.json não é um JSON válido";
	if (!abrir(golpesJson, g)) return "golpes.json não é um JSON válido";
	if (!abrir(personagens, p)) return "personagens.json não é um JSON válido";
#define L(nm) if (r["regras"].tem(#nm)) R.nm = r["regras"].n(#nm); else erro = "falta " #nm " em regras.json";
	DK_REGRAS(L)
#undef L
	for (const Json& j : r["pedras"].lista) pedras.push_back({ j.n("x"), j.n("z"), j.n("r"), j.n("h"), true });
	for (const Json& j : r["niveis"].lista) { Nivel n; n.id = j.s("id"); n.nome = j.s("nome"); n.parado = j.b("parado"); n.mole = j.b("mole"); n.reacao = j.n("reacao"); n.defende = j.n("defende"); n.desvia = j.n("desvia"); n.combo = j.n("combo"); n.ritmo = j.n("ritmo", 1); n.choque = j.n("choque"); n.forca = j.n("forca", 1); niveis.push_back(n); }
	for (const auto& q : g["golpes"].obj) golpes[q.first] = golpe(q.first, q.second);
	investida = golpe("investida", g["investida"]);
	auto acha = [&](const std::string& id) -> const Golpe* { auto i = golpes.find(id); if (i == golpes.end()) { erro = "o golpe " + id + " não existe em golpes.json"; return nullptr; } return &i->second; };
	auto lista = [&](const Json& j) { std::vector<const Golpe*> v; for (const Json& x : j.lista) v.push_back(acha(x.txt)); return v; };
	for (const auto& q : g["estilos"].obj)
	{
		Estilo& E = estilos[q.first]; const Json& j = q.second;
		auto combos = [&](const Json& L, std::vector<Combo>& sai, No& raiz)
		{
			for (const Json& c : L.lista)
			{
				Combo k; k.nome = c.s("nome"); k.cmd = c.s("cmd"); for (const Json& x : c["golpes"].lista) k.golpes.push_back(x.txt);
				No* n = &raiz;
				for (size_t i = 0; i < k.cmd.size(); i++)
				{
					if (k.cmd[i] == 'h') continue;
					const Golpe* gg = i < k.golpes.size() ? acha(k.golpes[i]) : nullptr; const bool existe = n->f.count(k.cmd[i]) > 0; n = &n->f[k.cmd[i]];
					if (!existe) n->golpe = gg;
					if (!gg || n->golpe != gg) erro = "Combo \"" + k.nome + "\": o golpe " + std::to_string(i + 1) + " falta ou é diferente em outro combo com o mesmo começo";
				}
				if (!k.cmd.empty() && k.cmd.back() != 'h') n->nome = k.nome;
				sai.push_back(k);
			}
		};
		combos(j["combos"], E.combos, E.chao); combos(j["ar"], E.ar, E.voo);
		for (const auto& x : j["solto"].obj) E.solto[x.first[0]] = lista(x.second);
		for (const auto& x : j["fecha"].obj) E.fecha[x.first[0]] = acha(x.second.txt);
		for (const auto& x : j["fim"].obj) E.fim[x.first[0]] = acha(x.second.txt);
		for (const auto& x : j["nomes"].obj) E.nomes[x.first[0]] = x.second.txt;
		for (const auto& x : j["forte"].obj) E.forte[std::atoi(x.first.c_str())] = acha(x.second.txt);
		for (const auto& x : j["forteC"].obj) E.forteC[std::atoi(x.first.c_str())] = acha(x.second.txt);
		E.persegue = lista(j["persegue"]); E.persegueC = lista(j["persegueC"]); E.some = acha(j.s("some"));
	}
	for (const Json& j : p["personagens"].lista)
	{
		Ficha f; f.obj = novoObj(); const Json& w = j["poderes"];
		f.id = j.s("id"); f.nome = j.s("nome"); f.raio = j.s("raio"); f.golpes = j.s("golpes"); f.cor = j.s("cor"); f.corRaio = j.s("corRaio", f.cor.c_str()); f.corUI = j.s("corUI", f.cor.c_str()); f.postura = j.s("postura"); f.repouso = j.s("repouso"); f.capa = j.b("capa"); f.estilo = j.s("estilo"); f.modelo = j.s("modelo", f.id.c_str()); f.corMenu = j.s("corUI", f.corRaio.c_str());
		f.especial = j["especial"].s("nome"); f.cena = j["especial"].s("cena");
		f.altura = j.n("altura", 1.8); f.forca = j.n("forca", 1); f.velocidade = j.n("velocidade", 1); f.energia = j.n("energia", 1); f.vida = j.n("vida", R.vida); f.ritmo = j.n("ritmo", 1); f.emenda = j.n("emenda", 1); f.avanco = j.n("avanco", 13); f.errou = j.n("errou"); { const Json& w = j["jeito"]; Jeito& q = f.jeito; q.ataca = w.n("ataca", 1); q.atira = w.n("atira", 1); q.foge = w.n("foge", 1); q.habil = w.n("habil", 1); q.some = w.n("some", 1); q.defende = w.n("defende", 1); q.desvia = w.n("desvia", 1); q.longe = w.n("longe", 1); } if (f.vida <= 0 || f.ritmo <= 0) erro = "o personagem " + f.id + " precisa de vida e ritmo maiores que zero"; f.espada = j.b("espada"); f.usaKi = j.b("usaKi");
		f.olhos = w.b("olhos"); f.heroi = w.b("heroi"); f.investida = w.b("investida"); f.metralha = w.b("metralha"); f.duasMaos = w.b("duasMaos"); f.fogo = w.b("fogo"); f.chidori = w.b("chidori"); f.resistencia = w.n("resistencia");
		f.esfera = w.b("esfera"); f.peito = w.b("peito"); f.furia = w.b("furia"); f.chamas = w.b("chamas"); f.arrasta = w.b("arrasta"); f.pesado = w.b("pesado"); f.couraca = static_cast<int>(w.n("couraca"));
		f.sopro = w.s("sopro"); f.agarrao = w.s("agarrao"); f.trovao = w.s("trovao"); f.transforma = w.s("transformacao"); f.soberano = w.b("soberano"); f.portoes = w.b("portoes");
		if (!estilos.count(f.golpes)) erro = "o personagem " + f.id + " usa golpes que não existem: " + f.golpes;
		fichas.push_back(f);
	}
	if (erro.empty() && fichas.empty()) erro = "personagens.json está vazio";
	return erro;
}
}
