// a pele nova do rosto, por cima da foto do corpo: tRc, tRd e tRr vêm de Ferramentas/animar/corpo/dedos/14_pele.py; URosto é o rosto visto de frente e PesoRosto quanto ele vale ali (13_rosto.py)
float2 urDx = ddx(URosto), urDy = ddy(URosto); // derivadas fora do ramo para SampleGrad sem costura nas bordas
float4 rostoCor = 0, rostoD = float4(0.5, 0.5, 0.5, 0), rostoR = 0.5;
float rosto = 0, corou = 0;
[branch] if (PesoRosto > 0.001) // fora do rosto (~90% dos pixels do corpo), pula todas as texturas faciais
{
	rostoCor = tRc.SampleGrad(tRcSampler, URosto, urDx, urDy);
	rosto = saturate(PesoRosto * rostoCor.a);
	if (rosto > 0.001)
	{
		rostoD = tRd.SampleGrad(tRdSampler, URosto, urDx, urDy);
#ifdef ROSTO_VIVO
		float3 rostoPele = rostoCor.rgb; // Raff: a conta dele só pinta a barba da foto de loiro, e a pintura nova já vem loira
#else
		float3 rostoPele = rostoCor.rgb * lerp(1, Cor / max(Crua, 0.02), step(0.02, max(Crua.r, max(Crua.g, Crua.b)))); // o que a conta do lutador fez com a foto (as veias do calor) continua valendo
#endif
		rostoPele = lerp(rostoPele, rostoPele * float3(1.9, 2.1, 2.25), Grisalho * rostoD.a * 0.7);
		corou = saturate(Raiva * 0.5 + Dor * 0.35); rostoPele *= lerp(1, float3(1.03, 0.90, 0.89), corou * (1 - rostoD.a)); // com força ou dor o sangue sobe
		Cor = lerp(Cor, rostoPele, rosto);
	}
}
Cor *= lerp(1, 0.42, K.sv(0.2, 0.9, -PesoRosto)); // embaixo das mechas o cabelo esculpido é só o fundo escuro
