// pedra arrancada da lava ou da energia: as frestas ainda ardem e esfriam sozinhas. Vem antes de pedra.hlsl, por isso não devolve nada. Calor = cor vezes força, de cada cópia
{
	float3 m = pow(abs(n), 5), q = p * Escala; m /= m.x + m.y + m.z;
	float fundo = K.foto(tAr, tArSampler, q.zy).r * m.x + K.foto(tAr, tArSampler, q.xz).r * m.y + K.foto(tAr, tArSampler, q.xy).r * m.z, mancha = tR.Sample(tRSampler, (p.xz + p.y * 0.7) * 0.05).r;
	Fogo = Calor * (K.sv(0.97, 0.7, fundo + (mancha - 0.5) * 0.25) + 0.05);
}
