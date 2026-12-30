// A cidade que se vê além da Praça Sete (Ferramentas/arena/horizonte.mjs explica U0, U1 e U2). Não há foto: tudo é conta, para uma janela a 5 km não custar nada.
// O segredo é a distância: quando as janelas ficam menores que um ponto da tela, elas se juntam de duas em duas, de quatro em quatro..., e a luz continua cintilando em vez de virar chuvisco ou cinza.
float3 cor = 0.1; float2 passo = max(fwidth(U0), 1e-5), sobe = float2(ddx(U0.x), ddy(U0.x)), afasta = float2(ddx(Fundo), ddy(Fundo)); float tipo = floor(U1.y + 0.5), s = U1.x, longe = Fundo * 0.01; Brilho = 0; Aspereza = 0.9; Espelho = 0.2;
float fura = min(exp2(max(longe - 140, 0) * NevoaLonge * 0.55), 7); // as luzes vencem parte da névoa, como de noite de verdade
if (tipo < 0.5) // parede
{
	float2 u = U0; float alto = U2.x, s2 = frac(s * 57.31), s3 = frac(s * 191.7), s4 = frac(s * 733.3); bool escritorio = s2 > 0.62;
	float3 tons[6] = { float3(0.36, 0.32, 0.26), float3(0.27, 0.265, 0.25), float3(0.45, 0.42, 0.36), float3(0.20, 0.21, 0.225), float3(0.33, 0.24, 0.17), float3(0.50, 0.49, 0.46) }; cor = tons[(int)(s3 * 5.99)] * (0.75 + 0.5 * s4);
	float2 vao = float2(lerp(2.6, 4.2, s4), 3.9), c = u / vao, w = passo / vao; float nivel = max(log2(max(w.x, w.y) * 1.6), 0), a = floor(nivel), mist = frac(nivel); // nivel: quantas vezes juntar as janelas
	float acesas = (escritorio ? 0.16 : 0.27) * (0.5 + s3), luzes[2]; float3 tomDe[2];
	for (int i = 0; i < 2; i++)
	{
		float g = exp2(a + i); float2 k = floor(c / g), f = frac(c / g); float h = K.hh(k + s * 311), h2 = K.hh(k.yx + s * 97 + 5), fileira = escritorio && K.hh(float2(k.y, s * 71)) > 0.90 ? 0.75 : 0; // no escritório, às vezes o andar inteiro ficou aceso
		float cabe = a + i < 0.5 ? step(escritorio ? 0.06 : 0.24, f.x) * step(f.x, escritorio ? 0.94 : 0.76) * step(0.30, f.y) * step(f.y, 0.82) : 0.36; // de longe a janela vira só a parte que ocupa na parede
		luzes[i] = step(1 - max(acesas, fileira), h) * cabe * (0.35 + 1.1 * h2); tomDe[i] = h2 > 0.72 ? float3(0.74, 0.88, 1) : h2 > 0.30 ? float3(1, 0.68, 0.36) : float3(1, 0.82, 0.58);
	}
	float tem = step(4.0, u.y) * step(u.y, alto - 1.2) * step(6, alto); float3 jan = lerp(tomDe[0] * luzes[0], tomDe[1] * luzes[1], mist) * tem; Brilho = jan * 0.95 * fura;
	float pertinho = 1 - K.sv(0.03, 0.12, max(w.x, w.y)); float2 f0 = frac(c), larguras = escritorio ? float2(0.06, 0.94) : float2(0.24, 0.76), qj = float2((f0.x - larguras.x) / (larguras.y - larguras.x), (f0.y - 0.30) / 0.52); // da beira do mapa a janela mais perto fica a uns 100 m: ela ganha caixilho, a luz do teto, a cortina e a sombra do vão
	if (pertinho > 0) { float h3 = K.hh(floor(c) + s * 53 + 2); float2 bj = min(qj, 1 - qj); float caixilho = max(1 - smoothstep(0.03, 0.03 + 2 * w.x, bj.x), max(1 - smoothstep(0.03, 0.03 + 3 * w.y, bj.y), 1 - smoothstep(0.018, 0.018 + 2 * w.x, abs(qj.x - (h3 > 0.5 ? 0.5 : 0.34))))), pano = step(h3, 0.45) * step(qj.x < 0.5 ? qj.x : 1 - qj.x, 0.1 + 0.4 * frac(h3 * 7.7)); Brilho *= lerp(1, (0.55 + 0.75 * qj.y * qj.y + 0.5 * step(0.86, qj.y)) * lerp(1, 0.55, pano) * (1 - 0.9 * saturate(caixilho)), pertinho); }
	float vidro = step(escritorio ? 0.06 : 0.24, f0.x) * step(f0.x, escritorio ? 0.94 : 0.76) * step(0.30, f0.y) * step(f0.y, 0.82) * tem, some = saturate(max(w.x, w.y) * 1.8 - 0.3); vidro = lerp(vidro, 0.29 * tem, some); cor = lerp(cor, 0.025, vidro * 0.85); Aspereza = lerp(0.9, 0.25, vidro * (1 - some)); Espelho = lerp(0.2, 0.5, vidro * (1 - some));
	cor *= 1 - pertinho * tem * (0.35 * (1 - smoothstep(0.0, 0.05 + w.y, abs(f0.y - 0.02))) + 0.45 * step(0, qj.x) * step(qj.x, 1) * (1 - smoothstep(0, 0.05 + w.y, abs(f0.y - 0.845)))); // a junta de cada andar e a sombra da verga
	cor *= 0.78 + 0.35 * K.rn(float2(u.x * 0.6, u.y * 0.07) + s * 40); // o que escorreu da chuva
	Brilho += cor * float3(1, 0.60, 0.30) * exp(-max(u.y - 2, 0) / 13.0) * 0.30; // a luz da rua que sobe pela parede
	if (u.y < 4.0 && alto > 1) Brilho += lerp(float3(1, 0.72, 0.42), float3(0.8, 0.9, 1), step(0.6, K.hh(floor(u.xx / 6) + s * 20))) * step(0.62, K.hh(floor(u.xx / 6) + s * 9 + 3)) * 0.55 * lerp(step(0.8, u.y) * step(u.y, 3.2), 0.5, some); // as lojas
	if (alto > 45 && s4 > 0.86) { float3 neon = s3 > 0.66 ? float3(1, 0.12, 0.06) : s3 > 0.33 ? float3(0.15, 0.45, 1) : float3(1, 0.95, 0.85); Brilho += neon * 1.8 * fura * step(alto - 4.0, u.y) * step(u.y, alto - 1.4) * step(K.hh(floor(u.xx / 14) + s), 0.5); } // letreiro no alto
	if (alto < 0.5) Brilho = cor * float3(0.10, 0.07, 0.05); // casa de máquinas, platibanda e torre
}
else if (tipo < 1.5) // telhado: laje manchada, manta com emendas ou telha, conforme o prédio
{
	float s2 = frac(s * 57.31), w = max(passo.x, passo.y); float2 g = U0 / 3.1, e = abs(frac(g) - 0.5); cor = 0.13 * (0.55 + 0.7 * s) * (0.55 + 0.6 * K.rn(U0 * 0.21) + 0.3 * K.rn(U0 * 0.9 + 5)); if (s2 > 0.80) cor *= float3(1.55, 0.80, 0.58);
	float junta = s2 > 0.55 ? 1 - smoothstep(0.02, 0.02 + w / 3.1, 0.5 - e.x) : 1 - smoothstep(0.015, 0.015 + w / 3.1, 0.5 - max(e.x, e.y)); cor *= 1 - 0.4 * junta * saturate(1 - w * 0.9); float poca = K.sv(0.60, 0.68, K.rn(U0 * 0.13 + 40 * s)); cor *= 1 - 0.45 * poca; Aspereza = lerp(0.9, 0.35, poca); Brilho = cor * float3(0.16, 0.10, 0.07);
}
else if (tipo < 2.5) // a terra: quarteirões, parque e, lá em cima, a serra
{
	float2 q = U0; float urbano = saturate(U2.x), h = U2.y, serra = K.sv(180, 420, h); float m = K.rn(q * 0.021) * 0.6 + K.rn(q * 0.083 + 7) * 0.4, copa = K.rn(q * 0.16) * 0.6 + K.rn(q * 0.41 + 3) * 0.4;
	float3 mato = lerp(float3(0.020, 0.030, 0.014), float3(0.050, 0.060, 0.026), copa), pedra = float3(0.105, 0.075, 0.055) * (0.6 + 0.8 * m); mato = lerp(mato, pedra, serra * K.sv(0.42, 0.66, m)); // a canga vermelha aparece no alto
	cor = lerp(mato, float3(0.085, 0.078, 0.070) * (0.6 + 0.8 * m), saturate(urbano * 1.6));
	{ float2 g1 = q / float2(11, 17), i1 = floor(g1), f1 = (frac(g1) - 0.5) * float2(11, 17), w1 = passo * 1.2; float h1 = K.hh(i1 + 3.3), h2 = K.hh(i1 + 17.1), dc = max(abs(f1.x) - 3.4 - 1.5 * h1, abs(f1.y) - 5.2 - 2.4 * h2), casa = (1 - smoothstep(-w1.x, w1.x, dc)) * step(0.22, h1) * urbano, some = saturate(max(w1.x, w1.y) * 0.16 - 0.3); // as casas e os galpões baixos, vistos de cima: telhado de barro, laje ou zinco, com a cumeeira, e quintal em volta
	float3 telha = h2 > 0.55 ? float3(0.145, 0.066, 0.040) : h2 > 0.28 ? float3(0.115, 0.108, 0.098) : float3(0.165, 0.170, 0.172); telha *= (0.7 + 0.5 * m) * (h2 > 0.55 ? (f1.x > 0 ? 1.12 : 0.78) : 1); cor = lerp(cor, telha, casa * (1 - some)); cor = lerp(cor, lerp(mato, float3(0.07, 0.066, 0.06), h1), (1 - casa) * urbano * 0.55 * (1 - some) * K.sv(0.2, 1.6, dc)); }
	Brilho = cor * float3(1, 0.58, 0.28) * urbano * 0.55;
	float2 g = q / 21.0, w = passo / 21.0; float casas = step(0.965, K.hh(floor(g))) * step(length(frac(g) - 0.5), 0.16); Brilho += float3(1, 0.72, 0.42) * lerp(casas * 1.6, 0.0028, saturate(max(w.x, w.y) * 2 - 0.4)) * urbano * fura; // as casas, que não estão entre os prédios
}
else if (tipo < 3.5) { float d = saturate(1 - (abs(U0.x) + abs(U0.y))); cor = 0; Brilho = lerp(float3(1, 0.50, 0.16), float3(0.95, 0.93, 1), step(0.70, s)) * (0.8 + 2.2 * d) * (0.7 + 0.6 * frac(s * 91)) * (0.93 + 0.07 * sin(T * (3 + 5 * s) + s * 90)) * fura; } // lâmpadas de sódio, e as novas, de LED
else if (tipo < 4.5) { cor = 0; float pisca = frac(T * (0.42 + 0.12 * s) + s * 7); Brilho = float3(1, 0.035, 0.015) * (0.5 + 5.5 * K.sv(0.0, 0.08, pisca) * (1 - K.sv(0.32, 0.55, pisca))) * fura; } // o aviso para os aviões
else // avenida: o asfalto debaixo das lâmpadas e os carros, brancos para cá e vermelhos para lá
{
	float x = U0.x, v = U0.y, av = abs(v), larg = U2.x; cor = 0.05 * (0.75 + 0.5 * K.rn(U0 * float2(0.13, 5))); float poca = 0.55 + 0.45 * cos(x / 42 * 6.28318); { float faixas = larg > 24 ? 3 : 1, d1 = abs(frac(av * faixas + (larg > 24 ? 0 : 0.5)) - 0.5) * larg / (2 * faixas), wl = fwidth(v) * larg * 0.5 + 0.02; cor += 0.22 * (1 - smoothstep(0.07, 0.07 + wl, larg > 24 ? larg / (2 * faixas) * 0.5 - d1 : av * larg * 0.5)) * step(0.45, frac(x / 6)) * saturate(1 - passo.x * 0.3) * saturate(0.4 / wl) * step(av, 0.9); } /* as faixas pintadas */ Brilho = float3(1, 0.56, 0.24) * 0.055 * (0.5 + poca) * (1 - 0.4 * av);
	float mao = v > 0 ? 1 : -1, faixa = floor(av * 3), anda = x - mao * T * (11 + 3 * faixa), casa = 34 + 9 * faixa, k = floor(anda / casa), f = (frac(anda / casa) - 0.5) * casa, tem = step(0.42, K.hh(float2(k, faixa + 5 * mao + 11))) * step(0.12, av);
	float grosso = max(passo.x, 1.3), ponto = saturate(1 - abs(f) / (grosso * 1.2)) * saturate(1 - abs(frac(av * 3) - 0.5) * 2.6), cheio = saturate(passo.x / casa * 1.5 - 0.3), farol = lerp(ponto * tem, 0.10, cheio);
	float vem = -dot(sobe, afasta) * mao; // positivo: o carro vem para quem olha
	Brilho += (vem > 0 ? float3(1, 0.93, 0.80) * 2.6 : float3(1, 0.05, 0.02) * 1.5) * farol * fura * step(4, larg);
}
return cor;
