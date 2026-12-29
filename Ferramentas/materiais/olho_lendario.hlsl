// o globo do olho do Raff Lendário (Ferramentas/animar/corpo/lendario/13_rosto.py): branco inteiro, sem íris nem pupila, com um pulso de verde que nunca se repete igual.
// U0 = lugar no olho, a partir do meio; U1 = quantos cm faltam até a pálpebra de cima e a de baixo. Poder = quanta energia ele solta: 0 parado, 1 no grito da transformação. Luz = o mesmo dos outros olhos, só no menu
float longe = abs(U0.x) / 2.9;
float sombra = lerp(0.34, 1, K.sv(-0.02, 0.26, U1.x)) * lerp(0.66, 1, K.sv(-0.02, 0.12, U1.y)) * lerp(0.62, 1, K.sv(1.05, 0.72, longe)); // a pálpebra e os cantos escurecem o globo
float bate = pow(0.5 + 0.5 * sin(T * 2.3), 5), falha = K.rn(float2(T * 5.1, 7.3)) * K.rn(float2(T * 1.7, 31.7)); // a batida lenta e a faísca curta por cima
float pulso = saturate(bate * 0.75 + falha * 0.9);
float nuvem = K.rn(float2(U0.x * 1.6 + T * 0.5, U0.y * 2.2 - T * 0.9)); // o verde corre por dentro do branco, em vez de piscar inteiro
float verde = saturate((0.06 + pulso * (0.34 + 0.66 * Poder)) * lerp(0.55, 1.35, nuvem) + 0.25 * Poder * K.sv(0.45, 1.0, longe));
float3 cor = lerp(float3(0.78, 0.80, 0.76), float3(0.30, 0.74, 0.26), verde * 0.75) * sombra;
Aspereza = 0.12; Oclusao = sombra; Relevo = float3(0, 0, 1);
Brilho = lerp(float3(0.42, 0.47, 0.41), float3(0.16, 1.15, 0.13), verde) * (1 + 0.5 * pulso + 1.9 * Poder) * lerp(0.55, 1, sombra) * (1 + 0.4 * Luz);
return cor;
