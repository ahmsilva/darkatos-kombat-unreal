// Duas crateras no mesmo lugar: a mais nova leva o que havia da antiga, e as placas dela não tampam o buraco que já existia. VizA = as duas pontas do corte da outra; VizB = raio da área de placas dela, raio do corte, sorteio, 1 = mais nova, 2 = mais velha. A boca é a sorteada de ruina.hlsl, que vem antes
#ifndef NO_POCO
#define NO_POCO -1
#endif
Mascara = 1;
{
	float2 onde = WSDemote(Lugar).xy * 0.01; float4 va[3] = { VizA0, VizA1, VizA2 }, vb[3] = { VizB0, VizB1, VizB2 };
	for (int iv = 0; iv < 3; iv++) if (vb[iv].w > 0.5)
	{
		float2 pv = onde - va[iv].xy; float4 dv = RU.longe(onde, va[iv]); float2 bv = RU.beira(dv, va[iv], float4(vb[iv].xy, 0, vb[iv].z), float4(0, 0, 1, 1)); float velha = step(1.5, vb[iv].w);
		float leva = velha > 0.5 ? bv.x : bv.y + (K.rn(pv * 0.9 + vb[iv].z + 40) - 0.5) * min(1.4, vb[iv].x); if (NO_POCO >= 0) leva = velha < 0.5 || NO_POCO > 0.78 ? bv.x : 0;
		Mascara *= step(leva, dv.z);
	}
}
