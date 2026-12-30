// fogo, explosão, fumaça e poeira: filmes de simulação de fluido (classe Filmes de src/energia.js e Particulas de src/efeitos.js)
// U1 = avanço e giro | U2 = alfa e tipo (+10 = preta) | U3 = brilho e idade | U4 = altura e tamanho | U5.x = distância | U5.y e U6 = miolo | U7 = espelho (-1) e quanto está dentro de um buraco | tipo 8 = chamas negras
// SOL: a fumaça, a terra e a poeira pegam a luz da cena. L = o sol visto da folha onde o filme é desenhado (x e y ao longo dela, z para a câmera); a folha pode estar girada, por isso os eixos saem das derivadas
float3 lugar = Parameters.WorldPosition_CamRelative, px = ddx(lugar), py = ddy(lugar); float2 qx = ddx(U0), qy = ddy(U0); float gira = qx.x * qy.y - qy.x * qx.y; gira = abs(gira) < 1e-12 ? 1e-12 : gira;
float3 eixoX = (px * qy.y - py * qx.y) / gira, eixoY = (py * qx.x - px * qy.x) / gira, solDir = View.DirectionalLightDirection; eixoX /= max(length(eixoX), 1e-4); eixoY /= max(length(eixoY), 1e-4);
float3 L = float3(dot(solDir, eixoX), dot(solDir, eixoY), dot(solDir, -normalize(lugar)));
float3 corSol = clamp(View.DirectionalLightColor.rgb / 1.40, 0, 2.2), corCeu = clamp(View.SkyLightColor.rgb / 1.6, 0.10, 1.6) * float3(0.90, 0.98, 1.10); // 1 = o dia da arena (DKArena: ForcaSol / pi e ForcaCeu)
struct FLuzFumo
{
	/** x, y no filme; a = quanto há de fumaça ali; na = quanto há no caminho até o sol. Devolve a luz, em volta de 1 */
	float3 ler(float2 lugarNoFilme, float a, float na, float3 L, float3 sol, float3 ceu)
	{
		float2 r = (lugarNoFilme - 0.5) * 1.9; float3 n = float3(r, sqrt(max(1 - dot(r, r), 0.06))); // cada novelo é meio redondo
		float frente = saturate(dot(n, L) * 0.55 + 0.45 + (a - na) * 0.55), passa = exp(-1.7 * na), contra = pow(saturate(-L.z), 3) * (1 - saturate(a)) * 1.6; // contra o sol, a beira fina acende
		return ceu * (0.34 + 0.16 * (1 - saturate(a))) + sol * (frente * (0.36 + 1.05 * passa) + contra * passa);
	}
};
FLuzFumo Fumo; float2 rumoSol = L.xy * 0.085;
float2 q = U0; float preta = step(9.5, U2.y), tipo = U2.y - preta * 10, idade = U3.y, tam = U4.y; float3 cor = Vc * Vc, quente = float3(U5.y, U6); float4 x; float3 c; float a, h;
float macio = saturate((FundoCena - Fundo) / clamp(tam * 22, 4, 90));
if (tipo > 4.5 && tipo < 5.5) // poeira: cada nuvem começa num ponto do filme e anda devagar
{
	float an = idade * 6.28 + (1 - U2.x) * (idade - 0.5) * 1.4; float2 p = q - 0.5; p = float2(cos(an) * p.x + sin(an) * p.y, -sin(an) * p.x + cos(an) * p.y) * 0.94;
	float k = idade * 64 + (1 - U2.x) * 14; float4 f = K.filme(t4, t4Sampler, 8, k, 64, true, p + 0.5);
	Alfa = min(1, f.a * 1.5) * U2.x * macio * step(max(abs(p.x), abs(p.y)), 0.49); float2 s2 = rumoSol; s2 = float2(cos(an) * s2.x + sin(an) * s2.y, -sin(an) * s2.x + cos(an) * s2.y); float na = K.quadro(t4, t4Sampler, 8, K.modu(k, 64), p + 0.5 + s2).a;
	return cor * (0.62 + f.b * 0.85) * Fumo.ler(q, f.a, na, L, corSol, corCeu) * Alfa;
}
if (tipo > 8.5) // a explosão de gasolina (Ferramentas/arena/explosao_gasolina.py): nasce no chão, a beira de baixo do quadro. O fogo é o da simulação, e a fumaça dela é preta, acesa por dentro
{
	float2 g = q + (K.ru(tN, tNSampler, q * 0.7 + U1.y).rg - 0.5) * 0.010; if (U7.x < -0.5) g.x = 1 - g.x; float4 f = K.filme(t7, t7Sampler, 8, U1.x * 63, 64, false, g); float forte = 1 - K.sv(0.10, 0.75, U1.x);
	float3 fumo = 0.006 + pow(f.b, 1.35) * float3(0.150, 0.142, 0.135) * Fumo.ler(q, f.a, saturate(f.a + 0.2), L, corSol, corCeu) + cor * (f.b * 0.10 + f.g * 0.22) * forte;
	float some = U2.x * macio * K.sv(0.25, 0.25 + min(tam, 6) * 0.45, U5.x); Alfa = f.a * some; return (fumo * f.a + K.brasa(min(0.93, f.g * 1.04), cor, quente) * U3.x * f.a) * some;
}
if (tipo > 7.5) // chamas negras: linguas de breu que sobem, se enrolam e se soltam; so' algumas guardam brasa na beirada. A peça vem deitada no rumo em que sobe, então o alto do fogo é q.x
{
	float2 o = float2(U7.x < -0.5 ? 1 - q.y : q.y, q.x); float x0 = o.x - 0.5, y = o.y, s = U1.x * 2, giro = U1.y;
	float3 n1 = K.ru(tN, tNSampler, float2(x0 * 0.22 + giro, y * 0.2 - s * 0.42)).rgb, n2 = K.ru(tN, tNSampler, float2(x0 * 0.5 - giro * 1.7, y * 0.3 - s * 0.8)).rgb, n3 = K.ru(tN, tNSampler, float2(x0 * 1.3 + giro * 0.6, y * 0.6 - s * 1.5)).rgb;
	float px = x0 + ((n1.r - 0.5) * 0.6 + (n2.g - 0.5) * 0.32 + (n3.r - 0.5) * 0.05) * y, campo = -9;
	for (int i = 0; i < 3; i++) // a do meio é alta, as dos lados mais baixas
	{
		float alto = i == 1 ? 0.93 : 0.58 + 0.16 * sin(giro * 5 + i * 1.7 + s * 3.1), u = clamp(y / alto, 0, 1.3), larg = 0.19 * (0.45 + 0.55 * K.sv(0, 0.3, u)) * pow(saturate(1 - u), 0.8);
		float meio = (i - 1) * (0.13 + 0.05 * sin(giro * 3 + i)) * saturate(y * 4 + 0.3) * (1 - 0.3 * y); campo = max(campo, (larg - abs(px - meio)) / 0.2 - saturate(u - 1) * 3);
	}
	campo += (n2.b - 0.5) * (0.12 + 0.75 * y) + (n3.g - 0.5) * (0.06 + 0.38 * y) - idade * idade * 0.6;
	float breu = K.sv(-0.03, 0.1, campo), veu = K.sv(-0.45, 0, campo) * 0.22, beira = K.sv(-0.1, -0.01, campo) * (1 - K.sv(0, 0.13, campo)); // o véu é a fuligem em volta
	float acende = K.sv(0.5, 0.7, n1.g) * K.sv(0.12, 0.3, y) * (1 - K.sv(0.3, 0.7, y)) * (sin(giro * 7) > 0.35 ? 1 : 0.12), dobra = K.sv(0.45, 0.8, n2.r * 0.7 + n3.b * 0.3) * K.sv(0.1, 0.55, campo);
	float some = K.sv(0.03, 0.08, y) * K.sv(-0.02, 0.2, y + (n3.r - 0.5) * 0.22) * (1 - K.sv(0.86, 1, y)) * (1 - K.sv(0.8, 1, abs(x0) * 2)) * U2.x * macio * K.sv(0.25, 0.25 + min(tam, 3) * 0.45, U5.x);
	Alfa = max(breu * 0.985, veu) * some; return (float3(0.3, 0.024, 0.009) * beira * acende * U3.x + float3(0.013, 0.013, 0.017) * dobra * breu) * some;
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
float3 dia = 1; // só o que é fumaça ou terra; o fogo já é luz
if (tipo < 1.5) dia = Fumo.ler(q, x.a, saturate(x.a + 0.25), L, corSol, corCeu);
else if (tipo > 3.5) { float2 ks = k + float2(U7.x < -0.5 ? -rumoSol.x : rumoSol.x, rumoSol.y); float na = tipo < 4.5 ? K.quadro(t4, t4Sampler, 8, K.modu(U1.x * 64, 64), ks).a : tipo < 6.5 ? K.quadro(t5, t5Sampler, 5, min(U1.x * 25, 24), ks).a : K.quadro(t6, t6Sampler, 8, K.modu(U1.x * 64, 64), ks).a; dia = Fumo.ler(q, x.a, na, L, corSol, corCeu); }
if (tipo < 1.5) // explosão: o fogo incandescente ilumina a própria fumaça volumétrica
{
	float luz = 1 - K.sv(0, 0.74, U1.x); float3 fu = float3(0.026, 0.024, 0.022) + pow(x.b, 1.35) * float3(0.68, 0.62, 0.56) * (0.55 + 0.65 * q.y) * dia + cor * luz * x.b * 0.72; a = x.a;
	c = preta > 0.5 ? (fu * 0.4 + K.brasa(h * 0.72, cor, quente) * 1.05) * a : (fu + K.brasa(min(0.92, h * 1.22), cor, quente) * U3.x * 1.18) * a;
}
else if (tipo < 3.5)
{
	h *= K.sv(idade * 0.62 - 0.12, idade * 0.62 + 0.1, h + 0.02);
	if (preta > 0.5) { float4 z = K.treva(h, cor, quente); c = z.rgb * 1.75; a = z.a; } else { c = K.brasa(min(0.95, h * 1.12), cor, quente) * U3.x * 1.2; a = K.sv(0.04, 0.46, h) * 0.56; }
}
else if (tipo > 5.5) // terra que voa e fumaça grossa: a parte de baixo pega a luz do que arde (miolo * brilho)
{
	float alto = (q.x - 0.5) * sin(U1.y) + (q.y - 0.5) * cos(U1.y), baixo = saturate(0.62 - alto * 1.15), resta = 1 - idade;
	if (tipo < 6.5) a = x.a * (1 - K.sv(0.6, 1, idade));
	else { float n = K.ru(tN, tNSampler, q * 0.4 + U1.y + idade * 0.12).r; a = x.a * x.a * K.sv(idade * 0.7 - 0.1, idade * 0.7 + 0.55, x.a * (0.3 + 0.35 * x.b + 0.75 * n) - dot(q - 0.5, q - 0.5) * 1.1); } // rói pelas beiras e pelos vazios
	c = (cor * (0.28 + x.b * 0.95) * dia + quente * U3.x * baixo * baixo * resta * resta * (0.12 + 0.88 * pow(1 - saturate(x.b), 1.5))) * a;
}
else { a = min(1, x.a * 1.25 * K.sv(idade * 0.75 - 0.2, idade * 0.75 + 0.25, x.a + 0.05)); c = cor * (0.4 + x.b * 0.85) * dia * U3.x * a; }
float tudo = U2.x * perto * chao * beira * macio; Alfa = a * tudo; return c * tudo;
