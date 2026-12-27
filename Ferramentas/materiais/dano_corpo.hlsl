// Degradacao realista de roupa e corpo em batalha (incluido nos shaders M_Boris, M_Dedos e M_Raff).
// Usa comum.hlsl (K.rn, K.sv) e Antes em cm (X esquerda/direita, Y frente/tras, Z altura a partir da sola).
// Nunca deixa o boneco nu: desgaste/rasgos sutis ficam restritos as pernas/calca e lateral dos sapatos (Z = 6..65 cm).
struct FDKDano
{
	float3 Aplicar(float3 cor, float3 antes, float dano, float queimado, float corte, inout float aspereza)
	{
		FDK K;
		float d = saturate(dano), q = saturate(queimado), c = saturate(corte);
		if (d <= 0.001 && q <= 0.001 && c <= 0.001) return cor;

		float z = antes.z;
		float foraOlhos = 1.0 - K.sv(157.0, 160.5, z) * K.sv(4.5, 6.5, antes.y);
		float menosRosto = lerp(0.38, 1.0, 1.0 - K.sv(149.0, 158.0, z));

		// Coordenadas procedurais estaveis no modelo em repouso (cm)
		float2 p = float2(antes.x * 0.14 + antes.y * 0.06, z * 0.12);
		float2 p2 = float2(antes.y * 0.18 - antes.x * 0.07, z * 0.16);
		float n1 = K.rn(p * 1.15);
		float n2 = K.rn(p * 3.1 + float2(7.3, 2.9));
		float n3 = K.rn(p2 * 2.2 + float2(13.1, 5.4));
		float mancha = n1 * 0.62 + n2 * 0.38;

		// 1. Poeira, arranhoes e hematomas progressivos conforme Dano (0..1) sobe
		float poeira = K.sv(0.46 - d * 0.34, 0.86 - d * 0.22, mancha) * d * (0.45 + 0.55 * (1.0 - K.sv(35.0, 145.0, z))) * menosRosto;
		cor = lerp(cor, float3(0.24, 0.19, 0.15) * (0.65 + 0.55 * n3), poeira * 0.62);
		aspereza = lerp(aspereza, 0.88, poeira * 0.55);

		float hematoma = K.sv(0.62 - d * 0.30, 0.88 - d * 0.16, n3 * 0.65 + n2 * 0.35) * d * menosRosto * foraOlhos;
		cor = lerp(cor, cor * float3(0.56, 0.43, 0.47), hematoma * 0.55);

		// Arranhoes finos diagonais
		float diagA = dot(antes.xz, float2(0.72, 0.69)) + n1 * 3.5;
		float riscoA = (1.0 - smoothstep(0.0, 0.16, abs(sin(diagA * 0.55)))) * K.sv(0.56 - d * 0.26, 0.82 - d * 0.14, n2 * 0.6 + n3 * 0.4);
		float arranhao = riscoA * K.sv(0.12, 0.85, d) * foraOlhos * K.sv(10.0, 22.0, z);
		cor = lerp(cor, float3(0.22, 0.045, 0.038), arranhao * 0.68);
		aspereza = lerp(aspereza, 0.42, arranhao * 0.35);

		// 2. Desgaste e rasgos sutis nas pernas/calca e lateral dos sapatos (Z = 6..65 cm) - sem nudez
		float zonaSapato = K.sv(4.0, 7.5, z) * (1.0 - K.sv(21.0, 26.0, z)) * K.sv(2.5, 5.5, abs(antes.x));
		float desgasteSapato = K.sv(0.52 - d * 0.32, 0.84 - d * 0.18, n2 * 0.55 + n3 * 0.45) * zonaSapato * K.sv(0.15, 0.85, d);
		cor = lerp(cor, cor * 0.42 + float3(0.15, 0.12, 0.09), desgasteSapato * 0.72);
		aspereza = lerp(aspereza, 0.92, desgasteSapato * 0.65);

		float zonaCalca = K.sv(24.0, 30.0, z) * (1.0 - K.sv(58.0, 66.0, z));
		float rasgoBase = K.rn(float2(antes.x * 0.22, z * 0.32) + float2(4.1, 9.7));
		float rasgo = K.sv(0.68 - d * 0.28, 0.82 - d * 0.18, rasgoBase * 0.65 + n2 * 0.35) * zonaCalca * K.sv(0.22, 0.90, d);
		float bordaDesfiada = K.sv(0.58 - d * 0.28, 0.69 - d * 0.22, rasgoBase * 0.65 + n2 * 0.35) * (1.0 - rasgo) * zonaCalca * K.sv(0.22, 0.90, d);
		cor = lerp(cor, cor * 0.28 + float3(0.04, 0.035, 0.035), rasgo * 0.78);
		cor = lerp(cor, saturate(cor * 1.22 + float3(0.05, 0.045, 0.04)), bordaDesfiada * 0.45);
		aspereza = lerp(aspereza, 0.94, saturate(rasgo + bordaDesfiada) * 0.65);

		// 3. Manchas queimadas / chamuscadas (fogo, raios, Amaterasu, explosoes)
		float nQueima = K.rn(p * 1.45 + float2(19.2, 8.6)) * 0.62 + K.rn(p2 * 3.4 + float2(3.7, 11.4)) * 0.38;
		float mioloQueima = K.sv(0.62 - q * 0.42, 0.84 - q * 0.24, nQueima) * q * foraOlhos;
		float bordaQueima = K.sv(0.50 - q * 0.42, 0.65 - q * 0.32, nQueima) * (1.0 - mioloQueima) * q * foraOlhos;
		cor = lerp(cor, float3(0.14, 0.055, 0.02), bordaQueima * 0.58);
		cor = lerp(cor, float3(0.022, 0.019, 0.018), mioloQueima * 0.84);
		aspereza = lerp(aspereza, 0.93, saturate(mioloQueima + bordaQueima * 0.5) * 0.7);

		// 4. Riscos finos de corte de sangue (espada do Boris)
		float c1 = dot(antes.xz, float2(0.78, 0.62)) + K.rn(p * 2.5) * 2.2;
		float c2 = dot(antes.xz, float2(-0.64, 0.77)) + K.rn(p2 * 2.7 + 4.0) * 2.2;
		float linha1 = (1.0 - smoothstep(0.0, 0.11, abs(sin(c1 * 0.34)))) * K.sv(0.58 - c * 0.34, 0.78 - c * 0.18, K.rn(float2(antes.x * 0.07, z * 0.08) + 2.3));
		float linha2 = (1.0 - smoothstep(0.0, 0.10, abs(sin(c2 * 0.41 + 1.4)))) * K.sv(0.62 - c * 0.34, 0.82 - c * 0.18, K.rn(float2(antes.y * 0.08, z * 0.09) + 8.1));
		float tracoCorte = saturate(max(linha1, linha2)) * K.sv(0.06, 0.75, c) * foraOlhos * K.sv(20.0, 28.0, z);
		cor = lerp(cor, float3(0.24, 0.007, 0.009), tracoCorte * 0.92);
		aspereza = lerp(aspereza, 0.18, tracoCorte * 0.85);

		return cor;
	}
};
FDKDano DanoCorpo;
