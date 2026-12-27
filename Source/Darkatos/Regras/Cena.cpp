// Tradução dos roteiros de src/especial.js. Cada cena é uma sequência de trechos; `ini` prepara o trecho e `quadro` roda a cada passo.
#include "Cena.h"
#include <algorithm>

namespace dk
{
namespace
{
const V CIMA(0, 1, 0);
double suave(double k) { return k * k * (3 - 2 * k); }
double mix(double a, double b, double k) { return a + (b - a) * k; }
double lim(double x) { return std::fmin(1.0, std::fmax(0.0, x)); }
V no(const V& p, double y) { return { p.x, y, p.z }; }
V soma(V p, const V& d, double k) { return p.soma(d, k); }
constexpr double SEMPRE = 1e300; // o último trecho das cenas finais fica no ar até o jogador sair da tela de resultado
const std::vector<double>& duracoes(Cena::Qual q, bool final)
{
	static const std::vector<double> D[2][5] = { { { 0.75, 2.05, 2.5, 2.3, 1.75, 1.5, 2.9 }, { 0.75, 2.5, 1.35, 1.15, 1.15, 2.7, 2.9 }, { 0.7, 1.35, 2.5, 0.45, 2.7, 2.8 }, { 0.75, 1.5, 1.2, 2.6, 1.4, 2.2, 2.9 }, { 1 } }, { { 2, 4.3, SEMPRE }, { 1.7, 3.5, 2.9, SEMPRE }, { 1.7, 3.9, SEMPRE }, { 1.9, 2.6, 2.4, SEMPRE }, { 1, 1.5, 1.6, SEMPRE } } }; // os do meteoro e os do olhar são os mesmos das sequências cena_meteoro e cena_olhar de movimentos.json
	return D[final][q];
}
/** quanto pesa cada golpe do caminho: as cenas têm números diferentes deles, e o último sempre completa a mesma soma */
double pesoDosGolpes(Cena::Qual q) { return q == Cena::aco ? 0.7 : 1; }
const char* const LAVA = "#ff3a0a"; const char* const GELIDA = "#a99cff"; const char* const ROXO = "#7a2bff"; const char* const VERDE = "#35ff3a"; // a cor do chão aberto de cada um: Dedos, Marcão, Boris e Raff
}

double Ruina::fundura() const { return fundo * (1 - suave(lim(fecha / 0.75))); }
Ruina Ruina::entre(const Ruina& x, const Ruina& y, double u)
{
	if (!x.viva || !y.viva) return y;
	static double Ruina::* const N[] = { &Ruina::corte, &Ruina::piso, &Ruina::fundo, &Ruina::raso, &Ruina::regiao, &Ruina::calor, &Ruina::racha, &Ruina::acende, &Ruina::arranca, &Ruina::ergue, &Ruina::queima, &Ruina::queimado, &Ruina::fecha, &Ruina::vidro, &Ruina::eletrico };
	Ruina r = y; for (auto m : N) r.*m = mix(x.*m, y.*m, u); r.a = x.a; r.a.rumo(y.a, u); r.b = x.b; r.b.rumo(y.b, u); r.tomba = x.tomba; r.tomba.rumo(y.tomba, u); return r;
}

double Cena::ale(double x, double y) { return x + jogo.ale() * (y - x); }
bool Cena::sorte(double p) { return jogo.ale() < p; }

Cena::Cena(Partida& J, Lutador& A, Lutador& B) : jogo(J), a(A), v(B)
{
	qual = a.cfg.cena == "tempestade" ? tempestade : a.cfg.cena == "flash" ? flash : a.cfg.cena == "meteoro" ? meteoro : aco;
	// sem transformação, se a tempestade fosse acabar com a luta, sai o Olhar Negro no lugar dela; transformado, a tempestade termina na lua
	if (qual == tempestade && !a.transformado() && jogo.decide(&a) && v.vida - resto() <= 1) { qual = olhar_; final = true; temVoz = false; }
	dir.set(a.d3.x, 0, a.d3.z); if (dir.tam2() < 0.01) dir = a.dir; dir.normaliza();
	for (Lutador* q : { &a, &v }) { q->pararRaio(); q->sopro.reset(); q->muda(Est::cine); q->vel = V(); q->dashing = false; q->congelouAgora = false; }
	// no Final Flash a fala termina em "Final..." bem na hora do "FLASH!", então começa mais tarde conforme a duração da gravação
	vozEm = 0; if (qual == flash) { double grito = 0; for (int k = 0; k < 4; k++) grito += duracoes(flash, false)[k]; vozEm = std::fmax(0.0, grito - jogo.saida.duracaoFala(a.lado, "especial_acerto") - 0.08); }
	if (qual == tempestade) vozEm = jogo.saida.restaFala(a.lado) + 0.12;
	prox(); cam.posAntes = cam.pos; cam.olhaAntes = cam.olha;
}
void Cena::prox()
{
	i++; t = 0; const auto& D = duracoes(qual, final);
	// o golpe que decide a luta troca o último trecho pela cena final
	if (!final && !(qual == tempestade && !a.transformado()) && jogo.decide(&a) && i == static_cast<int>(D.size()) - 1 && v.vida - resto() <= 1) { final = true; i = 0; relogio = relogioAntes = 0; }
	if (i >= static_cast<int>(duracoes(qual, final).size())) { fim(); return; }
	viraLado(); lado.normaliza(); ini();
}
void Cena::passo(double dt)
{
	const double dur = duracoes(qual, final)[i]; cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; feraAntes = fera; ruinaAntes = ruina; esferaAntes = esfera; relogioAntes = relogio; relogio += dt; brilhoOlhos.quem = -1; t += dt; const bool pendente = cam.corte; cam.corte = false; // a câmera pode ainda não ter visto o corte do passo anterior
	if (temVoz && (vozEm -= dt) <= 0) { temVoz = false; fala("especial_acerto"); }
	espada[a.lado].fora = espada[a.lado].risca = false; quadro(std::fmin(1.0, t / dur), dt);
	for (Lutador* q : { &a, &v }) { q->t += dt; q->tRajada += dt; q->brilhoHit -= dt; q->pos.y = std::fmax(q == &v && ruina.viva ? -ruina.fundura() : 0.0, q->pos.y); } // só quem apanha entra no buraco
	v.tCombo = 1; if (t >= dur) prox();
	if (cam.corte) { cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; } else cam.corte = pendente;
}
void Cena::fim()
{
	acabou = true; apaga(); fera.visivel = false; for (Lutador* q : { &a, &v }) { q->pos.y = std::fmax(0.0, q->pos.y); q->vel = V(); }
	a.invul = 0.5; a.muda(Est::livre); v.muda(Est::caido); v.comboTomado = 0; a.perseg = 0; jogo.dentro(a.pos); jogo.dentro(v.pos);
	if (matou && !jogo.treino) { v.vida = 0; jogo.nocaute(&v, &a); }
}
void Cena::ini() { if (final) iniFinal(); else if (qual == tempestade) iniTempestade(); else if (qual == aco) iniAco(); else if (qual == meteoro) iniMeteoro(); else iniFlash(); }
void Cena::quadro(double k, double dt) { if (final) passoFinal(k, dt); else if (qual == tempestade) passoTempestade(k, dt); else if (qual == aco) passoAco(k, dt); else if (qual == meteoro) passoMeteoro(k, dt); else passoFlash(k, dt); }

/* ---------- ferramentas ---------- */
/** vira para o lado com mais chão pela frente */
void Cena::encara(double longe_)
{
	if (no(soma(a.pos, dir, longe_), 0).tam() <= 82) return;
	dir.set(-a.pos.x, 0, -a.pos.z); if (dir.tam2() < (longe_ == 100 ? 400 : 200)) dir.set(jogo.ale() - 0.5, 0, 1);
	dir.normaliza(); viraLado(); v.pos = soma(a.pos, dir, 1.05);
}
void Cena::acharEspaco(double d) { encara(d); v.pos = soma(a.pos, dir, 1.05); olhar(a, dir); olhar(v, -dir); }
/** câmera em torno de um ponto: frente, lado e altura em metros */
void Cena::filma(const V& alvo, double f, double l, double h, double oy, double fov, double k, bool corte_)
{
	cam.pos = alvo; cam.pos.soma(dir, f).soma(lado, l); cam.pos.y = std::fmax(0.25, alvo.y + h); cam.olha = alvo; cam.olha.y += oy; cam.fov = fov; cam.k = k; corta(corte_);
}
bool Cena::tampa(const Pedra& q) const
{
	const V &c = cam.pos, &o = cam.olha; const double dx = o.x - c.x, dz = o.z - c.z, d2 = dx * dx + dz * dz, u = std::fmin(0.8, std::fmax(0.0, ((q.x - c.x) * dx + (q.z - c.z) * dz) / (d2 ? d2 : 1)));
	return hipo(c.x + dx * u - q.x, c.z + dz * u - q.z) < q.r + 0.6 && c.y + (o.y - c.y) * u < q.h + 0.5;
}
void Cena::dano(double q)
{
	const double tudo = jogo.R.ultDano * a.multDano; fere(std::fmin(q * pesoDosGolpes(qual) * a.multDano, std::fmax(0.0, tudo * 0.88 - dado)));
}
double Cena::resto() const { return std::fmax(0.0, jogo.R.ultDano * a.multDano - dado); }
void Cena::arremata() { fere(resto()); }
void Cena::fere(double d)
{
	dado += d; v.vida = std::fmax(1.0, v.vida - d); v.brilhoHit = 0.1; v.comboTomado++; a.stats.golpes++; a.stats.dano += d; a.stats.maiorCombo = std::max(a.stats.maiorCombo, v.comboTomado); if (v.vida <= 1) matou = true;
}
void Cena::bate(const V& p, double f, double gelo) { impacto(p, a.cfg.cor, f); tremor(0.5 * f); jogo.congelar(gelo); tocar("punho_forte"); }
/** põe pedras da arena no caminho; elas voltam ao lugar no próximo round */
std::vector<Cena::Alvo> Cena::pedrasNoCaminho(const V& o, std::initializer_list<double> dist)
{
	std::vector<Pedra*> us; for (Pedra& q : jogo.pedras) us.push_back(&q);
	std::stable_sort(us.begin(), us.end(), [](const Pedra* x, const Pedra* y) { return x->r > y->r; }); std::vector<Alvo> l; size_t k = 2;
	for (const double d : dist) { if (k >= us.size()) break; Pedra* q = us[k++]; const V p = soma(o, dir, d); q->x = p.x; q->z = p.z; q->viva = true; q->rocha.reset(); q->h = jogo.D.pedras[q - jogo.pedras.data()].h; l.push_back({ q, d }); }
	return l;
}
void Cena::quebrarPerto(double raio) { for (Pedra& p : jogo.pedras) if (p.viva && hipo(p.x - v.pos.x, p.z - v.pos.z) < raio) jogo.quebrar(p); }
void Cena::limparPerto(const V& o, double raio) { for (Pedra& q : jogo.pedras) if (q.viva && hipo(q.x - o.x, q.z - o.z) < raio) q.viva = false; }
void Cena::maos(V& o, double frente) { o = (a.corpo->mao(false) + a.corpo->mao(true)) * 0.5; o.soma(a.dir, frente); }
double Cena::raioOlhos(double comp, double larg)
{
	rOrig = (a.corpo->rosto(1) + a.corpo->rosto(-1)) * 0.5; rDir = alvoRaio - rOrig; const double d = rDir.tam(); rDir *= 1 / d; mostrar(olhos, rOrig, rDir, comp ? std::fmax(1.0, d * comp) : 0, larg, t); return d;
}
void Cena::faiscas(const V& p, const std::string& cor, double raio, int quantas, double larg) { for (int k = 0; k < quantas; k++) { const V x = p + solto(raio) * 0.4; relampago(x, p + solto(raio), cor, larg, 0.1, 0.16); } }
/** o chão se parte em volta do corte pq; tirar as pedras de cima fica com o roteiro */
void Cena::abre(const V& p, const V& q, const char* cor, double regiao)
{
	ruina = Ruina(); ruina.viva = true; ruina.a = no(p, 0); ruina.b = no(q, 0); ruina.cor = brasa.cor = cor; ruina.regiao = regiao; ruina.semente = ale(0, 30); brasa.onde = no((p + q) * 0.5, 0); tickR = 0; vez = 0;
}
void Cena::voa(double u, const V& topo)
{
	const double q = 1 - u; v.pos = de * (q * q) + topo * (2 * u * q) + ate * (u * u);
	if (u >= 1 && !caiu) { caiu = true; po(ate, 4); pedra(ate, 14, 1, 10); poRasteiro(ate, 6, 0.9); marcar(ate, 2.5); tremor(0.6); tocar("punho_forte"); }
}

/* ---------- Boris: corta o rival para o alto, chama a tempestade, carrega a espada com um raio, faz o céu inteiro cair sobre ele e guarda a espada antes da explosão ---------- */
void Cena::iniTempestade()
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0:
		a.pos.y = v.pos.y = std::fmax(0.0, std::fmin(6.0, v.pos.y)); acharEspaco(34); bate(v.meio(), 1.3, 0.16); dano(35); clarao(0.4); p0 = v.pos; corte(v.meio(), cor, 1.2, 5, 0.35); tocar("esp_forte"); tocar("esp_saca"); break;
	case 1: n = -1; p0 = v.pos; ang = 0; break;
	case 2: // a tempestade se fecha
	{
		jogo.dentro(v.pos, 70); alto = v.pos; a.pos = soma(v.pos, dir, -15); a.pos.y = 0; jogo.dentro(a.pos); if (Pedra* q = jogo.pedraEm(a.pos, 1)) jogo.quebrar(*q);
		olhar(a, dir); sumico(a.pos, cor); po(a.pos, 2); tick = 0.75; ang = -1; som = false; tocar("sumir"); break;
	}
	case 3: // os raios chegam cada vez mais perto e o maior cai na espada
		tick = 0; berrou = false; ang = -1; limparPerto(a.pos, 26); jogo.saida.lascasSomem(0.1); break;
	case 4: fala("especial_grito"); tocar("tempestade_estalo"); bateu = foi = false; vez = 0; tick = 0; ang = -1; chao = no(alto, 0); limparPerto(v.pos, 34); break;
	case 5: v.pos.y = 0.2 - ruina.fundo; tickR = 0; jogo.saida.lascasSomem(0.12); olhar(a, -dir); foi = false; break; // silêncio: guarda a espada de costas
	case 6:
		arremata(); clarao(1.2); explosao(chao, cor, 16); explosao(chao, "#c9a6ff", 11); explosao(chao, "#ffffff", 7); pedra(chao, 60, 3, 24); po(chao, 9); onda(chao, cor, 30, 0.9); jogo.tremor = 1.4; marcar(chao, 8, "#1c0f33"); tocar("explosao"); quebrarPerto(16);
		geiser(chao, 22, 3.5, ROXO); detritos(chao, chao, ROXO, 1.3, 14); caiu = false; vez = 0;
		for (int k = 0; k < 7; k++) { const V de_{ v.pos.x + ale(-12, 12), 60, v.pos.z + ale(-12, 12) }; raiao(de_, V{ v.pos.x + ale(-7, 7), 0, v.pos.z + ale(-7, 7) }, k ? 0.4 : 1.3, 0.6); }
		longeE = -1; break;
	default: break;
	}
}
void Cena::passoTempestade(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0:
		corteEspada(k < 0.3, 0.8); v.pos.y = p0.y + suave(k) * 7; a.aura = 0.8; filma(a.pos, -0.8, -4.2 - k * 5, 0.5 + k * 1.5, 1 + suave(k) * 3.4, 58, 9, t < 0.03); break;
	case 1: // atravessa o rival no ar várias vezes
	{
		constexpr double D = 0.2; const int nn = static_cast<int>(std::fmin(9.0, std::floor(t / D))); const double g = t / D - nn; v.pos = p0; v.pos.y = p0.y + k * 3.5 + std::sin(t * 9) * 0.15; const V m = v.meio();
		if (nn != n)
		{
			n = nn; const double u = n * 2.35 + 0.4, e = (n % 3 - 1) * 0.42; d3.set(std::sin(u) * std::cos(e), std::sin(e), std::cos(u) * std::cos(e)); de = soma(soma(m, d3, -5.5), CIMA, -1.05); ate = soma(soma(m, d3, 5.5), CIMA, -1.05); foi = false; tocar("esp_vento");
		}
		const double s = g < 0.65 ? suave(g / 0.65) : 1; a.pos = de; a.pos.rumo(ate, s); olhar(a, d3); corteEspada(true, 1); a.aura = 0.5;
		if (g > 0.3 && !foi)
		{
			foi = true; const V p(0, 1.05, 0); relampago(de + p, ate + p, cor, 0.13, 0.3, 0.045); corte(m, cor, n * 1.13, 4.2, 0.26); faiscas(m, cor, 1.4, 4, 0.035); impacto(m, a.cfg.cor, 0.5); tremor(0.4); jogo.congelar(0.035); tocar("esp_corte"); dano(9.5); vira = n % 2 != 0;
		}
		const double r = 1 + t * 0.55; cam.pos = v.pos; cam.pos.soma(lado, -std::cos(r - 1) * 7.6).soma(dir, std::sin(r - 1) * 7.6 - 1); cam.pos.y = v.pos.y + 0.2; cam.olha = v.pos; cam.olha.y += 0.9; cam.fov = 52; cam.k = 14; corta(t < 0.03); break;
	}
	case 2:
	{
		const double b = suave(std::fmin(1.0, t / 1.4)); if (t >= 0.36 && !som) { som = true; tocar("tempestade_faiscas"); } // acaba bem na hora do rugido
		ceuFecha(b, t); v.pos = alto; v.pos.y += std::sin(t * 3) * 0.12; a.aura = 0.5 + b * 0.5; if (t > 0.95) corteEspada(false, 1);
		if (b > 0.4 && sorte(0.1)) { const double g = ale(0, 6.28), d = ale(20, 60); caiRaio(V{ a.pos.x + std::cos(g) * d, 0, a.pos.z + std::sin(g) * d }, ale(0.25, 0.5), 0.35); }
		if (t > 1.05 && (tick -= dt) <= 0) { tick = 0.3; const V p = a.corpo->ponta(); caiRaio(p, 0.28, 0.35, 5); faiscas(p, cor, 1.1, 4, 0.035); onda(p, cor, 3, 0.3); clarao(0.35); tremor(0.5); pedra(a.pos, 3, 2, 8); }
		const int nn = t < 0.95 ? 0 : t < 1.75 ? 1 : 2; const bool troca = nn != ang; ang = nn; const double z = a.cfg.altura;
		if (!nn) { cam.pos = a.pos; cam.pos.soma(a.dir, 1.75 - t * 0.25).soma(lado, 0.35); cam.pos.y = z * 0.9; cam.olha = a.pos; cam.olha.y += z * 0.915; cam.fov = 26; if (t > 0.25 && sorte(0.3)) faiscas(a.meio(), cor, 0.8, 1, 0.012); } // faíscas em volta, antes de erguer a espada
		else if (nn == 1) { cam.pos = a.pos; cam.pos.soma(a.dir, 3.4).soma(lado, -1.6); cam.pos.y = 0.35; cam.olha = a.pos; cam.olha.y += 1.9; cam.fov = 62; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, -9).soma(lado, 5); cam.pos.y = 1.6; cam.olha = soma(a.pos, a.dir, 6); cam.olha.y = 8.5; cam.fov = 70; }
		cam.k = 9; corta(troca); break;
	}
	case 3:
	{
		ceuFecha(1, 2.5 + t); corteEspada(false, 1); v.pos = alto; v.pos.y += std::sin(t * 3) * 0.12; a.aura = 1; const V p = a.corpo->ponta();
		if (t < 1.1) // a tempestade fecha o cerco atrás dele: cada raio cai mais perto
		{
			if ((tick -= dt) <= 0) { tick = 0.17 - t * 0.09; const double d = mix(58, 9, t / 1.1) * ale(0.8, 1.15); V q = soma(a.pos, dir, -d); q.soma(lado, ale(-0.9, 0.9) * (d + 6)); q.y = 0; caiRaio(q, ale(0.3, 0.55), 0.4); tremor(0.2 + t * 0.3); if (vez++ % 3 == 0) tocar("relampago"); }
		}
		else if (!berrou) { berrou = true; tocar("relampago_forte"); tocar("trovao"); clarao(0.6); jogo.tremor = 1.1; caiRaio(p, 1.1, 0.75, 4); for (int q = 0; q < 3; q++) caiRaio(p, 0.35, 0.5, 26); onda(p, cor, 16, 0.7); po(a.pos, 3); pedra(a.pos, 10, 2, 10); tick = 0.12; }
		else if ((tick -= dt) <= 0) // a espada carregada solta descargas no chão e puxa outras do céu
		{
			tick = 0.09; const double g = ale(0, 6.28), d = ale(2, 6); relampago(p, V{ a.pos.x + std::cos(g) * d, 0.05, a.pos.z + std::sin(g) * d }, cor, 0.05, 0.14, 0.13); faiscas(p, cor, 1, 2, 0.03);
			if (vez++ % 3 == 0) { V q = soma(alto, dir, ale(14, 48)); q.soma(lado, ale(-34, 34)); q.y = 0; caiRaio(q, ale(0.35, 0.6), 0.4); tocar("relampago"); }
		}
		const bool perto = t > 1.1, troca = perto != (ang == 9) || t < 0.03; ang = perto ? 9 : 8;
		if (perto) { const double q = t - 1.1; cam.pos = a.pos; cam.pos.soma(dir, -6.2 + q * 0.7).soma(lado, 2.4); cam.pos.y = 0.8; cam.olha = soma(a.pos, dir, 6); cam.olha.y = 5.2; cam.fov = 66; }
		else { cam.pos = a.pos; cam.pos.soma(dir, 7.5 - t * 1.5).soma(lado, -3.5); cam.pos.y = 0.7; cam.olha = soma(a.pos, dir, -8); cam.olha.y = 10; cam.fov = 76; }
		cam.k = 8; corta(troca); break;
	}
	case 4: // o céu inteiro cai em cima do rival, cada vez mais depressa, e no fim vem o maior de todos
	{
		constexpr double T = 1.08; ceuFecha(1, 4.8 + t); corteEspada(t < 0.3, 1); a.aura = 0.8; const int nn = t < 0.55 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!bateu)
		{
			v.pos = alto; v.pos.y += ale(-0.08, 0.08); const V m = v.meio();
			if (t < T - 0.16 && (tick -= dt) <= 0) { tick = 0.15 - t * 0.09; caiRaio(m, ale(0.3, 0.55), 0.32, 16); faiscas(m, cor, 1.6, 3, 0.04); tremor(0.45); if (vez++ % 2 == 0) tocar(sorte(0.5) ? "relampago" : "relampago_forte"); if (sorte(0.6)) { const double g = ale(0, 6.28), d = ale(5, 20); caiRaio(V{ chao.x + std::cos(g) * d, 0, chao.z + std::sin(g) * d }, ale(0.25, 0.45), 0.35); } }
			if (t >= T - 0.06 && !foi) { foi = true; raiao(V{ chao.x + 2, 72, chao.z - 1.5 }, chao, 2.1, 0.75); for (int q = 0; q < 5; q++) { const double g = q * 1.257 + ale(-0.3, 0.3); raiao(V{ chao.x + std::cos(g) * 26, 66, chao.z + std::sin(g) * 26 }, V{ chao.x + std::cos(g) * 2.5, 0, chao.z + std::sin(g) * 2.5 }, 0.55, 0.6); } } // a descarga leva 0,06 s para chegar ao chão
		}
		else { const double q = std::fmin(1.0, (t - T) / 0.12); v.pos.y = q < 1 ? alto.y * (1 - q * q) : std::fmin(0.0, 0.2 - ruina.fundo); if ((tick -= dt) <= 0) { tick = 0.13; const double g = ale(0, 6.28), d = ale(3, 15); caiRaio(V{ chao.x + std::cos(g) * d, 0, chao.z + std::sin(g) * d }, ale(0.3, 0.5), 0.35); } }
		if (bateu) // o chão se parte em placas, e a eletricidade começa a erguê-las
		{
			const double h = t - T, s = suave(lim(h / 0.4)); ruina.corte = 3.4 * s; ruina.fundo = 0.5 + 2.2 * s; ruina.piso = 2; ruina.ergue = 0.9 * suave(lim(h / 0.6)); ruina.arranca = 0.6 * s; ruina.racha = 4 + 16 * lim(h / 0.6);
			ruina.acende = 1; ruina.eletrico = 1; ruina.calor = 0.8 * s; ruina.queima = 4 + 8 * s; ruina.queimado = s; brasa.forca = 0.75 * lim(h / 0.15);
		}
		if (!bateu && t >= T)
		{
			bateu = true; dano(55); clarao(1.1); jogo.tremor = 1.5; jogo.congelar(0.12); tocar("tempestade_explosao"); onda(no(chao, 0.4), cor, 24, 0.7); pedra(chao, 34, 3, 18); po(chao, 7); marcar(chao, 6, "#1c0f33");
			abre(chao, chao, ROXO, 12); detritos(chao, chao, ROXO, 1, 10); poRasteiro(chao, 18, 1.3);
			for (int x = 0; x < 12; x++) { const double an = x * 0.524 + ale(-0.2, 0.2), r = ale(8, 17); const V q(chao.x + std::cos(an) * r, 0.15, chao.z + std::sin(an) * r); relampago(V(chao.x, 0.3, chao.z), q, cor, 0.26, 0.5, 0.09); V m = chao; marcar(m.rumo(q, 0.75), 1.3, "#1c0f33"); }
		}
		if (!nn) { cam.pos = alto; cam.pos.soma(lado, -8 + t).soma(dir, 4.5); cam.pos.y = alto.y - 3.2; cam.olha = alto; cam.olha.y += 2.6; cam.fov = 66; cam.k = 16; }
		else { cam.pos = chao; cam.pos.soma(lado, -24).soma(dir, 10); cam.pos.y = bateu ? 5 : 2.2; cam.olha = soma(chao, dir, -3); cam.olha.y = bateu ? 1.5 : 12; cam.fov = bateu ? 62 : 78; cam.k = 12; }
		corta(troca); break;
	}
	case 5:
	{
		ceuFecha(1, 5 + t); const bool guarda = t > 0.95; if (!guarda) corteEspada(false, 0.6); a.aura = 0.1; if (guarda && !foi) { foi = true; tocar("clique"); faiscas(a.corpo->cabo(), cor, 0.4, 3, 0.012); }
		v.pos.y = 0.2 - ruina.fundo; ruina.ergue = 0.9 + 1.7 * suave(k); ruina.racha = 20 + k * 3; brasa.forca = 0.6 + 0.15 * std::sin(t * 21); // as placas flutuam atrás dele, esperando o golpe
		if ((tickR -= dt) <= 0) { tickR = 0.16; auto placa = [&] { const double g = ale(0, 6.28), d = ale(2.5, 8); return V(chao.x + std::cos(g) * d, ruina.ergue * ale(0.4, 1.4), chao.z + std::sin(g) * d); }; const V x = placa(); relampago(x, placa(), cor, 0.09, 0.16, 0.12); if (vez++ % 4 == 0) brasas(chao, ROXO, 7, 26); }
		const double an = ale(0, 6.28), r = ale(0, 9); V p(v.pos.x + std::cos(an) * r, 0, v.pos.z + std::sin(an) * r); if (sorte(0.7)) { V q = soma(p, dir, ale(2, 5)); p.y = ale(0, 2); q.y = ale(0.1, 3); relampago(p, q, cor, 0.06, 0.15, 0.12); } p.y = 0.15; brilho(p, V(0, ale(1, 4), 0), cor, 0.25, 0.6);
		cam.pos = a.pos; cam.pos.soma(a.dir, 3.5 - k * 0.7).soma(lado, -0.9); cam.pos.y = 1.05; cam.olha = soma(a.pos, lado, 0.25); cam.olha.y += 1.12; cam.fov = 48; cam.k = 9; corta(t < 0.03); break;
	}
	case 6:
	{
		ceuFecha(1 - suave(lim((t - 0.9) / 1.6)), 6.5 + t); a.aura = 0.15; if (t < 0.9 && sorte(0.13)) caiRaio(V{ v.pos.x + ale(-12, 12), 0, v.pos.z + ale(-12, 12) }, ale(0.3, 0.55), 0.4);
		if (sorte(0.5)) { const V p{ v.pos.x + ale(-6, 6), ale(0, 2), v.pos.z + ale(-6, 6) }; poeira(p, V(0, ale(1, 3), 0), "#4d3f66", 2.2, 1.2, 1.2, 0.4); }
		// as placas despencam, a cratera se abre até o fim e depois assenta debaixo da fumaça, levando o rival de volta ao nível do chão
		const double solta_ = lim(t / 0.45), g = suave(lim(t / 0.6)); ruina.ergue = 2.6 * (1 - solta_ * solta_); ruina.corte = 3.4 + 2.6 * g; ruina.fundo = 2.7 + 1.8 * g; ruina.piso = 2 + g; ruina.arranca = 0.6 + 0.6 * g; ruina.calor = 1; ruina.racha = 23 + 10 * lim(t / 0.8); brasa.forca = 1; assenta(suave(lim((t - 1.2) / 1.4)));
		if (solta_ >= 1 && !caiu) { caiu = true; poRasteiro(chao, 18, 1.8); fumaceira(chao, 5, 2, "#4d3f66"); pedra(chao, 24, 4, 9); tremor(0.9); tocar("punho_forte"); }
		const double u = lim(t / 0.95), piso_ = std::fmin(0.0, 0.1 - ruina.fundura()); v.pos = chao; v.pos.y = piso_ + std::sin(u * 3.14159265358979323846) * 6;
		const int costas = t < 1.35; if (costas) { cam.pos = a.pos; cam.pos.soma(a.dir, 4.6 + t * 0.4).soma(lado, -1.7); cam.pos.y = 0.8; cam.olha = soma(a.pos, lado, 0.8); cam.olha.y += 1.9; cam.fov = 60; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 2.5).soma(lado, 0.9); cam.pos.y = 1.35; cam.olha = a.pos; cam.olha.y += 1.35; cam.fov = 44; }
		cam.k = 8; if (costas != longeE) { corta(); if (!costas) fala("especial_fim"); } longeE = costas; break;
	}
	default: break;
	}
}

