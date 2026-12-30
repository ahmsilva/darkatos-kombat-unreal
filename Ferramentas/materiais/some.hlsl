// some em pontilhado o que fica entre a câmera e quem luta, e o que encosta na lente. Some0, Some1 = o peito dos dois, em centímetros (ADKArena::Desimpedir); Largo = a abertura. Deixa Fica: 1 desenha, 0 some. Na sombra nada some
float Fica = 1;
if (!GetShadowReplaceState())
{
	float3 daLente = WSDemote(Lugar) - WSDemote(Olho); float longeL = length(daLente), some = 1 - K.sv(90, 180, longeL);
	for (int iS = 0; iS < 2; iS++)
	{
		float3 ate = (iS ? Some1 : Some0) - WSDemote(Olho); float c = max(length(ate), 1), s = dot(daLente, ate) / c, d = length(daLente - ate * (s / c)), raio = Largo * lerp(60, 150, saturate(s / c)); if (c > 2e5) continue; // ninguém lutando
		some = max(some, (1 - K.sv(raio * 0.7, raio * 1.2, d)) * step(0, s) * (1 - K.sv(c - 130, c - 60, s)) * (1 - K.sv(3800, 4600, longeL)));
	}
	Fica = 1 - some * 0.98 > frac(52.9829189 * frac(dot(Pixel + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715)))) ? 1 : 0; // o TSR junta os pontos numa transparência
}
