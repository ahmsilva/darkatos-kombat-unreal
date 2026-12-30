// as mãos do Marcão do Mal (M_Mao_Lee*): a pele dos dedos, com o tom do rosto de cada portão (Tom), que saem da atadura
float3 Cor = Foto * Tom; float perto = 1 - K.sv(250, 800, Fundo), largo = K.rn(Antes.xz * 0.8 + Antes.y * 0.7) * 0.6 + K.rn(Antes.xz * 2.3 - Antes.y + 7.7) * 0.4;
float3 poro = tP.Sample(tPSampler, U0 * Mede / 3.0).rgb; Cor *= lerp(float3(0.97, 1.02, 1.02), float3(1.04, 0.97, 0.95), largo);
// quem luta de punho fechado rala os nós dos dedos
float rala = K.sv(0.30, 0.85, Dano) * K.sv(0.56, 0.74, largo), fuligem = Queimado * K.sv(0.45, 0.75, 1 - largo) * 0.6; Cor = lerp(Cor, lerp(Cor * float3(0.62, 0.10, 0.085), float3(0.105, 0.006, 0.005), 0.5), rala * 0.85); Cor = lerp(Cor, float3(0.020, 0.016, 0.014), fuligem);
Relevo = normalize(float3(Nb.xy * 1.1 + (poro.xy * 2 - 1) * 0.5 * perto, max(Nb.z, 0.25))); float fresta = lerp(1, poro.b, 0.34 * perto);
Oclusao = saturate(Orm.r * fresta); Aspereza = clamp(lerp(lerp(Orm.g * 0.92 - 0.10 * K.sv(0.2, 0.7, Dano), 0.30, rala), 0.92, fuligem), 0.24, 0.95); Passa = 0.90 * (1 - 0.5 * rala) * (1 - fuligem);
float3 Nm = Parameters.TangentToWorld[2], Lm = View.DirectionalLightDirection.xyz; float tras = saturate(0.35 - 0.65 * dot(Nm, Lm)), contra = pow(saturate(-dot(Parameters.CameraVector, Lm)), 3);
Brilho = View.DirectionalLightColor.rgb * Cor * float3(1.0, 0.34, 0.20) * saturate(U1.x) * 0.25 * tras * contra * (1 - rala); // contra o sol, os dedos avermelham na beira
return Cor * lerp(1, fresta, 0.4);
