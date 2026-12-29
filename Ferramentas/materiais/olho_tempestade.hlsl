// pele do Boris: igual à textura e, quando Poder sobe, os olhos da transformação: o direito vermelho com três vírgulas, o esquerdo roxo com anéis e seis. FechaD e FechaE descem as pálpebras (1 = fechado) e Sangue faz as lágrimas de sangue escorrerem.
// Antes é o ponto do modelo em repouso, em centímetros: X para a esquerda dele, Y para a frente, Z para cima. Centro e abertura dos olhos foram medidos em SK_Boris.glb; se o modelo mudar, meça de novo (e também em ADKLutador::Vestir).
float liga = saturate(Poder), frente = step(6.0, Antes.y), fino = max(Fundo * 0.0008, 0.004); // de longe os traços engrossam, para não piscar
float pulsa = 1 + 0.12 * sin(T * 9) + 0.06 * sin(T * 23), clarao = 2.2 * saturate(Poder - 1);
float3 cor = Pele, luz = 0; Aspereza = Orm.g;
#ifdef ROSTO_NOVO
// no rosto novo, o globo do olho (olho_boris.hlsl) e as pálpebras/cílios (boris/13_rosto.py) são peças 3D; aqui ficam só o brilho que vaza para a pele em volta e as lágrimas de sangue
for (int o = 0; o < 2; o++) // 0: direito; 1: esquerdo
{
	bool roxo = o == 1; float2 p = Antes.xz - (roxo ? float2(2.65, 165.36) : float2(-3.58, 165.36)); p.y -= (roxo ? 0.05 : -0.05) * p.x;
	float meia = 1.50, fecha = saturate(roxo ? FechaE : FechaD), vao = 1 - pow(saturate(abs(p.x) / meia), 2.0), cima = 0.49 * vao, baixo = -0.34 * vao;
	float borda = min(cima - p.y, p.y - baixo), cabe = step(abs(p.x), meia) * frente;
	// a pele em volta pega a luz do olho aceso (some quando a pálpebra 3D fecha)
	float volta = exp(-max(0, -borda) * 3.0 - max(0, abs(p.x) - 1.35) * 2.8) * frente * K.sv(0.0, 0.5, liga) * (1 - fecha);
	luz += Pele * (roxo ? float3(0.55, 0.22, 1.1) : float3(0.9, 0.06, 0.05)) * volta * (roxo ? 0.65 : 0.45) * (1 + 0.35 * clarao) * pulsa;
	// o sangue nasce na pálpebra de baixo e escorre: dois fios no olho vermelho, um mais fino no roxo
	for (int j = 0; j < (roxo ? 1 : 2); j++)
	{
		float x0 = roxo ? -0.25 : j ? -0.70 : 0.12, anda = saturate((Sangue - (roxo ? 0.35 : j ? 0.25 : 0)) / 0.65), L = (roxo ? 2.6 : j ? 1.9 : 4.4) * anda, d = -0.34 * (1 - x0 * x0 / (meia * meia)) - p.y;
		float x = p.x - x0 - (0.09 * sin(d * 1.7 + j * 2 + o) + 0.035 * sin(d * 5.3)) * saturate(d), ponta = (d - L + 0.10) / 0.13, gota = exp(-ponta * ponta);
		float larga = (roxo ? 0.055 : j ? 0.05 : 0.085) * (1 + 0.25 * sin(d * 3.7 + j)) * (1 - 0.35 * saturate(d / 4.4)) + 0.045 * gota + 0.10 * exp(-max(d, 0) * 6);
		float fiozinho = (1 - smoothstep(larga - 0.02, larga + 0.012, abs(x))) * step(-0.05, d) * (1 - smoothstep(L - 0.03, L + 0.03, d + 5 * x * x)) * step(0.02, anda) * frente;
		cor = lerp(cor, float3(0.150, 0.003, 0.004) * (0.35 + 0.85 * saturate(1 - abs(x) / larga)), fiozinho * 0.96); luz *= 1 - fiozinho; Aspereza = lerp(Aspereza, 0.12, fiozinho);
	}
	float rente = (1 - smoothstep(0.02, 0.08, abs(p.y - baixo))) * cabe * saturate(Sangue * 4) * K.sv(0.0, 0.25, vao) * (roxo ? 0.55 : 0.9); // e se junta na beirada da pálpebra
	cor = lerp(cor, float3(0.120, 0.003, 0.004), rente); Aspereza = lerp(Aspereza, 0.15, rente);
}
#else
for (int o = 0; o < 2; o++) // 0: direito; 1: esquerdo
{
	bool roxo = o == 1; float2 p = Antes.xz - (roxo ? float2(2.70, 165.30) : float2(-3.86, 165.35)); p.y -= (roxo ? 0.07 : -0.07) * p.x; // o canto de fora é um pouco mais alto
	float meia = roxo ? 1.42 : 1.58, fecha = saturate(roxo ? FechaE : FechaD), vao = 1 - pow(saturate(abs(p.x) / meia), 2.0), cima = (roxo ? 0.43 : 0.45) * vao, baixo = -(roxo ? 0.45 : 0.46) * vao;
	float borda = min(cima - p.y, p.y - baixo), cabe = step(abs(p.x), meia) * frente, dentro = K.sv(-0.015, 0.05, borda) * cabe;
	float gira = fecha * 5 + T * 0.35; // abre girando e depois roda devagar
	float2 q = roxo ? p : p - float2(0.28, 0.0); float r = length(q), traco = 0, iris0 = 1; float3 olho;
	int n = roxo ? 6 : 3; float M = roxo ? 1 : 1.75; // as vírgulas do vermelho são maiores
	for (int k = 0; k < n; k++)
	{
		bool fora = k > 2; float R = !roxo ? 0.27 : fora ? 0.284 : 0.164, a = 1.5708 + 2.0944 * (k % 3) + (fora ? 3.1416 : 0) + (roxo ? gira : -gira * 1.4), s, c; sincos(a, s, c);
		float2 v = float2(dot(q, float2(-s, c)), dot(q, float2(c, s)) - R) / M; // v.x ao longo do anel, v.y para fora
		float cabeca = length(v) - 0.044, u = saturate(v.x / 0.105); // a cauda sai de lado, afina e curva para fora
		float cauda = max(abs(v.y - 0.018 - 0.05 * u * u) - 0.026 * (1 - u), max(-v.x, v.x - 0.105));
		traco = max(traco, 1 - smoothstep(0, fino, min(cabeca, cauda) * M));
	}
	if (roxo)
	{
		float raios[6] = { 0.164, 0.284, 0.457, 0.62, 0.79, 0.97 };
		traco = max(traco, 1 - smoothstep(0.050, 0.050 + fino, r)); // a pupila
		for (int i = 0; i < 6; i++) traco = max(traco, (1 - smoothstep(0.007, 0.007 + fino, abs(r - raios[i]))) * (i < 2 ? 0.95 : 0.7));
		olho = lerp(float3(0.47, 0.35, 0.63), float3(0.29, 0.19, 0.47), 1 - K.sv(0.15, 0.18, r)); // o miolo é mais escuro
		olho = lerp(olho, float3(0.012, 0.006, 0.02), traco);
	}
	else
	{
		float iris = 1 - smoothstep(0.50, 0.50 + fino * 2, r), claro = K.sv(0.16, -0.34, q.y + 0.10 * sin(q.x * 7));
		iris0 = iris; float veia = K.sv(0.93, 1.0, abs(sin(p.y * 9 + 2.4 * sin(p.x * 3.1) + p.x * 2))) * K.sv(0.55, 1.35, abs(p.x)); // vasos nos cantos
		float3 branco = lerp(float3(0.40, 0.37, 0.38), float3(0.34, 0.03, 0.03), saturate(veia * 0.55 + 0.45 * K.sv(0.22, 0.0, p.y - baixo) * saturate(Sangue * 3)));
		float3 rubro = lerp(float3(0.055, 0.004, 0.010), float3(0.72, 0.016, 0.022), claro);
		traco = max(traco, 1 - smoothstep(0.105, 0.105 + fino, r)); traco = max(traco, (1 - smoothstep(0.008, 0.008 + fino, abs(r - 0.27))) * 0.9); traco = max(traco, smoothstep(0.445, 0.445 + fino * 2, r));
		olho = lerp(branco, lerp(rubro, float3(0.006, 0.002, 0.003), traco), iris);
		olho = lerp(olho, float3(0.95, 0.95, 0.95), 1 - smoothstep(0.045, 0.045 + fino * 2, length(q - float2(-0.19, 0.19)))); // o reflexo
	}
	olho *= 0.45 + 0.55 * K.sv(0, 0.16, min(borda, lerp(cima, baixo, fecha) - p.y)); // sombra das pálpebras
	float mostra = dentro * K.sv(0.0, 0.5, liga);
	cor = lerp(cor, olho, mostra); luz += olho * mostra * (1 - fecha) * (roxo ? 0.5 + clarao : (0.30 + clarao) * iris0) * pulsa; Aspereza = lerp(Aspereza, 0.18, mostra);
	// a pálpebra de cima desce até encostar na de baixo
	float desce = lerp(cima, baixo, fecha), tampa = K.sv(-0.012, 0.012, p.y - desce) * max(dentro * liga, K.sv(-0.10, 0.14, borda) * cabe) * saturate(fecha * 12), alto = saturate((p.y - baixo) / max(cima - baixo, 0.01));
	float3 palpebra = float3(0.300, 0.172, 0.118) * (0.50 + 0.50 * sin(saturate(0.12 + alto * 0.95) * 2.75)) * (1 - 0.30 * pow(abs(p.x) / meia, 2.0)); // redonda: escurece embaixo, na dobra e nos cantos
	cor = lerp(cor, palpebra, tampa); luz *= 1 - tampa; Aspereza = lerp(Aspereza, 0.5, tampa);
	float cilio = pow(abs(sin(p.x * 23 + 2.1 * sin(p.x * 4.3) + (p.y - desce) * 5)), 3.0), abaixo = desce - p.y; // cílios: riscos finos que somem para baixo
	cor = lerp(cor, float3(0.012, 0.007, 0.006), max(1 - smoothstep(0.012, 0.055, abs(abaixo)), step(0, abaixo) * cilio * 0.75 * (1 - smoothstep(0.03, 0.17, abaixo))) * cabe * saturate(fecha * 6) * K.sv(0.0, 0.10, vao));
	// a pele em volta pega a luz do olho
	float volta = exp(-max(0, -borda) * 3.2 - max(0, abs(p.x) - 1.3) * 3) * frente * (1 - dentro) * liga * (1 - fecha);
	luz += Pele * (roxo ? float3(0.55, 0.22, 1.1) : float3(0.9, 0.06, 0.05)) * volta * (roxo ? 0.7 : 0.45) * pulsa;
	// o sangue nasce na pálpebra de baixo e escorre: dois fios no olho vermelho, um mais fino no roxo
	for (int j = 0; j < (roxo ? 1 : 2); j++)
	{
		float x0 = roxo ? -0.25 : j ? -0.70 : 0.12, anda = saturate((Sangue - (roxo ? 0.35 : j ? 0.25 : 0)) / 0.65), L = (roxo ? 2.6 : j ? 1.9 : 4.4) * anda, d = -(roxo ? 0.45 : 0.46) * (1 - x0 * x0 / (meia * meia)) - p.y; // d: quanto já desceu
		float x = p.x - x0 - (0.09 * sin(d * 1.7 + j * 2 + o) + 0.035 * sin(d * 5.3)) * saturate(d), ponta = (d - L + 0.10) / 0.13, gota = exp(-ponta * ponta);
		float larga = (roxo ? 0.055 : j ? 0.05 : 0.085) * (1 + 0.25 * sin(d * 3.7 + j)) * (1 - 0.35 * saturate(d / 4.4)) + 0.045 * gota + 0.10 * exp(-max(d, 0) * 6);
		float fiozinho = (1 - smoothstep(larga - 0.02, larga + 0.012, abs(x))) * step(-0.05, d) * (1 - smoothstep(L - 0.03, L + 0.03, d + 5 * x * x)) * step(0.02, anda) * frente;
		cor = lerp(cor, float3(0.150, 0.003, 0.004) * (0.35 + 0.85 * saturate(1 - abs(x) / larga)), fiozinho * 0.96); luz *= 1 - fiozinho; Aspereza = lerp(Aspereza, 0.12, fiozinho);
	}
	float rente = (1 - smoothstep(0.02, 0.07, abs(p.y - baixo))) * cabe * saturate(Sangue * 4) * K.sv(0.0, 0.25, vao) * (roxo ? 0.55 : 0.9); // e se junta na beirada
	cor = lerp(cor, float3(0.120, 0.003, 0.004), rente); Aspereza = lerp(Aspereza, 0.15, rente);
}
#endif
cor = DanoCorpo.Aplicar(cor, Antes, Dano, Queimado, Corte, 0.0, Aspereza);
cor = RostoReal.Aplicar(cor, Antes, Boca, Raiva, Dor, Aspereza, luz);
Brilho = luz;
return cor;
