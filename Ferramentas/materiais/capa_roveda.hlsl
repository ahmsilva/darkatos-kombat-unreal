// a capa vinho do Roveda: as fotos vêm do modelo dele (Ferramentas/animar/corpo/roveda/9_capa.py) e quem a sacode é DKCapa. Cobre: a geada do Sopro Congelante, de 0 a 1
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1, trama = tF.Sample(tFSampler, UV * 46).rgb;
float rasa = 1 - saturate(abs(dot(normalize(Face), normalize(Olhar)))), grao = K.rn(UV * 46) * 0.6 + K.rn(UV * 121 + 5.3) * 0.4, cobre = K.sv(0, 0.35, Cobre * 1.45 - grao) * step(0.001, Cobre), perto = 1 - K.sv(250, 900, Fundo);
cor *= lerp(1, trama.b, 0.35 * perto) * (1 + 0.35 * pow(rasa, 3.0)); // lã pesada: a beira pega um pouco mais de luz
Relevo = normalize(float3(rel.xy + (trama.xy * 2 - 1) * 0.45 * perto * (1 - cobre), max(rel.z, 0.2))); Aspereza = lerp(clamp(arm.g, 0.62, 0.98), lerp(0.62, 0.34, grao), cobre); Oclusao = arm.r;
Passa = cor * float3(1.0, 0.62, 0.55) * 0.30 * (1 - cobre); Brilho = 0;
return lerp(cor, lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), grao), cobre * (0.62 + 0.3 * rasa));
