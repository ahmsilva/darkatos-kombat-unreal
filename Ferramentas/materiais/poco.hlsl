// paredes e fundo do chão aberto: terra em cima, rocha embaixo e a brasa que sobe do fundo. U0 = do meio para a borda e onde no corte | U1 = para que lado do eixo
float3 P = RU.poco(U0.x, U0.y, U1, Buraco0, Buraco1, Buraco3); Vai = P * 100 - WSDemote(Solto);
float3 cor = 0;
#if !VERTEXSHADER // as fotos só podem ser lidas no ponto da tela
float sg = 0.035, co = cos(sg), si = sin(sg); float3 A = RU.poco(U0.x + 0.012, U0.y, U1, Buraco0, Buraco1, Buraco3), B = RU.poco(U0.x, U0.y, float2(U1.x * co - U1.y * si, U1.x * si + U1.y * co), Buraco0, Buraco1, Buraco3);
float3 n = normalize(cross(A - P, B - P) + float3(0, 0, 1e-6)); float2 fora = A.xy - P.xy; fora /= max(length(fora), 1e-4); if (dot(n, float3(-fora * 0.6, 1)) < 0) n = -n;
#define TRI(t, s, q) (t.Sample(s, (q).yz) * w.x + t.Sample(s, (q).xz) * w.y + t.Sample(s, (q).xy) * w.z)
float3 w = pow(abs(n), 4); w /= w.x + w.y + w.z; float3 q = P * 0.3; float mancha = RU.fb(P * 0.8 + Buraco1.w), prof = saturate((-P.z - 0.4) / max(Buraco1.z, 1)), piso = 1 - K.sv(0.17, 0.26, U0.x + (mancha - 0.5) * 0.07);
float terra = K.sv(-1.8, -0.5, P.z + (mancha - 0.5) * 1.6); float2 rio = P.xy * 0.19 + float2(t * 0.012, t * 0.008) + (mancha - 0.5) * 0.12;
float3 rocha = TRI(tA, tASampler, q).rgb * 0.7, solo = TRI(tT, tTSampler, q * 0.8).rgb * 0.5, crosta = tL.Sample(tLSampler, rio).b * float3(1.05, 0.95, 0.88);
cor = lerp(lerp(rocha, solo, terra), crosta * 0.8, piso * saturate(Calor * 2));
float3 nx = tAn.Sample(tAnSampler, q.yz).xyz * 2 - 1, ny = tAn.Sample(tAnSampler, q.xz).xyz * 2 - 1, nz = tAn.Sample(tAnSampler, q.xy).xyz * 2 - 1;
Normal = normalize(n + (float3(0, nx.xy) * w.x + float3(ny.x, 0, ny.y) * w.y + float3(nz.xy, 0) * w.z) * 1.2);
float2 ar = TRI(tAr, tArSampler, q).rg; Aspereza = ar.y; Oclusao = saturate(ar.x * 1.5 - 0.4) * lerp(1, 0.4, sqrt(prof)) * (1 - 0.35 * K.sv(0.78, 0.86, U0.x));

// quanto mais fundo mais quente: primeiro acendem as frestas, depois a parede inteira, e no fim ela embranquece
float quente = Calor * lerp(0.3, 1, prof), veio = max(TRI(tLe, tLeSampler, P * 0.23).r, pow(1 - abs(2 * RU.n3(P * float3(0.9, 0.9, 0.55) + Buraco1.w) - 1), 7) * 0.95);
float h = saturate((veio - (1 - quente)) / 0.4) * (0.3 + 0.6 * quente); h = max(h, K.sv(0.7, 1.3, quente * (0.8 + 0.5 * mancha)) * 0.95);
float onda = tLe.Sample(tLeSampler, rio + float2(0.03, -0.02) * sin(t * 0.4)).r; h = lerp(h, saturate(0.3 + 0.25 * quente + 0.6 * onda) * saturate(Calor * 1.7), piso);
h *= 0.96 + 0.04 * sin(t * 5 + mancha * 20); float raio = lerp(1, RU.pisca(t, floor(mancha * 9) / 9), Eletrico * 0.8);
Brilho = RU.arde(h, Cor, Quente) * raio;
cor *= lerp(1, 0.3, saturate(quente * 1.3)); // chamuscada
float vidro = Vidro * saturate(quente * 2.5 + 0.35) * (1 - 0.6 * terra); cor = lerp(cor, cor * 0.12 + 0.003, vidro); Aspereza = lerp(lerp(Aspereza, 0.45, piso * saturate(Calor * 2)), 0.12 + 0.2 * mancha, vidro);
#undef TRI
#endif
return saturate(cor);
