// O espaço da transformação do Soberano, tudo numa bola em volta da câmera: a Terra lá embaixo ao amanhecer, a linha azul do ar, o sol no horizonte com os raios dele e as estrelas.
// sol = para onde ele fica (x, para cima, z); a imagem inteira gira com ele, então a composição é a mesma para onde quer que o lutador olhe. carga = 0 a 1: o quanto o sol se acende quando dá força a ele
// altura = 0 a 1: a subida. Em 0 ele está logo abaixo das nuvens; atravessa o banco (nuvens.hlsl), o azul do ar (atmosfera.hlsl) escurece, o horizonte desce e se curva, e o sol nasce atrás dele. Em 1 está em órbita, e nada disto aparece
// solDia = de onde vem o sol da arena (x, para cima, z); noite = 1 na Praça Sete; furo = o raio, em km, do buraco que ele deixa nas nuvens
float3 d0 = normalize(WSDemote(Lugar) - WSDemote(Olho)).xzy, frente = normalize(float3(sol.x, 0.0, sol.z)); float3 d = normalize(float3(dot(d0, float3(-frente.z, 0.0, frente.x)), d0.y, dot(d0, frente))), s = normalize(float3(0.0, sol.y, length(sol.xz))); // s e d no referencial de quem olha para o sol: x para a direita dele
float H = 1.0 + 0.0329 * max(altura, 0.02), b = d.y * H, sob = b * b - (H * H - 1.0), perto = sqrt(max(H * H - b * b, 0.0)), alt = max((b < 0.0 ? perto : H) - 1.0, 0.0); // a Terra tem raio 1 e a câmera está a H do centro: o horizonte cai 14,5 graus
float ang = acos(clamp(dot(d, s), -1.0, 1.0)), lado = saturate(0.5 + 0.5 * dot(normalize(d.xz + float2(0.0, 0.0001)), float2(0.0, 1.0))), doSol = pow(lado, 5.0), pulsa = 1.0 + carga * (0.55 + 0.08 * sin(t * 9.0) + 0.05 * sin(t * 23.0));
// 1. o escuro, morno perto do sol, com poucas estrelas
float3 e0 = d * 150.0, ei = floor(e0), ef = frac(e0) - 0.5; float es = E.h3(ei); float3 eo = (float3(E.h3(ei + 3.0), E.h3(ei + 7.0), E.h3(ei + 11.0)) - 0.5) * 0.5;
float estrela = step(0.965, es) * (1.0 - E.sv(0.0, 0.10 * (0.4 + E.h3(ei + 5.0)), length(ef - eo))) * (0.75 + 0.25 * sin(t * 1.7 + es * 900.0));
float3 c = lerp(float3(0.0030, 0.0028, 0.0050), float3(0.034, 0.018, 0.009), exp(-ang * 1.7)) + estrela * lerp(float3(1.0, 0.85, 0.7), float3(0.75, 0.87, 1.0), E.h3(ei + 1.0)) * 0.9 * E.sv(0.15, 0.7, ang);
// 2. o ar visto de lado: uma linha dourada colada no chão, depois ciano, depois azul fundo; mais acesa do lado do sol
float3 ar = (exp(-alt / 0.0005) * lerp(float3(0.10, 0.35, 0.55), float3(2.4, 1.6, 0.9), doSol) + exp(-alt / 0.0015) * float3(0.10, 0.70, 1.0) * 1.1 + exp(-alt / 0.0042) * float3(0.015, 0.10, 0.42) * 0.8) * (0.10 + 1.0 * doSol);
c += ar;
// 3. a Terra
if (b < 0.0 && sob > 0.0)
{
	float longe = -b - sqrt(sob); float3 p = float3(0.0, H, 0.0) + d * longe, n = normalize(p); float NV = saturate(dot(n, -d)), mu = dot(n, s);
	float3 k = normalize(float3(0.62, 0.66, 0.42)), q = E.gira(E.gira(n, float3(1.0, 0.0, 0.0), -0.62), float3(0.0, 1.0, 0.0), 2.35 + t * 0.0016), sq = E.gira(E.gira(s, float3(1.0, 0.0, 0.0), -0.62), float3(0.0, 1.0, 0.0), 2.35 + t * 0.0016);
	float some = 1.0 - E.sv(0.10, 0.26, longe); float2 uv = E.mapa(q); float nivel = clamp(log2(max(longe, 0.01) * 14.0 / max(NV, 0.12)) , 0.0, 6.0); float4 foto = tF.SampleLevel(tFSampler, uv, nivel * 0.6); // longe os detalhes miúdos somem, senão cintilam
	float3 torce = (float3(E.fb(q * 7.0 + 3.0), E.fb(q * 7.0 + 31.0), E.fb(q * 7.0 + 67.0)) - 0.5) * 0.34, rumo = normalize(sq - q * dot(sq, q)), qa = q + torce, qb = qa + rumo * 0.0055, qc = qa + rumo * 0.016;
	float na = E.fb(qa * 26.0) * 0.62 + E.fb(qa * 95.0) * 0.30 + (E.fb(qa * 340.0) - 0.5) * 0.18 * some, nb = E.fb(qb * 26.0) * 0.62 + E.fb(qb * 95.0) * 0.30, nc = E.fb(qc * 26.0) * 0.62 + E.fb(qc * 95.0) * 0.30, falha = 0.24 * (E.fb(q * 5.5 + 9.0) - 0.5) + 0.16 * (foto.a - 0.3);
	float nuvem = pow(E.sv(0.42, 0.66, na + falha), 1.2), tapa = E.sv(0.40, 0.68, nc + falha), luz = saturate(0.38 + (na - nb) * 4.6); // o sol vem quase deitado: cada nuvem tem um lado aceso e joga sombra comprida
	float dia = E.sv(-0.20, 0.10, mu), noite = 1.0 - E.sv(-0.16, -0.02, mu); float3 morno = lerp(float3(1.0, 0.42, 0.16), float3(1.0, 0.74, 0.46), E.sv(-0.02, 0.10, mu));
	float3 solo = foto.rgb * 0.55 + float3(0.004, 0.012, 0.026), chao = solo * (lerp(float3(0.55, 0.60, 0.70), morno, 0.3) * dia * 1.1 * (1.0 - 0.75 * tapa) + float3(0.10, 0.13, 0.18));
	float3 v = lerp(float3(0.030, 0.042, 0.064), float3(0.30, 0.34, 0.40), luz) * (0.34 + 0.9 * dia), topo = v + lerp(float3(0.42, 0.48, 0.56), morno, 0.25 + 0.75 * pow(lado, 30.0)) * pow(luz, 1.7) * dia * 0.62; float3 terra = lerp(chao, topo, nuvem * 0.94);
	float3 meio = normalize(s - d); float mar = 1.0 - E.sv(0.04, 0.10, foto.r); terra += morno * (pow(saturate(dot(n, meio)), 700.0) * 1.6 + pow(saturate(dot(n, meio)), 60.0) * 0.16) * (1.0 - nuvem * 0.9) * (0.35 + 0.65 * mar) * pulsa; // o reflexo do sol na água
	float cidade = pow(E.n3(q * 2600.0), 6.0) * (0.25 + 2.4 * pow(E.sv(0.40, 0.95, E.n3(q * 420.0)), 2.0)) * E.sv(0.60, 0.80, E.fb(q * 60.0 + 5.0)); terra += float3(1.0, 0.50, 0.17) * cidade * 9.0 * E.sv(0.04, -0.09, mu) * (1.0 - nuvem * 0.7) * E.sv(0.0, 0.40, d.x); // cidades ainda acesas, embaixo à direita
	float veu = pow(1.0 - NV, 5.0); terra = lerp(terra, lerp(float3(0.03, 0.10, 0.20), float3(0.62, 0.46, 0.34), pow(lado, 26.0)) * (0.10 + 0.90 * doSol), saturate(veu * 0.80)); // perto do horizonte só se vê ar
	float borda = E.sv(0.0, max(fwidth(perto) * 1.5, 0.000001), 1.0 - perto); c = lerp(c, terra + ar * 0.55 * E.sv(0.9925, 1.0, perto), borda);
}
// 4. a subida, vista como ela é: o azul do ar que a altura vai apagando, o sol do dia onde ele estava na arena e o banco de nuvens com volume, que se atravessa por dentro e fica para trás
float dia = 1.0 - E.sv(0.20, 0.52, altura);
if (dia > 0.0)
{
	float km = 0.70 + 14.0 * altura + 400.0 * altura * altura; float3 sd = normalize(float3(dot(solDia, float3(-frente.z, 0.0, frente.x)), solDia.y, dot(solDia, frente))); // a altura de verdade: fura as nuvens em 0,06, passa dos aviões em 0,15 e o céu já é preto em 0,40. sd: o sol da arena no mesmo referencial de d
	float md = dot(d, sd), chao = -1.0; float3 passou = 1.0, corSol = Ar.passa(min(km, 60.0), sd.y) / max(Ar.passa(0.0, sd.y).r, 0.001), L = Ar.visto(min(km, 95.0), d.y, sd.y, md, passou, chao) * 13.0; corSol /= max(corSol.r, 1.0);
	if (chao > 0.0) { float3 brilha = normalize(sd - d); L += passou * (float3(0.010, 0.040, 0.066) + corSol * pow(saturate(brilha.y), 220.0) * 0.9); } // o mar lá embaixo e o reflexo do sol nele
	float lum = dot(L, float3(0.2126, 0.7152, 0.0722)); L /= 1.0 + 0.42 * lum * sqrt(lum);
	float3 luzN = corSol * 1.15, altoN = float3(0.80, 0.92, 1.10) * 0.40, baixoN = float3(0.80, 0.90, 1.04) * 0.25;
	if (noite > 0.0) // a praça: a lua no lugar do sol, a cidade acesa embaixo
	{
		float3 e = lerp(float3(0.040, 0.030, 0.034), float3(0.0045, 0.0065, 0.020), pow(saturate(d.y + 0.05), 0.4)) * (1.0 - 0.7 * E.sv(0.05, 0.35, altura)); if (chao > 0.0) { float3 g = float3(d.xz * chao, 0.0); float bairro = E.sv(0.35, 0.75, E.n3(g * 0.22 + 3.0)), rua = pow(E.n3(g * 5.0), 5.0); e = float3(1.0, 0.56, 0.24) * (0.030 + 1.6 * rua) * bairro * exp(-length(g) * 0.045) + float3(0.004, 0.005, 0.009); }
		L = lerp(L, e, noite); luzN = lerp(luzN, float3(0.70, 0.82, 1.0) * 0.13, noite); altoN = lerp(altoN, float3(0.026, 0.030, 0.046), noite); baixoN = lerp(baixoN, float3(0.100, 0.058, 0.044), noite);
	}
	float resta = 1.0, longeN = 0.0, grao = frac(52.9829189 * frac(dot(floor(Pixel) + 5.588238 * float(View.StateFrameIndexMod8), float2(0.06711056, 0.00583715))));
	float3 nv = Nv.marcha(float3(0.0, km, 0.0), d, sd, float4(0.0, 0.0, furo, 0.0), luzN, altoN, baixoN, 0.0, 24, grao, resta, longeN), veu = exp(-longeN * float3(0.010, 0.016, 0.028));
	float some = 1.0 - E.sv(60.0, 130.0, longeN); L = lerp(L, L * resta + nv * veu + L * (1.0 - resta) * (1.0 - veu), some); // o ar entre a câmera e as nuvens de longe as azula
	float discoDia = smoothstep(0.99980, 0.99992, md) * lerp(34.0, 2.6, noite) + (pow(saturate(md), 380.0) * 2.6 + pow(saturate(md), 48.0) * 0.22) * lerp(1.0, 0.12, noite); L += lerp(corSol, float3(0.86, 0.92, 1.0), noite) * discoDia * resta * (chao > 0.0 ? 0.0 : 1.0);
	c = lerp(c, L, dia);
}
// 5. o sol: o disco, o halo dourado e os raios, que tremem devagar e passam por cima de tudo
float2 volta = normalize(d.xy - s.xy + float2(0.00001, 0.0)); float raios = K.rn(volta * 6.0 + 40.0 + t * 0.05) * K.rn(volta * 15.0 + 90.0 - t * 0.04), risco = pow(raios, 1.5) * 2.6, risca = b < 0.0 && sob > 0.0 ? 0.42 : 0.10 + 0.22 * carga;
float esconde = b < 0.0 ? E.sv(-0.0010, 0.0006, perto - 1.0) : 1.0; // a Terra tapa o que do disco passa do horizonte
c += float3(15.0, 11.5, 7.0) * (1.0 - E.sv(0.026, 0.033, ang)) * esconde * pulsa * E.sv(0.28, 0.50, altura);
c += (float3(1.0, 0.66, 0.30) * exp(-ang * 15.0) * 1.7 + float3(1.0, 0.54, 0.20) * exp(-ang * 6.0) * ((b < 0.0 && sob > 0.0 ? 0.26 : 0.44) + risca * risco) + float3(1.0, 0.44, 0.15) * exp(-ang * 2.6) * (0.055 + 0.22 * risca * risco)) * pulsa * E.sv(0.28, 0.64, altura); // enquanto ainda é dia, quem ilumina é o sol da arena; este nasce depois
return min(c, 16.0);
