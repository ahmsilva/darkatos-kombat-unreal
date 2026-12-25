// névoa baixa sobre a ilha, em bancos que andam com o vento. Preenche a névoa volumétrica: Extincao = quanto de luz ela barra por metro, Brilho = luz própria por metro
#define RF(x) tR.SampleLevel(tRSampler, x, 2).r
float3 p = WSDemote(Lugar) * 0.01; float2 q = p.xy; float alto = max(p.z, 0);
float n = RF(q * 0.017 + T * float2(0.006, 0.0035)) * 0.6 + RF(q.yx * 0.043 + alto * float2(0.02, 0.013) - T * float2(0.008, 0.011)) * 0.4;
float banco = K.sv(0.36, 0.64, n), borda = 1 - K.sv(95, 132, length(q));
float d = 0.0035 * (0.35 + 1.3 * banco) * exp(-alto / 4) * borda * (1 + 1.2 * Fogo);
Extincao = d;
float3 longe = p - OndeFogo; // metros
Brilho = CorFogo * Fogo * 0.045 * exp(-dot(longe, longe) / 256) * (0.45 + 0.9 * banco);
#undef RF
return lerp(lerp(float3(0.86, 0.90, 0.95), float3(0.42, 0.34, 0.72), Tempestade), CorFogo * 0.88 + 0.07, Fogo * 0.8);
