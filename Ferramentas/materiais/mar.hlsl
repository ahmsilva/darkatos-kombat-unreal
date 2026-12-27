// mar AAA: ruído procedural multi-oitava, normais nítidas, rugosidade baixa (0.03..0.10) para reflexo planar espelhado e dispersão solar nas cristas
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define ONDA(x) (RF((x) * 0.11 + T * float2(0.16, 0.09)) * 0.52 + RF((x).yx * 0.28 - T * float2(0.13, 0.2)) * 0.33 + K.rn((x) * 0.065 + T * float2(0.07, -0.05)) * 0.15)
#define MIUDA(x) (RF((x) * 0.9 + T * float2(-0.35, 0.22)) * 0.50 + RF((x).yx * 1.9 + T * float2(0.3, 0.41)) * 0.30 + K.rn((x) * 2.8 - T * float2(0.45, 0.31)) * 0.20)
float2 q = WSDemote(Lugar).xy * 0.01; float rr = length(q), w2 = RF(q.yx * 0.3 - T * float2(0.13, 0.2)), on = ONDA(q);
float rasa = 1 - K.sv(100, 155, rr);
float3 cm = lerp(float3(0.010, 0.095, 0.175), float3(0.038, 0.285, 0.345), rasa * 0.9 + on * 0.22);
float es = K.sv(0, 1, 1 - abs(rr - 103.5 - sin(T * 0.7) * 0.8 - (w2 - 0.5) * 6) / 2.4) * K.sv(0.28, 0.62, RF(q * 0.9 + T * 0.12));
float longe = saturate(1 - Fundo / 45000), d = 0.35; // ao longe a onda miúda some, senão a água cintila
float2 g = float2(ONDA(q + float2(d, 0)) - ONDA(q - float2(d, 0)), ONDA(q + float2(0, d)) - ONDA(q - float2(0, d))) * 1.55
	+ float2(MIUDA(q + float2(0.11, 0)) - MIUDA(q - float2(0.11, 0)), MIUDA(q + float2(0, 0.11)) - MIUDA(q - float2(0, 0.11))) * 0.42 * longe;
Normal = normalize(float3(-g * (0.32 + 0.68 * longe), 1));
// Dispersão solar turquesa nas cristas das ondas viradas para o sol
float crista = K.sv(0.48, 0.84, on) * saturate(dot(Normal, normalize(float3(0.55, 0.42, 0.72))));
cm += float3(0.025, 0.145, 0.155) * crista * (0.45 + 0.55 * rasa);
float aspAgua = lerp(0.032, 0.095, saturate(length(g) * 0.55 + (1 - longe) * 0.40));
Aspereza = lerp(aspAgua, 0.85, es * 0.88);
#undef MIUDA
#undef ONDA
#undef RF
return lerp(cm, float3(0.88, 0.93, 0.95), es * 0.85);
