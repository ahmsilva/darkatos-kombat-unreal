// Pele natural fosca (sem brilho de óleo), cabelo com fios reais e barba com textura fibrosa realista (DXC SM6 safe)
struct FDKRosto
{
	float3 Aplicar(float3 cor, float3 antes, float boca, float raiva, float dor, inout float aspereza, inout float3 brilho)
	{
		if (antes.z <= 145.0) return cor;
		FDK K;
		float cabeca = K.sv(145.0, 148.5, antes.z);

		// Classificação limpa na cabeça: pele vs cabelo vs barba/bigode
		float lum = dot(cor, float3(0.2126, 0.7152, 0.0722));
		float quentePele = saturate((cor.r - cor.b) * 3.2);
		float ehTomPele = K.sv(0.08, 0.22, lum) * K.sv(0.18, 0.55, quentePele);

		// Cabelo: topo/laterais/nuca acima da testa (Z > 156) ou parte de trás da cabeça (Y < 1.5)
		float regiaoCabelo = saturate(K.sv(155.5, 159.0, antes.z) + (1.0 - K.sv(-1.0, 2.0, antes.y)) * K.sv(149.0, 153.0, antes.z));
		float ehCabelo = saturate(regiaoCabelo * (1.0 - ehTomPele) * (1.0 - K.sv(0.24, 0.42, lum))) * cabeca;

		// Barba e bigode: região inferior do rosto (Z = 148..156.5, Y > 2.0) em pixels mais escuros/acinzentados que a pele
		float regiaoBarba = K.sv(147.8, 149.5, antes.z) * (1.0 - K.sv(155.2, 157.0, antes.z)) * K.sv(1.8, 4.2, antes.y);
		float escuroBarba = 1.0 - K.sv(0.06, 0.20, lum) * K.sv(0.25, 0.65, quentePele);
		float ehBarba = saturate(regiaoBarba * escuroBarba) * (1.0 - ehCabelo) * cabeca;

		float ehPele = saturate(cabeca * (1.0 - ehCabelo) * (1.0 - ehBarba));

#ifndef ROSTO_NOVO
		// 1. Pele humana natural (fosca/aveludada, ZERO brilho de óleo, ZERO emissivo artificial)
		float2 uvPele = float2(antes.x * 4.5 + antes.y * 2.2, antes.z * 4.8);
		float poro = K.rn(uvPele * 2.6) * 0.6 + K.rn(uvPele * 6.2 + 7.3) * 0.4;
		cor *= lerp(1.0, 0.95 + 0.08 * poro, ehPele);
		float aspPele = lerp(0.74, 0.64, poro);
		aspereza = lerp(aspereza, max(aspereza, aspPele), ehPele);

		// Sombra natural suave sob sobrancelhas, nariz e queixo (escultura 3D sutil)
		float aoSobr = K.sv(158.6, 160.0, antes.z) * (1.0 - K.sv(160.2, 161.6, antes.z)) * (1.0 - K.sv(3.6, 5.8, abs(antes.x))) * K.sv(5.2, 7.0, antes.y);
		float aoNariz = K.sv(155.8, 156.6, antes.z) * (1.0 - K.sv(156.8, 157.8, antes.z)) * (1.0 - K.sv(1.2, 2.5, abs(antes.x))) * K.sv(6.5, 8.2, antes.y);
		float aoQueixo = K.sv(147.0, 149.8, antes.z) * (1.0 - K.sv(150.2, 152.2, antes.z)) * (1.0 - K.sv(3.0, 5.5, abs(antes.x))) * K.sv(3.5, 6.0, antes.y);
		cor *= 1.0 - saturate(aoSobr * 0.16 + aoNariz * 0.18 + aoQueixo * 0.16) * ehPele;

#endif
		// 2. Cabelo real (fios finos densos + profundidade de mechas + raiz na testa + aspereza seca natural 0.70..0.84)
		float angCab = atan2(antes.y, antes.x);
		float fio1 = K.rn(float2(angCab * 42.0 + antes.x * 6.0, antes.z * 2.6));
		float fio2 = K.rn(float2(angCab * 96.0 - antes.y * 10.0, antes.z * 5.2 + 4.7));
		float fioFino = fio1 * 0.58 + fio2 * 0.42;
		float mecha = K.rn(float2(angCab * 14.0, antes.z * 0.9 + 1.3));
		float linhaTesta = K.sv(162.0, 165.0, antes.z) * (1.0 - K.sv(165.5, 168.0, antes.z)) * K.sv(4.0, 6.8, antes.y);
		cor *= lerp(1.0, (0.72 + 0.44 * fioFino) * (0.86 + 0.24 * mecha) * (1.0 - 0.26 * linhaTesta), ehCabelo);
#ifndef ROSTO_NOVO
		cor *= 1.0 - 0.14 * linhaTesta * ehPele;
#endif
		aspereza = lerp(aspereza, lerp(0.84, 0.70, fioFino), ehCabelo);

#ifndef ROSTO_NOVO
		// 3. Barba e bigode reais (fios curtos direcionais + textura de folículos + aspereza seca natural 0.80..0.90)
		float fioBarba1 = K.rn(float2(antes.x * 26.0 + antes.y * 12.0, antes.z * 9.5));
		float fioBarba2 = K.rn(float2(antes.x * 54.0 - antes.y * 18.0, antes.z * 18.0 + 3.4));
		float peloBarba = fioBarba1 * 0.55 + fioBarba2 * 0.45;
		cor *= lerp(1.0, 0.74 + 0.42 * peloBarba, ehBarba);
		aspereza = lerp(aspereza, lerp(0.90, 0.80, peloBarba), ehBarba);
#endif

		return cor;
	}
};
FDKRosto RostoReal;
