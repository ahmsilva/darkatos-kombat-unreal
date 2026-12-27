// o mar virou lava: placas de crosta preta à deriva, com as emendas acesas
float2 q = WSDemote(Lugar).xy * 0.01, vai = float2(T * 0.10, T * 0.06); float rr = length(q), perto = saturate(1.0 - Fundo / 42000.0); float2 torto = float2(FM.fb(q * 0.05 + T * 0.004), FM.fb(q * 0.05 + 31.7)) - 0.5;
float4 A = FM.placa((q + vai + torto * 16.0) * 0.045); float dA = A.x / 0.045, mancha = FM.fb(q * 0.012 + 5.0 + T * 0.002), aberto = K.sv(0.46, 0.62, mancha);
float emenda = 1.0 - K.sv(0.3, 1.4 + 3.0 * aberto, dA), pele = FM.pele((q + vai) * 0.35 + torto * 4.0, T), crosta = FM.fb((q + vai) * 0.45 + A.w * 9.0);
float h = max(emenda * (0.40 + 0.55 * pele), aberto * pele * 0.75); h = max(h, K.sv(0.60, 0.74, crosta) * 0.42); h = lerp(h * 0.75 + 0.05, h, perto);
Brilho = FM.arde(h) + float3(0.45, 0.035, 0.004) * 0.12 + FM.plasma(emenda * emenda * (0.35 + 0.65 * pele) * (0.45 + 0.55 * aberto)) * 0.45 * perto;
Normal = normalize(float3((float2(K.rn(q * 0.5 + vai), K.rn(q * 0.5 + 8.0 + vai)) - 0.5) * 0.9 * perto + A.yz * emenda * 0.4, 1.0)); Aspereza = 0.75;
return lerp(float3(0.045, 0.036, 0.033) * (0.6 + 0.8 * crosta), float3(0.02, 0.01, 0.008), saturate(h * 1.5));
