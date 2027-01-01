// O chão e as luzes da cidade que se vê além da Praça Sete (Ferramentas/arena/horizonte.mjs explica U0, U1 e U2). Não há foto: tudo é conta. Os prédios e as casas são de cidade.hlsl; os carros, de transito.hlsl.
// PINTA_CASAS e PINTA_CARROS: a partir de quantos metros as casas e os carros são só pintados no chão, porque antes disso existem de verdade: os números de horizonte_base.mjs
#define PINTA_CASAS 2700
#define PINTA_CARROS 1500
#if !DESENHA
if (U1.y > 2.5 && U1.y < 4.5) { float3 f = Olho - Lugar; float d = max(length(f), 1); f /= d; float3 lado = normalize(cross(float3(0, 0, 1), f) + float3(1e-5, 0, 0)), cima = cross(f, lado); Empurra = (lado * U0.x + cima * U0.y) * max(U2.y * 100, d * 3.4 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w); } // a luz olha para a câmera e nunca tem menos de três pontos da tela de largura: menor que isso, ela pisca
#else
float3 cor = 0.1; float2 passo = max(fwidth(U0), 1e-5), sobe = float2(ddx(U0.x), ddy(U0.x)), afasta = float2(ddx(Fundo), ddy(Fundo)); float tipo = floor(U1.y + 0.5), s = U1.x, longe = Fundo * 0.01; Brilho = 0; Aspereza = 0.9; Espelho = 0.2;
float reta = longe / max(-dot(Olhar, ResolvedView.ViewForward), 0.35), fura = min(exp2(max(reta - 140, 0) * NevoaLonge * 0.55), 7); // as luzes vencem parte da névoa, como de noite de verdade
if (tipo < 2.5) // a terra: quarteirões, parque e, lá em cima, a serra
{
	float2 q = U0; float urbano = saturate(U2.x), h = U2.y, serra = K.sv(180, 420, h); float m = K.rn(q * 0.021) * 0.6 + K.rn(q * 0.083 + 7) * 0.4, copa = K.rn(q * 0.16) * 0.6 + K.rn(q * 0.41 + 3) * 0.4;
	float3 mato = lerp(float3(0.020, 0.030, 0.014), float3(0.050, 0.060, 0.026), copa), pedra = float3(0.105, 0.075, 0.055) * (0.6 + 0.8 * m); mato = lerp(mato, pedra, serra * K.sv(0.42, 0.66, m)); // a canga vermelha aparece no alto
	cor = lerp(mato, float3(0.085, 0.078, 0.070) * (0.6 + 0.8 * m), saturate(urbano * 1.6));
	{ float2 g1 = q / float2(11, 17), i1 = floor(g1), f1 = (frac(g1) - 0.5) * float2(11, 17), w1 = passo * 1.2; float h1 = K.hh(i1 + 3.3), h2 = K.hh(i1 + 17.1), dc = max(abs(f1.x) - 3.4 - 1.5 * h1, abs(f1.y) - 5.2 - 2.4 * h2), casa = (1 - smoothstep(-w1.x, w1.x, dc)) * step(0.22, h1) * urbano * step(PINTA_CASAS, length(q)), some = saturate(max(w1.x, w1.y) * 0.16 - 0.3); // as casas e os galpões baixos, vistos de cima: telhado de barro, laje ou zinco, com a cumeeira, e quintal em volta
	float3 telha = h2 > 0.55 ? float3(0.145, 0.066, 0.040) : h2 > 0.28 ? float3(0.115, 0.108, 0.098) : float3(0.165, 0.170, 0.172); telha *= (0.7 + 0.5 * m) * (h2 > 0.55 ? (f1.x > 0 ? 1.12 : 0.78) : 1); cor = lerp(cor, telha, casa * (1 - some)); cor = lerp(cor, lerp(mato, float3(0.07, 0.066, 0.06), h1), (1 - casa) * urbano * 0.55 * (1 - some) * K.sv(0.2, 1.6, dc)); }
	Brilho = cor * float3(1, 0.58, 0.28) * urbano * 0.55;
	float2 g = q / 21.0, w = passo / 21.0; float wc = max(w.x, w.y), casas = step(0.965, K.hh(floor(g))) * (1 - smoothstep(0.16 - wc * 0.7, 0.16 + wc * 0.7, length(frac(g) - 0.5))); Brilho += float3(1, 0.72, 0.42) * lerp(casas * 1.6, 0.0028, saturate(wc * 6 - 0.6)) * urbano * fura * K.sv(PINTA_CASAS - 500, PINTA_CASAS, length(q)); // as casas, que não estão entre os prédios
}
else if (tipo < 3.5) { float d = saturate(1 - (abs(U0.x) + abs(U0.y))), cabe = saturate(U2.y / max(longe * 3.4 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w, 0.01)); cor = 0; Brilho = lerp(float3(1, 0.50, 0.16), float3(0.95, 0.93, 1), step(0.70, s)) * (0.8 + 2.2 * d) * (0.7 + 0.6 * frac(s * 91)) * lerp(0.4, 1, cabe * cabe) * fura; } // lâmpadas de sódio, e as novas, de LED. Não tremem
else if (tipo < 4.5) { cor = 0; Brilho = float3(1, 0.035, 0.015) * 2.2 * fura; } // o aviso para os aviões: o dos prédios daqui é fixo
else // avenida: o asfalto debaixo das lâmpadas e os carros, brancos para cá e vermelhos para lá
{
	float x = U0.x, v = U0.y, av = abs(v), larg = U2.x; cor = 0.05 * (0.75 + 0.5 * K.rn(U0 * float2(0.13, 5))); float poca = 0.55 + 0.45 * cos(x / 42 * 6.28318); { float faixas = larg > 24 ? 3 : 1, d1 = abs(frac(av * faixas + (larg > 24 ? 0 : 0.5)) - 0.5) * larg / (2 * faixas), wl = fwidth(v) * larg * 0.5 + 0.02; cor += 0.22 * (1 - smoothstep(0.07, 0.07 + wl, larg > 24 ? larg / (2 * faixas) * 0.5 - d1 : av * larg * 0.5)) * step(0.45, frac(x / 6)) * saturate(1 - passo.x * 0.3) * saturate(0.4 / wl) * step(av, 0.9); } /* as faixas pintadas */ Brilho = float3(1, 0.56, 0.24) * 0.055 * (0.5 + poca) * (1 - 0.4 * av);
	float mao = v > 0 ? 1 : -1, faixa = floor(av * 3), anda = x - mao * T * (11 + 3 * faixa), casa = 34 + 9 * faixa, k = floor(anda / casa), f = (frac(anda / casa) - 0.5) * casa, tem = step(0.42, K.hh(float2(k, faixa + 5 * mao + 11))) * step(0.12, av);
	float grosso = max(passo.x, 1.3), ponto = saturate(1 - abs(f) / (grosso * 1.2)) * saturate(1 - abs(frac(av * 3) - 0.5) * 2.6), wv = fwidth(av) * 3, cheio = max(saturate(passo.x / casa * 1.5 - 0.3), saturate(wv * 2.2 - 0.5)), farol = lerp(ponto * tem, 0.10, cheio);
	float vem = -dot(sobe, afasta) * mao; // positivo: o carro vem para quem olha
	Brilho += (vem > 0 ? float3(1, 0.93, 0.80) * 2.6 : float3(1, 0.05, 0.02) * 1.5) * farol * fura * step(4, larg) * K.sv(PINTA_CARROS - 120, PINTA_CARROS + 60, U2.y) * step(av, 1);
	if (av > 1) { float w = max(passo.x, 0.01), m = (av - 1) * larg * 0.5; cor = 0.13 * (0.7 + 0.5 * K.rn(U0 * float2(0.4, 9))) * (1 - 0.25 * saturate(1 - w) * step(0.94, frac(x / 1.5))); cor = lerp(cor, 0.26, step(m, 0.3)); Brilho = cor * float3(1, 0.56, 0.24) * 0.42 * (0.45 + poca); } // a calçada, com a guia
}
return cor;
#endif
#undef PINTA_CASAS
#undef PINTA_CARROS
return 0;
