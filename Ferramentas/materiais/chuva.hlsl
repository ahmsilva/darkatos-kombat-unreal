// a chuva da tempestade do Boris. Cada gota é uma placa que o material põe no lugar: elas vivem numa caixa em volta de quem olha, que se repete, mas ficam paradas no mundo enquanto caem; a câmera anda por entre elas. Quem conta quanto já caiu é ADKChuva
// U0: canto da placa (x de -1 a 1, y de 0 a 1); U1 e U2.x: sorteio do lugar; U2.y: a vez dela, que só cai se for menor que Quanta; U3: tipo (0 gota, 1 cortina ao longe, 2 respingo no chão) e outro sorteio
float3 cam = WSDemote(Olho), s = float3(U1, U2.x), rumo = normalize(Vel), P = cam; float tipo = U3.x, sorte = U3.y, x = U0.x, y = U0.y, alfa = 0, tem = tipo < 0.5 ? Quanta.x : tipo < 1.5 ? Quanta.y : Quanta.z;
if (U2.y < tem)
{
	if (tipo < 1.5)
	{
		bool perto = tipo < 0.5 && sorte < 0.42, manto = tipo > 0.5; float3 B = manto ? float3(13000, 13000, 6000) : perto ? float3(1400, 1400, 1100) : float3(4600, 4600, 2800);
		float3 rel = (frac((s * B + Andou * (0.86 + 0.28 * frac(sorte * 57)) - cam) / B) - 0.5) * B; float longe = length(rel), fina = 0.22 + 0.16 * frac(sorte * 31), meio = manto ? 170 : max(fina, longe * 0.00085), comp = manto ? 900 : perto ? 44 : 85; // nunca mais fina do que um ponto da tela: clareia menos em vez de sumir e voltar
		P = cam + rel + normalize(cross(rumo, rel) + float3(0, 0.0001, 0)) * x * meio + rumo * (y - 0.5) * comp;
		if (manto)
		{
			float u = x * 9 + sorte * 40, c = floor(u), f = frac(u) - 0.5, h = K.hh(float2(c, floor(sorte * 977))), q = frac(y * (1.5 + h) + h * 7);
			alfa = exp(-f * f * 60) * K.sv(0, 0.5, q) * (1 - K.sv(0.5, 1, q)) * (1 - x * x) * sin(3.14159 * y) * 0.12 * K.sv(1500, 3000, longe) * (1 - K.sv(4500, 6300, longe)) * saturate((FundoCena - Fundo) / 300);
		}
		else alfa = (1 - x * x) * K.sv(0, 0.7, y) * (1 - K.sv(0.88, 1, y)) * 0.44 * sqrt(fina / meio) * K.sv(60, 170, longe) * (1 - K.sv(0.34 * B.x, 0.5 * B.x, longe));
	}
	else // respingo: metade é um anel deitado que se abre, metade são gotinhas que pulam
	{
		float fase = Relogio * (2.2 + 1.6 * sorte) + s.z * 31, n = floor(fase), q = frac(fase); float2 onde = float2(K.hh(s.xy * 913 + n), K.hh(s.yx * 771 + n * 1.7 + 5)) * 2600, rel = (frac((onde - cam.xy) / 2600) - 0.5) * 2600; P = float3(cam.xy + rel, 0); float alto;
		if (frac(sorte * 13) < 0.5) { float abre = lerp(1.5, 9, sqrt(q)), v = y * 2 - 1, r = (length(float2(x, v)) - 0.78) * 9; alto = 5; P += float3(x * abre, v * abre, alto); alfa = exp(-r * r) * (1 - q) * 0.42; }
		else
		{
			alto = 2 + y * 11; P += float3(normalize(float2(rel.y, -rel.x) + 0.001) * x * 6, alto);
			for (int k = 0; k < 4; k++) { float2 g = float2((k - 1.5) * 0.5 * q, 4 * q * (1 - q) * (0.45 + 0.45 * K.hh(float2(k, floor(sorte * 977))))); alfa += 1 - K.sv(0.05, 0.15, length(float2(x - g.x, (y - 0.06 - g.y) * 1.8))); }
			alfa = saturate(alfa) * (1 - q * q) * 0.55;
		}
		float cai = (FundoCena - Fundo) / max(Fundo, 1) * (cam.z - alto); alfa *= (1 - K.sv(900, 1300, length(rel))) * (1 - K.sv(1200, 2500, cam.z)) * (1 - K.sv(22, 45, abs(cai))); // cai: quanto o chão de verdade está abaixo; dentro de cratera, no mar e na beira não há respingo no ar
	}
}
Vai = P - WSDemote(Solto); Alfa = alfa * 0.45; // quase só soma luz: aparece contra o escuro e não suja o claro
return Cor * alfa;
