// os carros da Praça Sete (Ferramentas/arena/carro.mjs explica U0, U1 e U2). Dim = meio comprimento, altura, linha da cintura e raio da roda; Eixo.x = distância do meio até a roda, Eixo.y = 1 no ônibus.
// Amassado de 0 a 1 raspa a pintura; Mossa0 a Mossa3 = onde a lataria afundou, contado do meio do carro, e quanto; Vidro de 0 a 1 trinca e depois derruba os vidros; Falta = as peças que já caíram, um bit cada (dk::Carro::Peca);
// So = -1 desenha o carro; de 0 a 11, só aquela peça, para ela voar sozinha. Farol acende as luzes; Queimado de 0 a 1 vira carcaça; Roda = quanto as rodas já giraram.
#define L3(a, b) (abs(K.rn((a) + 3.1) - 0.5) * 2)
float3 l = float3(U0, U1.x); float parte = floor(U1.y + 0.5), k = U2.x, m = U2.y, ax = abs(l.z); float3 n = normalize(Face), cor = Pintura.rgb; Aspereza = 0.36; Espelho = 0.5; Metal = 0; Brilho = 0; Verniz = 0; Mascara = 1;
bool onibus = Eixo.y > 0.5; float hl = Dim.x, cinta = Dim.z, roda = Dim.w; float2 fl = float2(l.x * 1.7 + (l.z > 0 ? 7 : 0), l.y * 2.1 + l.z);
// quanto a lataria afundou aqui: uma cova funda onde bateu, com a chapa dobrando em volta
float afunda = 0; { float4 ms[4] = { Mossa0, Mossa1, Mossa2, Mossa3 }; float3 c = float3(l.x, l.y - Dim.y * 0.5, l.z); for (int i = 0; i < 4; i++) { float3 d = c - ms[i].xyz; float r = 0.42 + 0.55 * ms[i].w; if (onibus) r *= 1.6; afunda += ms[i].w * exp(-dot(d, d) / (r * r)); } afunda = min(afunda, 1.15); }
float dobra = 0.72 + 0.56 * L3(l.xy * 3.1 + l.z * 2, 0);
#if PIXELSHADER // quem só empurra os pontos roda antes do desenho e não precisa disto
float peca = -1, vidro = 0;
if (parte < 0.5)
{
	float e = 0.012 + fwidth(l.x) + fwidth(l.y), risco = 0, f = l.x - hl, t = -l.x - hl;
	float frente = step(0.05, k) * step(k, 0.97) * step(2.05, m), tras = step(2.06, k) * step(k, 2.9) * step(2.05, m);
	float lado = step(1.10, m) * step(m, 1.90) * step(0.30, k) * step(k, onibus ? 2.0 : 2.72); if (onibus) lado *= step(0.055, abs(frac(l.x / 1.25) - 0.5)); else lado *= step(0.045, abs(l.x + 0.12 * hl)) * step(0.03, abs(k - 1.96));
	vidro = max(max(frente, tras), lado); float qualVidro = frente > 0 ? 1 : tras > 0 ? 2 : 3 + (l.z > 0) + 2 * floor(l.x / (onibus ? 1.25 : hl) + 0.12 + 8);
	// que peça é esta
	if (f > -0.16 && l.y < (onibus ? 0.85 : 0.57)) peca = 6; else if (t > -0.16 && l.y < (onibus ? 0.85 : 0.57)) peca = 7;
	else if (!onibus) { if (m > 2.02 && k < 0 && f < -0.05) peca = 0; else if (m > 2.02 && k > 3.0) peca = 1; else if (m < 1.02 && l.y > 0.35) { if (l.x > -0.12 * hl && l.x < 0.42 * hl) peca = l.z > 0 ? 2 : 3; else if (l.x > -0.55 * hl && l.x <= -0.12 * hl) peca = l.z > 0 ? 4 : 5; } }
	// frestas das portas, capô e porta-malas, com maçanetas
	if (m < 1.02 && !onibus) { float d = min(abs(l.x - hl * 0.42), min(abs(l.x + hl * 0.12), abs(l.x + hl * 0.55))); risco = (1 - smoothstep(0.004, 0.004 + e, d)) * step(0.36, l.y); float2 mx = float2(min(abs(l.x + hl * 0.02), abs(l.x + hl * 0.45)), abs(l.y - cinta + 0.12)); if (mx.x < 0.09 && mx.y < 0.014) cor *= 0.5; n = normalize(n + float3(0, 0, 1) * 0.35 * (smoothstep(0.012, 0, abs(l.y - cinta + 0.24)) - smoothstep(0.012, 0, abs(l.y - cinta + 0.265)))); } // o vinco da lateral
	if (m > 2.0 && k < 0) risco = max(risco, 1 - smoothstep(0.004, 0.004 + e, abs(ax - 0.72)));
	if (onibus && m < 1.02) { float porta = step(abs(l.x - hl + 1.3), 0.55) * step(0, l.z); vidro = max(vidro, porta * step(0.45, l.y)); cor = lerp(cor, 0.75, step(abs(l.y - 0.86), 0.10)); }
	float arco = min(length(float2(l.x - Eixo.x, l.y - roda)), length(float2(l.x + Eixo.x, l.y - roda))); float caixa_roda = (1 - smoothstep(roda * 1.17, roda * 1.17 + e, arco)) * step(m, 1.02);
	float plast = max(step(l.y, onibus ? 0.42 : 0.33), risco); // o plástico preto de baixo e as frestas
	float flocos = K.hh(floor(l.xy * 420)) * saturate(1 - Fundo * 0.0012); Metal = 0.12; cor *= 0.92 + 0.16 * flocos; Verniz = 1; // tinta metálica debaixo do verniz
	float po = K.rn(fl * 2) * smoothstep(0.75, 0.25, l.y); cor = lerp(cor, float3(0.10, 0.09, 0.08), po * 0.45); Aspereza += 0.25 * po; Verniz *= 1 - 0.6 * po; // sujeira da rua, mais embaixo
	cor = lerp(cor, 0.014, plast); Aspereza = lerp(Aspereza, 0.7, plast); Verniz *= 1 - plast; Metal *= 1 - plast;
	// a frente e a traseira
	float w = onibus ? 0.98 : 0.56;
	if (f > -0.40 && m < 2.9 && k < 0) { float y0 = cinta * (onibus ? 0.55 : 0.66); if (abs(l.y - y0 - 0.02) < (onibus ? 0.11 : 0.075) - 0.05 * saturate(-f / 0.4) && ax > w - 0.02 && f > (onibus ? -0.1 : -0.34)) { cor = 0.6; Aspereza = 0.08; Brilho = float3(1, 0.93, 0.80) * Farol * step(afunda, 0.3) * (ax > w + 0.02 ? 9 : 3); } else if (f > -0.12 && ax < w - 0.06 && abs(l.y - y0 + 0.03) < 0.06) { cor = 0.02 + 0.05 * step(0.5, frac(l.y * 26)); Aspereza = 0.35; } else if (f > -0.10 && ax < 0.52 && l.y > 0.30 && l.y < 0.44) { cor = 0.012; Aspereza = 0.6; } if (f > -0.09 && ax < 0.21 && abs(l.y - 0.46) < 0.062) { cor = 0.62; Aspereza = 0.5; } }
	if (t > -0.32 && m < 2.0) { float y0 = cinta * (onibus ? 0.75 : 0.86); if (abs(l.y - y0) < (onibus ? 0.16 : 0.11) && ax > w && t > -0.26) { cor = float3(0.35, 0.01, 0.008); Aspereza = 0.12; Brilho = float3(1, 0.035, 0.02) * Farol * step(afunda, 0.3) * (1.2 + 5 * Freio); } else if (t > -0.09 && ax < 0.21 && abs(l.y - 0.62) < 0.062) { cor = 0.62; Aspereza = 0.5; } }
	if (onibus && k < 0.98 && k > 0.0 && m > 1.95 && l.y > 2.55) { vidro = 0; cor = 0.01; float2 g = float2(l.z * 9, (l.y - 2.55) * 9); Brilho = float3(1, 0.5, 0.08) * 4 * step(0.35, K.hh(floor(g * float2(1.4, 1)))) * step(abs(l.z), 0.8) * step(l.y, 2.85) * step(0.2, frac(g.y)) * Farol; }
	if (vidro > 0.5)
	{
		cor = 0.008; Aspereza = 0.05; Espelho = 0.7; Metal = 0; Verniz = 0; if (onibus) Brilho = float3(0.85, 0.95, 1) * 0.22 * Farol * (0.5 + 0.5 * K.rn(l.xy * float2(2, 4)));
		float some = Vidro - 0.30 - 0.6 * K.hh(float2(qualVidro, 3.7)); float2 pl = frente + tras > 0 ? l.zy * float2(1, 1.6) : l.xy; if (some > 0 && K.hh(floor(pl * 11 + K.rn(pl * 6) * 2)) < 0.90 + some) Mascara = 0; // o vidro caiu; sobram cacos presos
		float v = abs(K.rn(pl * 7 + K.rn(pl * 19) * 1.5) - 0.5), trinca = (1 - smoothstep(0.008, 0.03, v)) * saturate(Vidro * 5 - 0.3); cor = lerp(cor, 0.42, trinca); Aspereza = lerp(Aspereza, 0.6, trinca);
	}
	if (caixa_roda > 0) { cor = lerp(cor, 0.004, caixa_roda); Aspereza = 0.9; Espelho = 0.1; Verniz *= 1 - caixa_roda; Metal *= 1 - caixa_roda; }
	float raspa = K.sv(0.62, 0.72, K.rn(fl * 2.3) * 0.40 + K.rn(fl * float2(4, 60)) * 0.60 + afunda * 0.16 - 0.06) * saturate(afunda * 2.0 + Amassado * 0.25) * (1 - vidro) * (1 - plast); cor = lerp(cor, float3(0.30, 0.29, 0.28), raspa); Aspereza = lerp(Aspereza, 0.55, raspa); Metal = lerp(Metal, 0.45, raspa); Verniz *= 1 - raspa; // só onde bateu a tinta sai, em riscos
	cor *= 1 - 0.30 * saturate(afunda) * L3(fl * 2.1, 0);
}
else if (parte < 1.5) // roda: U0 já é o lugar em volta do meio; U2.y = 1 na da frente
{
	peca = 8 + (U2.y > 0.5 ? 0 : 2) + (l.z > 0 ? 0 : 1); float r = length(U0), a = atan2(U0.y, U0.x) + Roda / roda; if (U2.x < 0.5) { cor = 0.014 * (0.7 + 0.6 * step(0.5, frac(a * 9))); Aspereza = 0.88; Espelho = 0.2; }
	else { float raio = smoothstep(0.30, 0.42, abs(frac(a / 6.28319 * 5) - 0.5) * 1.9 * saturate(r + 0.35)); cor = lerp(0.42, 0.012, raio * step(0.17, r) * step(r, 0.57)); Metal = 0.7; Aspereza = 0.35; }
}
else if (parte < 2.5) // o fundo: chapa com nervuras, escapamento, eixos, cárter e tanque
{
	float2 p = l.xz; cor = 0.030 * (0.6 + 0.8 * K.rn(p * 3)); Aspereza = 0.85; float nerv = smoothstep(0.03, 0.0, abs(frac(p.x * 2.2) - 0.5) - 0.40); cor *= 0.75 + 0.5 * nerv;
	float cano = abs(p.y - 0.18 - 0.10 * smoothstep(-0.2, 0.3, p.x)), curva = 1 - saturate(cano / 0.045), abafa = step(abs(p.x + hl * 0.62), 0.30) * step(abs(p.y - 0.18), 0.13); float metal = max(step(0.01, curva) * step(p.x, Eixo.x), abafa);
	float eixoT = step(abs(abs(p.x) - Eixo.x), 0.05), carter = step(abs(p.x - Eixo.x), 0.32) * step(abs(p.y), 0.30), tanque = step(abs(p.x + hl * 0.36), 0.28) * step(abs(p.y + 0.22), 0.30);
	cor = lerp(cor, 0.05, tanque); cor = lerp(cor, 0.09, max(eixoT, carter)); cor = lerp(cor, float3(0.24, 0.20, 0.16) * (0.5 + 0.5 * K.rn(p * 12)), metal); Metal = 0.7 * max(metal, max(eixoT, carter)); Aspereza = lerp(Aspereza, 0.5, Metal); n = normalize(n + float3(0, 0, 1) * (abafa > 0 ? (p.y - 0.18) * 5 : metal * (p.y - 0.18) * 12)); 
}
else { cor = k < 0.5 ? 0.028 : k < 1.5 ? 0.045 : 0.16; Metal = k > 1.5 ? 0.8 : k < 0.5 ? 0.5 : 0; Aspereza = k < 1.5 ? 0.75 : 0.4; cor *= 0.6 + 0.8 * K.rn(fl * 9); } // motor, bancos, radiador
if (So > -0.5) { if (abs(peca - So) > 0.25) Mascara = 0; } else if (peca > -0.5 && fmod(floor(Falta / exp2(peca) + 0.001), 2) > 0.5) Mascara = 0;
if (Parameters.TwoSidedSign < 0) { cor = 0.018; Aspereza = 0.85; Metal = 0.2; Verniz = 0; Brilho = 0; } // o avesso da lataria
float q = saturate(Queimado * (0.7 + 0.6 * K.rn(fl * 2))); cor = lerp(cor, 0.018 + 0.05 * K.rn(fl * 6) * float3(1, 0.7, 0.5), q); Aspereza = lerp(Aspereza, 0.92, q); Metal *= 1 - q; Verniz *= 1 - q; Brilho *= 1 - q; Brilho += float3(1, 0.24, 0.04) * 1.6 * q * Brasa * K.sv(0.6, 0.85, K.rn(fl * 5 + T * 0.4));
#endif
Empurra = parte < 0.5 || parte > 2.5 ? -n * afunda * dobra * (parte > 2.5 ? 16 : onibus ? 58 : 38) * saturate((l.y - 0.2) * 3) : 0;
#if PIXELSHADER
if (parte < 0.5 && afunda > 0.02) { float3 gx = ddx(WSDemote(Lugar)), gy = ddy(WSDemote(Lugar)), c = cross(gy, gx); float cl = length(c); if (cl > 1e-6) { c /= cl; c *= dot(c, n) < 0 ? -1 : 1; n = normalize(lerp(n, c, saturate(afunda * 3) * 0.9)); } }
n *= Parameters.TwoSidedSign < 0 ? -1 : 1;
#endif
Normal = n;
#undef L3
return cor;
