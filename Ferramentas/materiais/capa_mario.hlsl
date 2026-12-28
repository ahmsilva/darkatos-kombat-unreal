// a capa branca do Mario com a barra de fogo: as fotos vêm do modelo dele (Ferramentas/animar/corpo/mario/9_capa.py) e quem a sacode é DKManto.
// Chama: as labaredas pintadas na barra acendem e a beira do pano pega a luz do fogo (0 = pano, 1 = em chamas, 2 = a ultimate). Cobre: a geada do Sopro Congelante, de 0 a 1
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1;
float3 v = normalize(Olhar), n = normalize(Face); float rasa = 1 - saturate(abs(dot(n, v))), tinto = saturate((cor.r - cor.b * 1.25 - 0.10) * 2.2); // só o que é vermelho, laranja ou amarelo
float corre = 0.70 + 0.30 * sin(T * 6.3 + UV.x * 37 + 2.5 * sin(UV.y * 29 - T * 2.7));
Brilho = (cor * float3(1.0, 0.62, 0.35) * tinto * 2.4 * corre + float3(1.0, 0.25, 0.04) * pow(rasa, 3.0) * 0.55) * Chama;
Relevo = normalize(float3(rel.xy, max(rel.z, 0.2))); Aspereza = clamp(arm.g, 0.55, 0.98); Oclusao = arm.r;
float grao = K.rn(UV * 46) * 0.6 + K.rn(UV * 121 + 5.3) * 0.4, cobre = K.sv(0, 0.35, Cobre * 1.45 - grao) * step(0.001, Cobre); // cristal por cristal
Brilho *= 1 - cobre; Aspereza = lerp(Aspereza, lerp(0.62, 0.34, grao), cobre);
Passa = cor * float3(1.0, 0.86, 0.70) * 0.34 * (1 - cobre);
return lerp(cor, lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), grao), cobre * (0.62 + 0.3 * rasa));
