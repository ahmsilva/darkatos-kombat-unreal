// O corpo se desgasta conforme a vida acaba: suor, pano que rasga e desfia, corte que sangra e escorre, terra onde o corpo encosta no chão.
// Onde e quando cada coisa acontece está em T_Dano_<Quem>, feito no corpo de cada um por Ferramentas/arena/desgaste.py. Aqui só se compara a hora gravada com Dano.
float furo = 0, sg = 0, suor = 0, terra = 0; float2 marca = 0; float cmTela = (length(Ux) + length(Uy)) * Mede * 0.5; // quantos cm cabem num ponto da tela
float asperezaSangue = 0.3, peleTotal = pele;
if (Dano > 0.01)
{
	float4 D = tD.SampleGrad(tDSampler, UV, Ux, Uy);
	float hr = (1 - D.r) * 1.25, hs = (1 - D.g) * 1.25 - 0.08 * Corte, borra = min(0.010 + cmTela * 0.35, 0.12), temR = K.sv(0.02, 0.08, D.r), temS = K.sv(0.02, 0.08, D.g);
	furo = K.sv(-borra, borra, Dano - hr) * temR;
	float desfia = (1 - furo) * (1 - K.sv(0, 0.07, hr - Dano)) * temR * (1 - pele), fundo = saturate((Dano - hr) / 0.22), outra = 1 - K.sv(0.10, 0.35, D.a), sombra = (1 - K.sv(0.50, 0.95, D.a)) * (1 - outra);
	peleTotal = lerp(pele, 1 - outra, furo);
	// terra: pouca, só onde encosta
	terra = D.b * K.sv(0.25, 1, Dano) * (1 - furo) * lerp(0.22, 0.12, pele); Cor = lerp(Cor, float3(0.21, 0.145, 0.09), terra);
	// a beira do rasgo: fio solto, mais claro; queimada, vira carvão
	Cor = lerp(Cor, Cor * 1.25 + 0.035, desfia * 0.8 * (1 - Queimado));
	float carvao = Queimado * temR * (1 - pele) * (1 - furo) * K.sv(0.24, 0.0, hr - Dano) * (0.55 + 0.45 * largo); Cor = lerp(Cor, float3(0.012, 0.010, 0.009), carvao * 0.85);
	// o que aparece por baixo, com a sombra que a espessura do pano faz na beira
	float3 debaixo = lerp(PeleBase * (0.90 + 0.20 * largo), Forro, outra) * lerp(0.34, 0.96, sqrt(fundo)) * (1 - 0.45 * sombra - 0.35 * outra);
	Cor = lerp(Cor, debaixo, furo);
	// em volta do corte a pele fica vermelha; o sangue é fino na beira e grosso no meio, e o pano bebe
	Cor *= lerp(1, float3(0.98, 0.62, 0.60), peleTotal * temS * K.sv(0.24, 0, hs - Dano) * 0.75);
	sg = K.sv(0, 0.035 + borra, Dano - hs) * temS; float grosso = K.sv(0, 0.20, Dano - hs);
	const float3 denso = float3(0.105, 0.006, 0.005);
	float3 naPele = lerp(Cor * float3(0.62, 0.10, 0.085), denso, 0.35 + 0.65 * grosso), noPano = lerp(Cor * float3(0.46, 0.07, 0.06) + float3(0.012, 0, 0), denso, 0.55 * grosso);
	Cor = lerp(Cor, lerp(noPano, naPele, peleTotal), sg * lerp(0.86, 0.95, peleTotal));
	asperezaSangue = lerp(0.50, 0.24, peleTotal);
	// a beira levanta e o fio de sangue tem volume
	float e = max(1.5 / 4096.0, cmTela / Mede); float2 ex = float2(e, 0), ey = float2(0, e);
	float2 cresceX = tD.SampleGrad(tDSampler, UV + ex, Ux, Uy).rg - tD.SampleGrad(tDSampler, UV - ex, Ux, Uy).rg, cresceY = tD.SampleGrad(tDSampler, UV + ey, Ux, Uy).rg - tD.SampleGrad(tDSampler, UV - ey, Ux, Uy).rg;
	float2 dR = float2(cresceX.x, cresceY.x) / (2 * e * Mede), dS = float2(cresceX.y, cresceY.y) / (2 * e * Mede);
	marca = clamp(dR * 3.0, -0.8, 0.8) * saturate(furo * (1 - furo) * 4 + desfia * 0.5) - clamp(dS * 0.5, -0.5, 0.5) * sg * peleTotal * (1 - grosso);
	// suor: a pele fica lustrosa e, de perto, aparecem as gotas
	suor = peleTotal * (1 - sg) * K.sv(0.10, 0.70, Dano) * (1 - Rubra * 0.7);
	float gotaPerto = 1 - K.sv(110, 340, Fundo);
	if (gotaPerto * suor > 0.01)
	{
		float2 q = UV * Mede / 0.42, casa = floor(q); float sorte = K.hh(casa + 3.7), raio = 0.10 + 0.13 * K.hh(casa + 17.3); float2 d = frac(q) - 0.5 - (float2(K.hh(casa + 9.1), K.hh(casa + 27.9)) - 0.5) * 0.45;
		float gota = step(1 - 0.42 * suor, sorte) * (1 - K.sv(raio * 0.8, raio, length(d))) * gotaPerto;
		marca += d / raio * 0.55 * gota; suor += gota * 1.2;
	}
}
