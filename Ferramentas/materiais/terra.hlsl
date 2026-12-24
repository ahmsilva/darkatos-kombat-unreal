// A Terra que racha e se parte. U0 e U1 = meio do pedaço e a sorte dele; U2 = parede de dentro e borda
float3 p0 = (WSDemote(Solto) - WSDemote(Centro)).xzy / 6000, meio = float3(U0, U1.x), cima = float3(0, 1, 0); float sorte = U1.y;
float3 eixo = normalize(cross(meio, float3(0.3, 0.9, 0.2) + sorte)), c0 = meio * 0.75; float ang = ex * (1 + sorte * 2.6);
float3 p = E.gira(E.gira(p0 - c0, eixo, ang) + c0 + meio * ex * (0.75 + sorte * 1.05), cima, giro); Vai = (p - p0).xzy * 6000;
float3 q = normalize(p0), n = E.gira(E.gira(q, eixo, ang), cima, giro), quente = lerp(float3(1, 0.16, 0.02), float3(1, 0.86, 0.4), E.fb(p0 * 9 + t * 0.6)), c; float faixa = 0.05 + 1.15 * K.sv(-0.12, 0.9, dot(n, normalize(float3(-0.55, 0.5, 0.67))));
if (U2.x > 0.5) { float r = length(p0); c = lerp(quente * 1.15, float3(0.2, 0.1, 0.08) + 0.1 * E.fb(p0 * 12), K.sv(0.72, 0.97, r + (E.fb(p0 * 8) - 0.5) * 0.25)); c = lerp(c, c * 0.55, K.sv(0.6, 2.2, ex)); }
else
{
	float f = E.fb(q * 6 + 2); c = tF.SampleLevel(tFSampler, E.mapa(q), 0).rgb * 1.5 + float3(0, 0.012, 0.035); c *= 0.9 + 0.25 * E.fb(q * 40);
	float3 qn = q * float3(3.4, 6, 3.4) + float3(t * 0.05, 0, 9); qn += 0.9 * float3(E.fb(qn * 1.3), E.fb(qn * 1.3 + 5), E.fb(qn * 1.3 + 9)); float nv = K.sv(0.5, 0.78, E.fb(qn) * 0.75 + E.fb(qn * 5) * 0.3); c = lerp(c, float3(1, 1, 1), nv * 0.88 * (1 - racha * 0.6)) * faixa;
	float3 alvo = float3(-0.735913, -0.139173, 0.662619); // racha a partir do Brasil
	float d = acos(clamp(dot(q, alvo), -1, 1)), foi = K.sv(0, 0.35, racha * 3.6 - d); c = lerp(c, float3(0.16, 0.07, 0.05) * (0.6 + f), foi * 0.75 * (1 - K.sv(0.2, 1.7, d - racha * 0.8)));
	float fio = K.sv(0.62, 0.95, U2.y + (E.fb(q * 16) - 0.5) * 0.7) + K.sv(0.9, 0.98, 1 - abs(2 * E.n3(q * 7) - 1)) * 0.8; c = lerp(c, quente * 1.2, saturate(fio) * foi); c = lerp(c, float3(1, 0.93, 0.7), (1 - K.sv(0, 0.3 * racha + 0.02, d)) * step(0.001, racha)); c += float3(0.9, 0.25, 0.05) * foi * K.sv(0.55, 1, racha) * 0.35;
	c += float3(0.25, 0.6, 1) * pow(saturate(1 - abs(n.z)), 3) * 0.8 * (1 - racha);
}
return E.tela(c) * (1 + 6 * K.sv(0.55, 1, c.r - c.b)); // a lava brilha
