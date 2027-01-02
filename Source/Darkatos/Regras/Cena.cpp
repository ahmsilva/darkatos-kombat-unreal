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
constexpr double EXPLODE = 5.4, SOLTA = 0.95; // o Fim do Mundo: quanto dura a explosão da Terra, e quando a crosta se solta. SOLTA é a hora do segundo tranco de astro_terra (Ferramentas/sons/planeta.py): mudou um, mude o outro
const std::vector<double>& duracoes(Cena::Qual q, bool final)
{
	static const std::vector<double> D[2][13] = { { { 0.75, 2.05, 2.5, 2.3, 1.75, 1.5, 2.9 }, { 0.75, 2.5, 1.35, 1.15, 1.15, 2.7, 2.9 }, { 0.7, 1.35, 2.5, 0.45, 2.7, 2.8 }, { 0.75, 1.4, 2.3, 7.4, 3.6, 3, 3.6 }, { 1 }, { 2, 2.8, 3.6, 2.8, 2.8, 3.2, 3.7, 6.2, 4.8 }, { 0.9, 2.1, 1.3, 2.7, 2.2, 1.5, 3.6 }, { 0.7, 2.4, 0.75, 2.6, 0.9, 4.6, 5.2 }, { 1.9, 2.1, 1.65, 1.45, 2.05, 1.25, 3.4 }, { 0.75, 1.25, 2.4, 4, 1.5, 1.7, 1.7, 3.6 }, { 1.15, 1.3, 3.1, 1.6, 1.3, 1, 4.3 }, { 2, 2.6, 3.3, 1.2, 1.9, 5.2 }, { 1.5, 6.4, 1.5, 1.5, 1, 3.9 } }, { { 2, 4.3, SEMPRE }, { 5.2, 2.8, 3.6, 3.2, EXPLODE, SEMPRE }, { 1.7, 6.4, SEMPRE }, { 5.4, 6.8, 3.9, 2.4, 5.4, 4.6, 7.6, 6.4, 4.8, 6.2, SEMPRE }, { 1, 1.5, 1.6, SEMPRE }, { SEMPRE }, { 6.4, SEMPRE }, { 5.2, SEMPRE }, { 3.4, SEMPRE }, { 1 }, { 4.6, SEMPRE }, { 3.2, SEMPRE }, { 3.9, SEMPRE } } }; // os do meteoro, os do olhar, os do tengai, os do purgatório, os do pescoço, os do dragão e os do aviso são os mesmos das sequências cena_... de movimentos.json
	return D[final][q];
}
/** quanto da animação gravada passa em cada trecho. Só muda nos trechos em que ela não aparece: eles podem durar mais do que no clipe. Os cinco do Dedos somam 8,1 s, que é a hora em que ele aparece pairando */
double noClipe(Cena::Qual q, bool final, int i) { static const double DEDOS[] = { 1.7, 2.6, 1.2, 1.2, 1.4 }; return final && q == Cena::aco && i < Cena::dPaira ? DEDOS[i] : final && q == Cena::flash && i == 1 ? 3.9 : 0; }
/** as câmeras lentas: no trecho i, da hora de até a hora ate, o tempo anda a quanto. FIM = até o corte */
struct Lenta { Cena::Qual q; bool final; int i; double de, ate, quanto; };
constexpr double FIM = 1e3;
const Lenta LENTAS[] = {
	{ Cena::aco, false, 0, -1, 0.6, 0.55 }, { Cena::aco, false, 3, 0.3, 0.85, 0.5 }, { Cena::aco, false, 4, 0.1, FIM, 0.62 }, { Cena::aco, false, 5, 2.3, FIM, 0.5 }, { Cena::aco, false, 6, 0.06, 0.85, 0.4 }, // o soco, o rival no ar, os olhos acendendo, o último instante do raio e a explosão
	{ Cena::aco, true, Cena::dRaio, 0.33, 1.3, 0.42 }, { Cena::aco, true, Cena::dAtravessa, 0.26, 0.95, 0.42 }, // o raio pega o rival; sai do outro lado. A explosão da Terra já é lenta sozinha, e corre junto com o som
	{ Cena::flash, false, 0, -1, 0.55, 0.55 }, { Cena::flash, false, 2, 1.4, FIM, 0.7 }, { Cena::flash, false, 3, -1, FIM, 0.42 }, { Cena::flash, false, 4, 2.25, FIM, 0.55 }, { Cena::flash, false, 5, 0.06, 0.85, 0.4 }, // o chute, o fim da carga, as mãos se juntando e a explosão
	{ Cena::flash, true, 0, 0.06, 0.7, 0.45 }, { Cena::flash, true, 1, 2.42, 3.1, 0.4 }, // o raio entra no sol
	{ Cena::tempestade, false, 0, -1, 0.55, 0.55 }, { Cena::tempestade, false, 1, 1.62, FIM, 0.35 }, { Cena::tempestade, false, 3, 1.12, 1.5, 0.45 }, { Cena::tempestade, false, 4, 1.1, 1.5, 0.35 }, { Cena::tempestade, false, 5, 0.75, FIM, 0.65 }, { Cena::tempestade, false, 6, 0.06, 0.9, 0.42 }, // o último corte, o raio na espada, o maior de todos, a espada na bainha e a explosão
	{ Cena::olhar_, true, 1, 0.25, FIM, 0.7 }, { Cena::olhar_, true, 2, 0.37, 1, 0.5 }, // os olhos se abrem; o fogo pega
	{ Cena::tengai, false, Cena::tInvoca, -1, 0.5, 0.55 }, { Cena::tengai, false, Cena::tSegura, 0.6, 1, 0.45 }, { Cena::tengai, false, Cena::tFogo, 0.35, 0.8, 0.5 }, { Cena::tengai, false, Cena::tBate, 0.5, 0.95, 0.45 }, // o golpe; a pedra nas mãos do rival; o fogo pega; a pedra no chão
	{ Cena::purgatorio, false, 0, -1, 0.55, 0.5 }, { Cena::purgatorio, false, 1, 1.0, 1.6, 0.6 }, { Cena::purgatorio, false, 3, 1.25, 1.75, 0.55 }, { Cena::purgatorio, false, 5, 0.56, 1.05, 0.28 }, { Cena::purgatorio, false, 6, 0.55, 1.3, 0.4 }, { Cena::purgatorio, true, 0, 1.0, 1.5, 0.45 }, { Cena::purgatorio, true, 0, 4.45, 5.3, 0.38 }, // o corte que abre, o brilho na lâmina, o fogo se soltando, o corte que atravessa e as explosões
	{ Cena::alvorada, false, 0, -1, 0.5, 0.5 }, { Cena::alvorada, false, 2, 2.42, 2.8, 0.35 }, { Cena::alvorada, false, 5, 0.38, 0.62, 0.4 }, { Cena::alvorada, false, 6, 0.04, 0.8, 0.4 }, { Cena::alvorada, true, 0, 0.04, 0.8, 0.4 }, // o corte que sobe, o último da flor, a lâmina que pega o rival e o chão se abrindo
	{ Cena::sepulcro, false, 0, -1, 0.4, 0.55 }, { Cena::sepulcro, false, 2, 2.28, 2.62, 0.45 }, { Cena::sepulcro, false, 4, 0.83, 1.2, 0.35 }, { Cena::sepulcro, false, 5, 1.26, 1.75, 0.42 }, { Cena::sepulcro, true, 0, 1.26, 1.75, 0.42 }, // o gesto, a última lança, o punho fechando e a esfera no chão
	{ Cena::agulha, false, 0, -1, 0.4, 0.55 }, { Cena::agulha, false, 4, 0.72, FIM, 0.5 }, { Cena::agulha, false, 5, 0.04, 0.75, 0.38 }, { Cena::agulha, true, 0, 0.04, 0.75, 0.38 }, // o gesto, a ponta chegando e o chão florescendo
	{ Cena::pescoco, false, Cena::pEmpurra, -1, 0.5, 0.55 }, // o soco que abre. A quebra do pescoço vai em velocidade normal: ela tem de ser um tranco seco
	{ Cena::aviso, false, Cena::aSobe, -1, 0.5, 0.55 }, { Cena::aviso, false, Cena::aDesce, 0.46, 0.8, 0.42 }, { Cena::aviso, false, Cena::aImpacto, 0.44, 1.05, 0.45 }, // o gancho, o soco no alto e a batida no chão
	{ Cena::meteoro, false, 0, -1, 0.55, 0.55 }, { Cena::meteoro, false, 1, 0.3, 0.72, 0.45 }, { Cena::meteoro, false, 2, 1.28, 1.55, 0.35 }, { Cena::meteoro, false, 4, 0.9, 1.12, 0.4 }, { Cena::meteoro, false, 4, 3.15, FIM, 0.5 }, { Cena::meteoro, false, 5, 1.5, 2, 0.5 }, { Cena::meteoro, false, 6, 0.98, 1.75, 0.4 }, // ergue, solta, arremessa, acerta, estoura e cai
	{ Cena::meteoro, true, Cena::fSai, 1.88, 2.3, 0.45 }, { Cena::meteoro, true, Cena::fLua, 3.28, 3.95, 0.4 }, { Cena::meteoro, true, Cena::fChao, 1.48, 1.8, 0.45 }, { Cena::meteoro, true, Cena::fGira, 3.25, 3.7, 0.45 }, { Cena::meteoro, true, Cena::fConsome, 1.38, 1.8, 0.45 }, { Cena::meteoro, true, Cena::fConsome, 3.58, 4.4, 0.38 }, { Cena::meteoro, true, Cena::fSol, 4.05, 4.5, 0.5 },
	{ Cena::dragao, false, 1, 0.42, 1.05, 0.45 }, { Cena::dragao, false, 4, 0.95, 1.75, 0.55 }, { Cena::dragao, false, 5, 0.78, FIM, 0.30 }, { Cena::dragao, false, 6, 0.04, 0.85, 0.42 }, // abertura do 8º Portão, rugido do Dragão, impacto do chute final e destruição da arena
};
/** os trechos que andam mais depressa do que foram escritos: ate a hora ate, o tempo anda a quanto. A animação, os sons e a câmera vão juntos; nas câmeras lentas vale a lenta */
struct Pressa { Cena::Qual q; bool final; int i; double ate, quanto; };
const Pressa PRESSAS[] = {
	{ Cena::meteoro, false, 3, FIM, 1.35 }, // o Raff juntando a esfera
	{ Cena::meteoro, true, Cena::fSai, FIM, 1.35 }, { Cena::meteoro, true, Cena::fLua, FIM, 1.4 }, { Cena::meteoro, true, Cena::fSol, FIM, 1.35 }, { Cena::meteoro, true, Cena::fGalaxia, FIM, 1.5 }, { Cena::meteoro, true, Cena::fVazio, 5.1, 1.25 },
};
/** os trechos cortados da cena: da lua a Galáxia Apagada vai direto para o sol, sem Marte nem o sistema solar. Para um deles voltar, basta tirá-lo daqui */
bool cortado(Cena::Qual q, bool final, int i) { return final && q == Cena::meteoro && i >= Cena::fObserva && i <= Cena::fSistema; }
/** segundos de verdade que os primeiros trechos levam, com a câmera lenta */
double durasDeVerdade(Cena::Qual q, int trechos) { double s = 0; for (int i = 0; i < trechos; i++) for (double t = 0; t < duracoes(q, false)[i]; t += 1 / 60.0) s += 1 / 60.0 / Cena::ritmoDe(q, false, i, t); return s; }
/** quanto pesa cada golpe do caminho: as cenas têm números diferentes deles, e o último sempre completa a mesma soma */
double pesoDosGolpes(Cena::Qual q) { return q == Cena::aco ? 0.7 : 1; }
/** o raio do Fim do Mundo na praça dura mais: de perto até ALTO, depois a rua desabando até CEU, e a cidade vista do alto até o corte para o espaço */
constexpr double ALTO = 2.6, CEU = 5.4, RAIO_NA_PRACA = 9.4;
const char* const LAVA = "#ff3a0a"; const char* const GELIDA = "#a99cff"; const char* const ROXO = "#7a2bff"; const char* const VERDE = "#35ff3a"; // a cor do chão aberto de cada um: Dedos, Marcão, Boris e Raff
}

Ruina Ruina::entre(const Ruina& x, const Ruina& y, double u)
{
	if (!x.viva || !y.viva) return y;
	static double Ruina::* const N[] = { &Ruina::corte, &Ruina::piso, &Ruina::fundo, &Ruina::raso, &Ruina::regiao, &Ruina::calor, &Ruina::racha, &Ruina::acende, &Ruina::arranca, &Ruina::ergue, &Ruina::queima, &Ruina::queimado, &Ruina::fecha, &Ruina::vidro, &Ruina::eletrico };
	Ruina r = y; for (auto m : N) r.*m = mix(x.*m, y.*m, u); r.a = x.a; r.a.rumo(y.a, u); r.b = x.b; r.b.rumo(y.b, u); r.tomba = x.tomba; r.tomba.rumo(y.tomba, u); return r;
}

double Cena::ritmoDe(Qual q, bool f, int trecho, double hora)
{
	double base = 1; for (const Pressa& x : PRESSAS) if (x.q == q && x.final == f && x.i == trecho && hora < x.ate) base = x.quanto;
	double r = base; for (const Lenta& x : LENTAS) if (x.q == q && x.final == f && x.i == trecho) { const double entra = std::fmin(0.1, (x.ate - x.de) * 0.3); r = std::fmin(r, mix(base, x.quanto, suave(lim((hora - x.de) / entra)) * suave(lim((x.ate - hora) / entra)))); }
	return r;
}
double Cena::dura(int k) const { return jogo.praca && final && qual == aco && k == dRaio ? RAIO_NA_PRACA : duracoes(qual, final)[k]; }
double Cena::ale(double x, double y) { return x + jogo.ale() * (y - x); }
bool Cena::sorte(double p) { return jogo.ale() < p; }

Cena::Cena(Partida& J, Lutador& A, Lutador& B) : jogo(J), a(A), v(B)
{
	forcaUlt = a.multDano * (a.transformado() ? jogo.R.transEspecial : 1); // vale como ele entrou: o Marcão abre o 8º Portão no meio da cena
	qual = a.cfg.cena == "tempestade" ? tempestade : a.cfg.cena == "flash" ? flash : a.cfg.cena == "meteoro" ? meteoro : a.cfg.cena == "purgatorio" ? purgatorio : a.cfg.cena == "dragao" ? dragao : a.cfg.cena == "sepulcro" ? (a.transformado() ? agulha : sepulcro) : a.cfg.cena == "pescoco" ? pescoco : aco;
	// sem transformação, se a tempestade fosse acabar com a luta, sai o Olhar Negro no lugar dela; transformado, o especial é sempre o Tengai Shinsei
	if (qual == tempestade && a.transformado()) { qual = tengai; temVoz = false; }
	if (qual == purgatorio && a.transformado()) qual = alvorada; // com o Sol Carmesim aceso, o do Mario é a Alvorada Escarlate
	if (qual == pescoco && a.soberano()) qual = aco; // transformado, o Dedos usa a Fúria de Aço, que acaba no Fim do Mundo
	if (qual == pescoco && !a.semEscolha()) { qual = aviso; temVoz = false; } // e, com o rival ainda inteiro, ele só avisa: o Sem Escolha fica para quando não há mais volta
	if (qual == tempestade && jogo.decide(&a) && v.vida - resto() <= 1) { qual = olhar_; final = true; temVoz = false; }
	dir.set(a.d3.x, 0, a.d3.z); if (dir.tam2() < 0.01) dir = a.dir; dir.normaliza();
	{ const V era = a.pos; jogo.chaoFirme(a.pos, 3); v.pos += a.pos - era; jogo.paraRua(v.pos); jogo.chaoFirme(v.pos, 1.5); } // as cenas contam o chão em zero: ninguém começa dentro de uma cratera antiga
	for (Lutador* q : { &a, &v }) { q->pararRaio(); q->sopro.reset(); q->palma.reset(); q->brasas.clear(); q->muda(Est::cine); q->vel = V(); q->dashing = false; q->congelouAgora = false; }
	// no Final Flash a fala termina em "Final..." bem na hora do "FLASH!", então começa mais tarde conforme a duração da gravação
	vozEm = 0; if (qual == flash) vozEm = std::fmax(0.0, durasDeVerdade(flash, 4) - jogo.saida.duracaoFala(a.lado, "especial_acerto") - 0.08); if (qual == aco) batidaEm = durasDeVerdade(aco, 6) + 0.65; // e o que a imagem fica parada nos golpes
	if (qual == pescoco) batidaEm = durasDeVerdade(pescoco, pQuebra) + Cena::ESTALA + 0.14; // o estalo e o que a imagem fica parada no soco
	if (qual == pescoco) vozEm = 0.25; /* uma fala só: "Você não me deixou escolher", do soco até a concentração */ if (qual == aco) temVoz = false; // a que ele disse ao ativar ainda está no ar; a próxima voz é o grito do raio
	if (qual == aviso) batidaEm = durasDeVerdade(aviso, aImpacto) + CHEGA + 0.26; // e o que a imagem fica parada nos dois golpes
	if (qual == purgatorio) { vozEm = durasDeVerdade(purgatorio, 5); batidaEm = durasDeVerdade(purgatorio, 6) + 0.55; }
	if (qual == alvorada) { vozEm = durasDeVerdade(alvorada, 4) + 0.5; batidaEm = durasDeVerdade(alvorada, 6) + 0.55; }
	if (qual == sepulcro) { vozEm = durasDeVerdade(sepulcro, 3) + 0.25; batidaEm = durasDeVerdade(sepulcro, 5) + 1.4; } if (qual == agulha) { vozEm = durasDeVerdade(agulha, 3) + 0.3; batidaEm = durasDeVerdade(agulha, 5) + 0.15; }
	if (qual == tempestade) vozEm = jogo.saida.restaFala(a.lado) + 0.12;
	if (qual == dragao)
	{
		temVoz = false; // falas disparadas nos momentos exatos de iniDragao/passoDragao
		if (a.portao >= 2) { pulouTrans = true; i = 1; relogio = relogioAntes = 4.0; } // Condição 2: 8º Portão já aberto -> pula transformação e vai direto ao Night Guy!
		batidaEm = durasDeVerdade(dragao, 6) - (pulouTrans ? durasDeVerdade(dragao, 2) : 0.0);
	}
	prox(); cam.posAntes = cam.pos; cam.olhaAntes = cam.olha;
}
void Cena::prox()
{
	i++; t = 0; const auto& D = duracoes(qual, final);
	// o golpe que decide a luta troca o último trecho pela cena final. No Dedos são os dois últimos: em vez de cavar o poço, o raio já sai para atravessar o planeta
	if (!final && i == static_cast<int>(D.size()) - (qual == aco ? 2 : 1) && vaiAcabar()) { final = true; i = 0; relogio = relogioAntes = 0; }
	while (cortado(qual, final, i)) { relogio += duracoes(qual, final)[i++]; relogioAntes = relogio; } // a animação gravada pula junto
	if (i >= static_cast<int>(duracoes(qual, final).size())) { fim(); return; }
	viraLado(); lado.normaliza(); ini();
}
void Cena::passo(double dt)
{
	const double dur = dura(i); cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; cam.rolaAntes = cam.rola; feraAntes = fera; ruinaAntes = ruina; esferaAntes = esfera; planetaAntes = planeta; for (int x = 0; x < 3; x++) meteorosAntes[x] = meteoros[x]; for (int x = 0; x < MUNDOS; x++) mundosAntes[x] = mundos[x]; massaAntes = massa; ferroAntes = ferro; subida.antes = subida.altura; relogioAntes = relogio; const double nele = noClipe(qual, final, i); relogio += nele <= 0 ? dt : dur == RAIO_NA_PRACA ? dt * nele * (t < ALTO ? 1 / duracoes(qual, final)[i] : (1 - ALTO / duracoes(qual, final)[i]) / (dur - ALTO)) : dt * nele / dur; /* de perto, o clipe anda como na ilha */ brilhoOlhos.quem = -1; const double andou = dt / ritmo(); t += dt; const bool pendente = cam.corte; cam.corte = false; // a câmera pode ainda não ter visto o corte do passo anterior
	if (temVoz && (vozEm -= andou) <= 0) { temVoz = false; fala(qual == pescoco ? "escolha" : "especial_acerto"); }
	if ((qual == aco || qual == tengai) && jogo.praca && espaco == Espaco::nenhum && !subida.ativo && !jogo.lava.ativo) jogo.passoPredios(dt * ritmoDaQueda()); // os que ele derrubou continuam caindo
	espada[a.lado].fora = espada[a.lado].risca = false; quadro(std::fmin(1.0, t / dur), dt);
	for (Lutador* q : { &a, &v }) { q->t += dt; q->tRajada += dt; q->brilhoHit -= dt; q->pos.y = std::fmax(q == &v && ruina.viva ? -ruina.fundura() : 0.0, q->pos.y); } // só quem apanha entra no buraco
	v.tCombo = 1; if (t >= dur) { prox(); if (!acabou && (qual == meteoro || qual == tengai || qual == aviso)) quadro(0, 0); } // esta cena vai e volta do espaço: a câmera muda junto com o cenário, no mesmo passo
	if (cam.corte) { cam.posAntes = cam.pos; cam.olhaAntes = cam.olha; cam.rolaAntes = cam.rola; ruinaAntes = ruina; esferaAntes = esfera; planetaAntes = planeta; massaAntes = massa; ferroAntes = ferro; subida.antes = subida.altura; for (int x = 0; x < 3; x++) meteorosAntes[x] = meteoros[x]; for (int x = 0; x < MUNDOS; x++) mundosAntes[x] = mundos[x]; } else cam.corte = pendente;
}
void Cena::fim()
{
	acabou = true; apaga(); fera.visivel = false; guarda();
	a.invul = 0.5; a.muda(Est::livre); v.muda(Est::caido); v.comboTomado = 0; a.perseg = 0; jogo.paraRua(a.pos); jogo.paraRua(v.pos);
	for (Lutador* q : { &a, &v }) { const double chao = jogo.pisoEm(no(q->pos, 0)); q->piso = chao; q->pos.y = q->pos.y < 0.3 ? chao : std::fmax(chao, q->pos.y); q->vel = V(); }
	if (matou && !jogo.treino) { v.vida = 0; jogo.nocaute(&v, &a); }
}
void Cena::ini() { if (qual == alvorada) iniAlvorada(); else if (qual == sepulcro) iniSepulcro(); else if (qual == agulha) iniAgulha(); else if (qual == pescoco) iniPescoco(); else if (qual == aviso) iniAviso(); else if (qual == dragao) iniDragao(); else if (final) iniFinal(); else if (qual == tempestade) iniTempestade(); else if (qual == aco) iniAco(); else if (qual == meteoro) iniMeteoro(); else if (qual == tengai) iniTengai(); else if (qual == purgatorio) iniPurgatorio(); else iniFlash(); }
void Cena::quadro(double k, double dt) { if (qual == alvorada) passoAlvorada(k, dt); else if (qual == sepulcro) passoSepulcro(k, dt); else if (qual == agulha) passoAgulha(k, dt); else if (qual == pescoco) passoPescoco(k, dt); else if (qual == aviso) passoAviso(k, dt); else if (qual == dragao) passoDragao(k, dt); else if (final) passoFinal(k, dt); else if (qual == tempestade) passoTempestade(k, dt); else if (qual == aco) passoAco(k, dt); else if (qual == meteoro) passoMeteoro(k, dt); else if (qual == tengai) passoTengai(k, dt); else if (qual == purgatorio) passoPurgatorio(k, dt); else passoFlash(k, dt); }

