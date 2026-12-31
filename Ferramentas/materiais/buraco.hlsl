// onde o chão está aberto: Mascara 0 = não desenha. Vem antes de chao.hlsl, por isso não devolve nada. As placas de DKRuina passam um pouco da borda, por baixo: não sobra fresta
Mascara = step(Dano.ler(tD, tDSampler, WSDemote(Lugar).xy * 0.01, DanoOnde).r, 0.95); // os buracos que ficaram de antes
if (Buraco1.x > 0.01)
{
	float2 lugarB = WSDemote(Lugar).xy * 0.01, pb = lugarB - Buraco0.xy; float4 lb = RU.longe(lugarB, Buraco0); // RU: ruina.hlsl
	Mascara *= step(RU.beira(lb, Buraco0, Buraco1, Buraco3).y + (K.rn(pb * 0.9 + Buraco1.w + 40) - 0.5) * min(1.4, Buraco1.x), lb.z);
}
