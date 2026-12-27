// fogo, explosão, fumaça e poeira: filmes de simulação de fluido (classe Filmes de src/energia.js e Particulas de src/efeitos.js)
// U1 = avanço e giro | U2 = alfa e tipo (+10 = preta) | U3 = brilho e idade | U4 = altura e tamanho | U5.x = distância | U5.y e U6 = miolo | U7 = espelho (-1) e quanto está dentro de um buraco | tipo 8 = chamas negras
float2 q = U0; float preta = step(9.5, U2.y), tipo = U2.y - preta * 10, idade = U3.y, tam = U4.y; float3 cor = Vc * Vc, quente = float3(U5.y, U6); float4 x; float3 c; float a, h;
float macio = saturate((FundoCena - Fundo) / clamp(tam * 22, 4, 90));
if (tipo > 4.5 && tipo < 5.5) // poeira: cada nuvem começa num ponto do filme e anda devagar
{
	float an = idade * 6.28 + (1 - U2.x) * (idade - 0.5) * 1.4; float2 p = q - 0.5; p = float2(cos(an) * p.x + sin(an) * p.y, -sin(an) * p.x + cos(an) * p.y) * 0.94;
	float k = idade * 64 + (1 - U2.x) * 14; float4 f = K.filme(t4, t4Sampler, 8, k, 64, true, p + 0.5);
	Alfa = min(1, f.a * 1.5) * U2.x * macio * step(max(abs(p.x), abs(p.y)), 0.49); return cor * (0.72 + f.b * 0.85) * Alfa;
}
if (tipo > 7.5) // chamas negras: linguas opacas de breu, com a beirada vermelha embaixo e violeta em cima. A peça vem deitada no rumo em que sobe, então o alto do fogo é q.x
{
	float2 o = float2(U7.x < -0.5 ? 1 - q.y : q.y, q.x), p = o; float s = U1.x * 2, giro = U1.y;
	float3 n1 = K.ru(tN, tNSampler, float2(p.x * 0.45 + giro, p.y * 0.3 - s * 0.6)).rgb, n2 = K.ru(tN, tNSampler, float2(p.x * 1.7 - giro, p.y * 0.55 - s * 1.15)).rgb;
	p.x += ((n1.r - 0.5) * 0.62 + (n2.g - 0.5) * 0.2) * p.y; p.y += (n2.r - 0.5) * 0.16 * p.y;
	float f = max(K.filme(t3, t3Sampler, float2(16, 5), U1.x * 80, 80, true, p).g, K.filme(t3, t3Sampler, float2(16, 5), U1.x * 80 + 37, 80, true, float2((p.x - 0.5) * -1.25 + 0.5, p.y * 1.15)).g * 0.9);
	float pontas = 0.5 + 0.5 * cos((p.x - 0.5) * 17 + giro * 3 + (n1.b - 0.5) * 5), alto = 0.48 + 0.58 * pontas * (1 - abs(p.x - 0.5) * 1.5), corpo = (1 - K.sv(0.1, 0.36, abs(p.x - 0.5))) * (1 - K.sv(alto * 0.35, alto, p.y));
	float campo = corpo * 0.8 + f * (0.62 - 0.2 * p.y) + (n2.b - 0.5) * 0.5 - p.y * 0.12 - idade * idade * 0.5, breu = K.sv(0.2, 0.52, campo), fio = K.sv(0.08, 0.24, campo) * (1 - K.sv(0.24, 0.5, campo)), veio = f * f * K.sv(0.35, 0.8, campo);
	float some = K.sv(0, 0.16, o.y) * (1 - K.sv(0.85, 1, o.y)) * (1 - K.sv(0.7, 1, abs(o.x - 0.5) * 2)) * U2.x * macio * K.sv(0.25, 0.25 + min(tam, 3) * 0.45, U5.x);
	Alfa = breu * 0.96 * some; return (lerp(float3(0.75, 0.012, 0.03), float3(0.13, 0.035, 0.5), K.sv(0.1, 0.6, o.y)) * fio * (0.25 + 0.9 * n1.g) * (1 - 0.5 * idade) * 0.9 * U3.x + float3(0.05, 0.028, 0.085) * veio * breu) * some;
}
float2 w = (K.ru(tN, tNSampler, q * 0.7 + U1.y).rg - 0.5) * 0.035, k = q + w; if (U7.x < -0.5) k.x = 1 - k.x;
if (tipo < 0.5) x = K.filme(t0, t0Sampler, 5, U1.x * 25, 25, false, k);
else if (tipo < 1.5) x = K.filme(t1, t1Sampler, 5, U1.x * 25, 25, false, k);
else if (tipo < 2.5) x = K.filme(t2, t2Sampler, 8, U1.x * 64, 64, true, k);
else if (tipo < 3.5) x = K.filme(t3, t3Sampler, float2(16, 5), U1.x * 80, 80, true, k);
else if (tipo < 4.5) x = K.filme(t4, t4Sampler, 8, U1.x * 64, 64, true, k);
else if (tipo < 6.5) x = K.filme(t5, t5Sampler, 5, U1.x * 25, 25, false, k);
else x = K.filme(t6, t6Sampler, 8, U1.x * 64, 64, true, k);
h = x.g; float2 m = abs(q - 0.5) * 2; float beira = 1 - K.sv(0.72, 1, max(m.x, m.y) + (w.x + w.y) * 4); // o filme nunca mostra a borda do quadro
float perto = K.sv(0.25, 0.25 + min(tam, 3) * 0.45, U5.x), chao = tipo > 5.5 ? 1 : lerp(K.sv(-0.02, min(tam * 0.16, 0.9), U4.x), 1, saturate(U7.y)); // rente ao chão some aos poucos, menos onde o chão está aberto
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
else if (tipo > 5.5) // terra que voa e fumaça grossa: a parte de baixo pega a luz do que arde (miolo * brilho)
{
	float alto = (q.x - 0.5) * sin(U1.y) + (q.y - 0.5) * cos(U1.y), baixo = saturate(0.62 - alto * 1.15), resta = 1 - idade;
	if (tipo < 6.5) a = x.a * (1 - K.sv(0.6, 1, idade));
	else { float n = K.ru(tN, tNSampler, q * 0.4 + U1.y + idade * 0.12).r; a = x.a * x.a * K.sv(idade * 0.7 - 0.1, idade * 0.7 + 0.55, x.a * (0.3 + 0.35 * x.b + 0.75 * n) - dot(q - 0.5, q - 0.5) * 1.1); } // rói pelas beiras e pelos vazios
	c = (cor * (0.28 + x.b * 0.95) + quente * U3.x * baixo * baixo * resta * resta * (0.12 + 0.88 * pow(1 - saturate(x.b), 1.5))) * a;
}
else { a = min(1, x.a * 1.25 * K.sv(idade * 0.75 - 0.2, idade * 0.75 + 0.25, x.a + 0.05)); c = cor * (0.4 + x.b * 0.85) * U3.x * a; }
float tudo = U2.x * perto * chao * beira * macio; Alfa = a * tudo; return c * tudo;
