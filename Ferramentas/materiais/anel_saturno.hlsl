// o anel de Saturno: o risco da foto, do meio para fora, com a sombra do planeta em cima e grãos de gelo de perto. raio 1 = a beira do planeta; a chapa vai até 2,35
float rr = length(UV) * 2.35, u = (rr - 1.157) / 1.183; float4 s = tA.Sample(tASampler, float2(clamp(u, 0.002, 0.998), 0.5)); float3 p = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy * rr, L = normalize(float3(-0.8, 0.3, 0.52));
float lado = dot(p, L), luz = lado < 0 ? K.sv(0.95, 1.04, length(p - L * lado)) : 1, grao = 0.72 + 0.4 * E.n3(p * 190) + 0.28 * E.n3(p * 610); float a = s.a * K.sv(1.22, 1.26, rr) * (1 - K.sv(2.262, 2.278, rr));
float3 c = pow(max(s.rgb, 0), 0.8) * float3(1, 0.93, 0.82) * (0.02 + 1.25 * luz) * grao; float3 d = p - bola * 3; c += (s.rgb + 0.2) * float3(0.05, 1, 0.08) * luzBola * 2.5 / (0.6 + dot(d, d));
Alfa = saturate(a * (0.9 + 0.2 * grao)); return min(c, 9) * Alfa;
