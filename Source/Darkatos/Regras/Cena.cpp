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
	static const std::vector<double> D[2][6] = { { { 0.75, 2.05, 2.5, 2.3, 1.75, 1.5, 2.9 }, { 0.75, 2.5, 1.35, 1.15, 1.15, 2.7, 2.9 }, { 0.7, 1.35, 2.5, 0.45, 2.7, 2.8 }, { 0.75, 1.4, 1.6, 2.4, 1.6, 1.6, 2.8 }, { 1 }, { 2, 2, 2, 2.6, 3.4, 3.2, 6, 6.4 } }, { { 2, 4.3, SEMPRE }, { 1.7, 3.5, 2.9, SEMPRE }, { 1.7, 3.9, SEMPRE }, { 2.5, 2.8, 2.2, 3.5, SEMPRE }, { 1, 1.5, 1.6, SEMPRE }, { 5.7, SEMPRE } } }; // os do meteoro, os do olhar e os do tengai são os mesmos das sequências cena_... de movimentos.json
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
	// sem transformação, se a tempestade fosse acabar com a luta, sai o Olhar Negro no lugar dela; transformado, o especial é sempre o Tengai Shinsei
	if (qual == tempestade && a.transformado()) { qual = tengai; temVoz = false; }
	if (qual == tempestade && jogo.decide(&a) && v.vida - resto() <= 1) { qual = olhar_; final = true; temVoz = false; }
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
	if (!final && i == static_cast<int>(D.size()) - 1 && vaiAcabar()) { final = true; i = 0; relogio = relogioAntes = 0; }
	if (i >= static_cast<int>(duracoes(qual, final).size())) { fim(); return; }
	viraLado(); lado.normaliza(); ini();
}
void Cena::passo(double dt)
{
	const double dur = duracoes(qual, final)[i]; cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; feraAntes = fera; ruinaAntes = ruina; esferaAntes = esfera; saturnoAntes = saturno; for (int x = 0; x < 2; x++) meteorosAntes[x] = meteoros[x]; relogioAntes = relogio; relogio += dt; brilhoOlhos.quem = -1; t += dt; const bool pendente = cam.corte; cam.corte = false; // a câmera pode ainda não ter visto o corte do passo anterior
	if (temVoz && (vozEm -= dt) <= 0) { temVoz = false; fala("especial_acerto"); }
	espada[a.lado].fora = espada[a.lado].risca = false; quadro(std::fmin(1.0, t / dur), dt);
	for (Lutador* q : { &a, &v }) { q->t += dt; q->tRajada += dt; q->brilhoHit -= dt; q->pos.y = std::fmax(q == &v && ruina.viva ? -ruina.fundura() : 0.0, q->pos.y); } // só quem apanha entra no buraco
	v.tCombo = 1; if (t >= dur) { prox(); if (!acabou && (qual == meteoro || qual == tengai)) quadro(0, 0); } // esta cena vai e volta do espaço: a câmera muda junto com o cenário, no mesmo passo
	if (cam.corte) { cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; esferaAntes = esfera; saturnoAntes = saturno; for (int x = 0; x < 2; x++) meteorosAntes[x] = meteoros[x]; } else cam.corte = pendente;
}
void Cena::fim()
{
	if (a.transformado() && !final) jogo.devastar(epicentro()); // transformado, o especial deixa o mapa destruído
	acabou = true; apaga(); fera.visivel = false; for (Lutador* q : { &a, &v }) { q->pos.y = std::fmax(0.0, q->pos.y); q->vel = V(); }
	a.invul = 0.5; a.muda(Est::livre); v.muda(Est::caido); v.comboTomado = 0; a.perseg = 0; jogo.dentro(a.pos); jogo.dentro(v.pos);
	if (matou && !jogo.treino) { v.vida = 0; jogo.nocaute(&v, &a); }
}
void Cena::ini() { if (final) iniFinal(); else if (qual == tempestade) iniTempestade(); else if (qual == aco) iniAco(); else if (qual == meteoro) iniMeteoro(); else if (qual == tengai) iniTengai(); else iniFlash(); }
void Cena::quadro(double k, double dt) { if (final) passoFinal(k, dt); else if (qual == tempestade) passoTempestade(k, dt); else if (qual == aco) passoAco(k, dt); else if (qual == meteoro) passoMeteoro(k, dt); else if (qual == tengai) passoTengai(k, dt); else passoFlash(k, dt); }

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
	const double forca = a.multDano * (a.soberano() ? jogo.R.soberEspecial : 1), tudo = jogo.R.ultDano * forca; fere(std::fmin(q * pesoDosGolpes(qual) * forca, std::fmax(0.0, tudo * 0.88 - dado)));
}
double Cena::resto() const { return std::fmax(0.0, jogo.R.ultDano * a.multDano * (a.soberano() ? jogo.R.soberEspecial : 1) - dado); }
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
	rOrig = (a.corpo->rosto(1) + a.corpo->rosto(-1)) * 0.5; rDir = alvoRaio - rOrig; const double d = rDir.tam(); rDir *= 1 / d; mostrar(olhos, rOrig, rDir, comp ? std::fmax(1.0, d * comp) : 0, larg * (comp && a.soberano() ? 1.9 : 1), t); return d;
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
		arremata(); quadroForte(no(chao, 1)); clarao(1.2); explosao(chao, cor, 16); explosao(chao, "#c9a6ff", 11); explosao(chao, "#ffffff", 7); pedra(chao, 60, 3, 24); po(chao, 9); onda(chao, cor, 30, 0.9); jogo.tremor = 1.4; marcar(chao, 8, "#1c0f33"); tocar("explosao"); quebrarPerto(16);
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
		const V c = epicentro(), m = no(c, 1); apaga(); arremata(); quadroForte(m); clarao(1.3); explosao(m, a.cfg.corRaio, 13); explosao(m, "#ffb27a", 9); explosao(m, "#ffffff", 6); pedra(m, 60, 3, 22); po(c, 9); onda(c, "#ffffff", 26, 0.8); jogo.tremor = 1.4; marcar(c, 7, "#2c1810"); tocar("explosao"); quebrarPerto(16); p0 = a.pos;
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
		const double d = 104 * (k * k * 0.35 + k * 0.65), y = mix(y0, 3.2, suave(std::fmin(1.0, k * 3))); a.pos = soma(p0, dir, d); a.pos.y = y; v.pos = soma(a.pos, dir, 1.1); v.pos.y = y; olhar(a, dir); olhar(v, -dir); if (k < 0.93) tocar("voo");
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
		const V c = no(v.pos, 0); apaga(); arremata(); quadroForte(no(c, 1)); clarao(1.3); longeE = -1; explosao(c, a.cfg.corRaio, 16); explosao(c, "#cfcbe0", 11); explosao(c, "#ffffff", 7); pedra(c, 60, 3, 24); po(c, 9); onda(c, a.cfg.corRaio, 30, 0.9); jogo.tremor = 1.4; marcar(c, 8, "#2c1210"); tocar("explosao"); quebrarPerto(18); y0 = a.pos.y;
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

