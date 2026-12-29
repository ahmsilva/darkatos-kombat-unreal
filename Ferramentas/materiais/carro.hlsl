// os carros de verdade da Praça Sete (Ferramentas/arena/carros_reais.py explica U0, U1, U2 e U3). Dim = meio comprimento, altura, meia largura e raio da roda; Eixo = onde fica a roda da frente e a de trás, e 1 no ônibus.
// Amassado de 0 a 1 raspa a pintura; Mossa0 a Mossa3 = onde a lataria afundou, contado do meio do carro, e quanto; Vidro de 0 a 1 trinca e depois derruba os vidros; Falta = as peças que já caíram, um bit cada (dk::Carro::Peca);
// So = -1 desenha o carro; de 0 a 11, só aquela peça, para ela voar sozinha. Farol acende as luzes; Queimado de 0 a 1 vira carcaça; Roda = quantos metros já rodou.
// DESENHA vale 1 na conta da cor e 0 na que só empurra os pontos (importar.py, hlsl)
#define L3(a, b) (abs(K.rn((a) + 3.1) - 0.5) * 2)
float parte = floor(U1.y + 0.5), k = U2.x, peca = floor(U2.y + 0.5), hl = Dim.x; bool roda = peca > 7.5, onibus = Eixo.z > 0.5; float3 l = float3(U0, U1.x);
if (roda) l = float3(U0 * Dim.w + float2(peca > 9.5 ? Eixo.y : Eixo.x, Dim.w), U1.x); // na roda, U0 é contado do meio dela
// quanto a lataria afundou aqui: uma cova funda onde bateu, com a chapa dobrando em volta. O empurrão é um só para todas as camadas do lugar (chapa, vidro, forro), senão abririam frestas
float afunda = 0; float3 dentro = 0;
{ float4 ms[4] = { Mossa0, Mossa1, Mossa2, Mossa3 }; float3 c = float3(l.x, l.y - Dim.y * 0.5, l.z), meia = float3(hl, Dim.y * 0.5, Dim.z); for (int i = 0; i < 4; i++) { float3 d = c - ms[i].xyz, q = ms[i].xyz / meia; float r = 0.42 + 0.55 * ms[i].w; if (onibus) r *= 1.6; float f = ms[i].w * exp(-dot(d, d) / (r * r)); afunda += f; dentro -= normalize(q * q * q + 1e-4) * f; } }
dentro *= min(1, 1.15 / max(afunda, 1e-3)); afunda = min(afunda, 1.15); float dobra = 0.66 + 0.68 * L3(l.xy * 3.1 + l.z * 2, 0) + 0.22 * L3(l.zy * 9 + l.x * 7, 0), giro = Roda / Dim.w; float2 cs = float2(cos(giro), sin(giro));
#if !DESENHA
if (roda) { float2 r = float2(U0.x * cs.x + U0.y * cs.y, U0.y * cs.x - U0.x * cs.y) - U0; Empurra = TransformLocalVectorToWorld(Parameters, float3(r.x, 0, r.y) * Dim.w * 100 * (So > 7.5 ? 0 : 1)); }
else Empurra = TransformLocalVectorToWorld(Parameters, dentro.xzy) * dobra * (onibus ? 58 : 38) * saturate((l.y - 0.2) * 3);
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
// queimado: a tinta borbulha até a chapa, com ferrugem clara no alto e fuligem embaixo; as bordas ainda ardem
float bolha = K.rn(fl * 6), q = saturate(Queimado * (0.7 + 0.6 * K.rn(fl * 2))), ferrugem = K.sv(0.52, 0.80, K.rn(fl * 3.1 + 8) * 0.7 + 0.3 * bolha) * saturate(l.y / Dim.y + 0.1);
cor = lerp(cor, lerp(0.014 + 0.03 * bolha, float3(0.16, 0.085, 0.05), ferrugem), q); Aspereza = lerp(Aspereza, 0.92, q); Metal *= 1 - q; Verniz *= 1 - q; Brilho *= 1 - q; Brilho += float3(1, 0.24, 0.04) * 1.6 * q * Brasa * K.sv(0.6, 0.85, K.rn(fl * 5 + T * 0.4)) * (parte < 3.5 ? 1 : 0);
if (!roda && afunda > 0.02) { float3 gx = ddx(WSDemote(Lugar)), gy = ddy(WSDemote(Lugar)), c = cross(gy, gx); float cl = length(c); if (cl > 1e-6) { c /= cl; c *= dot(c, n) < 0 ? -1 : 1; n = normalize(lerp(n, c, saturate(afunda * 3) * 0.9)); } } // a chapa dobrada pega luz por face
n *= Parameters.TwoSidedSign < 0 ? -1 : 1; Normal = n;
#undef L3
return cor;
#endif
return 0;
