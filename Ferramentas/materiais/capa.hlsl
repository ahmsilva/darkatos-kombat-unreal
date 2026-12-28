// Capa do Dedos: tecido escuro com rasgos progressivos na barra inferior (UV.y > 0.55), bordas chamuscadas (Queimado) e cortes finos de espada (Corte).
// Nunca rasga a gola/ombros (UV.y <= 0.55 preservado para rasgos de barra; gola travada em 100%).
float d = saturate(Dano), q = saturate(Queimado), c = saturate(Corte);

// o tecido (pano.hlsl). A capa tem 96 x 121 cm; nas imagens o verde do relevo aponta para cima e aqui a altura do pano cresce para baixo
Tecido.ler(tPn, tPnSampler, tPa, tPaSampler, tPg, tPgSampler, UV * float2(96.0, 121.0));
float3 cor = Tecido.noite() * (0.86 + 0.14 * (1.0 - UV.y * 0.4));
float asp = Tecido.asp;
Relevo = normalize(float3(Tecido.rel.x, -Tecido.rel.y, 1)); Oclusao = Tecido.oc; Espelho = 0.22 * Tecido.oc; // pano quase não espelha: com o brilho comum o céu a deixava azul e lisa

// rasgos irregulares na barra inferior (somente UV.y > 0.55)
float n1 = K.rn(float2(UV.x * 7.5 + 1.3, 2.7));
float n2 = K.rn(float2(UV.x * 19.0 + 5.1, 6.4));
float n3 = K.rn(float2(UV.x * 42.0 + 9.2, 11.8));
float dente = n1 * 0.55 + n2 * 0.30 + n3 * 0.15;
float corteBorda = 1.02 - d * (0.04 + 0.38 * pow(dente, 1.35));
float distBorda = corteBorda - UV.y;
float vivoBorda = K.sv(-0.008, 0.008, distBorda);
float bordaRasgo = K.sv(0.055, 0.0, abs(distBorda)) * K.sv(0.04, 0.25, d);

// furos irregulares de batalha apenas na parte baixa da capa (UV.y > 0.56)
float fbm = K.rn(UV * float2(11.0, 14.0) + 3.1) * 0.65 + K.rn(UV * float2(27.0, 31.0) + 7.4) * 0.35;
float zonaBaixa = K.sv(0.56, 0.72, UV.y);
float furo = K.sv(0.76 - d * 0.20, 0.80 - d * 0.20, fbm * zonaBaixa) * K.sv(0.32, 0.75, d);
float bordaFuro = K.sv(0.70 - d * 0.20, 0.78 - d * 0.20, fbm * zonaBaixa) * (1.0 - furo) * K.sv(0.32, 0.75, d);

// cortes finos de espada (3 riscos diagonais progressivos abaixo dos ombros)
float wC = (K.rn(UV * 18.0 + 4.3) - 0.5) * 0.014;
float l1 = abs((UV.y - 0.64) - (UV.x - 0.66) * 0.58 + wC);
float m1 = K.sv(0.36, 0.44, UV.x) * K.sv(0.94, 0.84, UV.x) * K.sv(0.12, 0.38, c);
float l2 = abs((UV.y - 0.73) + (UV.x - 0.38) * 0.52 - wC);
float m2 = K.sv(0.08, 0.16, UV.x) * K.sv(0.68, 0.58, UV.x) * K.sv(0.42, 0.72, c);
float l3 = abs((UV.y - 0.44) - (UV.x - 0.50) * 0.36 + wC * 0.8);
float m3 = K.sv(0.20, 0.28, UV.x) * K.sv(0.80, 0.70, UV.x) * K.sv(0.70, 0.98, c);
float corteAbre = max(max(K.sv(0.0085, 0.0035, l1) * m1, K.sv(0.0080, 0.0032, l2) * m2), K.sv(0.0070, 0.0028, l3) * m3);
float bordaCorte = max(max(K.sv(0.024, 0.007, l1) * m1, K.sv(0.022, 0.006, l2) * m2), K.sv(0.020, 0.006, l3) * m3) * (1.0 - corteAbre);

// poeira e desfiado de batalha na barra e nas bordas dos rasgos
float poeira = K.rn(UV * float2(8.5, 11.5) + 2.1) * K.sv(0.42, 0.92, UV.y) * d * 0.55;
float desfiado = saturate(bordaRasgo * 0.85 + bordaFuro * 0.75 + bordaCorte * 0.80);
cor = lerp(cor, float3(0.078, 0.070, 0.064), saturate(poeira + desfiado * 0.38));
asp = lerp(asp, 0.95, saturate(poeira + desfiado * 0.6));

// queimadura e bordas chamuscadas (fogo / raios / explosões)
float manchaQ = K.rn(UV * float2(6.5, 8.5) + 1.9) * 0.65 + K.rn(UV * float2(17.0, 21.0) + 5.7) * 0.35;
float bordaQ = K.sv(0.14, 0.0, distBorda) * K.sv(0.55, 0.72, UV.y) * q;
float zonaQ = K.sv(0.22, 0.52, UV.y) * K.sv(0.68 - q * 0.45, 0.92 - q * 0.35, manchaQ) * q;
float carvao = saturate(bordaQ * 1.15 + zonaQ * 0.9 + bordaCorte * q * 0.5);
cor = lerp(cor, float3(0.007, 0.006, 0.006), carvao);
asp = lerp(asp, 0.97, carvao);

// leve brasa alaranjada na borda chamuscada quando Queimado está alto
float brasa = (K.sv(0.032, 0.002, abs(distBorda)) * K.sv(0.55, 0.72, UV.y) + bordaFuro * 0.55) * K.sv(0.28, 0.95, q) * (0.45 + 0.55 * n2);
Brilho = float3(1.15, 0.24, 0.02) * brasa * 0.9;
Aspereza = asp;

// máscara final (gola sempre 100% intacta)
float travaGola = K.sv(0.26, 0.16, UV.y);
Mascara = saturate(max(vivoBorda * (1.0 - furo) * (1.0 - corteAbre), travaGola));
return cor;
