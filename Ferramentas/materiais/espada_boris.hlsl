// o cabo e a bainha da espada do Boris; a pintura sai de Ferramentas/animar/corpo/boris/espada_textura.py
float3 arm = tArm.Sample(tArmSampler, UV).rgb, rel = tNor.Sample(tNorSampler, UV).rgb * 2 - 1;
Relevo = normalize(float3(rel.xy, max(rel.z, 0.2))); Aspereza = clamp(arm.g, 0.16, 0.95); Metal = arm.b;
return tCor.Sample(tCorSampler, UV).rgb;
