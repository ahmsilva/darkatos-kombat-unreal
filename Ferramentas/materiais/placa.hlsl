// lugar e giro de cada placa de chão partido. U1 = do meio dela até o ponto, U2.x = altura dele, U2.y e U3.x = sorteios; Giro = para onde a malha está virada. N = direção de fábrica do ponto
float3 p0 = WSDemote(Solto) * 0.01, v = float3(Giro.x * U1.x - Giro.y * U1.y, Giro.y * U1.x + Giro.x * U1.y, U2.x), giro = N; float2 meio = p0.xy - v.xy, sorte = float2(U2.y, U3.x); float topo = p0.z - U2.x;
float3 anda = RU.placa(meio, sorte, Buraco0, Buraco1, Buraco2, Buraco3, t, v, giro); Vai = (float3(meio, topo) + v + anda - p0) * 100;