/* ---------- Dedos: atravessa o rival nas montanhas, abre uma vala no chão e termina com a visão de calor em força total ---------- */
void Cena::iniAco()
{
	switch (i)
	{
	case 0: // soco no estômago, quase parado no tempo
		a.pos.y = v.pos.y = std::fmax(1.4, v.pos.y); a.pos = soma(v.pos, dir, -1.05); encara(100); olhar(a, dir); olhar(v, -dir); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.5); break;
	case 1: p0 = a.pos; y0 = a.pos.y; pedras = pedrasNoCaminho(a.pos, { 26, 50, 78 }); tocar("barreira_forte"); onda(a.meio(), "#ffffff", 9, 0.6); explosao(a.meio(), "#ffffff", 2.4); po(a.pos, 5); clarao(0.6); break;
	case 2: // recua a chegada, escondido pelo corte da câmera, até caber na parte plana da ilha tudo o que ainda vai se abrir
		p0 = a.pos; for (int x = 0; x < 110 && no(soma(p0, dir, 57), 0).tam() > 84; x++) p0.soma(dir, -1);
		a.pos = p0; v.pos = no(soma(p0, dir, 1.35), v.pos.y); bateu = false; break;
	case 3: p0 = v.pos; tocar("punho_forte"); tocar("decola_forte"); bate(v.pos, 1.2, 0.08); dano(25); onda(v.pos, "#ffffff", 6, 0.4); marcar(v.pos, 4); a1 = a.pos; break;
	case 4: caiu = false; v.pos.y = 0; limparPerto(soma(v.pos, dir, 8), 22); alvoRaio = v.meio(); tocar("carga"); break; // olhos acendem
	case 5: fala("especial_grito"); tocar("olhos_maxabre"); clarao(0.9); jogo.tremor = 1; p0 = v.pos; tick = 0; va = v.pos - a.pos; va.y = 0; va.normaliza(); a1 = a.pos; y0 = a.pos.y; ang2 = -99; break;
	case 6:
	{
		const V c = epicentro(), m = no(c, 1); apaga(); arremata(); clarao(1.3); explosao(m, a.cfg.corRaio, 13); explosao(m, "#ffb27a", 9); explosao(m, "#ffffff", 6); pedra(m, 60, 3, 22); po(c, 9); onda(c, "#ffffff", 26, 0.8); jogo.tremor = 1.4; marcar(c, 7, "#2c1810"); tocar("explosao"); quebrarPerto(16); p0 = a.pos;
		// o poço estoura: a coluna de lava traz o rival de volta à superfície
		geiser(c, 36, 5.5, LAVA); detritos(c, c, LAVA, 1.7, 28); poRasteiro(c, 22, 1.6); fumaceira(c, 5, 2.4); caiu = false; de = v.pos; ate = soma(c, va, 12.5); jogo.dentro(ate, 84); break;
	}
	default: break;
	}
}
void Cena::passoAco(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0: v.pos.y += 0.0025; a.aura = 0.8; filma(a.pos, 0.6 + k * 0.3, 2.3 - k * 0.5, 0.75, 1.15, 44 - k * 8, 5, t < 0.03); break;
	case 1: // estrondo sônico e travessia das montanhas
	{
		const double d = 104 * (k * k * 0.35 + k * 0.65), y = mix(y0, 3.2, suave(std::fmin(1.0, k * 3))); a.pos = soma(p0, dir, d); a.pos.y = y; v.pos = soma(a.pos, dir, 1.35); v.pos.y = y + 0.35; olhar(a, dir); olhar(v, -dir); if (k < 0.93) tocar("voo");
		for (int x = 0; x < 3; x++) { const V p{ a.pos.x + ale(-1, 1), a.pos.y + ale(0, 2), a.pos.z + ale(-1, 1) }; brilho(p, dir * -26, "#dfeaff", 0.1, 0.25); } if (sorte(0.7)) po(a.pos, 0.6);
		for (Alvo& p : pedras) if (p.q->viva && d + 2.2 > p.d - p.q->r) { jogo.quebrar(*p.q); explosao(v.meio(), "#ffd9a0", 3.2); pedra(v.meio(), 26, 2.2, 16); jogo.tremor = 1; dano(30); jogo.congelar(0.09); tocar("explosao"); tocar("punho_forte"); clarao(0.3); }
		int nn = 3; for (int x = static_cast<int>(pedras.size()) - 1; x >= 0; x--) if (pedras[x].q->viva) nn = x; // um ângulo para cada pedra
		const bool troca = nn != ang; ang = nn;
		if (nn == 0) filma(a.pos, 3, 6.5, 1.2, 1, 58, 16, troca); else if (nn == 1) filma(a.pos, 8.5, -2.6, 0.4, 1, 56, 18, troca); else if (nn == 2) filma(a.pos, -5.5, -2.2, 1.9, 0.8, 74, 18, troca); else filma(a.pos, 5, 7, 2.4, 1, 58, 16, troca);
		break;
	}
	case 2: // esfrega no chão e abre uma vala
	{
		const double q = std::fmin(1.0, k * 4), d = 34 * (1 - (1 - k) * (1 - k)); a.pos = soma(p0, dir, d * 0.7); jogo.dentro(a.pos, 92); a.pos.y = mix(p0.y, 0.55, q); v.pos = soma(a.pos, dir, 0.75); v.pos.y = std::fmax(0.0, a.pos.y - 0.5); olhar(v, -dir); if (Pedra* x = jogo.pedraEm(v.pos, 0.6)) jogo.quebrar(*x);
		if (q >= 1)
		{
			if (!bateu) { bateu = true; bate(v.pos, 1.6, 0.1); dano(45); explosao(v.pos, "#ffcf8a", 1.8); tocar("explosao"); clarao(0.15); }
			if (k < 0.9) { po(v.pos, 1.6); pedra(v.pos, 4, 0.7, 9 * (1.2 - k)); marcar(v.pos, 1.5 + jogo.ale() * 0.6); tremor(0.7 * (1 - k)); }
		}
		filma(a.pos, 5.2 - k * 2.4, 3.2, 0.5, 0.4, 58, 12, t < 0.03); break;
	}
	case 3: // arranca do chão e joga para longe
	{
		const double s = 1 - (1 - k) * (1 - k); v.pos = soma(p0, dir, 15 * s); jogo.dentro(v.pos, 96); v.pos.y = std::sin(std::fmin(1.0, k * 1.05) * 3.14159265358979323846) * 11; a.pos = a1; a.pos.y = mix(0, 7.5, suave(k)); olhar(a, dir); olhar(v, -dir);
		if (sorte(0.6)) poeira(v.meio(), {}, "#d8c39a", 0.6, 0.6, 1, 0.7);
		filma(a1, -4.6, 2.6, 0.5, 3 + k * 4, 66, 7, t < 0.03); if (k > 0.97 && !caiu) { caiu = true; bate(v.pos, 1.3, 0.06); po(v.pos, 5); pedra(v.pos, 18, 1, 12); marcar(v.pos, 3.5); tocar("explosao"); dano(20); }
		break;
	}
	case 4:
	{
		olhar(a, v.pos - a.pos); a.aura = 0.5 + k * 0.5; raioOlhos(0, 0.06 + k * 0.3); const V& o = rOrig;
		for (int x = 0; x < 2; x++) { V p = solto(); p.normaliza(); if (p.ponto(a.dir) > 0) p = -p; brilho(soma(o, p, 1.8), p * -6, cor, 0.05, 0.22); } tremor(k * 0.25); // só por trás da cabeça: na frente está o rosto em brasa
		cam.pos = o; cam.pos.soma(a.dir, 1.75 - k * 0.65).soma(lado, 0.38); cam.pos.y = o.y - 0.12; cam.olha = o; cam.fov = 34; cam.k = 14; corta(t < 0.03); break;
	}
	case 5: // força total: o raio cava, o chão afunda debaixo do rival e ele some no poço em brasa
	{
		constexpr double T = 0.4, FUNDO = 13, TORTO = 7.8; const double f = std::fmin(1.0, t * 5), some = std::fmin(1.0, (2.7 - t) * 5), desce = std::pow(lim((t - 0.45) / 2.2), 1.6), q = lim((t - T) / 2.3); const int nn = t < 0.85 ? 0 : t < 1.55 ? 1 : 2;
		a.pos = soma(a1, va, 6 * suave(k)); a.pos.y = y0 + 4 * suave(k); const V boca = no(soma(p0, va, 5 * suave(lim(t / T))), 0); v.pos = soma(boca, va, TORTO * desce); v.pos.y = -FUNDO * desce; // o poço vai inclinado, no rumo do raio: assim ele nunca atravessa a parede
		olhar(v, -va); olhar(a, va); alvoRaio = v.meio(); alvoRaio.y += 0.1; a.aura = 1; raioOlhos(std::fmin(1.0, t * 6), (2.6 + k * 3.6) * f * std::fmax(0.05, some) * (nn == 2 ? 0.55 : 1));
		if (t >= T && !ruina.viva) { abre(boca, boca, LAVA, 10); detritos(boca, boca, LAVA, 1.1, 16); poRasteiro(boca, 13, 1.2); clarao(0.4); tremor(1); tocar("explosao"); }
		if (ruina.viva)
		{
			ruina.tomba = va * (TORTO * desce); ruina.fundo = FUNDO * desce + 0.25; ruina.corte = 6 * suave(lim((t - T) / 2)); ruina.piso = mix(0.9, 2.6, q); ruina.arranca = suave(lim((t - T) / 1.2)); ruina.racha = 3 + 30 * std::pow(q, 1.3); ruina.acende = lim(t);
			ruina.calor = 0.35 + 0.65 * q; ruina.queima = 4 + 8 * suave(q); ruina.queimado = lim((t - T) * 1.5); brasa.forca = 0.15 + 0.85 * q;
			if ((tickR -= dt) <= 0) // só do lado de lá: do lado de cá está a câmera
			{
				tickR = 0.24; const double g = ale(-1.4, 1.4); const V rumo = va * std::cos(g) + lado * std::sin(g), beira = soma(boca, rumo, ruina.corte + 0.8);
				if (vez % 3 == 0) brasas(boca, LAVA, 3 + ruina.corte * 0.5, 45); else if (vez % 3 == 1) detritos(beira, soma(beira, rumo, ale(4, 8)), LAVA, 0.8, 7); else geiser(soma(boca, rumo, ale(9, 15)), ale(3, 6), 0.5, LAVA); vez++;
			}
		}
		const V p = v.meio(); tremor(0.45 + k * 0.4); brilho(p, {}, cor, nn == 2 ? 1.6 + k * 1.6 : 3 + k * 4, 0.1); brilho(p, V{ ale(-1, 1), ale(0, 1), ale(-1, 1) } * 16, "#ffb27a", 0.35, 0.4); if (desce < 0.1) { po(v.pos, 0.5); if (sorte(0.5)) pedra(v.pos, 2, 0.6, 12); } if (!ruina.viva) marcar(v.pos, 1.8, "#3a1c10");
		if ((tick -= dt) <= 0) { tick = 0.2; dano(13); tocar("olhos_max"); } const bool troca = nn != ang2; ang2 = nn;
		if (nn == 0) { cam.pos = a.pos; cam.pos.soma(va, -4.2).soma(lado, 2.4); cam.pos.y = a.pos.y + 2.9; cam.olha = p; cam.olha.rumo(a.pos, 0.45); cam.fov = 64; cam.k = 12; }
		else if (nn == 1) { const double g = (t - 0.85) / 0.7; cam.pos = boca; cam.pos.soma(lado, 13.5 - g).soma(va, -3); cam.pos.y = 2.4 + g; cam.olha = no(boca, 0.7 - g * 0.9); cam.fov = 50; cam.k = 14; } // de lado, rente ao chão que cede
		else { const double g = (t - 1.55) / 1.15; cam.pos = boca; cam.pos.soma(va, -5.5).soma(lado, 3.2); cam.pos.y = 6.5 + 2 * g; cam.olha = p; cam.olha.rumo(boca, 0.2); cam.fov = 58; cam.k = 12; } // da beira, olhando para dentro
		corta(troca); break;
	}
	case 6: // desce devagar no meio da fumaça
	{
		a.pos.y = mix(p0.y, 0, suave(k)); a.aura = 0.15; if (t < 2.4) brilhoOlhos = { a.lado, 0.055 * (2.4 - t) };
		const V c = epicentro(); if (sorte(0.5)) { const V p{ c.x + ale(-5, 5), ale(0, 1), c.z + ale(-5, 5) }; poeira(p, V(0, ale(1, 3), 0), "#6b5548", 2, 1.2, 1.2, 0.45); }
		voa(lim((t - 0.05) / 1.2), no(c, 34)); if (t < 0.6) ruina.racha = 33 + t * 8; ruina.corte = 6 + 0.8 * lim(t * 2); brasa.forca = 1; ruina.calor = ruina.acende = 1; assenta(suave(lim((t - 1.05) / 1.5))); if (t >= 1.05 && vez >= 0) { vez = -1; poRasteiro(c, 15, 1.6); } // a cratera assenta nas costas da câmera
		const int longe_ = t < 1; if (longe_) { cam.pos = c; cam.pos.soma(lado, 27 + t * 4).soma(a.dir, -6); cam.pos.y = 4; cam.olha = no(c, 5); cam.fov = 60; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 4.2).soma(lado, 1.6); cam.pos.y = std::fmax(0.6, a.pos.y + 0.4); cam.olha = a.pos; cam.olha.y += 1.1; cam.fov = 48; }
		cam.k = 6; if (longe_ != longeE) { corta(); if (!longe_) fala("especial_fim"); } longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- Marcão do Mal: chute que manda o rival longe, energia nas duas mãos abertas e o raio gigante ---------- */
void Cena::iniFlash()
{
	switch (i)
	{
	case 0: a.pos = soma(v.pos, dir, -1.05); a.pos.y = v.pos.y = std::fmax(0.2, v.pos.y); acharEspaco(66); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.4); break;
	case 1: p0 = v.pos; pedras = pedrasNoCaminho(a.pos, { 22 }); tocar("punho_forte"); tocar("barreira"); onda(v.meio(), "#ffffff", 7, 0.4); break;
	case 2: v.pos.y = 0; p0 = a.pos; tocar("carga"); tick = 0.4; break; // braços abertos, uma esfera em cada mão
	case 3: clarao(0.5); jogo.tremor = 0.8; tocar("flash_maos"); break; // junta as mãos
	case 4:
	{
		fala("especial_grito"); tocar("flash_raio"); clarao(1); jogo.tremor = 1; p0 = v.pos; tick = 0; ang = -1;
		for (Pedra& q : jogo.pedras) // no rumo do raio elas quebram; as da beira da vala saem de cena no corte da câmera
		{
			double perto = 1e9; for (double u = 2; u <= 66; u += 2) { const V x = soma(a.pos, dir, u); perto = std::fmin(perto, hipo(x.x - q.x, x.z - q.z)); }
			if (q.viva && perto < q.r + 4) jogo.quebrar(q); else if (perto < q.r + 11) q.viva = false;
		}
		abre(soma(a.pos, dir, 9.5), soma(a.pos, dir, 9.5), GELIDA, 8.5); ruina.raso = 0.35;
		break;
	}
	case 5:
	{
		const V c = no(v.pos, 0); apaga(); arremata(); clarao(1.3); longeE = -1; explosao(c, a.cfg.corRaio, 16); explosao(c, "#cfcbe0", 11); explosao(c, "#ffffff", 7); pedra(c, 60, 3, 24); po(c, 9); onda(c, a.cfg.corRaio, 30, 0.9); jogo.tremor = 1.4; marcar(c, 8, "#2c1210"); tocar("explosao"); quebrarPerto(18); y0 = a.pos.y;
		detritos(c, c, GELIDA, 1.4, 14); poRasteiro(c, 20, 1.5); vez = 0; caiu = false; de = v.pos; ate = soma(c, dir, 10); jogo.dentro(ate, 84); break;
	}
	default: break;
	}
}
void Cena::passoFlash(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0: a.aura = 0.8; filma(a.pos, 0.6, -2.5 + k * 0.5, 0.7, 1, 46 - k * 8, 5, t < 0.03); break;
	case 1:
	{
		const double s = 1 - std::pow(1 - k, 2.4), d = 38 * s; v.pos = soma(p0, dir, d); v.pos.y = std::fmax(0.0, p0.y * (1 - s) + std::sin(s * 3.14159265358979323846) * 2.2);
		if (sorte(0.8)) poeira(v.meio(), {}, "#ffffff", 0.4, 0.4, 1, 0.5);
		for (Alvo& p : pedras) if (p.q->viva && d + 2 > p.d - p.q->r) { jogo.quebrar(*p.q); explosao(v.meio(), "#ffd9a0", 3); pedra(v.meio(), 26, 2, 15); jogo.tremor = 1; dano(30); jogo.congelar(0.08); tocar("explosao"); }
		if (k > 0.7) { po(v.pos, 0.7); marcar(v.pos, 1.1); } filma(v.pos, 5, 5, 1.3, 1, 60, 14, t < 0.03); break;
	}
	case 2:
	{
		const double b = suave(k); a.pos.y = mix(p0.y, 2.4, suave(std::fmin(1.0, k * 1.6))); olhar(a, v.pos - a.pos); a.aura = 1;
		for (int x = 0; x < 2; x++)
		{
			const V m = soma(a.corpo->mao(x == 1), lado, x ? 0.14 : -0.14); mostrar(x ? rv2 : rv, m, a.dir, 0, 0.05 + b * 0.36, t + x);
			for (int y = 0; y < 2; y++) { V p = solto(); p.normaliza(); brilho(soma(m, p, 1.2 + b * 1.6), p * -7, y ? cor : "#e6e3f2", 0.15, 0.24); }
		}
		const double g = ale(0, 6.28), rr = ale(1.5, 7); const V p(a.pos.x + std::cos(g) * rr, 0.1, a.pos.z + std::sin(g) * rr); poeira(p, V(0, ale(4, 9), 0), "#c79468", 0.2, 0.7, 0, 0.9); brilho(p, V(0, ale(6, 14), 0), cor, 0.16, 0.6);
		if ((tick -= dt) <= 0) { tick = 0.42 - k * 0.2; onda(a.meio(), cor, 3 + k * 4, 0.35); tocar("ki"); if (a.pos.y < 3) po(a.pos, 1); } tremor(0.08 + k * 0.4);
		const int nn = t < 1.35 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = a.pos; cam.pos.soma(a.dir, 5.2 - k).soma(lado, 1.6 - k * 3); cam.pos.y = std::fmax(0.4, a.pos.y - 0.7); cam.olha = a.pos; cam.olha.y += 1.1; cam.fov = 52; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 2.7 - (t - 1.35) * 0.6).soma(lado, -0.5); cam.pos.y = a.pos.y + 1.15; cam.olha = a.pos; cam.olha.y += 1.35; cam.fov = 44; }
		cam.k = 9; corta(troca); break;
	}
	case 3:
	{
		V m; maos(m, 0.25); rv2.ativo = false; mostrar(rv, m, a.dir, 0, 0.42 + k * 0.3, t); a.aura = 1;
		cam.pos = a.pos; cam.pos.soma(a.dir, 3.4).soma(lado, -2.5); cam.pos.y = a.pos.y + 0.8; cam.olha = soma(a.pos, a.dir, 0.5); cam.olha.y += 1.15; cam.fov = 50; cam.k = 12; corta(t < 0.03); break;
	}
	case 4:
	{
		const double some = std::fmin(1.0, (2.7 - t) * 6); maos(rOrig, 0.3); v.pos = soma(p0, dir, 13 * suave(k)); jogo.dentro(v.pos, 84);
		// a vala corre do pé do atacante até além do rival, afunda e a rocha derrete em vidro preto
		const double corre = suave(lim(t / 0.55)); ruina.b = ruina.a; ruina.b.rumo(no(soma(v.pos, dir, 5), 0), corre); ruina.corte = 3.8 * suave(lim(t / 1.1)); ruina.fundo = 0.5 + 4.2 * suave(lim((t - 0.1) / 2)); ruina.piso = 1.3 + 0.6 * k; ruina.arranca = suave(lim(t / 1.3)); ruina.racha = 2 + 14 * k; ruina.acende = lim(t * 2);
		ruina.calor = 0.35 + 0.65 * k; ruina.queima = 5 + 6 * k; ruina.queimado = lim(t); ruina.vidro = lim((t - 0.6) / 1.6); v.pos.y = -0.62 * ruina.fundo * corre; brasa.forca = 0.15 + 0.65 * k; brasa.onde = (ruina.a + ruina.b) * 0.5;
		if ((tickR -= dt) <= 0) { tickR = 0.2; const double para = vez % 2 ? 1 : -1; V q = ruina.a; q.rumo(ruina.b, ale(0.2, 0.95)); const V beira = soma(q, lado, para * (ruina.corte + 0.6)); if (vez % 3 == 2) brasas(q, GELIDA, 3, 34); else detritos(beira, soma(beira, lado, para * ale(4, 8)), GELIDA, 0.8, 4); vez++; }
		const V p = v.meio(); rDir = p - rOrig; const double d = rDir.tam(); rDir *= 1 / d; const double larg = (1 + k * 1.7) * std::fmax(0.05, some);
		mostrar(rv, rOrig, rDir, std::fmin(1.0, t * 6) * d, larg, t); a.aura = 1;
		// o raio rasga o chão por onde passa
		const double u = ale(0.1, 1); V q = soma(rOrig, rDir, d * u); if (q.y < larg * 1.5 + 1.5) { po(q, 0.6); if (sorte(0.5)) { q.y = 0.3; pedra(q, 1, 1.5, 9); } }
		brilho(p, {}, cor, 4 + k * 5, 0.1); brilho(p, V{ ale(-1, 1), ale(0, 1), ale(-1, 1) } * 18, "#e6e3f2", 0.4, 0.4); tremor(0.5 + k * 0.5); if ((tick -= dt) <= 0) { tick = 0.2; dano(15); }
		const int nn = t < 0.8 ? 0 : t < 1.7 ? 1 : 2; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = a.pos; cam.pos.soma(a.dir, -4.4).soma(lado, 2.9); cam.pos.y = a.pos.y + 2.5; cam.olha = a.pos; cam.olha.rumo(v.pos, 0.35); cam.olha.y += 0.8; cam.fov = 64; }
		else if (nn == 1) { cam.pos = a.pos; cam.pos.rumo(v.pos, 0.5).soma(lado, 23); cam.pos.y = 9; cam.olha = a.pos; cam.olha.rumo(v.pos, 0.55); cam.olha.y = 0.4; cam.fov = 62; }
		else { cam.pos = v.pos; cam.pos.soma(dir, 13).soma(lado, -6); cam.pos.y = 5.5; cam.olha = p; cam.olha.rumo(a.pos, 0.2); cam.fov = 62; } // de frente, com a vala inteira até os pés do atacante
		cam.k = 12; corta(troca); break;
	}
	case 5:
	{
		a.aura = 0.3; a.pos.y = y0 * (1 - suave(std::fmin(1.0, k * 1.4))); const int longe_ = t < 1.05; const V c = no(de, 0);
		while (vez < 7 && t >= vez * 0.09) { V q = ruina.a; geiser(q.rumo(ruina.b, (vez + 0.6) / 7), 8 + vez * 1.6, 1.5, GELIDA); vez++; } // a vala explode em cadeia, do atacante até o rival
		voa(lim((t - 0.05) / 1.1), no(soma(c, dir, 3), 26)); ruina.calor = ruina.acende = 1; ruina.racha = 16 + 8 * lim(t); brasa.forca = 0.9; assenta(suave(lim((t - 1.05) / 1.5))); if (!longe_ && vez == 7) { vez = 8; poRasteiro(c, 14, 1.6); fumaceira(c, 3.5, 1.4); }
		if (longe_) { cam.pos = c; cam.pos.soma(lado, 31 + t * 4).soma(dir, -8); cam.pos.y = 4.5; cam.olha = no(c, 6); cam.fov = 62; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 3.6).soma(lado, 1.2); cam.pos.y = a.pos.y + 0.6; cam.olha = a.pos; cam.olha.y += 1.1; cam.fov = 48; }
		cam.k = 9; if (longe_ != longeE) { corta(); if (!longe_) fala("especial_fim"); } longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- Raff: esmaga o rival no chão, sobe e joga em cima dele uma esfera que nasce na palma da mão e fica do tamanho de uma casa. Só existe aqui, não veio do original ---------- */
