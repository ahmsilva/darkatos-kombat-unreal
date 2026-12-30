// Duas crateras no mesmo lugar: a mais nova leva o que havia da antiga, e as placas dela não tampam o buraco que já existia. VizA = as duas pontas do corte da outra; VizB = até onde ela leva as placas, até onde leva a parede, sorteio, 1 = mais nova, 2 = mais velha
#ifndef NO_POCO
#define NO_POCO -1
#endif
Mascara = 1;
{
	float2 onde = WSDemote(Lugar).xy * 0.01; float4 va[3] = { VizA0, VizA1, VizA2 }, vb[3] = { VizB0, VizB1, VizB2 };
	for (int iv = 0; iv < 3; iv++) if (vb[iv].w > 0.5)
	{
		float2 pv = onde - va[iv].xy, ev = va[iv].zw - va[iv].xy; float dv = length(pv - ev * saturate(dot(pv, ev) / max(dot(ev, ev), 1e-4))), velha = step(1.5, vb[iv].w);
		float leva = vb[iv].x + (1 - velha) * (K.rn(pv * 0.9 + vb[iv].z + 40) - 0.5) * min(1.4, vb[iv].x); if (NO_POCO >= 0) leva = velha < 0.5 || NO_POCO > 0.78 ? vb[iv].y : 0;
		Mascara *= step(leva, dv);
	}
}
