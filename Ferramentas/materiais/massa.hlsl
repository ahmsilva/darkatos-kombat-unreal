// A massa de energia do Raff, da esfera maior do que a ilha até a que engole a galáxia: uma bola de plasma verde, o brilho em volta e um disco de tudo o que está caindo nela. É calculada no raio de visão, em raios da bola: a placa só diz onde calcular.
// raio = tamanho da bola em metros; forca = 0 só a bola, 1 com o disco cheio
Alfa = 0; float3 o = (WSDemote(Olho) - WSDemote(Meio)).xzy / (raio * 100), l = (WSDemote(Lugar) - WSDemote(Meio)).xzy / (raio * 100) - o; float pl = length(l); float3 d = l / pl; float ate = pl * FundoCena / max(Fundo, 1), b = dot(o, d), beira = K.sv(4.8, 3.3, length(o + l)); float3 m = o - d * b; float perto = length(m);
float3 c = 0, eixo = normalize(float3(0.3, 0.9, 0.34)), g = m / max(perto, 1e-3); float alto = max(0, perto - 1), T = 1;
// 1. o brilho em volta: línguas que saem da beira, atrás de tudo
if (-b > 0 && -b < ate) { float lingua = E.n3(g * 5 + float3(0, t * 0.35, 0)) * 0.65 + E.n3(g * 13 - float3(t * 0.5, 0, 0)) * 0.35; c = float3(0.05, 1, 0.09) * (exp(-alto / 0.05) * 1.5 + exp(-alto / (0.1 + 0.5 * lingua * lingua)) * 0.42 + exp(-alto / 0.9) * 0.07) * (0.55 + 0.6 * forca); T = 1 - saturate(exp(-alto / 0.12) * 0.6); }
// 2. a bola: plasma que escorre em camadas, escuro no fundo e com veios quase brancos
float ks = perto < 1 ? -b - sqrt(max(0, 1 - perto * perto)) : -1; bool bola = ks > 0 && ks < ate;
if (bola)
{
	float3 n = o + d * ks, q = E.gira(n, eixo, t * 0.28), w = float3(E.n3(q * 2.3 + float3(0, t * 0.16, 0)), E.n3(q * 2.3 + 17), E.n3(q * 2.3 + float3(41, 0, t * 0.13))) - 0.5; float NV = saturate(-dot(n, d));
	float f = E.fb(q * 2.6 + w * 2.6), miudo = E.n3(q * 11 + w * 6 - float3(0, t * 0.4, 0)), h = f * 0.78 + miudo * 0.22, veio = pow(1 - abs(2 * E.fb(q * 4.6 + w * 3.4 + 9) - 1), 9);
	c = lerp(float3(0.002, 0.03, 0.005), float3(0.02, 0.6, 0.05), K.sv(0.32, 0.58, h)); c = lerp(c, float3(0.5, 2.7, 0.5), K.sv(0.56, 0.78, h)); c += float3(0.7, 3.4, 0.65) * veio * (0.6 + 0.4 * sin(t * 4 + f * 14));
	c += float3(0.1, 1.9, 0.17) * pow(1 - NV, 2.6); c *= 0.75 + 0.55 * forca;
	T = exp(-max(0, ate - ks) * raio / 1.1) * 0.85; c *= 1 - T * 0.65; // quem está preso logo abaixo da superfície aparece através dela
}
// 3. o disco: o que foi arrancado cai em espiral, mais claro quanto mais perto
float dn = dot(d, eixo), kd = -dot(o, eixo) / (abs(dn) < 1e-3 ? 1e-3 : dn);
if (kd > 0 && kd < ate && (!bola || kd < ks))
{
	float3 A = normalize(cross(eixo, float3(0, 0, 1))), B = cross(eixo, A), P = o + d * kd; float rr = length(P);
	if (rr > 1 && rr < 4.6)
	{
		float lr = log(rr), an = atan2(dot(P, B), dot(P, A)) + 2.7 * lr + t * 0.55; float2 v = float2(cos(an), sin(an)); float f = E.fb(float3(v * 2.3, lr * 3.4 + t * 0.8)), fio = pow(1 - abs(2 * E.n3(float3(v * 7, lr * 6 + t * 1.3)) - 1), 4);
		float corpo = (K.sv(0.4, 0.78, f) * 0.85 + fio * 0.5 * K.sv(0.3, 0.6, f)) * K.sv(4.5, 1.7, rr) * K.sv(1, 1.08, rr) * forca, cobre = saturate(corpo * 0.6);
		c = c * (1 - cobre) + lerp(float3(0.05, 0.85, 0.08), float3(0.9, 2.6, 0.7), K.sv(2.1, 1.05, rr)) * corpo * (0.35 + 1.5 * exp(-(rr - 1) * 1.5)); T *= 1 - cobre;
	}
}
Alfa = (1 - T) * beira; return min(c, 9) * beira;
