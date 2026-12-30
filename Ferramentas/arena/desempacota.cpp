// Abre a malha de origem guardada num .uasset (bloco FCompressedBuffer, compactado com Oodle), sem abrir o editor. Uso: desempacota <arquivo.uasset> <saida.bin>
// Quem compila é desempacota.ps1; quem usa é arvore.mjs.
#include "oodle2.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

static uint32_t b32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
static uint64_t b64(const uint8_t* p) { return uint64_t(b32(p)) << 32 | b32(p + 4); }

int main(int n, char** v)
{
	if (n < 3) return 2; FILE* f = std::fopen(v[1], "rb"); if (!f) { std::printf("não abri %s\n", v[1]); return 1; }
	std::fseek(f, 0, SEEK_END); std::vector<uint8_t> b(std::ftell(f)); std::rewind(f); const bool leu = std::fread(b.data(), 1, b.size(), f) == b.size(); std::fclose(f); if (!leu) return 1;
	size_t i = 0; while (i + 64 < b.size() && b32(&b[i]) != 0xb7756362) i++; if (i + 64 >= b.size()) { std::printf("sem bloco compactado\n"); return 1; }
	const uint8_t* h = &b[i]; const uint32_t blocos = b32(h + 12); const uint64_t cru = b64(h + 16); const size_t cada = size_t(1) << h[11]; if (i + 64 + 4ull * blocos > b.size()) return 1;
	std::vector<uint8_t> sai; sai.reserve(cru); const uint8_t* p = h + 64 + 4ull * blocos;
	for (uint32_t k = 0; k < blocos; k++)
	{
		const uint32_t s = b32(h + 64 + 4ull * k); const size_t r = static_cast<size_t>(std::min<uint64_t>(cada, cru - k * uint64_t(cada))); if (p + s > b.data() + b.size()) return 1;
		std::vector<uint8_t> t(r + 64); if (s == r) std::memcpy(t.data(), p, r); else if (OodleLZ_Decompress(p, s, t.data(), r, OodleLZ_FuzzSafe_Yes) != static_cast<OO_SINTa>(r)) { std::printf("bloco %u com erro\n", k); return 1; }
		sai.insert(sai.end(), t.begin(), t.begin() + r); p += s;
	}
	f = std::fopen(v[2], "wb"); if (!f) return 1; std::fwrite(sai.data(), 1, sai.size(), f); std::fclose(f); return 0;
}
