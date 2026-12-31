// os lados e a barriga das placas: terra arrancada, em brasa onde estava perto do corte. Asfalto = 1 na Praça Sete: em cima, a capa preta e a base de brita
float3 cor = 0;
#if !VERTEXSHADER
#define TRI(t, s, q) (t.Sample(s, (q).yz) * w.x + t.Sample(s, (q).xz) * w.y + t.Sample(s, (q).xy) * w.z)
float3 n = normalize(N), w = pow(abs(n), 4); w /= w.x + w.y + w.z; float3 q = float3(p0.xy, U2.x + meio.x * 0.3); // a foto fica presa à placa
float mancha = RU.fb(q * 1.6), fundo = K.sv(-0.05, -0.55, U2.x + (mancha - 0.5) * 0.3); cor = lerp(TRI(tT, tTSampler, q * 0.35).rgb * 0.5, TRI(tA, tASampler, q * 0.3).rgb * 0.6, fundo);
if (Asfalto > 0.5) { float corte = U2.x + (mancha - 0.5) * 0.10, brita = saturate(dot(TRI(tA, tASampler, q * 1.7).rgb, 0.45)); cor = lerp(cor, lerp(brita * float3(0.42, 0.40, 0.37), brita * float3(0.17, 0.168, 0.165) + 0.010, K.sv(-0.15, -0.12, corte)), K.sv(-0.50, -0.40, corte)); }
float3 nx = tTn.Sample(tTnSampler, q.yz * 0.35).xyz * 2 - 1, ny = tTn.Sample(tTnSampler, q.xz * 0.35).xyz * 2 - 1, nz = tTn.Sample(tTnSampler, q.xy * 0.35).xyz * 2 - 1;
float3 fino = normalize(n + (float3(0, nx.xy) * w.x + float3(ny.x, 0, ny.y) * w.y + float3(nz.xy, 0) * w.z) * 1.2), v2 = 0; RU.placa(meio, sorte, Buraco0, Buraco1, Buraco2, Buraco3, t, v2, fino); Normal = fino;
Aspereza = lerp(0.95, 0.82, fundo); Oclusao = lerp(1, 0.55, fundo);
float4 d = RU.longe(meio, Buraco0); float perto = exp(-max(0, d.z - RU.beira(d, Buraco0, Buraco1, Buraco3).x) / 3), quente = Calor * perto * lerp(0.35, 1, fundo), veio = max(TRI(tLe, tLeSampler, q * 0.4).r, pow(1 - abs(2 * RU.n3(q * 2.3) - 1), 6));
float h = saturate((veio - (1 - quente * 1.15)) / 0.45) * (0.3 + 0.5 * quente); h = max(h, K.sv(0.75, 1.2, quente * (0.85 + 0.4 * mancha)) * 0.6);
Brilho = RU.arde(h, Cor, Quente) * lerp(1, RU.pisca(t, U3.x), Eletrico);
cor *= lerp(1, 0.35, saturate(quente * 1.4)); float vidro = Vidro * saturate(quente * 2); cor = lerp(cor, cor * 0.12 + 0.003, vidro); Aspereza = lerp(Aspereza, 0.2 + 0.2 * mancha, vidro);
#undef TRI
#endif
return saturate(cor);
