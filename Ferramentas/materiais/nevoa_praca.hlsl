// o ar da Praça Sete de noite: neblina rente ao asfalto, a poeira fina que mostra os feixes dos postes e as nuvens de pó da destruição. Preenche a névoa volumétrica: Extincao = quanto de luz ela barra por metro, Brilho = luz própria por metro.
// Praca = o meio da neblina, em metros: ela vai com a luta (ADKArena::Atualizar), mas o desenho dela fica parado no mundo. Poeira0 a Poeira3 = lugar, em metros, e força de cada nuvem de pó (DKArena.cpp), que cresce e se espalha enquanto a força cai
#define RF(x) tR.SampleLevel(tRSampler, x, 2).r
float3 p = WSDemote(Lugar) * 0.01; float2 q = p.xy; float alto = max(p.z, 0), borda = 1 - K.sv(105, 138, length(q - Praca.xy));
float n = RF(q * 0.017 + T * float2(0.006, 0.0035)) * 0.6 + RF(q.yx * 0.043 + alto * float2(0.02, 0.013) - T * float2(0.008, 0.011)) * 0.4, banco = K.sv(0.36, 0.64, n);
float d = 0.0040 * (0.30 + 1.4 * banco) * exp(-alto / 3.2) * (1 + 1.2 * Fogo), fino = RF(q * 0.041 + alto * float2(0.031, 0.022) + T * float2(0.0045, -0.003)) * 0.6 + RF(float2(q.x - q.y, alto * 1.9) * 0.063 - T * 0.005) * 0.4;
d += 0.0026 * (0.35 + 1.4 * K.sv(0.32, 0.70, fino)) * exp(-alto / 16); // mais densa que a da ilha: é ar de cidade
float po = 0; float4 ps[4] = { Poeira0, Poeira1, Poeira2, Poeira3 };
for (int i = 0; i < 4; i++) { float3 e = (p - ps[i].xyz) * float3(1, 1, 1.35); float raio = 5.5 + 5 * saturate(1 - ps[i].w); po += saturate(ps[i].w) * saturate(1 - dot(e, e) / (raio * raio)) * saturate(0.25 + 1.8 * (RF(q * 0.06 + float2(i * 0.31, alto * 0.05 - T * 0.03)) - 0.2)); }
d = (d + 0.085 * po) * borda; Extincao = d; float3 longe = p - OndeFogo; Brilho = CorFogo * Fogo * 0.045 * exp(-dot(longe, longe) / 256) * (0.45 + 0.9 * banco) * borda;
#undef RF
return lerp(lerp(lerp(float3(0.86, 0.90, 0.95), float3(0.72, 0.69, 0.64), saturate(po * 2)), float3(0.42, 0.34, 0.72), Tempestade), CorFogo * 0.88 + 0.07, Fogo * 0.8);
