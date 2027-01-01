// O Amaterasu carboniza o corpo: a última conta de cada material de lutador, por cima de tudo o que ele já tinha (quem a põe é carbonizar(), em importar.py).
// Carvao, de 0 a 1, é a hora do incêndio; cada ponto pega na hora dele, conforme a distância até onde o fogo começou naquele lutador (Foco1 e Foco2: lugar no modelo em repouso, em cm, e atraso). Brasa: quanto as rachaduras ainda ardem.
// Antes: o ponto no modelo em repouso. Pele, pano, metal e cabelo queimam cada um de um jeito, e quem diz o que é o quê é a cor, como em acabamento.hlsl.
Aspereza = Asp; Relevo = Rel; Metal = Met; Brilho = Bri; Passa = Pas; Mascara = Mas;
#ifdef FINO_
SubCor = Sub;
#endif
[branch] if (Carvao <= 0.001) return Cor;
struct FDKCarvao
{
	float3 h3(float3 p) { p = frac(p * float3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return frac((p.xxy + p.yxx) * p.zyx); }
	float rn3(float3 p)
	{
		float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1);
		return lerp(lerp(lerp(h3(i).x, h3(i + e.yxx).x, f.x), lerp(h3(i + e.xyx).x, h3(i + e.yyx).x, f.x), f.y), lerp(lerp(h3(i + e.xxy).x, h3(i + e.yxy).x, f.x), lerp(h3(i + e.xyy).x, h3(i + e.yyy).x, f.x), f.y), f.z);
	}
	/** placas do carvão: a distância até a fenda mais próxima e um número sorteado para cada placa */
	float2 placas(float3 p)
	{
		float3 i = floor(p), f = frac(p); float a = 9, b = 9, qual = 0;
		for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++) for (int z = -1; z <= 1; z++) { float3 g = float3(x, y, z), o = h3(i + g), r = g + o - f; float d = dot(r, r); if (d < a) { b = a; a = d; qual = o.z; } else if (d < b) b = d; }
		return float2(sqrt(b) - sqrt(a), qual);
	}
};
FDKCarvao Q;
float3 P = Antes; float largo = Q.rn3(P * 0.16), medio = Q.rn3(P * 0.55 + 11.3), fino = Q.rn3(P * 2.1 + 5.7);
float rg = Cor.r / (Cor.g + 0.001), gb = Cor.g / (Cor.b + 0.001);
#ifdef SO_PELE
float pele = 1;
#elif defined(SO_PANO)
float pele = 0;
#else
float pele = K.sv(0.05, 0.14, Cor.r) * K.sv(1.18, 1.38, rg) * (1 - K.sv(2.5, 3.6, rg)) * K.sv(1.08, 1.30, gb) * (1 - K.sv(2.6, 3.8, gb));
pele = max(pele, K.sv(150, 154, P.z) * 0.8);
#endif
float metal = saturate(Met * 1.4), rubro = Emblema * K.sv(110, 116, P.z) * K.sv(3.2, 5.0, rg) * K.sv(0.08, 0.2, Cor.r) * (1 - pele); // rubro: só no Soberano, o A do peito
// a hora de cada ponto
float longe = min(length((P - Foco1.xyz) * float3(1, 0.8, 1)) / Alcance + Foco1.w, length((P - Foco2.xyz) * float3(1, 0.8, 1)) / Alcance + Foco2.w);
float hora = min(longe, 0.78) + (largo - 0.5) * 0.24 + (medio - 0.5) * 0.12 + (fino - 0.5) * 0.04 + Atraso + AtrasoPele * pele + 0.10 * metal + 0.12 * rubro, s = Carvao * 1.20 - max(hora, 0.0);
float pulso = 0.78 + 0.22 * sin(View.GameTime * 3.1 + largo * 19 + P.z * 0.07), chega = K.sv(-0.15, -0.01, s), frente = exp(-pow((s - 0.012) / 0.030, 2)), carvao = K.sv(0.0, 0.085, s), velho = K.sv(0.10, 0.55, s);
float lum = dot(Cor, float3(0.3, 0.59, 0.11));
#ifdef CABELO_
// encolhe, escurece e some em falhas, das pontas para a raiz; o que sobra fica em brasa na ponta
float3 sai = lerp(Cor, float3(0.010, 0.008, 0.007) + lum * 0.03, K.sv(-0.06, 0.05, s)); Aspereza = lerp(Asp, 0.95, carvao);
Mascara = Mas * lerp(1, step(fino * 0.55 + medio * 0.45, 0.60), K.sv(0.08, 0.30, s));
Brilho = Bri * (1 - carvao) + Brasa_ * (frente * 5.0 * step(0.45, fino) + 0.5 * carvao * step(0.80, fino) * pulso) * Brasa; return sai;
#elif defined(OLHO_)
// só perdem o brilho: no rosto em carvão, são o que ainda parece vivo
Aspereza = lerp(Asp, 0.45, velho); Brilho = Bri * (1 - 0.9 * velho); return Cor * lerp(1, float3(0.34, 0.25, 0.22), velho);
#else
float2 placa = Q.placas(P / lerp(RedePano, Rede, pele) + (medio - 0.5) * 0.9), miuda = Q.placas(P / (Rede * 0.32) + 3.3);
float larga = lerp(0.05, 0.05 + Fenda, velho), fenda = 1 - K.sv(larga * 0.35, larga, placa.x), fendinha = (1 - K.sv(0.03, 0.12, miuda.x)) * 0.55;
// antes do fogo chegar a pele avermelha e empola; o pano fica pardo
float bolha = K.sv(0.55, 0.80, fino) * chega * (1 - carvao) * pele;
float3 tosta = lerp(Cor * float3(0.42, 0.30, 0.20) + float3(0.012, 0.006, 0.002), Cor * float3(0.92, 0.36, 0.25) * (1 + 0.35 * bolha), pele); float3 sai = lerp(Cor, tosta, chega * (1 - metal));
// depois dele, carvão: preto, rachado em placas, com cinza clara em algumas
float3 preto = lerp(Casca, Casca * 2.6 + 0.004, medio) * lerp(0.75, 1.5, placa.y); float cinza = K.sv(0.60, 0.85, largo * 0.45 + fino * 0.25 + placa.y * 0.35) * velho * lerp(0.75, 0.45, pele);
preto = lerp(preto, float3(0.155, 0.145, 0.138) * (0.6 + 0.6 * fino), cinza * (1 - fenda)); preto *= 1 - 0.75 * max(fenda, fendinha);
// o pano não só escurece: abre buracos de beira acesa, e por eles se vê o corpo em brasa
float some = largo * 0.5 + medio * 0.35 + fino * 0.15, falta = (some - lerp(0.9, 1 - Buraco, velho)) * (1 - pele) * (1 - metal), furo = K.sv(0.0, 0.018, falta), beira = (1 - K.sv(0.0, 0.030, abs(falta))) * (1 - pele) * (1 - metal) * K.sv(0.05, 0.2, s);
#ifdef FINO_
Mascara = Mas * (1 - furo * step(0.06, s)); SubCor = Sub * (1 - K.sv(-0.05, 0.06, s)); furo = 0;
#endif
preto = lerp(preto, Casca * 0.7, furo);
// o metal não vira carvão: fica fosco de fuligem e em brasa nas quinas
float3 fuligem = lerp(Cor * 0.16, float3(0.020, 0.017, 0.016), 0.55 + 0.4 * medio); sai = lerp(sai, lerp(lerp(preto, fuligem, metal), Cor * 0.38 + float3(0.02, 0, 0), rubro), carvao);
float esfria = exp(-max(s, 0) * 1.5), arde = (fenda * (0.35 + 0.65 * step(0.32, placa.y)) + 0.20 * fendinha * step(0.55, medio) + 1.1 * beira + furo * fenda * 0.8) * carvao * (1 - metal) * (1 - 0.7 * rubro);
Brilho = Bri * (1 - carvao) + (Brasa_ * (frente * lerp(6.0, 8.5, pele) * (0.5 + medio) * (1 - 0.6 * metal) + arde * pulso * lerp(0.7, 4.0, esfria)) + float3(1.0, 0.11, 0.02) * (metal * K.sv(0.50, 0.85, medio) * esfria * 1.7 + rubro * 1.5 * (0.55 + 0.45 * esfria)) * carvao * pulso) * Brasa;
Aspereza = lerp(Asp, lerp(0.93, 0.66, metal), carvao) - 0.14 * bolha; Metal = Met * (1 - 0.55 * carvao); Passa = Pas * (1 - carvao);
// relevo: as placas levantam nas beiras e as bolhas estufam
float alto = (-0.16 * fenda - 0.05 * fendinha + 0.04 * fino - 0.10 * furo) * carvao * (1 - metal) + 0.05 * bolha;
float3 lx = ddx(Parameters.WorldPosition_CamRelative), ly = ddy(Parameters.WorldPosition_CamRelative), nn = Parameters.TangentToWorld[2], r1 = cross(ly, nn), r2 = cross(nn, lx); float det = dot(lx, r1);
float3 sobe = sign(det) * (ddx(alto) * r1 + ddy(alto) * r2) / max(abs(det), 1e-6); Relevo = normalize(Rel + float3(clamp(-mul(Parameters.TangentToWorld, sobe).xy, -1.1, 1.1), 0) * (1 - K.sv(300, 900, Parameters.SvPosition.w)));
return sai;
#endif
