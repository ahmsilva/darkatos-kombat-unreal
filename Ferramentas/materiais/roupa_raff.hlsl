// Movimento realista da roupa do Raff (pano/saia vermelha na cintura e calca branca larga) ao vento global N/S/L/O e carga de Ki (Vertex Shader WPO).
// Referencia do esqueleto (6_esqueleto.py, em cm): Foot=10, botas <26, Leg(joelho)=50, calca 28..78, saia/abas 48..106 (Aba=102..103),
// Hand=|X|=43.4 Z=99.4, ForeArm=|X|=31.6 Z=118.2, Spine=105, Neck=147, Head=156..180.
// Vento.xyz: fluxo de ar global em m/s (DKVento::Vetor() N/S/L/O - arrasto do movimento); VentoF: intensidade de Ki/furia/especial.
float z = Antes.z, ax = abs(Antes.x), r = length(Antes.xy);

// 1. Mascara anatomica: trava 100% cabeca/rosto, pescoco, peito nu, bracos/maos e botas/pes
float semTronco = 1.0 - smoothstep(105.0, 112.0, z);
float semMaos = 1.0 - smoothstep(27.0, 33.0, ax);
float semBotas = smoothstep(26.0, 34.0, z);
float casca = 0.55 + 0.45 * smoothstep(6.0, 15.0, r);

// Pano/saia vermelha drapeada na cintura (bainha mais solta) + calca branca larga
float saia = smoothstep(48.0, 60.0, z) * (1.0 - smoothstep(95.0, 107.0, z));
float calca = smoothstep(28.0, 42.0, z) * (1.0 - smoothstep(64.0, 78.0, z)) * 0.85;
float peso = saturate((saia * 1.08 + calca) * casca) * semTronco * semMaos * semBotas;

// 2. Vento global N/S/L/O (m/s -> intensidade normalizada) e curva de carga de Ki / furia
float3 posW = WSDemote(Lugar);
float3 vAr = Vento.xyz;
float vel = length(vAr);
float3 dir = vel > 0.01 ? vAr / vel : float3(1.0, 0.0, 0.0);

// DKVento::Vetor() varia de ~1.4 m/s (brisa) a ~9.2 m/s (rajada/tempestade)
float vSuave = smoothstep(0.0, 1.0, saturate(vel / 7.5));
float energia = saturate((VentoF - 0.15) / 1.45);
float kiCurva = smoothstep(0.05, 1.0, energia);
float kiBrusco = kiCurva * kiCurva;

// 3. Ondas do vento global sincronizadas com o capim e a capa
float freqVento = 2.0 + vSuave * 2.4;
float faseVento = dot(posW, dir) * 0.032 - T * freqVento;
float ondaVento = sin(faseVento + Antes.x * 0.085 + z * 0.045);
float ondaSec = sin(faseVento * 1.68 - Antes.y * 0.13 + z * 0.068) * 0.42;

// 4. Energia de Ki de baixo para cima (+Z) com turbulencia mais rapida e brusca (estilo Jump Force / Broly)
float faseSobe = z * 0.22 - T * (16.0 + kiCurva * 16.0);
float ondaKi1 = sin(faseSobe + Antes.x * 0.28 + posW.x * 0.07);
float ondaKi2 = sin(faseSobe * 1.93 - Antes.y * 0.36 - T * 8.5);
float ondaKi3 = sin(z * 0.41 - T * (29.0 + kiCurva * 18.0) + Antes.x * 0.45 - Antes.y * 0.31);
float chicote = ondaKi1 * 0.52 + ondaKi2 * 0.34 + ondaKi3 * 0.26;
float rajadaKi = 0.65 + 0.35 * sin(T * 23.0 + z * 0.19) * sin(T * 11.3 + Antes.x * 0.15);

float3 n = normalize(Face + float3(0.0, 0.0, 1e-4));

// Deslocamento pelo vento global N/S/L/O (~1.25x para sincronizar com coqueiros, grama e capa)
float ampVento = vSuave * 1.25 * (0.65 + 0.55 * saia + 0.35 * calca);
float3 movVento = dir * (vSuave * 1.25 * (0.95 + 0.65 * saia + 0.40 * calca) + (ondaVento * 0.55 + ondaSec * 0.30) * ampVento * 0.60)
                + n * ((ondaVento * 0.65 + ondaSec * 0.40) * ampVento * 0.55);

// Corrente ascendente intensa (+Z) + estalo/chicoteio rapido de alta frequencia na carga de Ki
float ampKi = kiCurva * (1.35 + 2.25 * kiBrusco) * rajadaKi;
float3 sobeAr = float3(0.0, 0.0, kiCurva * (1.20 + 2.40 * kiBrusco) * (0.45 + 0.55 * saia + 0.30 * calca) * (0.72 + 0.38 * sin(faseSobe * 0.85 + Antes.x * 0.22)));
float3 movKi = (n * (0.95 * chicote + 0.45 * kiBrusco) + dir * (0.35 * chicote)) * ampKi + sobeAr;

float3 desloc = movVento + movKi;

// Limite dinamico em cm: fluido no vento global (~3.0 cm), intenso e dramatico no Ki (~6.0 cm)
float limite = lerp(3.0, 6.0, kiCurva);
float mag = length(desloc);
if (mag > limite) desloc *= limite / mag;
float mBoca = smoothstep(150.2, 151.8, z) * (1.0 - smoothstep(153.6, 154.8, z)) * smoothstep(4.8, 6.4, Antes.y) * (1.0 - smoothstep(2.6, 4.5, ax));
float mRaiva = smoothstep(160.2, 161.0, z) * (1.0 - smoothstep(162.0, 162.8, z)) * smoothstep(6.0, 7.2, Antes.y) * (1.0 - smoothstep(1.2, 3.0, ax));
return desloc * peso + float3(0.0, 0.0, -1.3 * saturate(Boca) * mBoca - 0.35 * saturate(Raiva) * mRaiva);
