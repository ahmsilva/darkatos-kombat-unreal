// o cabelo do Dedos: cada fita (animar/corpo/dedos/cabelo.py) vira uma mecha de fios, desenhada aqui. U0 = de lado a lado e da raiz à ponta; U1 = sorteio da fita e quanto ela está por fora das outras
// Cobre: a geada; Sombra: o chefão da torre; Grisalho: o Soberano, mais dos lados
float ao = saturate(U1.y), v = saturate(U0.y), passo = max(fwidth(U0.x), 1e-4), fios = 22;
float anda = (K.rn(float2(U1.x * 71, v * 3.1)) - 0.5) * 0.10 * v, x = (U0.x + anda) * fios + U1.x * 91, id = floor(x), h = K.hh(float2(id, U1.x * 517 + 3)), h2 = K.hh(float2(id + 31, U1.x * 211)), borda = abs(U0.x * 2 - 1);
float fim = 0.62 + 0.38 * h, grosso = lerp(0.98, 0.30, K.sv(0.25, 1, v / fim)) * lerp(1, 0.55, borda * borda), meio = abs(frac(x) - 0.5) * 2, larg = passo * fios * 2; // cada fio nasce e acaba num lugar, e afina até a ponta
float fio = saturate((grosso - meio) / max(larg, 0.12) + 0.5), media = grosso * 0.92, perto = 1 - K.sv(0.5, 1.6, larg); // de longe não cabem fios num ponto da tela: vale a média deles
float cobre = lerp(media, fio, perto) * step(v, fim) * step(0.16 * h2, v) * K.sv(1.0, 0.86, borda * (0.75 + 0.35 * h2));
float ruido = frac(52.9829189 * frac(dot(Pixel + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715)))); Mascara = cobre - lerp(0.12, 0.88, ruido) + 0.333; // a transparência é um chuvisco que o antisserrilhado junta
float3 cor = lerp(float3(0.017, 0.0078, 0.0036), float3(0.092, 0.043, 0.019), h * h * 0.75 + 0.25 * K.hh(float2(U1.x * 97, 5))); cor *= lerp(0.60, 1.20, K.sv(0, 0.55, v));
float grisalho = Grisalho * step(lerp(0.12, 0.66, K.sv(170.5, 175.5, Antes.z)), h2 * 0.65 + 0.35 * K.hh(float2(U1.x * 131, 9))); // prata nos lados e na costeleta, mechas soltas no topo
cor = lerp(cor, float3(0.40, 0.385, 0.37) * (0.65 + 0.5 * h), grisalho);
float funda = lerp(0.16, 1, pow(ao, 1.3)) * lerp(0.55, 1, K.sv(0, 0.35, v)); cor *= lerp(lerp(0.35, 0.55, grisalho), 1.15, funda); // entre as mechas é escuro
cor = lerp(cor, float3(0.62, 0.72, 0.80), saturate(Cobre) * lerp(0.35, 0.85, h) * K.sv(0.1, 0.7, ao)); cor = lerp(cor, 0.003, Sombra);
Aspereza = lerp(lerp(0.22, 0.36, h), 0.62, Cobre); Oclusao = funda; Espelho = 0.85 * funda * (1 - 0.8 * Sombra); Espalha = 0.35;
Relevo = normalize(float3((h - 0.5) * 0.35, 1, (h2 - 0.5) * 0.30)); // no cabelo do Unreal esta é a direção do fio, não a frente da superfície
return cor;