/* ---------- ferramentas ---------- */
/** vira para o lado com mais chão pela frente */
void Cena::encara(double longe_)
{
	if (jogo.praca) // na praça, para a rua que tem mais chão pela frente
	{
		jogo.paraRua(a.pos); const Dados::Muro& M = jogo.muro; double melhor = M.ate(a.pos, dir, longe_, 2); if (melhor >= longe_) return; const V era = dir;
		for (int i = 1; i < 24; i++) { const double g = i * 0.2617994; const V d(era.x * std::cos(g) - era.z * std::sin(g), 0, era.x * std::sin(g) + era.z * std::cos(g)); if (const double q = M.ate(a.pos, d, longe_, 2); q > melhor + 1) { melhor = q; dir = d; } }
		viraLado(); v.pos = soma(a.pos, dir, 1.05); return;
	}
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
	const double tudo = jogo.R.ultDano * forcaUlt; fere(std::fmin(q * pesoDosGolpes(qual) * forcaUlt, std::fmax(0.0, tudo * 0.88 - dado)));
}
double Cena::resto() const { return std::fmax(0.0, jogo.R.ultDano * forcaUlt - dado); }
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
	for (const double d : dist) { if (k >= us.size()) break; Pedra* q = us[k++]; const V p = soma(o, dir, d); q->x = p.x; q->z = p.z; q->viva = true; q->rocha.reset(); q->h = jogo.deFabrica()[q - jogo.pedras.data()].h; l.push_back({ q, d }); }
	return l;
}
/* ---------- a Praça Sete no Ultimate do Dedos transformado ---------- */
/** procura as três tomadas na praça como ela está agora: prédio que já caiu não serve. Se faltar uma, fica vazio e a cena corre pela rua */
void Cena::escolherPredios()
{
	varadas.clear(); if (!jogo.praca) return; const Dados::Muro& M = jogo.muro; const V o = no(a.pos, 0);
	/** a s metros de q na direção d há uma fachada alta, em pé e de frente? Devolve o prédio, ou -1; reto: quanto ela está de frente, de 0 a 1 */
	auto fachada = [&](const V& q, const V& d, double s, double& reto) { const V m = soma(q, d, s); const int k = jogo.predioEm(m, 3); if (k < 0 || jogo.predios[k].tCai >= 0 || jogo.D.predios[k].alto < 15) return -1; reto = -M.sai(m.x, m.z).ponto(d); return reto < 0.72 ? -1 : k; };
	auto rumo = [](int k, int de_) { const double g = k * 6.283185307179586 / de_; return V(std::sin(g), 0, std::cos(g)); };
	auto alto_ = [&](int k) { return std::fmin(80.0, jogo.D.predios[k].alto) * 0.3; };
	Varada um, dois, tres; double nota1 = -1e9, nota2 = -1e9, nota3 = -1e9;
	for (int k = 0; k < 96; k++) // 1: do lugar em que ele está até a fachada
	{
		const V d = rumo(k, 96); const double s = M.ate(o, d, 66, 0); double reto = 0; if (s < 13 || s > 65) continue; const int q = fachada(o, d, s, reto); if (q < 0) continue;
		const double nota = reto * 40 + alto_(q) - std::fabs(s - 26) * 0.9 - (M.ate(o, -d, 9, 1) < 9 ? 30 : 0); if (nota > nota1) { nota1 = nota; um = { q, -1, o, d, s, 1 }; }
	}
	if (um.entra < 0) return;
	for (int z = -17; z <= 17; z++) for (int x = -17; x <= 17; x++) // 2: uma rua com prédio dos dois lados
	{
		const V c(x * 6.0, 0, z * 6.0); if (const double f = M.em(c.x, c.z); f < 5 || f > 17) continue;
		for (int k = 0; k < 24; k++)
		{
			const V d = rumo(k, 24); const double s0 = M.ate(c, -d, 28, 0), s1 = M.ate(c, d, 28, 0), larg = s0 + s1; if (s0 >= 28 || s1 >= 28 || larg < 13 || larg > 30) continue;
			double r0 = 0, r1 = 0; const int sai = fachada(c, -d, s0, r0), entra = fachada(c, d, s1, r1); if (sai < 0 || entra < 0 || sai == entra || entra == um.entra) continue;
			const V p = soma(c, d, -s0), meio = soma(p, d, larg * 0.5), l = d.cruz(V(0, 1, 0)); const double la = M.ate(meio, l, 16, 1.5), lb = M.ate(meio, -l, 16, 1.5); if (std::fmax(la, lb) < 10) continue;
			const double nota = (r0 + r1) * 40 + alto_(sai) + alto_(entra) - std::fabs(larg - 20) + (sai == um.entra ? 8 : 0); if (nota > nota2) { nota2 = nota; dois = { entra, sai, p, d, larg, la >= lb ? 1.0 : -1.0 }; }
		}
	}
	if (dois.entra < 0) return;
	for (int z = -3; z <= 3; z++) for (int x = -3; x <= 3; x++) for (int k = 0; k < 48; k++) // 3: a fachada que dá para a praça, com chão livre para o que ainda vem: ele arrasta, joga e solta o raio
	{
		const V c(x * 7.0, 0, z * 7.0), d = rumo(k, 48); if (M.em(c.x, c.z) < 3) continue; const double s = M.ate(c, -d, 60, 0); if (s >= 60) continue; double reto = 0; const int q = fachada(c, -d, s, reto); if (q < 0 || q == um.entra || q == dois.entra) continue;
		const V w = soma(c, d, -s); if (soma(w, d, 24).tam() > 44 || soma(w, d, 63).tam() > 44 || M.ate(soma(w, d, 4), d, 72, 1.5) < 72) continue; bool livre = true; for (const Pedra& p : jogo.pedras) if (p.viva) { const V r(p.x - w.x, 0, p.z - w.z); const double f = r.ponto(d); if (f > -2 && f < 76 && (r - d * f).tam() < p.r + 4) livre = false; }
		const double nota = reto * 40 + alto_(q) + (livre ? 25 : 0); if (nota > nota3) { nota3 = nota; tres = { -1, q, w, d, 0, 1 }; }
	}
	if (tres.sai >= 0) varadas = { um, dois, tres };
}
void Cena::vararPredios()
{
	constexpr double T1 = 0.85, T2 = 1.7, BATE = 0.5, VEL = 48; const int nn = t < T1 ? 0 : t < T2 ? 1 : 2; const bool troca = nn != ang; ang = nn; const Varada& q = varadas[nn]; const double u = t - (nn == 2 ? T2 : nn ? T1 : 0);
	dir = q.dir; viraLado(); lado.normaliza(); double x, y; // x: metros desde q.p
	if (!nn) { const double f = u / BATE; x = f < 1 ? q.s * (f * f * 0.35 + f * 0.65) : q.s + (u - BATE) * VEL; y = mix(y0, 5.5, suave(lim(f))); } else if (nn == 1) { x = -5 + VEL * u; y = 8 - 1.5 * u; } else { x = -5 + 34 * u; y = mix(6.5, 3.2, suave(lim(u / 0.75))); }
	a.pos = soma(q.p, dir, x); a.pos.y = y; v.pos = soma(a.pos, dir, 1.1); olhar(a, dir); olhar(v, -dir); tocar("voo"); const bool fora = (!nn || x > -2) && (nn == 2 || x < q.s + 2); visivel[0] = visivel[1] = fora; // lá dentro ninguém os vê
	if (fora) for (int k = 0; k < 3; k++) { const V p{ a.pos.x + ale(-1, 1), a.pos.y + ale(0, 2), a.pos.z + ale(-1, 1) }; brilho(p, dir * -26, "#dfeaff", 0.1, 0.25); }
	/** a parede a onde metros de q.p vai embora: um rombo grande, outros em volta, os vidros da fachada e a nuvem de concreto */
	auto fura = [&](double onde, int k, bool pesa)
	{
		V m = soma(q.p, dir, onde); const V n_ = jogo.muro.sai(m.x, m.z), l = n_.cruz(V(0, 1, 0)); m.y = y + 1; auto& e = jogo.predios[k]; e.dano = std::fmax(e.dano, jogo.D.predios[k].aguenta() * 0.75); // fica rachado: na luta, cai com pouco
		jogo.baterPredio(m, n_, 3.4, 0.3); for (int j = 0; j < 3; j++) { V r = m + l * ((j - 1) * 4.2 + ale(-0.8, 0.8)); r.y = std::fmax(1.5, m.y + ale(-3, 6)); jogo.baterPredio(r, n_, ale(1, 1.8), 0.1); }
		jogo.saida.efeito(Fx::Vidros, m, m + n_, {}, 14, 0); explosao(m + n_ * 1.5, "#ffd9a0", 3.2); onda(m, "#ffffff", 11, 0.45); pedra(m + n_, 30, 2.4, 17); poRasteiro(no(m + n_ * 3, 0), 10, 1.5, "#8f8c86");
		for (int j = 0; j < 8; j++) poeira(m + n_ + l * ale(-3, 3), n_ * ale(3, 13) + V(0, ale(-1, 4), 0), "#a9a49a", ale(1.6, 3), ale(1.2, 2.2), 1.9, 0.7);
		tocar("gelo"); tocar("punho_forte"); if (!pesa) return; tocar("explosao"); jogo.tremor = 1; dano(30); jogo.congelar(0.09); clarao(0.3);
	};
	if (!nn && x >= q.s && !(varou & 1)) { varou |= 1; fura(q.s, q.entra, true); }
	if (nn == 1 && x >= 0 && !(varou & 2)) { varou |= 2; fura(0, q.sai, false); }
	if (nn == 1 && x >= q.s && !(varou & 4)) { varou |= 4; fura(q.s, q.entra, true); }
	if (nn == 2 && x >= 0 && !(varou & 8)) { varou |= 8; fura(0, q.sai, true); }
	if (!nn) { cam.pos = soma(soma(q.p, dir, std::fmin(x - 6.5, q.s - 10) - 6 * std::fmax(0.0, u - BATE)), lado, 2.8); cam.pos.y = y + 1.7; cam.olha = soma(q.p, dir, std::fmin(x, q.s)); cam.olha.y = y + 1; cam.fov = 70; cam.k = 18; } // atrás dele: a fachada cresce até o choque
	else if (nn == 1) { const double cabe = jogo.muro.ate(soma(q.p, dir, q.s * 0.5), lado * q.l, 15, 1.5); cam.pos = soma(soma(q.p, dir, q.s * 0.5), lado, q.l * std::fmin(14.0, cabe)); cam.pos.y = 2.2; cam.olha = soma(q.p, dir, lim(x / q.s) * q.s); cam.olha.y = y + 0.5; cam.fov = 66; cam.k = 30; } // do meio da rua, eles passam de um prédio para o outro
	else { cam.pos = soma(soma(q.p, dir, std::fmax(7.0, x + 8)), lado, 2.8); cam.pos.y = y + 0.4; cam.olha = a.pos; cam.olha.y += 1; cam.fov = 60; cam.k = 18; } // de frente: a parede estoura e eles vêm para cima da câmera
	corta(troca);
}
double Cena::frente() const { return t < CEU ? mix(6, 96, std::pow(lim((t - ALTO) / (CEU - ALTO)), 0.8)) : mix(96, 240, lim((t - CEU) / (RAIO_NA_PRACA - CEU - 1))); }
/** alcance negativo: só escolhe de onde se vê. Depois, cada prédio que a frente alcança estoura e desaba */
void Cena::levarCidade(double alcance)
{
	if (alcance < 0)
	{
		double melhor = -1; for (int k = 0; k < 72; k++) { const double g = k * 0.0872665; const V d(std::sin(g), 0, std::cos(g)); if (const double s = jogo.muro.ate(p0, d, 112, 4); s > melhor) { melhor = s; rua = soma(p0, d, s); } } rua.y = 15; // a rua mais comprida a partir do raio: os prédios dos dois lados caem na direção da câmera
		double menos = 1e18; for (int k = 0; k < 24; k++) { const double g = k * 0.2617994; const V d(std::sin(g), 0, std::cos(g)); double tapa = 0; for (size_t i_ = 0; i_ < jogo.predios.size(); i_++) { const Predio& q = jogo.D.predios[i_]; const V r(q.x - p0.x, 0, q.z - p0.z); const double f = r.ponto(d); if (f > 0 && f < 110 && (r - d * f).tam() < q.raio + 10) tapa += std::fmax(0.0, q.alto - f * 0.75); } if (tapa < menos) { menos = tapa; doAlto = d; } } // do lado em que nenhum prédio alto tampa o pé do raio
		return;
	}
	for (Pedra& p : jogo.pedras) if (p.viva && hipo(p.x - p0.x, p.z - p0.z) < alcance) jogo.quebrar(p); // o Pirulito vai junto
	for (size_t k = 0; k < jogo.predios.size(); k++)
	{
		auto& e = jogo.predios[k]; const Predio& q = jogo.D.predios[k]; if (static_cast<int>(k) == torre || e.tCai >= 0 || hipo(q.x - p0.x, q.z - p0.z) - q.raio > alcance || q.fora(p0.x, p0.z) > alcance) continue;
		V d(q.x - p0.x, 0, q.z - p0.z); const double longe_ = d.tam(); d.normaliza(); double s = std::fmax(0.0, longe_ - q.raio); while (s < longe_ && q.fora(p0.x + d.x * s, p0.z + d.z * s) > 0.3) s += 0.8; V m = soma(p0, d, s); m.y = std::fmin(q.alto * 0.6, ale(6, 30)); // a parede virada para o raio
		jogo.baterPredio(m, -d, 3.4, 1); explosao(m - d * 2, qual != tengai && sorte(0.5) ? a.cfg.corRaio : "#ffb27a", 6 + std::fmin(7.0, q.alto * 0.08)); detritos(no(m, 0), no(m, 0), LAVA, 2, 7);
		e.lado = d; jogo.derrubarPredio(static_cast<int>(k));
	}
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
	guarda(); ruina = Ruina(); ruina.viva = true; ruina.a = no(p, 0); ruina.b = no(q, 0); ruina.cor = brasa.cor = cor; ruina.regiao = regiao; ruina.semente = ale(0, 30); brasa.onde = no((p + q) * 0.5, 0); tickR = 0; vez = 0;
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
		jogo.paraRua(v.pos, 70); alto = v.pos; a.pos = soma(v.pos, dir, -15); a.pos.y = 0; jogo.paraRua(a.pos); if (Pedra* q = jogo.pedraEm(a.pos, 1)) jogo.quebrar(*q);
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
		ceuFecha(1, 5 + t); const bool guarda = t > 0.95; if (t < 0.67) corteEspada(false, 0.6); /* a lâmina leva um instante para correr até o fundo da bainha (FDKGuarda::Curta) */ a.aura = 0.1; if (guarda && !foi) { foi = true; tocar("clique"); faiscas(a.corpo->cabo(), cor, 0.4, 3, 0.012); }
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
		cam.k = 8; if (costas != longeE) corta(); longeE = costas; break;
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
		a.pos.y = v.pos.y = std::fmax(1.4, v.pos.y); a.pos = soma(v.pos, dir, -1.05); escolherPredios(); if (varadas.empty()) encara(100); else { dir = varadas[0].dir; viraLado(); lado.normaliza(); v.pos = soma(a.pos, dir, 1.05); } olhar(a, dir); olhar(v, -dir); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.5); break;
	case 1: p0 = a.pos; y0 = a.pos.y; ang = -1; varou = 0; pedras.clear(); if (varadas.empty()) pedras = pedrasNoCaminho(a.pos, { 26, 50, 78 }); tocar("barreira_forte"); onda(a.meio(), "#ffffff", 9, 0.6); explosao(a.meio(), "#ffffff", 2.4); po(a.pos, 5); clarao(0.6); break;
	case 2: // recua a chegada, escondido pelo corte da câmera, até caber na parte plana da ilha tudo o que ainda vai se abrir
		visivel[0] = visivel[1] = true; p0 = a.pos; if (!varadas.empty()) { const int q = varadas[2].sai; jogo.predios[q].lado = -dir; jogo.derrubarPredio(q); tocar("estrondo"); } // o último prédio desaba atrás dele
		else for (int x = 0; x < 110 && no(soma(p0, dir, 57), 0).tam() > 84; x++) p0.soma(dir, -1);
		a.pos = p0; v.pos = no(soma(p0, dir, 1.35), v.pos.y); bateu = false; break;
	case 3: p0 = v.pos; tocar("decola_forte"); bate(v.pos, 1.2, 0.08); dano(25); onda(v.pos, "#ffffff", 6, 0.4); marcar(v.pos, 4); a1 = a.pos; break;
	case 4: caiu = false; v.pos.y = 0; limparPerto(soma(v.pos, dir, 8), 22); alvoRaio = v.meio(); tocar("carga"); break; // olhos acendem
	case 5: fala("especial_grito"); tocar("olhos_maxabre"); clarao(0.9); jogo.tremor = 1; p0 = v.pos; tick = 0; va = v.pos - a.pos; va.y = 0; va.normaliza(); a1 = a.pos; y0 = a.pos.y; ang2 = -99; break;
	case 6:
	{
		const V c = epicentro(), m = no(c, 1); apaga(); arremata(); quadroForte(m); clarao(1.3); explosao(m, a.cfg.corRaio, 13); explosao(m, "#ffb27a", 9); explosao(m, "#ffffff", 6); pedra(m, 60, 3, 22); po(c, 9); onda(c, "#ffffff", 26, 0.8); jogo.tremor = 1.4; marcar(c, 7, "#2c1810"); tocar("explosao"); quebrarPerto(16); p0 = a.pos;
		// o poço estoura: a coluna de lava traz o rival de volta à superfície
		geiser(c, 36, 5.5, LAVA); detritos(c, c, LAVA, 1.7, 28); poRasteiro(c, 22, 1.6); fumaceira(c, 5, 2.4); caiu = false; de = v.pos; ate = soma(c, va, 12.5); jogo.paraRua(ate, 84); break;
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
	case 1: // estrondo sônico e travessia das montanhas; na praça, dos prédios
	{
		if (!varadas.empty()) { vararPredios(); break; }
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
		const double q = std::fmin(1.0, k * 4), d = 34 * (1 - (1 - k) * (1 - k)); a.pos = soma(p0, dir, d * 0.7); jogo.paraRua(a.pos, 92); a.pos.y = mix(p0.y, 0.55, q); v.pos = soma(a.pos, dir, 0.75); v.pos.y = std::fmax(0.0, a.pos.y - 0.5); olhar(v, -dir); if (Pedra* x = jogo.pedraEm(v.pos, 0.6)) jogo.quebrar(*x);
		if (q >= 1)
		{
			if (!bateu) { bateu = true; bate(v.pos, 1.6, 0.1); dano(45); explosao(v.pos, "#ffcf8a", 1.8); tocar("explosao"); clarao(0.15); }
			if (k < 0.9) { po(v.pos, 1.6); pedra(v.pos, 4, 0.7, 9 * (1.2 - k)); marcar(v.pos, 1.5 + jogo.ale() * 0.6); tremor(0.7 * (1 - k)); }
		}
		filma(a.pos, 5.2 - k * 2.4, 3.2, 0.5, 0.4, 58, 12, t < 0.03); break;
	}
	case 3: // arranca do chão e joga para longe
	{
		const double s = 1 - (1 - k) * (1 - k); v.pos = soma(p0, dir, 15 * s); jogo.paraRua(v.pos, 96); v.pos.y = std::sin(std::fmin(1.0, k * 1.05) * 3.14159265358979323846) * 11; a.pos = a1; a.pos.y = mix(0, 7.5, suave(k)); olhar(a, dir); olhar(v, -dir);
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
		if ((tick -= dt) <= 0) { tick = 0.2; dano(13); } tocar("olhos_max_fundo"); /* todo passo: se parar de ser pedido, o laço corta e recomeça de outro ponto */ const bool troca = nn != ang2; ang2 = nn;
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
		cam.k = 6; if (longe_ != longeE) corta(); longeE = longe_; break;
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
		detritos(c, c, GELIDA, 1.4, 14); poRasteiro(c, 20, 1.5); vez = 0; caiu = false; de = v.pos; ate = soma(c, dir, 10); jogo.paraRua(ate, 84); break;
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
		const double some = std::fmin(1.0, (2.7 - t) * 6); maos(rOrig, 0.3); v.pos = soma(p0, dir, 13 * suave(k)); jogo.paraRua(v.pos, 84);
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
		cam.k = 9; if (longe_ != longeE) corta(); longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- Raff: crava o rival no chão, gira com ele pelos braços e o arremessa para o espaço, joga da Terra uma esfera que o acerta em órbita, e ele volta em chamas: o meteoro é ele. Só existe aqui, não veio do original ---------- */
namespace
{
constexpr double GIGANTE = 130, DOESPACO = 8.5, ESFERA = 14;                      // raio da esfera pronta em cima da mão dele, maior que a ilha, que tem 90; vista do espaço, perto da Terra, que lá tem 60; e quando chega no rival
const V ILHA = [] { V d(-0.30, -0.16, 0.94); return d.normaliza(); }();           // de que lado da Terra, vista do espaço, fica a ilha
const V ORBITA(1.1, -0.75, 199.5);                                                // onde o rival fica, com a câmera a 205 m do meio da Terra
}
bool Cena::vaiAcabar() const { return qual != dragao && qual != aviso && !(qual == tempestade && !a.transformado()) && jogo.decide(&a) && v.vida - resto() <= 1; }
/** corta para o espaço, com o rival em frente à Terra, ou volta para o chão, onde só o Raff aparece */
void Cena::orbita(bool sim)
{
	espaco = sim ? Espaco::terra : Espaco::nenhum; centro = longe(); luzPropria = sim; sol = 2; luzCeu = 1.1; visivel[a.lado] = !sim; visivel[v.lado] = sim; esfera.ativo = massa.ativo = false; nublado = 0; cam.corte = true; tick = 0;
	if (sim) { v.pos = longe() + ORBITA; V d = ILHA * RT - ORBITA; olhar(v, d); } else { v.pos = no(p0, 0); olhar(a, dir); }
}
void Cena::segura(double r, double dt)
{
	const V mao = a.corpo->mao(true) + V(0, 0.55, 0); const double u = lim(r / GIGANTE); const V fundo = mao + V(0, 1.5 + r * 0.05, 0); bolona(fundo + V(0, r, 0), r, 0.12); esfera = { true, mao, 0.4 + 0.04 * std::sin(t * 40) };
	luzPropria = true; sol = 2.3 - 1.75 * u; luzCeu = 1.35 - 0.75 * u; ceuFecha(0.6 * u, relogio); brasa.cor = VERDE; brasa.onde = no(p0, 0); brasa.forca = 0.6 + 0.4 * u; a.aura = 1; tremor(0.25 + 0.35 * u);
	for (int x = 0; x < 5; x++) { const double an = ale(0, 6.28), d = ale(3, 20 + 70 * u); const V p(p0.x + std::cos(an) * d, ale(0, 3), p0.z + std::sin(an) * d); brilho(p, (massa.p - p) * (0.5 / std::fmax(1.0, r * 0.03)), x % 2 ? VERDE : "#d8ffc4", 0.12 + 0.3 * u, 0.8); } // a ilha inteira solta energia para dentro dela
	if ((tick -= dt) > 0) return;
	tick = 0.15; const double g = ale(0, 6.28), d = ale(0.05, 0.3) * r; V ate_(fundo.x + std::cos(g) * d, 0, fundo.z + std::sin(g) * d); ate_.y = massa.p.y - std::sqrt(std::fmax(0.0, r * r - d * d)); relampago(mao, ate_, a.cfg.corRaio, 0.12 + 0.2 * u, 0.22, 0.8 + 2 * u);
	const double an = ale(0, 6.28), e = ale(3, 12 + 40 * u); const V chao_(p0.x + std::cos(an) * e, 0, p0.z + std::sin(an) * e); pedra(chao_, 5, 1.6, 13); if (vez++ % 3 == 0) { tocar("ki"); tocar("tremor"); poRasteiro(p0, 10 + 26 * u, 1); onda(no(p0, 0.6), a.cfg.corRaio, 10 + 50 * u, 0.7); }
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
		orbita(false); visivel[v.lado] = true; V c = soma(p0, dir, 17); jogo.paraRua(c, 74); if ((c - p0).tam() < 12) c = soma(p0, dir, -17); c.y = 0; ate = c; limparPerto(c, 24); V d = c - p0; olhar(a, d); de = c + dir * -60 + lado * 34 + V(0, 120, 0); v.pos = de; olhar(v, dir); bateu = false; longeE = -1; tick = 0; brasa.onde = c; tocar("voo"); break;
	}
	default: break;
	}
}
void Cena::passoMeteoro(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio;
	/** energia que corre para o centro da esfera */
	auto suga = [&](const V& p, double r, int quantas) { for (int x = 0; x < quantas; x++) { V q = solto(); q.normaliza(); const double d = r * 1.3 + 1.2; brilho(soma(p, q, d), q * (-d * 3.6), x % 2 ? cor : "#d8ffc4", 0.07 + r * 0.05, 0.26); } };
	/** a mancha verde na Terra: é a mesma esfera, vista do espaço */
	auto ponto = [&](double r) { bolona(longe() + ILHA * (RT + r * 0.55), r, 0.15); };
	astro.t += dt;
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
			const double u = lim((t - PEGA) / (SOLTA_GIRO - PEGA)), g = 9.42478 * std::pow(u, 2.1), q = suave(lim(t / PEGA)); const V d = dir * std::cos(g) + lado * std::sin(g); olhar(a, d); olhar(v, -d); v.pos = soma(p0, d, mix(0.8, 1.25, q)); v.pos.y = 0.25 * q;
			if (u > 0 && (tick -= dt) <= 0) { tick = 0.16 - 0.08 * u; poRasteiro(p0, 4 + 7 * u, 0.7); onda(no(p0, 0.6 + u), "#ffffff", 3 + 3 * u, 0.25); tocar(vez++ % 2 ? "voo" : "vento"); } tremor(0.1 + 0.4 * u); brilho(v.meio(), d * -2, cor, 0.16, 0.3);
			cam.pos = p0; cam.pos.soma(lado, 5.6).soma(dir, -2.4); cam.pos.y = 1.9 - 0.9 * u; cam.olha = no(p0, 1.15); cam.fov = 58; cam.k = 14; corta(t < 0.03); break;
		}
		const double w = lim((t - SOLTA_GIRO) / (2.3 - SOLTA_GIRO)); // sobe com a câmera em cima dele e a ilha ficando para trás
		if (!foi) { foi = true; dano(26); olhar(v, dir); clarao(0.3); tocar("sonico"); tocar("decola_forte"); onda(no(p0, 0.5), "#ffffff", 13, 0.5); po(p0, 7); pedra(p0, 24, 2, 15); jogo.tremor = 0.9; corta(); }
		v.pos = no(p0, 2.5 + 330 * std::pow(w, 1.5)); v.pos.soma(dir, 3 * w); brilho(v.meio(), V(0, -30, 0) + solto(3), cor, 0.4, 0.4);
		for (int x = 0; x < 3; x++) poeira(v.pos + V(ale(-14, 14), ale(3, 16), ale(-14, 14)), V(0, -20, 0), "#f4f7ff", ale(3, 7), 0.5, 1.5, 0.5); // as nuvens que ele atravessa
		cam.pos = v.pos; cam.pos.soma(dir, -1.5).soma(lado, 1.3); cam.pos.y += 4.4; cam.olha = v.pos; cam.olha.y += 0.9; cam.fov = 74; cam.k = 400; break;
	}
	case 3: // no chão ele junta a energia, até ela ficar maior do que a ilha; do espaço, com o rival boiando na frente, ela é uma mancha verde do tamanho de um país
	{
		constexpr double NASCE = 0.95, CRESCE = 2.2, ALTO = 3.9, CORTE = 5.6;
		if (t < CORTE)
		{
			a.pos = p0; olhar(a, dir); const int nn = t < NASCE ? 0 : t < CRESCE ? 1 : t < ALTO ? 2 : 3; const bool troca = nn != ang; ang = nn;
			if (t < CRESCE)
			{
				const double nasce = suave(lim(t / NASCE)), g = std::pow(suave(lim((t - NASCE) / (CRESCE - NASCE))), 1.3), r = mix(mix(0.04, 0.3, nasce), 6, g); a.aura = 0.6 + 0.4 * g; naPalma(r); suga(esfera.p, r, 3); brasa.forca = 0.6 * g; tremor(0.05 + 0.4 * g);
				if (t > NASCE && !som) { som = true; tocar("flash_maos"); tocar("tremor"); onda(esfera.p, cor, 8, 0.4); }
				if ((tick -= dt) <= 0) { tick = g > 0 ? 0.16 : 0.3; tocar("ki"); onda(esfera.p, cor, r * 1.6 + 0.6, 0.3); poRasteiro(p0, 4 + 6 * g, 0.7); if (g > 0) { V q = solto(); q.normaliza(); faiscas(soma(esfera.p, q, r), cor, 1 + r * 0.4, 3, 0.03 + r * 0.012); const double an = ale(0, 6.28), d = ale(2, 9); pedra(V(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d), 3, 1, 9); } }
				if (!nn) { cam.pos = p0; cam.pos.soma(dir, 1.9 - 0.35 * t).soma(lado, -0.9); cam.pos.y = 1.15; cam.olha = p0; cam.olha.rumo(esfera.p, 0.6); cam.olha.y = 1.95; cam.fov = 48; } // a faísca nasce na palma, com o rosto dele embaixo
				else { cam.pos = p0; cam.pos.soma(dir, 7 + 13 * g).soma(lado, -2.6 - 4 * g); cam.pos.y = 0.4; cam.olha = no(p0, 2.2 + 4.6 * g); cam.fov = 60; } // do chão, de longe: ela já é maior do que ele
				cam.k = 9; corta(troca); break;
			}
			segura(mix(14, GIGANTE, suave(lim((t - CRESCE) / (CORTE - 0.2 - CRESCE)))), dt); if (troca) { clarao(0.4); tocar(nn == 2 ? "decola_forte" : "vento"); tocar("tempestade_explosao"); onda(no(p0, 0.5), cor, 60, 1.1); }
			if (nn == 2) { const double w = (t - CRESCE) / (ALTO - CRESCE); cam.pos = p0; cam.pos.soma(dir, -8 - 3 * w).soma(lado, 3.4); cam.pos.y = 0.7; cam.olha = no(p0, 5 + 5 * w); cam.fov = 74; cam.k = 14; } // rente ao chão, atrás dele: o céu inteiro vira o fundo dela
			else { const double w = suave((t - ALTO) / (CORTE - ALTO)); cam.pos = p0; cam.pos.soma(lado, -260 - 70 * w).soma(dir, -120); cam.pos.y = mix(135, 205, w); cam.olha = no(p0, 95); cam.fov = 62; cam.k = 40; brilho(a.meio(), {}, "#e8ffdc", 5, 0.08); } // do alto: a ilha cabe debaixo dela, e ele é só um ponto de luz
			corta(troca); break;
		}
		if (espaco == Espaco::nenhum) { orbita(true); clarao(0.5); tocar("vento"); jogo.tremor = 0; }
		{
			const double w = lim((t - CORTE) / (7.4 - CORTE)); passoTerra(dt, 0, -1); v.pos = longe() + ORBITA + V(0.35 * w, 0.12 * std::sin(t * 1.6), 0); ponto(mix(3.6, DOESPACO, suave(w))); if ((tick -= dt) <= 0) { tick = 0.3; tocar("ki"); onda(massa.p, cor, 12 + 10 * w, 0.5); }
			cam.pos = longe() + V(0.2 * w, 0, 205.6 - 1.4 * w); cam.olha = longe() + V(-1.5, 0, 0); cam.fov = 45; cam.k = 40; break;
		}
	}
	case 4: // joga para cima; no espaço, por trás do rival, a esfera chega
	{
		constexpr double SOLTA = 0.9, CORTE = 2.1;
		if (t < CORTE)
		{
			a.pos = p0; olhar(a, dir); if (t < SOLTA) { segura(GIGANTE, dt); alto = massa.p; }
			else
			{
				if (!foi) { foi = true; esfera.ativo = false; tocar("blast"); tocar("sonico"); tocar("explosao"); clarao(0.5); onda(no(p0, 0.5), "#ffffff", 150, 1.3); onda(no(p0, 3), cor, 95, 0.9); po(p0, 9); poRasteiro(p0, 40, 1.6); pedra(p0, 40, 2.4, 22); jogo.tremor = 1.2; }
				const double w = (t - SOLTA) / (CORTE - SOLTA); bolona(alto + V(0, 460 * w * w, 0), GIGANTE, 0.2); sol = 0.55 + 1.2 * w; luzCeu = 0.6 + 0.6 * w; ceuFecha(0.6 * (1 - w), relogio); brasa.forca = 1 - 0.5 * w; a.aura = 1; tremor(0.5);
				for (int x = 0; x < 6; x++) { const double an = ale(0, 6.28), d = ale(4, 90); brilho(V(p0.x + std::cos(an) * d, ale(0, 20), p0.z + std::sin(an) * d), V(0, 60 + 120 * w, 0), x % 2 ? cor : "#d8ffc4", ale(0.3, 0.9), 0.7); } // o ar que ela arrasta para cima
			}
			const int nn = t >= SOLTA + 0.3; if (!nn) { cam.pos = p0; cam.pos.soma(dir, -11).soma(lado, 5.5); cam.pos.y = 0.6; cam.olha = no(p0, 10 + 14 * lim((t - SOLTA) * 3)); cam.fov = 74; cam.k = 14; }
			else { const double w = (t - SOLTA) / (CORTE - SOLTA); cam.pos = p0; cam.pos.soma(lado, -330).soma(dir, -120); cam.pos.y = 205; cam.olha = no(p0, 95 + 330 * w * w); cam.fov = 62; cam.k = 40; brilho(a.meio(), {}, "#e8ffdc", 5, 0.08); }
			corta(nn != ang); ang = nn; break;
		}
		if (espaco == Espaco::nenhum) { orbita(true); tocar("voo"); }
		{
			const double w = lim((t - CORTE) / (3.6 - CORTE)), u = std::pow(w, 2.4); passoTerra(dt, 0, -1); const V casa_ = longe() + ORBITA + V(0.35, 0.05, 0), solo = longe() + ILHA * (RT + DOESPACO * 0.55); V d = casa_ - solo; d.normaliza(); v.pos = casa_ + solto(0.02) * w;
			V p = solo; p.rumo(soma(casa_ + V(0, 0.95, 0), d, -ESFERA - 0.6), u); bolona(p, mix(DOESPACO, ESFERA, u), 0.15 + 0.35 * u); brilho(p + solto(massa.r), d * -20, cor, 0.8, 0.5); tremor(0.6 * u); if ((tick -= dt) <= 0) { tick = 0.22; tocar("ki"); }
			cam.pos = soma(casa_, d, 3.6) + V(0.9, 1.55, 0); cam.olha = casa_ + V(-0.4, 0.95, 0); cam.olha.soma(d, -4); cam.fov = 58; cam.k = 40; break;
		}
	}
	case 5: // empurra o rival para longe da Terra, meio afundado nela. Se a luta não acaba aqui ela explode, e da ilha se vê o céu inteiro ficar verde
	{
		constexpr double PERTO = 0.75, ESTOURA = 1.5, CORTE = 2;
		if (t < CORTE)
		{
			passoTerra(dt, 0, -1); const double anda = 2 * t + 9 * t * t; V l = va.cruz({ 0, 1, 0 }); l.normaliza();
			if (!bateu) { v.pos = soma(de, va, anda); olhar(v, va); bolona(soma(v.pos + V(0, 0.95, 0), va, -ESFERA + 0.35), ESFERA, 0.5); faiscas(v.meio(), cor, 2.4, 2, 0.05); for (int x = 0; x < 3; x++) { V q = solto(); q.normaliza(); if (q.ponto(va) > 0) brilho(soma(massa.p, q, ESFERA), va * -24, "#d8ffc4", 0.3, 0.5); } tremor(0.7); }
			if (!vira && t >= ESTOURA && !bateu) { bateu = true; p0.y = 0; alto = massa.p; massa.ativo = false; visivel[v.lado] = false; clarao(1.2); tocar("explosao"); tocar("tempestade_explosao"); onda(alto, cor, 110, 1); onda(alto, "#ffffff", 60, 0.7); for (int x = 0; x < 50; x++) brilho(alto, solto(1) * 60, x % 2 ? cor : "#d8ffc4", ale(0.6, 1.8), 0.8); jogo.tremor = 1.3; }
			if (bateu) esfera = { true, alto, ESFERA + 40 * (1 - expo(-(t - ESTOURA) * 6)) };
			const int nn = t >= PERTO; if (!nn) { cam.pos = soma(soma(v.pos, va, 5.6), l, 2.3) + V(0, 1.5, 0); cam.olha = v.pos + V(0, 0.95, 0); cam.fov = 48; cam.k = 400; } // de frente: ele preso numa parede de energia
			else { cam.pos = soma(soma(de, l, -62), va, 6 + anda * 0.4) + V(0, 7, 0); cam.olha = soma(de, va, anda * 0.7 - 8); cam.fov = 55; cam.k = 40; } // de lado: o tamanho dela perto dele
			corta(nn != ang); ang = nn; break;
		}
		if (espaco != Espaco::nenhum) { orbita(false); foi = false; y0 = 0; alto = p0 + dir * -70 + V(0, 170, 0); clarao(0.5); tocar("tremor"); if (!vira) { onda(alto, cor, 150, 1.4); onda(alto, "#ffffff", 80, 0.9); } }
		{
			const double w = lim((t - CORTE) / (3 - CORTE)); a.pos = p0; olhar(a, dir); a.aura = 0.5 + 0.5 * vira; brasa.onde = p0; brasa.forca = 1 - 0.35 * w * !vira; tremor(0.35); if (vira) bolona(alto + V(0, 60 + 240 * w, 0), 52 - 22 * w, 0.2); else esfera = { true, alto, 34 * (1 - 0.7 * w) };
			if (vira) { const double s = lim((t - CORTE - 0.35) / 0.65); if (s > 0 && !foi) { foi = true; tocar("decola_forte"); onda(p0, "#ffffff", 14, 0.5); po(p0, 7); poRasteiro(p0, 14, 1.2); pedra(p0, 26, 2, 15); jogo.tremor = 1; } a.pos.y = 90 * s * s; if (s > 0) brilho(a.meio(), V(0, -24, 0) + solto(3), cor, 0.4, 0.4); } // vai atrás da esfera
			cam.pos = p0; cam.pos.soma(dir, 2.9).soma(lado, 1); cam.pos.y = 0.4; cam.olha = no(a.pos, a.pos.y + 1.75); cam.fov = 62; cam.k = 16; break;
		}
	}
	case 6: // o meteoro é o rival
	{
		constexpr double CAI = 1; const V& c = ate; const int longe_ = t < 1.95; a.pos = p0; a.aura = 0.4; brasa.forca = 0.95;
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
		cam.k = 14; if (longe_ != longeE) corta(); longeE = longe_; break;
	}
	default: break;
	}
}

