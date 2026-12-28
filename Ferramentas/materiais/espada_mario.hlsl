// a espada e a bainha do Mario. Forca: as chamas pintadas na lâmina acendem do cabo para a ponta (0 = aço, 1 = em brasa, 2 = incandescente). Cor vem de DKLutador.
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1; float fogo = tBrasa.Sample(tBrasaSampler, UV).r;
float lamina = step(UV.y, 0.41), sobe = K.sv(0, 0.35, Forca * 1.35 - UV.x), n = K.rn(float2(UV.x * 26 - T * 3.4, UV.y * 30)) * 0.6 + K.rn(float2(UV.x * 61 - T * 6.8, UV.y * 57 + 3.1)) * 0.4;
float quente = lamina * sobe * saturate(Forca), h = saturate(fogo * 0.75 + (n - 0.42) * 0.9 + saturate(Forca - 1) * 0.35) * quente;
Brilho = lerp(Cor.rgb, float3(1.0, 0.62, 0.16), h * 0.75) * (fogo * 1.6 + h * 5.5) * quente * (0.6 + 0.4 * Forca);
Relevo = normalize(float3(rel.xy, max(rel.z, 0.2))); Aspereza = clamp(arm.g, 0.16, 0.95); Metal = arm.b;
return lerp(cor, cor * 0.4, h);
