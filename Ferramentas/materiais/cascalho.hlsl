// cada pedacinho é um quadrado virado para a câmera; U0 = canto, U1.x = sorte
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / 6000, meio = p0 - float3(U0 * 0.02, 0); float q = U1.x; float3 p = meio * 60 * (1 + ex * (0.6 + q * 2.4)) + float3(U0, 0) * step(0.001, ex) * (0.5 + frac(q * 37) * 1.6) * 0.345; Vai = (p - p0 * 60).xzy * 100;
Mascara = abs(U0.x) + abs(U0.y) * (0.7 + q * 0.6) > 0.9 ? 0 : 1; return E.tela(lerp(float3(0.17, 0.1, 0.09), lerp(float3(1, 0.8, 0.35), float3(0.9, 0.22, 0.05), saturate(ex * 0.6)), step(0.6, frac(q * 13))));
