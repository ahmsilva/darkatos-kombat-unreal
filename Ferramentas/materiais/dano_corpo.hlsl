// Textura real de trajes (malha hexagonal técnica / tecido trançado). Degradação na roupa/corpo removida (mantida apenas nas capas). DXC SM6 safe.
struct FDKDano
{
	float3 Aplicar(float3 cor, float3 antes, float dano, float queimado, float corte, float trajeTipo, inout float aspereza)
	{
		FDK K;

		// Textura real nos trajes (fora da cabeça e preservando áreas de pele exposta)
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

		return cor + float3(0.0, 0.0, 0.0) * (dano + queimado + corte);
	}
};
FDKDano DanoCorpo;
