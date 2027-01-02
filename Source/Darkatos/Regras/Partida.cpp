// Tradução da simulação de src/main.js: rounds, relógio, tiros, disputa de raios e nocaute.
#include "Cena.h"
#include "Rocha.h"
#include <algorithm>
#include <cstring>
#include <random>

namespace dk
{
const char* nome(Fase f) { static const char* N[] = { "intro", "luta", "ko", "fim" }; return N[static_cast<int>(f)]; }

Partida::Partida(const Dados& D_, const Opcoes& op_, Corpo* c1, Corpo* c2, Saida& s, bool ja)
	: D(D_), R(D_.naPraca(op_.arena) ? D_.RPraca : D_.R), op(op_), saida(s), praca(D_.naPraca(op_.arena)), ficha{ op_.dupla() ? *D_.ficha(op_.p1) : Ficha(), op_.dupla() ? *D_.ficha(op_.p2) : Ficha() }, sombra(op_.chefe ? vilaoDaTorre(D_, op_.p1) : Ficha()), a(op_.dupla() ? ficha[0] : *D_.ficha(op_.p1), c1, *this, 0), b(op_.dupla() ? ficha[1] : op_.chefe ? sombra : *D_.ficha(op_.p2), c2, *this, 1), l{ &a, &b }
{
	auto motor = std::make_shared<std::mt19937>(std::random_device{}()); ale = aleIA = [motor] { return std::uniform_real_distribution<double>(0, 1)(*motor); };
	pedras = deFabrica(); restaurarPredios(); a.alvo = &b; b.alvo = &a; if (ja) comecar(); // a arena é montada antes de a luta começar e já precisa das pedras
}
void Partida::comecar()
{
	const Nivel& n = *D.nivel(op.nivel); treino = !op.dois && n.parado; vit[0] = vit[1] = 0; round = 1; lava = {}; arraso = {}; crateras.clear(); nCratera = 0; vitAlvo = treino ? 1 : op.dupla() ? 1 : (op.rounds + 1) / 2; semLimite = treino || op.tempo <= 0; empate = false;
	for (Entrada& e : entradas) { e.limpar(); e.prender(); }
	saida.tocar("gongo"); iniciarRound();
}
void Partida::iniciarRound()
{
	const bool segue = round > 1 || empate; nova = !segue; const auto sa = a.stats; const auto sb = b.stats;
	if (op.dupla()) for (int i = 0; i < 2; i++) // quem começa e quem espera
	{
		const Ficha *um = D.ficha(i ? op.p2 : op.p1), *dois = D.ficha(i ? op.p2b : op.p1b); if (ficha[i].id != um->id) { ficha[i] = *um; trocas[i]++; }
		reserva[i] = { dois, dois->vida, dois->vida, R.kiInicial, R.habInicial }; cdReveza[i] = 2; caiu[i] = tPensa[i] = 0;
	}
	if (!segue) { pedras = deFabrica(); restaurarPredios(); } if (!segue || carros.empty()) porCarros(); /* o que se quebrou num round continua quebrado no outro */ lava.jorros.clear(); lava.prox = 2.5; quedas.clear(); soltas.clear(); projeteis.clear(); a.reset({ 0, 0, 9 }); b.reset({ 0, 0, -9 }); for (Lutador* q : l) { q->piso = pisoEm(q->pos); q->pos.y = q->piso; } if (segue) { a.stats = sa; b.stats = sb; }
	a.dir.set(0, 0, -1); b.dir.set(0, 0, 1); a.olho = 3.14159265358979; b.olho = 0; a.estado = b.estado = Est::espera; a.guardar(); b.guardar();
	const Nivel& n = *D.nivel(op.nivel); ia[0].reset(op.demo ? new Rival(n, a.cfg.jeito, *this) : nullptr); ia[1].reset(op.dois ? nullptr : new Rival(n, b.cfg.jeito, *this)); prova = Prova::nada; provaFinal = false; tProva = 99; tRaioRival = 0;
	fase = Fase::intro; tFase = 0; lento = 1; gelo = 0; choque = {}; troca = {}; descansoTroca = 3; jaTrocou = false; vencedor = nullptr; cena.reset(); acabou = empate = false; faltaFalaFim = false; tempo = op.tempo;
	b.multDano = op.dois ? 1 : op.bate >= 0 ? op.bate : n.forca; a.multDano = op.couro; if (treino) mudarRival(op.rival);
	static const char* NUMERO[] = { "", "um", "dois", "tres", "quatro" };
	const bool rounds = vitAlvo > 1, ultimo = rounds && vit[0] == vitAlvo - 1 && vit[1] == vitAlvo - 1; const std::string fala = !rounds ? "prontos" : ultimo ? "round_final" : std::string("round_") + NUMERO[round < 5 ? round : 4];
	anuncio = rounds ? std::fmax(1.5, saida.duracaoNarrador(fala) - 0.5) : 1.2; anunciou = false;
	// conversa antes da luta, própria de cada dupla; sem gravação, aparece só a legenda
	roteiro.clear(); vez = 0; quemFala = -1; legenda.clear(); double quando = 0; for (int i = 0; i < 2; i++) marca[i] = l[i]->pos;
	if (op.conversa && !op.demo && !segue)
	{
		const bool iguais = &a.cfg == &b.cfg || (op.dupla() && a.cfg.id == b.cfg.id); const int um = iguais || quemComeca(a.cfg.id, b.cfg.id) == a.cfg.id ? 0 : 1;
		for (int k = 0; k < (iguais ? 1 : 2); k++)
		{
			const int q = k ? 1 - um : um; const Conversa c = entradaDe(l[q]->cfg, l[1 - q]->cfg, ale()); if (c.texto.empty()) continue;
			const double grava = std::fmin(6.0, saida.duracaoExata(q, c.evento.c_str())); const CenaDeEntrada cena_ = cenaDeEntrada(l[q]->cfg); roteiro.push_back({ quando, q, c, cena_.voz }); quando += std::fmax(cena_.dura, cena_.voz + (grava > 0 ? grava : 1.1 + letras(c.texto) * 0.05) + 0.35);
		}
	}
	introFim = (roteiro.empty() ? 0 : quando) + anuncio; conversar(); encenar(0); // a primeira imagem do round já é a da entrada
}
/** no Treino o rival pode ficar parado, defender, soltar raios ou lutar de verdade, no nível Normal */
void Partida::mudarRival(RivalTreino r)
{
	op.rival = r; if (!treino) return; const Nivel& n = *D.nivel(r == RivalTreino::luta ? "normal" : op.nivel); ia[1].reset(new Rival(n, b.cfg.jeito, *this)); b.multDano = n.forca; tRaioRival = 0;
}
bool Partida::voltarAoLugar()
{
	if (!treino || fase != Fase::luta || cena) return false; for (Lutador* q : l) if (q->estado == Est::transformando || q->estado == Est::volta || q->estado == Est::cine) return false;
	choque = {}; troca = {}; descansoTroca = 2; jaTrocou = false; projeteis.clear(); gelo = 0; lento = 1; tRaioRival = 0;
	for (Lutador* q : l) // reset zera tudo, como num round novo: o que ele já tinha juntado volta
	{
		const double ki = q->ki, hab = q->hab, trans = q->tTrans; const int portao = q->portao; const auto stats = q->stats; const bool primeiro = q == &a;
		q->reset(V(0, 0, primeiro ? 9 : -9)); q->ki = ki; q->hab = hab; q->tTrans = trans; q->portao = portao; q->stats = stats; q->casca = q->couraca();
		q->dir.set(0, 0, primeiro ? -1 : 1); q->olho = primeiro ? 3.14159265358979 : 0; dentro(q->pos); q->piso = pisoEm(q->pos); q->pos.y = q->piso; q->guardar();
	}
	return true;
}
void Partida::iniciarProva()
{
	fecharEntradas(); roteiro.clear(); vez = 0; quemFala = -1; legenda.clear(); anunciou = true; fase = Fase::luta; tFase = tProva = 0; a.muda(Est::livre); b.muda(Est::livre);
	Lutador &x = *l[ladoProva], &o = *x.alvo; a.ki = b.ki = R.ki; a.hab = b.hab = R.habMax;
	if (prova == Prova::ultimateTrans || prova == Prova::especialTrans || prova == Prova::transformado || prova == Prova::chamas || prova == Prova::puxao) x.tTrans = R.transDura;
	if (prova == Prova::ultimate || prova == Prova::ultimateTrans) { provaFinal = true; o.vida = o.vidaFantasma = 120; } // tão pouca vida que o especial sempre decide
	if (prova == Prova::chamas || prova == Prova::puxao) { a.pos.z = 4; b.pos.z = -4; a.guardar(); b.guardar(); }
}
void Partida::comandosDoTreino(Comandos* cmd, double dt)
{
	tProva += dt; if (provaFinal && !cena && tProva > 5) provaFinal = false; // o especial não pegou
	if (choque.ativo) cmd[1].forca = op.forcaChoque;
	else if (tProva < 4 && !cena) cmd[1] = Comandos(); // durante a prova ele não atrapalha
	else if (op.rival == RivalTreino::defende) cmd[1].defesa = true;
	else if (op.rival == RivalTreino::raio && !cena && b.estado == Est::livre && (tRaioRival += dt) > 2.5) { tRaioRival = 0; b.ki = R.ki; cmd[1].raioP = true; }
	if (prova == Prova::nada) return;
	Comandos& c = cmd[ladoProva]; c = Comandos();
	switch (prova)
	{
	case Prova::especial: case Prova::especialTrans: case Prova::ultimate: case Prova::ultimateTrans: c.ultP = true; break;
	case Prova::transformar: c.vingaP = true; break;
	case Prova::choque: cmd[0] = cmd[1] = Comandos(); cmd[0].raioP = cmd[1].raioP = true; break;
	case Prova::socos: iniciarTroca(); break;
	case Prova::chamas: c.raioP = true; break;
	case Prova::puxao: c.esp2P = true; break;
	default: break;
	}
	prova = Prova::nada;
}
void Partida::conversar()
{
	while (vez < roteiro.size() && tFase >= roteiro[vez].quando) { quemFala = roteiro[vez++].quem; legenda.clear(); }
	if (!vez) return; Fala& f = roteiro[vez - 1]; if (f.disse || tFase < f.quando + f.voz) return; // primeiro ele entra, depois fala
	f.disse = true; legenda = f.c.texto; saida.falaExata(f.quem, f.c.evento.c_str());
}
/** um aperto pula a conversa inteira e vai direto ao anúncio */
void Partida::pularConversa() { saida.calar(); tFase = introFim - anuncio; vez = roteiro.size(); for (Fala& f : roteiro) f.disse = true; fecharEntradas(); }

CenaDeEntrada cenaDeEntrada(const Ficha& q)
{
	if (q.heroi) return { 1.55, 3.7 }; if (q.portoes) return { 1.45, 3.5 }; if (q.explode) return { 1.5, 3.6 }; if (q.chamas) return { 2.1, 4.0 }; if (q.metal) return { 4.0, 5.9 }; if (q.espada) return { 2.0, 4.2 }; return { 0.15, 2.0 };
}
double Partida::naEntrada(int lado, bool imagem) const
{
	if (fase != Fase::intro || anunciou) return -1;
	for (const Fala& f : roteiro) if (f.quem == lado) return tFase < f.quando ? -2 : std::fmax(0.0, tFase - f.quando + (imagem ? (entre - 1) * PASSO : 0));
	return -1;
}
/** quem ainda estava a caminho aparece no lugar; depois do anúncio todos já chegaram, e ninguém mais é movido */
void Partida::fecharEntradas() { if (fase != Fase::intro || anunciou) return; for (const Fala& f : roteiro) { l[f.quem]->pos = marca[f.quem]; l[f.quem]->vel = V(); } }
/** o caminho de cada um até o seu lugar: o Dedos desce do céu, o Raff cai, o Marcão chega num mortal, o Boris vem andando, o Mario já está lá, de braços cruzados, e o Roveda desce flutuando */
void Partida::encenar(double dt)
{
	if (fase != Fase::intro || anunciou) return;
	for (const Fala& f : roteiro)
	{
		Lutador& q = *l[f.quem]; const double T = tFase - f.quando; if (T < 0) continue; const auto passou = [&](double h) { return T >= h && T - dt < h; };
		const V &m = marca[f.quem], frente = q.dir; V onde = m, vel;
		const auto vemDeTras = [&](double longe) { V de = m; de.soma(frente, -longe); return livreAte(m + V(0, 1, 0), de + V(0, 1, 0), 0.5) < 1 ? 0.0 : longe; }; // com pedra ou parede atrás, ele já começa no lugar
		if (q.cfg.heroi) // devagar e reto, freando até encostar a ponta do pé
		{
			const double k = std::fmax(0.0, 1 - T / DEDOS_POUSA); onde.y += 4.6 * k * k; vel.y = -2 * 4.6 * k / DEDOS_POUSA; if (passou(0.03)) saida.tocar("vento"); if (passou(DEDOS_POUSA)) saida.tocar("pouso");
		}
		else if (q.cfg.explode) // um instante de chão vazio, e ele despenca
		{
			const double k = std::fmin(1.0, std::fmax(0.0, (T - RAFF_CAI) / (RAFF_BATE - RAFF_CAI))); onde.y += 16 * (1 - k * k); if (k < 1) vel.y = -2 * 16 * k / (RAFF_BATE - RAFF_CAI);
			if (passou(RAFF_CAI)) saida.tocar("dash"); if (passou(RAFF_BATE)) { saida.tocar("tremor"); tremor = std::fmax(tremor, 0.9); saida.efeito(Fx::Marca, m, {}, "#2a1a12", 2.8, 0); saida.efeito(Fx::Pedra, m, {}, "#a98d6c", 0.9, 10); }
		}
		else if (q.cfg.portoes)
		{
			const double k = std::fmin(1.0, std::fmax(0.0, (T - MARCAO_SALTA) / (MARCAO_POUSA - MARCAO_SALTA))), longe = vemDeTras(5.5); onde.soma(frente, -longe * (1 - k)); onde.y = pisoEm(onde) + 4 * 2.6 * k * (1 - k);
			if (k > 0 && k < 1) { vel = frente * (longe / (MARCAO_POUSA - MARCAO_SALTA)); vel.y = 4 * 2.6 * (1 - 2 * k) / (MARCAO_POUSA - MARCAO_SALTA); } if (passou(MARCAO_SALTA)) saida.tocar("vento");
		}
		else if (q.cfg.metal) // chega parado no ar, de braços abertos, com o ferro em volta, e desce sem olhar para o chão
		{
			const double k = 1 - std::fmin(1.0, std::fmax(0.0, (T - ROVEDA_DESCE) / (ROVEDA_POUSA - ROVEDA_DESCE))), s = k * k * k * (4 - 3 * k); onde.y += 3.3 * s; if (k > 0 && k < 1) vel.y = -3.3 * 12 * k * k * (1 - k) / (ROVEDA_POUSA - ROVEDA_DESCE); // sai sem pressa e os últimos palmos são quase parados
			if (passou(0.03)) { saida.tocar("metal_campo_sobe"); saida.tocar("metal_chama"); } if (passou(0.9)) saida.tocar("metal_range"); if (passou(ROVEDA_DESCE)) saida.tocar("vento"); if (passou(ROVEDA_POUSA)) { saida.tocar("metal_monta"); saida.efeito(Fx::PoRasteiro, m, {}, "#a98d6c", 3.2, 0.9); } if (passou(ROVEDA_LARGA)) { saida.tocar("metal_solta"); saida.tocar("metal_desaba"); } if (passou(ROVEDA_LARGA + 0.3)) { saida.tocar("metal_crava"); tremor = std::fmax(tremor, 0.25); }
		}
		else if (q.cfg.chamas) { if (passou(MARIO_SACA)) { saida.tocar("brasa_saca"); saida.tocar("brasa_vento"); } }
		else if (q.cfg.espada) // no passo, sem pressa nenhuma e sem frear aos pouquinhos: ele para de uma vez
		{
			const double u = std::fmin(1.0, T / BORIS_PARA), longe = vemDeTras(3.0); onde.soma(frente, -longe * std::pow(1 - u, 1.15)); onde.y = pisoEm(onde);
			if (u < 1 && longe > 0) { vel = frente * (longe * 1.15 / BORIS_PARA * std::pow(1 - u, 0.15)); q.passeia = true; } if (passou(3.3)) saida.tocar("clique"); // o polegar solta a espada da bainha
		}
		q.pos = onde; q.vel = vel;
	}
}

std::string quemComeca(const std::string& a, const std::string& b)
{
	static const std::map<std::string, std::string> PUXA = { { "dedos marcao", "dedos" }, { "boris dedos", "boris" }, { "boris marcao", "marcao" }, { "boris raff", "boris" }, { "dedos raff", "dedos" }, { "marcao raff", "marcao" }, { "dedos mario", "dedos" }, { "marcao mario", "marcao" }, { "boris mario", "mario" }, { "mario raff", "mario" }, { "dedos roveda", "roveda" }, { "marcao roveda", "marcao" }, { "boris roveda", "roveda" }, { "raff roveda", "roveda" }, { "mario roveda", "mario" } }; // o Raff nunca puxa conversa
	const auto p = PUXA.find(a < b ? a + " " + b : b + " " + a); return p == PUXA.end() ? a : p->second;
}
std::string maiusculas(std::string s)
{
	for (size_t i = 0; i < s.size(); i++) { unsigned char c = s[i]; if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32); else if (i && static_cast<unsigned char>(s[i - 1]) == 0xC3 && c >= 0xA0 && c <= 0xBE && c != 0xB7) s[i] = static_cast<char>(c - 32); }
	return s;
}
int letras(const std::string& s) { int n = 0; for (const char c : s) n += (c & 0xC0) != 0x80; return n; }
Conversa entradaDe(const Ficha& quem, const Ficha& rival, double sorte)
{
	static const struct { const char *quem, *rival, *evento, *texto; } L[] = {
		{ "dedos", "marcao", "entrada", "Última chance, Marcão. Vá para casa." },
		{ "dedos", "marcao", "entrada_1", "Tanto treino, Marcão. Pra isso?" },
		{ "dedos", "boris", "entrada_boris", "Eu sei que dói, Boris. Mas isso não trará ninguém de volta." },
		{ "dedos", "boris", "entrada_boris_1", "Essa raiva vai te matar antes de mim." },
		{ "dedos", "dedos", "entrada_dedos", "Se você sou eu, já sabe que não precisa." },
		{ "dedos", "dedos", "entrada_dedos_1", "Um de nós dois se esqueceu por que usa a capa." },
		{ "dedos", "raff", "entrada_raff", "Calma, Raff. Olhe pra mim. Respire." },
		{ "dedos", "raff", "entrada_raff_1", "Eu sei como é ter medo de sua própria força." },
		{ "dedos", "mario", "entrada_mario", "Eu respeito você, Mario Ayala. Por isso não vou pegar leve." },
		{ "dedos", "mario", "entrada_mario_1", "Guarda a espada, Mario. O sol me fortalece." },
		{ "marcao", "dedos", "entrada", "Hoje eu arranco essa capa e faço de pano de chão." },
		{ "marcao", "dedos", "entrada_1", "Você nasceu forte. Eu fiquei. Adivinha quem vai chorar?" },
		{ "marcao", "boris", "entrada_boris", "Olha o geniozinho do clã! Vou quebrar esse nariz empinado!" },
		{ "marcao", "boris", "entrada_boris_1", "Olho mágico? Eu tenho é perna!" },
		{ "marcao", "marcao", "entrada_marcao", "Marcão só tem um. Some daqui, imitação barata!" },
		{ "marcao", "marcao", "entrada_marcao_1", "Quantas flexões você faz? Eu faço uma a mais!" },
		{ "marcao", "raff", "entrada_raff", "Tamanho não é documento, Raff. Ajoelha!" },
		{ "marcao", "raff", "entrada_raff_1", "Músculo sem técnica é só carne!" },
		{ "marcao", "mario", "entrada_mario", "Belo topete, Mario. Vou apagar com um sopro!" },
		{ "marcao", "mario", "entrada_mario_1", "Dois animados no mesmo ringue? Um vai calar a boca!" },
		{ "raff", "dedos", "entrada_dedos", "Esse sorriso calmo... EU VOU ARRANCAR!" },
		{ "raff", "marcao", "entrada_marcao", "CALA A BOCA, MARCÃO!" },
		{ "raff", "boris", "entrada_boris", "Pode vir com a espada. EU QUEBRO ELA E VOCÊ!" },
		{ "raff", "mario", "entrada_mario", "Foguinho? EU APAGO NO SOCO!" },
		{ "raff", "raff", "entrada_raff", "SÓ VAI SOBRAR UM!" },
		{ "raff", "darkatos", "entrada", "Sombra? EU TE RASGO NO MEIO!" },
		{ "boris", "dedos", "entrada_dedos", "Um herói. Nenhum apareceu quando eu precisei." },
		{ "boris", "dedos", "entrada_dedos_1", "Você salva todo mundo. Quem vai salvar você?" },
		{ "boris", "marcao", "entrada_marcao", "Cala a boca, Marcão. A sua voz me irrita." },
		{ "boris", "marcao", "entrada_marcao_1", "Pode treinar mil anos. Estes olhos veem tudo." },
		{ "mario", "dedos", "entrada_dedos", "Que olhar firme! Mostre toda a sua força, Dedos!" },
		{ "mario", "marcao", "entrada_marcao", "Ria enquanto pode, Marcão. O meu fogo não ri!" },
		{ "mario", "boris", "entrada_boris", "Uma espada digna, Boris! Que as nossas lâminas conversem!" },
		{ "mario", "raff", "entrada_raff", "Quanta raiva, Raff! Venha, eu aguento o calor!" },
		{ "mario", "mario", "entrada_mario", "Magnífico! Dois corações, uma só chama!" },
		{ "mario", "darkatos", "entrada", "Toda sombra some quando a chama acende!" },
		{ "boris", "mario", "entrada_mario", "Esse sorriso, Mario. Eu vou apagar." },
		{ "boris", "mario", "entrada_mario_1", "O seu fogo ilumina. O meu consome." },
		{ "dedos", "roveda", "entrada_roveda", "Você podia proteger essa gente, Roveda. Ainda pode." },
		{ "dedos", "roveda", "entrada_roveda_1", "Dobre o aço que quiser. A mim você não dobra." },
		{ "marcao", "roveda", "entrada_roveda", "Olha o homem-ímã! Vem grudar na minha canela!" },
		{ "marcao", "roveda", "entrada_roveda_1", "Ferro? Eu quebro ferro no café da manhã!" },
		{ "raff", "roveda", "entrada_roveda", "JOGA O QUE QUISER! EU MASTIGO FERRO!" },
		{ "mario", "roveda", "entrada_roveda", "O ferro também se rende ao fogo, Roveda!" },
		{ "boris", "roveda", "entrada_roveda", "Cuidado com o que puxa. Esta lâmina corta o dono da mão." },
		{ "roveda", "dedos", "entrada_dedos", "Eles te chamam de herói, Dedos. Até o dia em que tiverem medo." },
		{ "roveda", "dedos", "entrada_dedos_1", "Homem de aço? Então você já me pertence." },
		{ "roveda", "marcao", "entrada_marcao", "Há ferro no seu sangue, Marcão. Pense nisso antes de gritar." },
		{ "roveda", "marcao", "entrada_marcao_1", "Fale menos. O chão debaixo de você também me obedece." },
		{ "roveda", "boris", "entrada_boris", "Você trouxe uma espada. Para mim. Que gentileza." },
		{ "roveda", "boris", "entrada_boris_1", "Eu conheço essa dor, Boris. Ela me fez maior." },
		{ "roveda", "raff", "entrada_raff", "Tanta força, e nenhuma ideia do que fazer com ela." },
		{ "roveda", "mario", "entrada_mario", "O seu fogo forja, Mario. E o que ele forja é meu." },
		{ "roveda", "roveda", "entrada_roveda", "Dois polos iguais. Um de nós vai ser repelido." },
		{ "roveda", "", "entrada", "Ajoelhe-se. O planeta inteiro já se ajoelhou." },
		{ "roveda", "", "entrada_1", "A terra debaixo dos seus pés é minha. Você só está pisando nela." },
		{ "boris", "", "entrada", "Não me olha assim. Eu já vi monstros piores no espelho." },
		{ "boris", "", "entrada_1", "Sai do meu caminho. Eu não aviso duas vezes." } }; // rival vazio: serve para qualquer um
	std::vector<Conversa> serve; for (const char* r : { rival.id.c_str(), "" }) // as próprias para este rival; sem nenhuma, as que servem para qualquer um
	{
		for (const auto& f : L) if (quem.id == f.quem && !std::strcmp(f.rival, r)) serve.push_back({ f.evento, f.texto });
		if (!serve.empty()) return serve[std::min(serve.size() - 1, static_cast<size_t>(sorte * serve.size()))];
	}
	return quem.frase.empty() ? Conversa() : Conversa{ "entrada", quem.frase };
}
Ficha chefao(const Ficha& p)
{
	Ficha c = p; c.obj = novoObj(); c.id = "darkatos"; c.nome = "Darkatos"; c.estilo = "A sombra no topo da torre"; c.altura *= 1.28; c.forca *= 1.08; c.forma *= 1.08;
	c.cor = c.corUI = c.corTema = c.corMenu = "#ff3a10"; c.corRaio = c.sombra = "#ff2a08"; c.frase = "Você subiu até aqui... só para cair."; return c;
}
Ficha vilaoDaTorre(const Dados& D, const std::string& eu)
{
	const Ficha& r = *D.ficha("raff"); if (eu == "raff") return chefao(r);
	Ficha c = r; c.obj = novoObj(); c.estilo = "O vilão no topo da torre"; c.altura *= 1.12; c.forca *= 1.08; c.forma *= 1.08; return c;
}
void Partida::projetil(Lutador* de, const V& pos, const V& vel, double bola, double dano)
{
	Projetil p; p.de = de; p.pos = p.antes = pos; p.vel = vel; p.bola = bola; p.dano = dano; p.fogo = de->cfg.fogo || de->cfg.chamas; p.negro = p.fogo && de->transformado() && !de->cfg.chamas; p.laser = de->cfg.olhos && !bola; p.larg = de->soberano() ? 1.9 : de->lendario() ? 1.5 : 1; p.esfera = de->cfg.esfera && bola; p.obj = novoObj(); projeteis.push_back(p);
}
Pedra* Partida::pedraEm(const V& p, double folga)
{
	for (Pedra& q : pedras)
	{
		if (!q.viva || p.y >= q.h) continue; const double d2 = (p.x - q.x) * (p.x - q.x) + (p.z - q.z) * (p.z - q.z), alcance = (q.forma ? q.forma->rmax : q.r) + folga; if (d2 >= alcance * alcance) continue;
		if (!q.forma) return &q;
		for (const double y : { 0.3, 0.9, 1.5 }) if (fundoNaPedra(q, p + V(0, y, 0)) > -folga) return &q; // vale a forma dela, com os buracos, na altura do corpo
	}
	return nullptr;
}
double Partida::fundoNaPedra(const Pedra& q, const V& p) const
{
	const V l(p.x - q.x, p.y, p.z - q.z); if (q.rocha) return q.rocha->campo(l); if (q.forma) return q.forma->campo(l); return std::fmin(q.r - hipo(l.x, l.z), q.h - p.y);
}
double Partida::livreAte(const V& de, const V& ate, double folga, bool arvores) const
{
	const V d = ate - de; const double l = d.tam(), h2 = std::fmax(1e-9, d.x * d.x + d.z * d.z); if (l < 1e-6) return 1; double livre = l;
	for (const Pedra& q : pedras)
	{
		if (!q.viva) continue; const double u = std::fmin(1.0, std::fmax(0.0, ((q.x - de.x) * d.x + (q.z - de.z) * d.z) / h2)); if (hipo(de.x + d.x * u - q.x, de.z + d.z * u - q.z) > (q.forma ? q.forma->rmax : q.r) + folga) continue;
		bool fora = false; for (double s = 0; s < livre; s += 0.12) // quem está encostado na pedra começa com menos folga
			if (fundoNaPedra(q, de + d * (s / l)) <= -std::fmin(folga, 0.1 + s * 0.5)) fora = true; else if (fora) { livre = s; break; }
	}
	if (praca && ((!a.vara.ativo && !b.vara.ativo && predioAberto(de, 0.5) >= 0) || muroNo(de, 0) > -0.3)) livre = std::fmin(livre, parede(de, d * (1 / l), livre, std::fmin(folga, 0.4))); // quem está atravessando um prédio não tem parede em volta
	if (praca) for (size_t i = 0; i < predios.size(); i++) if (predios[i].caiu) { for (double s = 1; s < livre; s += 0.6) { const V p = de + d * (s / l); if (p.y < monteEm(p.x, p.z)) { livre = s; break; } } break; } // o entulho
	if (arvores) livre = ateTronco(de, d * (1 / l), livre, std::fmin(folga, 0.3));
	return livre / l;
}
double Partida::pisoEm(const V& p) const
{
	double piso = terraEm(p.x, p.z); if (praca) if (const double m = monteEm(p.x, p.z); m > 0) piso = std::fmax(m, piso); if (praca) piso = std::fmax(piso, std::fmax(pisoDoPredio(p), telhadoEm(p))); // as lajes que ainda estão em pé e os telhados
	for (const Pedra& q : pedras)
	{
		if (!q.viva || !q.forma || hipo(p.x - q.x, p.z - q.z) > q.forma->rmax + 0.3) continue;
		auto f = [&](double x, double y, double z) { return fundoNaPedra(q, V(p.x + x, y, p.z + z)); };
		double cima = std::fmin(p.y + 0.7, q.h + 2.5); if (cima <= piso || f(0, cima, 0) > 0) continue; // por dentro da parede
		double baixo = cima; while (baixo > piso && f(0, baixo, 0) <= 0) { cima = baixo; baixo -= 0.25; } if (baixo <= piso) continue;
		for (int i = 0; i < 6; i++) { const double m = (cima + baixo) / 2; (f(0, m, 0) > 0 ? baixo : cima) = m; }
		const double e = 0.3, sobe = f(0, cima - e, 0) - f(0, cima + e, 0), lado = hipo(f(-e, cima, 0) - f(e, cima, 0), f(0, cima, -e) - f(0, cima, e)); if (sobe > lado * 0.35) piso = cima; // ladeira íngreme demais não segura o pé
	}
	return piso;
}
Pedra* Partida::pedraNoTiro(const V& p) { for (Pedra& q : pedras) if (q.viva && hipo(p.x - q.x, p.z - q.z) < q.r * 1.7 + 0.5 && fundoNaPedra(q, p) > 0) return &q; return nullptr; }
void Partida::ferir(Pedra& q, const V& a_, const V& b_, double raio, double calor, double forca, const V& impulso, const std::string& cor)
{
	if (!q.viva) return; if (!q.forma) { quebrar(q); saida.quebra("laje", 0.7, V(q.x, 1, q.z)); return; }
	if (!q.rocha) q.rocha = std::make_shared<Rocha>(*q.forma);
	const V pe(q.x, 0, q.z); const double saiu = q.rocha->cavar(a_ - pe, b_ - pe, raio, calor); if (saiu < 0.01) return; q.rocha->cor = cor;
	// a boca do golpe: o ponto da linha onde a pedra começa
	V boca = a_; for (int i = 0; i <= 40; i++) { boca = a_ + (b_ - a_) * (i / 40.0); if (q.forma->campo(boca - pe) > -0.3) break; }
	const double g = std::fmin(1.0, std::cbrt(saiu) / 2.5); V volta = impulso; volta.normaliza(); saida.lascas(boca, 2 + static_cast<int>(16 * g), 0.25 + raio * 0.5, 4 + 7 * g);
	for (int i = 0, n = 1 + static_cast<int>(4 * g); i < n; i++) saida.poeira(boca, V(ale() * 2 - 1, ale() * 1.2, ale() * 2 - 1) * (1 + 2 * g) - volta * (1.5 + 2 * g), i % 2 ? "#a98663" : "#8d6b4d", 0.5 + raio * (0.6 + 0.6 * ale()), 0.8 + 0.8 * g, 1.6, 0.6);
	tremor = std::fmax(tremor, 0.12 + 0.35 * g); derrubar(q, q.rocha->romper(0.55 + 0.17 * forca), impulso, boca);
	if (q.rocha->volume() < 1.2) { q.viva = false; derrubar(q, q.rocha->despedacar(-0.5, 2), impulso, boca); } // só sobrou um toco
}
/** o que se soltou vai para a imagem; a pedra fica com a altura que sobrou */
void Partida::derrubar(Pedra& q, std::vector<CacoPedra>&& cacos, const V& impulso, const V& onde)
{
	if (cacos.empty()) return; double total = 0; const V pe(q.x, 0, q.z);
	double maior = 0, tudo = 0; for (const CacoPedra& c : cacos) { maior = std::fmax(maior, c.volume); tudo += c.volume; }
	for (CacoPedra& c : cacos)
	{
		total += c.volume; V fora = c.meio + pe - onde; fora.normaliza(); const double leve = 1 / (1 + std::cbrt(c.volume) * 0.45); // o pequeno voa, o grande só tomba
		const bool torre = q.forma && q.forma->inteira && c.volume > 5 && c.volume == maior && maior > tudo * 0.6; Queda k; k.pe = pe; k.de = q.rocha; k.cor = q.rocha->cor; k.vel = (impulso + fora * (impulso.tam() * 0.5 + 1.5)) * leve; k.vel.y += (1 + ale() * 2) * leve; if (torre) { k.tomba = V(onde.x - q.x, 0, onde.z - q.z); if (k.tomba.tam2() < 0.02) k.tomba = V(impulso.x, 0, impulso.z); if (k.tomba.tam2() < 0.02) k.tomba = V(1, 0, 0); k.tomba.normaliza(); k.vel = k.tomba * 0.3; } k.caco = std::make_shared<CacoPedra>(std::move(c)); if (quedas.size() < 64) quedas.push_back(std::move(k));
	}
	q.h = std::fmin(q.h, q.rocha->altura()); if (total < 2) return;
	const double g = std::fmin(1.0, std::cbrt(total) / 6); saida.quebra(g > 0.45 ? "laje" : "parede", 0.4 + 0.6 * g, onde); tremor = std::fmax(tremor, 0.35 + 0.5 * g); const V meio(q.x, q.h, q.z); saida.lascas(meio, 8 + static_cast<int>(16 * g), q.r * 0.7, 5);
	for (int i = 0; i < 8; i++) { const double an = i * 0.785; saida.poeira(meio + V(std::cos(an), 0, std::sin(an)) * (q.r * 0.8), V(std::cos(an) * 2.5, ale() * 1.5 - 0.5, std::sin(an) * 2.5), i % 2 ? "#a98663" : "#8d6b4d", q.r * (0.5 + 0.4 * ale()), 1.4 + ale(), 1.4, 0.7); }
}
void Partida::varar(Pedra& q, const V& p, const V& dir, double raio, double vel)
{
	V d(dir.x, dir.y * 0.4, dir.z); d.normaliza(); const V m = p + V(0, 0.9, 0); ferir(q, m, m + d * ((q.forma ? q.forma->rmax : q.r) * 2 + 1), raio, 0, 0.8, d * (vel * 0.35), "#ffffff");
}
bool Partida::esmagar(Lutador& o, const V& onde, const V& vel, double volume)
{
	// quem acabou de atravessar a pedra já pagou por ela; e um desabamento machuca uma vez, não uma por pedaço
	if (fase != Fase::luta || cena || t - o.tVarou < 0.8 || t - o.tEsmagado < 0.6) return false;
	const V rel = vel - o.vel; if (rel.tam() < 4 || rel.ponto(o.meio() - onde) <= 0) return false;
	const double peso = std::cbrt(volume); const bool grande = volume > 4; Pancada h; h.dano = std::fmin(R.cacoMax, R.cacoDano * peso * rel.tam()); if (h.dano < 4) return false;
	h.dir = V(o.pos.x - onde.x, 0, o.pos.z - onde.z); if (h.dir.tam2() < 0.01) h.dir = -o.dir; h.dir.normaliza(); h.tipo = Tipo::forte; h.de = o.alvo; h.conta = false; // vale como golpe do rival, sem entrar no combo
	if (grande) { h.lanca = 16 + std::fmin(8.0, peso * 2); h.altura = -1; } // o bloco grande joga para o chão
	const Deu r = o.receber(h); if (r == Deu::nada) return false; o.tEsmagado = t; if (r == Deu::desviou) return false;
	saida.lascas(o.meio(), grande ? 14 : 6, 0.3 + peso * 0.15, 6); saida.poeira(o.meio(), V(0, 0.8, 0), "#a98663", 0.8 + peso * 0.4, 1.2, 1.6, 0.6); if (grande) { saida.quebra("bloco", 1, onde); saida.tocar("punho_forte"); tremor = std::fmax(tremor, 0.6); } return true;
}
void Partida::quebrar(Pedra& p)
{
	const double h = p.h; if (p.forma && p.viva) { if (!p.rocha) p.rocha = std::make_shared<Rocha>(*p.forma); derrubar(p, p.rocha->despedacar(0, 8), V(), V(p.x, 0, p.z)); }
	p.viva = false; tremor = std::fmax(tremor, 0.6); saida.efeito(Fx::Quebrar, { p.x, h * 0.5, p.z }, {}, "#a98663", p.r, h);
}
void Partida::dentro(V& p, double r) const
{
	if (praca && !cena && predioAberto(p, 0.75) >= 0) return; // lá dentro quem segura são as peças (Lutador::limitesNoPredio)
	paraRua(p, r);
}
void Partida::paraRua(V& p, double r) const
{
	if (r <= 0) r = R.raioArena; if (praca && lava.ativo) r = std::fmin(r, 80); /* o chão do planeta destruído é o mesmo da ilha */ if (praca && cena) r = std::fmin(r, 46); // as cenas de ultimate ficam no meio da praça, longe dos prédios
	const double h = hipo(p.x, p.z); if (h > r) { p.x *= r / h; p.z *= r / h; }
	if (praca) for (int i = 0; i < 4; i++) { const double f = 0.6 - muroNo(p); if (f <= 0) break; p.soma(muroSai(p), f + 0.01); } // para fora do prédio, pelo caminho mais curto
	if (praca && (hipo(p.x, p.z) > r + 0.01 || muroNo(p) < 0.4)) // esse caminho saiu da arena ou não chegou à rua: o ponto livre mais perto, do lado de dentro
		for (double d = 0.5; d < 80; d += 0.5) for (int i = 0; i < 24; i++) { const double g = i * 0.2617994, x = p.x + std::cos(g) * d, z = p.z + std::sin(g) * d; if (hipo(x, z) <= r && muroNo(V(x, p.y, z)) >= 0.6) { p.x = x; p.z = z; return; } }
}
// um combo da lista terminou: mostra o nome
void Partida::combo(Lutador* q, const std::string& n) { if (n.empty()) return; saida.aviso(q->lado, maiusculas(n) + "!"); q->ki = std::fmin(R.ki, q->ki + 3); }

