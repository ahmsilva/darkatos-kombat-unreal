// O dragão das cenas: escama de carvão com brasa por baixo. A malha é de Ferramentas/cenas/dragao.py e o tubo do corpo, de DKCena.cpp.
// U0 e U1 = lugar na peça parada (z em duas partes); U2 = (tipo + dobra * 0.49, calor); U3 = (volta, fileira). No corpo, tipo 6, a fileira vem em duas partes: U3.y + U2.y
// tipo 0 couro, 1 chifre, dente e garra, 2 olho, 3 escama das patas, 4 crina, 5 língua, 6 corpo. Dobra: 0 escondido, 1 exposto. Volta: de -1 a 1 em torno do membro; no corpo, 0 é o alto das costas
struct FPele
{
	float h(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.x + p.y) * p.z); }
	float n(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h(i), h(i + e.yxx), f.x), lerp(h(i + e.xyx), h(i + e.yyx), f.x), f.y), lerp(lerp(h(i + e.xxy), h(i + e.yxy), f.x), lerp(h(i + e.xyy), h(i + e.yyy), f.x), f.y), f.z); }
	float n3(float3 p) { return n(p) * 0.55 + n(p * 2.1 + 7) * 0.3 + n(p * 4.3 + 3) * 0.15; }
	/** escamas em telha, a de perto da cabeça por cima da seguinte. Devolve (altura, vão entre elas, sorte de cada uma, quanto falta para a ponta) */
	float4 escama(float2 p)
	{
		float l = floor(p.y); float4 r = float4(0, 1, 0, 0);
		for (int i = 1; i >= 0; i--) // de cima para baixo: a primeira que cobre o ponto é a que se vê
		{
			float f = l - i, o = 0.5 * frac(f * 0.5) * 2, c = floor(p.x - o) + 0.5 + o; float2 d = float2(p.x - c, (p.y - f) * 0.56); float x = length(d * float2(1, 1 - 0.18 * abs(d.x) * 2)) / 0.70;
			if (x < 1) { r = float4(0.25 + 0.75 * d.y / 0.70 - 0.55 * d.x * d.x - 0.35 * smoothstep(0.86, 1, x), smoothstep(0.86, 1.0, x), h(float3(c, f, 1.7)), 1 - x); break; }
		}
		return r;
	}
};
FPele F; float3 q = float3(U0, U1.x + U1.y); int tipo = floor(U2.x + 0.002); float dobra = saturate((U2.x - tipo) / 0.49), calor = tipo == 6 ? 0 : U2.y, volta = U3.x, fila = tipo == 6 ? U3.y + U2.y : U3.y;
float some = F.n3(q * 5 + 3), brota = some - nasce * 1.1; Mascara = (tipo == 2 || brota <= 0) && a > frac(52.9829189 * frac(dot(floor(Pixel.xy), float2(0.06711056, 0.00583715)))) ? 1 : 0;
float3 N = normalize(Face), V = normalize(Olhar); if (dot(N, V) < -0.25) N = -N;
// o relevo de cada parte
float alto = 0, vao = 0, acaso = 0.5, forte = 1, brilho = 0.35; float3 tinta = float3(0.060, 0.022, 0.016), couro = F.n3(q * 26);
if (tipo == 6 || tipo == 3)
{
	float barriga = tipo == 6 ? K.sv(0.70, 0.76, abs(volta)) : 0; float4 e = F.escama(tipo == 6 ? float2(volta * 6, fila) : float2(volta * 5, fila * 3.2));
	float p = frac(fila * 0.62 + 0.25 * (1 - abs(volta)) * 4), placa = p * (1 - K.sv(0.90, 1, p)); // as placas da barriga
	alto = lerp(e.x, placa * 1.25, barriga); vao = lerp(e.y, K.sv(0.84, 0.97, p) + (1 - K.sv(0, 0.06, p)), barriga); acaso = lerp(e.z, 0.6, barriga); brilho = 0.40;
	float riscos = F.n(float3((tipo == 6 ? volta * 6 : volta * 5) * 9, fila * 1.3, acaso * 9)), gasto = K.sv(0.45, 0.85, F.n3(q * 9 + acaso)); // cada escama tem nervuras e a ponta gasta
	alto += 0.10 * riscos + 0.10 * couro.x; tinta = lerp(lerp(float3(0.030, 0.013, 0.012), float3(0.085, 0.026, 0.018), acaso) * (0.55 + 0.9 * riscos) + float3(0.13, 0.055, 0.032) * gasto * K.sv(0.45, 0.8, e.x), float3(0.26, 0.090, 0.036) * (0.7 + 0.5 * couro), barriga); forte = 1.5;
	calor = max(calor, 0.22 * barriga);
}
else if (tipo == 1) { alto = 0.35 * sin(fila * 70 + couro.x * 5) * (1 - fila) + 0.5 * F.n3(float3(volta * 9, fila * 3, 1)); tinta = lerp(float3(0.20, 0.085, 0.045), float3(0.72, 0.47, 0.27), K.sv(0.05, 0.9, fila)); brilho = 0.8; forte = 0.35; }
else if (tipo == 4) { float r = F.n(float3(volta * 13, fila * 1.6, floor(q.x * 3))) * 0.6 + F.n(float3(volta * 27, fila * 3, 4)) * 0.4; alto = r; vao = (1 - K.sv(0.20, 0.50, r)) * 0.4; tinta = lerp(float3(0.040, 0.011, 0.010), float3(0.20, 0.028, 0.012), fila); forte = 0.35; brilho = 0.25; }
else if (tipo == 5) { alto = F.n3(q * 40) * 0.6 - 0.8 * (1 - K.sv(0, 0.012, abs(q.x))); tinta = float3(0.42, 0.035, 0.022); brilho = 1; forte = 0.5; }
else { float r = F.n(q * 13); alto = (couro.x * 0.5 + r) * 1.6; vao = (1 - K.sv(0.0, 0.03, abs(r - 0.5))) * 0.18; tinta = lerp(float3(0.040, 0.014, 0.012), float3(0.185, 0.062, 0.034), K.sv(0.25, 0.8, couro.x) * dobra); forte = 0.5; }
float fino = tipo == 4 ? saturate(1.3 - 9 * fwidth(volta)) : tipo == 6 ? saturate(1.6 - 1.6 * fwidth(fila)) : tipo == 3 ? saturate(1.6 - 5 * fwidth(fila)) : saturate(1.4 - 30 * length(fwidth(q))); // de longe o relevo se apaga, em vez de cintilar
float3 px = ddx(Lugar), py = ddy(Lugar), r1 = cross(py, N), r2 = cross(N, px); float det = dot(px, r1), hx = ddx(alto), hy = ddy(alto), um = length(px) + length(py) + 1e-5, passo = (length(ddx(q)) + length(ddy(q))) / um; // passo: unidades do dragão por unidade do mundo
float3 empurra = (hx * r1 + hy * r2) * (det < 0 ? -1.0 : 1.0) * 0.045 * forte * fino / max(1e-5, passo); N = normalize(abs(det) * N - clamp(empurra, -1.6 * abs(det), 1.6 * abs(det)));
// a luz: o fogo do chão por baixo, um resto de céu e o contorno em brasa
float3 cor = lerp(Cor, float3(1, 0.16, 0.02), 0.35), lar = lerp(cor, float3(1, 0.30, 0.035), 0.6), ama = float3(1, 0.62, 0.16);
float nv = saturate(dot(N, V)), baixo = saturate(dot(N, normalize(float3(V.xy * 0.55, -0.75))) * 0.65 + 0.35), cima = saturate(dot(N, normalize(float3(V.y * 0.7 + V.x * 0.4, -V.x * 0.7 + V.y * 0.4, 0.75))) * 0.8 + 0.2), oc = dobra * dobra * (1 - 0.75 * vao * fino);
float3 luz = lar * 2.3 * baixo * baixo + float3(1, 0.62, 0.42) * 1.9 * cima * cima + float3(0.10, 0.07, 0.09), c = tinta * luz * (0.12 + 0.88 * oc);
float3 H1 = normalize(V + normalize(float3(V.xy * 0.55, -0.75))), H2 = normalize(V + normalize(float3(V.y * 0.7 + V.x * 0.4, -V.x * 0.7 + V.y * 0.4, 0.75))); float duro = lerp(18, 70, brilho); c += (lar * pow(saturate(dot(N, H1)), duro) * 1.1 + float3(1, 0.72, 0.5) * pow(saturate(dot(N, H2)), duro) * 0.8) * brilho * oc;
c += cor * pow(1 - nv, 4) * (0.25 + 0.75 * oc) * 0.55;
// a brasa: mora nos vãos e nas dobras, corre da cabeça para a cauda e respira
float corre = F.n3(tipo == 6 ? float3(volta * 2.2, q.z * 1.1 + t * 2.4, q.x * 2) : float3(q.xy * 3, q.z * 3 + t * 2.4)), onda = K.sv(0.47, 0.80, corre), respira = 0.85 + 0.15 * sin(t * 7 + q.z);
float h = vao * fino * (0.05 + 0.80 * onda) + (1 - dobra) * (0.04 + 0.42 * onda) * (tipo == 0 || tipo == 3 ? 1 : 0.3);
if (tipo == 6) h += (1 - fino) * (0.10 + 0.30 * onda);
if (tipo == 4) h = h * 0.35 + calor * calor * calor * (0.30 + 0.62 * onda) + 0.05 * calor; // as pontas da crina viram chama
else if (tipo == 5) h = calor * 0.6;
else if (tipo == 1) h = 0.12 * (1 - K.sv(0, 0.3, fila)) * onda;
else h += calor * calor * (0.62 + 0.35 * onda);
h = saturate(h * respira); c += (lerp(cor * 0.8, lar, K.sv(0.10, 0.45, h)) * K.sv(0.02, 0.4, h) * 2.4 + (ama - lar * 0.4) * K.sv(0.45, 0.95, h) * 3.4) * (tipo == 6 || tipo == 3 ? 1 : 0.9);
if (tipo == 2) // o olho: a pupila pequena dos dragões antigos, dentro de uma íris de ouro que arde
{
	float r = volta * 3.1416, iris = F.n(float3(atan2(q.y - 0.172, q.z - 0.507) * 7, r * 3, 2)); c = lerp(float3(0.40, 0.17, 0.07) * (0.25 + 0.5 * cima), lerp(ama, lar, K.sv(0.25, 0.72, r)) * (0.9 + 1.6 * iris), 1 - K.sv(0.86, 0.94, r)); c *= K.sv(0.24, 0.31, r) * (1 - 0.8 * K.sv(0.76, 0.86, r) * (1 - K.sv(0.92, 1.02, r))); c += pow(saturate(dot(N, H2)), 160) * 5;
}
c += (lar * 3 + ama * 3) * K.sv(0.10, 0, abs(brota)) * (nasce < 0.99 ? 1 : 0); // enquanto ele toma forma, a beirada queima
return c;
