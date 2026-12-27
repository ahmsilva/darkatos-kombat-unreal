// caco de gelo: a posição e a face de fábrica vêm nas UVs, como nas lascas de pedra. Quem.x = tamanho em metros, Quem.y = sorteio
float3 p = float3(U0, U1.x) * max(Quem.x, 0.03) * 2.2 + Quem.y * 0.37, w = pow(abs(normalize(float3(U1.y, U2))), 4); w /= w.x + w.y + w.z;
float3 s = tG.Sample(tGSampler, p.yz).rgb * w.x + tG.Sample(tGSampler, p.xz).rgb * w.y + tG.Sample(tGSampler, p.xy).rgb * w.z; float olha = saturate(dot(normalize(Face), normalize(Olhar))), branco = saturate(s.r * 0.9 + s.g * 0.5 + 0.55 * pow(1 - olha, 2));
Aspereza = lerp(0.08, 0.4, branco); Brilho = float3(0.05, 0.11, 0.14) * (0.35 + 0.65 * olha); // a luz atravessa e acende o miolo
return lerp(float3(0.24, 0.42, 0.5), float3(0.86, 0.93, 0.96), branco);
