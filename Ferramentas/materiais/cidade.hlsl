// Os prédios, as casas e as árvores que se veem além da Praça Sete (Ferramentas/arena/cidade.mjs explica U0, U1 e U2). Não há foto: as janelas são contas, e por trás delas há quartos de mentira, com fundo, para ninguém ver um desenho colado na parede.
// O segredo é a distância: quando as janelas ficam pequenas demais para a tela, elas se juntam de duas em duas, de quatro em quatro..., e a fachada não vira chuvisco nem cinza. Nada aqui pode piscar: cada grupo tem pelo menos dois ou três pontos da tela, acende conforme uma janela que já era dele, tem a beira suave (J.c),
// e o tamanho dos grupos só depende de quão longe o prédio está. Se dependesse de para onde a câmera olha, do zoom ou da resolução, que muda sozinha no meio da luta, a cidade inteira trocaria de janelas a cada golpe.
// O modelo vai em Nanite, que troca os triângulos conforme a distância: o tamanho do ponto da tela vem de conta (ponto), não de ddx, que falharia na beira de cada triângulo.
struct FJanela { /* quanto do ponto da tela, de largura w em volta de x, cai entre a e b */ float c(float a, float b, float x, float w) { w = max(w, 1e-4); return saturate((min(b, x + w * 0.5) - max(a, x - w * 0.5)) / w); } }; FJanela J;
float3 n = normalize(Face), cor = 0.1; float tipo = floor(U1.y + 0.5), s = (floor(frac(U1.x) * 1024 + 0.5)) / 1024, longe = Fundo * 0.01; Brilho = 0; Aspereza = 0.9; Espelho = 0.2;
float ponto = longe * 2 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w, deitado = max(abs(dot(n, Olhar)), 0.06); // ponto: quantos metros cabem num ponto da tela
float reta = longe / max(-dot(Olhar, ResolvedView.ViewForward), 0.35), firme = max(reta * 0.00075, ponto * 0.6); // reta: a distância de verdade, que não muda quando a câmera gira; firme: um ponto da tela comum a essa distância
float fura = min(exp2(max(reta - 140, 0) * NevoaLonge * 0.55), 7); // as luzes vencem parte da névoa, como de noite de verdade
float s2 = frac(s * 57.31), s3 = frac(s * 191.7), s4 = frac(s * 733.3); bool escritorio = s2 > 0.62; float3 rua = float3(1, 0.60, 0.30);
float3 tons[8] = { float3(0.36, 0.32, 0.26), float3(0.27, 0.265, 0.25), float3(0.45, 0.42, 0.36), float3(0.20, 0.21, 0.225), float3(0.33, 0.24, 0.17), float3(0.50, 0.49, 0.46), float3(0.40, 0.33, 0.27), float3(0.24, 0.27, 0.28) }; float3 parede = tons[(int)(s3 * 7.99)] * (0.75 + 0.5 * s4);
if (tipo < 0.5) // parede: U0.x conta janelas, U0.y conta metros
{
	float alto = U2.x, larga = max(U2.y, 1); float2 vao = float2(larga, 3.9), u = float2(U0.x * larga, U0.y), c = float2(U0.x, U0.y / 3.9); bool casa = alto < 7.5;
	float3 lado = normalize(float3(-n.y, n.x, 0) + float3(1e-5, 0, 0)); float empe = abs(Olhar.z), reto = max(abs(dot(Olhar, n)), 0.06), viesL = abs(dot(Olhar, lado));
	float2 estica = float2(sqrt(1 + viesL * viesL / (reto * reto)), sqrt(1 + empe * empe / (reto * reto))) / vao, w = ponto * estica; float nivel = max(log2(max(estica.x, estica.y) * firme * 3.5), 0), a = floor(nivel), mist = frac(nivel); // nivel: quantas vezes juntar as janelas
	float acesas = (escritorio ? 0.16 : 0.27) * (0.5 + s3) * (casa ? 1.5 : 1), luzes[2], liga[2]; float3 tomDe[2];
	float2 j0 = escritorio ? float2(0.06, 0.94) : float2(0.24, 0.76), k0 = float2(0.30, 0.82);
	for (int i = 0; i < 2; i++)
	{
		float g = exp2(a + i); float2 k = floor(c / g), f = c / g - k, wg = w / g; k *= g; float h = K.hh(k + s * 311), h2 = K.hh(k.yx + s * 97 + 5), fileira = escritorio && K.hh(float2(k.y, s * 71)) > 0.90 ? 0.75 : 0; // no escritório, às vezes o andar inteiro ficou aceso
		float cabe = a + i < 0.5 ? J.c(j0.x, j0.y, f.x, wg.x) * J.c(k0.x, k0.y, f.y, wg.y) : J.c(0.2, 0.8, f.x, wg.x) * J.c(0.2, 0.8, f.y, wg.y);
		liga[i] = step(1 - max(acesas, fileira), h); luzes[i] = liga[i] * cabe * (0.35 + 1.1 * h2); tomDe[i] = h2 > 0.72 ? float3(0.74, 0.88, 1) : h2 > 0.30 ? float3(1, 0.68, 0.36) : float3(1, 0.82, 0.58);
	}
	float tem = J.c(casa ? 0.2 : 4.0, alto - (casa ? 0.3 : 1.2), u.y, w.y * 3.9); float3 jan = lerp(tomDe[0] * luzes[0], tomDe[1] * luzes[1], mist) * tem; Brilho = jan * 0.95 * fura;
	float2 f0 = frac(c); float some = saturate(max(w.x, w.y) * 5 - 0.6), pertinho = (1 - K.sv(0.05, 0.16, max(w.x, w.y))) * tem; cor = parede;
	float vidro = J.c(j0.x, j0.y, f0.x, w.x) * J.c(k0.x, k0.y, f0.y, w.y) * tem;
	if (pertinho > 0.01) // de perto: o vão tem 22 cm de fundo, e atrás do vidro há um cômodo
	{
		float3 v = float3(-dot(Olhar, lado), -Olhar.z, max(dot(Olhar, n), 0.06)); // para onde o olhar segue, contado na parede: para o lado em que U0.x cresce, para cima e para dentro. cidade.mjs põe todas as paredes no mesmo giro
		 float2 m0 = f0 * vao, lo = float2(j0.x, k0.x) * vao, hi = float2(j0.y, k0.y) * vao, no = m0 + v.xy / v.z * 0.22; float noVao = step(max(w.x, w.y), 1) * step(lo.x, m0.x) * step(m0.x, hi.x) * step(lo.y, m0.y) * step(m0.y, hi.y);
		float naBeira = noVao * (1 - step(lo.x, no.x) * step(no.x, hi.x) * step(lo.y, no.y) * step(no.y, hi.y)); // bateu na lateral do vão antes de chegar ao vidro
		float2 qj = saturate((no - lo) / (hi - lo)), bj = min(qj, 1 - qj) * (hi - lo), wm = w * vao; float h3 = K.hh(floor(c) + s * 53 + 2), acesa = liga[0];
		float caixilho = max(1 - smoothstep(0.05, 0.05 + 1.5 * wm.x, bj.x), max(1 - smoothstep(0.05, 0.05 + 1.5 * wm.y, bj.y), 1 - smoothstep(0.025, 0.025 + 1.5 * wm.x, abs(qj.x - (h3 > 0.5 ? 0.5 : 0.34)) * (hi.x - lo.x))));
		float3 sala = float3((hi - lo) + float2(1.2, 1.0), 3.4), o = float3(no - lo + float2(0.6, 0.7), 0), d = float3(v.xy, v.z), t3 = (step(0, d) * sala - o) / (d + 2e-4 * (1 - step(1e-4, abs(d)))); float t = min(t3.x, min(t3.y, t3.z)); float3 p = o + d * t; // o cômodo: fundo, lados, piso e teto
		float2 naFace = t == t3.z ? p.xy : t == t3.x ? p.zy : p.xz; float mobilia = t == t3.z ? step(0.62, K.hh(floor(naFace * float2(1.1, 1.3)) + h3 * 90)) * step(naFace.y, 2.0) : 0, teto = t == t3.y && d.y > 0 ? 1 : 0;
		float claro = (0.35 + 0.65 * saturate(p.y / sala.y)) * (1 - 0.35 * p.z / sala.z) * (1 - 0.6 * mobilia) + teto * (0.5 + 2.2 * (1 - smoothstep(0.1, 0.5, length(p.xz - sala.xz * 0.5))));
		float pano = step(h3, 0.45) * step(qj.x < 0.5 ? qj.x : 1 - qj.x, 0.1 + 0.4 * frac(h3 * 7.7)); claro = lerp(claro, 0.62 + 0.10 * sin(no.x * 42), pano);
		float3 dentro = tomDe[0] * (0.35 + 1.1 * K.hh(floor(c).yx + s * 97 + 5)) * acesa * claro * 0.95 * fura * (1 - caixilho); Brilho = lerp(Brilho, noVao * (1 - naBeira) * dentro + naBeira * acesa * tomDe[0] * 0.06, pertinho * (1 - mist * step(0.5, nivel)));
		cor = lerp(cor, parede * (no.y > hi.y ? 0.25 : no.y < lo.y ? 0.95 : 0.55), naBeira * pertinho); vidro = lerp(vidro, noVao * (1 - naBeira) * (1 - 0.7 * caixilho), pertinho);
		cor *= 1 - pertinho * (1 - noVao) * 0.35 * (1 - smoothstep(0.02, 0.05 + w.y, abs(f0.y - 0.02))); cor *= 1 + pertinho * 0.25 * step(lo.x - 0.1, m0.x) * step(m0.x, hi.x + 0.1) * step(abs(m0.y - lo.y + 0.06), 0.06); // a junta de cada andar e o peitoril
		if (!escritorio && K.hh(floor(c) + s * 23 + 8) > 0.72) { float2 ac = abs(m0 - float2(vao.x * 0.5, lo.y - 0.42)) - float2(0.38, 0.24); float e = max(ac.x, ac.y); cor = lerp(cor, e > -0.05 ? 0.10 : 0.30 - 0.12 * step(0.5, frac(m0.y * 14)), step(e, 0) * pertinho); } // o ar-condicionado embaixo de algumas
	}
	vidro = lerp(vidro, 0.29 * tem, some); cor = lerp(cor, 0.025, vidro * 0.85); Aspereza = lerp(0.9, 0.18, vidro * (1 - some)); Espelho = lerp(0.2, 0.5, vidro * (1 - some));
	cor *= 0.78 + 0.35 * K.rn(float2(u.x * 0.6, u.y * 0.07) + s * 40); // o que escorreu da chuva
	Brilho += cor * rua * exp(-max(u.y - 2, 0) / 13.0) * 0.30; // a luz da rua que sobe pela parede
	if (!casa && u.y < 4.0) { float q = floor(U0.x / 2), hq = K.hh(float2(q, s * 90)), aberta = step(0.62, hq), x = frac(U0.x / 2) * 2 * larga; float3 tom = lerp(float3(1, 0.72, 0.42), float3(0.8, 0.9, 1), step(0.6, K.hh(float2(q, s * 20)))); // as lojas: vitrine acesa, porta de aço e letreiro
		float vitrine = J.c(0.25, 2.7, u.y, w.y * 3.9) * J.c(0.25, 2 * larga - 0.25, x, w.x * larga), placa = J.c(2.95, 3.5, u.y, w.y * 3.9) * J.c(0.3, 2 * larga - 0.3, x, w.x * larga), letra = saturate(w.x * larga * 4 - 0.4); float3 neon = K.hh(float2(q, s * 7)) > 0.5 ? float3(1, 0.25, 0.12) : float3(0.35, 0.65, 1);
		Brilho += lerp(tom * vitrine * (0.35 + 0.5 * K.rn(float2(x * 2.2, u.y * 1.6) + q * 9)), tom * 0.3, some) * aberta + neon * placa * step(0.45, hq) * 0.8 * (0.5 + 0.9 * lerp(step(0.45, K.hh(floor(float2(x * 3.2, 0)) + q)), 0.55, letra)) * (1 - some); cor *= 1 - 0.35 * vitrine * (1 - aberta) * step(0.5, frac(u.y * 7)) * (1 - some); }
	if (alto > 45 && s4 > 0.86) { float3 neon = s3 > 0.66 ? float3(1, 0.12, 0.06) : s3 > 0.33 ? float3(0.15, 0.45, 1) : float3(1, 0.95, 0.85); Brilho += neon * 1.8 * fura * J.c(alto - 4.0, alto - 1.4, u.y, w.y * 3.9) * step(K.hh(floor(u.xx / 14) + s), 0.5); } // letreiro no alto
}
else if (tipo < 1.5) // telhado: laje manchada, manta com emendas ou telha, conforme o prédio. Nas casas (U2.x = 1), U0.y conta metros desde a cumeeira
{
	float w = ponto / deitado; bool telha = U2.x > 0.5;
	if (telha) { cor = (s2 > 0.25 ? float3(0.150, 0.066, 0.040) : float3(0.120, 0.118, 0.112)) * (0.65 + 0.7 * s4) * (0.6 + 0.8 * K.rn(U0 * 0.7 + s * 50)); float f = saturate(1 - w * 3); cor *= 1 - f * 0.45 * (1 - smoothstep(0.0, 0.10 + w, abs(frac(U0.x / 0.33) - 0.5) * 0.66)) - f * 0.25 * step(0.9, frac(U0.y / 0.42)); }
	else
	{
		float2 g = U0 / 3.1, e = abs(frac(g) - 0.5); cor = 0.13 * (0.55 + 0.7 * s) * (0.55 + 0.6 * K.rn(U0 * 0.21) + 0.3 * K.rn(U0 * 0.9 + 5)); if (s2 > 0.80) cor *= float3(1.55, 0.80, 0.58);
		float junta = s2 > 0.55 ? 1 - smoothstep(0.02, 0.02 + w / 3.1, 0.5 - e.x) : 1 - smoothstep(0.015, 0.015 + w / 3.1, 0.5 - max(e.x, e.y)); cor *= 1 - 0.4 * junta * saturate(1 - w * 0.9); float poca = K.sv(0.60, 0.68, K.rn(U0 * 0.13 + 40 * s)); cor *= 1 - 0.45 * poca; Aspereza = lerp(0.9, 0.35, poca);
	}
	Brilho = cor * float3(0.16, 0.10, 0.07);
}
else if (tipo < 2.5) { cor = parede * lerp(U2.x, 0.8, saturate(ponto * 2.5 - 0.3)) * /* de longe, a laje fina tem a cor da parede: uma risca clara menor que um ponto da tela pisca */ (0.82 + 0.3 * K.rn(float2(U0.x * 3, U0.y * 0.3) + s * 30)); Brilho = cor * rua * exp(-max(U0.y - 2, 0) / 13.0) * 0.30 * (n.z < -0.5 ? 1.6 : 1); } // laje, sacada, pilar, poste: por baixo pega mais a luz da rua
else // copa: folhas em tufos, mais claras por baixo, onde a lâmpada pega
{
	float2 q = float2(U0.x + U2.x * 0.6, U0.y); float f = K.rn(q * 1.3 + s * 60) * 0.55 + K.rn(q * 3.7 + 9) * 0.45 * saturate(1.5 - ponto * 4) + 0.22 * saturate(ponto * 4 - 0.5); cor = lerp(float3(0.014, 0.026, 0.010), float3(0.060, 0.078, 0.026), f * f * 1.4) * (0.8 + 0.5 * s4); Espelho = 0.12;
	Brilho = cor * rua * (0.9 * saturate(0.35 - n.z * 0.75) + 0.08) * (0.5 + f);
}
return cor;
