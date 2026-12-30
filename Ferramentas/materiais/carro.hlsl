// os carros de verdade da Praça Sete (Ferramentas/arena/carros_reais.py explica U0, U1, U2 e U3). Dim = meio comprimento, altura, meia largura e raio da roda; Eixo = onde fica a roda da frente e a de trás, e 1 no ônibus.
// Amassado de 0 a 1 raspa a pintura; Mossa0 a Mossa7 = onde a lataria afundou, contado do meio do carro, e quanto; Esmaga0 e Esmaga1 = quanto o carro encolheu pela frente, pela traseira, pelo teto e pelos lados +z e -z (dk::Carro::esmaga); Vidro de 0 a 1 trinca e depois derruba os vidros; Falta = as peças que já caíram, um bit cada (dk::Carro::Peca);
// So = -1 desenha o carro; de 0 a 11, só aquela peça, para ela voar sozinha. Farol acende as luzes; Queimado de 0 a 1 vira carcaça; Roda = quantos metros já rodou.
// DESENHA vale 1 na conta da cor e 0 na que só empurra os pontos (importar.py, hlsl)
// A malha é picada antes (Ferramentas/arena/carros_malha.mjs), senão uma porta de quatro pontos não tem o que dobrar
#define L3(a, b) (abs(K.rn((a) + 3.1) - 0.5) * 2)
float parte = floor(U1.y + 0.5), k = U2.x, peca = floor(U2.y + 0.5), hl = Dim.x; bool roda = peca > 7.5, onibus = Eixo.z > 0.5; float3 l = float3(U0, U1.x);
if (roda) l = float3(U0 * Dim.w + float2(peca > 9.5 ? Eixo.y : Eixo.x, Dim.w), U1.x); // na roda, U0 é contado do meio dela
// como a lataria entorta. A mesma conta empurra os pontos do modelo e, na cor, diz para onde cada pedaço de chapa passou a olhar. É uma só para todas as camadas do lugar (chapa, vidro, forro), senão abririam frestas
struct FLata
{
	FDK K; float4 m[8]; float4 es; float2 lado; float3 dim; float grande, quente, capo, af; // dim: meio comprimento, altura, meia largura; af: quanto este ponto sofreu
	float3 torce(float3 l)
	{
		float3 D = 0, c = float3(l.x, l.y - dim.y * 0.5, l.z), meia = float3(dim.x, dim.y * 0.5, dim.z); af = 0;
		float d1 = K.rn(l.xy * 2.7 + l.z * 1.9), d2 = K.rn(l.zy * 5.3 + l.x * 3.1 + 9), dobra = abs(d1 - 0.5) * 1.3 + abs(d2 - 0.5) * 0.9; // vincos: a chapa dobra em linha, não em curva
		for (int i = 0; i < 8; i++) if (m[i].w > 0) // as covas: fundo chato, parede íngreme e a beira que se levanta
		{
			float3 q = m[i].xyz / meia, fora = normalize(q * q * q + 1e-4), d = c - m[i].xyz; d -= fora * dot(d, fora) * 0.55; float p = length(d) / ((0.34 + 0.42 * m[i].w) * grande) * (0.85 + 0.6 * dobra);
			float cova = exp(-p * p * p), beira = 0.24 * exp(-(p - 1.45) * (p - 1.45) * 7); D -= fora * (cova - beira) * m[i].w; af += (cova + beira) * m[i].w;
		}
		D *= min(1, 1.25 / max(af, 1e-3)) * (0.22 + 0.26 * dobra) * grande; af = min(af, 1.25);
		// a estrutura que cedeu: a frente e a traseira encolhem em sanfona, e o capô se levanta em cabana
		float L = 0.62 * min(dim.x, 2.4), tf = saturate((l.x - dim.x + L) / L), tt = saturate((-l.x - dim.x + L) / L), y = l.y / dim.y, z = l.z / dim.z, alto = smoothstep(0.38, 0.62, y);
		float ef = es.x * (0.72 + 0.56 * K.rn(l.zy * 1.7 + 3)), et = es.y * (0.72 + 0.56 * K.rn(l.zy * 1.7 + 11)), sanfona = sin((l.x + 0.10 * (d1 - 0.5)) * 19 / grande), amassa = ef * tf + et * tt;
		D.x += (et * tt * sqrt(tt) - ef * tf * sqrt(tf)) * 0.62 * grande; D.y += (ef * sin(3.14159 * tf) + et * 0.7 * sin(3.14159 * tt)) * alto * 0.27 * capo - (1 - alto) * (ef * tf * tf + et * tt * tt) * 0.10; D.z += amassa * 0.055 * sanfona * z; D.y += amassa * 0.045 * sanfona * alto;
		// o teto desce, mais no meio, e as colunas abrem para os lados
		float tr = saturate((y - 0.52) / 0.48), er = es.z * (0.8 + 0.4 * K.rn(l.xz * 1.1 + 5)); D.y -= er * tr * dim.y * 0.36 * (1 - 0.35 * z * z) * (0.85 + 0.5 * dobra); D.z += z * er * sin(3.14159 * tr) * 0.12;
		// de lado, a cabine afunda e o carro inteiro verga como uma banana
		float perfil = exp(-l.x * l.x / (dim.x * dim.x * 0.36)) * smoothstep(0.08, 0.42, y), sp = lado.x * saturate(z), sm = lado.y * saturate(-z); D.z += (sm - sp) * (0.30 + 0.12 * dobra) * perfil * grande + (lado.y - lado.x) * 0.10 * (1 - l.x * l.x / (dim.x * dim.x));
		// o fogo empena a chapa e o teto cede. No ônibus a armação segura: a chapa quase não ondula e o teto só afunda entre uma coluna e outra
		float arma = step(1.3, grande); D += float3(d1 - 0.5, (d2 - 0.5) * 0.7, d2 - d1) * quente * lerp(0.085, 0.035, arma); D.y -= tr * quente * lerp(0.055, 0.05 + 0.10 * (0.5 - 0.5 * cos(l.x * 4.19)) * (1 - z * z), arma);
		af += amassa * 0.8 + er * tr + (sp + sm) * perfil; float livre = saturate((l.y - 0.12) * 4); return D * float3(0.5 + 0.5 * livre, livre, 0.4 + 0.6 * livre);
	}
};
FLata Lata; { float4 ms[8] = { Mossa0, Mossa1, Mossa2, Mossa3, Mossa4, Mossa5, Mossa6, Mossa7 }; Lata.m = ms; Lata.K = K; } Lata.es = Esmaga0; Lata.lado = Esmaga1.xy; Lata.dim = Dim.xyz; Lata.grande = onibus ? 1.6 : 1; Lata.quente = Queimado; Lata.capo = Dim.y > 1.8 ? 0.2 : 1; Lata.af = 0;
float giro = Roda / Dim.w; float2 cs = float2(cos(giro), sin(giro)); bool torto = Amassado > 0.001 || Queimado > 0.001 || Mossa0.w > 0; float afunda = 0; float3 dentro = 0;
float3 eixoRoda = float3(peca > 9.5 ? Eixo.y : Eixo.x, Dim.w, (U1.x > 0 ? 1 : -1) * Dim.z * 0.85); // a roda não amassa: vai inteira com o lugar em que está presa
if (torto) { dentro = Lata.torce(roda ? eixoRoda : l); afunda = roda ? 0 : Lata.af; }
#if !DESENHA
if (roda) { float2 r = float2(U0.x * cs.x + U0.y * cs.y, U0.y * cs.x - U0.x * cs.y) - U0; Empurra = TransformLocalVectorToWorld(Parameters, float3(r.x, 0, r.y) * Dim.w * 100 * (So > 7.5 ? 0 : 1)); if (So < -0.5) { float ang = (peca < 9.5 ? Esmaga0.x : Esmaga0.y) * (U1.x > 0 ? 0.55 : -0.35); float3 v = dentro * 0.7; v.y = max(v.y, 0); v.x -= ang * (l.z - eixoRoda.z); v.z += ang * (U0.x + r.x) * Dim.w; Empurra += TransformLocalVectorToWorld(Parameters, v.xzy) * 100; } } // e entorta no eixo
else Empurra = TransformLocalVectorToWorld(Parameters, dentro.xzy) * 100;
#else
float4 a = tA.Sample(tASampler, U3); float3 n = normalize(Face), cor = a.rgb; Aspereza = 0.36; Espelho = 0.5; Metal = 0; Brilho = 0; Verniz = 0; Mascara = 1;
float2 fl = float2(l.x * 1.7 + (l.z > 0 ? 7 : 0), l.y * 2.1 + l.z); float luz = dot(a.rgb, float3(0.3, 0.6, 0.1)), pinta = 0; if (Pintura.r + Pintura.g + Pintura.b < 0.02) Pintura = 0.02;
if (roda && So < 7.5) { float3 ex = TransformLocalVectorToWorld(Parameters, float3(1, 0, 0)), ey = TransformLocalVectorToWorld(Parameters, float3(0, 1, 0)), ez = TransformLocalVectorToWorld(Parameters, float3(0, 0, 1)), e = float3(dot(n, ex), dot(n, ey), dot(n, ez)); e.xz = float2(e.x * cs.x + e.z * cs.y, e.z * cs.x - e.x * cs.y); n = normalize(TransformLocalVectorToWorld(Parameters, e)); } // o relevo gira com a roda
if (parte < 0.5) // por fora: lataria, borrachas, frisos e placa. O alfa da foto diz onde é tinta; ali o cinza 0,7 é tinta limpa
{
	pinta = a.a; float3 tinta = Pintura.rgb * a.rgb / 0.448; float flocos = K.hh(floor(l.xy * 420) + l.z) * saturate(1 - Fundo * 0.0012); tinta *= 0.92 + 0.16 * flocos; cor = lerp(cor, tinta, pinta); // tinta metálica debaixo do verniz
	Metal = 0.12 * pinta; Verniz = pinta; Aspereza = lerp(lerp(0.72, 0.30, K.sv(0.30, 0.7, luz)), 0.34, pinta);
	float po = K.rn(fl * 2) * smoothstep(0.75, 0.22, l.y) + 0.16 * K.rn(fl * 0.8 + 5); cor = lerp(cor, float3(0.10, 0.09, 0.08), po * 0.42); Aspereza = lerp(Aspereza, 0.75, po * 0.6); Verniz *= 1 - 0.6 * po; // sujeira da rua, mais embaixo
}
else if (parte < 1.5) { if (k < 0.5) { cor = max(cor, 0.012) * 0.8; Aspereza = 0.88; Espelho = 0.2; } else { Metal = 0.75 * K.sv(0.10, 0.40, luz); Aspereza = 0.36; } } // pneu e aro
else if (parte < 2.5) // o fundo: chapa com nervuras, escapamento, eixos, cárter e tanque
{
	float2 p = l.xz; cor = 0.030 * (0.6 + 0.8 * K.rn(p * 3)); Aspereza = 0.85; float nerv = smoothstep(0.03, 0.0, abs(frac(p.x * 2.2) - 0.5) - 0.40); cor *= 0.75 + 0.5 * nerv;
	float cano = abs(p.y - 0.18 - 0.10 * smoothstep(-0.2, 0.3, p.x)), curva = 1 - saturate(cano / 0.045), abafa = step(abs(p.x + hl * 0.62), 0.30) * step(abs(p.y - 0.18), 0.13), metal = max(step(0.01, curva) * step(p.x, Eixo.x), abafa);
	float eixoT = max(step(abs(p.x - Eixo.x), 0.05), step(abs(p.x - Eixo.y), 0.05)), carter = step(abs(p.x - Eixo.x), 0.32) * step(abs(p.y), 0.30), tanque = step(abs(p.x + hl * 0.36), 0.28) * step(abs(p.y + 0.22), 0.30);
	cor = lerp(cor, 0.05, tanque); cor = lerp(cor, 0.09, max(eixoT, carter)); cor = lerp(cor, float3(0.24, 0.20, 0.16) * (0.5 + 0.5 * K.rn(p * 12)), metal); Metal = 0.7 * max(metal, max(eixoT, carter)); Aspereza = lerp(Aspereza, 0.5, Metal);
}
else if (parte < 3.5) { if (k > -0.5) { cor = k < 0.5 ? 0.028 : k < 1.5 ? 0.045 : 0.16; cor *= 0.6 + 0.8 * K.rn(fl * 9); } Metal = k > 1.5 ? 0.8 : k > -0.5 && k < 0.5 ? 0.5 : 0; Aspereza = k < 1.5 ? 0.75 : 0.4; } // motor, bancos, forro
else if (parte < 4.5) // vidro escuro, que trinca em teia e cai por painel
{
	cor = 0.008; Aspereza = 0.05; Espelho = 0.7; if (onibus) Brilho = float3(0.85, 0.95, 1) * 0.24 * Farol * (0.35 + 0.65 * K.rn(l.xy * float2(2, 4))) * K.sv(1.0, 1.7, l.y);
	float some = Vidro - 0.30 - 0.6 * K.hh(float2(k, 3.7)); float2 pl = abs(l.x) > hl * 0.93 || (!onibus && abs(l.z) < Dim.z * 0.55) ? l.zy * float2(1, 1.6) : l.xy; if (some > 0 && K.hh(floor(pl * 11 + K.rn(pl * 6) * 2)) < 0.90 + some) Mascara = 0; // o vidro caiu; sobram cacos presos
	float v = abs(K.rn(pl * 7 + K.rn(pl * 19) * 1.5) - 0.5), trinca = (1 - smoothstep(0.008, 0.03, v)) * saturate(Vidro * 5 - 0.3); cor = lerp(cor, 0.42, trinca); Aspereza = lerp(Aspereza, 0.6, trinca);
}
else if (parte < 5.5) { Aspereza = 0.08; Verniz = 1; Brilho = float3(1, 0.90, 0.74) * Farol * step(afunda, 0.3) * (1.4 + 11 * luz * luz); }
else if (parte < 6.5) { Aspereza = 0.12; Verniz = 1; Brilho = float3(1, 0.035, 0.02) * Farol * step(afunda, 0.3) * (1.2 + 5 * Freio) * saturate(a.r * 1.6 + 0.15); }
else // o letreiro do ônibus: letras de pontinhos de luz
{
	cor = 0.01; Aspereza = 0.3; float2 g = float2(abs(l.x) > hl * 0.8 ? l.z : l.x, l.y) * 34, q = floor(g); float letra = floor(q.x / 6), col = q.x - letra * 6; float lin = q.y - floor(q.y / 9) * 9, aceso = step(0.42, K.hh(float2(letra * 5 + min(col, 4 - col + step(3, K.hh(letra.xx + 2) * 6)), floor(lin * 0.5) + letra * 3))) * step(col, 4.5) * step(1, lin) * step(lin, 7.5);
	Brilho = float3(1, 0.46, 0.06) * 5 * aceso * (1 - K.sv(0.20, 0.45, length(frac(g) - 0.5))) * Farol * step(afunda, 0.4);
}
float raspa = K.sv(0.62, 0.72, K.rn(fl * 2.3) * 0.40 + K.rn(fl * float2(4, 60)) * 0.60 + afunda * 0.16 - 0.06) * saturate(afunda * 2.0 + Amassado * 0.25) * pinta; cor = lerp(cor, float3(0.30, 0.29, 0.28), raspa); Aspereza = lerp(Aspereza, 0.55, raspa); Metal = lerp(Metal, 0.45, raspa); Verniz *= 1 - raspa; // só onde bateu a tinta sai, em riscos
if (parte < 0.5) cor *= 1 - 0.30 * saturate(afunda) * L3(fl * 2.1, 0);
if (So > -0.5) { if (abs(peca - So) > 0.25) Mascara = 0; } else if (peca > -0.5 && fmod(floor(Falta / exp2(peca) + 0.001), 2) > 0.5) Mascara = 0;
if (Parameters.TwoSidedSign < 0 && parte < 3.5) { cor = 0.018; Aspereza = 0.85; Metal = 0.2; Verniz = 0; Brilho = 0; } // o avesso da lataria
// queimado: a foto da chapa descascada e enferrujada (Ferramentas/arena/queimado.mjs), com o relevo e a aspereza dela, vista pelos três lados do carro; por cima, a fuligem, a cinza e o que sobrou da tinta. A brasa só acende na beirada das cascas
float3 rel = 0, lx = ddx(l), ly = ddy(l); // rel: o relevo da foto, contado no carro
if (Queimado > 0.01)
{
	float3 qx = normalize(TransformLocalVectorToWorld(Parameters, float3(1, 0, 0))), qy = normalize(TransformLocalVectorToWorld(Parameters, float3(0, 0, 1))), qz = normalize(TransformLocalVectorToWorld(Parameters, float3(0, 1, 0))), qw = pow(abs(float3(dot(n, qx), dot(n, qy), dot(n, qz))) + 1e-3, 6); qw /= qw.x + qw.y + qw.z; float2 cabe = float2(0.55, -0.55); // a foto tem 1,8 m
	float4 ca = tQ.SampleGrad(tQSampler, l.zy * cabe, lx.zy * cabe, ly.zy * cabe) * qw.x + tQ.SampleGrad(tQSampler, l.xz * cabe, lx.xz * cabe, ly.xz * cabe) * qw.y + tQ.SampleGrad(tQSampler, l.xy * cabe, lx.xy * cabe, ly.xy * cabe) * qw.z;
	float4 ra = tQn.SampleGrad(tQnSampler, l.zy * cabe, lx.zy * cabe, ly.zy * cabe), rb = tQn.SampleGrad(tQnSampler, l.xz * cabe, lx.xz * cabe, ly.xz * cabe), rc = tQn.SampleGrad(tQnSampler, l.xy * cabe, lx.xy * cabe, ly.xy * cabe); float2 ga = ra.xy * 2 - 1, gb = rb.xy * 2 - 1, gc = rc.xy * 2 - 1, az = ra.zw * qw.x + rb.zw * qw.y + rc.zw * qw.z;
	float q = saturate(Queimado * (0.88 + 0.3 * K.rn(fl * 2))), sobe = l.y / Dim.y, g1 = K.rn(fl * 0.55 + 3), g2 = K.rn(fl * 1.7 + 8);
	float fuligem = K.sv(0.40, 0.78, g1 * 0.55 + g2 * 0.30 + (0.5 - az.y) * 0.45 + 0.20 * K.sv(0.32, 0.05, sobe) + 0.16 * K.sv(0.55, 0.80, sobe)), cinza = K.sv(0.56, 0.80, g2 * 0.5 + K.rn(fl * 0.9 + 17) * 0.5) * (1 - fuligem), resta = pinta * K.sv(0.58, 0.72, K.rn(fl * 0.8 + 21) * 0.7 + 0.3 * (1 - sobe)) * (1 - fuligem); // escurece embaixo e acima das janelas, por onde o fogo saiu
	float3 chapa = ca.rgb * (0.65 + 0.7 * g2); chapa = lerp(chapa, cor * 0.28, resta * 0.7); chapa = lerp(chapa, float3(0.150, 0.145, 0.138) * (0.55 + 0.9 * az.y), cinza * 0.55); chapa = lerp(chapa, 0.011 + 0.010 * az.y, fuligem * 0.88);
	if (parte > 0.5 && parte < 1.5 && k < 0.5) chapa = 0.013 + 0.012 * g2; else if (parte > 3.5) chapa = 0.010; else if (parte > 1.5 || Parameters.TwoSidedSign < 0) chapa *= 0.45; // a borracha que derreteu, o vidro e o que fica lá dentro
	cor = lerp(cor, chapa, q); Aspereza = lerp(Aspereza, lerp(az.x, 0.94, fuligem), q); Espelho = lerp(Espelho, 0.35, q); Metal *= 1 - q; Verniz *= 1 - q; Brilho *= 1 - q;
	rel = float3(gb.x * qw.y + gc.x * qw.z, ga.y * qw.x + gc.y * qw.z, ga.x * qw.x + gb.y * qw.y) * 1.1 * q * (parte > 3.5 ? 0 : 1);
	float viva = K.sv(lerp(0.88, 0.52, Brasa), lerp(0.98, 0.74, Brasa), K.rn(fl * 1.3 + T * 0.06)) * Brasa; Brilho += lerp(float3(0.6, 0.05, 0.008), float3(1, 0.30, 0.05), Brasa) * 5 * ca.a * viva * q * (parte < 2.5 ? 1 : 0); // ca.a são linhas finas: de longe somem
}
if (torto && !roda && afunda + Queimado > 0.02) // para onde a chapa dobrada olha: anda um pouquinho para cada lado e vê onde os dois vizinhos foram parar
{
	float3 ex = normalize(TransformLocalVectorToWorld(Parameters, float3(1, 0, 0))), ey = normalize(TransformLocalVectorToWorld(Parameters, float3(0, 0, 1))), ez = normalize(TransformLocalVectorToWorld(Parameters, float3(0, 1, 0))), nl = float3(dot(n, ex), dot(n, ey), dot(n, ez)), t1 = normalize(abs(nl.y) < 0.9 ? cross(nl, float3(0, 1, 0)) : cross(nl, float3(1, 0, 0))), t2 = cross(nl, t1);
	float h = 0.012 + 0.0012 * Fundo * 0.01; float3 d1 = t1 * h + Lata.torce(l + t1 * h) - dentro, d2 = t2 * h + Lata.torce(l + t2 * h) - dentro, c = cross(d1, d2); float cl = length(c); if (cl > 1e-9) { c /= cl; float quina = saturate(1 - dot(c, nl)); n = normalize(ex * c.x + ey * c.y + ez * c.z); cor *= 1 - 0.25 * quina; }
}
if (Queimado > 0.01) n = normalize(n + TransformLocalVectorToWorld(Parameters, rel.xzy));
n *= Parameters.TwoSidedSign < 0 ? -1 : 1; Normal = n;
#undef L3
return cor;
#endif
return 0;
