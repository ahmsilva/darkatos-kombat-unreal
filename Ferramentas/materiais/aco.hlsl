// a lâmina do Boris: aço escovado, com riscos finos ao longo do fio, a linha da têmpera, o gume polido e veios de raio presos dentro do metal. UV.x vai do cabo à ponta; UV.y, do gume (0) ao dorso (1)
// Cor e Forca: o ki dele (DKLutador). Em 0 os veios só respiram; em 4.5 ficam incandescentes e ramificam. O aço continua à mostra: quem acende é o veio, não a lâmina inteira
struct FVeio
{
	float h(float x, float y) { float2 p = frac(float2(x, y) * float2(0.1031, 0.1030)); p += dot(p, p.yx + 33.33); return frac((p.x + p.y) * p.x); }
	/** linha quebrada em x, que muda devagar com o tempo; de -0.5 a 0.5 */
	float q(float x, float t, float s) { float i = floor(x) + s, f = frac(x), a = floor(t), b = smoothstep(0, 1, t - a); return lerp(lerp(h(i, a), h(i + 1, a), f), lerp(h(i, a + 1), h(i + 1, a + 1), f), b) - 0.5; }
	/** a altura do tronco do raio em cada ponto da lâmina */
	float meio(float x, float t, float s) { return 0.52 + 0.46 * q(x * 0.55, t * 0.35, s) + 0.30 * q(x * 1.7, t * 0.6, s + 31) + 0.15 * q(x * 5.3, t * 1.3, s + 67) + 0.06 * q(x * 13, t * 2.5, s + 89); }
	/** distância até o tronco, com sinal */
	float tronco(float2 p, float t, float s) { float d = (meio(p.x + 0.03, t, s) - meio(p.x - 0.03, t, s)) / 0.06; return (p.y - meio(p.x, t, s)) / sqrt(1 + d * d); }
	/** os galhos: um a cada 1.7 largura de lâmina. x = miolo, y = clarão */
	float2 ramos(float2 p, float t, float s, float w, float esc)
	{
		float2 r = 0;
		for (int j = -1; j <= 0; j++)
		{
			float k = floor(p.x / 1.7) + j, x0 = (k + 0.2 + 0.6 * h(k + s, 5)) * 1.7, u = p.x - x0, c = 0.7 + 0.9 * h(k + s, 11), inc = (h(k + s, 23) > 0.5 ? 1 : -1) * (0.22 + 0.38 * h(k + s, 37)), sai = saturate(u * 4);
			float y = meio(x0, t, s) + inc * u + (0.20 * q(u * 5 + k * 9, t * 0.9, s + 113) + 0.07 * q(u * 14 + k * 9, t * 2, s + 139)) * sai, d = abs(p.y - y) / sqrt(1 + inc * inc * 2.5) * esc;
			float v = saturate(1 - u / c) * smoothstep(0, 0.22, u); r += v * float2(exp(-pow(d / (w * 0.7), 2)), exp(-d / (w * 3)));
		}
		return r;
	}
};
FVeio Ve;
#define RISCO(u) (K.rn((u) * float2(9, 260)) * 0.6 + K.rn((u) * float2(23, 610) + 3.7) * 0.4)
float r = RISCO(UV), mancha = K.rn(UV * float2(6, 11) + 1.9) * 0.6 + K.rn(UV * float2(17, 29)) * 0.4;
float onda = 0.23 + 0.07 * (K.rn(float2(UV.x * 24, 0.5)) - 0.5) + 0.04 * (K.rn(float2(UV.x * 71, 7.5)) - 0.5); // a têmpera: abaixo dela o aço é mais claro e mais fosco
float duro = 1 - K.sv(onda - 0.012, onda + 0.030, UV.y), linha = exp(-pow((UV.y - onda) / 0.012, 2)), fio = 1 - K.sv(0.03, 0.09, UV.y);
// ---- os veios. Conta tudo em larguras de lâmina (ela tem 20.6 de comprimento)
float f = saturate(Forca / 4.5), bico = saturate((UV.x - 0.932) / 0.068), corte = 0.86 * bico + 0.14 * pow(bico, 3.2), esc = max(1 - corte, 0.05); // na ponta o gume sobe até o dorso, e os veios se juntam
float3 Vt = mul(Parameters.TangentToWorld, Parameters.CameraVector); float2 vista = Vt.xy / max(Vt.z, 0.45), pele = float2(UV.x * 20.6, UV.y);
float px = max(length(float2(ddx(pele.y), ddy(pele.y))), 0.002); // de longe o veio não fica mais fino que um ponto da tela
const float FUNDO[3] = { 0.30, 0.15, 0.05 }, GROSSO[3] = { 0.046, 0.030, 0.016 }, GANHO[3] = { 0.34, 1.0, 0.40 }, SEM[3] = { 3, 211, 401 }; // três camadas: a do fundo larga e apagada, o raio principal, e um fio quase na superfície
float3 luz = 0; float clarao = 0, fenda = 0;
for (int i = 0; i < 3; i++)
{
	float2 p = pele - vista * FUNDO[i]; p.y = (p.y - corte) / esc; // quanto mais fundo, mais ele escorrega quando a lâmina gira
	float w0 = GROSSO[i] * (1 + 0.35 * f), w = max(w0, px * 0.7), d = abs(Ve.tronco(p, T, SEM[i])) * esc; float2 g = Ve.ramos(p, T, SEM[i], w, esc) * (0.40 + 0.60 * f);
	float corre = pow(0.5 + 0.5 * cos(6.2832 * (p.x * 0.13 - T * (1.1 + 0.3 * i) + i * 0.37)), 6), e = GANHO[i] * sqrt(w0 / w) * (0.50 + 0.95 * corre) * (0.75 + 0.25 * Ve.h(floor(T * 18), i + 1)); // pulsos do cabo para a ponta
	float nuc = e * (exp(-pow(d / w, 2)) + g.x), halo = e * (exp(-d / (w * 4)) + g.y), k = saturate(nuc) * (i == 0 ? 0.15 : 1); // a luz do fundo chega mais violeta, a de cima quase branca
	luz += halo * Cor.rgb * 0.55 + nuc * lerp(Cor.rgb * 3, float3(0.62, 0.50, 1) * 5, k); clarao += halo; fenda += GANHO[i] * exp(-pow(d / (w * 3.2), 2));
}
float dentro = K.sv(0.05, 0.18, UV.y) * (1 - K.sv(0.90, 0.965, UV.y)) * K.sv(0, 0.02, UV.x), viva = (0.28 + 0.72 * pow(f, 0.6)) * dentro; // gume e dorso ficam só de aço
Brilho = luz * viva * (0.80 + 0.30 * r);
// a fenda por onde se vê o raio: escurece o aço em volta e afunda o relevo
float2 cima = float2(pele.x, (pele.y - corte) / esc); float ds = Ve.tronco(cima, T, SEM[1]) * esc, ws = 0.05, cava = ds / ws * exp(-pow(ds / ws, 2)) * dentro * saturate(0.03 / px);
Relevo = normalize(float3(0, (r - RISCO(UV + float2(0, 0.0012))) * 0.22 - cava * 0.75, 1));
Aspereza = saturate(0.15 + 0.10 * r + 0.08 * mancha + 0.12 * duro * (1 - fio) - 0.03 * fio);
float escuro = saturate(fenda * 0.60 + clarao * 0.16) * dentro;
#undef RISCO
return lerp(float3(0.60, 0.63, 0.70), float3(0.80, 0.83, 0.88), saturate(duro * 0.8 + linha * 0.35)) * (0.90 + 0.10 * r) * (0.94 + 0.06 * mancha) * lerp(float3(1, 1, 1), float3(0.20, 0.17, 0.32), escuro);