/* ---------- Boris transformado: Tengai Shinsei. Ele ergue o selo e chama a pedra. Ela vem do espaço, entra queimando na atmosfera e cai sobre o rival, que a segura com as duas mãos. O Boris abre um olho de cada vez, o fogo negro pega no rival e ele carboniza; os braços cedem, a pedra bate e leva tudo em volta. No fim ele contempla o que sobrou, de pé num pedaço dela. Só existe aqui, não veio do original ---------- */
namespace
{
	constexpr double METEORO = 36, NOESPACO = 1.1, NO_AR = 10; // o raio dela: no chão, em metros, é sempre METEORO, e cabe na Praça Sete sem encostar nos prédios (o mais perto do Pirulito está a 40 m); NOESPACO, ao lado da Terra, que na cena do espaço tem 60; NO_AR, na entrada da atmosfera, onde só há ela e o céu
	constexpr double LONGE_DELE = 25, ALTURA = 15, FIM_LONGE = 86, FIM_ALTO = 38, ILHA_LONGE = 62, ILHA_R = 13; // a que distância do rival o Boris fica a cena inteira, debaixo da pedra; de que altura ele desce; de onde ele contempla a cidade; e, na ilha, onde fica o rochedo em que ele pisa e o raio dele
	constexpr double SEGURA = 0.6, ABRE_RIN = 1.05, ABRE_SHA = 1.85, ACENDE = 0.35, ESMAGA = 0.5, TORRE = 2.5, DOALTO = 4.3, DESFAZ = 2.7, DESCE = 3.4; // segundos de cada trecho: a pedra chega às mãos; o olho roxo e o vermelho se abrem; o fogo pega; a pedra toca o chão; o prédio que cai em cima da câmera; a cidade vista do alto; a pedra se desfaz; ele começa a descer
	const V CAINDO(-46, 0, METEORO + 32 + 2.05); // de onde tCai entrega a pedra para tSegura: frente, lado e altura do meio dela
}
/** os lados de quem olha para o lugar da queda, no espaço: n sai do chão, l vai para a esquerda e u para cima */
struct Queda { V n, l, u; Queda(const V& onde) : n(onde), l(-1, 0, 0), u(0, 1, 0) { l.soma(n, n.x).normaliza(); u.soma(n, -n.y).normaliza(); } V em(double alto, double esq, double sobe) const { return soma(soma(n * alto, l, esq), u, sobe); } };
void Cena::deLonge(bool sim)
{
	espaco = sim ? Espaco::terra : Espaco::nenhum; centro = longe(); visivel[0] = visivel[1] = !sim; luzPropria = true; cam.corte = true; jogo.tremor = 0; if (sim) { sol = 2.4; luzCeu = 1.1; ceuFecha(0, relogio); terra.racha = terra.onda = 0; terra.giro = 0.89; } // o giro põe o lugar da queda de frente para a câmera
}
/** põe a pedra, de raio METEORO, em p. O céu da arena é uma bola de uns 900 m: mais longe que isso ela é trazida para perto da câmera e encolhida na mesma proporção, o que na tela dá exatamente no mesmo */
void Cena::pedraEm(const V& p)
{
	auto& m = meteoros[0]; const V r = p - cam.pos; const double f = std::fmin(1.0, 870 / (r.tam() + METEORO)); m.p = cam.pos + r * f; m.r = METEORO * f;
}
void Cena::iniTengai()
{
	switch (i)
	{
	case tInvoca: // tudo acontece no lugar em que o golpe acaba: dali em diante nenhum dos dois muda de lugar
		a.pos.y = v.pos.y = 0; torre = -1;
		if (jogo.praca) // na praça, sempre no Pirulito, que é onde ela cabe, e atravessado na rua mais comprida: é dali que se vê a pedra inteira entre os prédios
		{
			p0 = V(jogo.D.pedrasPraca[0].x, 0, jogo.D.pedrasPraca[0].z); levarCidade(-1); V r = rua - p0; r.y = 0; r.normaliza(); V d(r.z, 0, -r.x); if (d.ponto(dir) < 0) d = -d; dir = d; viraLado(); lado.normaliza(); a.pos = soma(p0, dir, -LONGE_DELE); v.pos = soma(a.pos, dir, 1.05); olhar(a, dir); olhar(v, -dir); escolherTorre();
		}
		else { jogo.paraRua(a.pos, 30); acharEspaco(LONGE_DELE + 6); }
		bate(v.meio(), 1.5, 0.16); dano(35); onda(v.meio(), "#ffffff", 6, 0.45); clarao(0.35); tocar("barreira_forte"); de = v.pos; p0 = soma(a.pos, dir, LONGE_DELE); limparPerto((a.pos + p0) * 0.5, jogo.praca ? 11.5 : 24); bateu = foi = false; break;
	case tEspaco: deLonge(true); meteoros[0] = {}; meteoros[0].ativo = true; meteoros[0].r = NOESPACO; meteoros[0].calor = 0.75; tocar("tengai_espaco"); break;
	case tEntra: // o mesmo céu da subida do Último Aviso, com a câmera em volta da pedra
		ang = -1; deLonge(false); visivel[0] = visivel[1] = false; alto = no(p0, Lutador::ORBITA); subida.ativo = true; subida.altura = subida.antes = 0.9; subida.t = 0; subida.carga = 0; subida.sol = (dir * 0.35 + lado * 0.94).normaliza(); subida.sol.y = -0.19; tocar("tengai_entra"); break;
	case tCai: subida.ativo = false; deLonge(false); v.pos = p0; a.pos = doCentro(-LONGE_DELE, 0, 0); olhar(a, dir); olhar(v, -dir); tick = 0; foi = false; ang = -1; brasa.cor = LAVA; brasa.onde = p0; clarao(0.5); tocar("tengai_queda"); break;
	case tSegura: limparPerto(p0, 44); ang = -1; tick = tickR = 0; vez = 0; bateu = false; break;
	case tOlhos: ang = -1; bateu = foi = false; tick = 0; break;
	case tFogo: ang = -1; tick = 0; foi = caiu = false; break;
	case tBate: ang = -1; bateu = foi = false; tick = 0; tocar("tengai_cede"); break;
	case tContempla: chegaFim(); break;
	default: break;
	}
}
/** o rival debaixo da pedra, com as duas mãos nela; cede: de 0 a 1, quanto os braços dele já dobraram */
void Cena::carrega(double cede, double treme)
{
	v.pos = p0; v.pos.x += ale(-1, 1) * treme; v.pos.y = -0.5; olhar(v, -dir); auto& m = meteoros[0]; m.r = METEORO; m.calor = 1; m.entrada = m.cauda = 0;
	m.p = doCentro(0, 0, METEORO + v.pos.y + 1.95 - 0.55 * suave(lim(cede))) + solto(treme);
}
void Cena::passoTengai(double k, double dt)
{
	auto& m = meteoros[0]; a.aura = 0;
	switch (i)
	{
	case tInvoca: // o golpe joga o rival longe; ele ergue o selo e a câmera sobe com a mão até o céu
	{
		const double u = lim(t / 0.95); v.pos = de; v.pos.rumo(p0, 1 - (1 - u) * (1 - u)); v.pos.y = 5.2 * u * (1 - u); ceuFecha(0.5, t); nuvens = 0;
		if (u >= 1 && !bateu) { bateu = true; if (jogo.praca) { quebrarPerto(6); tocar("entulho"); } /* de costas no Pirulito */ po(v.pos, 3); marcar(v.pos, 2); pedra(v.pos, 8, 0.8, 7); }
		if (t < 0.8) { filma(a.pos, 1.6, 4.4, 1.1, 1.1, 56, 14, t < 0.03); break; }
		if (!foi) { foi = true; tocar("rinnegan"); tocar("puxao_rinnegan"); onda(a.meio(), "#ffffff", 7, 0.5); tremor(0.2); }
		if (sorte(0.4)) { const double g = ale(0, 6.28), r = ale(0.8, 3); poeira(V(a.pos.x + std::cos(g) * r, 0.2, a.pos.z + std::sin(g) * r), V(0, ale(2, 5), 0), "#8d7a6a", 0.2, 0.9, 1, 0.5); }
		const double z = suave(lim((t - 0.8) / 1.2)); cam.pos = soma(soma(a.pos, dir, 2.3), lado, 0.75); cam.pos.y = 1.15 - 0.35 * z; cam.olha = a.pos; cam.olha.y += mix(1.45, 3.6, z * z); cam.fov = 46; cam.k = 60; corta(t < 0.83); break;
	}
	case tEspaco: // uma tomada só: ela entra por trás da câmera, enorme, e vai encolhendo até virar um risco de fogo na beira da Terra
	{
		passoTerra(dt, 0, -1); const Queda q(ondeCai()); const double w = std::pow(lim((t - 0.35) / 2.35), 2.3), alto_ = mix(98.4 - 1.5 * lim(t / 0.9), 1.2, w), junta = std::pow(1 - w, 1.6); const V c = longe(), antes = m.p;
		m.p = c + q.em(RT + alto_, 1.15 * junta - 1.5 * (1 - junta), 1.35 * junta); m.r = NOESPACO; m.giro += dt * 0.22; m.calor = 0.75; if (t > 0) { const V anda = m.p - antes; if (anda.tam2() > 1e-9) m.rumo = anda; } else m.rumo = q.n * -1;
		const double arde = lim((w - 0.80) / 0.2); m.entrada = arde; m.cauda = arde; m.longo = 9; if (arde > 0) for (int x = 0; x < 2; x++) brilho(m.p, q.n * ale(1, 4), "#ffb27a", ale(1.2, 2.4) * arde, 0.12); // de tão longe, o que se vê é a luz
		cam.pos = c + q.em(RT + 100.5 - 1.2 * k, 3.1, -0.2); cam.olha = c + q.em(0, mix(-6, -2, k), mix(12, 4, k)); cam.fov = 50; cam.k = 60; corta(t < 0.03); break;
	}
	case tEntra: // em três tomadas: por trás dela, a beira da Terra lá na frente e o primeiro fogo; de frente, a pedra toda acesa vindo para a câmera; e de longe, um risco de fogo que corta o céu até as nuvens
	{
		constexpr double ATRAS = 1.1, VEM = 2.45, R_ = NO_AR; const int nn = t < ATRAS ? 0 : t < VEM ? 1 : 2; const bool troca = nn != ang; ang = nn; const double z = nn == 0 ? t / ATRAS : nn == 1 ? (t - ATRAS) / (VEM - ATRAS) : (t - VEM) / (3.6 - VEM), s = suave(lim(z));
		const V u = dir * 0.83 + V(0, -0.558, 0), w = dir * 0.558 + V(0, 0.83, 0); subida.t += dt; m.ativo = true; m.r = R_; m.p = alto; m.rumo = u; m.giro += dt * 0.12; m.calor = 0.85; cam.k = 60;
		auto em = [&](double frente_, double l, double sobe) { return alto + (u * frente_ + lado * l + w * sobe) * R_; };
		if (!nn) { subida.altura = mix(0.92, 0.72, z); m.entrada = suave(lim(t / 0.9)) * 0.85; m.cauda = suave(lim((t - 0.1) / 0.9)) * 0.9; m.longo = 10; cam.pos = em(-mix(4.0, 7.4, std::pow(lim(z), 0.7)), 2.5, mix(2.4, 3.1, s)); cam.olha = em(3.4, 0, -0.3); cam.fov = 50; tremor(0.05 + 0.2 * z); }
		else if (nn == 1) { subida.altura = mix(0.72, 0.36, z); m.entrada = m.cauda = 1; m.longo = 17; cam.pos = em(mix(4.3, 1.1, s), mix(2.5, 3.5, s), -mix(1.2, 0.5, s)); cam.olha = em(mix(-0.5, -1.7, s), 0, 0.15); cam.fov = 58; tremor(0.35 + 0.35 * z); }
		else { subida.altura = mix(0.36, 0.06, z); m.entrada = m.cauda = 1; m.longo = 24; cam.pos = em(2, 14.5, 1.2); cam.olha = em(mix(-9.5, -1.5, s), 0, 0.4); cam.fov = 50; tremor(0.25); if (z > 0.6) for (int x = 0; x < 2; x++) poeira(cam.pos + (alto - cam.pos) * ale(0.25, 0.6) + solto(R_ * 3), u * (-R_ * 9), "#cfc8d6", ale(6, 11), 0.5, 1.1, 0.5); } // as primeiras nuvens
		corta(troca); if (t > 0.4) for (int x = 0; x < 3; x++) { V r = solto(); r -= u * r.ponto(u); r.normaliza(); brilho(alto + (r * ale(0.95, 1.2) - u * ale(0, 1)) * R_, u * (-R_ * ale(5, 11)) + r * (R_ * ale(0.1, 0.8)), x ? "#ff7a2a" : "#ffe0b0", R_ * ale(0.02, 0.07), ale(0.4, 0.9)); } // lascas que se soltam e ficam para trás
		break;
	}
	case tCai: // do alto da cidade, a bola de fogo cruza o céu; depois, por trás do rival, ela cresce em cima dele
	{
		constexpr double DE_LONGE = 1.15; const int nn = t < DE_LONGE ? 0 : 1; const bool troca = nn != ang; ang = nn; const double s = suave(k); escurece(mix(0.35, 1, s)); brasa.forca = 0.15 + 0.5 * s; nuvens = 0.12 + 0.75 * s; furo = dir * -(1 - 0.6 * s); tremor(0.08 + 0.55 * k * k);
		if (!nn) { const double z = t / DE_LONGE; if (jogo.praca) { cam.pos = soma(p0, doAlto, 150 - 8 * z); cam.pos.y = 138; cam.olha = doCentro(-330, 0, 190 - 40 * z); } else { cam.pos = doCentro(70, 62, 14); cam.olha = doCentro(-330, 0, 240 - 40 * z); } cam.fov = 66; }
		else { cam.pos = doCentro(2.9 + 0.5 * s, 0.75, 0.5); cam.olha = doCentro(-60, 0, mix(34, 62, s)); cam.fov = 74; }
		cam.k = 60; corta(troca); const V longe_ = doCentro(-1100, 0, 800), perto = doCentro(CAINDO.x, CAINDO.y, CAINDO.z); V p = longe_; p.rumo(perto, std::pow(k, 0.85)); pedraEm(p); m.rumo = perto - longe_; m.giro += dt * 0.08; m.calor = mix(0.8, 1, k); m.entrada = mix(1, 0.55, s); m.cauda = mix(1, 0.55, s); m.longo = 18;
		if (nn) for (int x = 0; x < 2; x++) { const double g = ale(0, 6.28); const V r = lado * std::cos(g) + V(0, 1, 0) * std::sin(g); poeira(soma(m.p, r, m.r * ale(1.1, 1.5)), r * ale(10, 24), x ? "#3a2f45" : "#241a26", ale(3, 8), ale(0.8, 1.4), 1.5, 0.4); } // as nuvens saem da frente
		if (nn && sorte(0.2 + 0.5 * k)) { const V q = doCentro(ale(-9, 5), ale(-8, 8), 0.1); poeira(q, V(0, ale(2, 7), 0), "#8d7a6a", 0.13, 1, 0, 0.8); } // o chão começa a ser puxado para cima
		break;
	}
	case tSegura: // ele segura com as duas mãos; a câmera sai das mãos dele e se afasta até ele sumir debaixo da pedra
	{
		constexpr double AFASTA = 1.25; const double u = std::pow(lim(t / SEGURA), 1.3), g = suave(lim((t - SEGURA) / 2.0)), fundo = 0.35 * g; escurece(1); brasa.forca = 0.55 + 0.35 * k; nuvens = 0.87; furo = dir * -0.4; m.r = METEORO; m.calor = 1; m.entrada = 0.3 * (1 - u); m.cauda = 0.25 * (1 - u);
		if (t >= SEGURA && !bateu)
		{
			bateu = true; dano(30); clarao(0.6); jogo.tremor = 1.4; jogo.congelar(0.08); tocar("tengai_segura"); tocar("punho_forte"); abre(p0, p0, LAVA, 10); onda(doCentro(0, 0, 0.5), "#ffffff", 40, 0.8); onda(doCentro(0, 0, 0.3), "#ffffff", 80, 1.4); poRasteiro(p0, 30, 1.6); pedra(p0, 40, 0.7, 18);
		}
		if (bateu) { ruina.corte = 2.6 + 1.4 * g; ruina.fundo = 0.2 + fundo; ruina.piso = 2 + g; ruina.arranca = 0.5 * suave(lim((t - SEGURA) / 0.6)); ruina.racha = 6 + 30 * g; ruina.acende = lim((t - SEGURA) * 3); ruina.calor = 0.3 + 0.6 * g; ruina.queima = 5 + 14 * g; ruina.queimado = g; }
		v.pos = p0; if (bateu) { v.pos.x += ale(-1, 1) * 0.03; v.pos.y = -0.15 - fundo; } olhar(v, -dir); const double baixo = bateu ? v.pos.y + mix(2.05, 1.95, g) : 2.05;
		m.p = doCentro(CAINDO.x * (1 - u), 0, METEORO + baixo + (CAINDO.z - METEORO - 2.05) * (1 - u)); if (bateu) m.p += solto(0.04); m.giro += dt * (1 - u) * 0.08;
		if (bateu && (tick -= dt) <= 0) { tick = 0.2; dano(10); }
		if (bateu && (tickR -= dt) <= 0) { tickR = 0.2; const double an = ale(0, 6.28); const V rumo(std::cos(an), 0, std::sin(an)); if (vez % 2) brasas(p0, LAVA, 6, 34); else poRasteiro(soma(p0, rumo, ruina.corte + 1), 6, 0.7); if (vez % 4 == 0) onda(doCentro(0, 0, 0.3), "#ffffff", 60, 1.2); vez++; }
		tremor(0.35 + 0.35 * k); const int nn = t < SEGURA + 0.1 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = doCentro(3, 14, 1.7); cam.olha = doCentro(0, 0, 2 + 10 * (1 - u)); cam.fov = 66; cam.k = 14; }
		else
		{
			const double ate = jogo.praca ? std::fmin(104.0, hipo(rua.x - p0.x, rua.z - p0.z)) : 104, s_ = jogo.praca && (rua - p0).ponto(lado) < 0 ? -1 : 1, w = suave(lim((t - AFASTA) / 1.5)), d = 2.7 * std::pow(ate / 2.7, w), perto = v.pos.y + 0.85; cam.pos = doCentro(-d * 0.1, s_ * d * 0.995, perto + 11 * std::pow(d / ate, 1.5)); // recua pela rua, sempre na mesma proporção: ele diminui sem parar
			cam.olha = doCentro(0, 0, mix(v.pos.y + 1.35, 31, std::pow(w, 4))); cam.fov = mix(52, 76, w); cam.k = 60;
		}
		corta(troca); break;
	}
	case tOlhos: // debaixo da pedra, ele leva o selo ao rosto, fecha os olhos e abre um de cada vez: o roxo, que segura a pedra, e o vermelho, que vai acender o fogo. Cada um tem o seu close; no fim, os dois
	{
		constexpr double CLOSE = 0.85, TROCA = 1.68, DOIS = 2.42; const int nn = t < CLOSE ? 0 : t < TROCA ? 1 : t < DOIS ? 2 : 3; const bool troca = nn != ang; ang = nn;
		escurece(nn ? 0.65 : 0.85); brasa.forca = 0.7; carrega(0, 0.03); tremor(nn ? 0.03 : 0.12);
		if (t >= ABRE_RIN && !bateu) { bateu = true; tocar("rinnegan"); tocar("olhos_abre"); clarao(0.12); tremor(0.15); }
		if (t >= ABRE_SHA && !foi) { foi = true; tocar("sharingan"); tocar("olhos_maxabre"); clarao(0.12); tremor(0.15); }
		V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir;
		if (!nn) { const double z = suave(t / CLOSE); cam.pos = soma(soma(a.pos, dir, 1.9 - 0.45 * z), lado, 0.5 - 0.2 * z); cam.pos.y = a.pos.y + 1.42; cam.olha = a.pos; cam.olha.y += 1.52; cam.fov = 38; }
		else if (nn < 3) { const double z = (t - (nn == 1 ? CLOSE : TROCA)) / 0.8; const V o = a.corpo->rosto(nn == 1 ? -1 : 1); cam.pos = soma(o, f, 0.52 - 0.07 * z); cam.olha = o; cam.fov = 11; } // um olho enche a tela
		else { const double z = (t - DOIS) / (3.2 - DOIS); const V o = a.corpo->rosto(0); cam.pos = soma(o, f, 0.66 - 0.16 * z); cam.pos.y -= 0.014; cam.olha = o; cam.olha.y -= 0.014; cam.fov = 19; }
		cam.k = 60; corta(troca); break;
	}
	case tFogo: // basta olhar: o fogo negro pega no rival, que está com as duas mãos ocupadas, e ele começa a carbonizar na hora
	{
		constexpr double PERTO = 0.95, CEDE = 2.75; const int nn = t < PERTO ? 0 : t < CEDE ? 1 : 2; const bool troca = nn != ang; ang = nn; const double cai = lim((t - CEDE) / 0.95);
		escurece(0.65); brasa.forca = 0.8; carrega(cai, foi ? 0.045 : 0.03); tremor(0.2 + 0.5 * cai);
		if (t >= ACENDE && !foi) { foi = true; tick = 0.5; tickR = 0.55; tocar("amaterasu"); tocar("fogao"); tocar("olhos_tiro"); tocar("tengai_carvao"); clarao(0.25); jogo.congelar(0.1); tremor(0.7); dano(30); sofre("agonia"); }
		if (foi) { v.carvao = std::fmax(v.carvao, lim((t - ACENDE) / 2.3)); v.fogoNegro = mix(3, 0.45, suave(lim((t - ACENDE - 0.3) / 0.7))); if ((tick -= dt) <= 0) { tick = 0.45; dano(6); } if ((tickR -= dt) <= 0) { tickR = 0.55; tocar("fogo"); } } // a labareda toma o corpo e logo abaixa: o que se vê é ele virando carvão
		if (nn == 2 && !caiu) { caiu = true; tocar("tengai_racha"); onda(doCentro(0, 0, -0.3), "#ffffff", 40, 0.8); poRasteiro(p0, 14, 1.2); }
		if (!nn) { const double z = t / PERTO; cam.pos = doCentro(-LONGE_DELE - 2.3 + 0.25 * z, 0.34, 1.66); cam.olha = doCentro(0, 0.1, 0.75); cam.fov = 18; } // por cima do ombro dele, com o rival acendendo lá na frente
		else if (nn == 1) { const double z = (t - PERTO) / (CEDE - PERTO), g = mix(1.0, -0.35, suave(z)), d = mix(1.75, 1.25, suave(z)); cam.pos = doCentro(-std::cos(g) * d, std::sin(g) * d, v.pos.y + mix(0.95, 1.5, suave(z))); cam.olha = doCentro(0, 0, v.pos.y + mix(1.15, 1.5, suave(z))); cam.fov = 44; } // roda em volta dele, do peito ao rosto
		else { cam.pos = doCentro(-3, -1.5, v.pos.y + 0.6); cam.olha = doCentro(0, 0, v.pos.y + 1.05 - 0.2 * cai); cam.fov = 54; }
		cam.k = 60; corta(troca); break;
	}
	case tBate: // a pedra vence: esmaga, e a cidade inteira cai em volta dela. Tudo visto do chão e do alto dos prédios: ela é grande para uma praça e pequena para um planeta
	{
		const int nn = t < ESMAGA ? 0 : t < TORRE ? 1 : t < DOALTO ? 2 : 3; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			const double u = lim(t / ESMAGA); escurece(0.65); brasa.forca = 0.9; carrega(1, 0.05); m.p.y -= 0.85 * u * u; v.pos.y = -0.5; v.fogoNegro = 0.45; tremor(0.6 + 0.6 * u); cam.pos = doCentro(-3, -1.5, 0.1); cam.olha = doCentro(0, 0, 0.35 - 0.3 * u); cam.fov = 54; cam.k = 60; corta(troca);
			for (int x = 0; x < 3; x++) { const double g = ale(0, 6.28); poeira(soma(p0, V(std::cos(g), 0, std::sin(g)), ale(1, 4)), V(std::cos(g) * 9, ale(0, 2), std::sin(g) * 9), "#3a3230", ale(0.5, 1.2), 0.7, 1.6, 0.5); } break;
		}
		const double e = t - ESMAGA, afunda = 1 - lim(e / 0.4), L = TORRE - ESMAGA, alcance = e < L ? 30 + 42 * e : 30 + 42 * L + 95 * (e - L);
		m.ativo = true; m.r = METEORO; m.calor = 1; m.entrada = 0.35 * (1 - lim(e / 1.5)); m.cauda = 0; m.p = doCentro(0, 0, mix(9, METEORO, afunda * afunda)) + solto(0.25 * (1 - lim(e / 2))); escurece(0.85); brasa.forca = 1; tremor(1 - 0.5 * lim(e / 4)); cacos.t += dt;
		ruina.corte = mix(3.6, 9, lim(e * 3)); ruina.racha = mix(36, 62, lim(e)); ruina.queima = mix(19, 44, lim(e)); ruina.queimado = ruina.calor = ruina.acende = 1;
		if (!bateu)
		{
			bateu = true; arremata(); v.fogoNegro = 0; visivel[0] = visivel[1] = false; cacos.ativo = true; cacos.noEspaco = false; cacos.p = p0; cacos.n = V(METEORO * 0.9, 0.25, 0); cacos.t = 0; jogo.cair(p0); tocar("tengai_bate"); clarao(1.3); jogo.tremor = 1.4; quadroForte(p0);
			for (const double r : { 130.0, 95.0, 60.0 }) onda(no(p0, 1.5), r > 100 ? "#ffffff" : "#ff8a3a", r, r / 75); for (int x = 0; x < 16; x++) { const double g = x * 0.3927; explosao(no(soma(p0, V(std::cos(g), 0, std::sin(g)), METEORO + 3), 3), x % 2 ? "#ff5a1a" : "#ffb27a", ale(8, 14)); } poRasteiro(p0, 120, 2.2, "#8d7f70");
		}
		if (!foi && e > 0.35) { foi = true; tocar("tengai_cidade"); }
		frenteDoMeteoro(alcance, dt); cam.k = 60;
		if (nn == 1) // do fim da rua: a pedra entra no chão e os dois lados desabam na direção de quem olha
		{
			const double z = e / L; if (jogo.praca) { cam.pos = rua; cam.pos.y = 10 + 2 * z; } else cam.pos = doCentro(-14, 104, 11 + 3 * z); cam.olha = no(p0, mix(30, 17, suave(z))); cam.fov = 72; corta(troca); break;
		}
		if (nn == 2) // um prédio inteiro cai em cima da câmera
		{
			const double z = (t - TORRE) / (DOALTO - TORRE);
			if (torre >= 0)
			{
				const Predio& q = jogo.D.predios[torre]; cam.pos = daTorre; cam.olha = V(q.x, mix(0.58, 0.30, suave(z)) * q.alto, q.z); cam.fov = 74; if (z > 0.55) { V d = daTorre - V(q.x, 0, q.z); d.y = 0; d.normaliza(); for (int x = 0; x < 3; x++) poeira(V(q.x, ale(1, 9), q.z) + d * (q.raio * 0.8) + V(ale(-12, 12), 0, ale(-12, 12)), d * ale(20, 34) + V(0, ale(1, 7), 0), x % 2 ? "#8d7f70" : "#5c5048", ale(4, 8), ale(1, 1.6), 1.6, 0.7); } // a nuvem de pó engole a câmera, e dela sai a tomada do alto
			}
			else { cam.pos = doCentro(-8, 58, 2.4); cam.olha = no(p0, 15); cam.fov = 66; if ((tickR -= dt) <= 0) { tickR = 0.16; const double g = ale(-1, 1); const V p = doCentro(ale(-26, 26), 40 + 6 * g, 0); geiser(p, ale(9, 20), ale(1.2, 2.6), LAVA); pedra(p, 8, 1.2, 14); } }
			if (!caiu) { caiu = true; tocar("tengai_predio"); } corta(troca); break;
		}
		const double z = (t - DOALTO) / (dura(tBate) - DOALTO); if (jogo.praca) { cam.pos = soma(p0, doAlto, 158 + 30 * z); cam.pos.y = 142 + 24 * z; } else { cam.pos = doCentro(-60, 118 + 20 * z, 84 + 16 * z); } cam.olha = no(p0, 6); cam.fov = 68; corta(troca); break; // do alto: a onda ainda corre, e o que ficou para trás dela já é entulho
	}
	case tContempla: // da poeira ele sai de pé num pedaço da pedra, que o Rinnegan segura no ar; olha o que sobrou, desfaz a pedra e desce até o rival
	{
		if (t < DESCE)
		{
			contempla(dt); cacos.t += dt; if (t < DESFAZ || bateu) break; bateu = true; m.ativo = false; cacos.ativo = true; cacos.noEspaco = false; cacos.p = p0; cacos.n = V(8, 0.14, 0); cacos.t = 0; tocar("tengai_racha"); tremor(0.5); poRasteiro(p0, 60, 1.6, "#6a5c50"); for (int x = 0; x < 9; x++) poeira(no(p0, ale(4, 34)) + V(ale(-22, 22), 0, ale(-22, 22)), V(ale(-9, 9), ale(-8, 4), ale(-9, 9)), x % 2 ? "#8d7f70" : "#75675a", ale(8, 15), ale(1.1, 1.9), 1.4, 0.55); break; // ele solta a pedra, e ela se desmancha em cima do rival
		}
		const double u = suave(lim((t - DESCE) / 1.05)); jogo.passoArraso(dt); a.pos = doCentro(mix(-LONGE_DELE, -12, u), 0, mix(ALTURA, 0, u * u)); if (jogo.praca) naLaje(); else piso = 0; /* na ilha ele salta do rochedo */ const bool troca = !foi; foi = true; if (troca) { cacos.ativo = meteoros[2].ativo = false; visivel[v.lado] = true; }
		if (u >= 1 && !caiu) { caiu = true; m = {}; meteoros[1].ativo = false; po(a.pos, 5); pedra(a.pos, 26, 1.4, 9); poRasteiro(a.pos, 9, 1.1, "#4a3a34"); tremor(0.55); tocar("pouso_forte"); }
		cam.pos = doCentro(2.3, 0.75, 0.55); cam.olha = a.pos; cam.olha.y = a.pos.y * 0.9 + 0.95; cam.fov = mix(58, 50, u); cam.k = 60; corta(troca); break; // do lado do rival, que ficou em carvão no chão
	}
	default: break;
	}
}
/** a laje debaixo dos pés dele. piso: é nela que ele pisa, e não no ar */
void Cena::naLaje() { constexpr double R = 3.4; auto& l = meteoros[1]; l.ativo = a.pos.y > 0.01; l.p = a.pos - V(0, LAJE * R, 0); l.r = R; l.giro = 0.6; l.calor = 0.55; piso = a.pos.y; }
/** de onde ele olha o que sobrou: na praça, do alto, na laje; na ilha, que não tem nada alto em volta, de pé num rochedo preso no chão */
V Cena::mirante() const { return jogo.praca ? doCentro(-FIM_LONGE, 0, FIM_ALTO) : doCentro(-ILHA_LONGE, 0, ROCHEDO * ILHA_R); }
/** o começo do último trecho, com a luta decidida ou não. A pedra fica onde caiu, meio enterrada e ainda em brasa */
void Cena::chegaFim()
{
	deLonge(false); luzPropria = false; nuvens = -1; furo = {}; ceuFecha(0, relogio); brasa.forca = 0; jogo.cair(p0); jogo.assentarCidade(); abreMuro = final ? 1 << 20 : 0; for (auto& q : meteoros) q = {}; auto& m = meteoros[0]; m.ativo = true; m.r = METEORO; m.p = doCentro(0, 0, 9); m.calor = 1; m.rumo = V(0, -1, 0);
	cacos.ativo = false; foi = caiu = bateu = false; ang = -1; tick = tCidade = 0; v.pos = p0; v.pos.y = -ruina.fundura(); v.fogoNegro = 0; visivel[v.lado] = false; olhar(v, -dir); a.pos = mirante(); olhar(a, dir); tocar("tengai_vento");
	if (!jogo.praca) { auto& r = meteoros[2]; r.ativo = true; r.p = no(a.pos, 0); r.r = ILHA_R; r.calor = 0.7; limparPerto(a.pos, 24); }
}
/** ele no ar, olhando a cidade destruída: primeiro o rosto dele saindo da poeira, parado e sério; depois, por trás dele, tudo o que sobrou, com a pedra em brasa no meio */
void Cena::contempla(double dt)
{
	const double VIRA = final ? 2.5 : 1.25, sobe = 1 - suave(lim(t / 1.6)); const int nn = t < VIRA ? 0 : 1; const bool troca = nn != ang; ang = nn; a.pos = mirante(); if (jogo.praca) { a.pos.y -= 6 * sobe; naLaje(); } else piso = a.pos.y; /* parada: nada balança debaixo dele */ olhar(a, dir); a.aura = 0; escurece(0.55); brasa.cor = LAVA; brasa.onde = p0; brasa.forca = 0.55; jogo.passoArraso(dt);
	if (abreMuro < static_cast<int>(jogo.predios.size())) jogo.abrirMuro(abreMuro++); // a luta continua: por onde havia prédio agora se passa. Um por passo, para a imagem não travar
	if (jogo.praca && t < 1.2 && sorte(0.5)) poeira(a.pos + V(ale(-7, 7), ale(-11, -4), ale(-7, 7)), V(0, ale(-3, 1), 0), "#3a302c", ale(2, 4), 1.5, 1.2, 0.35); // sai da poeira da batida
	if ((tCidade -= dt) <= 0) // lá embaixo tudo arde, longe dele e da câmera. Sem explosao(), que sacode a câmera, e sem fumaça, que de longe vira uma bola preta
	{
		tCidade = 0.16; const double g = ale(0, 6.2832), d = jogo.praca ? ale(44, 190) : ale(38, 58); const V p(p0.x + std::cos(g) * d, 1.5, p0.z + std::sin(g) * d); if (hipo(p.x - a.pos.x, p.z - a.pos.z) > (jogo.praca ? 34 : 18) && (jogo.praca || hipo(p.x, p.z) < 80)) { if (jogo.praca && sorte(0.35)) jogo.saida.efeito(Fx::Explosao, p, {}, "#ff6a1a", ale(2, 4.5), 0); else brasas(p, "#ff5a1a", 9, 26); } // na ilha, só brasa, e só em cima da terra
	}
	if (sorte(0.4)) brilho(a.pos + V(ale(-6, 6), ale(-4, 5), ale(-6, 6)), V(ale(-0.6, 0.6), ale(0.6, 1.8), ale(-0.6, 0.6)), "#ff7a2a", ale(0.015, 0.04), ale(1, 2)); // brasas que o vento traz
	if (!nn) { const double z = suave(lim(t / VIRA)); cam.pos = soma(soma(a.pos, dir, 4.9 - 0.9 * z), lado, 2.1 - 0.3 * z); cam.pos.y = a.pos.y + 0.55 + 0.25 * z; cam.olha = a.pos; cam.olha.y += 1.12; cam.fov = 40; }
	else { const double s = suave(lim((t - VIRA) / 2.6)), mais = lim((t - VIRA - 2.6) / 25); cam.pos = soma(soma(a.pos, dir, -mix(2.5, 7.5, s) - 3 * mais), lado, mix(0.9, 2.9, s)); cam.pos.y = a.pos.y + mix(1.75, 2.7, s); cam.olha = doCentro(0, 0, mix(jogo.praca ? FIM_ALTO - 10 : a.pos.y + 1, jogo.praca ? 13 : 16, s)); cam.fov = 58; }
	cam.k = 60; corta(troca);
}
/** a parede de pó e fogo na beira da onda, que corre pelo chão e leva o que encontra */
void Cena::frenteDoMeteoro(double alcance, double dt)
{
	jogo.arraso.alcance = std::fmax(jogo.arraso.alcance, alcance); levarCidade(alcance); /* numa segunda vez a cidade já está no chão, e assim fica */ if (torre >= 0 && t >= TORRE - 0.55) { const int q_ = torre; const Predio& q = jogo.D.predios[q_]; V d = daTorre - V(q.x, 0, q.z); d.y = 0; d.normaliza(); if (jogo.predios[q_].tCai < 0) { V mm = V(q.x, 7, q.z) + d * q.raio; jogo.baterPredio(mm, d, 3.4, 1); explosao(mm, "#ffb27a", 9); jogo.predios[q_].lado = d; jogo.derrubarPredio(q_); } }
	if ((tick -= dt) > 0) return; tick = 0.05; const double ate = std::fmin(alcance, 330);
	for (int x = 0; x < 4; x++) { const double g = ale(0, 6.2832); const V r(std::cos(g), 0, std::sin(g)), p = soma(p0, r, ate + ale(-9, 3)); if (!jogo.praca && hipo(p.x, p.z) > 84) continue; /* na ilha a onda acaba onde a terra acaba */ poeira(no(p, ale(1, 8)), r * ale(18, 34) + V(0, ale(4, 15), 0), x % 2 ? "#8d7f70" : "#57463c", ale(6, 12) * (1 + ate / 330), ale(1.1, 2), 1.5, 0.62); if (!x) explosao(no(p, 2), sorte(0.5) ? "#ff5a1a" : "#ffb27a", ale(4, 9)); }
}
/** um prédio alto com uma rua livre na frente, para a tomada em que ele cai em cima da câmera */
void Cena::escolherTorre()
{
	torre = -1; double melhor = 0; for (size_t k = 0; k < jogo.predios.size(); k++)
	{
		const Predio& q = jogo.D.predios[k]; if (jogo.predios[k].tCai >= 0 || q.alto < 30 || hipo(q.x - p0.x, q.z - p0.z) > 130) continue;
		for (int g_ = 0; g_ < 24; g_++) for (const double longe_ : { 26.0, 36.0, 46.0 })
		{
			const double g = g_ * 0.2617994; const V c(q.x + std::cos(g) * (q.raio + longe_), 2.1, q.z + std::sin(g) * (q.raio + longe_)); if (hipo(c.x - p0.x, c.z - p0.z) < METEORO + 12 || jogo.muro.em(c.x, c.z) < 4) continue;
			V d(q.x - c.x, 0, q.z - c.z); const double L = d.tam(); d.normaliza(); const double s = jogo.muro.ate(c, d, L, 0.3); if (q.fora(c.x + d.x * s, c.z + d.z * s) > 2) continue; // tem outro prédio na frente
			const double nota = q.alto - std::fabs(L - q.alto * 0.9) * 0.6; if (nota > melhor) { melhor = nota; torre = static_cast<int>(k); daTorre = c; }
		}
	}
}