/* ---------- Raff: crava o rival no chão, gira com ele pelos braços e o arremessa para o espaço, joga da Terra uma esfera que o acerta em órbita, e ele volta em chamas: o meteoro é ele. Só existe aqui, não veio do original ---------- */
namespace
{
constexpr double ESFERA = 6, SOLTA_GIRO = 1.0;                                    // raio da esfera pronta e a hora em que ele larga o rival
const V ILHA = [] { V d(-0.30, -0.16, 0.94); return d.normaliza(); }();           // de que lado da Terra, vista do espaço, fica a ilha
const V ORBITA(1.1, -0.75, 199.5);                                                // onde o rival fica, com a câmera a 205 m do meio da Terra
}
bool Cena::vaiAcabar() const { return !(qual == tempestade && !a.transformado()) && jogo.decide(&a) && v.vida - resto() <= 1; }
/** corta para o espaço, com o rival em frente à Terra, ou volta para o chão, onde só o Raff aparece */
void Cena::orbita(bool sim)
{
	espaco = sim ? Espaco::terra : Espaco::nenhum; centro = longe(); luzPropria = sim; sol = 2; luzCeu = 1.1; visivel[a.lado] = !sim; visivel[v.lado] = sim; esfera.ativo = false; cam.corte = true; tick = 0;
	if (sim) { v.pos = longe() + ORBITA; V d = ILHA * RT - ORBITA; olhar(v, d); } else { v.pos = no(p0, 0); olhar(a, dir); }
}
void Cena::iniMeteoro()
{
	const std::string& cor = a.cfg.corRaio;
	switch (i)
	{
	case 0: a.pos = soma(v.pos, dir, -1.05); a.pos.y = v.pos.y = std::fmax(0.0, v.pos.y); acharEspaco(30); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.4); break;
	case 1: p0 = a.pos; de = v.pos; bateu = foi = vira = false; break;
	case 2: a.pos.y = 0; p0 = a.pos; limparPerto(p0, 7); foi = false; tick = 0; ang = -1; break;
	case 3: orbita(false); a.pos = p0; limparPerto(p0, 12); tocar("carga"); tick = 0.2; ang = -1; som = false; brasa.cor = VERDE; brasa.onde = no(p0, 0); onda(p0, "#ffffff", 7, 0.4); po(p0, 4); tremor(0.6); break;
	case 4: orbita(false); fala("especial_grito"); tocar("flash_maos"); tremor(0.6); foi = false; ang = -1; break;
	case 5: // acerta o rival em órbita. Daqui já dá para saber se a luta acaba: nesse caso a esfera não explode, e o final continua dela
		orbita(true); for (int x = 0; x < 5; x++) dano(30); vira = vaiAcabar(); foi = bateu = false; ang = -1; de = v.pos; va = v.pos - (longe() + ILHA * RT); va.normaliza();
		clarao(0.9); tocar("explosao"); tocar("flash_raio"); onda(v.meio(), cor, 26, 0.8); onda(v.meio(), "#ffffff", 14, 0.5); jogo.tremor = 1.1; jogo.congelar(0.08); break;
	case 6: // de volta à ilha: o rival cai do céu em chamas verdes
	{
		orbita(false); visivel[v.lado] = true; V c = soma(p0, dir, 17); jogo.dentro(c, 74); if ((c - p0).tam() < 12) c = soma(p0, dir, -17); c.y = 0; ate = c; limparPerto(c, 24); V d = c - p0; olhar(a, d); de = c + dir * -60 + lado * 34 + V(0, 120, 0); v.pos = de; olhar(v, dir); bateu = false; longeE = -1; tick = 0; brasa.onde = c; tocar("voo"); break;
	}
	default: break;
	}
}
void Cena::passoMeteoro(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	/** energia que corre para o centro da esfera */
	auto suga = [&](const V& p, double r, int quantas) { for (int x = 0; x < quantas; x++) { V q = solto(); q.normaliza(); const double d = r * 1.3 + 1.2; brilho(soma(p, q, d), q * (-d * 3.6), x % 2 ? cor : "#d8ffc4", 0.07 + r * 0.05, 0.26); } };
	/** o ponto verde na Terra: é a esfera dele, vista do espaço */
	auto ponto = [&](double r) { esfera = { true, longe() + ILHA * (RT + r * 0.4), r }; };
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
	case 2: // gira com ele preso pelos pulsos (quem junta as mãos é ADKLutador::Girar) e solta para cima
	{
		constexpr double PEGA = 0.24; a.pos = p0; a.aura = 1;
		if (t < SOLTA_GIRO)
		{
			const double u = lim((t - PEGA) / (SOLTA_GIRO - PEGA)), g = 9.42478 * std::pow(u, 1.8), q = suave(lim(t / PEGA)); const V d = dir * std::cos(g) + lado * std::sin(g); olhar(a, d); olhar(v, -d); v.pos = soma(p0, d, mix(0.8, 1.25, q)); v.pos.y = 0.25 * q;
			if (u > 0 && (tick -= dt) <= 0) { tick = 0.16 - 0.08 * u; poRasteiro(p0, 4 + 7 * u, 0.7); onda(no(p0, 0.6 + u), "#ffffff", 3 + 3 * u, 0.25); tocar(vez++ % 2 ? "voo" : "vento"); } tremor(0.1 + 0.4 * u); brilho(v.meio(), d * -2, cor, 0.16, 0.3);
			cam.pos = p0; cam.pos.soma(lado, 5.6).soma(dir, -2.4); cam.pos.y = 1.9 - 0.9 * u; cam.olha = no(p0, 1.15); cam.fov = 58; cam.k = 14; corta(t < 0.03); break;
		}
		const double w = lim((t - SOLTA_GIRO) / (1.6 - SOLTA_GIRO)); // sobe com a câmera em cima dele e a ilha ficando para trás
		if (!foi) { foi = true; dano(26); olhar(v, dir); clarao(0.3); tocar("sonico"); tocar("decola_forte"); onda(no(p0, 0.5), "#ffffff", 13, 0.5); po(p0, 7); pedra(p0, 24, 2, 15); jogo.tremor = 0.9; corta(); }
		v.pos = no(p0, 2.5 + 330 * std::pow(w, 1.5)); v.pos.soma(dir, 3 * w); brilho(v.meio(), V(0, -30, 0) + solto(3), cor, 0.4, 0.4);
		for (int x = 0; x < 3; x++) poeira(v.pos + V(ale(-14, 14), ale(3, 16), ale(-14, 14)), V(0, -20, 0), "#f4f7ff", ale(3, 7), 0.5, 1.5, 0.5); // as nuvens que ele atravessa
		cam.pos = v.pos; cam.pos.soma(dir, -1.5).soma(lado, 1.3); cam.pos.y += 4.4; cam.olha = v.pos; cam.olha.y += 0.9; cam.fov = 74; cam.k = 400; break;
	}
	case 3: // no chão ele junta a energia; do espaço, com o rival boiando na frente, a ilha vira um ponto verde
	{
		constexpr double CORTE = 1.35;
		if (t < CORTE)
		{
			const double nasce = suave(lim(t / 0.45)), g = suave(lim((t - 0.45) / 0.85)), r = mix(mix(0.05, 0.3, nasce), 3, g); a.pos = p0; olhar(a, dir); a.aura = 0.6 + 0.4 * g; naPalma(r); suga(esfera.p, r, 3); brasa.forca = 0.6 * g; tremor(0.05 + 0.4 * g);
			if (t > 0.45 && !som) { som = true; tocar("flash_maos"); tocar("tremor"); onda(esfera.p, cor, 8, 0.4); }
			if ((tick -= dt) <= 0) { tick = g > 0 ? 0.16 : 0.3; tocar("ki"); onda(esfera.p, cor, r * 1.6 + 0.6, 0.3); poRasteiro(p0, 4 + 6 * g, 0.7); if (g > 0) { V q = solto(); q.normaliza(); faiscas(soma(esfera.p, q, r), cor, 1 + r * 0.4, 3, 0.03 + r * 0.012); const double an = ale(0, 6.28), d = ale(2, 9); pedra(V(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d), 3, 1, 9); } }
			cam.pos = p0; cam.pos.soma(dir, 3.4 + 7 * g).soma(lado, -1.4 - 2.4 * g); cam.pos.y = 0.45; cam.olha = no(p0, 1.7 + 2.3 * g); cam.fov = 56; cam.k = 12; corta(t < 0.03); break;
		}
		if (espaco == Espaco::nenhum) { orbita(true); tocar("vento"); jogo.tremor = 0; }
		{
			const double w = lim((t - CORTE) / (2.4 - CORTE)); passoTerra(dt, 0, -1); v.pos = longe() + ORBITA + V(0.35 * w, 0.12 * std::sin(t * 1.6), 0); ponto(mix(0.7, 2.8, suave(w)) + 0.25 * std::sin(t * 40)); if ((tick -= dt) <= 0) { tick = 0.3; tocar("ki"); onda(esfera.p, cor, 4 + 7 * w, 0.4); }
			cam.pos = longe() + V(0.2 * w, 0, 205 - 0.8 * w); cam.olha = longe() + V(-1.5, 0, 0); cam.fov = 45; cam.k = 40; break;
		}
	}
	case 4: // joga para cima; no espaço, por trás do rival, a esfera chega
	{
		constexpr double SOLTA = 0.42, CORTE = 0.72;
		if (t < CORTE)
		{
			a.pos = p0; olhar(a, dir); a.aura = 1; brasa.forca = 0.8; if (t < SOLTA) { naPalma(3); alto = esfera.p; suga(alto, 3, 3); }
			else { if (!foi) { foi = true; tocar("blast"); tocar("sonico"); clarao(0.4); onda(no(p0, 0.5), "#ffffff", 15, 0.5); onda(alto, cor, 12, 0.4); po(p0, 7); poRasteiro(p0, 14, 1.2); pedra(p0, 26, 2, 15); jogo.tremor = 1; } const double w = (t - SOLTA) / (CORTE - SOLTA); esfera = { true, alto + V(0, 190 * w * w, 0), 3 + w }; brilho(esfera.p + solto(3), V(0, -20, 0), cor, 0.7, 0.4); }
			cam.pos = p0; cam.pos.soma(dir, -7.5).soma(lado, 5); cam.pos.y = 0.5; cam.olha = no(p0, 4 + 16 * lim((t - SOLTA) * 3)); cam.fov = 66; cam.k = 14; corta(t < 0.03); break;
		}
		if (espaco == Espaco::nenhum) { orbita(true); tocar("voo"); }
		{
			const double w = lim((t - CORTE) / (1.6 - CORTE)), u = std::pow(w, 2.4); passoTerra(dt, 0, -1); const V casa_ = longe() + ORBITA + V(0.35, 0.05, 0), solo = longe() + ILHA * RT; V d = casa_ - solo; d.normaliza(); v.pos = casa_ + solto(0.02) * w;
			esfera = { true, solo, mix(2.8, ESFERA, u) }; esfera.p.rumo(soma(casa_ + V(0, 0.95, 0), d, -ESFERA - 0.6), u); brilho(esfera.p + solto(esfera.r), d * -20, cor, 0.6, 0.5); tremor(0.6 * u); if ((tick -= dt) <= 0) { tick = 0.22; tocar("ki"); }
			cam.pos = soma(casa_, d, 3.6) + V(0.9, 1.55, 0); cam.olha = casa_ + V(-0.4, 0.95, 0); cam.olha.soma(d, -4); cam.fov = 58; cam.k = 40; break;
		}
	}
	case 5: // empurra o rival para longe da Terra. Se a luta não acaba aqui ela explode, e da ilha se vê o céu inteiro ficar verde
	{
		constexpr double ESTOURA = 0.62, CORTE = 0.92;
		if (t < CORTE)
		{
			passoTerra(dt, 0, -1); const double anda = 3 * t + 12 * t * t; if (!bateu) { v.pos = soma(de, va, anda); esfera = { true, soma(v.pos + V(0, 0.95, 0), va, -ESFERA - 0.35), ESFERA * (1 + 0.02 * std::sin(t * 40)) }; faiscas(v.meio(), cor, 2.4, 2, 0.05); brilho(v.meio(), (va + solto(0.9)) * 16, "#d8ffc4", 0.25, 0.4); tremor(0.7); }
			if (!vira && t >= ESTOURA && !bateu) { bateu = true; p0.y = 0; alto = esfera.p; visivel[v.lado] = false; clarao(1.2); tocar("explosao"); tocar("tempestade_explosao"); onda(alto, cor, 60, 1); onda(alto, "#ffffff", 34, 0.7); for (int x = 0; x < 50; x++) brilho(alto, solto(1) * 34, x % 2 ? cor : "#d8ffc4", ale(0.3, 0.9), 0.8); jogo.tremor = 1.3; }
			if (bateu) esfera = { true, alto, ESFERA + 34 * (1 - expo(-(t - ESTOURA) * 6)) };
			V l = va.cruz({ 0, 1, 0 }); l.normaliza(); cam.pos = soma(de, l, -23) + V(0, 3, 0); cam.pos.soma(va, 6); cam.olha = soma(de, va, 1 + anda * 0.6); cam.fov = 55; cam.k = 40; corta(t < 0.03); break;
		}
		if (espaco != Espaco::nenhum) { orbita(false); foi = false; y0 = 0; alto = p0 + dir * -70 + V(0, 170, 0); clarao(0.5); tocar("tremor"); if (!vira) { onda(alto, cor, 150, 1.4); onda(alto, "#ffffff", 80, 0.9); } }
		{
			const double w = lim((t - CORTE) / (1.6 - CORTE)); a.pos = p0; olhar(a, dir); a.aura = 0.5 + 0.5 * vira; brasa.onde = p0; brasa.forca = 1 - 0.35 * w * !vira; tremor(0.35); esfera = { true, alto, vira ? 9 - 5 * w : 34 * (1 - 0.7 * w) }; if (vira) esfera.p.y += 160 * w;
			if (vira) { const double s = lim((t - 1.12) / 0.48); if (s > 0 && !foi) { foi = true; tocar("decola_forte"); onda(p0, "#ffffff", 14, 0.5); po(p0, 7); poRasteiro(p0, 14, 1.2); pedra(p0, 26, 2, 15); jogo.tremor = 1; } a.pos.y = 90 * s * s; if (s > 0) brilho(a.meio(), V(0, -24, 0) + solto(3), cor, 0.4, 0.4); } // vai atrás da esfera
			cam.pos = p0; cam.pos.soma(dir, 2.9).soma(lado, 1); cam.pos.y = 0.4; cam.olha = no(a.pos, a.pos.y + 1.75); cam.fov = 62; cam.k = 16; break;
		}
	}
	case 6: // o meteoro é o rival
	{
		constexpr double CAI = 0.62; const V& c = ate; const int longe_ = t < 1.45; a.pos = p0; a.aura = 0.4; brasa.forca = 0.95;
		if (t < CAI)
		{
			const double u = std::pow(t / CAI, 1.35); v.pos = de; v.pos.rumo(c, u); V d = de - c; d.normaliza(); esfera = { true, v.meio(), 1.5 + 0.2 * std::sin(t * 50) }; tremor(0.2 + 0.5 * u);
			for (int x = 0; x < 7; x++) { const V p = soma(v.meio(), d, ale(0, 9)) + solto(1.1); brilho(p, d * 10 + solto(4), x % 3 ? cor : "#d8ffc4", ale(0.5, 1.3), 0.55); } poeira(soma(v.meio(), d, 5), d * 3, "#3c4a36", 2.6, 1.3, 2, 0.5);
		}
		else
		{
			if (!bateu)
			{
				bateu = true; const V m = no(c, 1); apaga(); abre(c, c, VERDE, 10); arremata(); quadroForte(m); clarao(1.2); jogo.tremor = 1.4; jogo.congelar(0.08); explosao(m, cor, 16); explosao(m, "#c8ffb0", 11); explosao(m, "#8dff6a", 7); pedra(c, 60, 3, 24); po(c, 9); onda(c, cor, 30, 0.9); onda(c, "#ffffff", 18, 0.6); marcar(c, 8, "#142210"); tocar("explosao"); tocar("tempestade_explosao");
				geiser(c, 34, 5, VERDE); detritos(c, c, VERDE, 1.6, 22); poRasteiro(c, 22, 1.6); fumaceira(c, 4.5, 2);
			}
			const double e = t - CAI; ruina.corte = 6.6 * suave(lim(e / 0.18 + 0.4)); ruina.fundo = 4.5; ruina.piso = 3.4; ruina.arranca = 1; ruina.calor = ruina.acende = 1; ruina.racha = 24 * lim(e * 5) + 10 * lim(e); ruina.queima = 11; ruina.queimado = 1; assenta(suave(lim((e - 0.9) / 1.2))); v.pos = c; v.pos.y = -ruina.fundura(); // fica no fundo, e sobe com ele quando o chão se fecha
			if (sorte(0.5)) poeira({ c.x + ale(-6, 6), ale(0, 1), c.z + ale(-6, 6) }, V(0, ale(1, 3), 0), "#56604c", 2, 1.2, 1.2, 0.45);
		}
		if (longe_) { cam.pos = c; cam.pos.soma(lado, -31 - t * 2).soma(dir, 7); cam.pos.y = 4; cam.olha = no(c, 6 + 17 * (1 - lim(t / CAI))); cam.fov = 64; }
		else { cam.pos = a.pos; cam.pos.soma(a.dir, 3.8).soma(lado, 1.1); cam.pos.y = 0.6; cam.olha = no(a.pos, 1.35); cam.fov = 48; }
		cam.k = 14; if (longe_ != longeE) { corta(); if (!longe_) fala("especial_fim"); } longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- Boris transformado: Tengai Shinsei. Um selo com uma mão só, e uma pedra que se vê do espaço desce sobre o rival. Ele segura. Aí o Boris abre os olhos, o fogo negro pega nele, e a pedra cede. Só existe aqui, não veio do original ---------- */
namespace { constexpr double METEORO = 300, NOESPACO = 24; } // raio dela: em metros, vista da ilha, que tem 84; e ao lado da Terra, que tem 60 na cena do espaço

namespace { constexpr double AFUNDA = 0.55; } // segundos que ela leva, vista do espaço, para entrar no planeta
double Cena::alturaCratera(double r) { return 78 * std::pow(suave(lim((r - 24) / 226)), 1.25) - 50 * suave(lim((r - 262) / 240)); }
void Cena::deLonge(bool sim)
{
	espaco = sim ? Espaco::terra : Espaco::nenhum; centro = longe(); visivel[0] = visivel[1] = !sim; luzPropria = true; cam.corte = true; jogo.tremor = 0; if (sim) { sol = 2.4; luzCeu = 1.1; ceuFecha(0, relogio); }
}
/** vista do espaço, a pedra vence os braços do rival, entra no planeta e estoura */
void Cena::afunda()
{
	if (bateu) return; if (t >= AFUNDA) { bateu = true; bateTudo(); return; }
	const double u = lim(t / AFUNDA); auto& m = meteoros[0]; m.ativo = true; m.r = NOESPACO; m.calor = 1; m.p = longe() + ondeCai() * (RT + NOESPACO * (1.0 - 0.75 * u * u)); tremor(0.2 + 0.6 * u);
}
/** a batida vista do espaço */
void Cena::bateTudo()
{
	const V n = ondeCai(), p = longe() + n * RT; for (auto& m : meteoros) m.ativo = false; ruina.viva = false; brasa.forca = 0; cacos.ativo = cacos.noEspaco = true; cacos.p = p; cacos.n = n; cacos.t = 0;
	quadroForte(p); clarao(1.8); jogo.tremor = 1.4; explosao(p + n * 8, "#ff5a1a", 26); explosao(p + n * 20, "#ff8a3a", 18); explosao(p + n * 4 + V(0, 14, 0), "#ff6a1a", 15); onda(p, "#ffffff", 130, 2.4); onda(p, "#ff7a3a", 85, 1.7);
	for (int x = 0; x < 70; x++) brilho(p, (n * ale(0.3, 1.2) + solto(0.8)) * ale(14, 46), x % 3 ? "#ff7a2a" : "#ffe0b0", ale(0.4, 1.5), ale(0.9, 2.2));
	tocar("explosao"); tocar("tempestade_explosao"); tocar("astro_estouro");
}
/** de volta ao chão: no lugar da ilha há um buraco, com o que sobrou das pedras fincado na beira dele */
void Cena::abreCratera()
{
	deLonge(false); terra.racha = terra.onda = 0; cratera.ativa = true; cratera.p = p0; cacos.ativo = true; cacos.noEspaco = false; cacos.p = p0; cacos.t = 1.1; brasa.onde = p0;
	auto resto_ = [&](double f, double l, double r, double giro) { return Astro{ true, doCentro(f, l, alturaCratera(std::sqrt(f * f + l * l)) + r * 0.3), r, giro, 0.9 }; };
	meteoros[0] = resto_(-215, -95, 66, 0.7); meteoros[1] = resto_(-170, 150, 42, 2.9); for (int x = 0; x < 2; x++) meteorosAntes[x] = meteoros[x];
	for (int x = 0; x < 5; x++) fumaceira(doCentro(ale(-110, -60), ale(-80, 80), 6), 8, 4); brasas(p0, LAVA, 40, 90);
}
void Cena::iniTengai()
{
	switch (i)
	{
	case 0: a.pos.y = v.pos.y = 0; acharEspaco(30); bate(v.meio(), 1.5, 0.16); dano(35); onda(v.meio(), "#ffffff", 6, 0.45); clarao(0.35); tocar("barreira_forte"); de = v.pos; bateu = foi = false; break;
	case 1: jogo.dentro(v.pos, 34); v.pos.y = 0; p0 = v.pos; a.pos = doCentro(-16, 0, 0); olhar(a, dir); olhar(v, -dir); limparPerto(p0, 32); po(a.pos, 2); tocar("voo"); foi = false; break;
	case 2: tocar("tremor"); tick = 0.9; break;
	case 3: tocar("vento"); tocar("astro_racha"); tick = 0.2; brasa.cor = LAVA; brasa.onde = p0; meteoros[0] = { true, doCentro(-330, 0, 330), 90, 0, 0.6 }; meteorosAntes[0] = meteoros[0]; break;
	case 4: deLonge(true); terra.racha = terra.onda = 0; terra.giro = 0.96; meteoros[0].r = NOESPACO; tocar("astro_racha"); tocar("sonico"); break;
	case 5: deLonge(false); limparPerto(p0, 200); ang = -1; tick = tickR = 0; vez = 0; bateu = false; tocar("tremor"); a.pos = doCentro(-235, 0, 60); olhar(a, dir); meteoros[0].r = METEORO; break; // fica fora da beira da pedra
	case 6: ang = -1; tick = 0; foi = berrou = caiu = false; a.pos = doCentro(-30, 0, 0); olhar(a, dir); break; // no chão, já debaixo da pedra, onde ainda sobram uns três metros de altura
	case 7: apaga(); arremata(); v.fogoNegro = 0; deLonge(true); longeE = 0; foi = bateu = false; tick = 0; tocar("astro_racha"); break;
	default: break;
	}
}
void Cena::passoTengai(double k, double dt)
{
	switch (i)
	{
	case 0: // o golpe joga o rival longe; o som some e a câmera entra nos olhos dele
	{
		const double u = lim(t / 0.85); v.pos = soma(de, dir, 13 * (1 - (1 - u) * (1 - u))); v.pos.y = 3.4 * u * (1 - u) * 1.6; a.aura = 0; ceuFecha(0.5, t);
		if (u >= 1 && !bateu) { bateu = true; po(v.pos, 3); marcar(v.pos, 2); pedra(v.pos, 8, 0.8, 7); }
		if (t < 0.75) { filma(a.pos, 1.6, 4.4, 1.1, 1.1, 56, 14, t < 0.03); break; }
		if (!foi) { foi = true; jogo.saida.abafar(1.3); tocar("rinnegan"); }
		const double z = (t - 0.75) / 1.25; const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; cam.pos = soma(o, f, 0.54 - 0.1 * z); cam.pos.y -= 0.014; cam.olha = o; cam.olha.y -= 0.014; cam.fov = 18; cam.k = 60; corta(t < 0.8); break;
	}
	case 1: // sobe devagar e faz o selo
	{
		a.pos = doCentro(-16, 0, 13 * suave(lim(t / 1.5))); a.aura = 0; ceuFecha(0.5, 2 + t); if (sorte(0.4)) { const double g = ale(0, 6.28), r = ale(0.8, 3); poeira(V(a.pos.x + std::cos(g) * r, 0.2, a.pos.z + std::sin(g) * r), V(0, ale(2, 5), 0), "#c79468", 0.25, 0.9, 1, 0.6); }
		if (t < 1.1) { cam.pos = doCentro(-9.5, 1.6, 0.8); cam.olha = a.pos; cam.olha.y += 1; cam.fov = 54; cam.k = 16; corta(t < 0.03); break; }
		if (!foi) { foi = true; tocar("rinnegan"); tocar("puxao_rinnegan"); onda(a.meio(), "#ffffff", 7, 0.5); tremor(0.15); }
		cam.pos = soma(soma(a.pos, dir, 2.1 - 0.25 * (t - 1.1)), lado, 0.55); cam.pos.y = a.pos.y + 1.3; cam.olha = a.pos; cam.olha.y += 1.38; cam.fov = 40; cam.k = 40; corta(t < 1.13); break;
	}
	case 2: // a sombra chega antes do meteoro, e o rival olha para cima
	{
		escurece(suave(lim((t - 0.2) / 1.6))); a.aura = 0; tremor(0.03 + 0.12 * k); if ((tick -= dt) <= 0) { tick = 0.8; tocar("tremor"); }
		if (sorte(0.25 + 0.4 * k)) { const V p = doCentro(ale(-6, 6), ale(-6, 6), 0.1); poeira(p, V(0, ale(1.5, 4), 0), "#8d7a6a", 0.12, 1, 0, 0.9); }
		if (t < 1.35) { cam.pos = doCentro(-5.4 + 0.5 * t, 2, 1); cam.olha = doCentro(0, 0, 0.8); cam.fov = 50; cam.k = 16; corta(t < 0.03); }
		else { cam.pos = doCentro(-2.3 + 0.2 * (t - 1.35), 0.5, 1.2); cam.olha = doCentro(0, 0, 1.45); cam.fov = 42; cam.k = 40; corta(t < 1.38); }
		break;
	}
	case 3: // por trás do rival: o céu se abre e a pedra vira o céu
	{
		const double s = suave(k), q = std::pow(k, 1.4); escurece(1); a.aura = 0; brasa.forca = 0.55 * s; auto& m = meteoros[0]; m.r = mix(90, METEORO - 10, q); m.p = doCentro(mix(-330, -170, q), 0, mix(330, 335, q)); m.giro += dt * 0.08; m.calor = 0.6 + 0.4 * k; tremor(0.1 + 0.6 * k);
		for (int x = 0; x < 2; x++) { const double g = ale(0, 6.28); const V r = lado * std::cos(g) + V(0, 1, 0) * std::sin(g); poeira(soma(m.p, r, m.r * ale(1, 1.2)), r * ale(20, 45), x ? "#3a2f45" : "#241a26", ale(20, 36), ale(0.9, 1.6), 1.5, 0.5); } // as nuvens saem da frente
		if ((tick -= dt) <= 0) { tick = 0.55; tocar(k > 0.5 ? "tremor" : "vento"); }
		cam.pos = doCentro(mix(4.5, 34, s), mix(1.2, 3, s), mix(1, 5, s)); cam.olha = doCentro(-70, 0, mix(11, 36, s)); cam.fov = 72; cam.k = 18; corta(t < 0.03); break;
	}
	case 4: // o planeta de longe: a câmera sai de perto da pedra e recua até caberem as duas na tela
	{
		passoTerra(dt, 0, -1); const V n = ondeCai(); const double s = suave(lim(k * 1.12)); V d = n + V(-0.35, 0.5, 0) * (1 - k); d.normaliza(); auto& m = meteoros[0]; m.r = NOESPACO; m.p = longe() + d * (RT + NOESPACO + mix(78, 5, std::pow(k, 1.3))); m.giro += dt * 0.1; m.calor = 1;
		if (k > 0.8) tremor(0.5 * (k - 0.8) * 5); V p1 = longe() + V(-172, 52, 92), p0_ = m.p + V(-24, 13, 40); cam.pos = p0_; cam.pos.rumo(p1, s); V o1 = longe() + V(0, 2, 44); cam.olha = m.p + V(4, -5, -14); cam.olha.rumo(o1, s); cam.fov = 52; cam.k = 60; corta(t < 0.03); break;
	}
	case 5: // desce, e ele segura com as duas mãos; a câmera sai das mãos dele e se afasta até ele sumir debaixo da pedra
	{
		constexpr double PEGA = 0.6, ABRE = 1.35; const double u = lim(t / PEGA), g = suave(lim((t - PEGA) / 2.2)), fundo = 0.35 * g; escurece(1); a.aura = 0; brasa.forca = 0.55 + 0.35 * k; auto& m = meteoros[0]; m.r = METEORO; m.calor = 1;
		if (u >= 1 && !bateu)
		{
			bateu = true; dano(30); clarao(0.6); jogo.tremor = 1.4; jogo.congelar(0.08); tocar("explosao"); tocar("punho_forte"); abre(p0, p0, LAVA, 10); onda(doCentro(0, 0, 0.5), "#ffffff", 40, 0.8); onda(doCentro(0, 0, -3), "#ffffff", 260, 2.4); poRasteiro(p0, 30, 1.6); pedra(p0, 40, 0.7, 18); // o mar recua em volta da ilha
		}
		if (bateu) { ruina.corte = 2.6 + 1.4 * g; ruina.fundo = 0.2 + fundo; ruina.piso = 2 + g; ruina.arranca = 0.5 * suave(lim((t - PEGA) / 0.6)); ruina.racha = 6 + 60 * g; ruina.acende = lim((t - PEGA) * 3); ruina.calor = 0.3 + 0.6 * g; ruina.queima = 5 + 14 * g; ruina.queimado = g; }
		v.pos = p0; if (bateu) { v.pos.x += ale(-1, 1) * 0.03; v.pos.y = -0.15 - fundo; } olhar(v, -dir); const double baixo = bateu ? v.pos.y + mix(2.05, 1.95, g) : 2.05;
		m.p = doCentro(-110 * (1 - u * u), 0, METEORO + baixo + 130 * (1 - u * u)); if (bateu) m.p += solto(0.04); m.giro += dt * (1 - u) * 0.1;
		if (bateu && (tick -= dt) <= 0) { tick = 0.2; dano(10); if (t < ABRE + 0.4) tocar("olhos_max"); }
		if (bateu && (tickR -= dt) <= 0) { tickR = 0.2; const double an = ale(0, 6.28); const V rumo(std::cos(an), 0, std::sin(an)); if (vez % 2) brasas(p0, LAVA, 6, 34); else poRasteiro(soma(p0, rumo, ruina.corte + 1), 6, 0.7); if (vez % 4 == 0) { tocar("tremor"); onda(doCentro(0, 0, -3), "#ffffff", 200, 1.8); } vez++; }
		tremor(0.35 + 0.35 * k); const int nn = t < PEGA + 0.12 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = doCentro(3, 14, 1.7); cam.olha = doCentro(0, 0, 2 + 10 * (1 - u)); cam.fov = 66; cam.k = 14; }
		else
		{
			const double w = suave(lim((t - ABRE) / 1.7)), d = 2.7 * std::pow(520 / 2.7, w), perto = v.pos.y + 0.85; cam.pos = doCentro(-d * 0.35, d * 0.94, perto + 34 * std::pow(d / 520, 1.5)); // recua sempre na mesma proporção: ele diminui sem parar
			cam.olha = doCentro(0, 0, mix(v.pos.y + 1.35, 165, std::pow(w, 4))); cam.fov = mix(52, 68, w); cam.k = 60;
		}
		corta(troca); break;
	}
	case 6: // basta olhar: o fogo negro pega no rival, que está com as duas mãos ocupadas, e a pedra cede
	{
		constexpr double OLHOS = 0.7, COSTAS = 1.5, PEGA = 1.95, PERTO = 2.9, CEDE = 4.6; const int nn = t < COSTAS ? 0 : t < PERTO ? 1 : t < CEDE ? 2 : 3; const bool troca = nn != ang; ang = nn; const double cai = lim((t - CEDE) / 1.4);
		escurece(nn ? 0.65 : 0.85); a.aura = 0; brasa.forca = 0.9; v.pos = p0; v.pos.x += ale(-1, 1) * (foi ? 0.045 : 0.03); v.pos.y = -0.5; olhar(v, -dir); auto& m = meteoros[0]; m.r = METEORO; m.calor = 1;
		m.p = doCentro(0, 0, METEORO + v.pos.y + 1.95 - 0.55 * suave(lim(cai / 0.7)) - 0.5 * std::pow(lim((cai - 0.7) / 0.3), 2)) + solto(foi ? 0.05 : 0.03); tremor(nn ? 0.25 + 0.6 * cai : 0.05);
		if (t >= OLHOS && !berrou) { berrou = true; tocar("olhos_abre"); tocar("olhos_maxabre"); clarao(0.15); tremor(0.15); }
		if (t >= PEGA && !foi) { foi = true; tick = 0.8; tocar("fogao"); tocar("olhos_tiro"); clarao(0.25); jogo.congelar(0.1); tremor(0.7); dano(30); jogo.saida.fala(v.lado, "dano_forte"); }
		if (foi) { v.fogoNegro = 3; if ((tick -= dt) <= 0) { tick = 0.55; dano(6); tocar("fogo"); } }
		if (nn == 3 && !caiu) { caiu = true; tocar("astro_racha"); tocar("tremor"); onda(doCentro(0, 0, -0.3), "#ffffff", 40, 0.8); poRasteiro(p0, 14, 1.2); }
		if (!nn) { const double z = t / COSTAS; const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; cam.pos = soma(o, f, 0.56 - 0.12 * z); cam.pos.y -= 0.014; cam.olha = o; cam.olha.y -= 0.014; cam.fov = 18; cam.k = 60; } // os olhos fecham e abrem
		else if (nn == 1) { const double z = (t - COSTAS) / (PERTO - COSTAS); cam.pos = doCentro(-36.5 + 0.8 * z, 1.5, 1.55); cam.olha = doCentro(0, 0.25, 1.05); cam.fov = 17; cam.k = 60; } // por cima do ombro dele, com o rival acendendo lá na frente
		else if (nn == 2) { const double z = (t - PERTO) / (CEDE - PERTO); cam.pos = doCentro(-3.3 + 0.5 * z, 1.3 - 0.7 * z, v.pos.y + 0.8); cam.olha = doCentro(0, 0, v.pos.y + 1.3); cam.fov = 50; cam.k = 40; }
		else { cam.pos = doCentro(-3, -1.5, v.pos.y + 0.6); cam.olha = doCentro(0, 0, v.pos.y + 1.05 - 0.25 * cai); cam.fov = 54; cam.k = 40; }
		corta(troca); break;
	}
	case 7: // a batida: primeiro o planeta inteiro sente, depois a cratera por dentro, e ele desce de costas
	{
		constexpr double DESCE = 2.8, VOLTA = 4.8, FIM = 6.12; const int nn = t < DESCE ? 0 : t < VOLTA ? 1 : 2; cacos.t += dt; a.aura = 0;
		if (!nn)
		{
			afunda(); passoTerra(dt, 0.68 * suave(lim((t - AFUNDA) / 1.7)), -1); const double s = suave(t / DESCE); cam.pos = longe() + V(mix(-135, -185, s), mix(40, 62, s), mix(132, 98, s)); cam.olha = longe() + V(0, 2, mix(48, 26, s)); cam.fov = 54; cam.k = 60; corta(t < 0.03);
			if (bateu && (tick -= dt) <= 0 && t < 2) { tick = 0.3; const V n = ondeCai(); explosao(longe() + n * (RT + 3) + solto(16), "#ff6a1a", ale(6, 11)); tocar("tremor"); } break;
		}
		if (nn != longeE) { longeE = nn; if (nn == 1) { abreCratera(); jogo.tremor = 0.6; } corta(); }
		const bool volta = t >= FIM; if (volta && !foi) { foi = true; clarao(1.6); cratera.ativa = cacos.ativo = false; for (auto& m : meteoros) m.ativo = false; marcar(p0, 12, "#1a100c"); jogo.devastar(p0); } // o clarão cobre a volta da ilha
		escurece(volta ? 0 : 1); brasa.forca = volta ? 0.2 : 0.8; v.pos = p0; v.pos.y = 0.05; a.pos = doCentro(-13, 0, 11 * (1 - suave(lim((t - 4.1) / 1.7)))); olhar(a, -dir); tremor(0.12 * !volta);
		if (!volta && sorte(0.35)) { const V p = doCentro(ale(-50, 50), ale(-50, 50), 1); poeira(p, V(0, ale(3, 8), 0), "#4a3a34", 5, 1.6, 1.3, 0.4); }
		if (nn == 1) { const double s = suave(lim((t - DESCE) / (VOLTA - DESCE))); cam.pos = doCentro(mix(235, 5.5, s), mix(120, 5, s), 3.6 + 150 * std::pow(1 - s, 1.5)); cam.olha = doCentro(mix(-40, -0.5, s), 0, 0.4); cam.fov = mix(66, 52, s); cam.k = 60; } // da beira da cratera até o rival, lá no fundo
		else { cam.pos = soma(soma(a.pos, dir, -3.8), lado, 1.3); cam.pos.y = std::fmax(0.5, a.pos.y + 0.8); cam.olha = a.pos; cam.olha.y += 1.15; cam.fov = 50; cam.k = 14; }
		break;
	}
	default: break;
	}
}

/* ---------- cenas finais (src/finais.js): entram no lugar do último trecho quando o golpe decide a luta ---------- */
void Cena::estouro(double r1, double r2, double r3, const char* cor2, const char* marca)
{
	const V c = epicentro(), m = no(c, 1); apaga(); arremata(); v.vida = 0; quadroForte(m); clarao(1.2); explosao(m, a.cfg.corRaio, r1); explosao(m, cor2, r2); explosao(m, "#ffffff", r3); pedra(m, 60, 3, 22); onda(c, "#ffffff", 40, 1.2); jogo.tremor = 1.4; marcar(c, 7, marca); tocar("explosao"); p0 = c; tick = 0;
	geiser(c, 34, qual == flash ? 3.5 : 5.5, ruina.cor); detritos(c, c, ruina.cor, 1.6, 18); poRasteiro(c, 24, 1.6); tickR = 0.2; brasa.forca = 1; ruina.calor = ruina.acende = 1; // nas cenas finais o chão não se fecha: ele fica aberto até o espaço aparecer
}
void Cena::mostrarAstro(Espaco e, const V& onde) { espaco = e; centro = onde; astro.brilho = 1; astro.furo = astro.desde = astro.apaga = astro.racha = astro.ex = astro.fogo = astro.raioF = astro.raios = astro.verde = 0; astro.tam = 1; astro.lua = astro.clarao = e == Espaco::lua; astro.sol = e == Espaco::sol; }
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
	const bool semFala = qual == tengai, mudo = qual == olhar_ || semFala; const char* ev = mudo ? "contra" : "final"; // a fala da lua e a voz do narrador com o nome dela são do outro Ultimate
	const std::string ult = "ult_" + a.cfg.id; const double t1 = t0 + (semFala ? 0.6 : std::fmax(3.0, jogo.saida.duracaoFala(a.lado, ev) + 0.5)), t2 = t1 + std::fmax(1.1, jogo.saida.duracaoNarrador("ultimate") - 0.35), t3 = t2 + (mudo ? 2.2 : std::fmax(2.2, jogo.saida.duracaoNarrador(ult) + 0.3));
	const int nn = (t >= t0) + (t >= t1) + (t >= t2) + (t >= t3); if (nn == passoF) return; passoF = nn;
	if (nn == 1 && !semFala) { legenda = true; fala(ev); }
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
			a.pos.y = v.pos.y = 0; jogo.dentro(a.pos, 70); acharEspaco(14); limparPerto(a.pos, 16); quadroForte(v.meio()); clarao(0.8); impacto(v.meio(), a.cfg.cor, 1.1); tocar("punho_forte"); tocar("relampago_forte"); tocar("barreira_forte"); fala("ki");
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
	else if (qual == tengai) // Tengai Shinsei: a pedra abre o planeta até o meio, e ele fica no ar, pequeno, em cima da cratera
	{
		if (i == 0) { apaga(); legenda = false; arremata(); v.vida = 0; v.pos = p0; v.fogoNegro = 0; deLonge(true); bateu = false; tick = 0; tocar("astro_racha"); }
		else { passoF = 0; tick = tickR = 0; tocar("vento"); abreCratera(); visivel[v.lado] = false; cacos.t = 0.9; clarao(0.6); a.pos = doCentro(-15, 0, 17); olhar(a, dir); }
	}
	else if (qual == meteoro) // Galáxia Apagada: a mesma esfera que saiu da Terra atravessa a lua, engole Saturno, estoura o sol e apaga a Via Láctea, começando pelo lugar onde o sol ficava
	{
		luzPropria = true; saturno.ativo = galaxia.ativo = false;
		if (i == 0) { apaga(); arremata(); v.vida = 0; aoEspaco(Espaco::lua); visivel[0] = visivel[1] = true; astro.verde = 1; bateu = foi = false; ang = -1; tocar("voo"); tocar("flash_raio"); }
		else if (i == 1) { aoEspaco(Espaco::lua); astro.lua = astro.clarao = false; visivel[a.lado] = true; a.pos = longe(); foi = bateu = false; ang = -1; tocar("tremor"); }
		else if (i == 2) { aoEspaco(Espaco::sol); rOrig = longe() + V(-84, -40, 128); rDir = longe() - rOrig; rDir.normaliza(); astro.alvo = -rDir; foi = false; tocar("voo"); }
		else if (i == 3) { aoEspaco(Espaco::lua); astro.lua = astro.clarao = false; clarao(1); esfera.ativo = false; galaxia.ativo = true; galaxia.onda = 0; foi = false; tocar("vento"); }
		else { esfera.ativo = false; aoEspaco(Espaco::lua); astro.lua = astro.clarao = false; astro.brilho = 0.02; visivel[a.lado] = true; passoF = 0; foi = false; a.pos = longe() + V(0, -1.32, 188.6); a.dir.set(0, 0, -1); tocar("vento"); }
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
		ceuFecha(0.8, 1 + t); a.aura = 0; if (t >= 0.3 && !bateu) { bateu = true; tocar("sharingan"); tocar("rinnegan"); tocar("tremor"); clarao(0.15); tremor(0.12); }
		const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; cam.pos = soma(o, f, 0.52 - 0.08 * k); cam.pos.y -= 0.014; cam.olha = o; cam.olha.y -= 0.014; cam.fov = 18; cam.k = 60; corta(t < 0.05); break;
	}
	case 2: // por cima do ombro dele: basta olhar, e o fogo negro pega
		ceuFecha(0.7, 2.5 + t); luzPropria = true; sol = 1.6; luzCeu = 1.05; a.aura = 0.3;
		if (t >= 0.35 && !foi) { foi = true; tocar("amaterasu"); tocar("fogao"); clarao(0.25); jogo.congelar(0.12); tremor(0.7); dano(60); jogo.saida.fala(v.lado, "dano_forte"); }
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
	else if (qual == tengai) switch (i)
	{
	case 0: // vista do espaço: a ferida cresce, racha o planeta de um lado ao outro, e os pedaços saem voando
	{
		const double e = std::fmax(0.0, t - AFUNDA); cacos.t += dt; afunda(); passoTerra(dt, 0.98 * suave(lim(e / 3.6)), -1); terra.onda = e ? 1 - expo(-e * 0.9) : 0; tremor(0.3 * (1 - k)); const double s = suave(k);
		if (bateu && (tick -= dt) <= 0 && t < 4.1) { tick = 0.28; const V n = ondeCai(); explosao(longe() + n * (RT + 3) + solto(24), "#ff6a1a", ale(6, 13)); tocar(sorte(0.5) ? "explosao" : "tremor"); }
		cam.pos = longe() + V(mix(-125, -160, s), mix(36, 48, s), mix(125, 150, s)); cam.olha = longe() + V(0, 0, mix(46, 10, s)); cam.fov = 54; cam.k = 60; corta(t < 0.03); break;
	}
	default:
	{
		escurece(1); a.aura = 0; brasa.forca = 1; cacos.t += dt; a.pos = doCentro(-15, 0, 17 + std::sin(t * 1.3) * 0.12); olhar(a, dir);
		if ((tick -= dt) <= 0) { tick = 2.6; fumaceira(doCentro(ale(-120, -65), ale(-70, 70), 6), ale(7, 8), 4); brasas(doCentro(-6, 0, 0), LAVA, 13, 34); }
		if ((tickR -= dt) <= 0) { tickR = ale(2.4, 4); geiser(doCentro(ale(-75, -45), ale(-30, 30), 2), ale(12, 22), 2.4, LAVA); tocar("tremor"); tremor(0.2); }
		cam.pos = doCentro(17 - 1.5 * suave(lim(t / 8)), 13, 6); cam.olha = doCentro(-15, 0, 19); cam.fov = 48; cam.k = 40; corta(t < 0.03); encerramento(1.4); break;
	}
	}
	else if (qual == meteoro) switch (i)
	{
	case 0: // a esfera não explodiu: ele a empurra com as duas mãos, com o rival preso na frente, e ela atravessa a lua
	{
		constexpr double T = 1.42, R = 4; const V c = longe(); V u(0.80, 0.10, -0.59); u.normaliza(); V h(u.x, 0, u.z); h.normaliza(); const V l(-u.z, 0, u.x); const double e = std::fmax(0.0, t - T); sol = 2; luzCeu = 1; a.aura = 1;
		const V p = soma(c, u, -(RL + R - 0.6) + (t - T) * 25); esfera = { true, p, R * (1 + 0.02 * std::sin(t * 40)) }; a.pos = soma(p, u, -R * 0.97) - h * 1.05 - V(0, 1.42, 0); olhar(a, h); v.pos = soma(p, u, R + 0.3) - V(0, 0.95, 0); olhar(v, -h);
		for (int x = 0; x < 3; x++) brilho(p + solto(R), u * -14, x % 2 ? cor : "#d8ffc4", 0.35, 0.5); faiscas(soma(p, u, R), cor, 2, 1, 0.05); tremor(t < T ? 0.3 + 0.3 * t / T : 0.4);
		astro.racha = std::pow(lim((t - T + 0.4) / 0.4), 1.4); astro.ex = e; astro.raioF = e ? 0.6 + 2.1 * (1 - expo(-e * 2.4)) : 0; astro.fogo = e ? std::fmin(1.0, e * 12) * expo(-std::fmax(0.0, e - 0.5) * 1.5) : 0; astro.clarao = !bateu; if (t > T - 0.4 && !foi) { foi = true; tocar("astro_racha"); }
		if (t >= T && !bateu) { bateu = true; visivel[v.lado] = false; quadroForte(c); clarao(1.2); tocar("astro_estouro"); tocar("explosao"); onda(c, cor, 60, 1.5); onda(c, "#ffffff", 32, 0.9); for (int x = 0; x < 50; x++) brilho(c, (u * 0.6 + solto(1)) * 30, x % 2 ? cor : "#d8ffc4", ale(0.3, 0.8), 0.9); } // o rival some aqui
		const int nn = t > 0.85; if (!nn) { cam.pos = soma(soma(p, l, 10.5), u, -1) + V(0, 1.6, 0); cam.olha = soma(p, u, 0.8) - V(0, 0.3, 0); cam.fov = 58; cam.k = 400; } else { cam.pos = soma(soma(c, l, 37), u, 3) + V(0, 6, 0) + solto(0.5 * expo(-e * 2) * bateu); cam.olha = soma(c, u, 3 * lim(e)); cam.fov = 52; cam.k = 40; }
		corta(nn != ang); ang = nn; break;
	}
	case 1: // agarra Saturno pelo anel, gira com ele e o joga na esfera, que o engole
	{
		constexpr double GIRA = 0.9, SOLTA = 1.6, BATE = 1.86, R = 8; const V o = longe(), alvo_ = o + V(50, 2, -17); const double u = lim((t - GIRA) / (SOLTA - GIRA)), g = 6.28319 * std::pow(u, 1.35); const V d(std::sin(g), 0, -std::cos(g)); sol = 2.2; luzCeu = 1; a.pos = o + V(0, std::sin(t * 1.7) * 0.04, 0); if (t < GIRA) a.pos.soma(d, 0.05 * std::sin(t * 47) * lim(t * 3) - 0.3 * suave(lim(t / GIRA))); // puxa, e o planeta vem
		double r = 5; if (t < SOLTA) { a.aura = 0.7 + 0.3 * u; olhar(a, d); saturno.ativo = true; saturno.e = Eixos::de({}, 0, -g) * Eixos::de({}, -0.2, 0, 0.17); /* o planeta fica um pouco abaixo das mãos, para se ver o anel por cima */ saturno.r = R; saturno.e.o = a.pos + V(0, 1.62, 0) + d * 0.45 + saturno.e.z * -(2.262 * R - 0.12); alto = saturno.e.o; }
		else if (t < BATE) { if (!foi) { foi = true; tocar("sonico"); tocar("decola_forte"); onda(a.meio(), "#ffffff", 16, 0.4); tremor(0.8); } saturno.e.o = alto; saturno.e.o.rumo(alvo_, (t - SOLTA) / (BATE - SOLTA)); a.aura = 1; }
		else
		{
			if (!bateu) { bateu = true; clarao(0.9); tocar("astro_estouro"); tocar("explosao"); onda(alvo_, cor, 50, 1.2); onda(alvo_, "#ffffff", 28, 0.7); jogo.tremor = 1.1; }
			const double q = lim((t - BATE) / 0.42); saturno.ativo = q < 1; saturno.r = R * std::sqrt(1 - q * q); saturno.e = saturno.e * Eixos::de({}, 0, dt * 5); saturno.e.o = alvo_; r = mix(5, 11, suave(q)) + 0.9 * std::sin(q * 3.14159); a.aura = 0.6;
			if (q < 1) for (int x = 0; x < 5; x++) { const double an = ale(0, 6.28), f = ale(14, 22); const V p = alvo_ + V(std::cos(an) * f, ale(-2, 2), std::sin(an) * f); brilho(p, (alvo_ - p) * 3, x % 2 ? "#ffe2a8" : cor, 0.5, 0.33); } // pedaços do anel puxados para dentro
		}
		const double vai = lim((t - 2.4) / 0.4); esfera = { true, alvo_ + V(120 * vai * vai, 0, -40 * vai * vai), r * (1 + 0.02 * std::sin(t * 40)) }; saturno.luz = t < GIRA ? 0.25 : t < SOLTA ? 0.4 : 1.6; saturno.bola = alvo_ - saturno.e.o; saturno.bola.normaliza();
		if (t < SOLTA && (tick -= dt) <= 0) { tick = 0.12; faiscas(a.pos + V(0, 1.62, 0) + d * 0.5, cor, 0.5, 2, 0.02); if (vez++ % 3 == 0) tocar("tremor"); } if (t < SOLTA) tremor(0.12 + 0.35 * u);
		const int nn = t > GIRA; if (!nn) { cam.pos = o + V(2.3, 3.1, 4.9 + t * 0.5); cam.olha = o + V(-0.6, 0.9, -8); cam.fov = 54; } else { cam.pos = o + V(19, 19, 66); cam.olha = o + V(17, -1, -8); cam.fov = 54; } cam.k = 40; corta(nn != ang); ang = nn; break;
	}
	case 2: // a esfera entra no sol, que fica verde, incha e estoura
	{
		constexpr double T = 0.55, ESTOURA = 1.72; const double D = (rOrig - longe()).tam() - RS, e = std::fmax(0.0, t - T), q = suave(lim(e / 0.6)), incha = suave(lim((t - 0.85) / (ESTOURA - 0.85)));
		if (t < T + 0.25) { esfera = { true, soma(rOrig, rDir, D * std::pow(t / T, 1.3)), 11 }; for (int x = 0; x < 3; x++) brilho(esfera.p + solto(10), rDir * -50, cor, 1.6, 0.4); } else esfera.ativo = false;
		if (t >= T && !bateu) { bateu = true; clarao(0.8); tocar("astro_estouro"); onda(soma(longe(), rDir, -RS), cor, 70, 1.2); }
		astro.desde = e; astro.verde = q; astro.tam = 1 + incha * 0.34 + 0.02 * q * std::sin(t * 34); if (bateu && (tick -= dt) <= 0) { tick = 0.3 - 0.18 * incha; tocar("tremor"); onda(longe(), cor, RS * astro.tam * 1.7, 0.5); }
		if (t >= ESTOURA) { if (!foi) { foi = true; clarao(1); tocar("astro_estouro"); tocar("explosao"); tocar("tempestade_explosao"); } esfera = { true, longe(), mix(60, 210, lim((t - ESTOURA) / 0.4)) }; } // engole até a câmera, e dali sai a galáxia
		fixa(196, bateu ? 0.3 + 1.6 * incha : 0); break;
	}
	case 3: // a câmera se afasta do lugar onde ficava o sol até caber a galáxia; a onda verde apaga braço por braço, e o miolo por último
	{
		constexpr double ABRE = 1.25; const double w = 1 - std::pow(1 - lim(t / ABRE), 3), u = lim((t - 0.95) / 2.3); galaxia.t += dt; galaxia.e = Eixos::de(longe(), -0.92, 0, t * 0.03); const V p = galaxia.e.ponto(V(0, -0.42, 0) * GALAXIA);
		galaxia.onda = 0.03 * lim(t * 2) + 1.95 * std::pow(u, 1.7); astro.brilho = 0.4 * (1 - 0.95 * suave(u)); esfera = { t < 2, p, 1.6 * (1 - 0.85 * lim((t - 1) / 0.9)) + 0.15 * std::sin(t * 30) };
		if (t > 0.95 && !foi) { foi = true; tocar("astro_racha"); tocar("explosao"); onda(p, cor, 26, 1); } if (u > 0 && (tick -= dt) <= 0) { tick = 0.4; tocar("tremor"); } tremor(0.15 * lim(u * 4) * (1 - u));
		cam.pos = p + V(-3, 8, 26); cam.pos.rumo(longe() + V(0, 16, 186), w); cam.olha = p; cam.olha.rumo(longe() + V(0, 4, 0), w); cam.fov = 45; cam.k = 400; corta(t < 0.03); break;
	}
	default: // não sobrou estrela: só a aura dele ilumina. De costas, ofegante, ele se vira, e a raiva não passou
	{
		constexpr double FALA = 2.2, BERRA = 3.45; const double vira_ = suave(lim((t - 1.2) / 0.75)) * 3.14159, berro = suave(lim((t - BERRA) / 0.14)) * (1 - suave(lim((t - 5) / 0.8))), folego = 0.5 + 0.5 * std::sin(t * 6.4); a.pos.y = longe().y - 1.32 + std::sin(t * 1.4) * 0.03; a.dir.set(std::sin(vira_), 0, -std::cos(vira_));
		sol = 0.1 + 0.35 * berro; luzCeu = 0.1 + 0.25 * berro; astro.brilho = 0.02; a.aura = lim(t / 0.7) * (0.36 + 0.16 * folego) + 0.5 * berro; if (t >= BERRA && !foi) { foi = true; clarao(0.35); tocar("barreira_forte"); tocar("tremor"); onda(a.meio(), cor, 9, 0.6); onda(a.meio(), "#ffffff", 5, 0.4); } tremor(0.45 * berro);
		if (sorte(0.25 + 0.6 * berro)) brilho(a.meio() + solto(0.8), V(0, ale(1, 4), 0), cor, 0.05, 0.7); if (sorte(0.06 + 0.5 * berro)) faiscas(a.meio() + solto(0.5), cor, 0.8, 1, 0.012);
		fixa(192, 0.03 * berro); encerramento(FALA); break;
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
