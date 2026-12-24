// o ar em volta do raio treme com o calor
float f = (1 - K.sv(casco * 0.2, casco, d)) * K.sv(0, 0.6, d / r); float2 p = float2((z - t * 9) * 0.21, lado * 0.33 / (r + 0.2)), n = float2(K.ru(tN, tNSampler, p + float2(0, t * 0.6)).r, K.ru(tN, tNSampler, p * 1.3 - float2(0, t * 0.8)).g) - 0.5;
return n * f * vale * alfa * min(0.022, 0.026 * casco / max(s, 1)) * step(d, casco) * float2(1, -1);
