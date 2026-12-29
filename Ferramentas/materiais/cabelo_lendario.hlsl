// o cabelo verde do Raff Lendário, que é esculpido no próprio corpo: acende por dentro e a energia sobe pelas mechas. Poder = quanta energia ele solta
float eVerde = K.sv(1.10, 1.45, Pele.g / max(Pele.r, 0.01)) * K.sv(138, 144, Antes.z);
if (eVerde > 0.001)
{
	float volta = atan2(Antes.y, Antes.x), sobe = K.rn(float2(volta * 5 + Antes.z * 0.06, Antes.z * 0.17 - T * 3.4)), fina = K.rn(float2(volta * 17, Antes.z * 0.42 - T * 7.0));
	float corre = pow(saturate(sobe * 0.7 + fina * 0.45), 3), pontas = K.sv(5, 17, length(Antes.xy - float2(0, -3)));
	Brilho += Pele * float3(0.55, 1.0, 0.40) * eVerde * (0.10 + 0.10 * pontas + Poder * (0.55 + 0.75 * pontas + 2.6 * corre));
}
