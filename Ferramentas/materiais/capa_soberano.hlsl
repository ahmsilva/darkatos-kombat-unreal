// a capa vermelha do Soberano (a forma transformada do Dedos): as fotos vêm do modelo dele (Ferramentas/animar/corpo/dedos/9_capa.py) e quem a sacode é DKCapa.
// Poder: 0 = pano; 1 = a borda e as dobras acendem em brasa, como se ele estivesse contra o sol. Cobre: a geada do Sopro Congelante, de 0 a 1
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1;
float3 n = normalize(Face), v = normalize(Olhar); float rasa = 1 - saturate(abs(dot(n, v))), beira = pow(rasa, 3.2), fundo = arm.r;
float corre = 0.75 + 0.25 * sin(T * 2.3 + UV.x * 9 + UV.y * 13); // o brilho passeia devagar pelo pano
Brilho = float3(1.5, 0.075, 0.03) * (beira * 1.15 + pow(rasa, 1.4) * 0.10) * corre * Poder * fundo;
// o tecido (pano.hlsl) por cima das dobras: no modelo, a imagem inteira cobre uns 285 cm de pano
Tecido.ler(tPn, tPnSampler, tPa, tPaSampler, tPg, tPgSampler, UV * 285.0); cor *= lerp(1, Tecido.tom(), 0.8);
Relevo = normalize(float3(rel.xy * 1.15 + Tecido.rel * 0.9, max(rel.z, 0.2))); Aspereza = clamp(lerp(arm.g, Tecido.asp, 0.65), 0.6, 0.95); Oclusao = fundo * Tecido.oc; Espelho = 0.28 * Tecido.oc;
// geada: cristal por cristal, igual à do corpo
float3 g = tF.Sample(tFSampler, UV * 1.7).rgb, f = tF.Sample(tFSampler, UV * 4.6 + 0.41).rgb; float alto = g.g * 0.62 + f.g * 0.38;
float cresce = Cobre * 1.7 - g.r * 0.6, gelo = saturate(K.sv(0, 0.12, cresce) * K.sv(0.2, 0.56, alto) * 0.78 + K.sv(0.25, 0.95, cresce) * (0.22 + 0.3 * f.b + 0.38 * beira));
Aspereza = lerp(Aspereza, lerp(0.62, 0.34, alto), gelo); Espelho = lerp(Espelho, 0.5, gelo); Brilho *= 1 - gelo;
return lerp(cor, lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), saturate(alto * 1.15 + 0.25 * f.b)), gelo);
