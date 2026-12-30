// as rugas afundam de verdade, e de muito perto entra um poro mais fino que o da imagem
{
	float3 vvN = Parameters.TangentToWorld[2], vvRx = ddx(Parameters.WorldPosition_CamRelative), vvRy = ddy(Parameters.WorldPosition_CamRelative), vvRa = cross(vvRy, vvN), vvRb = cross(vvN, vvRx); float vvG = dot(vvRx, vvRa); vvG = (vvG < 0 ? -1 : 1) * max(abs(vvG), 1e-9);
	float3 vvPuxa = (vvRa * ddx(-vvDobra) + vvRb * ddy(-vvDobra)) / vvG; vvPuxa *= min(1, 0.9 / max(length(vvPuxa), 1e-4)); float3 vvR = TransformWorldVectorToTangent(Parameters.TangentToWorld, normalize(vvN - vvPuxa));
	float2 vvPoro = (tP.Sample(tPSampler, UV.yx * Mede / 1.3 + 0.37).xy * 2 - 1) * 0.24 * rosto * (1 - 0.6 * rostoD.a) * (1 - 0.7 * sg) * (1 - K.sv(45, 130, Fundo));
	Relevo = normalize(float3(Relevo.xy + vvR.xy + vvPoro, Relevo.z * max(vvR.z, 0.35)));
}
