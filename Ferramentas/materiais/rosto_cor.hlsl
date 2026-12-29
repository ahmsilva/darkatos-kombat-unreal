// a pele nova do rosto, por cima da foto do corpo: tRc, tRd e tRr vêm de Ferramentas/animar/corpo/dedos/14_pele.py; URosto é o rosto visto de frente e PesoRosto quanto ele vale ali (13_rosto.py)
float4 rostoCor = tRc.Sample(tRcSampler, URosto), rostoD = tRd.Sample(tRdSampler, URosto), rostoR = tRr.Sample(tRrSampler, URosto);
float rosto = saturate(PesoRosto * rostoCor.a);
float3 rostoPele = rostoCor.rgb * lerp(1, Cor / max(Crua, 0.02), step(0.02, max(Crua.r, max(Crua.g, Crua.b)))); // o que a conta do lutador fez com a foto (as veias do calor) continua valendo
rostoPele = lerp(rostoPele, rostoPele * float3(1.9, 2.1, 2.25), Grisalho * rostoD.a * 0.7);
float corou = saturate(Raiva * 0.5 + Dor * 0.35); rostoPele *= lerp(1, float3(1.03, 0.90, 0.89), corou * (1 - rostoD.a)); // com força ou dor o sangue sobe
Cor = lerp(Cor, rostoPele, rosto);
Cor *= lerp(1, 0.42, K.sv(0.2, 0.9, -PesoRosto)); // embaixo das mechas o cabelo esculpido é só o fundo escuro
