// fogo, explosão, fumaça e poeira: filmes de simulação de fluido (classe Filmes de src/energia.js e Particulas de src/efeitos.js)
// U1 = avanço e giro | U2 = alfa e tipo (+10 = preta) | U3 = brilho e idade | U4 = altura e tamanho | U5.x = distância | U5.y e U6 = miolo
float2 q = U0; float preta = step(9.5, U2.y), tipo = U2.y - preta * 10, idade = U3.y, tam = U4.y; float3 cor = Vc * Vc, quente = float3(U5.y, U6); float4 x; float3 c; float a, h;
float macio = saturate((FundoCena - Fundo) / clamp(tam * 22, 4, 90));
if (tipo > 4.5) // poeira: cada nuvem começa num ponto do filme e anda devagar
{
	float an = idade * 6.28 + (1 - U2.x) * (idade - 0.5) * 1.4; float2 p = q - 0.5; p = float2(cos(an) * p.x + sin(an) * p.y, -sin(an) * p.x + cos(an) * p.y) * 0.94;
	float k = idade * 64 + (1 - U2.x) * 14; float4 f = K.filme(t4, t4Sampler, 8, k, 64, true, p + 0.5);
	Alfa = min(1, f.a * 1.5) * U2.x * macio * step(max(abs(p.x), abs(p.y)), 0.49); return cor * (0.72 + f.b * 0.85) * Alfa;
}
float2 w = (K.ru(tN, tNSampler, q * 0.7 + U1.y).rg - 0.5) * 0.035, k = q + w;
if (tipo < 0.5) x = K.filme(t0, t0Sampler, 5, U1.x * 25, 25, false, k);
else if (tipo < 1.5) x = K.filme(t1, t1Sampler, 5, U1.x * 25, 25, false, k);
else if (tipo < 2.5) x = K.filme(t2, t2Sampler, 8, U1.x * 64, 64, true, k);
else if (tipo < 3.5) x = K.filme(t3, t3Sampler, float2(16, 5), U1.x * 80, 80, true, k);
else x = K.filme(t4, t4Sampler, 8, U1.x * 64, 64, true, k);
h = x.g; float2 m = abs(q - 0.5) * 2; float beira = 1 - K.sv(0.72, 1, max(m.x, m.y) + (w.x + w.y) * 4); // o filme nunca mostra a borda do quadro
float perto = K.sv(0.25, 0.25 + min(tam, 3) * 0.45, U5.x), chao = K.sv(-0.02, min(tam * 0.16, 0.9), U4.x);
if (tipo < 1.5) // explosão: o fogo ilumina a própria fumaça
{
	float luz = 1 - K.sv(0, 0.7, U1.x); float3 fu = float3(0.03, 0.028, 0.026) + pow(x.b, 1.4) * float3(0.62, 0.58, 0.54) * (0.55 + 0.6 * q.y) + cor * luz * x.b * 0.5; a = x.a;
	c = preta > 0.5 ? (fu * 0.4 + K.brasa(h * 0.66, cor, quente) * 0.9) * a : (fu + K.brasa(min(0.8, h * 1.1), cor, quente) * U3.x) * a;
}
else if (tipo < 3.5)
{
	h *= K.sv(idade * 0.62 - 0.12, idade * 0.62 + 0.1, h + 0.02);
	if (preta > 0.5) { float4 z = K.treva(h, cor, quente); c = z.rgb * 1.6; a = z.a; } else { c = K.brasa(h, cor, quente) * U3.x; a = K.sv(0.05, 0.5, h) * 0.5; }
}
else { a = min(1, x.a * 1.25 * K.sv(idade * 0.75 - 0.2, idade * 0.75 + 0.25, x.a + 0.05)); c = cor * (0.4 + x.b * 0.85) * U3.x * a; }
float tudo = U2.x * perto * chao * beira * macio; Alfa = a * tudo; return c * tudo;