void Partida::nocaute(Lutador* quem, Lutador* de)
{
	if (fase != Fase::luta) return;
	if (temParceiro(quem->lado)) // caiu um só: a luta segue com o parceiro
	{
		if (caiu[quem->lado] > 0) return; caiu[quem->lado] = 1e-3; saida.letreiro("Caiu!", 1.2); saida.narrador("ko"); if (!cena) saida.fala(quem->lado, "dano_forte"); saida.tocar("explosao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0); return;
	}
	fase = Fase::ko; tFase = 0; vencedor = de; lento = 0.22; de->pararRaio(); if (de->estado == Est::raio || de->estado == Est::laser) de->muda(Est::livre);
	ganhou(de); saida.letreiro("K.O.", 2.2); saida.narrador("ko"); if (!cena) saida.fala(quem->lado, acabou ? "derrota" : "dano_forte"); saida.tocar("explosao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.8, 0); // depois de um Ultimate ninguém fala
}
// acabou o tempo: ganha quem tem mais vida; com vidas iguais ninguém pontua e o round se repete
void Partida::esgotou()
{
	const auto soma = [this](int i) { return std::floor(l[i]->vida + (temParceiro(i) ? reserva[i].vida : 0) + 0.5); }; const double d = soma(0) - soma(1); projeteis.clear(); fase = Fase::ko; tFase = 0; lento = 1; acabou = false; empate = d == 0; vencedor = &a;
	for (Lutador* x : l) { x->pararRaio(); x->sopro.reset(); x->muda(Est::livre); }
	if (d) ganhou(d > 0 ? &a : &b);
	saida.letreiro("Tempo!", 1.6); saida.narrador("tempo"); saida.tocar("gongo");
}


/* ---- luta de duplas ---- */
bool Partida::podeRevezar(int i) const
{
	const Lutador &q = *l[i], &o = *q.alvo; if (!temParceiro(i) || fase != Fase::luta || cena || choque.ativo || troca.ativo || cdReveza[i] > 0 || caiu[i] > 0 || q.derrotado() || q.vara.ativo) return false;
	for (const Est x : { Est::especial, Est::transformando, Est::volta, Est::cine }) if (o.estado == x) return false; // trocar não serve para fugir do especial
	for (const Est x : { Est::livre, Est::ataque, Est::defesa, Est::ki }) if (q.estado == x) return true;
	return false;
}
void Partida::revezar(int i, bool emenda)
{
	Lutador& q = *l[i]; Reserva& r = reserva[i]; const Ficha* const entra = r.quem; const Ficha* const sai = D.ficha(ficha[i].id); const Reserva vem = r; const bool morto = q.derrotado();
	saida.calarUm(i); saida.efeito(Fx::Sumico, q.pos, {}, q.cfg.cor, 1, 0); if (!morto) saida.tocar("sumir");
	r = { sai, std::fmax(0.0, q.vida), std::fmin(sai->vida, q.vida + sai->vida * REVEZA_VOLTA), q.ki, q.hab, q.usouEsp, q.oitavo }; if (r.teto < r.vida) r.teto = r.vida; if (morto) r.vida = r.teto = 0;
	V p = q.pos; const V d = q.dir; const auto stats = q.stats; ficha[i] = *entra; trocas[i]++;
	dentro(p); paraRua(p); q.reset(p); q.piso = pisoEm(q.pos); q.pos.y = std::fmax(q.piso, q.pos.y); q.dir = d; q.stats = stats;
	q.vida = q.vidaFantasma = vem.vida; q.ki = vem.ki; q.hab = vem.hab; q.usouEsp = vem.usouEsp; q.oitavo = vem.oitavo;
	q.alvo->perseg = 0; cdReveza[i] = REVEZA_ESPERA; caiu[i] = 0; if (ia[i]) ia[i].reset(new Rival(*D.nivel(op.nivel), q.cfg.jeito, *this));
	const std::string diz = maiusculas(q.cfg.nome) + "!";
	if (emenda) q.entrarBatendo(diz.c_str());
	else { q.invul = morto ? 1.0 : 0.4; saida.efeito(Fx::Sumico, q.pos, {}, q.cfg.cor, 1, 0); saida.efeito(Fx::Onda, q.meio(), {}, q.cfg.corRaio, 3, 0.35); saida.tocar("dash"); saida.aviso(i, diz); if (morto) { saida.fala(i, "provocacao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.35, 0); } }
	q.guardar();
}
/** o computador troca quando está mal e o parceiro está melhor, e às vezes para emendar o combo */
bool Partida::iaReveza(int i)
{
	const Lutador &q = *l[i], &o = *q.alvo; const Nivel& n = *D.nivel(op.nivel); if (n.parado) return false;
	const double eu = q.vida / q.cfg.vida, ele = reserva[i].vida / reserva[i].quem->vida, s = aleIA(); const bool bate = o.agressor == &q && (o.estado == Est::atingido || o.estado == Est::arremessado);
	if (bate) return !n.mole && s < 0.22; return s < (eu < 0.3 && ele > eu + 0.12 ? 0.5 : eu < 0.6 && ele > eu + 0.35 ? 0.2 : 0.0);
}
void Partida::passoDupla(double dt, Comandos* cmd)
{
	if (cena) return;
	if (fase == Fase::ko && vencedor && vencedor->derrotado() && temParceiro(vencedor->lado)) { revezar(vencedor->lado, false); return; } // os dois caíram quase juntos: quem comemora é o parceiro
	if (fase != Fase::luta) return;
	for (int i = 0; i < 2; i++)
	{
		Lutador& q = *l[i]; Reserva& r = reserva[i]; cdReveza[i] = std::fmax(0.0, cdReveza[i] - dt);
		if (r.vida > 0) { r.vida = std::fmin(r.teto, r.vida + REVEZA_CURA * dt); r.ki = std::fmin(R.ki, r.ki + (R.kiNatural + 3) * dt); r.hab = std::fmin(R.habMax, r.hab + dt / R.habTempo); }
		if (q.derrotado())
		{
			const bool pede = cmd[i].revezaP || cmd[i].socoP, chao = q.estado == Est::caido; cmd[i] = Comandos(); if (caiu[i] <= 0) continue;
			caiu[i] += dt; if ((chao && caiu[i] > (pede ? 0.7 : REVEZA_CAIU)) || caiu[i] > 3.5) revezar(i, false); // um aperto apressa; se o corpo não chega ao chão, o parceiro vem assim mesmo
			continue;
		}
		bool quer = cmd[i].revezaP; if (ia[i] && (tPensa[i] -= dt) <= 0) { tPensa[i] = 0.7; quer = podeRevezar(i) && iaReveza(i); }
		if (!quer) continue; if (!podeRevezar(i)) { if (!ia[i] && temParceiro(i)) { q.negou = 0.4; saida.tocar("falhou"); } continue; }
		const Lutador& o = *q.alvo; revezar(i, o.agressor == &q && !o.derrotado() && (o.estado == Est::atingido || o.estado == Est::arremessado) && q.dist < 40); cmd[i] = Comandos();
	}
}

Partida::~Partida() = default;
bool Partida::mudo(int q) const
{
	if (cena) return &cena->v == l[q] && !cena->vitimaFala;
	const auto solta = [](const Lutador& x) { return x.estado == Est::especial || x.estado == Est::transformando; };
	return fase == Fase::luta && solta(*l[q]->alvo) && !solta(*l[q]);
}
void Partida::iniciarCena(Lutador* x, Lutador* v) { projeteis.clear(); cena = std::make_unique<Cena>(*this, *x, *v); if (cena->acabou) cena.reset(); }

// dois raios ao mesmo tempo viram disputa de força
void Partida::iniciarChoque()
{
	choque = {}; choque.ativo = true; choque.longe = (a.pos - b.pos).tam(); bool mao = false; for (Lutador* q : l) if (q->raio) q->raio->choque = true; else if (q->golpeT) { q->golpeT->choque = mao = true; q->golpeT->fase = 1; q->vel *= 0.1; }
	const int quem = a.vida <= b.vida ? 0 : 1; for (int q : { quem, 1 - quem }) saida.fala(q, "choque"); // um só: quem está pior fala, e o outro só se ele não tiver voz
	saida.tocar("raio"); if (mao) saida.tocar("chidori"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0);
}
bool Partida::segurarNaMao(Lutador& q)
{
	Lutador& o = *q.alvo; if (choque.ativo || fase != Fase::luta || o.estado != Est::chidori || !o.golpeT || o.golpeT->fase > 1 || (o.golpeT->fase == 0 && o.t < 0.35) || q.dist < 3) return false; // com a mão já carregada ele segura mesmo parado
	iniciarChoque(); return true;
}
void Partida::disputa(double dt, const Comandos& ca, const Comandos& cb)
{
	auto fogo = [](const Lutador& q) { return q.raio && q.raio->fogo; };
	if (!choque.ativo) { if (fogo(a) && fogo(b) ? a.dist < 3 : !(a.correndoChidori() && b.correndoChidori() && (a.pos - b.pos).tam() < 5)) return; iniciarChoque(); }
	const double antes = choque.t; choque.t += dt; auto forca = [&](const Lutador& q, const Comandos& k)
	{
		const double n = k.forca ? k.forca * dt * (0.7 + ale() * 0.6) : k.socoP || k.chuteP || k.raioP || k.kiP || k.esp2P ? 1 : 0; double& j = choque.junta[q.lado]; // o computador aperta em pedaços: junta até dar um aperto inteiro
		for (j += n; j >= 1; j--) choque.apertos[q.lado]++; return n * 0.03 * q.cfg.energia * (q.transformado() ? R.transChoque : 1);
	};
	const double fa = forca(a, ca), fb = forca(b, cb); choque.pos += fa - fb; const bool ma = !a.raio, mb = !b.raio; // ma e mb: quem segura com a mão
	V &p = choque.p, pa = ma ? a.corpo->mao(false) : a.raio->orig, pb = mb ? b.corpo->mao(false) : b.raio->orig; const double d = std::fmax(1.0, (pa - pb).tam());
	p = ma && !mb ? pa : mb && !ma ? pb : pa; if (ma == mb) p.rumo(pb, ma ? 0.5 : choque.pos);
	if (!ma) { a.raio->comp = mb ? d : d * choque.pos; a.raio->t = 0.2; } if (!mb) { b.raio->comp = ma ? d : d * (1 - choque.pos); b.raio->t = 0.2; }
	if ((ma || mb) && std::floor(antes / 2.6) != std::floor(choque.t / 2.6)) saida.tocar("chidori"); // o chiado segue enquanto a disputa durar
	const bool na = a.raio && a.raio->negro, nb = b.raio && b.raio->negro; // com o fogo negro no encontro, só respinga o raio do outro, e pouco
	if (ale() < 0.5) { const bool deA = ale() < 0.5; if (!na && !nb) saida.efeito(Fx::Impacto, p, {}, deA ? a.cfg.corRaio : b.cfg.corRaio, 0.7, 0); else if (deA && na != nb) saida.efeito(Fx::Impacto, p, {}, na ? b.cfg.corRaio : a.cfg.corRaio, 0.3, 0); }
	if (choque.pos > 1 - CHOQUE_LIMITE || choque.pos < CHOQUE_LIMITE || choque.t > CHOQUE_TEMPO)
	{
		Lutador &g = choque.pos >= 0.5 ? a : b, &q = *g.alvo; choque.ativo = false; q.pararRaio(); if (q.golpeT) q.golpeT->choque = false;
		if (g.raio) { g.raio->choque = false; g.raio->t = 0.1; } else { g.golpeT->choque = false; g.golpeT->anda = 0; saida.tocar("dash"); } // o Chidori rasga o raio e termina a corrida
		q.atordoado = 1; q.muda(Est::atingido); q.nReacao++;
		const V onde = p; saida.efeito(Fx::Quadro, onde, {}, "#ffffff", 1, 0); saida.efeito(Fx::Explosao, onde, {}, g.cfg.corRaio, 4, 0); saida.tocar("explosao"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.5, 0);
	}
}

/* ---- choque de socos ---- */
bool Partida::podeTrocar() const
{
	if (!op.troca || jaTrocou || troca.ativo || choque.ativo || descansoTroca > 0 || fase != Fase::luta || (a.pos - b.pos).tam() > 2.7) return false;
	for (const Lutador* q : l) if (q->estado != Est::ataque || q->acertou || q->derrotado() || q->comboTomado > 0) return false;
	return true;
}
void Partida::iniciarTroca()
{
	troca = {}; troca.ativo = true; projeteis.clear(); a.ferros.clear(); b.ferros.clear(); troca.centro = (a.pos + b.pos) * 0.5; troca.eixo = b.pos - a.pos; troca.eixo.y = 0;
	if (troca.eixo.tam() < 0.1) troca.eixo = V(a.dir.x, 0, a.dir.z); if (troca.eixo.tam() < 0.1) troca.eixo = V(0, 0, -1); troca.eixo.normaliza(); dentro(troca.centro, R.raioArena - 2);
	for (Lutador* q : l) { q->pararRaio(); q->palma.reset(); q->comboTomado = 0; q->tCombo = q->brilhoHit = q->passo = q->dragao = 0; }
	troca.base = std::fmax(troca.centro.y, pisoEm(troca.centro)); for (Lutador* q : l) { q->golpe = nullptr; q->muda(Est::livre); } porNaTroca(3.2); saida.tocar("contra"); saida.tocar("dash"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.35, 0);
	for (Lutador* q : l) saida.efeito(Fx::Romper, q->pos + V(0, 1, 0), q->pos + V(0, 1, 0) + q->dir, q->cfg.cor, 1, 0);
	int G[GOLPES_TROCA]; for (int i = 0; i < GOLPES_TROCA; i++) G[i] = i; auto sorte = [this](int n) { return std::min(n - 1, static_cast<int>(ale() * n)); }; for (int i = GOLPES_TROCA - 1; i > 0; i--) std::swap(G[i], G[sorte(i + 1)]); // nenhum golpe se repete no mesmo choque
	for (int n = 0, ultimo = -1; n < LANCES; n++) { Lance& q = troca.lances[n]; q.golpe[0] = G[n % GOLPES_TROCA]; q.golpe[1] = G[(GOLPES_TROCA - 1 - n + GOLPES_TROCA) % GOLPES_TROCA]; q.botao = ultimo < 0 ? sorte(4) : (ultimo + 1 + sorte(3)) % 4; ultimo = q.botao; }
}
const Partida::GolpeTroca Partida::GOLPE_TROCA[GOLPES_TROCA] = { { 0.66, 1.55, false }, { 0.62, 1.55, false }, { 0.58, 1.1, true }, { 0.52, 1.5, false }, { 0.76, 1.6, false }, { 0.5, 1.1, true }, { 0.5, 1.55, false }, { 0.9, 1.15, true }, { 0.46, 1.55, false }, { 0.56, 1.65, false } }; // direto, gancho, corpo, uppercut, chute alto, joelhada, cotovelada, chute de lado, cabeçada, marreta
int Partida::murros(int n, double (&quando)[6])
{
	int k = 0; const double de = n ? LANCE_HORA[n - 1] + LANCE_BATE + 0.42 : 0.16, ate = LANCE_HORA[n] - (n == LANCES - 1 ? 0.62 : 0.36); for (double x = de; x <= ate && k < 6; x += 0.125) quando[k++] = x; return k;
}
/** um de frente para o outro; longe: do meio até cada um, em metros. 0,66 é a distância do soco */
void Partida::porNaTroca(double longe)
{
	V& c = troca.centro; c.y = std::fmax(c.y, std::fmax(pisoEm(c - troca.eixo * 0.66), pisoEm(c + troca.eixo * 0.66)));
	for (int i = 0; i < 2; i++) { Lutador& q = *l[i]; q.dir = troca.eixo * (i ? -1.0 : 1.0); q.pos = c - q.dir * longe; q.vel = q.mexe = V(); q.d3 = q.dir; q.dist = longe * 2; q.temDist = true; q.piso = pisoEm(q.pos); q.pos.y = std::fmax(q.pos.y, q.piso); q.dashing = false; }
}
void Partida::passoTroca(double dt, const Comandos* cmd)
{
	auto& T = troca; const double antes = T.t; T.t += dt; const V meio = T.centro + V(0, 1.2, 0);
	for (Lutador* q : l) { if (!q->ferros.empty()) q->levarFerros(dt); q->t += dt; q->aura = 1; q->vidaFantasma += (q->vida - q->vidaFantasma) * (1 - expo(-4 * dt)); }
	if (T.etapa == 0)
	{
		if (T.t < TROCA_ARRANCA) { const double u = T.t / TROCA_ARRANCA; porNaTroca(3.2 + (0.66 - 3.2) * u * u); for (Lutador* q : l) { q->dashing = true; q->vel = q->dir * 24.0; } return; }
		if (antes < TROCA_ARRANCA) // os punhos se encontram, e a tela se divide nos dois rostos
		{
			porNaTroca(0.66); for (int i = 0; i < 2; i++) l[i]->trocar(i); saida.tocar("explosao"); saida.tocar("punho_forte"); saida.efeito(Fx::Onda, meio, {}, "#ffffff", 7, 0.4); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0); tremor = std::fmax(tremor, 0.9); saida.fala(ale() < 0.5 ? 0 : 1, "forte");
		}
		if (T.t >= TROCA_ROSTOS) { T.etapa = 1; T.t = 0; for (Lutador* q : l) { q->golpe = nullptr; q->muda(Est::livre); } saida.tocar("dash"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.35, 0); }
		return;
	}
	if (T.etapa == 2)
	{
		if (T.t < TROCA_FINAL) return; if (T.vence < 0) { fimDaTroca(-1); return; }
		T.etapa = 3; T.t = 0; T.longe = 0.95; saida.tocar("dash"); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.35, 0); return;
	}
	if (T.etapa == 3) { passoRemate(antes); return; }

	// sobem girando devagar; nos murros o giro acelera
	const double sobe = std::fmin(1.0, T.t / 2.2); double q6[6]; bool rapido = false; for (int n = 0; n < LANCES; n++) if (const int k = murros(n, q6)) rapido = rapido || (T.t > q6[0] - 0.1 && T.t < q6[k - 1] + 0.1);
	const double g = (rapido ? 1.6 : 0.3) * dt, c = std::cos(g), s = std::sin(g); T.eixo = V(T.eixo.x * c - T.eixo.z * s, 0, T.eixo.x * s + T.eixo.z * c); T.eixo.normaliza(); T.centro.y = T.base + 1.2 + 3.2 * sobe * sobe * (3 - 2 * sobe);
	passoLances(dt, cmd); for (Lutador* q : l) q->aura = 0.12;

	// a distância: perto na hora da pancada, na medida de cada golpe; quem leva é jogado para trás; e os dois se afastam para armar o último
	double quer = 0.74, k = 9; for (int n = 0; n < LANCES; n++)
	{
		const Lance& x = T.lances[n]; const double j = T.t - LANCE_HORA[n]; const bool fim = n == LANCES - 1; if (j < (fim ? -0.6 : -0.36) || j > 0.62) continue;
		if (j < 0.12) quer = fim ? 1.15 : 0.92; else if (j < LANCE_BATE + 0.1 || (fim && x.vence != -2)) { quer = fim ? (x.vence >= 0 ? 0.62 : 0.86) : x.vence >= 0 ? GOLPE_TROCA[x.golpe[x.vence]].longe : 0.78; k = 34; } else if (x.vence >= 0) quer = 1.02;
	}
	if (T.longe <= 0) T.longe = 0.74; T.longe += (quer - T.longe) * (1 - expo(-k * dt)); porNaTroca(T.longe);
	for (Lutador* q : l) q->pos.y += 0.85 * sobe * std::fmax(0.0, q->alvo->cfg.altura - q->cfg.altura); // no ar, o mais baixo fica um pouco acima: os rostos na mesma altura, para o soco não passar por cima

	for (int n = 0; n < LANCES; n++)
	{
		auto passou = [&](double x) { return antes < x && T.t >= x; }; auto em = [&](double longe, double alto) { return T.centro + T.eixo * longe + V(0, alto, 0); };
		const int m = murros(n, q6); for (int i = 0; i < m; i++) if (passou(q6[i])) { saida.efeito(Fx::Impacto, em((ale() - 0.5) * 0.12, 1.35 + (i % 3 - 1) * 0.16), {}, i % 2 ? a.cfg.corRaio : b.cfg.corRaio, 0.07, 0); saida.tocar(i % 3 ? "punho" : "chute"); tremor = std::fmax(tremor, 0.2); if (i % 3 == 0) saida.efeito(Fx::Onda, em(0, 1.35), {}, "#ffffff", 2.4, 0.2); }
		if (!passou(LANCE_HORA[n] + LANCE_BATE)) continue;
		const Lance& x = T.lances[n]; const bool fim = n == LANCES - 1;
		if (x.vence >= 0) // alguém encaixou: a pancada pega, e no último lance ela para o tempo
		{
			const Lutador& q = *l[x.vence]; const GolpeTroca& G = GOLPE_TROCA[fim ? 0 : x.golpe[x.vence]]; const double lado = x.vence ? -1 : 1; const V p = em(lado * (T.longe - 0.18), G.alto); const bool cheio = x.nota[x.vence] == 2;
			saida.efeito(Fx::Impacto, p, {}, q.cfg.corRaio, fim ? 0.1 : cheio ? 0.15 : 0.11, 0); saida.efeito(Fx::Onda, p, {}, "#ffffff", fim ? 7 : cheio ? 3.6 : 2.4, fim ? 0.4 : 0.26); saida.tocar("punho_forte"); if (fim) { saida.tocar("explosao"); saida.efeito(Fx::Quadro, p, {}, "#ffffff", 1, 0); }
			tremor = std::fmax(tremor, fim ? 1.0 : cheio ? 0.65 : 0.45); congelar(fim ? 0.16 : cheio ? 0.1 : 0.07); if (n % 2 == 0 || fim) saida.fala(1 - x.vence, "dano");
		}
		else if (x.nota[0] > 0 || fim) { saida.efeito(Fx::Impacto, em(0, 1.45), {}, "#ffffff", 0.16, 0); saida.efeito(Fx::Onda, em(0, 1.45), {}, "#ffffff", fim ? 7 : 4, 0.3); saida.tocar("punho_forte"); saida.tocar("defesa"); tremor = std::fmax(tremor, 0.6); congelar(0.08); } // os dois acertaram: os golpes se chocam
		else saida.tocar("vento"); // os dois erraram: ninguém pega ninguém
	}
	if (T.t < TROCA_TEMPO) return;
	T.vence = std::fabs(T.pos - 0.5) < 0.004 ? -1 : T.pos > 0.5 ? 0 : 1; T.etapa = 2; T.t = 0;
	saida.efeito(Fx::Onda, meio, {}, "#ffffff", 9, 0.45); saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.9, 0); saida.tocar("explosao"); tremor = std::fmax(tremor, 0.9); if (T.vence >= 0) saida.fala(T.vence, "forte");
}
/** lê os apertos e dá a nota de cada lance */
void Partida::passoLances(double dt, const Comandos* cmd)
{
	auto& T = troca; const double f = treino ? op.forcaChoque : D.nivel(op.nivel)->choque;
	for (int i = 0; i < 2; i++)
	{
		int n = 0; while (n < LANCES && T.lances[n].nota[i] >= 0) n++; if (n == LANCES) continue;
		Lance& x = T.lances[n]; const double j = T.t - LANCE_HORA[n]; auto nota = [&](int v) { x.nota[i] = v; x.foi[i] = T.t; if (!op.demo && (i == 0 || op.dois)) saida.tocar(v == 2 ? "pronto" : v ? "clique" : "falhou"); };
		if (!op.demo && (i == 0 || op.dois))
		{
			const Comandos& k = cmd[i]; const bool b[4] = { k.socoP || k.esp2P, k.chuteP || k.ultP, k.kiP || k.raioP, k.dashP || k.dragaoP || k.burstP }; int q = 0; for (bool v : b) q += v;
			if (j > LANCE_BOM) nota(0); else if (q && j >= -LANCE_CEDO) nota(q > 1 || !b[x.botao] || j < -LANCE_BOM ? 0 : std::fabs(j) <= LANCE_OTIMO ? 2 : 1);
		}
		else if (j >= 0) { const double s = ale(), erra = std::fmax(0.05, std::fmin(0.6, 0.62 - 0.06 * f)), otimo = std::fmax(0.05, std::fmin(0.6, 0.06 * f - 0.04)); nota(s < erra ? 0 : s > 1 - otimo ? 2 : 1); } // o computador: no fácil erra metade, no difícil quase nada
	}
	for (int n = 0; n < LANCES; n++) if (Lance& x = T.lances[n]; x.vence == -2 && x.nota[0] >= 0 && x.nota[1] >= 0 && T.t >= LANCE_HORA[n])
	{
		x.vence = x.nota[0] == x.nota[1] ? -1 : x.nota[0] > x.nota[1] ? 0 : 1; T.pos = std::fmax(0.0, std::fmin(1.0, T.pos + (x.nota[0] - x.nota[1]) * TROCA_FORCA * (n == LANCES - 1 ? 2 : 1)));
	}
}
/** o golpe final: soco no corpo, uppercut que joga para o alto, quem venceu some, aparece em cima e crava o outro no chão */
void Partida::passoRemate(double antes)
{
	if (const Remate* r = Remate::de(l[troca.vence]->cfg)) { passoRemateProprio(antes, *r); return; }
	auto& T = troca; Lutador &g = *l[T.vence], &q = *g.alvo; const double t = T.t; auto passou = [&](double x) { return antes < x && t >= x; }; auto entre = [](double a, double b, double x) { x = std::fmax(0.0, std::fmin(1.0, (x - a) / (b - a))); return x * x * (3 - 2 * x); };
	const V d = T.eixo * (T.vence ? -1.0 : 1.0); const double chao = pisoEm(T.centro + d * 0.6), alto = 4.6 * (1 - std::exp(-5.5 * std::fmax(0.0, t - REMATE_SOBE))), cai = std::fmin(1.0, std::fmax(0.0, t - REMATE_DESCE) / (REMATE_CHAO - REMATE_DESCE));
	const double longe = 0.95 - 0.38 * entre(REMATE_CORPO - 0.12, REMATE_CORPO, t) + 0.1 * entre(REMATE_CORPO + 0.1, REMATE_SOBE - 0.16, t) - 0.14 * entre(REMATE_SOBE - 0.1, REMATE_SOBE, t);
	porNaTroca(longe); g.aura = 0.15; q.aura = 0;
	if (t >= REMATE_SOBE) { const double y = T.centro.y + alto; q.pos.y = std::fmax(chao, y + (chao - y) * cai * cai); }
	if (t >= REMATE_SOME) { g.pos = T.centro + d * 0.12; g.pos.y = T.centro.y + 4.6 * (1 - std::exp(-5.5 * (std::fmin(t, REMATE_DESCE) - REMATE_SOBE))) + 0.75; }
	const V p = q.pos + V(0, 1.2, 0); auto bate = [&](double tam, double onda, double para) { saida.efeito(Fx::Impacto, p, {}, g.cfg.corRaio, tam, 0); saida.efeito(Fx::Onda, p, {}, "#ffffff", onda, 0.35); saida.tocar("punho_forte"); tremor = std::fmax(tremor, 0.8); congelar(para); };
	if (passou(REMATE_CORPO)) { bate(0.15, 4, 0.1); saida.fala(q.lado, "dano"); }
	if (passou(REMATE_SOBE)) { bate(0.15, 5, 0.12); saida.tocar("vento"); }
	if (passou(REMATE_SOME)) { saida.tocar("sumir"); saida.efeito(Fx::Sumico, T.centro - d * 0.5 + V(0, 1, 0), {}, g.cfg.cor, 1, 0); saida.fala(g.lado, "forte"); }
	if (passou(REMATE_DESCE)) { bate(0.18, 8, 0.18); saida.tocar("explosao"); saida.efeito(Fx::Quadro, p, {}, "#ffffff", 1, 0); }
	if (passou(REMATE_CHAO)) { const V c = V(q.pos.x, chao, q.pos.z); saida.efeito(Fx::Explosao, c + V(0, 0.4, 0), {}, g.cfg.corRaio, 1.4, 0); saida.efeito(Fx::Po, c, {}, "#ffffff", 4, 0); saida.efeito(Fx::Onda, c + V(0, 0.3, 0), {}, "#ffffff", 12, 0.5); saida.tocar("estrondo"); saida.tocar("explosao"); tremor = std::fmax(tremor, 1.3); congelar(0.1); }
	if (t >= TROCA_REMATE) fimDaTroca(T.vence);
}
/** o golpe final próprio de cada um: os lugares vêm da partitura (Remates.cpp); aqui, o que estoura, o que soa e quando */
void Partida::passoRemateProprio(double antes, const Remate& r)
{
	auto& T = troca; Lutador &g = *l[T.vence], &q = *g.alvo; const double t = T.t; auto passou = [&](double x) { return antes < x && t >= x; };
	const V d = T.eixo * (T.vence ? -1.0 : 1.0); porNaTroca(0.95); g.aura = 0.15; q.aura = 0; T.joga = d;
	size_t i = 0; while (i + 2 < r.lugar.size() && t >= r.lugar[i + 1].t) i++;
	const Remate::Lugar &A = r.lugar[i], &B = r.lugar[i + 1]; const double u = std::fmin(1.0, std::fmax(0.0, (t - A.t) / (B.t - A.t))), k = B.reto ? u : u * u * (3 - 2 * u);
	auto por = [&](double fa, double ya, double fb, double yb) { V p = T.centro + d * (fa + (fb - fa) * k); const double chao = pisoEm(p); auto alto = [&](double y) { return y < -50 ? chao + y - Remate::CHAO : std::fmax(chao, T.centro.y + y); }; p.y = alto(ya) + (alto(yb) - alto(ya)) * k; return p; };
	g.pos = por(A.gf, A.gy, B.gf, B.gy); q.pos = por(A.qf, A.qy, B.qf, B.qy); g.piso = pisoEm(g.pos); q.piso = pisoEm(q.pos); g.dir = d * static_cast<double>(A.lado); g.d3 = g.dir;
	const V p = q.pos + V(0, 1.2, 0), c = V(q.pos.x, q.piso, q.pos.z); const std::string& cr = g.cfg.corRaio; const char* terra = "#a98663";
	auto fx = [&](Fx f, const V& onde, double tam, double outro = 0, const std::string& cor = "#ffffff", const V& ate = {}) { saida.efeito(f, onde, ate, cor, tam, outro); };
	auto bate = [&](double tam, double onda, double para, const char* som = "punho_forte") { fx(Fx::Impacto, p, tam, 0, cr); fx(Fx::Onda, p, onda, 0.35); saida.tocar(som); tremor = std::fmax(tremor, 0.8); congelar(para); };
	auto corta = [&](double tam, double risco, double para, bool forte = false) { fx(Fx::Corte, p, tam, risco, cr); saida.tocar(g.cfg.chamas ? (forte ? "brasa_forte" : "brasa_corte") : forte ? "esp_forte" : "esp_corte"); tremor = std::fmax(tremor, forte ? 0.8 : 0.45); congelar(para); };
	auto some = [&] { fx(Fx::Sumico, g.pos + V(0, 1, 0), 1, 0, g.cfg.cor); saida.tocar("sumir"); };
	auto cratera = [&](double f, bool limpa = false) { if (!limpa) fx(Fx::Explosao, c + V(0, 0.4, 0), 1.6 * f, 0, cr); fx(Fx::Po, c, (limpa ? 1.6 : 4) * f); fx(Fx::Onda, c + V(0, 0.3, 0), 12 * f, 0.5); fx(Fx::PoRasteiro, c, 7 * f, 1, terra); fx(Fx::Pedra, c, limpa ? 0.45 : 1.2, 12 * f); fx(Fx::Marca, c, 2.6 * f); saida.tocar("estrondo"); saida.tocar("explosao"); tremor = std::fmax(tremor, 1.2); };
	if (g.cfg.heroi)
	{
		if (passou(0.34)) { bate(0.18, 4, 0.1); saida.fala(q.lado, "dano"); }
		if (passou(0.74)) { saida.tocar("punho"); fx(Fx::Onda, p, 2, 0.25); tremor = std::fmax(tremor, 0.4); }
		if (passou(1.2)) saida.tocar("olhos_abre");
		if (passou(1.52)) { fx(Fx::Quadro, p, 0); saida.tocar("olhos_tiro"); saida.tocar("explosao"); fx(Fx::Impacto, p, 0.35, 0, cr); fx(Fx::Onda, p, 7, 0.4); saida.fala(g.lado, "forte"); tremor = std::fmax(tremor, 1.0); congelar(0.1); }
		if (t >= 1.52 && t < 2.14) // um feixe só, contínuo, que segue o rival até o chão: o mesmo do laser segurado
		{
			if (!g.laser) { g.laser = std::make_shared<FeixeE>(); g.laser->obj = novoObj(); g.laser->fogo = true; }
			FeixeE& r = *g.laser; r.orig = g.corpo->rosto(0); r.dir = p - r.orig; r.comp = r.dir.tam(); r.dir.normaliza(); r.t = 0.2 + t - 1.52; g.cargaL = 1;
			if (std::floor(t / 0.08) != std::floor(antes / 0.08)) { fx(Fx::Impacto, p, 0.28, 0, cr); saida.tocar("olhos_laser"); tremor = std::fmax(tremor, 0.35); }
		}
		else if (g.laser) g.pararRaio();
		if (passou(2.12)) { cratera(1.1); congelar(0.08); }
	}
	else if (g.cfg.portoes)
	{
		if (passou(0.32)) { bate(0.18, 4, 0.1); saida.fala(q.lado, "dano"); }
		if (passou(0.62)) { bate(0.18, 5, 0.12, "chute"); saida.tocar("vento"); }
		if (passou(0.895)) some();
		if (passou(1.0) || passou(1.14)) bate(0.15, 3, 0.05, "chute");
		if (passou(1.28)) bate(0.18, 5, 0.09, "chute");
		if (passou(1.46)) { saida.tocar("vento"); saida.fala(g.lado, "forte"); }
		if (passou(1.72)) { bate(0.22, 8, 0.18, "chute"); saida.tocar("explosao"); fx(Fx::Quadro, p, 1); }
		if (passou(1.92)) { cratera(1.1); congelar(0.08); }
	}
	else if (g.cfg.chidori)
	{
		T.joga = d * -1.0; // ele terminou do outro lado
		if (passou(0.16)) saida.tocar("esp_saca");
		if (passou(0.36)) { corta(2.4, 1.2, 0.09, true); saida.fala(q.lado, "dano"); }
		if (passou(0.655) || passou(0.915) || passou(1.155) || passou(1.395)) some();
		if (passou(0.78)) corta(2.4, -0.8, 0.05); if (passou(1.02)) corta(2.4, 0.1, 0.05); if (passou(1.24)) corta(2.4, 0.9, 0.05);
		if (passou(1.45)) { saida.tocar("chidori"); saida.fala(g.lado, "forte"); }
		if (t > 1.42 && t < 1.74 && ale() < 0.5) fx(Fx::Relampago, g.pos + V(0, 0.9, 0), 0.05, 0.12, cr, g.pos + V((ale() - 0.5) * 2, 0.3 + ale() * 1.6, (ale() - 0.5) * 2));
		if (passou(1.74)) { saida.tocar("dash"); saida.tocar("trovao"); fx(Fx::Barreira, g.pos + V(0, 1, 0), 2.6, 0, "#ffffff", g.pos + V(0, 1, 0) + d); }
		if (passou(1.79)) { fx(Fx::Quadro, p, 1); fx(Fx::Relampago, p - d * 3, 0.12, 0.3, cr, p + d * 3); saida.tocar("katana"); congelar(0.06); }
		if (passou(2.26)) // a espada encaixa na bainha, e só então os cortes abrem
		{
			saida.tocar("clique"); for (const double x : { 0.7, -0.5, 0.1 }) fx(Fx::Corte, p, 4, x, cr); for (int n = 0; n < 5; n++) fx(Fx::Relampago, p, 0.08, 0.3, n % 2 ? "#ffffff" : cr, p + V(ale() - 0.5, ale() - 0.4, ale() - 0.5) * 4.0);
			fx(Fx::Explosao, p, 1.8, 0, cr); fx(Fx::Onda, p, 8, 0.4); saida.tocar("esp_forte"); saida.tocar("eletrico"); tremor = std::fmax(tremor, 1.0); congelar(0.12);
		}
		if (passou(2.52)) cratera(0.8);
	}
	else if (g.cfg.metal) // ele quase não encosta: empurra, ergue, atravessa com três lanças e manda o rival para o chão
	{
		const auto lanca = [&](double deLado, double alto) { FerroE x; x.que = FerroE::lanca; x.obj = novoObj(); x.solta = x.pegou = true; x.t = FerroE::JUNTA; x.dura = x.t + 0.5; x.pos = x.antes = x.de = g.pos + V(0, alto, 0) - d * 1.5 + V(-d.z, 0, d.x) * deLado; x.dir = (p - x.pos).normaliza(); g.ferros.push_back(x); saida.tocar("metal_lanca"); };
		if (passou(0.34)) { fx(Fx::Onda, p, 5, 0.3); fx(Fx::Barreira, p, 2, 0, "#ffffff", p + d); saida.tocar("metal_solta"); saida.tocar("punho_forte"); tremor = std::fmax(tremor, 0.8); congelar(0.1); saida.fala(q.lado, "dano"); }
		if (passou(0.66)) { saida.tocar("metal_prende"); saida.tocar("metal_campo_sobe"); fx(Fx::Onda, p, 2.6, 0.25, cr); }
		if (passou(1.08)) lanca(1.3, 2.3); if (passou(1.2)) lanca(-1.4, 1.9); if (passou(1.34)) { lanca(0.4, 3.0); saida.fala(g.lado, "forte"); }
		if (passou(1.17) || passou(1.29)) { fx(Fx::Onda, p, 2.6, 0.2); saida.tocar("metal_fura"); tremor = std::fmax(tremor, 0.5); congelar(0.04); } if (passou(1.43)) { fx(Fx::Onda, p, 4.5, 0.3); saida.tocar("metal_crava"); tremor = std::fmax(tremor, 0.9); congelar(0.1); fx(Fx::Quadro, p, 1); }
		if (passou(1.68)) saida.tocar("dash");
		if (passou(1.9)) { cratera(1.25, true); saida.tocar("metal_desaba"); congelar(0.12); }
	}
	else if (g.cfg.lendario)
	{
		if (passou(0.34)) { bate(0.2, 5, 0.12); saida.fala(q.lado, "dano"); }
		if (passou(0.72)) { saida.tocar("punho_forte"); fx(Fx::Onda, p, 2.4, 0.25); tremor = std::fmax(tremor, 0.5); }
		if (passou(1.12)) { saida.tocar("dash"); saida.fala(g.lado, "forte"); }
		if (passou(1.32)) { cratera(1.0, true); saida.tocar("pouso_forte"); congelar(0.1); }
		if (passou(1.86)) { cratera(1.15, true); saida.tocar("pouso_forte"); congelar(0.1); }
		if (passou(2.42)) { cratera(1.4, true); fx(Fx::Onda, c + V(0, 0.3, 0), 9, 0.4, cr); saida.tocar("barreira_forte"); fx(Fx::Quadro, c + V(0, 0.5, 0), 1); fx(Fx::Detritos, c - d * 1.5, 0.4, 6, terra, c + d * 5); tremor = 1.4; congelar(0.16); }
	}
	else
	{
		const char* fogo = "#ff9a3c";
		if (passou(0.36)) { corta(2.6, 1.2, 0.1, true); fx(Fx::FogoGolpe, p, 0.5, 5, fogo); saida.fala(q.lado, "dano"); }
		if (passou(0.92)) { corta(3, 0.1, 0.1, true); fx(Fx::FogoGolpe, p, 0.6, 6, fogo); }
		if (t > 0.6 && t < 0.92 && std::floor(t / 0.06) != std::floor(antes / 0.06)) fx(Fx::FogoGolpe, g.pos + V(0, 1.1, 0) + d * 0.7, 0.35, 3, fogo);
		if (passou(1.2)) saida.fala(g.lado, "forte");
		if (t > 1.26 && t < 1.56 && std::floor(t / 0.08) != std::floor(antes / 0.08)) fx(Fx::FogoGolpe, g.pos + V(0, 2.4, 0), 0.5, 5, fogo);
		if (passou(1.62)) { corta(4, 1.5, 0.16, true); fx(Fx::Quadro, p, 1); fx(Fx::FogoGolpe, p, 0.7, 7, fogo); }
		if (passou(1.84)) { cratera(1.2); fx(Fx::FogoGolpe, c + V(0, 0.8, 0), 3, 0, fogo); fx(Fx::Brasas, c, 3, 40, "#ff7a2a"); saida.tocar("brasa_explosao"); congelar(0.1); }
	}
	if (t >= r.fim) fimDaTroca(T.vence);
}
void Partida::fimDaTroca(int vence)
{
	auto& T = troca; T.ativo = false; T.vence = vence; descansoTroca = 12; for (Lutador* q : l) q->pararRaio(); const V p = T.centro + V(0, 1.2, 0);
	if (vence < 0) { saida.efeito(Fx::Onda, p, {}, "#ffffff", 7, 0.4); saida.tocar("explosao"); tremor = std::fmax(tremor, 0.9); for (Lutador* q : l) { q->muda(Est::livre); q->vel = q->dir * -20.0; q->invul = 0.4; } return; } // iguais: cada um para o seu lado
	Lutador &g = *l[vence], &q = *g.alvo; g.muda(Est::livre); g.invul = 0.4; q.invul = q.janela = q.janelaS = 0; q.muda(Est::atingido);
	Pancada h; h.poder = true; h.golpe = true; h.fim = true; h.dano = 90; h.dir = T.joga.tam2() > 0 ? V(T.joga.x, 0.3, T.joga.z).normaliza() : V(g.dir.x, 0.3, g.dir.z).normaliza(); h.tipo = Tipo::forte; h.lanca = 22; h.de = &g; q.receber(h); congelar(0.06); // o tranco do chão ainda o joga longe
}

/* ---- o mapa destruído ---- */
void Partida::devastar(const V& c)
{
	if (lava.ativo) return; lava = {}; lava.ativo = true; lava.centro = V(c.x, 0, c.z); carros.clear(); crateras.clear(); lava.semente = ale() * 30;
	if (praca) { for (size_t i = 0; i < predios.size(); i++) { predios[i].caiu = true; predios[i].tCai = D.predios[i].dura() + 1; } std::fill(muro.d.begin(), muro.d.end(), 12.f); soltas.clear(); semParedes(); } // da cidade não sobra nada: nem parede, nem entulho, nem tronco que não se veja
}
/** o instante em que o meteoro toca o chão. Na praça quem destrói é a frente (Cena::levarCidade e ADKArena); na ilha, é o chão dali que se abre */
void Partida::cair(const V& c)
{
	if (arraso.ativo || lava.ativo) return; arraso = {}; arraso.ativo = true; arraso.centro = V(c.x, 0, c.z); carros.clear(); soltas.clear();
	if (!praca) { lava = {}; lava.ativo = lava.soChao = true; lava.centro = arraso.centro; lava.semente = ale() * 30; crateras.clear(); }
}
/** a poeira baixou: dos 55 prédios que desabam só restam os montes */
void Partida::assentarCidade()
{
	if (!arraso.ativo) return; arraso.alcance = std::fmax(arraso.alcance, 300); for (size_t i = 0; i < predios.size(); i++) { PredioVivo& e = predios[i]; if (!e.caiu || e.tCai < D.predios[i].dura() * 1.1) { e.caiu = true; e.tCai = D.predios[i].dura() + 1; e.dano = D.predios[i].aguenta(); } }
}
/** a cidade em ruínas: a frente termina de correr, e os escombros soltam brasa longe de quem luta. Fumaça não: de longe cada uma vira uma bola preta */
void Partida::passoArraso(double dt)
{
	if (arraso.alcance < 800) arraso.alcance += 130 * dt; if (!praca || (arraso.prox -= dt) > 0) return; arraso.prox = 0.5 + 0.6 * ale(); const double g = ale() * 6.2831853, d = 48 + 150 * ale(); V p(arraso.centro.x + std::cos(g) * d, 0, arraso.centro.z + std::sin(g) * d);
	for (const Lutador* q : l) if (hipo(q->pos.x - p.x, q->pos.z - p.z) < 38) return; p.y = std::fmax(0.5, monteEm(p.x, p.z));
	saida.efeito(Fx::Brasas, p, {}, "#ff5a1a", 7, 26);
}
void Partida::passoLava(double dt)
{
	static const char* const COR = "#ff3a0a"; auto volta = [&](const V& c, double d) { const double g = ale() * 6.2831853; return V(c.x + std::cos(g) * d, 0, c.z + std::sin(g) * d); };
	if (!lava.soChao && (lava.fundo -= dt) <= 0) // no fundo, fora de onde se luta: colunas, pedaços em brasa voando e fumaça, sem parar
	{
		lava.fundo = 0.6 + 0.8 * ale(); V p = volta(V(), 114 + ale() * 60); p.y = -4;
		if (lava.vez % 4 < 3) { saida.efeito(Fx::Lava, p, {}, COR, 22 + ale() * 38, 1.8 + ale() * 2.4); if (lava.vez % 4 == 1) saida.efeito(Fx::Detritos, p, volta(p, 12 + ale() * 16), COR, 2.4, 5); }
		else { saida.efeito(Fx::Fumaceira, p, {}, COR, 6, 5); saida.efeito(Fx::Brasas, p, {}, COR, 9, 40); }
		lava.vez++;
	}
	if (fase == Fase::luta && (lava.prox -= dt) <= 0 && lava.jorros.size() < 4)
	{
		lava.prox = 0.9 + 1.5 * ale(); const bool perto = ale() < 0.5; const Lutador& q = *l[ale() < 0.5]; // metade nasce em volta de alguém, metade espalhada
		V p = perto ? volta(q.pos, 0.5 + ale() * 6) : volta((a.pos + b.pos) * 0.5, 8 + ale() * 28); dentro(p, R.raioArena - 1);
		if (!pedraEm(p, 0.6)) { Jorro j; j.p = p; j.alt = 5 + ale() * 5; j.raio = 0.6 + ale() * 0.5; lava.jorros.push_back(j); saida.efeito(Fx::Lava, p, {}, COR, 1, 0.35); saida.efeito(Fx::Brasas, p, {}, COR, 0.9, 30); } // o aviso: a lava borbulha baixinho
	}
	for (size_t i = lava.jorros.size(); i-- > 0;)
	{
		Jorro& j = lava.jorros[i]; j.t += dt; if (j.t < JORRO_AVISO) continue;
		if (!j.saiu)
		{
			j.saiu = true; saida.efeito(Fx::Lava, j.p, {}, COR, j.alt, j.raio);
			if (std::fmin(hipo(a.pos.x - j.p.x, a.pos.z - j.p.z), hipo(b.pos.x - j.p.x, b.pos.z - j.p.z)) < 14) { saida.tocar("fogao"); tremor = std::fmax(tremor, 0.15); }
		}
		if (fase == Fase::luta && !choque.ativo && !troca.ativo) for (int k = 0; k < 2; k++)
			if (Lutador& q = *l[k]; !j.pegou[k] && q.pos.y < j.alt * 0.75 && hipo(q.pos.x - j.p.x, q.pos.z - j.p.z) < j.raio + 0.6) j.pegou[k] = q.escaldar(R.lavaDano, j.p);
		if (j.t > JORRO_AVISO + JORRO_DURA) lava.jorros.erase(lava.jorros.begin() + static_cast<std::ptrdiff_t>(i));
	}
}

void Partida::simular(double dt)
{
	for (Pedra& q : pedras) if (q.rocha) q.rocha->passo(dt);
	for (Ruina& q : crateras) if (q.fecha < 1) { q.fecha = std::fmin(1.0, q.fecha + dt / 1.2); q.calor = std::fmin(q.calor, 1 - q.fecha); }
	t += dt; tFase += dt; if (treino && prova != Prova::nada && fase == Fase::intro && tFase > 0.12) iniciarProva(); // antes disso a imagem ainda está limpando a arena
	if (fase == Fase::intro) conversar();
	if (fase == Fase::intro && !anunciou && tFase >= introFim - anuncio)
	{
		quemFala = -1; legenda.clear();
		static const char* TXT[] = { "Prontos?", "Round final" }; anunciou = true; const bool rounds = vitAlvo > 1, ultimo = rounds && vit[0] == vitAlvo - 1 && vit[1] == vitAlvo - 1; static const char* NUMERO[] = { "", "um", "dois", "tres", "quatro" };
		saida.letreiro(!rounds ? TXT[0] : ultimo ? TXT[1] : "Round " + std::to_string(round), anuncio - 0.1); saida.narrador(!rounds ? "prontos" : ultimo ? "round_final" : std::string("round_") + NUMERO[round < 5 ? round : 4]);
	}
	if (fase == Fase::intro && tFase > introFim) { saida.narrador("lutem"); fase = Fase::luta; tFase = 0; a.muda(Est::livre); b.muda(Est::livre); saida.letreiro("Lutem!", 0.8); }
	Comandos cmd[2];
	for (int i = 0; i < 2; i++)
	{
		const bool gente = !op.demo && (i == 0 || op.dois); Comandos h; if (gente) { h = entradas[i].ler(); if (travaEntrada && i == 0) { h = travado; travado.soltaApertos(); } }
		if (gente && fase == Fase::intro && quemFala >= 0 && (h.socoP || h.defesaP || h.kiP)) pularConversa();
		if (fase != Fase::luta) continue;
		cmd[i] = gente ? h : ia[i]->pensar(dt, *l[i]);
	}
	if (treino && fase == Fase::luta) comandosDoTreino(cmd, dt);
	if (op.dupla()) passoDupla(dt, cmd);
	// treino: com a barra infinita ligada o ki volta rápido; a vida enche 1,5 s depois do último golpe
	if (treino && fase == Fase::luta) for (Lutador* q : l) { if (op.kiInfinito && q->estado == Est::livre) q->ki = std::fmin(R.ki, q->ki + 60 * dt); q->hab = R.habMax; if (!(provaFinal && q == l[1 - ladoProva]) && q->tCombo < -0.4 && q->fogoNegro <= 0) q->vida = q->cfg.vida; }
	if (cena) { cena->passo(dt); if (cena->acabou) cena.reset(); return; }
	// a cena da transformação: o tempo para para todo mundo até os olhos se revelarem
	for (Lutador* q : l) if (q->estado == Est::transformando && q->t < q->transHora()) { projeteis.clear(); if (q->cfg.lendario) { passoCarros(dt); passoPredios(dt); } q->atualizar(dt, cmd[q == &a ? 0 : 1]); return; } // o Raff arrebenta o cenário durante a cena dele: os carros voam e os prédios caem
	for (Lutador* q : l) if (q->noPlaneta()) { q->atualizar(dt, cmd[q == &a ? 0 : 1]); return; } // na Volta ao Mundo, enquanto se vê a Terra, o rival espera
	if (lava.ativo) passoLava(dt); if (arraso.ativo) passoArraso(dt);
	descansoTroca -= dt; if (podeTrocar()) { jaTrocou = true; iniciarTroca(); }
	if (troca.ativo) { passoTroca(dt, cmd); return; }
	passoCarros(dt); passoPredios(dt); disputa(dt, cmd[0], cmd[1]); a.atualizar(dt, cmd[0]); if (!cena) b.atualizar(dt, cmd[1]); encenar(dt);
	if (cena) return;
	for (int i = static_cast<int>(projeteis.size()) - 1; i >= 0; i--)
	{
		Projetil p = projeteis[i]; Lutador& o = *p.de->alvo; p.t += dt; bool fim = p.t > 2.2;
		for (int k = 0; k < 2 && !fim; k++)
		{
			const double maior = p.de->transformado() ? R.transKi : 1; const double cheia = 0.4 + 0.6 * std::fmin(1.0, std::fmax(0.0, (p.bola - 0.5) / (p.esfera ? 1.1 : 1))); // quanto a bola foi carregada: o tamanho muda de um para outro, o dano não
			p.pos.soma(p.vel, dt / 2); const std::string cor = p.negro ? "#050506" : p.fogo ? (p.de->cfg.chamas ? "#ff9a3c" : "#ff7a1a") : p.de->cfg.corRaio;
			auto estoura = [&]
			{
				if (p.negro) { saida.efeito(Fx::FogoGolpe, p.pos, {}, cor, 1.2 + p.bola * 0.8, 0); saida.tocar("blast_forte"); saida.tocar("fogao"); tremor = std::fmax(tremor, 0.6); if (p.pos.y < 2.5) saida.efeito(Fx::Marca, V(p.pos.x, 0, p.pos.z), {}, "#2a1a12", 2.4, 0); return; }
				if (p.de->cfg.metal) { saida.efeito(Fx::Onda, p.pos, {}, cor, 1.6 + p.bola, 0.2); saida.efeito(Fx::Pedra, p.pos, {}, cor, 0.3, 3); saida.tocar("metal_fura"); return; } // uma lasca de ferro não explode
				saida.efeito(Fx::Explosao, p.pos, {}, cor, (p.fogo || p.esfera ? 2.2 : 1.4) + p.bola * (p.esfera ? 1.5 : 1), 0); saida.tocar(!p.de->cfg.chamas ? "blast_forte" : p.bola > 0 ? "brasa_explosao" : "brasa_sopro");
				if (p.esfera) // a esfera leva o chão junto
				{
					const bool baixo = p.pos.y < 3; const V c(p.pos.x, 0, p.pos.z); saida.tocar("explosao"); saida.efeito(Fx::Onda, p.pos, {}, cor, 4 + p.bola * 3, 0.45); tremor = std::fmax(tremor, 0.4 + p.bola * 0.3);
					if (baixo) { saida.efeito(Fx::Marca, c, {}, "#2a1a12", 2.4, 0); saida.efeito(Fx::Pedra, c, {}, cor, 1, 6 + p.bola * 8); saida.efeito(Fx::PoRasteiro, c, {}, "#a98663", 4 + p.bola * 3, 1); }
				}
				if (!p.fogo) return;
				saida.efeito(Fx::FogoGolpe, p.pos, {}, cor, 1.6, 0); saida.efeito(Fx::Onda, p.pos, {}, "#ffc23d", 6, 0.4); tremor = std::fmax(tremor, 0.6); if (p.pos.y < 2.5) saida.efeito(Fx::Marca, V(p.pos.x, 0, p.pos.z), {}, "#2a1a12", 2.4, 0);
			};
			if (!p.desviado && (o.meio() - p.pos).tam() < 0.95 + p.bola * 0.45)
			{
				Pancada h; h.dir = p.vel; h.dir.normaliza(); h.de = p.de; h.poder = true;
				if (p.bola) { h.dano = R.bolaDano * maior * cheia; h.tipo = Tipo::forte; h.lanca = 26; } else { h.dano = p.dano >= 0 ? p.dano : R.rajadaDano * maior; h.tipo = Tipo::rajada; }
				const Deu r = o.receber(h); if (r == Deu::refletiu) { p.desviado = true; p.t = 0.8; p.vel = o.paraOLado(p.vel) * p.vel.tam(); } // segue para o lado e estoura no que encontrar
				if (r == Deu::acertou || r == Deu::defendeu) { fim = true; if (p.bola) estoura(); else if (p.negro) saida.efeito(Fx::FogoGolpe, p.pos, {}, cor, 0.5, 0); }
			}
			else if (Carro* const carro = carroEm(p.pos, 0.2 + p.bola * 0.3))
			{
				V d = p.vel; d.normaliza(); if (p.bola) { estoura(); jogarCarro(*carro, d * (18 + 8 * p.bola) + V(0, 9, 0), p.pos - V(0, 0.3, 0), p.de, 0.9 + 0.5 * p.bola); } else { jogarCarro(*carro, d * 6 + V(0, 2.5, 0), p.pos, p.de, 0.25); saida.efeito(Fx::Impacto, p.pos, {}, cor, 0.3, 0); } fim = true;
			}
			else if (Pedra* const rocha = pedraNoTiro(p.pos); rocha || p.pos.y < 0.1 + terraEm(p.pos.x, p.pos.z) || (praca && tiroNaParede(p.pos)) || (praca && p.pos.y < monteEm(p.pos.x, p.pos.z)) || troncoEm(p.pos, 0.1 + p.bola * 0.25)) { if (p.bola) estoura(); if (!rocha && troncoEm(p.pos, 0.1 + p.bola * 0.25)) { V d = p.vel; d.normaliza(); lascarTronco(p.pos, d, p.bola || p.fogo ? 1 : 0.3); }
				if (praca && !rocha && p.pos.y > 0.3 && muroNo(p.pos, 0) < 0.4 && !noTelhado(p.pos) && (predioAberto(p.pos, 0.3) < 0 || tiroNaParede(p.pos))) { const V n = costasDaParede(p.pos, p.vel); baterPredio(p.pos, n, p.bola ? 1.0 + 1.1 * p.bola : p.fogo ? 1.3 : 0.4, p.bola || p.fogo ? 0.9 : 0.3); }
				if (rocha) { const std::string brasa = p.negro ? "#c2200a" : cor; V d = p.vel; d.normaliza(); const double e = p.de->cfg.energia; const V pe = p.pos; if (p.bola) ferir(*rocha, pe, pe + d * (0.4 + p.bola * 0.8), (0.9 + p.bola * 0.8) * e, 1, 0.7, d * 7, brasa); else ferir(*rocha, pe, pe + d * 0.2, (p.larg > 1 ? 0.95 : p.dano >= 0 ? 0.42 : 0.55) * e, 0.6, 0, d * 3, brasa); } // o ki comum tira uma lasca; a bola, um rombo
				if (!p.negro) saida.efeito(Fx::Impacto, p.pos, {}, cor, 0.3, 0); else if (!p.bola) saida.efeito(Fx::FogoGolpe, p.pos, {}, cor, 0.5, 0); if (p.pos.y < 0.4 + terraEm(p.pos.x, p.pos.z)) saida.efeito(Fx::Po, p.pos, {}, "#a98d6c", 0.6, 0); fim = true;
				if (const V d = o.meio() - p.pos; p.esfera && !p.desviado && d.tam() < 1.6 + p.bola * 1.3) { Pancada h; h.poder = true; h.dano = R.bolaDano * maior * cheia * 0.35; h.dir = d; h.dir.normaliza(); h.tipo = Tipo::forte; h.lanca = 18; h.de = p.de; o.receber(h); } } // errou por pouco: a explosão ainda pega
		}
		if (fim) projeteis.erase(projeteis.begin() + i); else projeteis[i] = p;
	}
	// o relógio para nas cenas, na disputa de raios e enquanto alguém solta o especial
	if (fase == Fase::luta && !semLimite && caiu[0] <= 0 && caiu[1] <= 0 && !choque.ativo && a.estado != Est::especial && b.estado != Est::especial && a.estado != Est::transformando && b.estado != Est::transformando && (tempo = std::fmax(0.0, tempo - dt)) <= 0) esgotou();
	if (fase == Fase::ko && empate)
	{
		if (tFase > 1.7 && !falouEmpate) { falouEmpate = true; saida.letreiro("Empate!", 1.6); saida.narrador("empate"); }
		if (tFase > 3.6) { falouEmpate = false; iniciarRound(); }
	}
	else if (fase == Fase::ko)
	{
		if (tFase > 0.5) lento = 1;
		if (tFase > 2 && (tFase > 7 || saida.restaFala(vencedor->alvo->lado) <= 0) && vencedor->estado != Est::vitoria) // o narrador espera quem perdeu acabar de falar
		{
			vencedor->muda(Est::vitoria); const std::string ev = !op.dupla() && vencedor->vida >= vencedor->cfg.vida && saida.duracaoNarrador("perfeito") > 0 ? "perfeito" : "vence_" + vencedor->cfg.id;
			saida.narrador(ev); fimNarra = tFase + std::fmax(saida.duracaoNarrador(ev), 0.2); faltaFalaFim = acabou; vencedor->dir = camera - vencedor->pos; vencedor->dir.y = 0; vencedor->dir.normaliza();
		}
		if (faltaFalaFim && tFase > fimNarra) { saida.fala(vencedor->lado, "vitoria"); faltaFalaFim = false; }
		if (vencedor->estado == Est::vitoria && tFase > std::fmax(acabou ? 6.2 : 4.2, fimNarra + 0.3) /* quem ganhou a luta tem tempo para a cena inteira */) { if (acabou) fase = Fase::fim; else { round++; saida.efeito(Fx::Clarao, {}, {}, "#ffffff", 0.6, 0); iniciarRound(); } }
	}
}

void Partida::quadro(double real)
{
	for (Entrada& e : entradas) e.vigiar(); // o toque dado durante a pausa do impacto entra no combo assim que ela acaba
	double dt = real; if (gelo > 0) { gelo -= real; dt = 0; }
	dt *= fase == Fase::ko && lento < 1 ? lento : 1; if (cena) { cena->real += real; dt *= cena->ritmo(); }
	if (fase == Fase::ko && lento < 1) tFase += real * 0.5;
	sobra += dt; int n = 0;
	while (sobra >= PASSO && n++ < 5) { sobra -= PASSO; for (Lutador* q : l) q->guardar(); for (Projetil& p : projeteis) p.antes = p.pos; simular(PASSO); }
	if (n >= 5) sobra = 0;
	entre = sobra / PASSO;
	for (Lutador* q : l) if (q->laser && q->estado != Est::laser && !(troca.ativo && troca.etapa == 3)) q->pararRaio(); // no original isto acontece ao desenhar
}
}
