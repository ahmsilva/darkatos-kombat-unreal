// Capa do Dedos: tecido pesado trançado (trama twill diagonal) com rasgos e cortes limpos progressivos (SEM sujeira/poeira/queimaduras).
// Gola/ombros sempre 100% travados!
float dRaw = saturate(Dano);
float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.05 : dRaw < 0.71 ? lerp(0.28, 0.56, (dRaw - 0.39) / 0.32) : lerp(0.76, 1.00, (dRaw - 0.71) / 0.29);
float c = saturate(Corte) * K.sv(0.18, 0.42, dRaw);

// textura real de tecido pesado trançado (twill diagonal + fibra orgânica)
float twill = 0.5 + 0.5 * sin((UV.x * 220.0 + UV.y * 220.0) + sin(UV.y * 58.0) * 0.5);
float tramaCross = 0.5 + 0.5 * sin((UV.x * 165.0 - UV.y * 165.0));
float fibra = K.rn(UV * float2(48.0, 68.0)) * 0.6 + K.rn(UV * float2(135.0, 175.0)) * 0.4;
float tecido = twill * 0.55 + tramaCross * 0.20 + fibra * 0.25;
float3 cor = float3(0.024, 0.026, 0.042) * (0.84 + 0.28 * tecido) * (0.86 + 0.14 * (1.0 - UV.y * 0.4));
float asp = lerp(0.78, 0.88, 1.0 - twill * 0.55 + fibra * 0.25);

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
return cor;