/* ---------- Mario: abre o rival com um corte, pousa a espada no ombro, acende os olhos e a aura, cobre o chão de fogo e o atravessa num corte só; a explosão vem depois, às costas dele ---------- */
void Cena::incendio(const V& c, double dentro, double fora, int quantas, double tam)
{
	for (int x = 0; x < quantas; x++) { const double g = ale(0, 6.2832), r = std::sqrt(ale(dentro * dentro, fora * fora)); const V p(c.x + std::cos(g) * r, 0.1 + tam * 0.35, c.z + std::sin(g) * r); if ((p - cam.pos).tam() > 2.2 + tam && (p - a.pos).tam() > 1.4 + tam) fogo(p, tam * ale(0.7, 1.2), 3); }
}
void Cena::ardeFera(int quantas, double tam)
{
	for (int x = 0; x < quantas; x++) { const V p = (fera.raiz() * fera.preso(std::min(Fera::PRESOS - 1, static_cast<int>(ale(0, Fera::PRESOS))))).ponto({ 0, 0.3, 0 }); if (p.y > 0) fogo(p, tam * ale(0.6, 1.2), 2); }
}
void Cena::iniPurgatorio()
{
	const std::string& cor = a.cfg.corRaio; const char* const CLARO = "#ffc23d";
	switch (i)
	{
	case 0: a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 70); acharEspaco(46); bate(v.meio(), 1.4, 0.16); dano(35); clarao(0.4); corte(v.meio(), cor, 1.1, 5, 0.35); fogo(v.meio(), 1.4, 16); tocar("brasa_forte"); de = v.pos; bateu = false; limparPerto(soma(a.pos, dir, 8), 15); limparPerto(soma(a.pos, dir, 22), 15); break;
	case 1: v.pos = p0 = no(soma(a.pos, dir, 14), 0); foi = som = false; tocar("vento"); break;
	case 2: foi = false; jogo.saida.abafar(1.1); break;
	case 3: foi = som = false; ang = -1; tick = tickR = 0; brasa.cor = LAVA; brasa.onde = no(a.pos, 0); tocar("tremor"); tocar("brasa_sobe"); break; // o som cresce por 1,3 s, a mesma conta de SOLTA
	case 4: ang = -1; tick = 0; foi = false; break;
	case 5: a1 = a.pos; foi = som = false; ang = -1; tick = 0; tocar("brasa_avanca"); clarao(0.35); onda(no(a.pos, 0.3), CLARO, 12, 0.5); poRasteiro(a.pos, 9, 1); pedra(a.pos, 16, 1.2, 12); marcar(a.pos, 3, "#2a120a"); break;
	case 6: a.pos = soma(p0, dir, 8); a.pos.y = 0; olhar(a, dir); foi = caiu = false; ang = -1; tick = tickR = 0; jogo.saida.abafar(0.6); break; // silêncio: a explosão espera
	default: break;
	}
}
void Cena::passoPurgatorio(double k, double dt)
{
	const std::string& cor = a.cfg.corRaio; const char* const CLARO = "#ffc23d"; if (i) { a.pos.y = 0; olhar(a, dir); if (i < 6) olhar(v, -dir); }
	switch (i)
	{
	case 0: // o corte que sobe joga o rival lá para a frente
	{
		const double u = lim(t / 0.82); v.pos = soma(de, dir, 13 * (1 - (1 - u) * (1 - u))); v.pos.y = 4.4 * u * (1 - u) * 1.6; corteEspada(t < 0.22, 1); a.aura = 0; ceuFecha(0.4 * k, t); if (t < 0.6 && sorte(0.6)) fogo(v.meio(), 0.7, 3);
		if (u >= 1 && !bateu) { bateu = true; po(v.pos, 3); marcar(v.pos, 2); pedra(v.pos, 8, 0.8, 7); tocar("pouso_forte"); }
		filma(a.pos, 3.6 - 6.2 * suave(k), 3.4 - 1.1 * k, 0.5 + 0.9 * k, 1.25, 58, 24, t < 0.03); break; // começa na frente e gira até as costas dele, com o rival voando ao fundo
	}
	case 1: // a espada pousa no ombro, a capa se abre no vento, e um brilho vermelho corre pela lâmina
	{
		constexpr double RISCA = 1.0, FIM_ = 1.45; v.pos = p0; escurece(0.55 * suave(k)); a.aura = 0; corteEspada(false, 0.25 + 0.7 * suave(lim((t - RISCA) / 0.5)));
		if (t < 0.85) { filma(a.pos, -3.3 + 0.35 * t, 1.25, 0.55, 1.35, 54, 16, t < 0.03); break; }
		if (t >= RISCA && !som) { som = true; tocar("brasa_risca"); }
		if (t >= RISCA && t < FIM_) { V p = a.corpo->cabo(); p.rumo(a.corpo->ponta(), 0.25 + 0.75 * (t - RISCA) / (FIM_ - RISCA)); brilho(p, {}, "#ff2a12", 0.34, 0.12); brilho(p, {}, "#ffe0c0", 0.12, 0.1); }
		if (t >= FIM_ && !foi) { foi = true; const V p = a.corpo->ponta(); brilho(p, {}, "#ff3a1a", 1.1, 0.24); brilho(p, {}, "#ffffff", 0.45, 0.16); faiscas(p, cor, 0.5, 3, 0.012); tocar("brasa_saca"); }
		filma(a.pos, 2.15 - 0.22 * (t - 0.85), 0.85, 1.2, 1.42, 42, 30, t < 0.88); break;
	}
	case 2: // só os olhos: escuros, e então em brasa
	{
		escurece(0.7); a.aura = 0; corteEspada(false, t < 0.5 ? 0.15 : 1.7); if (t >= 0.5 && !foi) { foi = true; tocar("brasa_olhos"); clarao(0.12); tremor(0.14); }
		const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; cam.pos = soma(o, f, 0.5 - 0.07 * k); cam.pos.y -= 0.012; cam.olha = o; cam.olha.y -= 0.012; cam.fov = 18; cam.k = 60; corta(t < 0.05); break;
	}
	case 3: // de longe, no escuro: a aura pega fogo e se solta num mar de chamas, que passa pela câmera
	{
		constexpr double SOLTA = 1.3, RIVAL = 2.05; const double e = std::fmax(0.0, t - SOLTA), r = 36 * (1 - std::exp(-2 * e)); const int nn = t < RIVAL ? 0 : 1; const bool troca = nn != ang; ang = nn;
		escurece(0.95 - 0.1 * lim(e)); a.aura = t < SOLTA ? suave(lim((t - 0.15) / 0.9)) : 1; corteEspada(false, 1.1 + 0.6 * a.aura); brasa.forca = 0.3 * a.aura + 0.6 * lim(e * 3); tremor(0.1 * a.aura + 0.35 * lim(e * 4) * (1 - 0.5 * lim(e)));
		if (t >= 0.2 && !foi) tocar("brasa_aura");
		if (!foi) for (int x = 0; x < 3; x++) { const double g = ale(0, 6.28), d = ale(2, 7); brilho({ a.pos.x + std::cos(g) * d, ale(0.1, 1.6), a.pos.z + std::sin(g) * d }, V{ -std::cos(g) * d, ale(0.4, 1.6), -std::sin(g) * d } * 1.7, x ? cor : CLARO, 0.07, 0.5); } // as brasas correm para ele
		if (e > 0 && !foi)
		{
			foi = true; clarao(0.7); jogo.tremor = 1.2; jogo.congelar(0.06); tocar("brasa_explosao"); tocar("brasa_sol"); tocar("tremor"); onda(no(a.pos, 0.4), CLARO, 34, 0.9); onda(a.meio(), cor, 14, 0.5); poRasteiro(a.pos, 24, 1.6, "#7a3a1c"); pedra(a.pos, 26, 1.2, 16); marcar(a.pos, 5, "#2a120a");
			abre(a.pos, a.pos, LAVA, 0); ruina.queima = 4; // o chão racha e acende sem afundar
		}
		if (foi)
		{
			ruina.racha = std::fmax(2.0, r); ruina.acende = 1; ruina.calor = 0.6; ruina.queima = std::fmax(4.0, r * 0.45); ruina.queimado = 0.85;
			for (int x = 0; x < 5; x++) { const double g = ale(0, 6.2832); const V p(a.pos.x + std::cos(g) * r, 0.5, a.pos.z + std::sin(g) * r); if ((p - v.pos).tam() > 2.2) fogo(p, ale(1.1, 1.9), 3); } // a crista da onda
			incendio(a.pos, 3, std::fmax(4.0, r), 2, 1.0); tocar("brasa_incendio"); if ((tick -= dt) <= 0) { tick = 0.3; brasas(a.pos, LAVA, 13, 36); }
		}
		if (!nn) { const double g = 0.95 - 0.42 * t, r = 12.5 - 1.1 * t; cam.pos = soma(soma(a.pos, dir, 1.5 + r * std::cos(g)), lado, r * std::sin(g)); cam.pos.y = 0.6 + 1.1 * t; cam.olha = soma(a.pos, dir, 1.5); cam.olha.y = 1.9; cam.fov = 54; cam.k = 18; } // em arco, de quina para a frente dele, subindo
		else { cam.pos = soma(soma(v.pos, dir, 2.5), lado, 0.95); cam.pos.y = 1.45; cam.olha = soma(a.pos, dir, 3); cam.olha.y = 1.5; cam.fov = 44; cam.k = 14; } // por cima do ombro do rival: ele lá longe, no meio do fogo
		corta(troca); break;
	}
	case 4: // agachado para o saque em cima do chão em brasa, a espada na bainha e a mão no cabo; o polegar solta a guarda, e vem o rosto dele à luz do fogo
	{
		const int nn = t < 1.3 ? 0 : 1; const bool troca = nn != ang; ang = nn; escurece(0.85); a.aura = nn ? 0 : 0.35; if (doSaque() > -1.92 && !foi) { foi = true; tocar("brasa_guarda"); } brasa.forca = 0.9 + 0.08 * std::sin(t * 17); ruina.acende = 1; tremor(0.08 + 0.1 * k);
		incendio(a.pos, 3.5, 22, 2, 1.0); tocar("brasa_incendio_fundo"); if ((tick -= dt) <= 0) { tick = 0.45; brasas(a.pos, LAVA, 7, 40); }
		if (!nn) { cam.pos = soma(soma(a.pos, dir, 4.0 - 0.5 * t), lado, -1.5); cam.pos.y = 0.42; cam.olha = a.pos; cam.olha.y += 0.95; cam.fov = 50; cam.k = 16; }
		else { const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; f.y = 0; f.normaliza(); cam.pos = soma(soma(o, f, 0.98 - 0.12 * (t - 1.3)), lado, 0.18); cam.pos.y = o.y - 0.05; cam.olha = o; cam.olha.y -= 0.03; cam.fov = 27; cam.k = 60; }
		corta(troca); break;
	}
	case 5: // atravessa catorze metros e o rival num passo só; a katana só sai da bainha em cima dele, já cortando
	{
		constexpr double SAI = 0.2, CORTA = 0.6, PARA = 1.05; const double u = lim((t - SAI) / (CORTA - SAI)), s = u * u; const int nn = t < CORTA - 0.05 ? 0 : 1; const bool troca = nn != ang; ang = nn; escurece(0.85); brasa.forca = 0.9; ruina.acende = 1; a.aura = 0.3; if (t >= SACA) { corteEspada(t > SACA + 0.08 && t < 0.8, 1.9); if (!som) { som = true; tocar("brasa_saca"); } } v.pos = p0;
		a.pos = a1; if (t < CORTA) a.pos.rumo(p0, s); else a.pos = soma(p0, dir, 8 * (1 - std::pow(1 - lim((t - CORTA) / (PARA - CORTA)), 3)));
		if (u > 0 && t < PARA) for (int x = 0; x < 3; x++) { const V p = soma(a.pos, dir, -ale(0.3, 2.6)) + V(0, ale(0.2, 1.5), 0); fogo(p, ale(0.6, 1.1), 3); }
		if (t >= CORTA && !foi)
		{
			foi = true; const V m = v.meio(); quadroForte(m); clarao(0.5); jogo.congelar(0.13); jogo.tremor = 1.1; tocar("brasa_forte"); tocar("brasa_explosao"); dano(60); sofre("agonia");
			corte(m, CLARO, -0.3, 8, 0.55); corte(m, cor, -0.3, 10, 0.75); onda(m, CLARO, 8, 0.4); impacto(m, a.cfg.cor, 1.1); fogo(m, 1.6, 16);
		}
		incendio(a1, 3, 20, 2, 1.0);
		if (!nn) { cam.pos = soma(soma(a.pos, dir, -3.7), lado, 1.5); cam.pos.y = 1.05; cam.olha = soma(a.pos, dir, 6); cam.olha.y = 1.1; cam.fov = 58 + 16 * s; cam.k = 26; }
		else { cam.pos = soma(soma(p0, lado, 3.4), dir, 11.5 - 1.2 * k); cam.pos.y = 0.55; cam.olha = soma(p0, dir, 4.5); cam.olha.y = 1.25; cam.fov = 50; cam.k = 20; } // de frente e rente ao chão: ele vem na direção de quem olha, com o rival parado atrás
		corta(troca); break;
	}
	case 6: // de costas para o rival: um instante de silêncio, e o corte explode
	{
		constexpr double EXPLODE = 0.55, PERTO = 2.3; const double e = std::fmax(0.0, t - EXPLODE); const int nn = t < PERTO ? 0 : 1; const bool troca = nn != ang; ang = nn; a.aura = 0; corteEspada(false, 0.9 - 0.6 * lim(e / 2)); a.pos = soma(p0, dir, 8); a.pos.y = 0;
		if (!nn) escurece(0.85 - 0.45 * suave(lim((e - 0.6) / 1.1))); else { luzPropria = false; ceuFecha(0.4 * (1 - suave(lim((t - PERTO) / 1.1))), relogio); }
		if (e <= 0) { v.pos = p0; brasa.forca = 0.6; for (int x = 0; x < 2; x++) brilho(v.meio() + solto(0.5), V(0, ale(0.4, 1.5), 0), x ? cor : CLARO, 0.06, 0.4); }
		else
		{
			if (!foi)
			{
				foi = true; arremata(); const V c = p0; quadroForte(no(c, 1)); clarao(1.1); jogo.tremor = 1.4; tocar("brasa_explosao"); tocar("brasa_final"); abre(c, c, LAVA, 12); explosao(no(c, 1), cor, 14); explosao(no(c, 1.5), CLARO, 9); pedra(c, 50, 2.4, 22); po(c, 8); onda(c, CLARO, 32, 0.9); marcar(c, 7, "#2a120a");
				geiser(c, 26, 3.4, LAVA); detritos(c, c, LAVA, 1.4, 14); poRasteiro(c, 20, 1.6); quebrarPerto(16);
			}
			const double g = suave(lim(e / 0.6)), u = lim(e / 1.25); ruina.corte = 2 + 2.6 * g; ruina.fundo = 0.6 + 2.8 * g; ruina.piso = 1.6 + g; ruina.arranca = 0.9 * g; ruina.racha = 12 + 14 * lim(e); ruina.acende = 1; ruina.calor = 1; ruina.queima = 5 + 8 * g; ruina.queimado = g; brasa.forca = 1; assenta(suave(lim((e - 1.35) / 1.4)));
			v.pos = p0; v.pos.y = std::fmin(0.0, 0.1 - ruina.fundura()) + std::sin(u * 3.14159265358979323846) * 8; if (e < 1.6) { incendio(p0, 2, 12, 2, 1.6); if (sorte(0.6)) fogo(v.meio(), 0.8, 3); }
			if (u >= 1 && !caiu) { caiu = true; po(p0, 3); tremor(0.4); tocar("pouso_forte"); }
		}
		if (!nn) filma(a.pos, 3.7 + 0.25 * t, -1.6, 0.62, 1.7, 58, 10, troca); else filma(a.pos, 2.4, 0.95, 1.35, 1.32, 44, 10, troca);
		if (!nn) cam.olha.soma(lado, 0.6); break;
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
V Cena::voltaNaTerra(double k)
{
	const double c = std::cos(GIRO_VOLTA), s = std::sin(GIRO_VOLTA), g = lim(k) * 6.28319; const V n(-0.735913 * c + 0.662619 * s, -0.139173, 0.662619 * c + 0.735913 * s); V l(-n.z, 0, n.x); l.normaliza(); // n: onde fica a ilha, como em ondeCai
	return longe() + (n * std::cos(g) + l * std::sin(g)) * (RT + 2.2);
}
void Cena::mostrarAstro(Espaco e, const V& onde) { espaco = e; centro = onde; astro.brilho = 1; astro.furo = astro.desde = astro.apaga = astro.racha = astro.ex = astro.fogo = astro.raioF = astro.raios = astro.verde = 0; astro.tam = 1; astro.bico = astro.poco = astro.suga = 0; astro.lua = astro.clarao = e == Espaco::lua; astro.sol = e == Espaco::sol; }
void Cena::aoEspaco(Espaco e) { clarao(0.8); mostrarAstro(e, longe()); visivel[0] = visivel[1] = false; jogo.tremor = 0; bateu = berrou = false; tick = 0; }
/** o que a massa arrancou: riscos que correm em espiral para dentro dela, de até de_ a ate_ metros da superfície */
void Cena::espiral(double de_, double ate_, const char* cor2, int quantas)
{
	for (int x = 0; x < quantas; x++) { const double an = ale(0, 6.28), f = massa.r * 1.4 + ale(de_, ate_); const V r(std::cos(an) * f, ale(-0.28, 0.28) * f, std::sin(an) * f); brilho(massa.p + r, r * -1.35 + V(-r.z, 0, r.x) * 0.7, x % 3 ? cor2 : a.cfg.corRaio.c_str(), ale(0.8, 2.6), 0.62); }
}
void Cena::poMarte(const V& p, double raio, int quantas, double sobe) { for (int x = 0; x < quantas; x++) { const double an = ale(0, 6.28), d = ale(0.2, 1) * raio; const V r(std::cos(an), 0, std::sin(an)); poeira(p + r * (d * 0.35) + V(0, ale(0.1, 0.6), 0), r * d * 1.6 + V(0, ale(0.2, 1) * sobe, 0), x % 2 ? "#a4512a" : "#c4783f", ale(0.6, 1.8), ale(0.9, 1.9), 1.8, 0.45); } }
void Cena::fixa(double z, double x) { cam.pos = longe() + V{ ale(-x, x), ale(-x, x), z }; cam.olha = longe(); cam.fov = 45; cam.k = 40; corta(t < 0.03); }
/** O raio atravessa a Terra do alto, à esquerda, para baixo, à direita, como na tomada de longe do chão (dRaio): é o tombo da câmera que faz isso. Ela começa perto da ilha, em brasa, vai até o outro lado, por onde ele sai, chega mais perto enquanto a Terra racha e é empurrada para trás pela explosão, até parar onde ele aparece pairando */
void Cena::tomadaTerra(double T)
{
	const double segue = suave(lim((T - 0.6) / 3.4)), cerca = suave(lim((T - 4.2) / 5.2)), apruma = suave(lim((T - 9.75) / 3)), sopro = 1 - std::pow(1 - lim((T - 9.62) / 3.2), 3); const V o = longe(), n_ = ondeCai();
	const double g = mix(mix(-0.74, -0.02, segue), -0.09, cerca) * (1 - apruma), d = mix(mix(mix(118, 188, segue), 172, cerca), 205, sopro);
	cam.pos = o + V(std::sin(g) * d, mix(10, 16, segue) * (1 - apruma), std::cos(g) * d); cam.olha = o + n_ * (RT * mix(0.82, -0.12, segue) * (1 - apruma)); cam.fov = mix(50, 45, segue); cam.rola = mix(mix(66, 48, segue), 38, cerca) * (1 - apruma); cam.k = 40;
}
/** racha: 0 a 1 enquanto se parte; ex: segundos desde a explosão, ou menos que 0 */
void Cena::passoTerra(double dt, double racha, double ex)
{
	terra.t += dt; terra.racha = racha; if (ex < 0) terra.giro -= dt * 0.02; const double e = std::fmax(0.0, ex);
	terra.ex = e; terra.raioF = e ? 0.55 + 1.15 * (1 - expo(-e * 0.6)) : 0; terra.fogo = e ? std::fmin(1.0, e * 5) * expo(-std::fmax(0.0, e - 0.8) * 0.5) : 0; terra.onda = e ? 1 - expo(-e * 0.6) : 0;
}
/** "ULTIMATE!", o nome do ultimate e, por fim, quem venceu; começa no segundo t1 do último trecho. Quem venceu não diz nada: até lá é só a pose dele, em silêncio */
void Cena::encerramento(double t1)
{
	const std::string ult = qual == pescoco ? "ult_sem_escolha" : qual == olhar_ ? "ult_olhar_negro" : qual == tengai ? "ult_tengai" : qual == alvorada ? "ult_alvorada" : qual == agulha ? "ult_agulha" : "ult_" + a.cfg.id; // quem tem mais de um Ultimate tem uma gravação para cada nome
	const double t2 = t1 + std::fmax(1.1, jogo.saida.duracaoNarrador("ultimate") - 0.35), t3 = t2 + std::fmax(2.2, jogo.saida.duracaoNarrador(ult) + 0.3);
	const int nn = (t >= t1) + (t >= t2) + (t >= t3); if (nn == passoF) return; passoF = nn;
	if (nn == 1) { jogo.saida.calar(); cartao = 1; tocar("gongo"); tocar("explosao"); clarao(0.5); jogo.saida.abafar(t3 - t1); jogo.saida.narrador("ultimate"); }
	if (nn == 2) { cartao = 2; jogo.saida.narrador(ult); }
	if (nn == 3) { cartao = 3; jogo.encerrarFinal(&a); jogo.saida.narrador("vence_" + a.cfg.id); }
}

/* ---------- Dedos sem transformação: Sem Escolha. Afasta o rival, junta força com o punho no chão, avança, surge nas costas dele, prende o pescoço num mata-leão e o quebra. O estrondo varre o mapa inteiro, e ele cai de joelhos e grita de angústia. Só existe aqui, não veio do original ---------- */
namespace
{
constexpr double ENCOSTA = 0.33, VAI = 0.34, GRITA = 1.25, CALA = 4.05; // distância entre os dois no mata-leão; quando ele passa do rival; e de quando a quando ele grita
const char* const POEIRA = "#b0906b";
}
double Cena::duraQuebra() { return duracoes(pescoco, false)[pQuebra]; }
void Cena::iniPescoco()
{
	if (final || i == pGrito) // o mesmo grito nas duas versões; na que acaba com a luta, ele fica de joelhos até a tela fechar
	{
		if (final && i) { passoF = 0; tick = 0; tocar("vento"); return; }
		if (final) v.vida = 0;
		a.pos = soma(ate, dir, 1.45); v.pos = ate; olhar(a, -dir); olhar(v, -dir); ang = -1; tick = 0; vez = 0; berrou = caiu = som = false; jogo.tremor = 0; return;
	}
	switch (i)
	{
	case pEmpurra: // um soco só, para abrir distância
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 66); acharEspaco(30); bate(v.meio(), 1.4, 0.14); dano(35); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.3);
		a1 = no(a.pos, 0); p0 = no(v.pos, 0); ate = soma(a1, dir, 14); for (double d = 0; d <= 16; d += 4) limparPerto(soma(a1, dir, d), 5); limparPerto(ate, 9); break;
	case pCarga: a.pos = a1; v.pos = ate; tick = 0.5; vez = 0; som = foi = false; ang = -1; tocar("ar_suga"); break; // a fala dele, que começou no soco, termina aqui
	case pAvanca:
		foi = false; ang = -1; for (const char* s : { "decola_forte", "sonico" }) tocar(s); clarao(0.25); onda(no(a1, 0.6), "#ffffff", 13, 0.5); pedra(a1, 26, 1.3, 14); po(a1, 4); poRasteiro(a1, 13, 1.1); marcar(a1, 3.2); jogo.tremor = 1; break;
	case pPrende: a.pos = soma(ate, dir, ENCOSTA); v.pos = ate; olhar(a, -dir); olhar(v, -dir); tick = 0.4; som = berrou = false; ang = -1; tocar("punho_forte"); tremor(0.4); dano(25); break;
	case pQuebra: bateu = som = foi = false; ang = -1; break;
	case pEstrondo: break; // a onda já vem do estalo, no trecho de antes
	default: break;
	}
}
void Cena::passoPescoco(double k, double dt)
{
	/** a câmera a partir do rival: na frente dos dois, para um lado e no alto, em metros */
	auto naFrente = [&](const V& alvo, double frente, double l, double y, double mira, double fov, double rapidez, bool corte_) { cam.pos = soma(soma(alvo, dir, -frente), lado, l); cam.pos.y = y; cam.olha = no(alvo, mira); cam.fov = fov; cam.k = rapidez; corta(corte_); };
	// a luz da cena: o soco ainda é de dia; quando ele se abaixa para decidir, o céu se fecha, a cor vai embora e sobra uma luz só, de lado, que deixa meio rosto na sombra
	luto = final || i >= pQuebra ? 1 : i == pEmpurra ? 0 : i == pCarga ? 0.85 * suave(lim(t / 0.9)) : 0.85; luzDe = lado * 0.86 + dir * (!final && i == pCarga ? 0.42 : -0.42) + V(0, 0.62, 0);
	if (final && i) // de joelhos, ao lado do corpo, no silêncio
	{
		a.pos = soma(ate, dir, 1.45); v.pos = ate; a.aura = 0;
		if (sorte(0.25)) { const double g = ale(0, 6.2832), r = ale(3, 14); poeira(V(ate.x + std::cos(g) * r, ale(0.1, 1), ate.z + std::sin(g) * r), V(ale(-0.4, 0.4), ale(0.3, 1), ale(-0.4, 0.4)), "#8a7663", ale(0.8, 1.8), 2, 1.1, 0.25); }
		const double g = 0.32 + 0.35 * std::sin(t * 0.09); naFrente(a.pos, 3.9 * std::cos(g), 3.9 * std::sin(g), 0.95, 0.72, 42, 6, t < 0.03); encerramento(1.6); return;
	}
	if (final || i == pGrito)
	{
		const double f = lim((t - GRITA) / 0.12) * (1 - suave(lim((t - CALA + 0.6) / 0.6))); a.pos = soma(ate, dir, 1.45); v.pos = ate;
		if (t >= 0.42 && !caiu) { caiu = true; tocar("pouso_forte"); po(a.pos, 1.6); pedra(a.pos, 8, 0.7, 6); poRasteiro(a.pos, 4, 0.8); jogo.tremor = 0.5; } // os joelhos batem no chão
		if (t >= GRITA && !berrou)
		{
			berrou = true; tickR = 0; fala("angustia"); for (const char* s : { "barreira_forte", "tremor" }) tocar(s); const V m = no(a.pos, 1.1); clarao(0.35); onda(m, "#ffffff", 16, 0.6); onda(m, "#dfe9f5", 46, 1.3); poRasteiro(a.pos, 24, 1.8); jogo.tremor = 1.2;
		}
		if (f > 0) // o grito empurra o ar em ondas, e o chão treme com ele
		{
			tremor(0.75 * f); a.aura = 0.5 * f; if ((tick -= dt) <= 0) { tick = 0.24; if (vez % 4 == 2) tocar("tremor"); vez++; }
			if ((tickR -= dt) <= 0) { tickR = 0.14; const V boca = a.corpo->rosto(0) + dir * -0.1; jogo.saida.efeito(Fx::Voz, boca, boca + dir * -0.6 + V(0, 0.8, 0), "#ffffff", ale(5, 6.5) + 2 * f, 0.85); } // a voz: cristas de ar que saem da boca e entortam a imagem
			for (int x = 0; x < 2; x++) { const double g = ale(0, 6.2832); const V r(std::cos(g), 0, std::sin(g)); poeira(no(a.pos, 0.2) + r * ale(1, 4), r * ale(9, 17) + V(0, ale(0.5, 2.5), 0), POEIRA, ale(0.4, 1.1), 0.8, 1.5, 0.35); }
		}
		else a.aura = 0;
		const int nn = t < 2.75 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { const double s = suave(lim(t / 2.4)); naFrente(a.pos, mix(3.7, 1.95, s), mix(0.95, 0.4, s), mix(0.62, 0.85, s), mix(0.8, 1.12, s), mix(46, 40, s), 12, troca); } // rente ao chão, chegando no rosto
		else { const double s = suave(lim((t - 2.75) / 2.45)); naFrente(a.pos, mix(5, 13, s), mix(4, 9, s), mix(3.5, 14, s), 0.6, 54, 12, troca); } // e sobe: ele e o corpo, sozinhos no meio do que sobrou
		return;
	}
	switch (i)
	{
	case pEmpurra: // o rival risca o chão com os pés
	{
		const double s = 1 - std::pow(1 - k, 2.4); v.pos = p0; v.pos.rumo(ate, s); a.aura = 0.3; if (k < 0.85) { poeira(no(v.pos, 0.15), dir * ale(1, 4) + V(0, ale(0.5, 2), 0), POEIRA, 0.6, 0.6, 1.6, 0.5); if (sorte(0.35)) pedra(v.pos, 1, 0.5, 6); }
		const V m = soma(a1, dir, 1 + 5 * s); cam.pos = soma(soma(m, dir, -2.5), lado, 6.8); cam.pos.y = 1.25; cam.olha = no(m, 0.95); cam.fov = 58; cam.k = 14; corta(t < 0.03); break;
	}
	case pCarga: // a concentração dele: um joelho e o punho no chão, o campo erguendo as pedras, a cabeça subindo com a força
	{
		constexpr double PUNHO = 0.24, ROSTO = 1.45; const double cheio = suave(lim((t - PUNHO) / 2)); a.pos = a1; v.pos = ate; a.aura = lim(t / 0.4) * (0.5 + 0.5 * cheio);
		if (t >= PUNHO && !som) { som = true; tocar("campo_mao"); marcar(a1, 1.6); po(a1, 1.4); onda(no(a1, 0.2), "#ffffff", 5, 0.4); jogo.tremor = 0.55; }
		if (som) { tremor(0.08 + 0.34 * cheio); tocar("campo"); }
		if ((tick -= dt) <= 0) { tick = 0.44 - 0.2 * cheio; onda(no(a1, 0.2), "#ffffff", 3 + 6 * cheio, 0.4); tocar("tremor"); if (vez++ % 2) pedra(a1, 3, 0.7, 5); }
		const int nn = t < ROSTO ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { const double s = suave(t / ROSTO); cam.pos = soma(soma(a1, dir, mix(4, 2.9, s)), lado, 1.25); cam.pos.y = 0.45; cam.olha = no(a1, 0.72); cam.fov = 48; cam.k = 12; }
		else { const double s = lim((t - ROSTO) / (2.4 - ROSTO)); const V o = a.corpo->rosto(0); cam.pos = soma(soma(o, dir, 1.25 - 0.3 * s), lado, 0.2); cam.pos.y = std::fmax(0.3, o.y - 0.16); cam.olha = o; cam.fov = 32; cam.k = 30; }
		corta(troca); break;
	}
	case pAvanca: // passa pelo rival tão depressa que ele só vê a poeira, e surge nas costas dele
	{
		v.pos = ate; olhar(v, -dir); const int nn = t < VAI ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			const double u = std::pow(t / VAI, 1.5); const V antes = a.pos; a.pos = a1; a.pos.rumo(soma(soma(ate, dir, 1.6), lado, 1.15), u); a.pos.y = 0.6 * suave(lim(u * 6)); olhar(a, dir); a.aura = 0.8; relampago(no(antes, a.pos.y + 0.9), no(a.pos, a.pos.y + 0.9), "#ffffff", 0.16, 0.28, 0.002); poeira(no(a.pos, 0.2), V(0, ale(1, 3), 0), POEIRA, 1, 0.7, 1.6, 0.5); tremor(0.4);
			cam.pos = soma(soma(ate, dir, 2.5), lado, -0.95); cam.pos.y = 1.75; cam.olha = no(soma(ate, dir, -4), 1.05); cam.fov = 56; cam.k = 20;
		}
		else
		{
			if (!foi) { foi = true; tocar("esp_vento"); tocar("sumir"); po(soma(ate, dir, 1.4), 1.6); onda(no(soma(ate, dir, 1.2), 1), "#ffffff", 3.5, 0.3); }
			const double s = suave(lim((t - VAI) / (0.75 - VAI))); a.pos = soma(ate, dir, mix(1.35, ENCOSTA, s)); olhar(a, -dir); a.aura = 0.3; naFrente(ate, 2.9, 1.0, 1.5, 1.42, 42, 16, false);
		}
		corta(troca); break;
	}
	case pPrende: // o mata-leão: quanto mais o rival se debate, mais ele aperta
	{
		const double solta = suave(lim((2.6 - t) / 0.4)); const V c = soma(soma(ate, lado, 0.05 * std::sin(t * 6.1) * solta), dir, 0.04 * std::sin(t * 9.3) * solta); v.pos = c; a.pos = soma(c, dir, ENCOSTA); a.aura = 0.15; tremor(0.05 + 0.14 * k);
		if (t >= 0.45 && !berrou) { berrou = true; sofre("preso"); }
		if ((tick -= dt) <= 0 && t < 2.1) { tick = 0.42; dano(12); po(c, 0.5); tocar("passo"); }
		if (t >= 1.9 && !som) { som = true; jogo.saida.abafar(0.92); } // o som some antes do estalo, e volta para a cartilagem
		const int nn = t < 1.25 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) naFrente(c, mix(2.7, 2.2, lim(t / 1.25)), 0.75, 1.4, 1.38, 42, 14, troca);
		else { const double s = lim((t - 1.25) / 1.35); naFrente(c, mix(1.35, 1.1, s), mix(-1.15, -0.8, s), 1.58, 1.55, 36, 14, troca); } // de perto, do outro lado
		break;
	}
	case pQuebra: case pEstrondo: // a torção; o estalo solta uma onda sonora que passa pela câmera e corre até a beira do mapa, sem quebrar nada; quando a poeira abre, ele olha para as próprias mãos
	{
		constexpr double DEPOIS = 1.45, CORTE = 0.2, OMBRO = 2.6, ROSTO = 3.65, ACABA = 4.6; const V c = ate; const double u = doEstalo(); v.pos = c; a.aura = 0; a.pos = soma(c, dir, i == pQuebra ? ENCOSTA : mix(ENCOSTA, 1.45, suave(lim((t - 0.3) / 0.95))));
		if (u >= -0.2 && !som) { som = true; tocar("pescoco"); } // os 0,2 s de cartilagem estalando antes da quebra: a quebra cai no estalo. A cabeça vira em dois ou três quadros e já chega torcida no estalo, onde a imagem para (cena_pescoco, em movimentos.json, e ADKLutador::MataLeao)
		if (bateu && !foi) { foi = true; for (const char* s : { "estrondo", "sonico" }) tocar(s); } // só quando a imagem volta a andar: primeiro se ouve o osso, depois a onda
		if (u >= 0 && i == pQuebra && !bateu)
		{
			bateu = true; const V g = no(c, v.cfg.altura * 0.84); arremata(); quadroForte(g); clarao(0.45); jogo.congelar(0.14); jogo.tremor = 1.5;
			jogo.saida.efeito(Fx::Barreira, g, g + V(0, 1, 0), "#ffffff", 3.2, 0); onda(g, "#ffffff", 10, 0.4); onda(g, "#ffffff", 30, 0.8); onda(g, "#ffffff", 64, 1.3); onda(g, "#ffffff", 118, 2.1); poRasteiro(c, 15, 1); poRasteiro(c, 50, 2.3); po(c, 3);
		}
		if (u >= 0)
		{
			tremor(1.2 * (1 - suave(lim(u / 1.9)))); const double r = 2 + 86 * (1 - expo(-u * 1.6));
			if (u < 2) for (int x = 0; x < 7; x++) { const double g = ale(0, 6.2832); const V w(std::cos(g), 0, std::sin(g)), p = no(c + w * r, 0.3); if (hipo(p.x, p.z) < 88) poeira(p, w * 22 + V(0, ale(1.5, 5), 0), x % 3 ? "#cfc6b8" : POEIRA, ale(1.4, 3), ale(0.7, 1.3), 1.7, 0.42); } // a frente da onda levanta o pó do chão
		}
		const int nn = u < CORTE ? 0 : i == pQuebra || t < DEPOIS ? 1 : t < OMBRO ? 2 : t < ROSTO ? 3 : 4; const bool troca = nn != ang; ang = nn;
		if (!nn) { const double s = lim(t / 0.6); naFrente(c, 1.55 - 0.15 * s, 0.45, 1.56, 1.54, 36, 20, troca); }
		else if (nn == 1) { const double s = 1 - std::pow(1 - lim((u - CORTE) / 1.77), 2); naFrente(c, mix(9, 30, s), mix(7, 21, s), mix(2.4, 15, s), 1.6, 64, 16, troca); }
		else if (nn == 2) { const double s = lim((t - DEPOIS) / (OMBRO - DEPOIS)); naFrente(a.pos, 2.9 - 0.4 * s, 1.1, 1.3, 1.24, 42, 10, troca); } // as mãos sobem, ainda fechadas
		else if (nn == 3) { const double s = lim((t - OMBRO) / (ROSTO - OMBRO)), h = a.cfg.altura; cam.pos = soma(soma(a.pos, dir, (0.52 - 0.08 * s) * h), lado, 0.34 * h); cam.pos.y = 1.06 * h; cam.olha = soma(soma(a.pos, dir, -0.3 * h), lado, 0.02 * h); cam.olha.y = 0.66 * h; cam.fov = 44; cam.k = 30; corta(troca); } // por cima do ombro: o que ele vê, as duas palmas abertas
		else { const double s = lim((t - ROSTO) / (ACABA - ROSTO)); const V o = a.corpo->rosto(0); cam.pos = soma(soma(o, dir, -1.3 + 0.2 * s), lado, -0.42); cam.pos.y = o.y + 0.06; cam.olha = V(o.x, o.y - 0.1, o.z); cam.fov = 36; cam.k = 30; corta(troca); } // e o rosto dele por cima das mãos
		break;
	}
	default: break;
	}
}
/* ---------- Dedos sem transformação, com o rival ainda inteiro: Último Aviso. Um gancho tira o rival do chão, ele sai atrás, agarra o pescoço, atravessa as nuvens com ele e para na beira do espaço, em silêncio, com o sol nascendo. Avisa uma última vez, abre a mão, mergulha atrás e o crava na arena por dentro do buraco que os dois deixaram nas nuvens. Nunca mata. Só existe aqui, não veio do original ---------- */
namespace
{
constexpr double BRACO = 0.78, FURA = 0.72; // a que distância ele segura o rival; e quando, em aFura, os dois saem por cima das nuvens
const char* const NUVEM = "#eef3fa"; const char* const NUVEM_NOITE = "#59606e";
}
void Cena::iniAviso()
{
	olhar(a, dir); olhar(v, -dir);
	switch (i)
	{
	case aSobe: // o gancho
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 66); acharEspaco(14); a1 = no(a.pos, 0); p0 = no(v.pos, 0); limparPerto(a1, 9); nuvens = 0; bate(v.meio(), 1.4, 0.14); dano(40); onda(v.meio(), "#ffffff", 5, 0.5); clarao(0.3); po(p0, 2); break;
	case aDecola: foi = som = false; tick = 0; tocar("campo_mao"); fala("aviso_sobe"); break;
	case aFura: // daqui até aDesce os dois ficam parados no alto: quem anda é o céu
		alto = no(a1, Lutador::ORBITA); subida.ativo = true; subida.altura = subida.t = 0; subida.sol = (dir * 0.35 + lado * 0.94).normaliza(); subida.sol.y = -0.19; foi = som = berrou = false; ang = -1; a.pos = alto; v.pos = soma(alto, dir, BRACO); corta(); tocar("campo_mao"); break;
	case aBorda: som = berrou = false; ang = 0; jogo.saida.abafar(1.1); break;
	case aSolta: som = false; p0 = soma(alto, dir, BRACO); tocar("ar_some"); corta(); break;
	case aDesce: bateu = foi = som = false; a.pos = alto; corta(); break;
	case aImpacto: // de volta à arena, pelo buraco das nuvens
		subida.ativo = false; ate = soma(a1, dir, 5); jogo.paraRua(ate, 84); limparPerto(ate, 11); bateu = false; corta(); for (const char* s : { "sonico", "vento" }) tocar(s); break;
	case aPaira: ang = -1; berrou = false; assenta(1); break; // a cratera assenta de uma vez no corte da câmera: assim ela já aparece como vai ficar na luta. Deixada aberta, quem a assentava era Partida::simular, e o buraco se mexia na frente de quem joga
	default: break;
	}
}
void Cena::passoAviso(double k, double dt)
{
	const char* const nuvem = jogo.praca ? NUVEM_NOITE : NUVEM;
	/** farrapos de nuvem e riscos de ar passando pelos dois: vai = 1 para baixo, na subida, e -1 para cima, na queda */
	auto passaAr = [&](const V& p, double vai, double nuvens_, double ar)
	{
		for (int x = 0; x < 3; x++) if (sorte(nuvens_)) { const double g = ale(0, 6.2832), r = ale(1.8, 5.5); poeira(p + V(std::cos(g) * r, vai * ale(4, 11), std::sin(g) * r), V(0, -vai * ale(38, 55), 0), nuvem, ale(0.9, 2.2), ale(0.2, 0.36), 1.5, 0.2); }
		for (int x = 0; x < 2; x++) if (sorte(ar)) { const double g = ale(0, 6.2832), r = ale(1.5, 4.6); brilho(p + V(std::cos(g) * r, vai * ale(4, 10), std::sin(g) * r), V(0, -vai * 48, 0), "#cfe2ff", 0.045, 0.22); }
	};
	switch (i)
	{
	case aSobe: // o rival sobe com o punho dele
	{
		const double s = 1 - (1 - k) * (1 - k); a.pos = a1; a.aura = 0.3; v.pos = soma(p0, dir, 0.5 * s); v.pos.y = 12 * k * s; if (k < 0.5) poeira(no(p0, 0.3), V(ale(-2, 2), ale(3, 9), ale(-2, 2)), "#b0906b", 0.6, 0.6, 1.6, 0.4);
		filma(a1, 1.4, 4.3, 0.45, mix(1.25, 3.4, s * s), 54, 12, t < 0.03); break;
	}
	case aDecola: // visto do chão: ele agacha, some no céu, e a onda de choque abre as nuvens
	{
		constexpr double DURA = 1.25, ABRE = PULA + 0.22; const double u = lim((t - PULA) / (DURA - PULA)); a.pos = a1; a.pos.y = 210 * std::pow(u, 1.7); v.pos = soma(p0, dir, 0.5 * (1 - u)); v.pos.y = 12 + 18 * t + 195 * std::pow(u, 1.6); a.aura = 0.5; if (t < PULA) tremor(0.25);
		if (t >= PULA && !foi)
		{
			foi = true; for (const char* s : { "decola_forte", "sonico" }) tocar(s); jogo.tremor = 1; onda(no(a1, 0.8), "#ffffff", 10, 0.5); poRasteiro(a1, 12, 1.4); po(a1, 3); pedra(a1, 22, 1.1, 13); marcar(a1, 3.2);
		}
		if (t >= ABRE && !som) { som = true; tocar("barreira"); jogo.saida.efeito(Fx::Barreira, a.pos, a.pos + CIMA, "#ffffff", 3.6, 0); }
		nuvens = t < ABRE ? 0 : 0.6 * (1 - expo(-(t - ABRE) * 2.2));
		if (u > 0.04) for (int x = 0; x < 3; x++) { V p = a.pos; p.y *= ale(0.75, 1); poeira(p, V(0, -4, 0), nuvem, 0.45, 0.7, 2.2, 0.16); } // o rastro de vapor
		cam.pos = soma(soma(a1, dir, -3), lado, 1.7); cam.pos.y = 0.4; cam.olha = soma(a.pos, dir, 0.3 * (1 - u)); cam.olha.y += 1.35; cam.fov = mix(58, 44, suave(u)); cam.k = 40; corta(t < 0.03); break;
	}
	case aFura: // numa tomada só: de baixo, dentro das nuvens; elas ficam para trás, o azul escurece e a câmera nivela com a curva da Terra
	{
		subida.t += dt; const double q = suave(std::pow(k, 1.25)); subida.altura = 0.5 * q; nuvens = 0.6; a.pos = alto; v.pos = soma(alto, dir, BRACO); a.aura = 0.3 * (1 - k); tremor(0.34 * (1 - k) * (1 - k));
		passaAr(alto, 1, t < FURA ? 0.55 : 0, 0.8 * (1 - suave(lim((t - 0.9) / 0.9))));
		if (t >= 0.35 && !berrou) { berrou = true; sofre("preso"); }
		if (t >= FURA && !foi) { foi = true; for (const char* s : { "barreira_forte", "sonico" }) tocar(s); tremor(0.6); jogo.saida.efeito(Fx::Barreira, alto + CIMA * 2, alto + CIMA * 3, "#ffffff", 3.8, 0); } // estoura por cima das nuvens
		if (t >= 1.65 && !som) { som = true; tocar("ar_some"); } // o ar acaba, e o barulho com ele
		const double s = suave(lim((t - FURA) / 1.5)); const V c = soma(alto, dir, 0.4); cam.pos = soma(soma(c, dir, mix(-1.6, 0.1, s)), lado, -mix(2, 5, s)); cam.pos.y = c.y + mix(-2.3, 1.2, s); cam.olha = c; cam.olha.y += mix(2.5, 1.3, s); cam.fov = mix(62, 44, s); cam.k = 60; corta(t < 0.03); break;
	}
	case aBorda: // o sol nasce atrás dos dois. Ele não tem pressa nem raiva: avisa
	{
		constexpr double ROSTO = 1.05, RIVAL = 3.3; subida.t += dt; subida.altura = mix(0.5, 0.66, suave(k)); subida.carga = 0.3 * suave(k); a.pos = alto; v.pos = soma(alto, dir, BRACO); a.aura = 0;
		if (t >= 0.35 && !som) { som = true; tocar("ar_suga"); }
		if (t >= ROSTO + 0.15 && !berrou) { berrou = true; fala("aviso_borda"); }
		const int nn = t < ROSTO ? 0 : t < RIVAL ? 1 : 2; const bool troca = nn != ang; ang = nn;
		if (!nn) { const V c = soma(alto, dir, 0.4); cam.pos = soma(soma(c, dir, 0.1), lado, -mix(5, 4.5, t / ROSTO)); cam.pos.y = c.y + 1.2; cam.olha = c; cam.olha.y += 1.3; cam.fov = 44; cam.k = 60; }
		else if (nn == 1) { const double s = lim((t - ROSTO) / (RIVAL - ROSTO)); const V o = a.corpo->rosto(0); cam.pos = soma(soma(o, dir, mix(1.12, 0.96, s)), lado, 0.62); cam.pos.y = o.y - 0.06; cam.olha = o; cam.olha.y -= 0.02; cam.fov = 29; cam.k = 60; } // por fora do braço que segura
		else { const V o = a.corpo->rosto(0), w = v.corpo->rosto(0); cam.pos = soma(soma(o, dir, -0.62), lado, 0.58); cam.pos.y = o.y + 0.16; cam.olha = w; cam.fov = 38; cam.k = 60; } // por cima do ombro dele: a cara do rival e a Terra atrás
		corta(troca); break;
	}
	case aSolta: // a mão se abre. O rival cai devagar; ele olha, vira e vai atrás
	{
		subida.t += dt; subida.altura = 0.66; a.pos = alto; v.pos = p0; v.pos.y = alto.y - 4.6 * t * t; if (t >= 1.22 && !som) { som = true; tocar("decola_forte"); tremor(0.4); jogo.saida.efeito(Fx::Barreira, alto + CIMA, alto, "#ffffff", 2.6, 0); }
		const double s = suave(k); cam.pos = soma(soma(alto, dir, -1.35), lado, 1.55); cam.pos.y = alto.y + mix(2.2, 2.9, s); cam.olha = soma(alto, dir, 0.62); cam.olha.y += mix(1.1, -2.4, s); cam.fov = 54; cam.k = 60; corta(t < 0.03); break;
	}
	case aDesce: // alcança, acerta o soco e empurra o rival para baixo, com a Terra e as nuvens chegando
	{
		const double u = lim(t / PEGA), q = lim((t - PEGA) / (1.7 - PEGA)); subida.t += dt; subida.altura = t < PEGA ? mix(0.66, 0.5, u) : 0.5 * std::pow(1 - q, 1.5); subida.carga = 0; a.pos = alto; v.pos = soma(alto, dir, mix(0.7, 0.34, u)); v.pos.y = alto.y - 1.42 - 8.5 * std::pow(1 - u, 1.4); a.aura = 0.5;
		if (t >= PEGA && !bateu) { bateu = true; bate(v.meio(), 1.6, 0.12); dano(90); clarao(0.3); onda(v.meio(), "#ffffff", 7, 0.4); onda(v.meio(), "#ffffff", 22, 0.7); jogo.saida.efeito(Fx::Barreira, v.meio(), v.meio() - CIMA, "#ffffff", 3.4, 0); for (const char* s : { "sonico", "barreira_forte" }) tocar(s); }
		if (bateu) { v.pos.x += ale(-0.02, 0.02); v.pos.z += ale(-0.02, 0.02); tremor(0.2 + 0.35 * q); tocar("voo"); }
		if (subida.altura < 0.06 && !foi) { foi = true; tocar("barreira_forte"); tremor(0.8); } // entra nas nuvens
		passaAr(alto - CIMA, -1, foi ? 0.55 : 0, bateu ? 0.5 + 0.4 * q : 0.2);
		const double s = suave(lim((t - 0.2) / 1.1)); cam.pos = soma(soma(alto, dir, -mix(0.4, 1.3, s)), lado, -mix(4.6, 3.3, s)); cam.pos.y = alto.y + mix(-0.6, 2.7, s); cam.olha = soma(alto, dir, 0.3); cam.olha.y -= mix(1.6, 0.9, s); cam.fov = 58; cam.k = 60; corta(t < 0.03); break; // primeiro de lado; depois por cima, com o chão lá embaixo
	}
	case aImpacto: case aPaira: // o meteoro. Quando a poeira baixa, ele está de pé no ar, e o rival no fundo da cratera
	{
		const double u = (i == aImpacto ? t : 1.7 + t) - CHEGA; nuvens = 0.6; a.aura = 0.2;
		if (u < 0)
		{
			const double h = 170 * (-u / CHEGA); v.pos = ate; v.pos.y = h; a.pos = soma(ate, dir, -0.34); a.pos.y = h + 1.42; tremor(0.5 * (1 + u / CHEGA)); for (int x = 0; x < 2; x++) { V p = a.pos; p.y += ale(1, 9); poeira(p, V(0, 3, 0), nuvem, 0.7, 0.6, 2, 0.18); }
		}
		else
		{
			if (!bateu)
			{
				bateu = true; const V m = no(ate, 0.8); abre(ate, ate, "#b0906b", 10); arremata(); quadroForte(m); clarao(0.7); jogo.congelar(0.12); jogo.tremor = 1.5; for (const char* s : { "explosao", "pouso_forte", "sonico", "estrondo" }) tocar(s);
				onda(m, "#ffffff", 14, 0.5); onda(m, "#ffffff", 44, 1.1); poRasteiro(ate, 20, 1.7); po(ate, 6); pedra(ate, 40, 1.8, 18); marcar(ate, 5); jogo.saida.efeito(Fx::Barreira, m, m + CIMA, "#ffffff", 4, 0);
			}
			const double s = suave(lim(u / 0.16)), sobe = suave(lim((u - 0.35) / 2.2)); ruina.corte = 4.6 * s; ruina.piso = 2.1 * s; ruina.fundo = 1.5 * s; ruina.arranca = s; ruina.racha = 14 * suave(lim(u / 0.5)); ruina.calor = ruina.acende = 0; brasa.forca = 0; // pedra e terra, sem brasa: foi só força
			v.pos = ate; v.pos.y = -ruina.fundura(); a.pos = soma(ate, dir, -mix(0.34, 1.9, sobe)); a.pos.y = mix(0.1, 2.3, sobe) + 0.05 * std::sin(u * 1.6) * sobe; tremor(0.9 * (1 - suave(lim(u / 1.3))));
		}
		if (i == aImpacto) { cam.pos = soma(soma(ate, dir, -8.5), lado, 6.5); cam.pos.y = 1.1; cam.olha = no(ate, std::fmin(a.pos.y, 60.0) + 1.1); cam.fov = 60; cam.k = 26; corta(t < 0.03); break; }
		constexpr double ROSTO = 1.5; if (t >= ROSTO + 0.1 && !berrou) { berrou = true; fala("aviso_fim"); }
		const int nn = t < ROSTO ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn) { cam.pos = soma(soma(ate, dir, 6 - 0.3 * t), lado, 1.9); cam.pos.y = 0.9; cam.olha = no(soma(ate, dir, -1), a.pos.y + 0.75); cam.fov = 52; cam.k = 14; } // da beira da cratera, com o céu aberto atrás dele
		else { const double s = lim((t - ROSTO) / 2.1); const V o = a.corpo->rosto(0); cam.pos = soma(soma(o, dir, mix(1.5, 1.25, s)), lado, 0.46); cam.pos.y = o.y - 0.26; cam.olha = o; cam.olha.y -= 0.07; cam.fov = 34; cam.k = 30; }
		corta(troca); break;
	}
	default: break;
	}
}
void Cena::iniFinal()
{
	if (i && qual != purgatorio) { guarda(); brasa.forca = 0; } // o chão do purgatório segue ardendo atrás dele
	if (qual == olhar_) // Olhar Negro: transforma num segundo, abre os olhos, e o rival queima em fogo negro até morrer lá atrás, com ele de frente para a câmera
	{
		if (i == 0)
		{
			a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 70); acharEspaco(14); limparPerto(a.pos, 16); quadroForte(v.meio()); clarao(0.8); impacto(v.meio(), a.cfg.cor, 1.1); tocar("punho_forte"); tocar("relampago_forte"); tocar("barreira_forte"); fala("ki");
			caiRaio(a.pos, 0.5, 0.55, 5); caiRaio(soma(a.pos, lado, 7), 0.3, 0.5); caiRaio(soma(a.pos, lado, -8), 0.3, 0.6); po(a.pos, 4); pedra(a.pos, 14, 0.9, 10); marcar(a.pos, 2.6); jogo.tremor = 1;
		}
		else if (i == 1) bateu = false;
		else if (i == 2) { foi = false; tocar("carga"); }
		else { passoF = 0; caiu = false; tick = 0.9; olhar(a, -dir); v.pos = soma(soma(a.pos, dir, 5), lado, 1.5); olhar(v, a.pos - v.pos); tocar("vento"); }
	}
	else if (qual == aco) // Fim do Mundo: a visão de calor atravessa o chão, a Terra racha e explode, e ele sobe com as mãos na cintura no meio dos destroços
	{
		if (i) olhos.ativo = luzPropria = false;
		if (i == dRaio) // é o mesmo raio do especial, mas agora sem segurar nada: ele não cava, atravessa
		{
			fala("especial_grito"); tocar("olhos_maxabre"); clarao(0.9); jogo.tremor = 1; p0 = no(v.pos, 0); v.pos = p0; va = v.pos - a.pos; va.y = 0; va.normaliza(); olhar(v, -va); olhar(a, va); a1 = a.pos; y0 = a.pos.y; ang = -1; tick = tickR = 0; vez = 0; foi = bateu = caiu = false; some = 0; brasa.cor = LAVA; brasa.onde = p0;
		}
		else if (i == dEntra) { aoEspaco(Espaco::terra); terra.racha = terra.ex = 0; terra.giro = -0.44; tocar("tremor"); tomadaTerra(0); corta(); } // o único corte: a África fica de frente, a ilha na beira da esquerda, do lado do sol, e a saída na outra beira, na noite
		else if (i == dAtravessa) { foi = som = false; tick = 0; }
		else if (i == dRacha) { tick = tickR = 0; som = false; tocar("astro_racha"); } // o raio continua: quem racha a Terra é ele
		else if (i == dExplode)
		{
			rv.ativo = rv2.ativo = false; clarao(0.25); bateu = false; tocar("astro_terra"); // o golpe: só luz, com a Terra inteira na frente dela. A crosta se solta em passoFinal
		}
		else { visivel[a.lado] = true; passoF = 0; a.pos = longe() + V(0, -4.4, 201.6); a.dir.set(0, 0, 1); tocar("vento"); }
	}
	else if (qual == purgatorio) // Purgatório Carmesim: do corte nasce um dragão de fogo, que leva o rival ao céu e volta com ele
	{
		if (i == 0) { a.pos = soma(p0, dir, 8); a.pos.y = 0; olhar(a, dir); v.pos = p0; olhar(v, -dir); fera = Fera(); fera.esc = 2.4; fera.nasce = 0; fera.a = 1; foi = bateu = caiu = som = false; tick = tickR = 0; ang = -1; jogo.saida.abafar(1.1); }
		else { passoF = 0; fera.visivel = false; visivel[v.lado] = false; som = caiu = false; tick = tickR = 0; tocar("vento"); a.pos = soma(p0, dir, 17); a.pos.y = 0; olhar(a, dir); }
	}
	else if (qual == tengai) { passoF = 0; v.vida = 0; chegaFim(); } // Tengai Shinsei: a batida já passou, em tBate. Ele fica no ar, contemplando o que sobrou
	else if (qual == meteoro) // Galáxia Apagada: ele alcança a esfera que saiu da Terra e a empurra, com o rival lá dentro, contra a lua. Ela come a lua, depois o sol e a Via Láctea. Os trechos de fObserva a fSistema (Marte e o sistema solar) estão cortados: ver cortado()
	{
		luzPropria = true; planeta = Planeta(); galaxia.ativo = massa.ativo = cacos.ativo = orbitas.ativo = marte.ativo = foi = som = caiu = bateu = berrou = false; for (Mundo& q : mundos) q.ativo = false; piso = 0; ang = -1; tick = tickR = 0; vez = 0;
		auto vazio = [&](double luz_) { mostrarAstro(Espaco::lua, longe()); astro.lua = astro.clarao = esfera.ativo = false; visivel[0] = visivel[1] = false; jogo.tremor = 0; if (luz_ > 0) clarao(luz_); }; // só as estrelas em volta
		switch (i)
		{
		case fSai: apaga(); arremata(); v.vida = 0; aoEspaco(Espaco::terra); terra.racha = terra.ex = terra.fogo = terra.onda = 0; visivel[0] = visivel[1] = true; tocar("sonico"); tocar("tremor"); break;
		case fLua: aoEspaco(Espaco::lua); visivel[0] = visivel[1] = true; astro.verde = 1; astro.giro = -1.2; tocar("voo"); tocar("flash_raio"); break; // girada para rachar de onde ele bate
		case fObserva: vazio(0.6); visivel[a.lado] = true; tocar("vento"); tocar("tremor"); break;
		case fMarte: vazio(0.5); visivel[a.lado] = true; tocar("voo"); tocar("sonico"); break;
		case fChao: vazio(0.9); visivel[a.lado] = true; piso = longe().y; marte = { true, 0, 0, 0 }; tocar("vento"); break;
		case fGira: vazio(0.6); tocar("tremor"); tocar("vento"); break;
		case fConsome: vazio(0.5); tocar("sonico"); tocar("decola_forte"); break;
		case fSistema: aoEspaco(Espaco::sol); astro.tam = 0.5; orbitas = { true, 0, {} }; tocar("vento"); break;
		case fSol: aoEspaco(Espaco::sol); clarao(0.8); tocar("sonico"); astro.alvo = V(-0.90, -0.10, 0.42).normaliza(); visivel[a.lado] = true; tocar("vento"); break;
		case fGalaxia: vazio(1); galaxia.ativo = true; galaxia.onda = galaxia.puxa = 0; tocar("vento"); break;
		default: vazio(0.8); astro.brilho = 0; visivel[a.lado] = true; passoF = 0; a.pos = longe() + V(0, -1.32, 188.6); a.dir.set(0, 0, -1); tocar("vento"); break;
		}
	}
	else // Último Pôr do Sol: o Final Flash sobe para o céu, atravessa o sol, e o sol se apaga atrás dele
	{
		if (i == 0) estouro(15, 10, 7, "#cfcbe0", "#141218");
		else if (i == 1) { aoEspaco(Espaco::sol); rOrig = longe() + V(-78, -46, 158); rDir = longe() - rOrig; rDir.normaliza(); astro.alvo = -rDir; som = false; tocar("flash_raio"); }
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
		if (t >= 0.35 && !foi) { foi = true; tocar("amaterasu"); tocar("fogao"); clarao(0.25); jogo.congelar(0.12); tremor(0.7); dano(60); sofre("agonia"); }
		if (foi) { v.fogoNegro = 3; brasa.forca = 0.35; brasa.cor = LAVA; brasa.onde = no(v.pos, 0); }
		filma(a.pos, -2.1 + 0.3 * k, 0.95, 1.8, 0, 42, 20, t < 0.03); cam.olha = no(v.pos, 1.05); break;
	default: // de frente para a câmera, sem olhar para trás
		ceuFecha(0.65, 4.1 + t); luzPropria = true; sol = 1.6; luzCeu = 1.05; a.aura = 0; v.fogoNegro = 3; brasa.forca = 0.35; brasa.cor = LAVA; brasa.onde = no(v.pos, 0);
		if (t < 4 && (tick -= dt) <= 0) { tick = 1.1; tocar("fogo"); }
		if (t >= 3.2 && !caiu) { caiu = true; arremata(); v.vida = 0; matou = true; po(v.pos, 2); tremor(0.25); tocar("punho_forte"); }
		cam.pos = soma(a.pos, a.dir, 2.7 - 0.3 * suave(lim(t / 6))); cam.pos.y = 1.4; cam.olha = soma(soma(a.pos, dir, 5), lado, 0.75); cam.olha.y = 1.25; cam.fov = 35; cam.k = 40; corta(t < 0.03); encerramento(5.2); break;
	}
	else if (qual == aco) switch (i)
	{
	case dRaio: // o raio colossal: o rival se desfaz no instante em que ele encosta, e a ilha inteira afunda debaixo dele
	{
		constexpr double TOCA = 0.35, SOME = 2.1; const int nn = t < TOCA ? 0 : t < ALTO ? 1 : jogo.praca && t >= CEU ? 3 : 2; const bool troca = nn != ang; ang = nn; const double pulsa = 1 + 0.05 * std::sin(t * 43), w = lim((t - ALTO) / (dura(dRaio) - ALTO)); a.aura = 1; luzPropria = true; tocar("olhos_max_fundo"); // um zumbido só, do começo ao fim do raio
		/** o raio com r metros de raio, até o fundo do chão */
		auto raio = [&](const V& ate_, double r) { alvoRaio = ate_; const double d = raioOlhos(1, 1); olhos.larg = r / 0.16; olhos.comp = d * (rOrig.y + 3) / std::fmax(0.5, rOrig.y - ate_.y); };
		if (nn < 2)
		{
			const double e = std::fmax(0.0, t - TOCA); a.pos = a1; a.pos.y = y0 + std::sin(t * 3) * 0.05; olhar(a, va); sol = 1.5 - 0.8 * lim(e); luzCeu = 1 - 0.4 * lim(e); some = lim((e - 0.12) / (SOME - 0.12)); v.pos = soma(p0, va, 0.7 * suave(some)); v.pos.y = 0.35 * suave(lim(e / 0.5)); olhar(v, -va); const V m = v.pos + V(0, 0.95, 0);
			raio(nn ? m : soma(p0, va, -0.2) + V(0, 0.95, 0), (nn ? mix(1.5, 2.3, lim(e / 1.6)) : mix(0.25, 1.5, lim(t / TOCA))) * pulsa); tremor(0.5 + 0.4 * lim(e)); brasa.forca = lim(e * 2);
			if (nn && !bateu) { bateu = true; arremata(); v.vida = 0; quadroForte(m); clarao(1.1); tocar("explosao"); tocar("fogao"); jogo.tremor = 1.3; onda(m, "#ffffff", 16, 0.6); onda(m, cor, 28, 0.9); pedra(no(p0, 0.2), 30, 2, 18); poRasteiro(p0, 16, 1.4); }
			if (nn && some < 1) // o corpo vira brasa e cinza, e o raio leva tudo embora
			{
				for (int x = 0; x < 5; x++) { const V p = m + V(ale(-0.35, 0.35), ale(-0.9, 0.85), ale(-0.35, 0.35)); brilho(p, rDir * ale(9, 26) + solto(2.4), x % 3 ? "#ff7a30" : "#ffd9a0", ale(0.03, 0.12), ale(0.25, 0.6)); }
				for (int x = 0; x < 2; x++) poeira(m + V(ale(-0.4, 0.4), ale(-0.9, 0.9), ale(-0.4, 0.4)), rDir * ale(5, 14) + V(0, ale(0, 2), 0), x ? "#1c1210" : "#3a201a", ale(0.12, 0.4), ale(0.4, 0.9), 1.4, 0.7);
			}
			if (some >= 1 && !caiu) { caiu = true; visivel[v.lado] = false; onda(m, cor, 9, 0.4); }
			if (nn && (tick -= dt) <= 0) { tick = 0.2; po(p0, 1.4); pedra(soma(p0, lado, ale(-4, 4)), 4, 1, 13); }
			if (!nn) { cam.pos = a.pos; cam.pos.soma(va, -4.4).soma(lado, 2.6); cam.pos.y = a.pos.y + 2.7; cam.olha = soma(a.pos, va, 5); cam.olha.y = a.pos.y - 1; cam.fov = 64; cam.k = 14; }
			else { cam.pos = p0; cam.pos.soma(lado, 6.4 - 1.5 * suave(some)).soma(va, 1.6); cam.pos.y = 1.5; cam.olha = no(soma(p0, va, 0.3), 1.2); cam.fov = 44; cam.k = 12; } // de lado, colado nele: a silhueta contra o raio
		}
		else // de longe: uma coluna do tamanho de um prédio, saindo dele lá no alto
		{
			if (troca && nn == 2) { visivel[v.lado] = false; some = 1; if (!ruina.viva) abre(p0, p0, LAVA, 13); clarao(0.8); tocar("estrondo"); onda(p0, "#ffffff", 110, 1.4); detritos(p0, p0, LAVA, 2, 26); tick = tickR = 0; vez = 0; if (jogo.praca) levarCidade(-1); }
			if (troca && nn == 3) { clarao(0.6); tocar("sonico"); onda(p0, "#ffffff", 210, 1.8); }
			const double alcance = jogo.praca ? frente() : 0; if (jogo.praca) levarCidade(alcance);
			a.pos = soma(p0, va, -26); a.pos.y = (jogo.praca ? 118 : 66) + 3 * w; olhar(a, va); raio(p0 + V(0, -1, 0), mix(5, 9.5, suave(w)) * pulsa); sol = 0.7 - 0.3 * w; luzCeu = 0.6 - 0.2 * w; brasa.forca = 1; brasa.onde = p0; tremor(0.6 + 0.4 * w);
			ruina.tomba = V(); ruina.corte = mix(6, 12, suave(w)); ruina.fundo = mix(13, 22, w); ruina.piso = mix(2.6, 7, w); ruina.racha = mix(20, 95, w); ruina.arranca = 1 + 0.5 * w; ruina.calor = ruina.acende = 1; ruina.queima = mix(12, 40, w); ruina.queimado = 1;
			if ((tickR -= dt) <= 0) { tickR = 0.17; const double an = ale(0, 6.28), d = jogo.praca ? 14 + alcance * ale(0.2, 1) : mix(16, 72, w) * ale(0.6, 1.1); geiser(V(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d), 10 + w * 24, 1.4 + w * 3, LAVA); }
			if ((tick -= dt) <= 0) { tick = 0.16; const double an = ale(0, 6.28), d = 10 + (jogo.praca ? alcance : 62 * w) * ale(0.4, 1); const V p(p0.x + std::cos(an) * d, 0, p0.z + std::sin(an) * d); explosao(p, sorte(0.5) ? cor : "#ffb27a", 5 + w * 9); detritos(p, p, LAVA, 1.4 + w * 1.6, 7); if (vez++ % 3 == 0) onda(p0, cor, 40 + 70 * w, 0.9); vez %= 3; }
			for (const double s : { 3.6, 4.5, 6.7, 8.2 }) if (t - dt < s && t >= s) tocar("explosao"); // poucas e fora de compasso: em intervalos iguais viram metralhadora
			if (nn == 3) { const double s = lim((t - CEU) / (dura(dRaio) - CEU)); cam.pos = soma(p0, doAlto, 150 + 30 * s); cam.pos.y = 138 + 36 * s; cam.olha = no(p0, 26); cam.fov = 60; cam.k = 30; corta(troca); break; } // do alto dos prédios: a cidade inteira afunda em volta do raio
			if (jogo.praca) { cam.pos = rua; cam.olha = no(p0, 34); cam.fov = 64; cam.k = 30; corta(troca); break; } // do fim da rua, com o raio lá no fundo e a destruição vindo
			cam.pos = soma(soma(p0, lado, 118 + 34 * w), va, -20); cam.pos.y = 20 + 26 * w; cam.olha = no(soma(p0, va, -10), 32); cam.fov = 58; cam.k = 30;
		}
		corta(troca); break;
	}
	case dEntra: // do espaço: ele está lá embaixo, na ilha, e o raio já nasce para dentro da Terra. Deste lado só se vê um ponto em brasa; nada vem de fora
	case dAtravessa: // o raio sai pelo lado da noite e some no espaço
	case dRacha: // e não para: as rachaduras correm o planeta inteiro
	case dExplode: // até ele não aguentar
	{
		constexpr double SAI = 0.3; const double antes = i == dEntra ? 0 : i == dAtravessa ? 2.8 : i == dRacha ? 6.4 : 9.6; // os segundos dos trechos que já passaram, em duracoes()
		const double r = i == dEntra ? mix(0.015, 0.05, k) : i == dAtravessa ? mix(0.05, 0.34, k) : i == dRacha ? mix(0.34, 1, std::pow(k, 1.4)) : 1; passoTerra(dt, r, i == dExplode ? t - SOLTA : -1); tomadaTerra(antes + (i == dExplode ? std::fmax(0.0, t - SOLTA) : t)); // a câmera só é empurrada quando a crosta se solta
		const V o = longe(), n_ = ondeCai(), entra = o + n_ * RT, sai = o - n_ * RT; terra.eixo = -n_;
		if (i == dExplode) // três tempos: o golpe, a crosta se soltando em volta do planeta e a deriva
		{
			const double f = t - SOLTA; terra.entra = terra.sai = 0; terra.golpe = suave(lim(t / 0.3)) * (1 - suave(lim((f + 0.05) / 0.7))); terra.ar = lim(t / SOLTA); terra.vaza = f < 0 ? 1 : expo(-f * 0.9);
			if (f < 0) { tremor(0.12); break; }
			if (!bateu) { bateu = true; clarao(0.45); jogo.tremor = 1.4; for (int x = 0; x < 45; x++) { V q = solto(); q.normaliza(); brilho(o + q * RT, q * ale(12, 60), x % 3 ? "#ff8a40" : "#ffe2b0", ale(0.4, 1.4), ale(1.2, 2.4)); } }
			cam.pos = cam.pos + solto(1.6 * expo(-f * 2.4)); tremor(0.9 * expo(-f * 1.2)); break;
		}
		const double e = i == dEntra ? 0 : i == dAtravessa ? std::fmax(0.0, t - SAI) : 9, resta = i == dRacha ? std::fmax(0.12, lim((3.18 - t) * 3.2)) : 1, pulsa = (1 + 0.06 * std::sin(terra.t * 41)) * resta, grosso = i == dRacha ? 1 + 0.45 * k : 1; // no fim o raio afina: o fôlego antes da explosão
		terra.entra = suave(lim(i == dEntra ? t / 0.6 : 1)) * resta; terra.sai = suave(lim(e / 0.4)) * resta; terra.vaza = i == dRacha ? suave(lim((k - 0.3) / 0.7)) : 0;
		{ const double arde = (1 + 0.14 * std::sin(terra.t * 9) + 0.06 * std::sin(terra.t * 23)) * terra.entra; brilho(entra + n_ * 0.6, {}, "#ff4a14", 4.2 * arde, 0.08); brilho(entra + n_ * 0.6, {}, "#ffd9a0", 1.5 * arde, 0.08); if (sorte(0.35)) { V q = solto(); q = q - n_ * q.ponto(n_); brilho(entra + n_ * 0.5 + q, q * 2 + n_ * ale(0.4, 1.6), "#ff7a30", ale(0.12, 0.35), 0.7); } } // o ponto em brasa: pequeno, pulsando, com fagulhas rente ao chão
		if (i == dEntra) // o outro lado esquenta antes de estourar
		{
			const double incha = lim((t - 1.5) / 1.3); if (incha > 0) { brilho(sai - n_, {}, "#ff4a14", 16 * incha * incha, 0.08); brilho(sai + solto(6 * incha), -n_ * ale(3, 16) * incha, "#ff9a50", ale(0.3, 0.9), 0.6); }
			tremor(0.35 + 0.3 * k); // calado, só com a música: é o silêncio que faz a saída do raio estourar
		}
		else if (e > 0)
		{
			if (i == dAtravessa && !foi)
			{
				foi = true; clarao(0.45); tocar("barreira_forte"); jogo.tremor = 1.4; explosao(sai - n_ * 9, cor, 17); explosao(sai - n_ * 15, "#ffb27a", 12); onda(sai - n_ * 8, "#ffffff", 60, 1); onda(sai - n_ * 8, cor, 105, 1.6);
				for (int x = 0; x < 70; x++) brilho(sai, (-n_ + solto(0.8)) * ale(20, 95), x % 3 ? "#ff8a40" : "#ffe2b0", ale(0.4, 1.7), ale(0.9, 1.6));
			}
			mostrar(rv, o - n_ * (RT - 9), -n_, 900 * lim(e / 0.35), 4.6 * grosso * pulsa, terra.t);
			brilho(sai - n_ * 9, {}, "#ff5a20", 22 * grosso * pulsa, 0.08); for (int x = 0; x < 4; x++) brilho(sai - n_ + solto(3), (-n_ + solto(0.7)) * ale(14, 62), x % 3 ? "#ff7a30" : "#ffd9a0", ale(0.4, 1.4), ale(0.6, 1.1));
			if ((tick -= dt) <= 0) { tick = i == dRacha ? 0.45 - 0.2 * k : 0.45; onda(sai, cor, 46, 0.9); } if (!som) tocar("olhos_max_fundo"); tremor(i == dRacha ? 0.4 + 0.5 * k : 0.5);
		}
		if (i == dRacha)
		{
			if ((tickR -= dt) <= 0) { tickR = mix(0.3, 0.12, k); V q(ale(-0.85, 0.85), ale(-0.85, 0.85), 0.8); q.normaliza(); if (std::acos(std::fmax(-1.0, std::fmin(1.0, q.ponto(n_)))) < r * 3.6 - 0.35) { explosao(o + q * (RT + 1), "#ff6a1a", ale(2.5, 6.5)); brilho(o + q * (RT + 1), q * ale(8, 20), "#ffd9a0", ale(0.8, 1.6), 0.8); } } // o chão estoura por onde a rachadura já passou
			if (t >= 2.88 && !som) { som = true; jogo.saida.abafar(0.32); } // cala um instante antes de ele explodir
		}
		cam.pos = cam.pos + solto(0.12 + 0.3 * (e > 0 ? expo(-e * 2) : 0) + (i == dRacha ? 0.35 * k * resta : 0)); break;
	}
	default: // sobe com as mãos na cintura, com a câmera parada
	{
		const double q = 1 - std::fmin(1.0, t / 2.2), s = 1 - q * q * q; passoTerra(dt, 1, EXPLODE - SOLTA + t); terra.vaza = expo(-(EXPLODE - SOLTA + t) * 0.9); terra.golpe = 0; terra.ar = 1; a.pos.y = longe().y + mix(-4.4, -1.32, s) + std::sin(t * 1.5) * 0.035 * s; a.dir.set(0, 0, 1); a.aura = 0; tomadaTerra(13 + t); encerramento(4.2); break;
	}
	}
	else if (qual == purgatorio) switch (i)
	{
	case 0:
	{
		constexpr double NASCE = 1.0, VIRA = 3.1, BATE = 4.5; const int nn = t < NASCE ? 0 : t < VIRA ? 1 : t < BATE ? 2 : 3; const bool troca = nn != ang; ang = nn; escurece(0.9); a.aura = nn ? 0.2 : 0; corteEspada(false, nn ? 0.9 : 0.5);
		if (troca && nn == 1) // o corte abre: o dragão sai do chão com o rival na boca
		{
			clarao(1); quadroForte(v.meio()); jogo.congelar(0.08); jogo.tremor = 1.3; tocar("brasa_explosao"); tocar("brasa_dragao"); onda(p0, cor, 26, 0.8); poRasteiro(p0, 18, 1.4); pedra(p0, 26, 1.6, 18); geiser(p0, 16, 2.6, LAVA); limparPerto(p0, 34);
			a.pos = soma(p0, dir, 17); fera.visivel = true; sofre("agonia");
		}
		if (troca && nn == 2) { tocar("brasa_dragao"); tocar("vento"); }
		if (nn == 0) { brasa.forca = 0.7 + 0.1 * std::sin(t * 21); tremor(0.05); incendio(p0, 4, 15, 1, 0.7); filma(a.pos, 3.5 - 0.5 * t, -1.5, 0.75, 1.2, 50, 14, t < 0.03); break; } // um instante sem som
		if (nn < 3)
		{
			const double u = nn == 1 ? (t - NASCE) / (VIRA - NASCE) : (t - VIRA) / (BATE - VIRA); fera.t = t; fera.nasce = nn == 1 ? lim(0.35 + u * 2.5) : 1; fera.a = 1; fera.voar(t * 2.1, nn == 1 ? suave(lim(u * 3)) * (1 - suave(lim(u * 1.6 - 0.6))) : 0, nn == 1 ? 0.5 : 0.85);
			if (nn == 1) { fera.giro = std::atan2(dir.x, dir.z) + u * 1.5; fera.inclina = -1.25; fera.pos = no(p0, mix(-7, 58, std::pow(u, 1.45))); }
			else { fera.giro = std::atan2(dir.x, dir.z); fera.inclina = 1.12; fera.pos = soma(p0, dir, -24 * (1 - std::pow(u, 1.5))); fera.pos.y = mix(62, 3, std::pow(u, 1.5)); }
			v.pos = fera.goela(); v.pos.y = std::fmax(0.0, v.pos.y - 0.95); ardeFera(3, 1.5); tocar("brasa_corre"); tremor(0.25 + 0.3 * u); brasa.forca = 0.9; incendio(p0, 2, 13, 1, 1.1);
			ruina.acende = 1; ruina.racha = 34 + 4 * u; ruina.calor = 0.8; ruina.queima = 16; ruina.queimado = 0.9;
			if (nn == 1) { cam.pos = soma(soma(p0, dir, 20), lado, 9); cam.pos.y = 0.9; cam.olha = fera.pos; cam.olha.y = std::fmax(3.0, fera.pos.y * 0.86); cam.fov = 70; }
			else { cam.pos = soma(soma(p0, dir, 21), lado, -11); cam.pos.y = 1.3; cam.olha = fera.pos; cam.olha.rumo(no(p0, 4), 0.25 + 0.4 * u); cam.fov = 66; }
			cam.k = 30; corta(troca); break;
		}
		if (troca) // e cai com ele
		{
			abre(p0, p0, LAVA, 14); v.pos = p0; estouro(16, 11, 7, "#ffc23d", "#2a120a"); matou = true; visivel[v.lado] = false; detritos(p0, p0, LAVA, 2, 22); onda(no(p0, 0.5), cor, 60, 1.3); tocar("brasa_final"); tickR = 0.3; caiu = false;
		}
		const double e = t - BATE, g = suave(lim(e / 0.7)); ruina.corte = 3 + 4 * g; ruina.fundo = 1 + 4 * g; ruina.piso = 2 + 2 * g; ruina.arranca = g; ruina.racha = 20 + 26 * lim(e); ruina.acende = 1; ruina.calor = 1; ruina.queima = 8 + 12 * g; ruina.queimado = 1; brasa.forca = 1;
		fera.a = 1 - lim(e / 0.25); fera.nasce = 1 - lim(e / 0.3); if (e > 0.3) fera.visivel = false; tremor(0.8 * (1 - lim(e / 1.8))); incendio(p0, 6, 24, 2, 1.7); tocar("brasa_incendio");
		if ((tickR -= dt) <= 0) { tickR = 0.42; const double an = ale(0, 6.28); geiser(soma(p0, { std::cos(an), 0, std::sin(an) }, ale(7, 16)), ale(9, 18), 1.6, LAVA); brasas(p0, LAVA, 14, 40); }
		cam.pos = soma(soma(p0, dir, 30 + 2.5 * e), lado, 17); cam.pos.y = 3.2 + e; cam.olha = no(p0, 7.5); cam.fov = 64; cam.k = 20; corta(troca); break;
	}
	default: // ele de frente, a capa no vento, e o purgatório ardendo lá atrás
	{
		const double fica = 1 - suave(lim((t - 1) / 1.2)); escurece(0.8); a.aura = 0; constexpr double GUARDOU = GUARDA_PURGATORIO + GUARDA_CLIQUE; if (t < GUARDOU) corteEspada(false, 0.25 + 0.9 * fica); brasa.forca = 0.75 + 0.06 * std::sin(t * 9); ruina.acende = 0.9; matou = true; v.vida = 0;
		if (t >= GUARDOU && !som) { som = true; tocar("brasa_guarda"); }
		incendio(p0, 5, 19, 1, 1.5); tocar("brasa_incendio_fundo"); if ((tick -= dt) <= 0) { tick = t < 5 ? 1.3 : 4; brasas(soma(a.pos, dir, -4), LAVA, 9, 30); }
		if ((tickR -= dt) <= 0) { tickR = ale(2.2, 3.6); geiser(soma(p0, lado, ale(-12, 12)), ale(8, 14), 1.6, LAVA); }
		filma(a.pos, 3.4 - 0.7 * suave(lim(t / 6)), -0.75, 1.05, 1.22, 44, 40, t < 0.03); cam.olha.soma(lado, 0.35); encerramento(3.4); break;
	}
	}
	else if (qual == tengai) { contempla(dt); encerramento(3.2); }
	else if (qual == meteoro) switch (i)
	{
	case fSai: // a esfera sai da Terra com o rival grudado na frente. Um risco verde sai da ilha atrás dela: é ele, que a alcança e a empurra com as duas mãos
	{
		constexpr double ALCANCA = 1.9, FRENTE = 3.4; const V c = longe(), solo = c + ILHA * RT; V u(0.5, 0.05, 0.86); u.normaliza(); V h(u.x, 0, u.z); h.normaliza(); const V l(-h.z, 0, h.x); const double e = std::fmax(0.0, t - ALCANCA); passoTerra(dt, 0, -1); astro.t += dt; sol = 2; luzCeu = 1.1; a.aura = 1;
		const V p = soma(solo, u, 6 + 15 * std::fmin(t, ALCANCA) + 14 * e + 9 * e * e), fim_ = soma(p, u, -ESFERA * 0.97) - h * 1.05 - V(0, 1.42, 0); bolona(p, ESFERA, 0.35 + 0.15 * lim(e)); v.pos = soma(p, u, ESFERA - 0.35) - V(0, 0.95, 0); olhar(v, h); olhar(a, h);
		if (!e) // o cometa dele: sai da ilha e chega nela
		{
			const double w = std::pow(lim((t - 0.35) / (ALCANCA - 0.35)), 1.5); a.pos = solo - V(0, 1, 0); a.pos.rumo(fim_, w); if (t > 0.35) { if (!som) { som = true; tocar("decola_forte"); onda(solo, "#ffffff", 14, 0.6); onda(solo, cor, 24, 0.8); } brilho(a.meio(), {}, "#e8ffdc", 3.2, 0.08); for (int x = 0; x < 4; x++) brilho(a.meio() + solto(0.5), u * -3 + solto(1), x % 2 ? cor : "#d8ffc4", ale(0.7, 1.6), 1); }
		}
		else
		{
			if (!foi) { foi = true; clarao(0.6); tocar("punho_forte"); tocar("sonico"); tocar("explosao"); jogo.tremor = 1.1; const V m = soma(p, u, -ESFERA); onda(m, "#ffffff", 26, 0.6); onda(m, cor, 44, 0.9); for (int x = 0; x < 30; x++) brilho(m, (u * -0.6 + solto(1)) * 30, x % 2 ? cor : "#d8ffc4", ale(0.3, 1), 0.8); } // as mãos batem nela, e ela dispara
			a.pos = fim_; faiscas(soma(p, u, -ESFERA), cor, 1.6, 1, 0.04); tremor(0.35); if ((tick -= dt) <= 0) { tick = 0.3; tocar("ki"); tocar("voo"); }
			for (int x = 0; x < 3; x++) { V q = solto(); q.normaliza(); brilho(soma(p, q, ESFERA), u * -26, x % 2 ? cor : "#d8ffc4", ale(0.3, 0.8), 0.7); }
		}
		const int nn = t < ALCANCA + 0.12 ? 0 : t < FRENTE ? 1 : 2;
		if (!nn) { const V m = soma(solo, u, 26); cam.pos = soma(m, l, 84) + V(0, 12, 0); cam.olha = soma(m, u, -4 + 5 * t); cam.fov = 50; cam.k = 40; } // de lado: a Terra ficando para trás e o risco indo atrás dela
		else if (nn == 1) { cam.pos = soma(soma(p, l, 5 + 0.6 * e), u, -ESFERA - 13 - 2 * e) + V(0, 2.6, 0); cam.olha = p; cam.fov = 62; cam.k = 400; } // atrás dele: as mãos nela
		else { const double w = suave(lim((t - FRENTE) / (5.4 - FRENTE))); cam.pos = soma(soma(p, l, mix(2.4, 26, w)), u, ESFERA + mix(4.6, 21, w)) + V(0, mix(1, 7, w), 0); cam.olha = soma(soma(p, u, ESFERA * (1 - w)), l, 9 * w); cam.fov = 50; cam.k = 400; } // de frente: ele preso nela; a câmera foge e mostra a Terra lá atrás
		corta(nn != ang); ang = nn; break;
	}
	case fLua: // contra uma lua do tamanho de uma lua. A esfera não atravessa de uma vez: fura, a lua inteira racha, estoura, e tudo o que era lua cai dentro dela, que fica maior
	{
		constexpr double TOCA = 1.9, PARTE = 3.3, PUXA = 4; const V c = longe(); V u(0.80, -0.131, -0.585); u.normaliza(); V h(u.x, 0, u.z); h.normaliza(); const V l(-u.z, 0, u.x); const double fura = lim((t - TOCA) / (PARTE - TOCA)), e = std::fmax(0.0, t - PARTE), engole = suave(lim((t - PUXA - 0.15) / 2.2)); sol = 2; luzCeu = 1; a.aura = 1;
		const double onde = -(RLUA + ESFERA - 1) + (t < TOCA ? (t - TOCA) * 52 : 15 * fura * fura + 40 * suave(lim(e / 1.6))); const V p = soma(c, u, onde); bolona(p, ESFERA + 2 * fura + 20 * engole, 0.4 + 0.2 * fura + 0.4 * engole);
		if (t < PARTE) { a.pos = soma(p, u, -ESFERA * 0.97) - h * 1.05 - V(0, 1.42, 0); de = a.pos; } else { a.pos = soma(de, u, -24 * (1 - expo(-e * 1.6))); brilho(a.meio(), {}, cor, 2.4, 0.08); } olhar(a, h); v.pos = soma(p, u, ESFERA - 0.35) - V(0, 0.95, 0); olhar(v, h);
		if (!bateu) { for (int x = 0; x < 3; x++) { V q = solto(); q.normaliza(); brilho(soma(p, q, ESFERA), u * -24, x % 2 ? cor : "#d8ffc4", 0.5, 0.6); } brilho(a.meio(), {}, "#e8ffdc", 1.4, 0.08); } tremor(t < TOCA ? 0.2 : bateu ? 0.35 : 0.4 + 0.5 * fura);
		astro.racha = std::pow(fura, 1.3); astro.ex = e; astro.raioF = e ? 0.6 + 2.1 * (1 - expo(-e * 2.4)) : 0; astro.fogo = e ? std::fmin(1.0, e * 12) * expo(-std::fmax(0.0, e - 0.5) * 1.5) : 0; astro.clarao = !bateu; astro.suga = lim((t - PUXA) / 2.5);
		if (t >= TOCA && !foi) { foi = true; visivel[v.lado] = false; clarao(0.7); tocar("explosao"); tocar("astro_racha"); const V m = soma(p, u, ESFERA); onda(m, cor, 80, 1); onda(m, "#ffffff", 44, 0.6); jogo.tremor = 1.1; tick = 0.2; for (int x = 0; x < 40; x++) brilho(m, (-u * 0.7 + solto(1)) * 50, x % 2 ? cor : "#d8ffc4", ale(0.7, 2.2), 1); } // o rival some aqui, entre a esfera e o chão da lua
		if (foi && !bateu) { for (int x = 0; x < 3; x++) brilho(soma(p, u, ESFERA * 0.6) + solto(9), (-u * 0.8 + solto(1)) * 40, x % 2 ? cor : "#e8e4d8", ale(0.6, 1.8), 0.9); if ((tick -= dt) <= 0) { tick = 0.24; tocar("tremor"); } }
		if (t >= PARTE && !bateu) { bateu = true; quadroForte(c); clarao(1.2); tocar("astro_planeta"); jogo.tremor = 1.3; onda(c, cor, 260, 2); onda(c, "#ffffff", 140, 1.3); for (int x = 0; x < 60; x++) brilho(c, (u * 0.5 + solto(1)) * 110, x % 2 ? cor : "#d8ffc4", ale(1.2, 3.6), 1.4); }
		if (t >= PUXA) { if (!caiu) { caiu = true; tocar("ar_suga"); tocar("puxao_rinnegan"); tick = 0.4; } espiral(15, 80, "#e8e4d8", 6); if ((tick -= dt) <= 0) { tick = 0.5; tocar(vez++ % 3 ? "tremor" : "ar_suga"); onda(p, cor, massa.r * 1.9, 0.6); } } // os pedaços voltam, em espiral
		const int nn = t > TOCA - 0.25; if (!nn) { cam.pos = soma(soma(p, l, 38), u, -26) + V(0, 8, 0); cam.olha = soma(soma(cam.pos, u, 40), l, -31) - V(0, 6, 0); cam.fov = 56; cam.k = 400; } // ao lado deles: ele empurrando, o rival na frente, e a lua crescendo
		else { const double w = suave(lim((t - PUXA) / 2.6)); cam.pos = soma(soma(c, l, 150 + 14 * w), u, -78 + 30 * w) + V(0, 28, 0) + solto(1.6 * expo(-e * 2) * bateu + 0.3 * fura * !bateu); cam.olha = soma(c, u, -14 + 8 * lim(e)); cam.fov = 48; cam.k = 40; }
		corta(nn != ang); ang = nn; break;
	}
	case fObserva: // ele para e olha: a esfera, já com a lua dentro, segue sozinha para um ponto vermelho. Aí ele dispara e passa por ela
	{
		constexpr double COSTAS = 1.5, DISPARA = 2.55; const V o = longe(), alvo_ = o + V(92, 30, -520); const double u = lim(t / 3.9), f = lim((t - DISPARA) / 1.15); sol = 2; luzCeu = 0.9; a.aura = 0.45 + 0.55 * lim((t - DISPARA + 0.4) * 3); a.dir.set(0, 0, -1);
		V m = o + V(-28, 8, 34); m.rumo(o + V(20, 16, -190), u); bolona(m, 36, 0.8); planeta.ativo = true; planeta.r = 58; planeta.e = Eixos::de({}, -0.2, 0, 0.17); planeta.e.o = alvo_; planeta.giro = 0.6 + t * 0.03; planeta.bola = m - alvo_; planeta.bola.normaliza(); planeta.luz = 0.06 + 0.1 * u;
		const V de_ = o + V(0, -1.2 + std::sin(t * 1.7) * 0.04, 176); a.pos = de_; if (f > 0) { a.pos.rumo(alvo_ + V(0, 0, planeta.r), std::pow(f, 2.2)); const double longe_ = (a.pos - de_).tam(); brilho(a.meio(), {}, "#e8ffdc", 0.5 + longe_ * 0.022, 0.08); for (int x = 0; x < 4; x++) brilho(a.meio() + solto(0.3 + longe_ * 0.004), {}, x % 2 ? cor : "#d8ffc4", 0.3 + longe_ * 0.012, 0.9); }
		if (f > 0 && !foi) { foi = true; clarao(0.4); tocar("decola_forte"); tocar("sonico"); jogo.tremor = 0.9; onda(a.meio(), "#ffffff", 16, 0.6); onda(a.meio(), cor, 26, 0.8); } if ((tick -= dt) <= 0) { tick = 0.6; tocar("tremor"); }
		const int nn = t >= COSTAS; if (!nn) { cam.pos = a.pos + V(0.62 - 0.1 * t, 1.6, -2.1 + 0.12 * t); cam.olha = a.pos + V(0, 1.56, 0); cam.fov = 32; } // o rosto dele, aceso de verde
		else { cam.pos = o + V(1.5, 0.55, 184 - 0.5 * (t - COSTAS)); cam.olha = o + V(12, 6, -60); cam.fov = 46; }
		cam.k = 40; corta(nn != ang); ang = nn; break;
	}
	case fMarte: // ele entra em Marte sem frear
	{
		const V o = longe(); const double q = 1 - k, entra = suave(lim((k - 0.45) / 0.5)); sol = 2.2; luzCeu = 1; a.aura = 1; planeta.ativo = true; planeta.r = RMARTE; planeta.e = Eixos::de({}, -0.2, 0, 0.17); planeta.e.o = o; planeta.giro = 0.9 + 0.03 * t; planeta.luz = 0.12; planeta.bola = V(-0.6, 0.2, 0.7);
		a.pos = o + V(0, 6 * q, RMARTE + 1 + 190 * std::pow(q, 1.5)); a.dir.set(0, 0, -1); tremor(0.15 + 0.8 * entra); brilho(a.meio() + solto(0.4), V(0, 0, 30 + 60 * k), cor, 0.2, 0.5);
		for (int x = 0; x < 6 * entra; x++) brilho(a.pos + V(ale(-0.7, 0.7), ale(0, 1.9), -0.9), V(ale(-7, 7), ale(-7, 7), ale(20, 44)), x % 2 ? "#ff8a40" : "#ffd9a0", ale(0.08, 0.3), 0.4); if ((tick -= dt) <= 0) { tick = 0.3; tocar(entra > 0 ? "fogo" : "voo"); } // o ar pegando fogo na frente dele
		cam.pos = a.pos + V(2.6, 2.3, 12 - 5.5 * k) + solto(0.12 * entra); cam.olha = a.pos + V(0.4, 0.9, -60); cam.fov = 54 + 14 * k; cam.k = 400; corta(t < 0.03); break;
	}
	case fChao: // o chão de Marte: ele cai, crava as duas mãos na pedra e puxa. O céu começa a andar, e a esfera sobe no horizonte
	{
		constexpr double POUSA = 0.45, CRAVA = 1.5, GIRA = 2.3; const V o = longe(); const double e = std::fmax(0.0, t - CRAVA), forca = suave(lim((t - GIRA) / 1.4)), anda = std::pow(lim((t - GIRA) / (5.4 - GIRA)), 1.8), alt = mix(-0.27, 0.78, anda); sol = 2.1; luzCeu = 1.1; a.dir.set(0, 0, -1); a.aura = t < POUSA ? 1 : 0.35 + 0.65 * forca;
		a.pos = o; if (t < POUSA) { a.pos.y += 95 * (1 - t / POUSA); a.pos.z += 30 * (1 - t / POUSA); brilho(a.meio(), V(0, 40, 12), cor, 0.8, 0.5); } bolona(o + V(26, std::sin(alt) * 430, -std::cos(alt) * 430), 148, 0.5);
		marte.gira = alt + 0.27; marte.vel = 0.02 + 0.6 * anda; marte.crava = e ? 0.25 + 0.75 * suave(lim((t - CRAVA) / 3)) : 0;
		if (t >= POUSA && !bateu) { bateu = true; clarao(0.5); tocar("explosao"); tocar("pouso_forte"); jogo.tremor = 1.3; onda(o + V(0, 0.4, 0), "#ffe2c0", 26, 0.6); poMarte(o, 13, 46, 7); pedra(o + V(0, 0.2, 0), 26, 1.6, 15); }
		if (t >= CRAVA && !foi) { foi = true; clarao(0.35); tocar("punho_forte"); tocar("astro_racha"); jogo.tremor = 1.2; onda(o + V(0, 0.2, -0.6), cor, 22, 0.7); poMarte(o + V(0, 0, -0.6), 8, 24, 5); pedra(o + V(0, 0.2, -0.6), 20, 1.2, 12); tick = 0.2; }
		if (e) { tremor(0.2 + 0.55 * forca); for (int x = 0; x < 2; x++) { const double an = ale(0, 6.28), d = ale(0.6, 2 + 14 * marte.crava); brilho(o + V(std::cos(an) * d, 0.05, std::sin(an) * d - 0.6), V(0, ale(2, 9), 0), x % 2 ? cor : "#d8ffc4", ale(0.05, 0.16), 0.7); } if ((tick -= dt) <= 0) { tick = 0.34 - 0.14 * forca; tocar(vez++ % 2 ? "tremor" : "vento"); poMarte(o + V(ale(-9, 9), 0, ale(-12, 4)), 5, 6, 6); pedra(o + V(ale(-7, 7), 0.1, ale(-9, 2)), 4, 1, 9); faiscas(o + V(0, 0.4, -0.7), cor, 1, 2, 0.02); } }
		const int nn = t < 1.05 ? 0 : t < GIRA ? 1 : 2;
		if (!nn) { cam.pos = o + V(5.6, 0.7, 7.4); cam.olha = o + V(0.4, 1.4 + 5 * lim(1 - t / POUSA), -3); cam.fov = 58; cam.k = 40; }
		else if (nn == 1) { cam.pos = o + V(1.7, 0.75, -3) + solto(0.03 * (e > 0)); cam.olha = o + V(0, 0.75, -0.2); cam.fov = 46; cam.k = 40; } // as mãos entrando na pedra
		else { cam.pos = o + V(-3 - 0.5 * anda, 1.5, 7.6 + 1.5 * anda) + solto(0.03 + 0.05 * forca); cam.olha = o + V(1.5, 3 + 5.5 * anda, -12); cam.fov = 68; cam.k = 40; } // atrás dele: o céu gira e ela enche a imagem
		corta(nn != ang); ang = nn; break;
	}
	case fGira: // de fora: um ponto verde leva o planeta inteiro em volta, cada vez mais rápido, e o arremessa na esfera
	{
		constexpr double SOLTA = 3.3; const V o = longe(); const double g = 9.42478 * std::pow(lim(t / SOLTA), 2.1), f = lim((t - SOLTA) / (4.6 - SOLTA)), c = -310 + 85 * std::pow(f, 1.8); auto& S = planeta; sol = 2.2; luzCeu = 1;
		S.ativo = true; S.r = RMARTE; S.e = Eixos::de({}, -0.2, 0, 0.17); S.e.o = o + V(c, 0, 0); S.giro = 0.6 + g + 0.2 * f; bolona(o + V(mix(340, 215, k), 0, 0), 38, 0.9); S.bola = V(1, 0, 0); S.luz = 0.3 + 0.35 * f;
		const V ele = S.e.ponto(V(std::cos(g), 0, -std::sin(g)) * (RMARTE + 1.5)); brilho(ele, {}, cor, 9 + 2 * std::sin(t * 23), 0.08); brilho(ele, {}, "#e8ffdc", 4.5, 0.08); for (int x = 0; x < 3; x++) brilho(ele + solto(1.5), {}, x ? cor : "#d8ffc4", ale(1.4, 3), 0.5 + 0.4 * k); // o rastro dele em volta do planeta
		if (t < SOLTA) { tremor(0.12 + 0.4 * lim(t / SOLTA)); if ((tick -= dt) <= 0) { tick = 0.6 - 0.12 * t; tocar(vez++ % 2 ? "vento" : "tremor"); if (t > 1.8) tocar("voo"); } if (t >= SOLTA - 0.3 && !som) { som = true; jogo.saida.abafar(0.35); } }
		else { if (!foi) { foi = true; clarao(0.8); tocar("sonico"); tocar("decola_forte"); tocar("explosao"); jogo.tremor = 1.2; onda(ele, "#ffffff", 150, 1); onda(ele, cor, 230, 1.4); } tremor(0.5); for (int x = 0; x < 6; x++) { V q = solto(); q.normaliza(); if (q.x > 0) q.x = -q.x; brilho(S.e.o + q * RMARTE, V(-40, 0, 0), x % 2 ? cor : "#d8906a", ale(1, 3), 0.8); } }
		const int nn = t >= SOLTA; if (!nn) { cam.pos = o + V(-120 - 8 * k, 52, 345 - 20 * k); cam.olha = o + V(-110, 0, 0); cam.fov = 52; } // o planeta de um lado, ela do outro
		else { cam.pos = o + V(-470, 44, 150) + solto(0.8 * (1 - f)); cam.olha = o + V(-200, 0, 0); cam.fov = 54; } // de trás: o planeta indo embora na direção dela
		cam.k = 40; corta(nn != ang); ang = nn; break;
	}
	case fConsome: // Marte contra a esfera. O planeta para, racha, estoura, e tudo o que era planeta é puxado para dentro dela
	{
		constexpr double TOCA = 1.4, PARTE = 3.6, PUXA = 4.3, COSTAS = 5.4, R0 = 38; const V o = longe(); const double vem = lim(t / TOCA), aperta = lim((t - TOCA) / (PARTE - TOCA)), e = std::fmax(0.0, t - PARTE), engole = suave(lim((t - PUXA - 0.15) / 2.9)); auto& S = planeta; auto& M = massa; sol = 2.2; luzCeu = 1;
		const V toca = o + V(RMARTE + R0 - 2, 0, 0); bolona(o + V((RMARTE + R0 - 2) * (1 - 0.35 * engole), 0, 0), R0 + 4 * aperta + 46 * engole, 0.5 + 0.15 * aperta + 0.35 * engole);
		S.ativo = t < PUXA + 3; S.r = RMARTE; S.e = Eixos::de({}, -0.2, 0, 0.17); S.e.o = o + V(-225 * std::pow(1 - vem, 1.15), 0, 0); S.giro = 10.22 + 0.35 * std::fmin(t, TOCA) + 0.02 * t; S.bola = M.p - S.e.o; S.bola.normaliza(); S.luz = 0.4 + 0.9 * vem * vem;
		S.racha = t < TOCA ? 0 : 0.02 + 0.98 * std::pow(lim((t - TOCA) / (PARTE - TOCA - 0.15)), 1.3); S.ex = e; S.raioF = e ? 0.6 + 2.1 * (1 - expo(-e * 2.4)) : 0; S.fogo = e ? std::fmin(1.0, e * 12) * expo(-std::fmax(0.0, e - 0.6) * 1.3) : 0; S.suga = lim((t - PUXA) / 2.9);
		if (t >= TOCA && !foi) { foi = true; clarao(0.8); tocar("explosao"); tocar("astro_racha"); tocar("punho_forte"); jogo.tremor = 1.2; const V m = o + V(RMARTE, 0, 0); onda(m, cor, 130, 1.2); onda(m, "#ffffff", 70, 0.7); tick = 0.3; for (int x = 0; x < 50; x++) brilho(m, solto(1) * 70, x % 2 ? cor : "#ffb080", ale(1, 3), 1); }
		if (foi && !bateu) { tremor(0.25 + 0.45 * aperta); if ((tick -= dt) <= 0) { tick = 0.42 - 0.22 * aperta; tocar("tremor"); onda(M.p, cor, 60 + 40 * aperta, 0.6); if (vez++ == 2) tocar("astro_racha"); } }
		if (t >= PARTE - 0.3 && !som) { som = true; jogo.saida.abafar(0.32); } // silêncio, e então o estouro
		if (t >= PARTE && !bateu) { bateu = true; clarao(1.4); tocar("astro_planeta"); jogo.tremor = 1.4; onda(o, "#ffffff", 420, 2.2); onda(o, cor, 280, 1.6); for (int x = 0; x < 70; x++) brilho(o, solto(1) * 130, x % 3 ? "#ffb080" : cor, ale(1.6, 5), 1.7); }
		if (t >= PUXA) // o que foi para fora volta: riscos em espiral, cada vez de mais longe
		{
			if (!caiu) { caiu = true; tocar("ar_suga"); tocar("puxao_rinnegan"); tick = 0.4; }
			espiral(20, 90, "#ff9a60", 6); if ((tick -= dt) <= 0) { tick = 0.5; tocar(vez++ % 3 ? "tremor" : "ar_suga"); onda(M.p, cor, M.r * 1.9, 0.6); } tremor(0.18 + 0.3 * engole);
		}
		const int nn = t < TOCA + 0.12 ? 0 : t < COSTAS ? 1 : 2; const double treme = 2.4 * expo(-e * 1.6) * bateu + 0.5 * aperta * !bateu;
		if (!nn) { cam.pos = toca + V(62, -26, 54) + solto(0.35 * vem * vem); cam.olha = toca + V(-46, 5, -4); cam.fov = 62; } // atrás da esfera: o planeta vem até tapar o céu inteiro
		else if (nn == 1) { const double w = (t - TOCA) / (COSTAS - TOCA); cam.pos = o + V(150 + 14 * w, 46, 250 + 34 * w) + solto(treme); cam.olha = o + V(38, 0, 0); cam.fov = 48; }
		else { const double w = (t - COSTAS) / (7.6 - COSTAS); visivel[a.lado] = true; a.aura = 0.8; a.dir.set(0, 0, -1); a.pos = o + V(M.p.x, -1.4 + std::sin(t * 1.4) * 0.04, 205); cam.pos = o + V(M.p.x + 1.6, 1.5, 226 - 3 * w); cam.olha = M.p + V(0, 3, 0); cam.fov = 52; } // ele pequeno, de costas, diante do que está comendo o planeta
		cam.k = 40; corta(nn != ang); ang = nn; break;
	}
	case fSistema: // o sistema solar inteiro: ela entra, as órbitas entortam, e os planetas caem nela um por um. No fim, é o sol que começa a esticar
	{
		struct Orbita { double d, r, ang, vel, cai; }; static const Orbita O[MUNDOS] = { { 60, 3.4, 2.5, 0.5, 4.5 }, { 84, 5.6, 5.4, 0.38, 4.05 }, { 112, 6, 1.0, 0.3, 3.55 }, { 176, 15, 3.6, 0.16, 2.9 }, { 292, 9, 2.2, 0.09, 2.35 }, { 342, 8.6, 5.75, 0.07, 1.1 } }; // Mercúrio, Vênus, a Terra, Júpiter, Urano e Netuno; Saturno vai à parte, por causa do anel
		const V o = longe(); const double chega = 1 - std::pow(1 - lim(t / 3.4), 2.2), come = suave(lim((t - 1.6) / 4.4)); sol = 1.4; luzCeu = 0.8; bolona(o + V(mix(500, 188, chega), mix(46, 14, chega), mix(-90, 14, chega)), mix(44, 98, come), 0.7 + 0.3 * come); const V& M = massa.p;
		orbitas.puxa = lim((t - 0.7) / 3.6); orbitas.poco = M - o; astro.alvo = orbitas.poco; astro.alvo.normaliza(); astro.bico = 0.75 * suave(lim((t - 3.8) / 2.4)); astro.verde = 0.3 * lim((t - 4.4) / 2); astro.desde = std::fmax(0.0, t - 4.6);
		/** onde está um planeta que começa a cair na hora cai; resta: quanto sobra dele */
		auto cai = [&](double d, double ang_, double hora, double& resta) { const V casa_ = o + V(std::cos(ang_) * d, 0, std::sin(ang_) * d); const double q = lim((t - hora) / 1.35), s = q * q, g = 2.6 * s; V r = casa_ - M; r = V(r.x * std::cos(g) + r.z * std::sin(g), r.y, r.z * std::cos(g) - r.x * std::sin(g)) * (1 - s); resta = 1 - suave(lim((q - 0.75) / 0.25)); return M + r + solto(0.5 * lim((t - hora + 0.9) / 0.9) * (q < 1)); };
		double resta = 1; for (int x = 0; x < MUNDOS; x++) { mundos[x].p = cai(O[x].d, O[x].ang + O[x].vel * t, O[x].cai, resta); mundos[x].r = O[x].r * resta; mundos[x].ativo = resta > 0.01; if (mundos[x].ativo && t > O[x].cai) for (int y = 0; y < 2; y++) brilho(mundos[x].p + solto(O[x].r * 0.7), (M - mundos[x].p) * 0.4, y ? cor : "#e8dcc0", ale(0.8, 2.4), 0.7); }
		planeta.anel = true; planeta.e = Eixos::de({}, 0.42, 0, 0.25); planeta.e.o = cai(236, 0.45 + 0.12 * t, 1.75, resta); planeta.r = 12 * std::fmax(0.02, resta); planeta.ativo = resta > 0.01; planeta.giro = t * 0.3; planeta.quebra = 1.25 * lim((t - 1.9) / 1); planeta.bola = M - planeta.e.o; planeta.bola.normaliza(); planeta.luz = 0.2 + 0.6 * lim((t - 1) / 1.5);
		static const double ENGOLE[] = { 2.45, 3.1, 3.7, 4.25, 4.9, 5.4, 5.85 }; if (vez < 7 && t >= ENGOLE[vez]) { vez++; tocar(vez % 2 ? "explosao" : "tremor"); tocar("ar_suga"); onda(M, cor, massa.r * 2.1, 0.8); onda(M, "#ffffff", massa.r * 1.4, 0.5); clarao(0.18); jogo.tremor = 0.7; } // cada um que entra
		if ((tick -= dt) <= 0) { tick = 0.45; tocar("tremor"); } tremor(0.08 + 0.3 * come); espiral(30, 170, "#dfeaff", 3); if (t > 4.2) for (int x = 0; x < 5; x++) { V q = astro.alvo + solto(0.7); q.normaliza(); const V p = o + q * (RS * 0.5); brilho(p, (M - p) * 1.3, x % 2 ? "#ffb060" : "#fff0c0", ale(1, 2.6), 0.7); } // o sol escorrendo
		cam.pos = o + V(30 + 6 * t, 235 - 6 * t, 470 - 8 * t) + solto(0.5 * come); cam.olha = o + V(48, -8, 0); cam.fov = 50; cam.k = 40; corta(t < 0.03); break;
	}
	case fSol: // de perto: o sol se estica, o plasma escorre dele para a massa, e a bola que sobra é engolida inteira
	{
		constexpr double PUXA = 0.8, SOME = 4.05; const V o = longe(), u = astro.alvo; const double e = std::fmax(0.0, t - PUXA), come = suave(lim((t - 1.5) / (SOME - 1.5))); sol = 1.2 - 0.8 * come; luzCeu = 0.7 - 0.3 * come; a.aura = 0.8; a.dir.set(0, 0, -1); a.pos = o + V(-50.5, 16.4 + std::sin(t * 1.4) * 0.04, 238);
		astro.desde = e; astro.tam = 1 - 0.6 * come; astro.bico = 0.95 * suave(lim((t - 0.4) / 1.8)); astro.verde = 0.8 * suave(lim((t - 1.4) / 2.2));
		massa = { true, soma(o, u, mix(168, 52, std::pow(come, 1.4))), (mix(84, 104, come) + 26 * (foi ? 1 - expo(-(t - SOME) * 5) : 0)) * (1 + 0.012 * std::sin(t * 9)), 1 };
		if (!foi) for (int x = 0; x < 8 && t > 0.5; x++) { V q = u * ale(0.4, 1.1) + solto(0.75); q.normaliza(); const V p = o + q * (RS * astro.tam); brilho(p, (massa.p - p) * 1.45, x % 4 == 0 ? cor : x % 2 ? "#ffb060" : "#fff0c0", ale(1.2, 3.4), 0.64); }
		if (t >= PUXA && !bateu) { bateu = true; clarao(0.5); tocar("astro_racha"); tocar("ar_suga"); onda(soma(o, u, RS), "#ffb060", 60, 1); }
		if (bateu && !foi && (tick -= dt) <= 0) { tick = 0.42 - 0.2 * come; tocar(vez++ % 4 == 3 ? "ar_suga" : "tremor"); onda(massa.p, cor, massa.r * 1.7, 0.6); } tremor(0.1 + 0.4 * come);
		if (t >= SOME && !foi) { foi = true; astro.sol = false; clarao(1.3); tocar("astro_planeta"); jogo.tremor = 1.2; onda(massa.p, cor, 300, 1.5); onda(massa.p, "#fff0c0", 170, 1); }
		cam.pos = o + V(-52, 20 - 0.5 * t, 261 - 1.5 * t) + solto(0.5 * come * !foi); cam.olha = o + V(-58, -2, 0); cam.fov = 52; cam.k = 40; corta(t < 0.03); break;
	}
	case fGalaxia: // a câmera se afasta até caber a galáxia. A massa fica no lugar onde era o sol, e os braços escorrem em espiral para dentro dela, até a tela ficar preta
	{
		constexpr double ABRE = 2.5, FECHA = 5.3; const double w = 1 - std::pow(1 - lim(t / ABRE), 3), u = lim((t - 1.4) / 3.8), some_ = lim((t - FECHA) / 0.5); galaxia.t += dt; galaxia.e = Eixos::de(longe(), -0.92, 0, t * 0.02); const V p = galaxia.e.ponto(V(0, -0.42, 0) * GALAXIA);
		galaxia.puxa = 2.3 * std::pow(u, 1.9); astro.brilho = 0.35 * (1 - suave(lim(u * 1.15))); massa = { some_ < 1, p, mix(1.4, 34, suave(u)) * (1 - some_ * some_) * (1 + 0.02 * std::sin(t * 9)), 1 };
		if (t > 1.4 && !foi) { foi = true; tocar("astro_racha"); tocar("ar_suga"); onda(p, cor, 40, 1.4); } if (foi && some_ <= 0 && (tick -= dt) <= 0) { tick = 0.5 - 0.2 * u; tocar(vez++ % 4 == 3 ? "ar_suga" : "tremor"); } tremor(0.2 * u * (some_ <= 0));
		if (some_ > 0 && !som) { som = true; clarao(0.8); tocar("astro_estouro"); onda(p, cor, 190, 1.2); } // comeu tudo: fecha num ponto e apaga
		cam.pos = p + V(-3, 8, 26); cam.pos.rumo(longe() + V(0, 16, 186), w); cam.olha = p; cam.olha.rumo(longe() + V(0, 4, 0), w); cam.fov = 45; cam.k = 400; corta(t < 0.03); break;
	}
	default: // não sobrou estrela: só a aura dele ilumina. De costas, ofegante, ele se vira, e a raiva não passou
	{
		constexpr double BERRA = 3.45; const double vira_ = suave(lim((t - 1.2) / 0.75)) * 3.14159, berro = suave(lim((t - BERRA) / 0.14)) * (1 - suave(lim((t - 5) / 0.8))), folego = 0.5 + 0.5 * std::sin(t * 6.4); a.pos.y = longe().y - 1.32 + std::sin(t * 1.4) * 0.03; a.dir.set(std::sin(vira_), 0, -std::cos(vira_));
		sol = 0.1 + 0.35 * berro; luzCeu = 0.1 + 0.25 * berro; astro.brilho = 0.02; a.aura = lim(t / 0.7) * (0.36 + 0.16 * folego) + 0.5 * berro; if (t >= BERRA && !foi) { foi = true; clarao(0.35); tocar("barreira_forte"); tocar("tremor"); onda(a.meio(), cor, 9, 0.6); onda(a.meio(), "#ffffff", 5, 0.4); } tremor(0.45 * berro);
		if (sorte(0.25 + 0.6 * berro)) brilho(a.meio() + solto(0.8), V(0, ale(1, 4), 0), cor, 0.05, 0.7); if (sorte(0.06 + 0.5 * berro)) faiscas(a.meio() + solto(0.5), cor, 0.8, 1, 0.012);
		fixa(192, 0.03 * berro); encerramento(5.2); break;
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
		constexpr double T = 2.4; const double D = (rOrig - longe()).tam(), some = lim((T + 2.3 - t) * 3), f = lim((t - T) / 2.3); astro.furo = f; astro.desde = std::fmax(0.0, t - T); if (t >= T && !bateu) { bateu = true; clarao(0.9); tocar("astro_estouro"); }
		if (some > 0) { mostrar(rv, rOrig, rDir, t < T ? mix(14, D - RS, std::pow(t / T, 1.5)) : D, (2.2 + f * 3.4) * std::fmax(0.05, some), t); if (t > T + 0.35) mostrar(rv2, soma(longe(), rDir, RS * 0.9), rDir, 500 * lim((t - T - 0.35) / 0.5), 7 * std::fmax(0.05, some), t); } else rv.ativo = rv2.ativo = false;
		if ((tick -= dt) <= 0) { tick = bateu ? 0.4 : 0.6; tocar("tremor"); } if (t >= T - 0.3 && !som) { som = true; jogo.saida.abafar(0.3); }
		if (t < T) { V l = rDir.cruz({ 0, 1, 0 }); l.normaliza(); const V ponta = soma(rOrig, rDir, std::fmin(mix(14, D - RS, std::pow(t / T, 1.5)), D - RS - 26)); cam.pos = soma(soma(ponta, rDir, -20), l, 9) + V(0, 6.5, 0) + solto(0.1 + 0.25 * t / T); cam.olha = soma(ponta, rDir, 60); cam.fov = 54; cam.k = 40; corta(t < 0.03); break; } // colado na ponta do raio, com o sol crescendo na frente
		if (!berrou) { berrou = true; corta(); } fixa(180 + 14 * suave(f), 1.6 * (1 - f) + 0.2); break;
	}
	default: // desce de braços cruzados enquanto o sol se apaga
	{
		const double q = 1 - lim(t / 1.9), s = 1 - q * q * q, treme = t > 2.4 && t < 4.3 ? (std::sin(t * 31) * std::sin(t * 13) > 0.25 ? 0.35 : 0) : 0, ap = lim(suave(lim((t - 2.6) / 2.2)) + treme * lim((t - 2.4) / 0.6)); astro.apaga = ap; astro.desde += dt; if (t > 4.6 && !apagou) { apagou = true; tocar("tremor"); tocar("falhou"); }
		luzPropria = true; sol = 2.6 - 1.5 * ap; luzCeu = 1.5 - 0.75 * ap; a.pos.y = longe().y + mix(3, -1.32, s) + std::sin(t * 1.4) * 0.03 * s; a.dir.set(0, 0, 1); a.aura = 0; fixa(192); encerramento(5.2); break;
	}
	}
}

