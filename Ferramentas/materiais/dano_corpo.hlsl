// Textura real de trajes (malha hexagonal técnica / tecido trançado) + rasgos limpos progressivos na roupa mostrando a pele/corpo natural (SEM sujeira, SEM queimaduras, SEM manchas). DXC SM6 safe.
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
				// Micro-malha hexagonal técnica (Dedos / Soberano)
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
				// Micro-trama de tecido trançado (Boris, Marcão, Raff)
				float2 pTec = float2(antes.x + antes.y * 0.72, antes.z);
				float urdume = 0.5 + 0.5 * sin(pTec.x * 16.5 + sin(pTec.y * 2.2) * 0.6);
				float tramaF = 0.5 + 0.5 * sin(pTec.y * 16.5 + sin(pTec.x * 2.2) * 0.6);
				float tecido = urdume * 0.5 + tramaF * 0.5;
				float fibra = K.rn(pTec * 2.8) * 0.6 + K.rn(pTec * 7.5 + 3.1) * 0.4;
				cor *= lerp(1.0, 0.90 + 0.16 * tecido + 0.06 * (fibra - 0.5), zonaTraje);
				aspereza = lerp(aspereza, lerp(0.72, 0.86, saturate(1.0 - tecido * 0.6 + fibra * 0.2)), zonaTraje);
			}
		}

		// 2. Apenas rasgos limpos na roupa (sem partes do tecido, mostrando o corpo/pele natural limpa por baixo — ZERO sujeira/poeira/manchas)
		float dRaw = saturate(dano);
		float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.05 : dRaw < 0.71 ? lerp(0.28, 0.58, (dRaw - 0.39) / 0.32) : lerp(0.76, 1.00, (dRaw - 0.71) / 0.29);
		if (d <= 0.01) return cor;

		float amarela = K.sv(0.14, 0.48, d);
		float vermelha = K.sv(0.58, 0.88, d);

		// Tom de pele natural limpa (fosca, sem machucados nem sujeira)
		float poro = K.rn(float2(antes.x * 2.8 + antes.y * 1.6, antes.z * 3.1));
		float3 peleLimpa = float3(0.46, 0.29, 0.21) * (0.94 + 0.10 * poro);
		float aspPele = lerp(0.74, 0.66, poro);

		// Calça / pernas rasgadas mostrando a pele limpa (Z = 24..72 cm, preserva sapatos/botas e cintura)
		float zonaCalca = K.sv(22.0, 29.0, antes.z) * (1.0 - K.sv(66.0, 74.0, antes.z)) * zonaTraje;
		float nPerna = K.rn(float2(antes.x * 0.34 + antes.y * 0.28, antes.z * 0.22) + 4.7) * 0.65
		             + K.rn(float2(antes.x * 1.15, antes.z * 0.90) + 9.3) * 0.35;
		float limPerna = lerp(0.78, 0.44, saturate(amarela * 0.42 + vermelha * 0.68));
		float rasgoPerna = K.sv(limPerna, limPerna + 0.045, nPerna) * zonaCalca * saturate(amarela * 0.65 + vermelha);
		float bordaPerna = K.sv(limPerna - 0.055, limPerna + 0.005, nPerna) * (1.0 - rasgoPerna) * zonaCalca * saturate(amarela * 0.65 + vermelha);

		cor = lerp(cor, peleLimpa, rasgoPerna * 0.96);
		cor = lerp(cor, cor * 0.78, bordaPerna * 0.65); // sombra limpa da espessura do tecido rasgado
		aspereza = lerp(aspereza, aspPele, rasgoPerna * 0.92);

		// Camisa / peito / ombros / mangas rasgados mostrando o corpo limpo por baixo (Z = 96..142 cm)
		float forcaTopo = saturate(amarela * 0.30 + vermelha * 0.95);
		if (forcaTopo > 0.01)
		{
			float zonaTopo = K.sv(96.0, 104.0, antes.z) * (1.0 - K.sv(138.0, 144.0, antes.z)) * zonaTraje;
			float nTopo = K.rn(float2(antes.x * 0.30 + antes.y * 0.26, antes.z * 0.20) + 12.1) * 0.64
			            + K.rn(float2(antes.x * 1.05, antes.z * 0.85) + 2.8) * 0.36;
			float limTopo = lerp(0.76, 0.42, forcaTopo);
			float rasgoTopo = K.sv(limTopo, limTopo + 0.045, nTopo) * zonaTopo * forcaTopo;
			float bordaTopo = K.sv(limTopo - 0.055, limTopo + 0.005, nTopo) * (1.0 - rasgoTopo) * zonaTopo * forcaTopo;

			cor = lerp(cor, peleLimpa, rasgoTopo * 0.96);
			cor = lerp(cor, cor * 0.78, bordaTopo * 0.65);
			aspereza = lerp(aspereza, aspPele, rasgoTopo * 0.92);
		}

		return cor;
	}
};
FDKDano DanoCorpo;
