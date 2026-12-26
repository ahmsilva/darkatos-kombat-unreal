// empurra a imagem que está atrás; o corpo, na frente, quase não treme
float p = sin(c * 31 - vai * v * 40 + (b - 0.5) * 17), treme = 0.72 + 0.28 * sin(U2.x * 67 + a * 25), f = (K.ru(tN, tNSampler, float2(g * 9, c * 0.06 + v * 0.42)).r - 0.5) * dentro; // f: no ar, a imagem também escorre para o corpo
float2 d = q / max(r, 0.01), lado = float2(-d.y, d.x), e = d * (o * 0.6 + p * 0.4) * m * treme + lado * ((b - 0.5) * 0.7 + f * 1.3);
return e * veu * min(0.013, 0.05 / max(U4.y, 1.5)) * lerp(0.2, 1, saturate((FundoCena - Fundo) / 50)) * float2(1, -1);
