// as rugas do rosto do Marcão do Mal: cada músculo que fecha dobra a pele no seu lugar. Quanto afunda ali, em cm. p = o ponto no modelo em repouso (x para a esquerda dele, z para cima), em cm
// os lugares foram medidos na foto do rosto (animar/corpo/lee/medidas.py): meio em x 0,3, sobrancelha em z 165, canto de fora do olho a 5,55 do meio, asa do nariz em z 159,3 e canto da boca em z 155,1
struct FDKRuga
{
	float Risco(float d, float largo) { d /= largo; return exp(-d * d); }
	float Quanto(float2 p, float raiva, float ergue, float fecha, float nariz, float riso)
	{
		FDK K; p.x -= 0.3; float s = abs(p.x), solto = K.rn(p * 0.9 + 31) - 0.5, soma = 0;
		// a testa sobe: três ou quatro dobras deitadas, que nunca atravessam de ponta a ponta
		if (ergue > 0.01) [unroll] for (int i = 0; i < 4; i++)
		{
			float z = 166.55 + 0.80 * i + 0.030 * s * s * (0.5 - 0.3 * i) + (K.rn(float2(p.x * 0.55, i * 9.1)) - 0.5) * 0.42;
			soma += Risco(p.y - z, 0.13) * K.sv(4.9 - 0.5 * i, 2.6, s) * lerp(0.45, 1, K.sv(0.25, 0.6, K.rn(float2(p.x * 0.8 + 5, i * 5.3)))) * ergue * 0.078;
		}
		// a raiva junta as sobrancelhas: duas dobras em pé, uma mais funda que a outra, e a que atravessa a raiz do nariz
		soma += Risco(s - 0.60 - 0.11 * (p.y - 165) - solto * 0.22, 0.12) * K.sv(163.7, 164.6, p.y) * K.sv(167.1, 165.6, p.y) * raiva * (p.x > 0 ? 0.060 : 0.044);
		soma += Risco(p.y - 163.65 - 0.10 * s * s - solto * 0.2, 0.12) * K.sv(1.35, 0.6, s) * raiva * 0.036;
		// apertar os olhos ou rir: três raios saem do canto de fora
		if (fecha > 0.01) [unroll] for (int j = -1; j <= 1; j++)
		{
			float2 r = float2(cos(j * 0.46 - 0.05), sin(j * 0.46 - 0.05)), d = float2(s - 5.45, p.y - 163.05); float ao = dot(d, r);
			soma += Risco(d.y * r.x - d.x * r.y - 0.05 * ao * ao * j - solto * 0.12, 0.085) * K.sv(0.25, 0.7, ao) * K.sv(2.1, 1.0, ao) * fecha * 0.030;
		}
		// o nariz franze: riscos curtos dos lados do osso
		if (nariz > 0.01) [unroll] for (int n = 0; n < 3; n++) soma += Risco(p.y - 161.45 - 0.62 * n - 0.55 * (s - 1.1) - solto * 0.15, 0.10) * K.sv(0.45, 0.85, s) * K.sv(1.95, 1.4, s) * nariz * 0.030;
		// do nariz ao canto da boca
		float t = saturate((159.5 - p.y) / 4.4), sulco = max(riso, nariz * 0.8);
		soma += Risco(s - lerp(2.75, 4.55, pow(t, 0.85)) - solto * 0.12, 0.17) * K.sv(159.9, 158.9, p.y) * K.sv(154.7, 156.0, p.y) * sulco * 0.055;
		return soma;
	}
};
FDKRuga Ruga;
