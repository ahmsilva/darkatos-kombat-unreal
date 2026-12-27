// Capa vermelha do Soberano: tecido pesado twill + brasa solar (Poder) + geada (Cobre) + rasgos/queimaduras/cortes progressivos (Dano, Queimado, Corte)
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1;
float3 n = normalize(Face), v = normalize(Olhar); float rasa = 1 - saturate(abs(dot(n, v))), beira = pow(rasa, 3.2), fundo = arm.r;
float corre = 0.75 + 0.25 * sin(T * 2.3 + UV.x * 9 + UV.y * 13);

// trama twill diagonal de tecido pesado de capa
float twill = 0.5 + 0.5 * sin((UV.x * 220.0 + UV.y * 220.0) + sin(UV.y * 58.0) * 0.5);
float fibra = K.rn(UV * float2(52.0, 74.0)) * 0.6 + K.rn(UV * float2(140.0, 180.0)) * 0.4;
cor *= 0.90 + 0.16 * (twill * 0.65 + fibra * 0.35);
Relevo = normalize(float3(rel.xy * 1.18, max(rel.z, 0.2)));
Aspereza = lerp(clamp(arm.g, 0.48, 0.95), lerp(0.78, 0.88, 1.0 - twill * 0.5 + fibra * 0.2), 0.45);
Oclusao = fundo;
Brilho = float3(1.5, 0.075, 0.03) * (beira * 1.15 + pow(rasa, 1.4) * 0.10) * corre * Poder * fundo;

// desgaste ligado às 3 vidas: Verde ~0, Amarela médio, Vermelha bem rasgada (gola travada!)
float dRaw = saturate(Dano);
float d = dRaw < 0.39 ? K.sv(0.26, 0.39, dRaw) * 0.05 : dRaw < 0.71 ? lerp(0.28, 0.56, (dRaw - 0.39) / 0.32) : lerp(0.76, 1.00, (dRaw - 0.71) / 0.29);
float q = saturate(Queimado) * K.sv(0.20, 0.45, dRaw), c = saturate(Corte) * K.sv(0.18, 0.42, dRaw);
float n1 = K.rn(float2(UV.x * 7.5 + 1.3, 2.7)), n2 = K.rn(float2(UV.x * 19.0 + 5.1, 6.4));
float corteBorda = 1.02 - d * (0.04 + 0.40 * pow(n1 * 0.6 + n2 * 0.4, 1.25));
float distBorda = corteBorda - UV.y;
float vivoBorda = K.sv(-0.008, 0.008, distBorda);
float bordaRasgo = K.sv(0.065, 0.0, abs(distBorda)) * K.sv(0.05, 0.25, d);
float wC = (K.rn(UV * 18.0 + 4.3) - 0.5) * 0.015;
float l1 = abs((UV.y - 0.62) - (UV.x - 0.66) * 0.58 + wC);
float l2 = abs((UV.y - 0.72) + (UV.x - 0.38) * 0.52 - wC);
float m1 = K.sv(0.34, 0.42, UV.x) * K.sv(0.94, 0.84, UV.x) * K.sv(0.12, 0.38, c);
float m2 = K.sv(0.08, 0.16, UV.x) * K.sv(0.68, 0.58, UV.x) * K.sv(0.42, 0.72, c);
float corteAbre = max(K.sv(0.0095, 0.0038, l1) * m1, K.sv(0.009, 0.0035, l2) * m2);
float bordaCorte = max(K.sv(0.026, 0.007, l1) * m1, K.sv(0.024, 0.007, l2) * m2) * (1.0 - corteAbre);
float poeira = K.rn(UV * float2(8.5, 11.5) + 2.1) * K.sv(0.42, 0.92, UV.y) * d * 0.52;
cor = lerp(cor, float3(0.09, 0.07, 0.06), saturate(poeira + (bordaRasgo + bordaCorte) * 0.45));
float carvao = saturate(K.sv(0.14, 0.0, distBorda) * K.sv(0.50, 0.68, UV.y) * q + K.sv(0.66 - q * 0.42, 0.90 - q * 0.32, K.rn(UV * float2(7.0, 9.0) + 1.9)) * K.sv(0.25, 0.55, UV.y) * q);
cor = lerp(cor, float3(0.012, 0.008, 0.008), carvao * 0.88);
Aspereza = lerp(Aspereza, 0.96, saturate(poeira + carvao));
float travaGola = K.sv(0.26, 0.16, UV.y);
Mascara = saturate(max(vivoBorda * (1.0 - corteAbre), travaGola));

// geada: cristal por cristal, igual à do corpo
float3 g = tF.Sample(tFSampler, UV * 1.7).rgb, f = tF.Sample(tFSampler, UV * 4.6 + 0.41).rgb; float alto = g.g * 0.62 + f.g * 0.38;
float cresce = Cobre * 1.7 - g.r * 0.6, gelo = saturate(K.sv(0, 0.12, cresce) * K.sv(0.2, 0.56, alto) * 0.78 + K.sv(0.25, 0.95, cresce) * (0.22 + 0.3 * f.b + 0.38 * beira));
Aspereza = lerp(Aspereza, lerp(0.62, 0.34, alto), gelo); Brilho *= 1 - gelo;
return lerp(cor, lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), saturate(alto * 1.15 + 0.25 * f.b)), gelo);
