// brilho, sombra dos cantos e a luz que atravessa a orelha e o nariz
float vvLabio = K.sv(1.15, 0.75, length(float2((vvP.x - 0.3) / 3.9, (vvP.y - 155.35) / 1.45))) * rosto * (1 - rostoD.a), vvOleo = saturate(K.sv(163.5, 166.5, vvP.y) * K.sv(4.5, 1.5, abs(vvP.x - 0.3)) + K.sv(1.7, 0.6, abs(vvP.x - 0.3)) * K.sv(157.8, 159, vvP.y)) * rosto; // a testa e o nariz são mais oleosos
Aspereza = clamp(Aspereza - (0.055 * vvOleo + 0.05 * vvLabio) * (1 - sg) * (1 - terra) + 0.06 * vvVinco, 0.16, 0.95);
Oclusao = saturate(Oclusao * lerp(1, 0.35, vvFecha) * lerp(1, 0.72, vvVinco)); Espelho = lerp(0.5, 0.47 * lerp(1, 0.45, vvFecha) * lerp(1, 0.7, vvVinco), pele);
{
	float3 vvN = Parameters.TangentToWorld[2], vvL = View.DirectionalLightDirection.xyz; float vvTras = saturate(0.35 - 0.65 * dot(vvN, vvL)), vvContra = pow(saturate(-dot(Parameters.CameraVector, vvL)), 3);
	Brilho = View.DirectionalLightColor.rgb * Cor * float3(1.0, 0.34, 0.20) * vvFino * vvFino * pele * (1 - sg) * vvTras * (0.10 + 0.55 * vvContra); // com o sol por trás, a orelha acende em vermelho
#ifdef VIVO_MARIO
	Brilho += Fogo; // as chamas dele
#endif
}
