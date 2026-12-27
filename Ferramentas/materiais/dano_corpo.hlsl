// Textura real de trajes (malha hexagonal técnica / tecido trançado) + desgaste progressivo de batalha (arranhões, hematomas, rasgos nas pernas/sapatos, queimaduras e cortes de espada). DXC SM6 safe.
struct FDKDano
{
	float3 Aplicar(float3 cor, float3 antes, float dano, float queimado, float corte, float trajeTipo, inout float aspereza)
	{
		FDK K;

		// 1. Textura real nos trajes (fora da cabeça e preservando áreas de pele exposta)
		float ehPeleCor = saturate((cor.r - cor.b) * 3.2) * K.sv(0.14, 0.30, cor.r) * K.sv(0.06, 0.22, cor.g) * (1.0 - K.sv(0.45, 0.72, cor.r - cor.g));
		float zonaTraje = (1.0 - K.sv(144.0, 146.5, antes.z)) * (1.0 - ehPeleCor * 0.85);
		if (zonaTraje > 0.01)
		{
			if (trajeTipo > 0.5)
			{
				// Micro-malha hexagonal técnica (Superman / Dedos / Soberano — estilo Man of Steel / Jump Force)
				float2 pHex = float2(antes.x + antes.y * 0.65, antes.z) * 1.45;
				float2 sH = float2(1.0, 1.7320508);
				float2 hA = fmod(abs(pHex), sH) - 0.5 * sH;
				float2 hB = fmod(abs(pHex + 0.5 * sH), sH) - 0.5 * sH;
				float2 gH = dot(hA, hA) < dot(hB, hB) ? hA : hB;
				float dHex = max(abs(gH.x), dot(abs(gH), normalize(sH)));
				float bordaHex = K.sv(0.36, 0.48, dHex);
				cor *= lerp(1.0, 1.05 - 0.14 * bordaHex, zonaTraje);
				aspereza = lerp(aspereza, lerp(0.44, 0.54, bordaHex), zonaTraje);
			}
			else
			{
				// Micro-trama de tecido trançado (algodão/linho/pano — Boris, Marcão, Raff)
				float2 pTec = float2(antes.x + antes.y * 0.72, antes.z);
				float urdume = 0.5 + 0.5 * sin(pTec.x * 16.5 + sin(pTec.y * 2.2) * 0.6);
				float tramaF = 0.5 + 0.5 * sin(pTec.y * 16.5 + sin(pTec.x * 2.2) * 0.6);
				float tecido = urdume * 0.5 + tramaF * 0.5;
				float fibra = K.rn(pTec * 2.8) * 0.6 + K.rn(pTec * 7.5 + 3.1) * 0.4;
				cor *= lerp(1.0, 0.90 + 0.16 * tecido + 0.06 * (fibra - 0.5), zonaTraje);
				aspereza = lerp(aspereza, lerp(0.72, 0.86, saturate(1.0 - tecido * 0.6 + fibra * 0.2)), zonaTraje);
			}
		}

		// 2. Degradação progressiva ligada às 3 vidas (Verde ~0, Amarela médio, Vermelha exagerado! Preservando os olhos 100%)
		float dRaw = saturate(dano);
		float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.06 : dRaw < 0.71 ? lerp(0.28, 0.58, (dRaw - 0.39) / 0.32) : lerp(0.74, 1.00, (dRaw - 0.71) / 0.29);
		float q = saturate(queimado) * K.sv(0.20, 0.45, dRaw), c = saturate(corte) * K.sv(0.18, 0.42, dRaw);
		if (d <= 0.005 && q <= 0.005 && c <= 0.005) return cor;

		float foraOlhos = 1.0 - (K.sv(156.5, 157.5, antes.z) * (1.0 - K.sv(161.2, 162.4, antes.z)) * K.sv(4.5, 5.8, antes.y) * K.sv(1.0, 1.6, abs(antes.x)) * (1.0 - K.sv(5.0, 5.8, abs(antes.x))));
		float2 uvD = float2(antes.x * 0.22 + antes.y * 0.18, antes.z * 0.16);
		float n1 = K.rn(uvD * 1.4 + 2.3), n2 = K.rn(uvD * 3.8 + 7.1), n3 = K.rn(uvD * 9.2 + 11.4);

		if (d > 0.005)
		{
			// Progressão nas 3 vidas: Verde (d < 0.12 = quase nada), Amarela (d ~ 0.30..0.58 = estrago médio), Vermelha (d > 0.68 = estrago exagerado!)
			float amarela = K.sv(0.14, 0.48, d);
			float vermelha = K.sv(0.60, 0.88, d);

			// Poeira / sujeira de combate (leve na amarela, pesada na vermelha)
			float poeira = K.sv(0.66 - d * 0.42, 0.88 - d * 0.30, n1 * 0.6 + n2 * 0.4) * (d * 0.48 + vermelha * 0.28) * foraOlhos;
			cor = lerp(cor, float3(0.10, 0.080, 0.062), saturate(poeira));
			aspereza = lerp(aspereza, 0.94, saturate(poeira) * 0.85);

			// Arranhões nítidos no corpo e rosto
			float s1 = abs(sin((antes.x * 0.85 + antes.z * 0.55) * 2.2 + n2 * 4.5));
			float s2 = abs(sin((antes.x * 0.75 - antes.z * 0.65) * 2.8 + n1 * 3.9));
			float arranhao = (1.0 - K.sv(0.02, 0.12 + vermelha * 0.05, min(s1, s2))) * K.sv(0.58 - d * 0.34, 0.76 - d * 0.26, n2) * amarela * foraOlhos;
			cor = lerp(cor, lerp(float3(0.18, 0.022, 0.018), float3(0.24, 0.19, 0.15), zonaTraje), arranhao * (0.65 + 0.25 * vermelha));

			// Hematomas roxos/avermelhados
			float hema = K.sv(0.70 - d * 0.32, 0.86 - d * 0.24, n1 * 0.55 + n3 * 0.45) * (amarela * 0.55 + vermelha * 0.45) * foraOlhos;
			cor = lerp(cor, float3(0.15, 0.028, 0.060), hema * (0.42 + 0.35 * ehPeleCor));

			// Calça e sapatos: estrago médio na amarela, BEM rasgados/estragados na vermelha (Z = 2..72 cm, nunca deixa nu)
			float zonaSapato = K.sv(1.5, 5.0, antes.z) * (1.0 - K.sv(20.0, 26.0, antes.z));
			float zonaCalca = K.sv(20.0, 28.0, antes.z) * (1.0 - K.sv(64.0, 74.0, antes.z));
			float nRasgo = K.rn(float2(antes.x * 0.42 + antes.y * 0.35, antes.z * 0.26) + 4.7) * 0.65 + K.rn(float2(antes.x * 1.4, antes.z * 1.1) + 9.3) * 0.35;
			float limPerna = lerp(0.76, 0.40, saturate(amarela * 0.45 + vermelha * 0.65));
			float rasgoPerna = K.sv(limPerna, limPerna + 0.08, nRasgo) * saturate(zonaCalca + zonaSapato * 1.15) * saturate(amarela * 0.55 + vermelha * 0.65);
			float desfiadoPerna = K.sv(limPerna - 0.09, limPerna + 0.01, nRasgo) * (1.0 - rasgoPerna) * saturate(zonaCalca + zonaSapato) * saturate(amarela * 0.55 + vermelha * 0.65);
			float3 peleMachucada = float3(0.32, 0.19, 0.14) * (0.72 + 0.35 * n3);
			float3 sapatoRasgado = float3(0.08, 0.06, 0.05) * (0.7 + 0.4 * n3);
			cor = lerp(cor, lerp(peleMachucada, sapatoRasgado, zonaSapato), rasgoPerna * (0.75 + 0.20 * vermelha));
			cor = lerp(cor, cor * 0.48 + float3(0.12, 0.10, 0.08), desfiadoPerna * 0.85);
			aspereza = lerp(aspereza, 0.95, saturate(rasgoPerna + desfiadoPerna));

			// VIDA VERMELHA: parte de cima da roupa (peito/ombros/mangas, Z = 96..142 cm) rasgada e desfiada dramaticamente!
			if (vermelha > 0.01)
			{
				float zonaTopo = K.sv(96.0, 104.0, antes.z) * (1.0 - K.sv(138.0, 144.0, antes.z)) * zonaTraje;
				float nTopo = K.rn(float2(antes.x * 0.36 + antes.y * 0.30, antes.z * 0.24) + 12.1) * 0.62 + K.rn(float2(antes.x * 1.25, antes.z * 0.95) + 2.8) * 0.38;
				float limTopo = lerp(0.74, 0.44, vermelha);
				float rasgoTopo = K.sv(limTopo, limTopo + 0.07, nTopo) * zonaTopo * vermelha;
				float desfiadoTopo = K.sv(limTopo - 0.10, limTopo + 0.01, nTopo) * (1.0 - rasgoTopo) * zonaTopo * vermelha;
				cor = lerp(cor, peleMachucada * (0.85 - 0.22 * hema), rasgoTopo * 0.92);
				cor = lerp(cor, cor * 0.42 + float3(0.13, 0.11, 0.09), desfiadoTopo * 0.88);
				aspereza = lerp(aspereza, 0.94, saturate(rasgoTopo * 0.7 + desfiadoTopo));
			}
		}

		// Manchas queimadas / chamuscadas com borda marrom
		if (q > 0.005)
		{
			float nQ = K.rn(uvD * 1.9 + 5.2) * 0.65 + K.rn(uvD * 5.1 + 13.7) * 0.35;
			float bordaQ = K.sv(0.55 - q * 0.34, 0.71 - q * 0.30, nQ) * q * foraOlhos;
			float centroQ = K.sv(0.67 - q * 0.34, 0.81 - q * 0.30, nQ) * q * foraOlhos;
			cor = lerp(cor, float3(0.085, 0.042, 0.018), bordaQ * 0.72);
			cor = lerp(cor, float3(0.012, 0.010, 0.009), centroQ * 0.88);
			aspereza = lerp(aspereza, 0.96, saturate(bordaQ * 0.6 + centroQ));
		}

		// Cortes finos de sangue (contra a espada do Boris)
		if (c > 0.005)
		{
			float wS = (n2 - 0.5) * 1.8;
			float c1 = abs((antes.z - 122.0) - (antes.x - 1.0) * 0.68 + wS);
			float c2 = abs((antes.z - 94.0) + (antes.x + 2.0) * 0.52 - wS);
			float c3 = abs((antes.z - 154.5) - (antes.x - 3.2) * 0.45 + wS * 0.35);
			float m1 = (1.0 - K.sv(10.0, 17.0, abs(antes.x))) * K.sv(0.08, 0.35, c);
			float m2 = (1.0 - K.sv(9.0, 16.0, abs(antes.x))) * K.sv(0.32, 0.65, c);
			float m3 = (1.0 - K.sv(3.2, 5.4, abs(antes.x - 2.6))) * K.sv(5.2, 6.5, antes.y) * K.sv(0.55, 0.92, c);
			float corteLinha = max(max((1.0 - K.sv(0.22, 0.68, c1)) * m1, (1.0 - K.sv(0.22, 0.65, c2)) * m2), (1.0 - K.sv(0.14, 0.42, c3)) * m3) * foraOlhos;
			cor = lerp(cor, float3(0.24, 0.006, 0.008), corteLinha * 0.92);
			aspereza = lerp(aspereza, 0.14, corteLinha * 0.85);
		}

		return cor;
	}
};
FDKDano DanoCorpo;
