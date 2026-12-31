// Capa do Dedos: o tecido de pano.hlsl com rasgos e cortes limpos progressivos (SEM sujeira/poeira/queimaduras).
// Gola/ombros sempre 100% travados!
float dRaw = saturate(Dano);
float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.05 : dRaw < 0.71 ? lerp(0.28, 0.56, (dRaw - 0.39) / 0.32) : lerp(0.76, 1.00, (dRaw - 0.71) / 0.29);
float c = saturate(Corte) * K.sv(0.18, 0.42, dRaw);

// o tecido (pano.hlsl). A capa tem 102 x 147 cm; nas imagens o verde do relevo aponta para cima e aqui a altura do pano cresce para baixo
Tecido.ler(tPn, tPnSampler, tPa, tPaSampler, tPg, tPgSampler, UV * float2(102.0, 147.0));
float3 cor = Tecido.noite() * (0.86 + 0.14 * (1.0 - UV.y * 0.4));
float asp = Tecido.asp;
Relevo = normalize(float3(Tecido.rel.x, -Tecido.rel.y, 1)); Oclusao = Tecido.oc; Espelho = 0.22 * Tecido.oc; // pano quase não espelha: com o brilho comum o céu a deixava azul e lisa

// rasgos irregulares limpos na barra inferior (somente UV.y > 0.50)
float n1 = K.rn(float2(UV.x * 7.5 + 1.3, 2.7));
float n2 = K.rn(float2(UV.x * 19.0 + 5.1, 6.4));
float n3 = K.rn(float2(UV.x * 42.0 + 9.2, 11.8));
float dente = n1 * 0.52 + n2 * 0.32 + n3 * 0.16;
float corteBorda = 1.02 - d * (0.05 + 0.44 * pow(dente, 1.25));
float distBorda = corteBorda - UV.y;
float vivoBorda = K.sv(-0.008, 0.008, distBorda);
float bordaRasgo = K.sv(0.045, 0.0, abs(distBorda)) * K.sv(0.04, 0.22, d);

// furos irregulares limpos apenas na parte baixa da capa (UV.y > 0.50)
float fbm = K.rn(UV * float2(11.0, 14.0) + 3.1) * 0.65 + K.rn(UV * float2(27.0, 31.0) + 7.4) * 0.35;
float zonaBaixa = K.sv(0.50, 0.66, UV.y);
float furo = K.sv(0.74 - d * 0.24, 0.78 - d * 0.24, fbm * zonaBaixa) * K.sv(0.25, 0.68, d);
float bordaFuro = K.sv(0.68 - d * 0.24, 0.76 - d * 0.24, fbm * zonaBaixa) * (1.0 - furo) * K.sv(0.25, 0.68, d);

// cortes finos diagonais de espada (3 riscos progressivos abaixo dos ombros)
float wC = (K.rn(UV * 18.0 + 4.3) - 0.5) * 0.015;
float l1 = abs((UV.y - 0.62) - (UV.x - 0.66) * 0.58 + wC);
float m1 = K.sv(0.34, 0.42, UV.x) * K.sv(0.94, 0.84, UV.x) * K.sv(0.10, 0.34, c);
float l2 = abs((UV.y - 0.72) + (UV.x - 0.38) * 0.52 - wC);
float m2 = K.sv(0.08, 0.16, UV.x) * K.sv(0.68, 0.58, UV.x) * K.sv(0.36, 0.66, c);
float l3 = abs((UV.y - 0.44) - (UV.x - 0.50) * 0.36 + wC * 0.8);
float m3 = K.sv(0.20, 0.28, UV.x) * K.sv(0.80, 0.70, UV.x) * K.sv(0.62, 0.92, c);
float corteAbre = max(max(K.sv(0.010, 0.004, l1) * m1, K.sv(0.0095, 0.0038, l2) * m2), K.sv(0.0085, 0.0032, l3) * m3);
float bordaCorte = max(max(K.sv(0.024, 0.008, l1) * m1, K.sv(0.022, 0.007, l2) * m2), K.sv(0.020, 0.007, l3) * m3) * (1.0 - corteAbre);

// leve borda desfiada no próprio tom do tecido (sem sujeira)
float desfiado = saturate(bordaRasgo * 0.75 + bordaFuro * 0.65 + bordaCorte * 0.70);
cor *= 1.0 - desfiado * 0.22;
Brilho = 0.0;
Aspereza = lerp(asp, 0.92, desfiado * 0.5);

// máscara final (gola sempre 100% intacta)
float travaGola = K.sv(0.26, 0.16, UV.y);
Mascara = saturate(max(vivoBorda * (1.0 - furo) * (1.0 - corteAbre), travaGola));
Passa = cor * float3(0.60, 0.62, 0.80) * 0.35 * (1.0 - 0.4 * desfiado);

// a transformação: o sol desbota o preto, o chamusca e mostra o vermelho, da gola e das beiradas para a barra (os mesmos passos de queima.hlsl). Só em M_Capa_Sol, que ele veste enquanto queima
#ifdef QUEIMA_SOL
{
	float grao = K.rn(UV * float2(9.0, 13.0) + 2.6) * 0.55 + K.rn(UV * float2(23.0, 33.0) + 8.1) * 0.30 + K.rn(UV * float2(61.0, 88.0)) * 0.15;
	float falta = saturate(UV.y * 0.55 + grao * 0.35 + 0.10 - abs(UV.x - 0.5) * 0.2) + 0.34 - Sol * 1.54;
	float desbota = K.sv(0.34, 0.09, falta), chamusca = K.sv(0.085, 0.02, falta), brasa = K.sv(0.045, 0.0, falta), foi = step(falta, 0.0), quente = K.sv(-0.24, 0.0, falta) * foi;
	float3 velha = lerp(cor, (dot(cor, float3(0.3, 0.59, 0.11)) * 2.6 + 0.05) * float3(1.0, 0.87, 0.68), desbota * 0.85) * (1.0 - 0.88 * chamusca), nova = float3(0.165, 0.0055, 0.009) * Tecido.tom();
	cor = lerp(velha, nova * (1.0 + 0.5 * quente), foi);
	Brilho = float3(1.0, 0.30, 0.05) * (brasa * brasa * (1.0 - foi) * 1.9 + quente * quente * 0.45);
	Passa = lerp(cor * float3(0.60, 0.62, 0.80) * 0.35, cor * float3(1.0, 0.55, 0.45) * 0.42, foi);
}
#endif
return cor;
