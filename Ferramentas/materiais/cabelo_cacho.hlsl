// o cabelo do Marcão do Mal: os cachos da foto, sobre a malha reduzida de animar/corpo/lee/2_reduz.py. O couro cabeludo que aparece entre um cacho e outro vira sombra
float3 Cor = Foto, Lm = View.DirectionalLightDirection.xyz, Vm = Parameters.CameraVector, Nm = Parameters.TangentToWorld[2]; float claro = dot(Cor, float3(0.3, 0.6, 0.1)), rg = Cor.r / (Cor.g + 0.002), aberto = saturate(U1.y);
float couro = K.sv(0.045, 0.13, Cor.r) * K.sv(1.25, 1.6, rg); Cor = lerp(Cor, float3(0.020, 0.0125, 0.0092) * (0.6 + 2.2 * saturate(claro)), couro);
Cor = max(Cor, float3(0.0072, 0.0054, 0.0046)); Cor *= lerp(0.35, 1, aberto); Cor = lerp(Cor, float3(0.095, 0.004, 0.003), K.sv(0.70, 1.0, Dano) * K.sv(0.62, 0.80, K.rn(Antes.xz * 0.7 + Antes.y)) * 0.7);
Relevo = normalize(float3(Nb.xy * 1.35, max(Nb.z, 0.25))); Oclusao = saturate(Orm.r * lerp(0.15, 1, aberto)); Aspereza = clamp(lerp(0.44, 0.60, K.rn(Antes.xz * 2.1 + Antes.y * 1.4)) - 0.10 * K.sv(0.2, 0.8, Dano) + couro * 0.25, 0.3, 0.95); Espelho = 0.42 * lerp(0.2, 1, aberto) * (1 - couro);
// contra o sol, a beira dos cachos deixa passar um fio de luz castanha
Brilho = View.DirectionalLightColor.rgb * float3(0.055, 0.024, 0.011) * pow(saturate(-dot(Vm, Lm)), 4) * pow(1 - saturate(dot(Nm, Vm)), 2) * aberto * (1 - couro);
return Cor;