/* ---------- Marcão (Might Guy): Oitavo Portão & Dragão Noturno (Sekizō / Night Guy)
   Condição 1 (portao < 2): Trechos 0-1 abrem o 8º Portão (transformação cinematográfica + close no rosto) e seguem direto para o golpe.
   Condição 2 (portao >= 2): Pula Trechos 0-1 e inicia direto no Trecho 2 (preparação do Dragão do Oitavo Portão). ---------- */
void Cena::iniDragao()
{
	constexpr const char* CARMESIM = "#ff1e0a";
	constexpr const char* BRASA = "#ff5a1a";
	auto prepararArena = [&]
	{
		a.pos.y = v.pos.y = 0; jogo.paraRua(a.pos, 56); acharEspaco(54);
		p0 = no(a.pos, 0); ate = no(soma(p0, dir, 17), 0); jogo.paraRua(ate, 74);
		a.pos = p0; v.pos = ate; olhar(a, dir); olhar(v, -dir);
		limparPerto(p0, 14); limparPerto(ate, 36);
		brasa.cor = CARMESIM; brasa.onde = p0;
	};
	switch (i)
	{
	case 0: // Condição 1: concentração inicial antes de abrir o 8º Portão
		prepararArena(); tick = 0; ang = -1;
		tocar("carga"); tocar("ar_suga"); tocar("tremor");
		break;
	case 1: // Condição 1: abertura explosiva do Oitavo Portão + close-up no rosto
		foi = false; ang = -1; tick = 0;
		tocar("tremor");
		break;
	case 2: // Preparação do Dragão do Oitavo Portão (ponto de entrada direto na Condição 2!)
		if (pulouTrans) prepararArena();
		a.pos = p0; v.pos = ate; olhar(a, dir); olhar(v, -dir);
		ang = -1; tick = 0;
		tocar("carga"); tocar("ar_suga");
		break;
	case 3: // Impulso supersônico rumo ao céu
		ang = -1; tick = 0;
		tocar("decola_forte"); tocar("sonico"); tocar("barreira_forte");
		clarao(0.55); onda(no(p0, 0.4), CARMESIM, 26, 0.65); onda(no(p0, 0.4), "#ffffff", 14, 0.4);
		pedra(p0, 32, 1.8, 18); poRasteiro(p0, 18, 1.3, "#8a4228"); marcar(p0, 4.5, "#280c08");
		jogo.tremor = 1.0;
		break;
	case 4: // Manifestação gigantesca do Dragão de Energia Vermelha nos céus
		a1 = a.pos; fera = Fera(); fera.visivel = true; fera.esc = 5.4; fera.nasce = 0; fera.a = 1;
		fala("dragao"); tocar("fera"); tocar("tempestade_rugido"); tocar("fogao"); // o grito do especial diz "Flash", que é de outro golpe
		clarao(0.75); onda(a.meio(), CARMESIM, 44, 0.95); jogo.tremor = 1.15;
		ang = -1; tick = 0; som = false;
		break;
	case 5: // Descida supersônica em chute definitivo envolvido pelo dragão
		de = a.pos; bateu = false; ang = -1; tick = 0;
		tocar("sonico"); tocar("fera"); tocar("decola_forte");
		break;
	case 6: // Destruição ambiental de ~metade da arena + conclusão cinematográfica
	{
		const V c = ate; limparPerto(c, 48); quebrarPerto(54); jogo.devastar(c);
		if (!ruina.viva) abre(c, c, CARMESIM, 56);
		tocar("astro_racha"); tocar("astro_estouro"); tocar("tremor"); tocar("fogao");
		pedra(c, 75, 4.2, 28); detritos(c, c, CARMESIM, 2.2, 26); geiser(c, 42, 6.5, CARMESIM);
		poRasteiro(c, 48, 2.2, "#8a4228"); fumaceira(c, 11, 2.8, "#3a1e18"); marcar(c, 14, "#1e0a06");
		a.pos = no(soma(c, dir, -15), 0); jogo.paraRua(a.pos, 72); olhar(a, dir);
		v.pos = c; foi = false; ang = -1; tick = 0; tickR = 0;
		break;
	}
	default: break;
	}
}

