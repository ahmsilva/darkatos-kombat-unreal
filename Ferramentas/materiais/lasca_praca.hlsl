// Os pedaços soltos da Praça Sete (DKDestrocos.cpp e DKEfeitos.cpp): concreto, asfalto ou tijolo, cada um com a foto, o relevo e a aspereza do que ele é. ANTES define p (metros) e n, com y para cima
// Tipo.x: 0 concreto, 1 asfalto, 2 tijolo; o que passa do inteiro, de 0 a 0,4, é a fuligem que o fogo deixou. Calor = cor vezes força do que ainda arde: só no fundo das frestas, e no asfalto quase nada
#define TRI(t, s, e) (K.foto(t, s, p.zy * (e)) * w.x + K.foto(t, s, p.xz * (e)) * w.y + K.foto(t, s, p.xy * (e)) * w.z)
float3 w = pow(abs(n), 5); w /= w.x + w.y + w.z; float tipo = floor(Tipo.x + 0.05), asfalto = tipo > 0.5 && tipo < 1.5 ? 1 : 0, mancha = tR.Sample(tRSampler, float2(p.x + p.z * 0.7, p.y + p.z * 0.4) * 0.05).r;
float3 pedra = TRI(tA, tASampler, 0.8).rgb * Tinta * (tipo > 1.5 ? float3(0.95, 0.42, 0.27) : float3(1, 1, 1)) * (0.95 + 0.75 * mancha), brita = TRI(tF, tFSampler, 0.5).rgb * 4 * float3(0.068, 0.067, 0.066) * (0.75 + 0.5 * mancha);
float3 arm = TRI(tAr, tArSampler, 0.8).rgb; float4 fx = K.foto(tFn, tFnSampler, p.zy * 0.5), fy = K.foto(tFn, tFnSampler, p.xz * 0.5), fz = K.foto(tFn, tFnSampler, p.xy * 0.5), fa = fx * w.x + fy * w.y + fz * w.z;
float2 gx = lerp(K.foto(tAn, tAnSampler, p.zy * 0.8).xy, fx.xy, asfalto) * 2 - 1, gy = lerp(K.foto(tAn, tAnSampler, p.xz * 0.8).xy, fy.xy, asfalto) * 2 - 1, gz = lerp(K.foto(tAn, tAnSampler, p.xy * 0.8).xy, fz.xy, asfalto) * 2 - 1;
Normal = normalize(n + float3(gy.x * w.y + gz.x * w.z, gx.y * w.x + gz.y * w.z, gx.x * w.x + gy.y * w.y) * 1.4).xzy;
float fresta = lerp(arm.r, saturate(fa.w * 1.25), asfalto), calor = max(Calor.x, max(Calor.y, Calor.z)), arde = saturate(calor * 0.3), fuligem = saturate(max((Tipo.x - tipo) * 2.5, arde)) * (0.45 + 0.55 * K.sv(0.30, 0.62, mancha + (0.55 - fresta) * 0.5));
float3 cor = lerp(lerp(pedra, brita, asfalto), 0.012 + 0.016 * fresta, fuligem * 0.9); Oclusao = saturate(0.25 + fresta); Aspereza = lerp(lerp(arm.g, fa.z, asfalto), 0.96, fuligem);
float funda = lerp(lerp(0.20, 0.42, arde), lerp(0.05, 0.24, arde), asfalto); Fogo = Calor * K.sv(funda, funda - 0.14, fresta) * lerp(0.9, 0.3, asfalto) * arde; // apaga de fora para dentro
#undef TRI
return saturate(cor);
