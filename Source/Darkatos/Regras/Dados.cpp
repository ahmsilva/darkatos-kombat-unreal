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
	g.vezes = std::max(1, static_cast<int>(j.n("vezes", 1))); g.passo = j.n("passo"); g.some = j.b("some"); g.agarra = j.b("agarra");
	g.zona = j.s("zona", "corpo"); g.membro = j.s("membro"); g.lado = static_cast<int>(j.n("lado", 1)); g.varre = j.b("varre");
	return g;
}
}

Dados::Dados() = default;
Dados::~Dados() = default;
namespace
{
bool lerForma(const Json& p, int lados, int niveis, FormaPedra& f)
{
	f.lados = lados; f.niveis = niveis; f.y0 = p.n("y0"); f.y1 = p.n("y1"); f.centro = p.n("centro"); for (const Json& x : p["borda"].lista) f.borda.push_back(static_cast<float>(x.num)); for (const Json& x : p["raio"].lista) { f.raio.push_back(static_cast<float>(x.num)); f.rmax = std::fmax(f.rmax, x.num); }
	return lados >= 3 && niveis >= 2 && f.borda.size() == static_cast<size_t>(lados) && f.raio.size() == static_cast<size_t>(lados) * niveis;
}
}
bool Dados::lerFormas(const std::string& texto)
{
	Json j; if (!abrir(texto, j) || j["pedras"].lista.size() != pedras.size()) return false;
	const int lados = static_cast<int>(j.n("lados")), niveis = static_cast<int>(j.n("niveis")); std::vector<FormaPedra> novas;
	for (const Json& p : j["pedras"].lista) { FormaPedra f; if (!lerForma(p, lados, niveis, f)) return false; novas.push_back(std::move(f)); }
	formas = std::move(novas); for (size_t i = 0; i < pedras.size(); i++) pedras[i].forma = &formas[i]; return true;
}
double Dados::Muro::em(double x, double z) const
{
	if (!n) return 99; const double u = std::fmin(n - 1.001, std::fmax(0.0, (x - x0) / passo)), v = std::fmin(n - 1.001, std::fmax(0.0, (z - z0) / passo)); const int i = static_cast<int>(u), k = static_cast<int>(v); const double a = u - i, b = v - k; const float* p = &d[static_cast<size_t>(k) * n + i];
	return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[n] * (1 - a) + p[n + 1] * a) * b;
}
V Dados::Muro::sai(double x, double z) const { V g(em(x + 0.8, z) - em(x - 0.8, z), 0, em(x, z + 0.8) - em(x, z - 0.8)); if (g.tam2() < 1e-9) g = V(-x, 0, -z); if (g.tam2() < 1e-9) g = V(1, 0, 0); g.normaliza(); return g; }
double Dados::Muro::ate(const V& de, const V& dir, double max, double folga) const { if (!n) return max; const double h = std::fmax(1e-6, std::sqrt(dir.x * dir.x + dir.z * dir.z)); for (double s = 0; s < max;) { const double f = em(de.x + dir.x * s, de.z + dir.z * s) - folga; if (f <= 0) return s; s += std::fmax(0.2, f / h * 0.8); } return max; }
bool Dados::lerPraca(const std::string& texto)
{
	Json j; if (!abrir(texto, j) || j["pedras"].lista.empty() || j.n("raioArena") < 20) return false; std::vector<FormaPedra> novas; std::vector<Pedra> as;
	for (const Json& p : j["formas"].lista) { FormaPedra f; if (!lerForma(p, static_cast<int>(p.n("lados")), static_cast<int>(p.n("niveis")), f)) return false; f.inteira = true; if (j.tem("cel")) f.cel = j.n("cel"); novas.push_back(std::move(f)); }
	formasPraca = std::move(novas);
	for (const Json& p : j["pedras"].lista) { const size_t k = static_cast<size_t>(p.n("forma")); if (k >= formasPraca.size()) return false; as.push_back({ p.n("x"), p.n("z"), p.n("r"), p.n("h"), true }); as.back().forma = &formasPraca[k]; }
	pedrasPraca = std::move(as); RPraca = R; RPraca.raioArena = j.n("raioArena");
	const Json& m = j["muro"]; muro = {}; muro.x0 = m.n("x0"); muro.z0 = m.n("z0"); muro.passo = std::fmax(0.1, m.n("passo", 1)); muro.n = static_cast<int>(m.n("n")); for (const Json& x : m["d"].lista) muro.d.push_back(static_cast<float>(x.num * 0.1)); if (muro.n < 2 || muro.d.size() != static_cast<size_t>(muro.n) * muro.n) muro = {}; // em decímetros
	troncos.clear(); if (j.tem("arvores")) for (const Json& q : j["arvores"].lista) troncos.push_back({ q.n("x"), q.n("z"), std::fmax(0.1, q.n("r", 0.4)), q.n("h", 9), q.n("e", 0.65), q.n("giro"), q.n("tom", 0.5) }); // arquivo antigo: sem árvores nas regras
	predios.clear(); for (const Json& q : j["predios"].lista) { Predio e; e.x = q.n("x"); e.z = q.n("z"); e.alto = std::fmax(4.0, q.n("alto")); const auto& L = q["p"].lista; for (size_t i = 0; i + 1 < L.size(); i += 2) { e.p.push_back(V(L[i].num, 0, L[i + 1].num)); e.raio = std::fmax(e.raio, hipo(L[i].num - e.x, L[i + 1].num - e.z)); } if (e.p.size() < 3) return false; predios.push_back(std::move(e)); }
	return temPraca = true;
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
	}
	for (const auto& q : g["cacadas"].obj)
	{
		auto vetor = [](const Json& j) { const auto& l = j.lista; return l.size() < 3 ? V() : V(l[0].num, l[1].num, l[2].num); };
		auto le = [&](const Json& j) // o "onde" do arquivo é só a direção: a distância sai do alcance do golpe
		{
			Cacada c; c.nome = j.s("nome");
			for (const Json& e : j["etapas"].lista)
			{
				std::vector<Passo> L;
				for (const Json& x : e.lista)
				{
					Passo s; s.golpe = acha(x.s("golpe")); s.tempo = std::fmax(0.05, x.n("tempo", 0.3)); s.fica = std::fmax(0.02, x.n("fica", 0.12)); s.forca = x.n("forca", 30); s.dano = x.n("dano", 12); s.segura = x.b("segura"); s.cruza = x.n("cruza"); s.gira = x.n("gira") * 0.017453292519943295; s.trava = x.n("trava", 0.07); s.quadro = x.b("quadro"); s.jeito = x.s("jeito"); s.gesto = x.s("gesto");
					if (!s.gesto.empty())
					{
						bool existe = false; for (const char* q : { "prende", "barra", "parede", "chao", "prensa", "aperta", "repele", "martela" }) existe = existe || s.gesto == q; if (!existe || (L.empty() && s.gesto != "prende")) { erro = "Caçada \"" + c.nome + "\": gesto desconhecido, ou a etapa não começa por prende"; continue; }
						s.onde = vetor(x["onde"]); s.manda = vetor(x["manda"]); s.arco = vetor(x["arco"]); if (s.segura) s.forca = 0; else if (s.manda.tam2() < 0.01) { erro = "Caçada \"" + c.nome + "\": o gesto que solta precisa de manda"; continue; } else s.manda.normaliza(); L.push_back(s); continue;
					}
					s.onde = vetor(x["onde"]); s.manda = vetor(x["manda"]); s.arco = vetor(x["arco"]); if (s.onde.tam2() < 0.01 || s.manda.tam2() < 0.01) { erro = "Caçada \"" + c.nome + "\": todo passo precisa de onde e manda"; continue; }
					const bool curto = s.golpe && !s.golpe->esp && s.golpe->membro.rfind("foot", 0) != 0; s.onde.normaliza(); s.onde *= x.n("longe", s.golpe && s.golpe->efeito == "metal" ? 3.9 : curto ? 1.12 : 1.3); s.manda.normaliza(); L.push_back(s);
				}
				if (L.empty() || L.back().segura) erro = "Caçada \"" + c.nome + "\": a etapa está vazia ou termina segurando o rival"; else c.etapas.push_back(L);
			}
			if (c.etapas.empty()) erro = "falta uma caçada em " + q.first;
			double soma = 0; int n = 0; for (const auto& e : c.etapas) for (const Passo& s : e) soma += s.dano * std::fmax(R.comboMin, 1 - R.comboCai * n++); if (soma > 0) c.soma = soma;
			return c;
		};
		Cacadas& C = cacadas[q.first]; C.soco = le(q.second["soco"]); C.chute = le(q.second["chute"]); C.some = le(q.second["some"]);
	}
	for (const auto& q : estilos) if (!cacadas.count(q.first)) erro = "falta a caçada de " + q.first + " em golpes.json";
	for (const Json& j : p["personagens"].lista)
	{
		Ficha f; f.obj = novoObj(); const Json& w = j["poderes"];
		f.id = j.s("id"); f.nome = j.s("nome"); f.raio = j.s("raio"); f.golpes = j.s("golpes"); f.cor = j.s("cor"); f.corRaio = j.s("corRaio", f.cor.c_str()); f.corUI = j.s("corUI", f.cor.c_str()); f.corTema = j.s("corTema", f.corUI.c_str()); f.postura = j.s("postura"); f.repouso = j.s("repouso"); f.capa = j.b("capa"); f.estilo = j.s("estilo"); f.modelo = j.s("modelo", f.id.c_str()); f.corMenu = j.s("corUI", f.corRaio.c_str());
		f.especial = j["especial"].s("nome"); f.cena = j["especial"].s("cena"); f.especialAlto = j["especial"].s("nomeAlto");
		f.altura = j.n("altura", 1.8); f.forca = j.n("forca", 1); f.forma = j.n("forma", f.forca); f.velocidade = j.n("velocidade", 1); f.energia = j.n("energia", 1); f.vida = j.n("vida", R.vida); f.ritmo = j.n("ritmo", 1); f.emenda = j.n("emenda", 1); f.avanco = j.n("avanco", 13); f.errou = j.n("errou"); { const Json& w = j["jeito"]; Jeito& q = f.jeito; q.ataca = w.n("ataca", 1); q.atira = w.n("atira", 1); q.foge = w.n("foge", 1); q.habil = w.n("habil", 1); q.some = w.n("some", 1); q.defende = w.n("defende", 1); q.desvia = w.n("desvia", 1); q.longe = w.n("longe", 1); } if (f.vida <= 0 || f.ritmo <= 0) erro = "o personagem " + f.id + " precisa de vida e ritmo maiores que zero"; f.espada = j.b("espada"); f.usaKi = j.b("usaKi"); f.chakra = j.b("chakra");
		f.olhos = w.b("olhos"); f.heroi = w.b("heroi"); f.investida = w.b("investida"); f.metralha = w.b("metralha"); f.duasMaos = w.b("duasMaos"); f.fogo = w.b("fogo"); f.chidori = w.b("chidori"); f.resistencia = w.n("resistencia");
		f.esfera = w.b("esfera"); f.peito = w.b("peito"); f.explode = w.b("explode"); f.chamas = w.b("chamas"); f.metal = w.b("metal"); f.arrasta = w.b("arrasta"); f.pesado = w.b("pesado"); f.voa = w.n("voa", 1) != 0; f.pulos = static_cast<int>(w.n("pulos", 1)); f.passos = static_cast<int>(w.n("passosNoAr", 1)); f.salto = w.n("salto", 1); f.queda = w.n("queda", 1); f.couraca = static_cast<int>(w.n("couraca"));
		f.sopro = w.s("sopro"); f.agarrao = w.s("agarrao"); f.trovao = w.s("trovao"); f.transforma = w.s("transformacao"); f.soberano = w.b("soberano"); f.lendario = w.b("lendario"); f.portoes = w.b("portoes");
		if (!estilos.count(f.golpes)) erro = "o personagem " + f.id + " usa golpes que não existem: " + f.golpes;
		fichas.push_back(f);
	}
	if (erro.empty() && fichas.empty()) erro = "personagens.json está vazio";
	return erro;
}
}
