// O que sai do sol para fora do disco: labaredas e arcos das fotos da SDO (T_Sol_Borda), e por cima deles os raios compridos da coroa. b = distância ao meio, em raios do sol: 1 é a beira
float3 o = (WSDemote(Olho) - WSDemote(Centro)).xzy / (5500 * tam), v = normalize((WSDemote(Lugar) - WSDemote(Centro)).xzy / (5500 * tam) - o), m = o - v * dot(o, v); float b = length(m), alto = max(0, b - 1); float2 g = normalize(m.xy + 1e-5);
float balanco = (E.fb(float3(g * 3.5, t * 0.16)) - 0.5) * 0.22 * alto * 3, giro = atan2(g.x, g.y) / 6.28318 + balanco * 0.12, sobe = b - 0.012 * sin(t * 0.7 + g.x * 9) * alto * 8;
float2 uv = float2(giro, 1 - (sobe - 0.98) / 0.29), dx = ddx(uv), dy = ddy(uv); dx.x -= round(dx.x); dy.x -= round(dy.x); float2 x = tB.SampleGrad(tBSampler, float2(uv.x, clamp(uv.y, 0.004, 0.996)), dx, dy).rg * K.sv(1.27, 1.12, b);
float bafo = E.fb(float3(g * 2.2, t * 0.09)), torce = E.fb(float3(m.xy * 1.6, t * 0.05)) - 0.5, raios = K.sv(0.2, 0.85, E.n3(float3(E.gira(float3(g, 0), float3(0, 0, 1), torce * 0.5).xy * 5, t * 0.05 + 4)) * 0.65 + E.n3(float3(E.gira(float3(g, 0), float3(0, 0, 1), torce * 0.7).xy * 13, t * 0.07)) * 0.35), morre = pow(saturate(1 - apaga), 1.4);
float3 c = float3(1, 0.2, 0.035) * pow(x.r, 1.35) * 5 + float3(1, 0.56, 0.2) * pow(x.g, 1.5) * 2.6; // labareda vermelha, arco dourado
c += float3(1, 0.42, 0.11) * (exp(-alto / 0.018) * 1.1 + exp(-alto / (0.1 + 0.2 * bafo)) * 0.36) + float3(1, 0.4, 0.13) * exp(-alto / (0.2 + 0.7 * bafo * bafo)) * (0.3 + raios) * 0.2;
float casca = (b - 1 - desde * 0.62) / (0.03 + desde * 0.05); c += float3(1, 0.5, 0.2) * step(0.0005, desde) * exp(-casca * casca) * exp(-desde * 1.15) * 0.4 * (0.35 + raios); // o tranco do golpe abre uma casca de gás
c = c * morre + float3(1, 0.16, 0.03) * (exp(-alto / 0.03) * 0.16 + exp(-alto / 0.2) * 0.035) * apaga; c *= K.sv(2.85, 1.7, b);
c = lerp(c, c.yxz * float3(0.4, 1.5, 1), verde); Alfa = saturate(dot(c, 0.33)) * 0.55; return c;
