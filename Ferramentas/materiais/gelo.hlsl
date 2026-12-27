// bloco de gelo em volta de quem congelou: a face reflete, por dentro há trincas e bolhas em três profundidades, e quanto mais grosso o caminho da luz mais azul ela sai. Nasce, de 0 a 1, faz o gelo subir pelo corpo
// tG = trincas, bolhas e ondulação; tGn = relevo da face; tF = geada (Ferramentas/arena/gelo.py)
#define TRI(t, s, q) (t.Sample(s, (q).yz) * w.x + t.Sample(s, (q).xz) * w.y + t.Sample(s, (q).xy) * w.z)
float3 p = (WSDemote(Lugar) - WSDemote(Centro)) * 0.01, n = normalize(Face), v = normalize(Olhar), w = pow(abs(n), 4); w /= w.x + w.y + w.z;
float3 a = tGn.Sample(tGnSampler, p.yz * 1.3).xyz * 2 - 1, b = tGn.Sample(tGnSampler, p.xz * 1.3).xyz * 2 - 1, c = tGn.Sample(tGnSampler, p.xy * 1.3).xyz * 2 - 1;
float3 N = normalize(n + (float3(0, a.x, -a.y) * w.x + float3(b.x, 0, -b.y) * w.y + float3(c.x, -c.y, 0) * w.z) * 0.55), dentro = refract(-v, N, 0.763); // a luz dobra ao entrar
float3 fino = TRI(tF, tFSampler, p * 1.9).rgb, s0 = TRI(tG, tGSampler, p * 1.05).rgb, s1 = TRI(tG, tGSampler, (p + dentro * 0.09) * 0.8 + 0.31).rgb, s2 = TRI(tG, tGSampler, (p + dentro * 0.24) * 0.62 + 0.67).rgb;
float trinca = saturate(s0.r * 0.75 + s1.r * 0.8 + s2.r * 0.55), leite = saturate(s0.g * 0.35 + s1.g * 0.5 + s2.g * 0.5);
float cresce = Nasce * 1.5 - abs(p.z - 0.15) * 0.42 - (1 - fino.g) * 0.22, cobre = K.sv(0, 0.14, cresce), frente = cobre * (1 - K.sv(0.08, 0.36, cresce)); // sobe dos pés para a cabeça, com a beira branca
float olha = saturate(dot(N, v)), rasante = pow(1 - olha, 3.5), geada = K.sv(0.5, 0.95, fino.g * 0.62 + saturate(N.z) * 0.42 + K.sv(0.55, -0.05, p.z) * 0.28); // a geada gruda no alto e perto do chão
float3 agua = exp(-(0.2 + 0.85 * saturate(dot(n, v))) * float3(1.7, 0.42, 0.2)); float branco = saturate(trinca * 0.75 + leite * 0.4 + geada * 0.8 + frente);
Normal = normalize(lerp(N, n, geada * 0.4)); Aspereza = lerp(0.06, 0.6, saturate(geada + frente));
Alfa = cobre * saturate(0.17 + 0.5 * rasante + 0.5 * trinca + 0.24 * leite + 0.5 * geada + 0.6 * frente);
Quebra = lerp(1, 1.09, cobre * (1 - geada)); // o corpo lá dentro aparece um pouco torto
Brilho = agua * float3(0.02, 0.06, 0.08) * (0.5 + leite) * (1 - geada); // a claridade que se espalha por dentro
#undef TRI
return lerp(agua * float3(0.42, 0.6, 0.68), float3(0.84, 0.91, 0.95), branco);
