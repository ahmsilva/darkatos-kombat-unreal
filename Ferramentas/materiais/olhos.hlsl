// Os olhos nos closes: córnea que brilha e faz volume, íris um pouco para dentro (ela anda quando a câmera anda) e a sombra da pálpebra. De longe continua a foto do modelo.
// OlhoD e OlhoE = o direito e o esquerdo: centro da íris (x, z) e os dois cantos (x); OlhoV = altura das pálpebras; OlhoI = raio da íris e se o olho é desenhado aqui (1) ou é o da imagem (0). Tudo em cm no modelo em repouso; os números ficam em OLHOS, em Ferramentas/importar.py
float molhado = 0, sombraOlho = 1; float2 nOlho = 0;
float3 Px = ddx(Parameters.WorldPosition_CamRelative), Py = ddy(Parameters.WorldPosition_CamRelative), Nv = Parameters.TangentToWorld[2];
float2 Ax = ddx(Antes.xz), Ay = ddy(Antes.xz), Ux = ddx(UV), Uy = ddy(UV);
if (OlhoI.x > 0 && Fundo < 420 && Antes.y > 0 && Antes.z > OlhoV.y - 1.5 && Antes.z < OlhoV.x + 1.5)
{
	bool esq = Antes.x > (OlhoD.x + OlhoE.x) * 0.5;
	float4 o = esq ? OlhoE : OlhoD; float2 v = esq ? OlhoV.zw : OlhoV.xy, ponto = Antes.xz;
	float t = (ponto.x - o.z) / (o.w - o.z) * 2 - 1, arco = pow(saturate(1 - t * t), 0.75), meio = lerp(v.y, v.x, 0.42), cima = lerp(meio, v.x, arco), baixo = lerp(meio, v.y, arco);
	float passo = length(Ax) + length(Ay), junto = 1 - K.sv(180, 420, Fundo), dentro = min(cima - ponto.y, ponto.y - baixo);
	float igual = 1 - K.sv(0.06, 0.18, length(Cor - Crua)); // com a pálpebra fechada, ou com o olho aceso de um poder, quem manda é a conta do lutador
	float m = K.sv(0, 0.06 + passo, dentro) * igual * junto * step(abs(t), 1);
	// o que é "para o lado" na tela vira "para o lado" no rosto parado, com a cabeça virada para onde for
	float3 R1 = cross(Py, Nv), R2 = cross(Nv, Px); float gira = dot(Px, R1); gira = (gira < 0 ? -1 : 1) * max(abs(gira), 1e-9);
	float3 V = Parameters.CameraVector, Ls = View.DirectionalLightDirection.xyz;
	float2 ab = float2(dot(V, R1), dot(V, R2)) / gira * 0.20 / (1.33 * max(dot(V, Nv), 0.4)); // a íris está 2 mm atrás da córnea, e a água entorta a luz
	float2 lado = Ax * ab.x + Ay * ab.y; lado *= min(1, 0.16 / max(length(lado), 1e-4));
	float2 luz = Ax * dot(Ls, R1) / gira + Ay * dot(Ls, R2) / gira;
	float2 naPele = (ponto - o.xy) / OlhoI.x, d = (ponto - lado - o.xy) / OlhoI.x; float rs = length(naPele), r = length(d);
	float iris = 1 - K.sv(0.93 - passo, 1.05 + passo, rs);
	sombraOlho = lerp(0.22, 1, K.sv(0, 0.42, cima - ponto.y)) * lerp(0.75, 1, K.sv(0, 0.12, ponto.y - baixo));
	if (OlhoI.y > 0.5)
	{
		float2 rumo = d / max(r, 1e-3); float fibra = K.rn(rumo * 11 + r * 1.5 + 20) * 0.6 + K.rn(rumo * 27 + r * 2.0 + 60) * 0.4;
		float3 branco = float3(0.37, 0.325, 0.305) * (1 - 0.45 * K.sv(0.4, 1, abs(t)));
		float veia = pow(saturate(1 - abs(K.rn(float2(ponto.x * 5, ponto.y * 9) + 40) * 2 - 1)), 8) * 0.4 * K.sv(0.3, 0.9, abs(t)); branco *= lerp(1, float3(1, 0.55, 0.50), veia);
		float3 cor = IrisCor * (0.45 + 1.25 * fibra) * (1 + 0.7 * exp(-pow(abs(r - 0.48) / 0.14, 2)));
		cor *= 1 + 1.2 * saturate(dot(d, -luz)); // a luz entra pela córnea e acende o lado oposto da íris
		cor = lerp(0.004, cor * (1 - 0.85 * K.sv(0.76, 1, r)), K.sv(0.30, 0.37, r));
		Cor = lerp(Cor, lerp(branco, cor, iris) * sombraOlho, m);
		Cor *= 1 - 0.6 * junto * igual * step(cima, ponto.y) * (1 - K.sv(0, 0.10, ponto.y - cima)) * K.sv(1, 0.85, abs(t)); // a raiz dos cílios
	}
	else Cor = max(Cor + (tC.SampleGrad(tCSampler, UV - (Ux * ab.x + Uy * ab.y) * min(1, 0.16 / max(length(Ax * ab.x + Ay * ab.y), 1e-4)), Ux, Uy).rgb - Crua) * iris * m, 0);
	float2 sobe = -float2(0.20 * (ponto.x - (o.z + o.w) * 0.5), 0.30 * (ponto.y - meio)) - naPele * 0.42 * (1 - K.sv(0.85, 1.2, rs)); // o globo e, por cima, a córnea
	float3 n = TransformWorldVectorToTangent(Parameters.TangentToWorld, Nv - (dot(sobe, Ax) * R1 + dot(sobe, Ay) * R2) / gira);
	nOlho = clamp(n.xy / max(n.z, 0.3), -1.2, 1.2); molhado = m;
}
