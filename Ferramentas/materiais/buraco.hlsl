// onde o chão está aberto: Mascara 0 = não desenha. Vem antes de chao.hlsl, por isso não devolve nada. As placas de DKRuina passam um pouco da borda, por baixo: não sobra fresta
Mascara = 1;
if (Buraco1.x > 0.01)
{
	float2 pb = WSDemote(Lugar).xy * 0.01 - Buraco0.xy, eb = Buraco0.zw - Buraco0.xy; float db = length(pb - eb * saturate(dot(pb, eb) / max(dot(eb, eb), 1e-4)));
	Mascara = step(Buraco1.x + (K.rn(pb * 0.9 + Buraco1.w + 40) - 0.5) * min(1.4, Buraco1.x), db);
}
