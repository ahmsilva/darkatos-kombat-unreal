// O ar em chamas em volta do meteoro do Tengai Shinsei, como numa reentrada de verdade: a onda de choque, branca e colada na frente, que se abre para trás; as lâminas de fogo que escorrem pelos lados; o rastro revolto, que afina atrás da pedra e depois se desfaz em farrapos e fumaça; e as lascas que se soltam. É calculado no raio de visão, em raios da pedra; a placa anda na frente da câmera e só diz quais pontos da tela calcular.
// Onde, Raio = os da pedra (cm); rumo = para onde ela anda (x, y, z do Unreal); forca = 0 a 1; longo = o comprimento do rastro, em raios; t = segundos; passos = em quantos pedaços o raio é contado
#define FIOS(q) (E.n3(q) * 0.56 + E.n3((q) * 2.17 + 3.1) * 0.29 + E.n3((q) * 4.6 + 7.7) * 0.15)
Alfa = 0; float3 o = WSSubtractDemote(Olho, WSPromote(Onde)) / max(Raio, 1.0), l = (WSDemote(Lugar) - WSDemote(Olho)); float pl = length(l); float3 d = l / pl, u = -normalize(rumo + float3(1e-5, 0, 0)); float ate = FundoCena > 80000.0 ? 1e9 : pl * FundoCena / max(Fundo, 1.0) / max(Raio, 1.0); // o céu não corta o rastro
float3 c = 0; float resta = 1, largo = 2.3;
// só anda dentro do cilindro que contém o rastro
float ou = dot(o, u), du = dot(d, u); float3 po = o - u * ou, pd = d - u * du; float a = max(dot(pd, pd), 1e-6), b = dot(po, pd), k = dot(po, po) - largo * largo, q = b * b - a * k;
if (forca > 0.001 && q > 0)
{
	q = sqrt(q); float de = max((-b - q) / a, 0), para = min((-b + q) / a, ate), s0 = (-1.45 - ou) / (abs(du) < 1e-4 ? 1e-4 : du), s1 = (longo - ou) / (abs(du) < 1e-4 ? 1e-4 : du); de = max(de, min(s0, s1)); para = min(para, max(s0, s1));
	// a própria pedra tapa o que está atrás dela, mesmo quando é vista por dentro do céu
	float bo = dot(o, d), qo = bo * bo - dot(o, o) + 0.90; if (qo > 0 && -bo - sqrt(qo) > 0) para = min(para, -bo - sqrt(qo));
	int N = (int)passos; float passo = (para - de) / N, grao = frac(52.9829189 * frac(dot(Pixel + 5.588238 * (float)(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715)))); // o grão muda a cada quadro, e a suavização do jogo o apaga
	float3 e1 = normalize(cross(u, abs(u.z) < 0.9 ? float3(0, 0, 1) : float3(1, 0, 0))), e2 = cross(u, e1);
	if (passo > 0) [loop] for (int i = 0; i < N; i++)
	{
		float3 p = o + d * (de + (i + grao) * passo); float s = dot(p, u), R = length(p), x1 = dot(p, e1), x2 = dot(p, e2), cauda = saturate(s / longo), solto = clamp(s + 0.9, 0, 3);
		// o ar revolto: dobra o lugar antes de medir, cada vez mais longe da pedra
		float3 m = float3(x1 * 0.9, x2 * 0.9, s * 0.55 - t * 2.2); float torce = (0.18 + 0.5 * cauda) * solto, y1 = x1 + (E.n3(m + 11) - 0.5) * torce, y2 = x2 + (E.n3(m + 37) - 0.5) * torce, r = sqrt(y1 * y1 + y2 * y2);
		float f = FIOS(float3(y1 * 3.1, y2 * 3.1, s * 0.62 - t * 3.4)), fio = K.sv(0.62, 0.98, 1 - abs(2 * f - 1));
		// a onda de choque: casca fina, que some antes da borda do que se calcula
		float h = max(s + 1.09, 0), rs = sqrt(h * (2.05 - 0.12 * h)), gr = (r - rs) / (0.03 + 0.045 * h), choque = s > -1.09 ? exp(-gr * gr - h * 1.25) * (0.25 + 1.5 * fio) * (1 - K.sv(1.55, 2.2, r)) : 0;
		float capa = exp(-max(R - 1, 0) / 0.07) * (1 - K.sv(-0.95, 0.5, s)) * (0.5 + f);
		// as lâminas que escorrem coladas na pedra, passam dela e se juntam no rastro
		float rl = lerp(1.06, 0.62, K.sv(0.1, 2.6, s)), gl = (r - rl) / (0.10 + 0.14 * clamp(s + 0.5, 0, 2)), lamina = R > 0.98 ? exp(-gl * gl - max(s, 0) * 0.55) * K.sv(-0.9, -0.1, s) * K.sv(0.35, 0.85, fio + 0.35 * (f - 0.5)) : 0;
		// o miolo: sai largo da pedra, afina e depois se abre em farrapos
		float w = lerp(1.08, 0.66, K.sv(-0.2, 2.6, s)) + 0.75 * K.sv(2.2, longo, s), beira = r / w, corpo = R > 0.97 ? (1 - K.sv(0.25, 1.05, beira - (f - 0.5) * 1.5 + 0.35 * cauda)) * K.sv(-0.55, 0.1, s) : 0, quente = corpo * (0.42 + 0.62 * fio) * exp(-cauda * 1.25) * (1.10 - 0.5 * saturate(beira));
		float lasca = r < w * 1.9 && s > 0.1 ? K.sv(0.86, 0.97, E.n3(float3(y1 * 13, y2 * 13, s * 0.9 - t * 7))) * (1 - K.sv(0.9, 1.9, beira)) * exp(-cauda * 2.2) : 0;
		float fuma = (1 - K.sv(0.55, 1.5, beira - (f - 0.5) * 1.4)) * K.sv(0.10, 0.5, cauda) * pow(1 - cauda, 0.7) * 1.5;
		float pesa = passo * forca; c += resta * pesa * (E.calor(quente) * corpo * 2.1 + E.calor(min(choque * 0.8, 0.95)) * 1.3 + E.calor(min(lamina * 0.72, 0.95)) * 1.5 + E.calor(min(capa * 0.95, 1)) * 2 + E.calor(lasca * 0.9) * 1.4 + float3(0.130, 0.042, 0.016) * fuma * exp(-cauda * 3)); resta *= exp(-(fuma * 1.1 + corpo * 0.9) * pesa);
	}
}
#undef FIOS
Alfa = 1 - resta; return min(c, 9.0);
