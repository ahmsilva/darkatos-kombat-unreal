// céu: foto girada para o sol ficar onde a luz nasce; Tempestade de 0 a 1 troca por nuvens escuras em redemoinho (src/arena.js)
float3 v = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy; float y = max(v.y, 0); float2 p = v.xz / (y + 0.12) * 1.1;
float u = frac(0.5994 + (atan2(v.z, v.x) - atan2(0.35, 0.45)) / 6.28318), el = asin(clamp(v.y, -0.02, 1)) / 3.14159;
float3 c = tC.SampleLevel(tCSampler, float2(u, (0.5 - el) * 2048.0 / 1060.0), 0).rgb; c = lerp(c, float3(0.60, 0.68, 0.78), (1 - K.sv(-0.01, 0.10, v.y)) * 0.75);
if (Tempestade > 0 && View.RenderingReflectionCaptureMask < 0.5) // a luz que o céu manda continua a de dia, só mais fraca, como no original
{
	float g = 1.6 / (length(v.xz) / (y + 0.15) + 0.35) + T * 0.35; float2 e = float2(cos(g) * p.x + sin(g) * p.y, -sin(g) * p.x + cos(g) * p.y) * 1.3;
	float w = K.rn(e + T * 0.2) * 0.55 + K.rn(e * 2.3 - T * 0.3) * 0.3, fino = K.rn(e * 5) * 0.55 + K.rn(e * 11 + T * 0.25) * 0.3 + K.rn(e * 23) * 0.15; w += fino * 0.15;
	float3 z = lerp(float3(0.02, 0.012, 0.05), float3(0.17, 0.09, 0.34), K.sv(0.35, 0.75, w)); z += float3(0.55, 0.3, 1) * K.sv(0.93, 1, y) * 0.7 * step(0.45, w); z = lerp(z, float3(0.32, 0.14, 0.55), (1 - K.sv(0, 0.12, y)) * 0.6); z *= 0.82 + 0.36 * fino;
	if (Raio > 0) // o clarão nasce dentro da nuvem, em volta de onde o raio saiu: o miolo fino estoura e o grosso fica recortado na frente
	{
		float perto = saturate(dot(v, normalize(OndeRaio.xyz - WSDemote(Meio)).xzy)), grosso = K.sv(0.3, 0.72, w * 0.6 + fino * 0.4);
		z += (float3(0.42, 0.3, 1) * pow(perto, 5) * lerp(1.1, 0.25, grosso) + float3(0.85, 0.8, 1) * pow(perto, 42) * lerp(2.6, 0.7, grosso) + float3(0.05, 0.035, 0.12)) * Raio * K.sv(-0.02, 0.1, v.y);
	}
	c = lerp(c, z, Tempestade);
}
if (Brasa > 0 && View.RenderingReflectionCaptureMask < 0.5) // o chão aberto tinge o céu de baixo para cima; a cor da luz do céu quem muda é DKArena
	c = lerp(c, (CorBrasa + 0.07) * (0.16 + 0.95 * dot(c, float3(0.3, 0.5, 0.2))), Brasa * lerp(0.85, 0.5, K.sv(0, 0.6, v.y)));
return c;