namespace { constexpr double ESFERA = 6, ALTO = 26; } // raio da esfera pronta e a altura de onde ele a joga
void Cena::iniMeteoro()
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0: a.pos = soma(v.pos, dir, -1.05); a.pos.y = v.pos.y = std::fmax(0.0, v.pos.y); acharEspaco(30); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.4); break;
	case 1: p0 = a.pos; de = v.pos; bateu = foi = false; break;
	case 2: // sobe de costas, sem tirar os olhos dele
		jogo.dentro(v.pos, 74); v.pos.y = 0; olhar(v, -dir); limparPerto(v.pos, 18); p0 = soma(v.pos, dir, -0.35); a.pos = p0; casa = no(soma(v.pos, dir, -14), ALTO);
		onda(p0, "#ffffff", 7, 0.4); po(p0, 4); tocar("decola_forte"); tocar("barreira_forte"); tremor(0.7); break;
	case 3: a.pos = casa; tocar("carga"); tick = 0.2; ang = -1; som = false; brasa.cor = VERDE; brasa.onde = no(v.pos, 0); break;
	case 4: fala("especial_grito"); tocar("flash_maos"); tremor(0.6); foi = false; ang = -1; p0 = v.pos; break;
	case 5: // toca o chão, e o rival segura por um instante
	{
		const V c = no(v.pos, 0); limparPerto(c, 24); clarao(0.7); jogo.tremor = 1.2; jogo.congelar(0.08); tocar("explosao"); tocar("flash_raio"); onda(no(c, 0.4), cor, 22, 0.7); p0 = v.pos; p0.y = 0; de = a.pos; ate = no(soma(c, dir, -12), 16); tick = 0; ang = -1;
		abre(c, c, VERDE, 10); detritos(c, c, VERDE, 1.2, 14); poRasteiro(c, 18, 1.4); pedra(c, 30, 2.4, 16); break;
	}
	case 6:
	{
		const V c = no(p0, 0), m = no(c, 1); apaga(); arremata(); clarao(1.3); longeE = -1; explosao(m, cor, 16); explosao(m, "#c8ffb0", 11); explosao(m, "#8dff6a", 7); pedra(c, 60, 3, 24); po(c, 9); onda(c, cor, 30, 0.9); onda(c, "#ffffff", 18, 0.6); jogo.tremor = 1.4; marcar(c, 8, "#142210"); tocar("explosao"); tocar("tempestade_explosao"); quebrarPerto(18); y0 = a.pos.y;
		geiser(c, 34, 5, VERDE); detritos(c, c, VERDE, 1.6, 22); poRasteiro(c, 22, 1.6); fumaceira(c, 4.5, 2); vez = 0; caiu = false; de = v.pos; ate = soma(c, dir, 11); jogo.dentro(ate, 84); break;
	}
	default: break;
	}
}
void Cena::passoMeteoro(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	/** energia que corre para o centro da esfera */
	auto suga = [&](const V& p, double r, int quantas) { for (int x = 0; x < quantas; x++) { V q = solto(); q.normaliza(); const double d = r * 1.3 + 1.2; brilho(soma(p, q, d), q * (-d * 3.6), x % 2 ? cor : "#d8ffc4", 0.07 + r * 0.05, 0.26); } };
	switch (i)
	{
	case 0: a.aura = 0.8; filma(a.pos, 0.6, 2.5 - k * 0.5, 0.7, 1, 46 - k * 8, 5, t < 0.03); break;
	case 1: // agarra pelo rosto, ergue e enterra no chão
	{
		constexpr double PEGA = 0.25, ERGUE = 0.7, BATE = 0.86; a.aura = 0.9; a.pos = p0; a.pos.y = mix(p0.y, 0, suave(lim((t - 0.5) / (BATE - 0.5)))); olhar(a, dir); olhar(v, -dir);
		const double pega = suave(lim(t / PEGA)), ergue = suave(lim((t - PEGA) / (ERGUE - PEGA))), desce = lim((t - ERGUE) / (BATE - ERGUE));
		if (t < ERGUE) { v.pos = de; v.pos.rumo(soma(a.pos, dir, 0.78), pega); v.pos.y = a.pos.y + 0.3 * pega + 0.35 * ergue; } else { v.pos = soma(a.pos, dir, mix(0.78, 0.35, desce)); v.pos.y = a.pos.y + 0.65 * (1 - desce * desce); }
		if (t >= PEGA && !foi) { foi = true; tocar("punho"); impacto(v.meio(), cor, 0.4); }
		if (t >= BATE && !bateu) { bateu = true; const V c = soma(v.pos, dir, 0.8); bate(c, 1.6, 0.12); dano(35); explosao(c, "#ffcf8a", 2); onda(c, "#ffffff", 9, 0.45); pedra(c, 30, 1.6, 14); po(c, 6); poRasteiro(c, 11, 1.1); marcar(c, 4); jogo.tremor = 1.1; tocar("explosao"); }
		const bool baixa = t > BATE - 0.12, troca = t < 0.03 || (baixa && !vira); vira = baixa; if (!baixa) filma(a.pos, 0.7, 3.5 - k, 0.9, 1.15, 52, 10, troca); else filma(a.pos, 3.6, 1.7, 0.45, 0.8, 58, 12, troca); break;
	}
	case 2:
	{
		const double s = 1 - std::pow(1 - k, 3); a.pos = p0; a.pos.rumo(casa, s); olhar(a, dir); a.aura = 1; if (k < 0.6) { tocar("voo"); brilho(a.meio(), V(0, -14, 0) + solto(2), cor, 0.3, 0.4); }
		cam.pos = v.pos; cam.pos.soma(dir, 5.2).soma(lado, 1.1); cam.pos.y = 0.75; cam.olha = a.pos; cam.olha.y += 0.6 + s * 2; cam.fov = 64; cam.k = 16; corta(t < 0.03); break;
	}
	case 3: // na palma da mão, pequena, e de repente maior do que ele
	{
		constexpr double CRESCE = 1.2; const double nasce = suave(lim(t / 0.7)), g = suave(lim((t - CRESCE) / 1.25)), r = mix(mix(0.05, 0.3, nasce), ESFERA, g); a.pos = casa; a.pos.y += std::sin(t * 2) * 0.12; olhar(a, dir); olhar(v, -dir); a.aura = 0.6 + 0.4 * g; naPalma(r); const V& p = esfera.p;
		suga(p, r, 3); brasa.forca = 0.55 * g; tremor(0.05 + 0.4 * g); if (t > CRESCE && !som) { som = true; tocar("flash_maos"); tocar("tremor"); clarao(0.35); onda(p, cor, 8, 0.4); }
		if ((tick -= dt) <= 0) { tick = g > 0 ? 0.18 : 0.32; tocar("ki"); onda(p, cor, r * 1.6 + 0.6, 0.3); if (g > 0) { V q = solto(); q.normaliza(); faiscas(soma(p, q, r), cor, 1 + r * 0.4, 3, 0.03 + r * 0.012); } if (g > 0.3) { const double an = ale(0, 6.28), d = ale(3, 14); pedra(V(v.pos.x + std::cos(an) * d, 0, v.pos.z + std::sin(an) * d), 3, 1, 9); } }
		const int nn = t < CRESCE - 0.05 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = a.pos; cam.pos.soma(dir, 2.7 - t * 0.3).soma(lado, 0.75); cam.pos.y = a.pos.y + 1.45; cam.olha = soma(a.pos, lado, 0.28); cam.olha.y += 1.7; cam.fov = 44; }
		else { cam.pos = a.pos; cam.pos.soma(dir, 19).soma(lado, -9); cam.pos.y = a.pos.y - 5; cam.olha = a.pos; cam.olha.y += 1 + 5 * g; cam.fov = 62; }
		cam.k = 9; corta(troca); break;
	}
	case 4: // joga. A esfera sai por cima dele e cai em curva sobre o rival
	{
		constexpr double SOLTA = 0.46; const V fim_ = no(v.pos, ESFERA + 1.9); a.pos = casa; olhar(a, dir); olhar(v, -dir); a.aura = 1; brasa.forca = 0.55 + 0.25 * k;
		if (t < SOLTA) { naPalma(ESFERA); alto = esfera.p; }
		else
		{
			if (!foi) { foi = true; tocar("blast_forte"); tocar("sonico"); clarao(0.4); onda(alto, "#ffffff", 14, 0.4); jogo.tremor = 1; }
			const double u = std::pow(lim((t - SOLTA) / (1.4 - SOLTA)), 1.5), q = 1 - u; const V meio_ = no(soma(casa, dir, 12), ALTO + 9); esfera = { true, alto * (q * q) + meio_ * (2 * u * q) + fim_ * (u * u), ESFERA }; tocar("voo");
		}
		suga(esfera.p, ESFERA, 2); tremor(0.3 + 0.5 * k); const int nn = t < 0.72 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = a.pos; cam.pos.soma(dir, -8.5).soma(lado, 5); cam.pos.y = a.pos.y + 3.5; cam.olha = a.pos; cam.olha.rumo(v.pos, 0.3); cam.olha.y += 3; cam.fov = 68; cam.k = 12; }
		else { cam.pos = v.pos; cam.pos.soma(dir, 5.4).soma(lado, 1.8); cam.pos.y = 0.6; cam.olha = esfera.p; cam.olha.rumo(v.meio(), 0.35 + 0.25 * k); cam.fov = 72; cam.k = 14; } // no chão, atrás de quem espera a esfera chegar
		corta(troca); break;
	}
	case 5: // aperta: o chão cede em volta do rival, que segura a esfera com as duas mãos
	{
		const double g = suave(k), fundo = 0.4 + 4.1 * g; const V c = p0; ruina.corte = 3 + 3.6 * g; ruina.fundo = fundo; ruina.piso = 2 + 1.4 * g; ruina.arranca = suave(lim(t / 1.2)); ruina.racha = 4 + 20 * k; ruina.acende = lim(t * 3); ruina.calor = 0.35 + 0.65 * k; ruina.queima = 5 + 6 * k; ruina.queimado = lim(t); brasa.forca = 0.5 + 0.4 * k;
		v.pos = c; v.pos.x += ale(-1, 1) * 0.03; v.pos.y = 0.1 - fundo; olhar(v, -dir); a.pos = de; a.pos.rumo(ate, suave(lim(t / 1.1))); olhar(a, dir); a.aura = 1;
		esfera = { true, V(c.x, v.pos.y + mix(1.95, 1.35, g) + ESFERA, c.z) + solto(0.05), ESFERA * (1 + 0.02 * std::sin(t * 40)) }; const V baixo = no(c, v.pos.y + 1.6);
		if ((tick -= dt) <= 0) { tick = 0.2; dano(16); tocar("olhos_max"); tocar("ki"); }
		if ((tickR -= dt) <= 0)
		{
			tickR = 0.13; const double an = ale(0, 6.28); const V rumo(std::cos(an), 0, std::sin(an)), beira = soma(c, rumo, ruina.corte + 0.8); relampago(soma(esfera.p, rumo, ESFERA * 0.8), soma(c, rumo, ale(8, 15)), cor, 0.12, 0.2, 0.12);
			if (vez % 3 == 0) brasas(c, VERDE, 4 + ruina.corte * 0.6, 40); else if (vez % 3 == 1) detritos(beira, soma(beira, rumo, ale(4, 9)), VERDE, 0.9, 6); else poRasteiro(beira, 6, 0.7); if (vez % 4 == 0) tocar("tremor"); vez++;
		}
		tremor(0.5 + 0.5 * k); brilho(baixo, V(ale(-1, 1), ale(0, 1), ale(-1, 1)) * 14, "#d8ffc4", 0.3, 0.35);
		const int nn = t < 0.75 ? 0 : t < 1.5 ? 1 : 2; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = c; cam.pos.soma(lado, 17 - t).soma(dir, 5); cam.pos.y = 2.4; cam.olha = no(c, 3.6); cam.fov = 64; }
		else if (nn == 1) { cam.pos = v.pos; cam.pos.soma(dir, -2.5 + (t - 0.75) * 0.4).soma(lado, 0.8); cam.pos.y = v.pos.y + 0.75; cam.olha = v.pos; cam.olha.y += 1.2; cam.fov = 58; } // de perto, dentro do buraco
		else { cam.pos = a.pos; cam.pos.soma(dir, -5).soma(lado, 4); cam.pos.y = a.pos.y + 2.8; cam.olha = a.pos; cam.olha.rumo(c, 0.45); cam.fov = 64; }
		cam.k = 12; corta(troca); break;
	}
	case 6: // desce rindo no meio da fumaça
	{
		const V c = no(p0, 0); a.aura = 0.4; a.pos.y = y0 * (1 - suave(std::fmin(1.0, k * 1.3))); olhar(a, dir); const int longe_ = t < 1.05; if (sorte(0.5)) { const V p{ c.x + ale(-6, 6), ale(0, 1), c.z + ale(-6, 6) }; poeira(p, V(0, ale(1, 3), 0), "#56604c", 2, 1.2, 1.2, 0.45); }
		voa(lim((t - 0.05) / 1.1), no(soma(c, dir, 4), 28)); ruina.corte = 6.6 + 0.8 * lim(t * 2); ruina.calor = ruina.acende = 1; ruina.racha = 24 + 10 * lim(t); brasa.forca = 0.95; assenta(suave(lim((t - 1.05) / 1.5))); if (!longe_ && !vez) { vez = 1; poRasteiro(c, 14, 1.6); fumaceira(c, 4, 1.4); }
		if (longe_) { cam.pos = c; cam.pos.soma(lado, 32 + t * 4).soma(dir, -4); cam.pos.y = 5; cam.olha = no(c, 8); cam.fov = 64; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 3.8).soma(lado, 1.1); cam.pos.y = std::fmax(0.5, a.pos.y + 0.7); cam.olha = a.pos; cam.olha.y += 1.25; cam.fov = 48; }
		cam.k = 9; if (longe_ != longeE) { corta(); if (!longe_) fala("especial_fim"); } longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- cenas finais (src/finais.js): entram no lugar do último trecho quando o golpe decide a luta ---------- */
