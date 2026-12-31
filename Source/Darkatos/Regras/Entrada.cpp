// Tradução de src/entrada.js.
#include "Regras.h"
#include <cstring>

namespace dk
{
static const char* const PADRAO[] = { "dash", "chute", "soco", "ki", "subir", "defesa", "descer", "carregar", "reveza", nullptr, "percep", "vinga" };
static const char* const CLASSICO[] = { "dash", "chute", "soco", "ki", "defesa", "subir", "carregar", "descer", "reveza", nullptr, "percep", "vinga" };

Entrada::Entrada()
{
	usarMapa(Mapa::inteiro);
}
void Entrada::usarMapa(Mapa qual)
{
	limpar(); teclas.clear(); if (qual == Mapa::nenhum) return;
	if (qual == Mapa::j2)
	{
		teclas = { { "ArrowUp", "frente" }, { "ArrowDown", "tras" }, { "ArrowLeft", "esq" }, { "ArrowRight", "dir" }, { "Numpad1", "soco" }, { "Numpad2", "chute" }, { "Numpad3", "ki" }, { "Numpad0", "dash" }, { "Numpad4", "defesa" }, { "Numpad5", "carregar" },
			{ "Numpad6", "raio" }, { "Numpad7", "esp2" }, { "Numpad8", "percep" }, { "Numpad9", "ult" }, { "NumpadAdd", "subir" }, { "NumpadEnter", "descer" }, { "NumpadDecimal", "vinga" }, { "NumpadMultiply", "anda" }, { "NumpadSubtract", "reveza" } };
		return;
	}
	teclas = { { "KeyW", "frente" }, { "KeyS", "tras" }, { "KeyA", "esq" }, { "KeyD", "dir" }, { "ArrowUp", "frente" }, { "ArrowDown", "tras" }, { "ArrowLeft", "esq" }, { "ArrowRight", "dir" },
		{ "Space", "subir" }, { "KeyC", "descer" }, { "ShiftLeft", "dash" }, { "ShiftRight", "dash" }, { "KeyJ", "soco" }, { "KeyN", "chute" }, { "KeyK", "ki" }, { "KeyL", "defesa" }, { "KeyU", "carregar" },
		{ "KeyI", "raio" }, { "KeyO", "esp2" }, { "KeyH", "percep" }, { "KeyF", "vinga" }, { "KeyP", "ult" }, { "KeyQ", "olhaE" }, { "KeyE", "olhaD" }, { "KeyZ", "anda" }, { "KeyX", "reveza" } };
	if (qual == Mapa::j1) { for (const char* s : { "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight" }) teclas.erase(s); teclas["KeyV"] = "dash"; }
}
void Entrada::tecla(const std::string& qual, bool desce)
{
	if (!desce) { k.erase(qual); return; }
	const auto a = teclas.find(qual); if (a == teclas.end()) return;
	usandoControle = false; k[qual] = a->second; pend[a->second] = true;
	if (a->second == "soco" || a->second == "chute")
	{
		bool f = false, t = false; for (const auto& p : k) { f |= p.second == "frente"; t |= p.second == "tras"; }
		zSoco = (f ? 1 : 0) - (t ? 1 : 0);
	}
}
void Entrada::vigiar()
{
	const char* const* B = classico ? CLASSICO : PADRAO;
	for (int i = 0; i < 16; i++)
	{
		const bool v = pad.ligado && pad.b[i]; if (!v) presos[i] = false;
		if (v && !vistos[i] && !presos[i] && i < 12 && B[i])
		{
			const std::string a = B[i]; pend[a] = true; usandoControle = true; for (int q = 0; q < 12; q++) if (B[q] && pad.b[q] && !presos[q] && !std::strcmp(B[q], "carregar")) comRT = true;
			if (a == "soco" || a == "chute") zSoco = std::fabs(pad.eixo[1]) > 0.25 ? -pad.eixo[1] : 0;
		}
		vistos[i] = v;
	}
}
// um aperto rápido nunca se perde, mesmo entre dois quadros
Comandos Entrada::ler()
{
	std::map<std::string, bool> s; for (const auto& p : k) s[p.second] = true;
	Comandos it; it.x = (s["dir"] ? 1 : 0) - (s["esq"] ? 1 : 0); it.z = (s["frente"] ? 1 : 0) - (s["tras"] ? 1 : 0);
	camX = (s["olhaD"] ? 1 : 0) - (s["olhaE"] ? 1 : 0); camY = 0;
	if (pad.ligado)
	{
		const char* const* B = classico ? CLASSICO : PADRAO;
		for (int i = 0; i < 16; i++) if (!pad.b[i]) presos[i] = false;
		for (int i = 0; i < 12; i++) if (B[i] && !presos[i] && pad.b[i]) { s[B[i]] = true; usandoControle = true; }
		if (hipo(pad.eixo[0], pad.eixo[1]) > 0.25) { it.x = pad.eixo[0]; it.z = -pad.eixo[1]; usandoControle = true; }
		if (hipo(pad.eixo[2], pad.eixo[3]) > 0.2) { camX = pad.eixo[2]; camY = pad.eixo[3]; }
	}
	if (pend["soco"] || pend["chute"]) { it.zs = zSoco; it.temZs = true; }
	// carregar (RT) segurado muda o sentido de ataque, ki e dash
	const bool mod = s["carregar"] || comRT; comRT = false; std::map<std::string, bool> bate; n++;
	for (const char* a : { "soco", "chute", "ki", "dash" })
	{
		bate[a] = pend[a] || (s[a] && !cru[a]); cru[a] = s[a]; if (bate[a]) desvio[a] = mod; else if (!s[a]) desvio[a] = false;
	}
	auto segura = [&](const char* a) { return s[a] && !desvio[a]; }; auto bateu = [&](const char* a) { return bate[a] && !mod; };
	it.soco = segura("soco"); it.chute = segura("chute"); it.ki = segura("ki"); it.dash = segura("dash");
	it.socoP = bateu("soco"); it.chuteP = bateu("chute"); it.kiP = bateu("ki"); it.dashP = bateu("dash");
	it.subir = s["subir"]; it.descer = s["descer"]; it.defesa = s["defesa"]; it.carregar = mod; it.percep = s["percep"]; it.andar = s["anda"];
	if (mod && bate["chute"]) it.ultP = true;
	if (pend["ult"]) it.ultP = true;
	auto borda = [&](const char* a) { const bool v = pend[a] || (s[a] && !antes[a]); antes[a] = s[a]; return v; };
	it.defesaP = borda("defesa"); it.raioP = borda("raio"); it.esp2P = borda("esp2"); it.percepP = borda("percep"); it.vingaP = borda("vinga"); it.subirP = borda("subir"); it.revezaP = borda("reveza"); if (it.subirP && mod) { it.revezaP = true; it.subirP = false; } // no controle: carregar mais subir, ou o botão do meio; aí não pula
	if (mod)
	{
		it.percep = false;
		if (bate["ki"]) it.raioP = true;
		if (bate["soco"]) it.esp2P = true;
		if (bate["dash"]) { if (n - qMod <= 22) { it.burstP = true; qMod = -99; } else { it.dragaoP = true; qMod = n; } }
	}
	else if (bate["soco"] || bate["dash"]) // ataque e dash juntos (até 0,1 s de diferença)
	{
		if (bate["soco"]) qSoco = n;
		if (bate["dash"]) qDash = n;
		if (std::abs(qSoco - qDash) <= 6) { it.sumirP = true; qSoco = -99; }
	}
	pend.clear(); return it;
}
}
