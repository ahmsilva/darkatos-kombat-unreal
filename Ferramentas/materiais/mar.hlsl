// mar com profundidade: por baixo da superfície existe o fundo de areia de SM_Chao. O olhar entra na água, entorta, anda até o fundo e volta, e a água come primeiro o vermelho, depois o verde: areia clara na beira, turquesa no raso, azul escuro no fundo. Ondas de ruído em várias escalas; a aspereza baixa segura o reflexo planar
#define RF(x) tR.Sample(tRSampler, (x) * 0.03125).r
#define ONDA(x) (RF((x) * 0.11 + T * float2(0.16, 0.09)) * 0.52 + RF((x).yx * 0.28 - T * float2(0.13, 0.2)) * 0.33 + K.rn((x) * 0.065 + T * float2(0.07, -0.05)) * 0.15)
#define MIUDA(x) (RF((x) * 0.9 + T * float2(-0.35, 0.22)) * 0.50 + RF((x).yx * 1.9 + T * float2(0.3, 0.41)) * 0.30 + K.rn((x) * 2.8 - T * float2(0.45, 0.31)) * 0.20)
#define FUNDURA(x) (clamp((length(x) - 97) * 0.75 - 4, 0.02, 10) + 26 * K.sv(135, 520, length(x))) // metros de água: a rampa e o piso de SM_Chao e, para longe da ilha, o mar aberto
float2 q = WSDemote(Lugar).xy * 0.01; float rr = length(q), w2 = RF(q.yx * 0.3 - T * float2(0.13, 0.2)), on = ONDA(q);
float es = K.sv(0, 1, 1 - abs(rr - 103.0 - sin(T * 0.7) * 0.8 - (w2 - 0.5) * 6) / 2.4) * K.sv(0.28, 0.62, RF(q * 0.9 + T * 0.12));
float longe = saturate(1 - Fundo / 45000), d = 0.35; // ao longe a onda miúda some, senão a água cintila
float2 g = float2(ONDA(q + float2(d, 0)) - ONDA(q - float2(d, 0)), ONDA(q + float2(0, d)) - ONDA(q - float2(0, d))) * 1.55
	+ float2(MIUDA(q + float2(0.11, 0)) - MIUDA(q - float2(0.11, 0)), MIUDA(q + float2(0, 0.11)) - MIUDA(q - float2(0, 0.11))) * 0.42 * longe;
Normal = normalize(float3(-g * (0.32 + 0.68 * longe), 1));
// o caminho do olhar dentro da água
float3 sol = normalize(RumoSol), entra = -normalize(Olhar), r = refract(entra, normalize(float3(-g * 0.55, 1)), 0.75); float desce = max(-r.z, 0.3), anda = FUNDURA(q) / desce;
float2 pe = q + r.xy * anda; anda = 0.5 * (anda + FUNDURA(pe) / desce); pe = q + r.xy * anda; float funda = FUNDURA(pe), agua = anda + funda * 1.25; // ida do olhar e descida do sol
// o fundo: a mesma areia da praia, com a rede de luz que as ondas desenham
float3 areia = lerp(K.foto(tT, tTSampler, pe * 0.21).rgb, K.foto(tT, tTSampler, pe.yx * 0.057 + 0.6).rgb, 0.4) * float3(1.28, 1.22, 1.08) * 0.92 + 0.05;
float2 c1 = pe * 0.42 + T * float2(0.055, 0.032), c2 = pe.yx * 0.57 - T * float2(0.041, 0.060); float rede = (1 - abs(RF(c1 * 6) + RF(c1 * 11 + 4) * 0.5 - 0.75) * 5) * 0.5 + (1 - abs(RF(c2 * 7 + 9) + RF(c2 * 13) * 0.5 - 0.75) * 5) * 0.5;
areia *= 1 + (pow(saturate(rede), 2) * 1.5 - 0.22) * K.sv(0.05, 0.7, funda) * exp(-funda * 0.28) * longe;
float3 passa = exp(-agua * float3(0.42, 0.075, 0.055)), turva = 1 - exp(-agua * float3(0.10, 0.105, 0.115));
float3 cm = areia * passa * 0.80 + lerp(float3(0.020, 0.190, 0.215), float3(0.006, 0.062, 0.115), K.sv(3, 16, agua)) * turva;
// contra o sol, a crista fina acende em turquesa
float crista = K.sv(0.48, 0.84, on) * (0.35 * saturate(dot(Normal, sol)) + 0.9 * pow(saturate(dot(normalize(entra.xy + 1e-4), sol.xy / max(length(sol.xy), 1e-3))), 3));
cm += float3(0.025, 0.150, 0.150) * crista * (0.35 + 0.65 * K.sv(12, 2, funda));
float aspAgua = lerp(0.032, 0.095, saturate(length(g) * 0.55 + (1 - longe) * 0.40));
Aspereza = lerp(aspAgua, 0.85, es * 0.88);
#undef FUNDURA
#undef MIUDA
#undef ONDA
#undef RF
return lerp(cm, float3(0.88, 0.93, 0.95), es * 0.85);
