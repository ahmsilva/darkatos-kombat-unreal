// o ferro que o Roveda move (DKMetal.cpp): lanças, espinhos, blocos, argolas. As fotos são de Ferramentas/cenas/ferro_foto.py e cobrem 1 m; o verde do relevo está para cima e aqui vira.
// Quem = o sorteio da peça, o calor (0 a 1,25) e quanto ela é maior que a de fábrica, para a foto não esticar
// A foto é de ferro com casca de forja, quase preto: sozinho ele sumia contra o mato e a noite. Aqui a casca fica nas covas, e o que rala (quinas, riscos, metade das peças) mostra o aço vivo, que espelha o céu
float2 uv = UV * max(Quem.z, 0.05) + frac(float2(Quem.x * 7.31, Quem.x * 3.77)); float3 foto = tCor.Sample(tCorSampler, uv).rgb, arm = tArm.Sample(tArmSampler, uv).rgb, rel = tNor.Sample(tNorSampler, uv).rgb * 2 - 1; rel.y = -rel.y;
float sorte = frac(Quem.x * 5.13), claro = dot(foto, float3(0.3, 0.5, 0.2)), lixa = K.rn(float2(uv.x * 90, uv.y * 3.1) + Quem.x * 31), mancha = K.rn(uv * 2.3 + Quem.x * 17) * 0.6 + K.rn(uv * 8.5 + 5.1) * 0.4; // a lixa corre no comprimento da peça
float3 Nv = Parameters.TangentToWorld[2], lugar = Parameters.WorldPosition_CamRelative; float cm = max(length(ddx(lugar)) + length(ddy(lugar)), 1e-3), dobra = saturate((length(ddx(Nv)) + length(ddy(Nv))) / cm * 0.55) * K.sv(2.2, 0.5, cm); // a quina: onde a superfície vira depressa
float gasto = saturate(K.sv(0.30, 0.62, mancha + 0.38 * sorte - 0.10 + 1.2 * (claro - 0.07)) + dobra); float3 aco = lerp(float3(0.46, 0.47, 0.50), float3(0.62, 0.61, 0.60), sorte) * (0.80 + 0.28 * lixa), casca_ = foto * 1.9 + float3(0.012, 0.011, 0.014), ferrugem = float3(0.20, 0.072, 0.028) * (0.6 + 0.8 * lixa);
float3 cor = lerp(casca_, aco, gasto); float velho = K.sv(0.60, 0.78, K.rn(uv * 3.7 + Quem.x * 9 + 40)) * (1 - 0.8 * gasto) * 0.55; cor = lerp(cor, ferrugem, velho);
Relevo = normalize(float3(rel.xy * lerp(1.15, 0.5, gasto) + float2((lixa - 0.5) * 0.10 * gasto, 0), max(rel.z, 0.2))); Oclusao = arm.r;
float casca = K.rn(uv * 7) * 0.6 + K.rn(uv * 19 + 3.7) * 0.4, q = saturate(Quem.y * 1.25 - casca * 0.45) * K.sv(0.0, 0.06, Quem.y); // a casca esfria antes do miolo
Brilho = lerp(float3(0.75, 0.035, 0.004), float3(1.0, 0.36, 0.07), q) * q * q * (4.2 + 1.2 * saturate(Quem.y - 1)) * lerp(0.55, 1, arm.r);
Aspereza = lerp(lerp(clamp(arm.g, 0.34, 0.9), 0.20 + 0.16 * lixa + 0.10 * mancha, gasto), 0.8, velho); Aspereza = lerp(Aspereza, 0.75, q); Metal = lerp(lerp(arm.b, 1, gasto), 0.15, velho) * (1 - 0.6 * q);
// o céu e o chão refletidos: nas qualidades baixas não há reflexo nenhum, e metal sem reflexo é preto. Vai junto com a luz da cena, e some na brasa
float3 V = Parameters.CameraVector, N = normalize(mul(Relevo, Parameters.TangentToWorld)), R = reflect(-V, N), cena = View.DirectionalLightColor.rgb; float ceu = K.sv(-0.15, 0.55, R.z), faixa = exp(-pow((R.z - 0.10) / 0.16, 2)), beira = pow(1 - saturate(dot(N, V)), 4);
Brilho += cor * cena * (lerp(float3(0.045, 0.038, 0.030), float3(0.12, 0.14, 0.18), ceu) + float3(0.16, 0.155, 0.15) * faixa + 0.16 * beira) * Metal * (1 - Aspereza) * arm.r * (1 - q);
return lerp(cor, cor * 0.45, q);
