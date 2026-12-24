// mar: cor funda e rasa e espuma na beirada como no original; o brilho e o reflexo do céu são de verdade, pela luz do Unreal
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define ONDA(x) (RF((x) * 0.11 + T * float2(0.16, 0.09)) * 0.6 + RF((x).yx * 0.3 - T * float2(0.13, 0.2)) * 0.4)
#define MIUDA(x) (RF((x) * 0.9 + T * float2(-0.35, 0.22)) * 0.6 + RF((x).yx * 1.9 + T * float2(0.3, 0.41)) * 0.4)
float2 q = WSDemote(Lugar).xy * 0.01; float rr = length(q), w2 = RF(q.yx * 0.3 - T * float2(0.13, 0.2)), on = ONDA(q);
float3 cm = lerp(float3(0.012, 0.10, 0.17), float3(0.04, 0.27, 0.33), (1 - K.sv(100, 150, rr)) * 0.9 + on * 0.2);
float es = K.sv(0, 1, 1 - abs(rr - 103.5 - sin(T * 0.7) * 0.8 - (w2 - 0.5) * 6) / 2.4) * K.sv(0.3, 0.62, RF(q * 0.9 + T * 0.12));
float longe = saturate(1 - Fundo / 45000), d = 0.35; // ao longe a onda miúda some, senão a água cintila
float2 g = float2(ONDA(q + float2(d, 0)) - ONDA(q - float2(d, 0)), ONDA(q + float2(0, d)) - ONDA(q - float2(0, d))) * 1.5 + float2(MIUDA(q + float2(0.12, 0)) - MIUDA(q - float2(0.12, 0)), MIUDA(q + float2(0, 0.12)) - MIUDA(q - float2(0, 0.12))) * 0.35 * longe;
Normal = normalize(float3(-g * (0.35 + 0.65 * longe), 1));
Aspereza = lerp(lerp(0.22, 0.08, longe), 0.85, es * 0.85);
#undef MIUDA
#undef ONDA
#undef RF
return lerp(cm, float3(0.85, 0.9, 0.92), es * 0.85);
