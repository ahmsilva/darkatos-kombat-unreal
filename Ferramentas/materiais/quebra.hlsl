// O prédio aberto da Praça Sete (Ferramentas/arena/predios.mjs). Vem antes de praca.hlsl, que cuida da fachada. Aqui ficam os tipos de dentro: 11 o miolo quebrado, 12 parede pintada, 13 piso, 14 teto, 15 móvel. U3 = que peça é e quanto a sala está acesa
float4 ondeQ, giroQ; Qb.peca(tD, U3.x, 0, ondeQ, giroQ); bool soltaQ = ondeQ.w > 0.5; float alturaQ = Qb.gira(giroQ, Local).z * 0.01 + ondeQ.z;
Olhar = Qb.gira(float4(-giroQ.xyz, giroQ.w), Olhar); if (soltaQ) Apagao = 1; // o que caiu ficou sem energia
#define ALTURA alturaQ
{
	float3 pQ = Local.xzy * 0.01, nQ = normalize(Face.xzy); Co.plano(pQ, nQ); float tQp = floor(U1.y + 0.01), graoQ = K.rn(Co.u * 1.9) * 0.55 + K.rn(Co.u * 7.3) * 0.45;
	if (tQp > 10.5)
	{
		float3 cQ = 1, corQ = float3(U0, U1.x); float4 rQ = float4(0, 0, 0.8, 1); float forteQ = 1; Aspereza = 0.85; Espelho = 0.3; Verniz = 0;
		[branch] if (tQp == 11) // concreto partido por dentro, com tijolo à mostra em alguns trechos
		{
			Co.foto(tQ, tQn, tCSampler, 0.9, 0.17, cQ, rQ); corQ = lerp(float3(0.34, 0.33, 0.31), float3(0.30, 0.125, 0.075), step(0.63, K.rn(Co.u * float2(0.5, 1.3) + 9))); forteQ = 1.6; Aspereza = 0.95; Espelho = 0.15;
		}
		else if (tQp == 12 || tQp == 14) { Co.foto(tR, tRn, tCSampler, 0.37, 0.3, cQ, rQ); cQ = lerp(1, cQ, 0.55); forteQ = 0.5; Aspereza = 0.82; }
		else if (tQp == 13) { float2 pisoQ = abs(frac(Co.u / 0.6) - 0.5); float juntaQ = smoothstep(0.485, 0.495, max(pisoQ.x, pisoQ.y)) * (1 - K.sv(15, 45, Fundo * 0.01)); cQ = (0.8 + 0.4 * K.hh(floor(Co.u / 0.6))) * (1 - 0.6 * juntaQ) * (0.75 + 0.5 * graoQ); Aspereza = 0.38 + 0.4 * graoQ; Espelho = 0.45; }
		else { cQ = 0.8 + 0.4 * graoQ; Aspereza = 0.6; }
		corQ *= cQ * (0.5 + 0.5 * rQ.w); if (soltaQ) { corQ = lerp(corQ, 0.30, 0.25 + 0.35 * graoQ); Aspereza = max(Aspereza, 0.8); } // coberto de pó
		float acesaQ = U3.y * (1 - Apagao) * step(Ruina * 1.1 - 0.1, K.hh(float2(floor(pQ.y / 3.3), Semente * 91))); // andar por andar, a luz vai embora com o estrago
		Brilho = corQ * (float3(1, 0.80, 0.56) * acesaQ * acesaQ * (0.55 + 0.25 * nQ.y) + Co.rua(alturaQ) * 0.14 + 0.012);
		Normal = normalize(nQ + (Co.tg * rQ.x + Co.bt * rQ.y) * forteQ).xzy; return corQ;
	}
}
