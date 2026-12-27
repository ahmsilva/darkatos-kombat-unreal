// Pele realista (sem aspecto de massinha), separação cabelo/pele, olhos úmidos, lip-sync com dentes e expressões faciais (DXC SM6 safe)
struct FDKRosto
{
	float3 Aplicar(float3 cor, float3 antes, float boca, float raiva, float dor, inout float aspereza, inout float3 brilho)
	{
		if (antes.z <= 145.0) return cor;
		FDK K;
		float cabeca = K.sv(145.0, 148.5, antes.z);

		// 1. Separação nítida Cabelo vs Pele (fios direcionais + raiz na linha da testa + brilho de fios)
		float lum = dot(cor, float3(0.2126, 0.7152, 0.0722));
		float quentePele = saturate((cor.r - cor.b) * 3.5);
		float zonaCabelo = K.sv(154.5, 158.0, antes.z) * (1.0 - K.sv(0.10, 0.24, lum) * quentePele);
		float ehCabelo = saturate(zonaCabelo * (1.0 - K.sv(0.18, 0.34, lum)));
		float ehPele = cabeca * (1.0 - ehCabelo);

		// 2. Pele realista: poros finos milimétricos, aspereza natural (T-zone mais viva), subsurface quente e AO facial
		float2 uvPele = float2(antes.x * 4.5 + antes.y * 2.2, antes.z * 4.8);
		float poro = K.rn(uvPele * 2.4) * 0.6 + K.rn(uvPele * 5.8 + 7.3) * 0.4;
		cor *= lerp(1.0, 0.94 + 0.10 * poro, ehPele);

		float tZone = (1.0 - K.sv(1.8, 4.8, abs(antes.x))) * K.sv(5.0, 7.5, antes.y) * K.sv(155.0, 165.0, antes.z);
		float maca = K.sv(1.8, 4.2, abs(antes.x)) * (1.0 - K.sv(4.5, 6.8, abs(antes.x))) * K.sv(5.2, 7.2, antes.y) * K.sv(154.5, 157.5, antes.z) * (1.0 - K.sv(158.0, 160.5, antes.z));
		float aspPele = lerp(lerp(0.46, 0.38, poro), 0.33, saturate(tZone + maca * 0.7));
		aspereza = lerp(aspereza, aspPele, ehPele);
		brilho += cor * float3(0.032, 0.011, 0.006) * ehPele;

		float aoSobr = K.sv(158.6, 160.0, antes.z) * (1.0 - K.sv(160.2, 161.6, antes.z)) * (1.0 - K.sv(3.6, 5.8, abs(antes.x))) * K.sv(5.2, 7.0, antes.y);
		float aoNariz = K.sv(155.8, 156.6, antes.z) * (1.0 - K.sv(156.8, 157.8, antes.z)) * (1.0 - K.sv(1.2, 2.5, abs(antes.x))) * K.sv(6.5, 8.2, antes.y);
		float aoQueixo = K.sv(147.0, 149.8, antes.z) * (1.0 - K.sv(150.2, 152.2, antes.z)) * (1.0 - K.sv(3.0, 5.5, abs(antes.x))) * K.sv(3.5, 6.0, antes.y);
		cor *= 1.0 - saturate(aoSobr * 0.22 + aoNariz * 0.24 + aoQueixo * 0.22) * ehPele;

		// Fios de cabelo e linha da testa
		float fio = K.rn(float2(antes.x * 16.0 + antes.y * 8.0, antes.z * 2.2)) * 0.65 + K.rn(float2(antes.x * 34.0, antes.z * 4.5 + 3.1)) * 0.35;
		float linhaTesta = K.sv(162.5, 165.5, antes.z) * (1.0 - K.sv(165.8, 168.0, antes.z)) * K.sv(4.0, 6.8, antes.y);
		cor *= lerp(1.0, (0.80 + 0.36 * fio) * (1.0 - 0.28 * linhaTesta), ehCabelo);
		cor *= 1.0 - 0.16 * linhaTesta * ehPele;
		aspereza = lerp(aspereza, lerp(0.40, 0.30, fio), ehCabelo);

		// 3. Olhos úmidos (reflexo vivo na córnea)
		float olhoZona = K.sv(156.8, 157.4, antes.z) * (1.0 - K.sv(161.0, 161.8, antes.z)) * K.sv(4.5, 5.6, antes.y) * K.sv(1.3, 1.8, abs(antes.x)) * (1.0 - K.sv(4.8, 5.4, abs(antes.x)));
		aspereza = lerp(aspereza, min(aspereza, 0.08), olhoZona);

		// 4. Lip-Sync com dentes (elipse escalada por boca + cavidade avermelhada + fileiras superior e inferior de dentes)
		float b = saturate(boca);
		if (b > 0.02 && antes.y > 5.8 && abs(antes.x) < 3.1 && antes.z > 152.6 && antes.z < 156.0)
		{
			float rx = lerp(1.35, 2.55, b), ry = lerp(0.06, 1.05, b);
			float2 mp = float2(antes.x / max(rx, 0.1), (antes.z - 154.35) / max(ry, 0.04));
			float distB = length(mp);
			float frenteB = K.sv(6.0, 6.6, antes.y) * K.sv(0.02, 0.12, b);
			float abertura = (1.0 - K.sv(0.84, 1.0, distB)) * frenteB;
			float labio = K.sv(0.82, 1.02, distB) * (1.0 - K.sv(1.02, 1.32, distB)) * frenteB;

			float3 cavidade = float3(0.055, 0.008, 0.010) * (0.65 + 0.35 * (1.0 - saturate(distB)));
			float sepDente = 0.78 + 0.22 * K.sv(0.06, 0.26, abs(sin(antes.x * 5.2)));
			float dCima = K.sv(0.28, 0.44, mp.y) * (1.0 - K.sv(0.82, 0.96, mp.y)) * (1.0 - K.sv(0.76, 0.90, abs(mp.x)));
			float dBaixo = K.sv(-0.88, -0.74, mp.y) * (1.0 - K.sv(-0.46, -0.32, mp.y)) * (1.0 - K.sv(0.72, 0.86, abs(mp.x))) * K.sv(0.32, 0.65, b);
			float3 corDente = float3(0.84, 0.82, 0.76) * sepDente * (0.85 + 0.15 * (1.0 - abs(mp.x)));
			float3 bocaCor = lerp(cavidade, corDente, saturate(dCima + dBaixo));

			cor = lerp(cor, cor * float3(0.72, 0.48, 0.46), labio * 0.55);
			cor = lerp(cor, bocaCor, abertura);
			brilho *= 1.0 - abertura * 0.85;
			aspereza = lerp(aspereza, 0.16, saturate(abertura + labio * 0.5));
		}

		// 5. Expressões faciais: Raiva (vinco em V entre sobrancelhas) e Dor (tensão ao redor dos olhos cerrados)
		float r = saturate(raiva);
		if (r > 0.01)
		{
			float vLinha = abs((antes.z - 160.7) - abs(antes.x) * 0.42);
			float vincoR = (1.0 - K.sv(0.10, 0.55, vLinha)) * (1.0 - K.sv(1.8, 2.8, abs(antes.x))) * K.sv(6.2, 7.2, antes.y) * K.sv(159.6, 160.2, antes.z) * (1.0 - K.sv(162.0, 162.6, antes.z)) * r;
			cor *= 1.0 - vincoR * 0.36;
		}
		float d = saturate(dor);
		if (d > 0.01)
		{
			float olhoDor = K.sv(156.6, 158.0, antes.z) * (1.0 - K.sv(160.8, 162.2, antes.z)) * K.sv(5.2, 6.8, antes.y) * K.sv(0.8, 2.0, abs(antes.x)) * (1.0 - K.sv(4.8, 6.2, abs(antes.x))) * d;
			cor *= 1.0 - olhoDor * 0.24;
		}

		return cor;
	}
};
FDKRosto RostoReal;
