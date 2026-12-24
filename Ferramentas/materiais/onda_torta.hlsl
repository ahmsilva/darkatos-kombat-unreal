// a onda de choque empurra a imagem que está atrás dela. U1.y = força
float2 q = U0; float r = length(q), k = K.sv(0.6, 0.9, r) * (1 - K.sv(0.9, 1, r)), a = U1.y;
return -q / max(r, 0.01) * k * a * 0.026 * saturate((FundoCena - Fundo) / 25) * float2(1, -1);
