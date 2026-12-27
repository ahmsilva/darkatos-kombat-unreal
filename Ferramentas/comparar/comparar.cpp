// Roda lutas com o código do porte e escreve o estado a cada quadro, para o comparar.mjs conferir com o original.
// Uso: comparar.exe <pasta Content/Dados> <lutas.txt> <saida.txt>
#include "../../Source/Darkatos/Regras/Cena.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dk;
static std::string ler(const std::string& f) { std::ifstream a(f, std::ios::binary); std::stringstream s; s << a.rdbuf(); return s.str(); }
struct Diario : Saida
{
	std::string s;
	void tocar(const char* n) override { s += std::string("|som ") + n; }
	void fala(int q, const char* e) override { s += "|fala " + std::to_string(q) + " " + e; }
	void narrador(const std::string& e) override { s += "|narrador " + e; }
	void aviso(int q, const std::string& t) override { s += "|aviso " + std::to_string(q) + " " + t; }
	void letreiro(const std::string& t, double) override { s += "|letreiro " + t; }
};
struct Boneco : Corpo
{
	Lutador* l = nullptr;
	V lado(double k) const { return V(-l->dir.z, 0, l->dir.x) * k; }
	V mao(bool d) override { V v = l->pos + V(0, 1.2, 0); v.soma(l->dir, 0.5); return v + lado(d ? 0.2 : -0.2); }
	V rosto(int s) override { V v = l->pos + V(0, 1.65, 0); v.soma(l->dir, 0.1); return v + lado(s * 0.03); }
	V ponta() override { V v = l->pos + V(0, 1.2, 0); return v.soma(l->dir, 1.5); }
};
int main(int argc, char** argv)
{
	if (argc < 4) return 2;
	Dados D; const std::string p = argv[1], erro = D.ler(ler(p + "/regras.json"), ler(p + "/golpes.json"), ler(p + "/personagens.json"));
	if (!erro.empty()) { std::cerr << erro << "\n"; return 1; }
	D.R.kiCarga = 38; // aqui a barra carrega mais devagar de propósito; a comparação usa o valor do original
	std::ifstream lutas(argv[2]); FILE* sai = nullptr; if (fopen_s(&sai, argv[3], "wb") || !sai) return 3;
	std::string linha;
	while (std::getline(lutas, linha))
	{
		std::istringstream i(linha); Opcoes op; int demo, quadros, nt; uint64_t semente; i >> op.p1 >> op.p2 >> op.nivel >> op.rounds >> op.tempo >> demo >> semente >> quadros >> nt; op.demo = demo != 0; op.kiInfinito = true;
		struct Aperto { int q; std::string t; double d; }; std::vector<Aperto> ap(nt); for (Aperto& x : ap) i >> x.q >> x.t >> x.d;
		Diario diario; Boneco c1, c2; Partida j(D, op, &c1, &c2, diario); c1.l = &j.a; c2.l = &j.b;
		j.ale = [] { return 0.5; }; j.aleIA = [&semente] { semente = semente * 16807 % 2147483647; return semente / 2147483647.0; };
		fprintf(sai, "LUTA%s\n", diario.s.c_str()); size_t k = 0;
		for (int q = 0; q < quadros; q++)
		{
			diario.s.clear(); while (k < ap.size() && ap[k].q == q) 
			{
				const Aperto& x = ap[k++]; Entrada& e = j.entradas[0]; Lutador &a = j.a, &b = j.b;
				if (x.t[0] == 'P') { e.pad.ligado = true; e.pad.b[std::stoi(x.t.substr(1))] = x.d != 0; }
				else if (x.t[0] == 'X') { e.pad.ligado = true; e.pad.eixo[std::stoi(x.t.substr(1))] = x.d; }
				else if (x.t == "@perto" || x.t == "@ar") { const double y = x.t == "@ar" ? 9 : 0; a.pos.set(0, y, 1.6); b.pos.set(0, y, 0); a.vel = b.vel = V(); }
				else if (x.t == "@longe") { a.pos.set(0, 0, 14); b.pos.set(0, 0, -14); a.ki = b.ki = 100; }
				else if (x.t == "@raio") { b.pararRaio(); b.muda(Est::livre); b.soltarRaio(); }
				else if (x.t.rfind("@cena", 0) == 0) { double v, px, y; char s; std::istringstream(x.t.substr(5)) >> v >> s >> px >> s >> y; a.pos.set(px, y, 1); b.pos.set(px, y, -1); a.muda(Est::livre); b.muda(Est::livre); a.dir.set(0, 0, -1); a.d3.set(0, 0, -1); b.vida = v; j.iniciarCena(&a, &b); }
				else if (x.t == "@fim") j.tempo = 0.5;
				else e.tecla(x.t, x.d != 0);
			}
			j.quadro(1.0 / 60);
			fprintf(sai, "%s %.9g %.9g %.9g %zu %d %d", nome(j.fase), j.tFase, j.semLimite ? -1 : j.tempo, j.choque.ativo ? j.choque.pos : -1, j.projeteis.size(), j.vit[0], j.vit[1]);
			for (const Lutador* l : j.l) fprintf(sai, " %s %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d %d %d %.9g %d %.9g", nome(l->estado), l->t, l->pos.x, l->pos.y, l->pos.z, l->vel.x, l->vel.y, l->vel.z, l->dir.x, l->dir.z, l->vida, l->ki, l->hab, l->invul, l->n, l->perseg, l->comboTomado, l->stats.dano, l->stats.maiorCombo, l->cargaL);
			if (const Cena* c = j.cena.get())
			{
				fprintf(sai, " %d %.9g %d", c->i, c->t, c->final); for (const V& w : { c->cam.pos, c->cam.olha }) fprintf(sai, " %.9g %.9g %.9g", w.x, w.y, w.z); fprintf(sai, " %.9g %.9g", c->cam.fov, c->cam.k);
				if (c->fera.visivel && c->t > 0) for (const V& w : { c->fera.pos, c->fera.goela(), c->fera.garra(0), c->fera.garra(3), c->fera.ponta(0), c->fera.ponta(6), c->fera.ponta(8) }) fprintf(sai, " %.9g %.9g %.9g", w.x, w.y, w.z);
			}
			fprintf(sai, "\t%s\n", diario.s.c_str());
		}
	}
	fclose(sai); return 0;
}