void Cena::estouro(double r1, double r2, double r3, const char* cor2, const char* marca)
{
	const V c = epicentro(), m = no(c, 1); apaga(); arremata(); v.vida = 0; clarao(1.2); explosao(m, a.cfg.corRaio, r1); explosao(m, cor2, r2); explosao(m, "#ffffff", r3); pedra(m, 60, 3, 22); onda(c, "#ffffff", 40, 1.2); jogo.tremor = 1.4; marcar(c, 7, marca); tocar("explosao"); p0 = c; tick = 0;
	geiser(c, 34, qual == flash ? 3.5 : 5.5, ruina.cor); detritos(c, c, ruina.cor, 1.6, 18); poRasteiro(c, 24, 1.6); tickR = 0.2; brasa.forca = 1; ruina.calor = ruina.acende = 1; // nas cenas finais o chão não se fecha: ele fica aberto até o espaço aparecer
}
void Cena::mostrarAstro(Espaco e, const V& onde) { espaco = e; centro = onde; astro.brilho = 1; astro.furo = astro.desde = astro.apaga = astro.racha = astro.ex = astro.fogo = astro.raioF = astro.raios = 0; astro.lua = astro.clarao = e == Espaco::lua; astro.sol = e == Espaco::sol; }
void Cena::aoEspaco(Espaco e) { clarao(0.8); mostrarAstro(e, longe()); visivel[0] = visivel[1] = false; jogo.tremor = 0; bateu = berrou = false; tick = 0; }
void Cena::fixa(double z, double x) { cam.pos = longe() + V{ ale(-x, x), ale(-x, x), z }; cam.olha = longe(); cam.fov = 45; cam.k = 40; corta(t < 0.03); }
/** racha: 0 a 1 enquanto se parte; ex: segundos desde a explosão, ou menos que 0 */
void Cena::passoTerra(double dt, double racha, double ex)
{
	terra.t += dt; terra.racha = racha; if (ex < 0) terra.giro -= dt * 0.02; const double e = std::fmax(0.0, ex);
	terra.ex = e; terra.raioF = e ? 0.6 + 2.1 * (1 - expo(-e * 2.4)) : 0; terra.fogo = e ? std::fmin(1.0, e * 12) * expo(-std::fmax(0.0, e - 0.6) * 1.15) : 0; terra.onda = e ? 1 - expo(-e * 1.1) : 0;
}
/** fala do lutador, "ULTIMATE!", o nome do ultimate e, por fim, quem venceu; começa no segundo t0 do último trecho */
void Cena::encerramento(double t0)
{
	const bool mudo = qual == olhar_; const char* ev = mudo ? "contra" : "final"; // a fala da lua e a voz do narrador com o nome dela são do outro Ultimate
	const std::string ult = "ult_" + a.cfg.id; const double t1 = t0 + std::fmax(3.0, jogo.saida.duracaoFala(a.lado, ev) + 0.5), t2 = t1 + std::fmax(1.1, jogo.saida.duracaoNarrador("ultimate") - 0.35), t3 = t2 + (mudo ? 2.2 : std::fmax(2.2, jogo.saida.duracaoNarrador(ult) + 0.3));
	const int nn = (t >= t0) + (t >= t1) + (t >= t2) + (t >= t3); if (nn == passoF) return; passoF = nn;
	if (nn == 1) { legenda = true; fala(ev); }
	if (nn == 2) { jogo.saida.calar(); legenda = false; cartao = 1; tocar("gongo"); tocar("explosao"); clarao(0.5); jogo.saida.abafar(t3 - t1); jogo.saida.narrador("ultimate"); }
	if (nn == 3) { cartao = 2; if (!mudo) jogo.saida.narrador(ult); }
	if (nn == 4) { cartao = 3; jogo.encerrarFinal(&a); jogo.saida.narrador("vence_" + a.cfg.id); }
}
void Cena::iniFinal()
{
	if (i) { ruina.viva = false; brasa.forca = 0; }
	if (qual == olhar_) // Olhar Negro: transforma num segundo, abre os olhos, e o rival queima em fogo negro até morrer lá atrás, com ele de frente para a câmera
	{
		if (i == 0)
		{
			a.pos.y = v.pos.y = 0; jogo.dentro(a.pos, 70); acharEspaco(14); limparPerto(a.pos, 16); clarao(0.8); impacto(v.meio(), a.cfg.cor, 1.1); tocar("punho_forte"); tocar("relampago_forte"); tocar("barreira_forte"); fala("ki");
			caiRaio(a.pos, 0.5, 0.55, 5); caiRaio(soma(a.pos, lado, 7), 0.3, 0.5); caiRaio(soma(a.pos, lado, -8), 0.3, 0.6); po(a.pos, 4); pedra(a.pos, 14, 0.9, 10); marcar(a.pos, 2.6); jogo.tremor = 1;
		}
		else if (i == 1) bateu = false;
		else if (i == 2) { foi = false; tocar("carga"); }
		else { passoF = 0; caiu = berrou = false; tick = 0.9; olhar(a, -dir); v.pos = soma(soma(a.pos, dir, 5), lado, 1.5); olhar(v, a.pos - v.pos); tocar("vento"); }
	}
	else if (qual == aco) // Fim do Mundo: a visão de calor atravessa o chão, a Terra racha e explode, e ele sobe com as mãos na cintura no meio dos destroços
	{
		if (i == 0) estouro(13, 9, 6, "#ffb27a", "#2c1810");
		else if (i == 1) { clarao(0.8); espaco = Espaco::terra; centro = longe(); visivel[0] = visivel[1] = false; tick = 0; jogo.tremor = 0; tocar("astro_racha"); }
		else if (i == 2) { clarao(1.6); tocar("astro_estouro"); }
		else { visivel[a.lado] = true; passoF = 0; a.pos = longe() + V(0, -4.4, 201.6); a.dir.set(0, 0, 1); tocar("vento"); }
	}
	else if (qual == tempestade) // Noite sem Lua: a tempestade sobe da cratera para o céu, os raios racham e destroem a lua, e ele guarda a espada no escuro
	{
		if (i == 0) { estouro(15, 10, 7, "#c9a6ff", "#1c0f33"); tocar("relampago_forte"); tocar("trovao"); vez = 0; }
		else if (i == 1) { aoEspaco(Espaco::lua); tick = 0.3; vez = 0; foi = false; }
		else { visivel[0] = visivel[1] = true; passoF = 0; a.pos.y = v.pos.y = 0; tick = 0.1; forte = true; luz = 0; guardou = false; ceu = false; mostrarAstro(Espaco::noite, a.pos); astro.brilho = 0.45; jogo.saida.lascasSomem(0); tocar("vento"); }
	}
	else if (qual == meteoro) // Galáxia Apagada: no espaço, ele joga uma esferinha para longe, sem esforço. Ela apaga as estrelas, e ele se vira rindo
	{
		if (i == 0) estouro(16, 11, 7, "#c8ffb0", "#142210");
		else if (i == 1) { esfera.ativo = false; aoEspaco(Espaco::lua); astro.lua = astro.clarao = false; visivel[a.lado] = true; a.pos = longe() + V(-0.55, -1.4, 188.2); a.dir.set(0, 0, -1); foi = false; tocar("vento"); }
		else if (i == 2) { esfera = { true, longe(), 0.5 }; bateu = false; tick = 0.1; }
		else { clarao(0.7); passoF = 0; a.pos = longe() + V(0, -1.32, 188.6); a.dir.set(0, 0, 1); tocar("vento"); }
	}
	else // Último Pôr do Sol: o Final Flash sobe para o céu, atravessa o sol, e o sol se apaga atrás dele
	{
		if (i == 0) estouro(15, 10, 7, "#cfcbe0", "#141218");
		else if (i == 1) { aoEspaco(Espaco::sol); rOrig = longe() + V(-78, -46, 158); rDir = longe() - rOrig; rDir.normaliza(); astro.alvo = -rDir; tocar("flash_raio"); }
		else { rv.ativo = rv2.ativo = false; visivel[a.lado] = true; passoF = 0; apagou = false; a.pos = longe() + V(0, 3, 188.6); a.dir.set(0, 0, 1); tocar("vento"); }
	}
}
void Cena::passoFinal(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio; if (espaco != Espaco::nenhum && espaco != Espaco::terra) { astro.t += dt; astro.giro += dt * 0.03; }
	if (qual == olhar_) switch (i)
	{
	case 0: // um segundo: o rival é jogado para trás e os raios caem nele
		v.pos = soma(a.pos, dir, mix(1.05, 5.2, suave(lim(t / 0.6)))); a.aura = 1; ceuFecha(0.8 * lim(t * 3), t); tremor(0.2);
		filma(a.pos, 2.9 - 0.5 * k, 1.9, 0.6, 1.15, 50, 20, t < 0.03); break;
	case 1: // os olhos fechados, e os dois abrem de uma vez
	{
		ceuFecha(0.8, 1 + t); a.aura = 0; if (t >= 0.3 && !bateu) { bateu = true; tocar("olhos_abre"); tocar("olhos_maxabre"); tocar("tremor"); clarao(0.15); tremor(0.12); }
		const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; cam.pos = soma(o, f, 0.52 - 0.08 * k); cam.pos.y -= 0.014; cam.olha = o; cam.olha.y -= 0.014; cam.fov = 18; cam.k = 60; corta(t < 0.05); break;
	}
	case 2: // por cima do ombro dele: basta olhar, e o fogo negro pega
		ceuFecha(0.7, 2.5 + t); luzPropria = true; sol = 1.6; luzCeu = 1.05; a.aura = 0.3;
		if (t >= 0.35 && !foi) { foi = true; tocar("fogao"); tocar("olhos_tiro"); clarao(0.25); jogo.congelar(0.12); tremor(0.7); dano(60); jogo.saida.fala(v.lado, "dano_forte"); }
		if (foi) { v.fogoNegro = 3; brasa.forca = 0.35; brasa.cor = LAVA; brasa.onde = no(v.pos, 0); }
		filma(a.pos, -2.1 + 0.3 * k, 0.95, 1.8, 0, 42, 20, t < 0.03); cam.olha = no(v.pos, 1.05); break;
	default: // de frente para a câmera, sem olhar para trás
		ceuFecha(0.65, 4.1 + t); luzPropria = true; sol = 1.6; luzCeu = 1.05; a.aura = 0; v.fogoNegro = 3; brasa.forca = 0.35; brasa.cor = LAVA; brasa.onde = no(v.pos, 0);
		if (t < 4 && (tick -= dt) <= 0) { tick = 1.1; tocar("fogo"); }
		if (t >= 1 && !berrou) { berrou = true; jogo.saida.fala(v.lado, "dano_forte"); }
		if (t >= 3.2 && !caiu) { caiu = true; arremata(); v.vida = 0; matou = true; po(v.pos, 2); tremor(0.25); tocar("punho_forte"); }
		cam.pos = soma(a.pos, a.dir, 2.7 - 0.3 * suave(lim(t / 6))); cam.pos.y = 1.4; cam.olha = soma(soma(a.pos, dir, 5), lado, 0.75); cam.olha.y = 1.25; cam.fov = 35; cam.k = 40; corta(t < 0.03); encerramento(4); break;
	}
	else if (qual == aco) switch (i)
	{
	case 0:
	{
		const double s = std::pow(k, 2.6), g = suave(k); tremor(0.6); ruina.racha = mix(33, 95, k); ruina.corte = mix(6, 10, g); ruina.fundo = mix(13.25, 22, g); ruina.regiao = mix(10, 13, g); ruina.piso = mix(2.6, 6, g); ruina.arranca = 1 + g * 0.5; ruina.queima = mix(12, 40, k); // o poço já chegou ao núcleo: as rachaduras tomam a ilha e o planeta cede
		if ((tickR -= dt) <= 0) { tickR = 0.18; const double an = ale(0, 6.28), d = mix(16, 70, k) * ale(0.6, 1.1); geiser(V(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d), 8 + k * 22, 1.2 + k * 3, LAVA); }
		if ((tick -= dt) <= 0) { tick = 0.13; const double x = ale(-1, 1), z = ale(-1, 1); const V p(p0.x + x * (6 + 60 * k), 0, p0.z + z * (6 + 60 * k)); explosao(p, sorte(0.5) ? cor : "#ffb27a", 5 + k * 9); detritos(p, p, LAVA, 1.4 + k * 1.6, 7); tocar("explosao"); }
		cam.pos = soma(p0, lado, 26 + s * 60); cam.pos.y = 5 + s * 620; cam.olha = no(p0, 3); cam.fov = 60; cam.k = 30; corta(t < 0.03); break;
	}
	case 1: // a câmera se afasta enquanto o planeta racha
	{
		const double r = std::pow(std::fmax(0.0, (k - 0.16) / 0.84), 1.3), x = r * r * 1.6; passoTerra(dt, r, -1); if ((tick -= dt) <= 0) { tick = 0.5 - r * 0.3; tocar("tremor"); }
		fixa(mix(84, 205, 1 - std::pow(1 - k, 2.4)), x); break;
	}
	case 2: { const double q = 1 - k; passoTerra(dt, 1, t); fixa(205, 2.6 * q * q * q); break; }
	default: // sobe com as mãos na cintura, com a câmera parada
	{
		const double q = 1 - std::fmin(1.0, t / 2.2), s = 1 - q * q * q; passoTerra(dt, 1, 2.9 + t); a.pos.y = longe().y + mix(-4.4, -1.32, s) + std::sin(t * 1.5) * 0.035 * s; a.dir.set(0, 0, 1); a.aura = 0; fixa(205); encerramento(2.4); break;
	}
	}
	else if (qual == tempestade) switch (i)
	{
	case 0:
		ceuFecha(1, 6.5 + t); corteEspada(false, 1); a.aura = 0.4; tremor(0.3 + 0.4 * k);
		{ const double q = lim(t / 0.45), g = suave(lim(t / 1.2)); ruina.ergue = 2.6 * (1 - q * q); ruina.corte = 3.4 + 4.6 * g; ruina.fundo = 2.7 + 3.3 * g; ruina.piso = 2 + 2 * g; ruina.arranca = 0.6 + 0.8 * g; ruina.racha = 23 + 40 * k; v.pos.y = 0.2 - ruina.fundo; } // a energia toda sai de dentro da cratera
		if ((tick -= dt) <= 0) // sobem da cratera, cada vez mais grossos; de vez em quando um tronco inteiro
		{
			tick = 0.11; const bool tronco = vez++ % 4 == 0; const double g = ale(0, 6.28), d = tronco ? 0 : ale(1, 6), r = tronco ? 5 : ale(8, 32); raiao(V{ p0.x + std::cos(g) * d, 0, p0.z + std::sin(g) * d }, V{ p0.x + std::cos(g) * r, 82, p0.z + std::sin(g) * r }, tronco ? 1.1 + k * 1.2 : ale(0.3, 0.6), tronco ? 0.6 : 0.4);
			if (tronco) { tocar(vez % 8 == 1 ? "relampago_forte" : "relampago"); clarao(0.25); onda(V(p0.x, 1, p0.z), cor, 14, 0.5); }
		}
		{ const double g = ale(0, 6.28), d = ale(0, 9); brilho(V(p0.x + std::cos(g) * d, 0.3, p0.z + std::sin(g) * d), V(0, ale(14, 34), 0), cor, 0.35, 0.9); }
		cam.pos = a.pos; cam.pos.soma(dir, -4.4).soma(lado, 2); cam.pos.y = 0.7; cam.olha = no(p0, 3 + 52 * std::pow(k, 2.2)); cam.fov = 66; cam.k = 14; corta(t < 0.03); break;
	case 1: // os raios caem na lua, ela racha e se desfaz
	{
		constexpr double T = 2.5; const double q = lim((t - 0.3) / (T - 0.3)), e = std::fmax(0.0, t - T); const V c = longe(); astro.raios *= expo(-dt * 8);
		if (!bateu && (tick -= dt) <= 0)
		{
			tick = mix(0.42, 0.06, std::sqrt(q)); const V h = [&] { V x{ ale(-0.75, 0.85) * (1 - q * 0.4), ale(-0.6, 0.7) * (1 - q * 0.4), 0.8 }; x.normaliza(); return x; }(); // onde bate, na face que a câmera vê
			V de_ = h * 30; de_.x += ale(-9, 9); de_.y += vez < 3 ? -24 : ale(-14, 14); de_.z = ale(4, 14); if (hipo(de_.x, de_.y) < 17) { const double g = ale(0, 6.28); de_.x = std::cos(g) * 21; de_.y = std::sin(g) * 16; } // os primeiros vêm de baixo, da Terra; depois, de todo lado
			raiao(c + de_, c + h * RL, mix(0.12, 0.3, q), 0.42); onda(c + h * RL, cor, 2.4 + q * 2, 0.35); faiscas(c + h * (RL + 0.2), cor, 1.6, 3, 0.03); for (int x = 0; x < 6; x++) brilho(c + h * RL, (h + solto(0.8)) * ale(3, 9), cor, 0.3, 0.7);
			astro.raios = 1; tremor(0.15 + q * 0.4); if (vez < 5 || vez % 3 == 0) tocar(vez % 2 ? "relampago" : "relampago_forte"); if (vez == 0) clarao(0.35); if (vez == 4) tocar("astro_racha"); vez++;
		}
		if (t >= T - 0.06 && !foi) { foi = true; for (int x = 0; x < 9; x++) { const double g = x * 0.698; raiao(c + V{ std::cos(g) * 27, std::sin(g) * 20, 9 }, c + V{ std::cos(g) * 1.2 + 1.8, std::sin(g) * 1.2 + 1.1, RL * 0.98 }, x % 3 ? 0.35 : 0.7, 0.55); } }
		if (t >= T && !bateu) { bateu = true; clarao(1.3); tocar("astro_estouro"); onda(c, cor, 60, 1.6); onda(c, "#ffffff", 34, 1); tick = 0.2; }
		if (bateu && t < T + 1.3 && (tick -= dt) <= 0) { tick = 0.12; const double g = ale(0, 6.28), r = 5 + e * 7; raiao(c + V{ std::cos(g) * r, std::sin(g) * r * 0.8, ale(0, 6) }, c + V{ std::cos(g + ale(0.7, 1.8)) * r, std::sin(g + 1.2) * r * 0.8, ale(0, 6) }, 0.1, 0.25); } // a eletricidade ainda salta entre os pedaços
		astro.racha = std::pow(q, 1.35); astro.ex = e; astro.raioF = e ? 0.6 + 2.1 * (1 - expo(-e * 2.4)) : 0; astro.fogo = e ? std::fmin(1.0, e * 12) * expo(-std::fmax(0.0, e - 0.5) * 1.5) : 0;
		astro.lua = true; astro.clarao = !bateu; astro.brilho = bateu ? std::fmax(0.45, 1 - e * 0.5) : 1;
		fixa(mix(21, 29, suave(lim(t / 1.8))) + 9 * (1 - expo(-e * 1.1)), bateu ? 0.9 * std::fmax(0.0, 1 - e * 1.4) : 0.12 * astro.raios * q); break;
	}
	default: // guarda a espada no escuro
	{
		ceuFecha(1, 0); luzPropria = true; sol = 0.45 + luz * 2.4; luzCeu = 0.42 + luz * 0.7; luz *= expo(-dt * 6); a.aura = 0; const bool g = t > 1.25; if (!g) corteEspada(false, 0.5); if (g && !guardou) { guardou = true; tocar("clique"); }
		if ((tick -= dt) <= 0) { tick = forte ? 2.2 : ale(1.7, 2.8); luz = 1; tocar(forte ? "relampago_forte" : "relampago"); forte = false; V p = soma(a.pos, a.dir, -ale(22, 34)); p.soma(lado, ale(-18, 18)); raiao(V(p.x + ale(-8, 8), 60, p.z), no(p, 0), 0.5, 0.55); }
		brilhoOlhos = { a.lado, 0.034 };
		cam.pos = a.pos; cam.pos.soma(a.dir, 2.9).soma(lado, -0.45); cam.pos.y = 0.95; cam.olha = no(a.pos, 1.02); cam.fov = 45; cam.k = 40; corta(t < 0.03); encerramento(2); break;
	}
	}
	else if (qual == meteoro) switch (i)
	{
	case 0: // a explosão toma a ilha inteira
	{
		const double s = std::pow(k, 2.6), g = suave(k); tremor(0.6); a.aura = 1; ruina.racha = mix(24, 95, k); ruina.corte = mix(6.6, 11, g); ruina.fundo = mix(4.5, 14, g); ruina.regiao = mix(10, 14, g); ruina.piso = mix(3.4, 6, g); ruina.arranca = 1 + g * 0.5; ruina.queima = mix(11, 40, k);
		if ((tickR -= dt) <= 0) { tickR = 0.18; const double an = ale(0, 6.28), d = mix(14, 70, k) * ale(0.6, 1.1); geiser(V(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d), 8 + k * 22, 1.2 + k * 3, VERDE); }
		if ((tick -= dt) <= 0) { tick = 0.13; const V p(p0.x + ale(-1, 1) * (6 + 60 * k), 0, p0.z + ale(-1, 1) * (6 + 60 * k)); explosao(p, sorte(0.6) ? cor : "#c8ffb0", 5 + k * 9); detritos(p, p, VERDE, 1.4 + k * 1.6, 7); tocar("explosao"); }
		cam.pos = soma(p0, lado, 26 + s * 60); cam.pos.y = 5 + s * 420; cam.olha = no(p0, 3); cam.fov = 60; cam.k = 30; corta(t < 0.03); break;
	}
	case 1: // de costas para a câmera, a esfera na palma e o universo na frente
	{
		constexpr double SOLTA = 1.22; luzPropria = true; sol = 1.5; luzCeu = 1; a.aura = 0; a.dir.set(0, 0, -1); a.pos.y = longe().y - 1.4 + std::sin(t * 1.5) * 0.03;
		if (t < SOLTA) { naPalma(0.05 + 0.11 * suave(lim(t / 0.5))); alto = esfera.p; if (sorte(0.6)) { V q = solto(); q.normaliza(); brilho(soma(esfera.p, q, 0.7), q * -3, cor, 0.04, 0.2); } }
		else { if (!foi) { foi = true; tocar("blast"); tocar("sonico"); } const double u = lim((t - SOLTA) / (2.6 - SOLTA)); esfera = { true, alto, mix(0.16, 0.7, u) }; esfera.p.rumo(longe(), 1 - std::pow(1 - u, 2.2)); }
		fixa(192); break;
	}
	case 2: // um ponto de luz que engole tudo
	{
		constexpr double T = 0.45; const double u = lim((t - T) / 1.7); a.dir.set(0, 0, -1); a.pos.y = longe().y - 1.4;
		if (t >= T && !bateu) { bateu = true; clarao(1.2); tocar("astro_estouro"); tocar("explosao"); onda(longe(), "#ffffff", 95, 1.3); onda(longe(), cor, 70, 1.8); }
		esfera = { true, longe(), bateu ? mix(0.7, 62, 1 - std::pow(1 - u, 3)) : 0.7 + 0.25 * std::sin(t * 40) }; astro.brilho = 1 - 0.9 * suave(u); sol = 1.5 + 1.5 * (1 - u) * bateu; if (bateu && (tick -= dt) <= 0) { tick = 0.35; tocar("tremor"); }
		fixa(200, bateu ? 1.2 * (1 - u) : 0); break;
	}
	default: // não sobrou estrela. Ele se vira e ri
	{
		const double s = 1 - expo(-t * 0.8); luzPropria = true; sol = 1.9 - 0.5 * s; luzCeu = 1.3 - 0.3 * s; astro.brilho = 0.1; esfera = { true, longe() + V(-26, 12, 0), mix(34, 7, s) + 0.3 * std::sin(t * 3) };
		a.pos.y = longe().y - 1.32 + std::sin(t * 1.4) * 0.03; a.dir.set(0, 0, 1); a.aura = 0.35 * (1 - s); fixa(192); encerramento(2.4); break;
	}
	}
	else switch (i)
	{
	case 0:
	{
		const double s = suave(lim(t / 1.1)); a.aura = 1; maos(rOrig, 0.3); rDir = no(p0, 1) - rOrig; rDir.normaliza(); V d = no(dir, 0.85); d.normaliza(); rDir.rumo(d, s).normaliza(); mostrar(rv, rOrig, rDir, 900, 0.5 + k * 0.45, t); tremor(0.6);
		if ((tick -= dt) <= 0) { tick = 0.3; tocar("tremor"); po(a.pos, 1.5); } cam.pos = a.pos; cam.pos.soma(dir, -4.2).soma(lado, 3.4); cam.pos.y = std::fmax(0.6, a.pos.y + 0.6); cam.olha = soma(a.pos, rDir, 5 + k * 5); cam.olha.y += 0.6; cam.fov = 64; cam.k = 12; corta(t < 0.03); break;
	}
	case 1: // o raio atravessa o sol
	{
		constexpr double T = 0.85; const double D = (rOrig - longe()).tam(), some = lim((3.1 - t) * 3), f = lim((t - T) / 2.2); astro.furo = f; astro.desde = std::fmax(0.0, t - T); if (t >= T && !bateu) { bateu = true; clarao(0.9); tocar("astro_estouro"); }
		if (some > 0) { mostrar(rv, rOrig, rDir, t < T ? (D - RS) * std::pow(t / T, 1.4) : D, (2.2 + f * 3.4) * std::fmax(0.05, some), t); if (t > T + 0.35) mostrar(rv2, soma(longe(), rDir, RS * 0.9), rDir, 500 * lim((t - T - 0.35) / 0.5), 7 * std::fmax(0.05, some), t); } else rv.ativo = rv2.ativo = false;
		if (bateu && (tick -= dt) <= 0) { tick = 0.4; tocar("tremor"); } fixa(176 + k * 16, bateu ? 1.6 * (1 - f) + 0.25 : 0); break;
	}
	default: // desce de braços cruzados enquanto o sol se apaga
	{
		const double q = 1 - lim(t / 1.9), s = 1 - q * q * q, treme = t > 2.4 && t < 4.3 ? (std::sin(t * 31) * std::sin(t * 13) > 0.25 ? 0.35 : 0) : 0, ap = lim(suave(lim((t - 2.6) / 2.2)) + treme * lim((t - 2.4) / 0.6)); astro.apaga = ap; astro.desde += dt; if (t > 4.6 && !apagou) { apagou = true; tocar("tremor"); tocar("falhou"); }
		luzPropria = true; sol = 2.6 - 1.5 * ap; luzCeu = 1.5 - 0.75 * ap; a.pos.y = longe().y + mix(3, -1.32, s) + std::sin(t * 1.4) * 0.03 * s; a.dir.set(0, 0, 1); a.aura = 0; fixa(192); encerramento(2); break;
	}
	}
}
}
