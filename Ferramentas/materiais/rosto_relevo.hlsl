// poros, sulcos e rugas: a inclinação está na imagem em centímetros de rosto; aqui ela vira para o lado certo na tela, com a cabeça como estiver
{
	float3 Rx = ddx(Parameters.WorldPosition_CamRelative), Ry = ddy(Parameters.WorldPosition_CamRelative);
	[branch] if (rosto > 0.001)
	{
		pele = max(pele, rosto * (1 - sg) * (1 - 0.5 * rostoD.a));
		if (Fundo < 650) // além de 6,5 m poros e rugas são subpixel: pula a base cotangente e a textura de rugas
		{
			float expr = saturate(max(Raiva, Dor * 0.8)), pena_ = saturate(Pena);
			if (expr > 0.01 || pena_ > 0.01) rostoR = tRr.SampleGrad(tRrSampler, URosto, urDx, urDy);
			float3 Rn = Parameters.TangentToWorld[2], Ra = cross(Ry, Rn), Rb = cross(Rn, Rx);
			float2 ex = urDx * float2(22, -22), ey = urDy * float2(22, -22); float gr = dot(Rx, Ra); gr = (gr < 0 ? -1 : 1) * max(abs(gr), 1e-9);
			float2 incl = ((rostoD.rg * 2 - 1) * 0.85 * (1 - 0.6 * sg) + ((rostoR.rg * 2 - 1) * expr + (rostoR.ba * 2 - 1) * pena_) * 0.95) * 0.9;
			if (Calor > 0.01) // as veias saltam da pele
			{
				const float e = 0.0016; float2 c = clamp(U1, 0.01, 0.99); float salta = saturate(Calor * 1.4) * PesoCalor * 0.045 / (2 * e * 18);
				incl += float2(tO.SampleLevel(tOSampler, c + float2(e, 0), 1).g - tO.SampleLevel(tOSampler, c - float2(e, 0), 1).g, tO.SampleLevel(tOSampler, c - float2(0, e), 1).g - tO.SampleLevel(tOSampler, c + float2(0, e), 1).g) * salta;
			}
			float3 gx = (Ra * ex.x + Rb * ey.x) / gr, gz = (Ra * ex.y + Rb * ey.y) / gr; float3 puxa = gx * incl.x + gz * incl.y; puxa *= min(1, 1.2 / max(length(puxa), 1e-4));
			float3 nr = TransformWorldVectorToTangent(Parameters.TangentToWorld, normalize(Rn - puxa));
			float3 limpo = normalize(float3(Nb.xy * Forte * 0.55, max(Nb.z, 0.25))); // o volume da foto antiga fica mais leve: ela tinha remendos
			Relevo = normalize(lerp(Relevo, float3(limpo.xy + nr.xy + marca, limpo.z * max(nr.z, 0.3)), rosto));
		}
	}
}
