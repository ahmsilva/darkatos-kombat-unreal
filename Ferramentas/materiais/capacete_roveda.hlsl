// o capacete do Roveda, de metal: as fotos vêm de Ferramentas/animar/corpo/roveda/17_cores.py (o verde do relevo está para cima e aqui vira). Dano: riscos e batidas de luta, até o metal nu; Carvao: a fuligem e a brasa do Amaterasu
float3 cor = tCor.Sample(tCorSampler, UV).rgb, arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1; rel.y = -rel.y;
float mancha = K.rn(UV * 9) * 0.6 + K.rn(UV * 23 + 4.1) * 0.4, risco = pow(saturate(1 - abs(K.rn(float2(UV.x * 70 + UV.y * 22, UV.y * 7)) * 2 - 1)), 14) + 0.7 * pow(saturate(1 - abs(K.rn(float2(UV.y * 62 - UV.x * 30, UV.x * 8) + 31) * 2 - 1)), 16);
float gasto = saturate(risco * 1.3) * K.sv(0.80, 0.25, mancha + 0.45 - Dano * 0.75) * K.sv(0.05, 0.35, Dano), suja = K.sv(0.55, 0.85, mancha + Dano * 0.35) * Dano * 0.45;
cor = lerp(cor, float3(0.42, 0.40, 0.39), gasto * 0.8) * (1 - suja); Aspereza = clamp(lerp(arm.g, 0.34, gasto) + suja * 0.3, 0.16, 0.95); Metal = lerp(arm.b, 0.95, gasto) * (1 - suja * 0.6); Oclusao = arm.r;
Relevo = normalize(float3(rel.xy, max(rel.z, 0.2)));
float arde = K.sv(0.25, 0.75, Carvao * 1.3 - mancha * 0.4); // como o resto da armadura: não vira carvão, fica fosco e em brasa nas manchas
cor = lerp(cor, cor * 0.16 + 0.008, arde); Aspereza = lerp(Aspereza, 0.68, arde); Metal *= 1 - 0.55 * arde; Brilho = float3(1.0, 0.13, 0.02) * K.sv(0.56, 0.80, mancha) * arde * 1.2;
return cor;
