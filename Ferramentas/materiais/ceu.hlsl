// céu físico: o azul, o horizonte e a cor do sol saem da altura do sol (RumoSol, de DKArena), pela luz que o ar, a poeira e o ozônio espalham. As nuvens são as do HDRI original (Ferramentas/arena/ceu.py), acesas pelo sol daqui. Tempestade, Raio e Brasa por cima. A conta do ar está em atmosfera.hlsl; a das nuvens com volume que o Dedos fura, em nuvens.hlsl
float3 v = normalize(WSDemote(Lugar) - WSDemote(Olho)).xzy /* a partir da câmera, e não do meio da bola: nas tomadas de longe o disco saía do lugar da luz do sol, e os raios viravam um facho só */, solDir = normalize(RumoSol.xzy); float y = max(v.y, 0); float2 p = v.xz / (y + 0.12) * 1.1;
float mu = dot(v, solDir), frente = saturate(mu); float3 corSol = Ar.passa(0, solDir.y); corSol /= max(corSol.r, 1e-3);
float3 c = Ar.ceu(y, solDir.y, mu) * 13; float baixa = 1 - K.sv(-0.01, 0.17, v.y), lum = dot(c, float3(0.2126, 0.7152, 0.0722));
c = c * (1 - baixa * 0.55) + lum * (float3(1.03, 1.0, 0.97) + float3(0.10, 0, -0.12) * frente * frente * frente) * baixa * 0.55; // a umidade do mar clareia o horizonte
lum = dot(c, float3(0.2126, 0.7152, 0.0722)); c /= 1 + 0.42 * lum * sqrt(lum);
// as nuvens: luz (1 = meio-tom), quanto tampam e o véu fino em volta
float u = frac(0.5950 + (atan2(v.z, v.x) - atan2(solDir.z, solDir.x)) / 6.28318), el = asin(clamp(v.y, -0.02, 1)) / 3.14159;
float3 nuvem = tC.SampleLevel(tCSampler, float2(u, (0.5 - el) * 2048.0 / 1060.0), 0).rgb; float some = 1 - exp(-y * 13), fina = 1 - K.sv(0.3, 0.98, nuvem.g), ilum = saturate(K.sv(0.55, 1.5, nuvem.r) + 0.14 * fina); // fina: a beira, que deixa a luz passar e nunca é mais escura que o miolo
float3 corNuvem = float3(0.80, 0.92, 1.10) * 0.31 * (0.95 + 0.45 * ilum) + corSol * float3(1, 0.97, 0.92) * (0.98 * pow(ilum, 1.1) * (0.68 + 0.32 * frente * frente) + 0.07 + 0.75 * pow(frente, 14.0) * (0.25 + 0.75 * fina)); // sombra azulada, topo dourado, e a beira que acende contra o sol
c += (corSol * 0.07 + 0.03) * nuvem.b * (1 - nuvem.g) * some * (0.5 + 0.9 * pow(frente, 4.0));
c = lerp(c, corNuvem, saturate(nuvem.g) * some);
c += corSol * (pow(frente, 380.0) * 2.6 + pow(frente, 48.0) * 0.22) * (1 - 0.6 * nuvem.g) * (1 - 0.5 * saturate(Brasa)); // o clarão em volta do sol
if (View.RenderingReflectionCaptureMask < 0.5) c += corSol * 34.0 * (1 - 0.7 * saturate(Brasa)) * smoothstep(0.99980, 0.99992, mu); // o disco do sol; a luz do céu não o conta, porque o sol já é uma luz à parte
if (Noite > 0) // o céu de Belo Horizonte de noite: as nuvens pegam o amarelo da cidade por baixo. Quem mede a luz recebe um céu mais claro do que se vê, para os lutadores não sumirem
{
	// o clarão da cidade no horizonte, mais forte para o lado do centro; a lua cheia onde a luz dela nasce; e, no alto, as estrelas e um resto de Via Láctea
	float2 volta = v.xz / max(length(v.xz), 1e-4); // o rumo num círculo, e não em ângulo: o fim da volta cai em cima do começo. Com o ângulo, o ruído pulava onde ela fecha e riscava o céu de alto a baixo
	float limpo = 1 - saturate(nuvem.g * 1.6), alto = K.sv(0.12, 0.5, y), lado = K.rn(volta * 1.751 + 31) * 0.6 + K.rn(volta * 4.615 + 73) * 0.4; float3 e = lerp(float3(0.115, 0.066, 0.050) * (0.72 + 0.6 * lado), float3(0.0045, 0.0065, 0.020), pow(saturate(y), 0.40)), estrela = 0;
	for (int i = 0; i < 2; i++)
	{
		float N = i ? 310 : 150; float3 g = floor(v * N), f = frac(v * N) - 0.5; float s = K.hh(g.xy + g.z * 7.3), s2 = frac(s * 9973), s3 = frac(s * 331.7); if (s < (i ? 0.986 : 0.9935)) continue; f -= (float3(s2, s3, frac(s * 77.1)) - 0.5) * 0.6; // cada uma num canto da casa, para não formar grade
		float forca = 0.03 + 0.9 * pow(s2, 7) * (i ? 0.35 : 1); estrela += (1 - K.sv(0.04, 0.17 + 0.10 * s2, length(f))) * forca * lerp(float3(0.62, 0.78, 1.25), float3(1.25, 0.92, 0.62), s3) * (0.82 + 0.18 * sin(T * (2 + 5 * s3) + s * 900)); // poucas fortes, muitas fracas, azuis e alaranjadas, e cintilam
	}
	float faixa = dot(v, normalize(float3(0.52, 0.50, -0.69))); float3 vl = v * 5; float po = K.rn(vl.xy * 1.3 + vl.z) * 0.55 + K.rn(vl.yz * 3.1 + 5) * 0.30 + K.rn(vl.zx * 7.3 + 9) * 0.15; e += (estrela + float3(0.017, 0.017, 0.024) * exp(-faixa * faixa * 26) * K.sv(0.30, 0.75, po)) * alto * limpo;
	float ang = acos(clamp(mu, -1, 1)), lua = 1 - smoothstep(0.0208, 0.0222, ang); float2 pl = float2(dot(v, normalize(cross(solDir, float3(0, 1, 0)))), v.y - solDir.y) * 46; float mares = K.sv(0.38, 0.66, K.rn(pl * 1.5 + 2.3) * 0.65 + K.rn(pl * 4.1 + 7) * 0.35), crat = K.rn(pl * 9);
	e += float3(0.78, 0.86, 1) * (exp(-ang * 26) * 0.30 + exp(-ang * 7) * 0.055) * (0.45 + 0.55 * limpo); // o halo dela na umidade
	e = lerp(e, float3(1, 0.97, 0.90) * (3.4 - 1.7 * mares + 0.5 * crat) * sqrt(saturate(1 - ang * ang * 1700)), lua * (1 - 0.85 * saturate(nuvem.g * 1.2)));
	e = lerp(e, lerp(float3(0.088, 0.052, 0.048), float3(0.030, 0.026, 0.040), K.sv(0.05, 0.8, y)) * (0.55 + 0.6 * ilum) + float3(0.70, 0.82, 1) * (0.030 * ilum + 0.45 * exp(-ang * 9) * (0.35 + 0.65 * nuvem.b)), saturate(nuvem.g) * some * 0.85); // por cima, o prateado da lua
	c = lerp(c, View.RenderingReflectionCaptureMask < 0.5 ? e : lerp(float3(0.50, 0.40, 0.34), float3(0.24, 0.27, 0.42), K.sv(0, 0.7, y)), Noite);
}
if (Luto > 0 && View.RenderingReflectionCaptureMask < 0.5) // o dia fechado da cena Sem Escolha: um teto de nuvem cinza-azulada, macio, mais claro no horizonte; não há sol, só uma parte onde a nuvem é mais fina
{
	float2 q = v.xz / (y + 0.30) * 0.9 + T * 0.006; float w = K.rn(q) * 0.55 + K.rn(q * 2.1 + 7) * 0.30 + K.rn(q * 4.3 + 3) * 0.15; float3 teto = lerp(float3(0.235, 0.265, 0.300), float3(0.095, 0.115, 0.145), K.sv(0, 0.65, y)) * (0.74 + 0.52 * K.sv(0.2, 0.8, w));
	teto += float3(0.20, 0.205, 0.20) * pow(frente, 6.0) * K.sv(0.25, 0.75, w); c = lerp(c, teto * lerp(1, 0.30, Noite), Luto);
}
if (Tempestade > 0 && View.RenderingReflectionCaptureMask < 0.5) // a luz que o céu manda continua a de dia, só mais fraca, como no original
{
	float g = 1.6 / (length(v.xz) / (y + 0.15) + 0.35) + T * 0.35; float2 e = float2(cos(g) * p.x + sin(g) * p.y, -sin(g) * p.x + cos(g) * p.y) * 1.3;
	float w = K.rn(e + T * 0.2) * 0.55 + K.rn(e * 2.3 - T * 0.3) * 0.3, fino = K.rn(e * 5) * 0.55 + K.rn(e * 11 + T * 0.25) * 0.3 + K.rn(e * 23) * 0.15; w += fino * 0.15;
	float3 z = lerp(float3(0.02, 0.012, 0.05), float3(0.17, 0.09, 0.34), K.sv(0.35, 0.75, w)); z += float3(0.55, 0.3, 1) * K.sv(0.93, 1, y) * 0.7 * step(0.45, w); z = lerp(z, float3(0.32, 0.14, 0.55), (1 - K.sv(0, 0.12, y)) * 0.6); z *= 0.82 + 0.36 * fino;
	if (Raio > 0) // o clarão nasce dentro da nuvem, em volta de onde o raio saiu: o miolo fino estoura e o grosso fica recortado na frente
	{
		float perto = saturate(dot(v, normalize(OndeRaio.xyz - WSDemote(Olho)).xzy)), grosso = K.sv(0.3, 0.72, w * 0.6 + fino * 0.4);
		z += (float3(0.42, 0.3, 1) * pow(perto, 5) * lerp(1.1, 0.25, grosso) + float3(0.85, 0.8, 1) * pow(perto, 42) * lerp(2.6, 0.7, grosso) + float3(0.05, 0.035, 0.12)) * Raio * K.sv(-0.02, 0.1, v.y);
	}
	c = lerp(c, z, Tempestade);
}
if (Nuvens > 0 && y > 0.05 && View.RenderingReflectionCaptureMask < 0.5) // o banco de nuvens de verdade em cima da arena: o que o Dedos fura quando salta para o espaço e, com Tempestade, o temporal do Boris, mais fechado, roxo e escuro. Furo = onde ele abre (x, z) e o raio do buraco, em km; Passos: quantos pontos de cada olhar
{
	float3 luzN = lerp(corSol * 1.15, float3(0.70, 0.82, 1) * 0.11, Noite), altoN = lerp(float3(0.80, 0.92, 1.10) * 0.40, float3(0.026, 0.028, 0.042), Noite), baixoN = lerp(float3(0.80, 0.90, 1.04) * 0.25, float3(0.100, 0.058, 0.044), Noite); // de noite: a lua por cima e a cidade por baixo
	float escuro = lerp(1, 0.62, Noite), fecha = saturate(Tempestade * 1.7); luzN = lerp(luzN, float3(0.200, 0.170, 0.310) * escuro, fecha); altoN = lerp(altoN, float3(0.080, 0.064, 0.135) * escuro, fecha); baixoN = lerp(baixoN, float3(0.030, 0.025, 0.050) * escuro + float3(0.022, 0.011, 0.006) * Noite, fecha); // fecha: na luta a Tempestade é metade, e as nuvens já estão quase negras
	if (Raio > 0) { float junto = saturate(dot(v, normalize(OndeRaio.xyz - WSDemote(Olho)).xzy)); altoN += Raio * (float3(0.42, 0.30, 1) * pow(junto, 5) * 0.8 + float3(0.85, 0.80, 1) * pow(junto, 30) * 2.4 + float3(0.05, 0.035, 0.12)); baixoN += Raio * (float3(0.42, 0.30, 1) * pow(junto, 5) * 0.25 + float3(0.85, 0.80, 1) * pow(junto, 30) * 0.8 + float3(0.03, 0.02, 0.07)); } // o raio acende o miolo da nuvem, e a base fica recortada na frente
	float grao = frac(52.9829189 * frac(dot(floor(Pixel) + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715)))), restaN = 1, longeN = 0;
	float3 n = Nv.marcha(float3(0, 0, 0), v, solDir, float4(Furo.xyz, 1 - Nuvens - 0.16 * Tempestade), luzN, altoN, baixoN, T * 0.012, (int)Passos, grao, restaN, longeN);
	float veu = K.sv(0.05, 0.22, y) * (1 - Luto); c = lerp(c, c * restaN + n, veu); // perto do horizonte ficam só as da foto
}
if (Brasa > 0 && View.RenderingReflectionCaptureMask < 0.5) // o chão aberto tinge o céu de baixo para cima; a cor da luz do céu quem muda é DKArena
	c = lerp(c, (CorBrasa + 0.07) * (0.16 + 0.95 * dot(c, float3(0.3, 0.5, 0.2))), Brasa * lerp(0.85, 0.5, K.sv(0, 0.6, v.y)));
return c;