void Cena::passoDragao(double k, double dt)
{
	constexpr const char* CARMESIM = "#ff1e0a";
	constexpr const char* BRASA = "#ff5a1a";
	switch (i)
	{
	case 0: // Concentração para o Oitavo Portão: câmera aproxima devagar, energia vermelha envolve o corpo
	{
		a.pos = p0; v.pos = ate; olhar(a, dir); olhar(v, -dir);
		escurece(0.72 * suave(k)); a.aura = 0.25 + 0.75 * suave(k);
		brasa.cor = CARMESIM; brasa.onde = p0; brasa.forca = 0.45 * suave(k);
		tremor(0.08 + 0.32 * k);
		for (int x = 0; x < 3; x++)
		{
			const double g = ale(0, 6.2832), r = ale(1.6, 5.5);
			const V p(a.pos.x + std::cos(g) * r, ale(0.1, 1.9), a.pos.z + std::sin(g) * r);
			brilho(p, (a.meio() - p) * 2.1 + V(0, ale(0.8, 2.6), 0), x % 2 ? CARMESIM : BRASA, 0.08, 0.45);
		}
		if ((tick -= dt) <= 0) { tick = 0.42; onda(no(a.pos, 0.35), CARMESIM, 3.5 + 5.0 * k, 0.4); po(a.pos, 1.4); }
		const double d = mix(4.1, 2.05, suave(k));
		cam.pos = soma(soma(a.pos, dir, d), lado, 0.65 * (1.0 - 0.55 * k));
		cam.pos.y = mix(1.05, a.cfg.altura * 0.78, suave(k));
		cam.olha = no(a.pos, a.cfg.altura * mix(0.65, 0.80, suave(k)));
		cam.fov = mix(50.0, 31.0, suave(k)); cam.k = 12; corta(t < 0.03);
		break;
	}
	case 1: // Abertura do 8º Portão + close-up cinematográfico no rosto
	{
		constexpr double ABRE = 0.45, ROSTO = 1.08;
		a.pos = p0; v.pos = ate; olhar(a, dir); olhar(v, -dir);
		escurece(0.88); a.aura = 1.0; brasa.forca = 0.75 + 0.25 * lim((t - ABRE) * 3.0);
		if (t >= ABRE && !foi)
		{
			foi = true; a.portao = 2; a.oitavo = true; a.tTrans = jogo.R.transDura; // troca ao vivo para SK_Lee8 (8º Portão real!)
			clarao(0.95); jogo.tremor = 1.2; jogo.congelar(0.08);
			tocar("barreira_forte"); tocar("fogao"); tocar("explosao"); fala("portao8");
			jogo.saida.aviso(a.lado, "8º PORTÃO: PORTÃO DA MORTE!");
			onda(no(a.pos, 0.5), CARMESIM, 32, 0.85); onda(a.meio(), "#ffffff", 15, 0.45);
			poRasteiro(a.pos, 22, 1.4, "#8a2818"); pedra(a.pos, 28, 1.6, 15); marcar(a.pos, 4.5, "#2a0e0a");
		}
		if (foi)
		{
			tremor(0.55 * (1.0 - lim((t - ABRE) / 1.4)) + 0.1);
			// Vapor carmesim sobe pelas laterais sem tampar o rosto no close-up
			if (sorte(0.65)) { const double g = ale(0, 6.2832), r = ale(0.9, 2.6); brilho(V(a.pos.x + std::cos(g) * r, ale(0.1, 1.8), a.pos.z + std::sin(g) * r), V(0, ale(3.5, 7.5), 0), sorte(0.6) ? CARMESIM : BRASA, 0.09, 0.55); }
		}
		const int nn = t < ROSTO ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			const double s = lim(t / ROSTO);
			cam.pos = soma(soma(a.pos, dir, 3.6 + 1.6 * s), lado, -1.5); cam.pos.y = 0.65 + 0.3 * s;
			cam.olha = no(a.pos, 1.18); cam.fov = 54; cam.k = 18;
		}
		else
		{
			// Close-up limpo no rosto real do Marcão com o 8º Portão aberto
			const double z = lim((t - ROSTO) / (2.1 - ROSTO));
			const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; f.y = 0; f.normaliza();
			cam.pos = soma(soma(o, f, 0.78 - 0.16 * z), lado, 0.12); cam.pos.y = o.y - 0.03;
			cam.olha = o; cam.olha.y -= 0.015; cam.fov = 24; cam.k = 60;
		}
		corta(troca); break;
	}
	case 2: // Preparação do Night Guy: postura explosiva, energia vermelha concentrando, close-up de determinação
	{
		constexpr double CLOSE = 0.88;
		a.pos = p0; v.pos = ate; olhar(a, dir); olhar(v, -dir);
		escurece(0.86); a.aura = 1.0; brasa.cor = CARMESIM; brasa.onde = p0; brasa.forca = 0.85;
		tremor(0.18 + 0.42 * k);
		for (int x = 0; x < 4; x++)
		{
			const double g = ale(0, 6.2832), r = ale(1.4, 6.0);
			const V p(a.pos.x + std::cos(g) * r, ale(0.1, 2.2), a.pos.z + std::sin(g) * r);
			brilho(p, (a.meio() - p) * 2.8, x % 2 ? CARMESIM : BRASA, 0.09, 0.35);
		}
		if ((tick -= dt) <= 0) { tick = 0.28; onda(no(a.pos, 0.2), CARMESIM, 5.5 + 4.5 * k, 0.35); pedra(a.pos, 6, 1.2, 10); poRasteiro(a.pos, 9, 0.8, "#8a4228"); }
		const int nn = t < CLOSE ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			cam.pos = soma(soma(a.pos, dir, 3.6 - 0.8 * k), lado, 1.65); cam.pos.y = 0.55;
			cam.olha = no(a.pos, 0.98); cam.fov = 48; cam.k = 16;
		}
		else
		{
			const double z = lim((t - CLOSE) / (1.65 - CLOSE));
			const V o = a.corpo->rosto(0); V f = a.corpo->frente(); if (f.tam2() < 0.1) f = dir; f.y = 0; f.normaliza();
			cam.pos = soma(soma(o, f, 0.92 - 0.22 * z), lado, -0.14); cam.pos.y = o.y - 0.04;
			cam.olha = o; cam.olha.y -= 0.02; cam.fov = 27; cam.k = 60;
		}
		corta(troca); break;
	}
	case 3: // Subida supersônica rumo ao céu
	{
		constexpr double TROCA = 0.65;
		const V antes = a.pos;
		const double h = 48.0 * std::pow(k, 1.35);
		a.pos = soma(p0, dir, -6.0 * k); a.pos.y = h; olhar(a, dir);
		escurece(0.90); a.aura = 1.0; brasa.forca = 0.85; tremor(0.45 * (1.0 - k) + 0.15);
		tocar("voo");
		relampago(antes + V(0, 0.9, 0), a.pos + V(0, 0.9, 0), CARMESIM, 0.42, 0.38, 0.03);
		for (int x = 0; x < 4; x++) brilho(a.pos + solto(1.2), V(0, -24, 0), x % 2 ? CARMESIM : BRASA, 0.14, 0.32);
		const int nn = t < TROCA ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			cam.pos = soma(soma(p0, dir, 5.5), lado, 4.8); cam.pos.y = 0.6;
			cam.olha = no(a.pos, a.pos.y + 1.2); cam.fov = 66 - 10 * (t / TROCA); cam.k = 40;
		}
		else
		{
			cam.pos = soma(soma(a.pos, dir, 7.5), lado, -4.6); cam.pos.y = a.pos.y - 3.5;
			cam.olha = a.pos + V(0, 1.0, 0); cam.fov = 58; cam.k = 120;
		}
		corta(troca); break;
	}
	case 4: // Manifestação gigantesca do Dragão de Energia Vermelha nos céus
	{
		constexpr double ANG2 = 1.1;
		a.pos = a1 + V(0, std::sin(t * 3.5) * 0.35, 0);
		V rumo = ate - a.pos; rumo.normaliza();
		olhar(a, dir); escurece(0.96); a.aura = 1.0; brasa.onde = a.pos; brasa.forca = 1.0;
		fera.visivel = true; fera.t = t; fera.a = 1.0;
		fera.nasce = lim(0.28 + k * 2.4);
		fera.esc = mix(5.4, 7.2, suave(k));
		fera.giro = std::atan2(dir.x, dir.z) + (1.0 - suave(k)) * 0.45;
		fera.inclina = mix(0.25, 0.92, suave(k));
		fera.pos = a.pos + dir * 2.5 + V(0, 1.2, 0);
		fera.voar(t * 2.2, suave(lim(k * 2.8)), 0.3 + 0.45 * k);
		ardeFera(4, 1.9);
		if (t >= 1.05 && !som) { som = true; tocar("fera"); tocar("tremor"); onda(a.meio(), CARMESIM, 44, 0.95); }
		if ((tick -= dt) <= 0) { tick = 0.32; tocar("fogo"); }
		tremor(0.35 + 0.45 * k);
		const int nn = t < ANG2 ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			const double s = lim(t / ANG2);
			cam.pos = soma(soma(a.pos, dir, 22.0 + 10.0 * s), lado, 18.0 - 8.0 * s); cam.pos.y = a.pos.y - 6.0;
			cam.olha = a.pos + V(0, 1.5, 0); cam.fov = 66; cam.k = 30;
		}
		else
		{
			const double s = lim((t - ANG2) / (2.05 - ANG2));
			cam.pos = soma(soma(a.pos, dir, -14.0), lado, -11.0 + 4.0 * s); cam.pos.y = a.pos.y + 8.5;
			cam.olha = a.pos; cam.olha.rumo(ate, 0.35 + 0.45 * s); cam.fov = 62; cam.k = 30;
		}
		corta(troca); break;
	}
	case 5: // Descida supersônica & Chute Final envolvido pelo Dragão Vermelho
	{
		constexpr double BATE = 0.85, CORTE_IMP = 0.72;
		const double u = std::pow(lim(t / BATE), 1.65);
		const V alvoKick = soma(ate, dir, -1.1) + V(0, 1.0, 0);
		a.pos = de; a.pos.rumo(alvoKick, u); olhar(a, dir);
		V merg = alvoKick - de; if (merg.tam2() > 0.01) merg.normaliza();
		escurece(0.96); a.aura = 1.0; brasa.forca = 1.0; brasa.onde = ate;
		fera.visivel = true; fera.t = 2.05 + t; fera.a = 1.0; fera.nasce = 1.0; fera.esc = 7.4;
		fera.giro = std::atan2(dir.x, dir.z); fera.inclina = 1.15;
		fera.pos = a.pos + merg * 4.5;
		fera.voar(t * 3.4, 1.0, 1.0);
		ardeFera(5, 2.0);
		if (t < BATE) { tocar("voo"); tremor(0.4 + 0.55 * u); }
		if (t >= BATE && !bateu)
		{
			bateu = true; arremata(); const V c = ate;
			if (matou && !jogo.treino) v.vida = 0;
			quadroForte(no(c, 1.2)); clarao(1.5); jogo.congelar(0.18); jogo.tremor = 1.5;
			tocar("punho_forte"); tocar("tempestade_explosao"); tocar("explosao"); tocar("barreira_forte");
			sofre("agonia");
			explosao(no(c, 1.5), CARMESIM, 18); explosao(no(c, 2.0), BRASA, 13); explosao(no(c, 1.0), "#ffffff", 8);
			onda(no(c, 0.8), CARMESIM, 60, 1.1); onda(no(c, 0.8), "#ffffff", 34, 0.7);
			abre(c, c, CARMESIM, 56);
			ruina.corte = 10.0; ruina.fundo = 3.0; ruina.piso = 3.5; ruina.racha = 24.0;
			ruina.arranca = 0.6; ruina.calor = 1.0; ruina.acende = 1.0; ruina.queima = 18.0; ruina.queimado = 1.0;
		}
		if (bateu) { tremor(1.3); v.pos = ate; v.pos.y = -ruina.fundo * 0.5; }
		const int nn = t < CORTE_IMP ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			cam.pos = soma(soma(ate, dir, 18.0), lado, -15.0); cam.pos.y = 2.0;
			cam.olha = a.pos; cam.olha.rumo(no(ate, 2.0), 0.35 + 0.5 * u); cam.fov = 72; cam.k = 40;
		}
		else
		{
			cam.pos = soma(soma(ate, dir, 8.5), lado, 11.5); cam.pos.y = 2.8;
			cam.olha = no(ate, 1.4); cam.fov = 54; cam.k = 60;
		}
		corta(troca); break;
	}
	case 6: // Destruição ambiental massiva (~metade da arena terrestre visível) + conclusão heroica
	{
		constexpr double HEROI = 1.95;
		const V c = ate;
		const double g = suave(lim(t / 0.75));
		fera.a = 1.0 - lim(t / 0.45); fera.nasce = 1.0 - lim(t / 0.5);
		if (t > 0.5) fera.visivel = false;

		// Cratera massiva + rachaduras profundas de 86m + placas arrancadas = ~metade da arena visível!
		ruina.corte = 12.0 + 26.0 * g;
		ruina.regiao = 64.0;
		ruina.fundo = 3.2 + 9.2 * g;
		ruina.piso = 3.8 + 3.4 * g;
		ruina.racha = 26.0 + 60.0 * lim(t / 1.1);
		ruina.arranca = 1.45 * g;
		ruina.ergue = 2.8 * (1.0 - suave(lim((t - 0.65) / 0.95)));
		ruina.calor = 1.0; ruina.acende = 1.0;
		ruina.queima = 20.0 + 28.0 * g; ruina.queimado = 1.0;
		brasa.onde = c; brasa.forca = 1.0 - 0.45 * lim((t - 1.5) / 1.9);
		if (!matou) assenta(suave(lim((t - 2.2) / 1.1))); // se o rival sobreviveu, o chão assenta no final; se morreu, fica destruído para a vitória!

		escurece(0.9 - 0.42 * suave(lim((t - 1.2) / 2.0)));
		a.aura = t < HEROI ? 0.65 : 0.25; v.pos = c; v.pos.y = std::fmin(0.0, 0.1 - ruina.fundura());
		tremor(1.1 * (1.0 - lim(t / 1.8)) + 0.05);

		if (t < 1.65 && (tick -= dt) <= 0)
		{
			tick = 0.28; const double an = ale(0, 6.2832), d = ale(10, 44);
			const V p(c.x + std::cos(an) * d, 0, c.z + std::sin(an) * d);
			explosao(no(p, 0.8), sorte(0.5) ? CARMESIM : BRASA, ale(4.5, 9.0));
			detritos(p, p, CARMESIM, 1.8, 8);
			if (vez++ % 2 == 0) tocar("tremor");
		}
		if (t < 1.8 && (tickR -= dt) <= 0)
		{
			tickR = 0.36; const double an = ale(0, 6.2832), d = ale(8, 36);
			geiser(V(c.x + std::cos(an) * d, 0, c.z + std::sin(an) * d), ale(12, 26), 2.4, CARMESIM);
			brasas(c, CARMESIM, 24, 38);
		}
		if (t < HEROI && sorte(0.55)) poeira(V(c.x + ale(-26, 26), ale(0.5, 4.0), c.z + ale(-26, 26)), V(0, ale(2, 6), 0), "#4a2820", 4.2, 1.5, 1.4, 0.45);
		if (t >= 2.2 && !foi) { foi = true; tocar("vento"); }

		const int nn = t < HEROI ? 0 : 1; const bool troca = nn != ang; ang = nn;
		if (!nn)
		{
			// Grande plano panorâmico revelando metade da arena despedaçada em brasa
			const double s = suave(lim(t / HEROI));
			cam.pos = soma(soma(c, dir, mix(26.0, 48.0, s)), lado, mix(22.0, 38.0, s));
			cam.pos.y = mix(7.5, 24.0, s);
			cam.olha = no(c, mix(4.0, 2.0, s)); cam.fov = 66; cam.k = 14;
		}
		else
		{
			// Corte heroico para Marcão firme na beira da destruição, pronto para a finalização
			const double s = lim((t - HEROI) / (3.4 - HEROI));
			cam.pos = soma(soma(a.pos, dir, 3.8 - 0.7 * s), lado, 1.15);
			cam.pos.y = 0.95 + 0.2 * s;
			cam.olha = no(a.pos, 1.25); cam.fov = 46 - 4 * s; cam.k = 10;
		}
		corta(troca); break;
	}
	default: break;
	}
}
}
