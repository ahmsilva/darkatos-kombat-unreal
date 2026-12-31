// aura solar do Soberano: fios mornos de luz que sobem em volta do corpo, se abrem, somem e voltam. É rala de propósito: não estoura na câmera e deixa ver o que está atrás
// U0 = -1 a 1 no quadro | U1 = do meio do corpo até a cabeça, em metros na tela | U2 = meio lado do quadro em metros e tempo | U3 = quanto acende e carga | U4.x = distância da câmera em metros | U5 = para onde o movimento a puxa, em metros na tela
float lado = U2.x, t = U2.y, f = U3.x, carga = U3.y; float2 p = U0 * lado, eixo = U1, puxa = U5;
float2 d = p - eixo * clamp(dot(p, eixo) / max(dot(eixo, eixo), 0.0001), -1, 1); float r = length(d), x = max(r - 0.26, 0); // a que distância do corpo
float2 s = normalize(float2(puxa.x * 1.6 + 0.001, 1 + puxa.y * 1.6)), l = float2(s.y, -s.x); // s: para onde os fios correm. Parado, para cima; em movimento, para trás dele
float sobe = K.sv(-0.5, 1, dot(d, s) / max(r, 0.001)), vai = (0.15 + 0.34 * sobe * (1 + 0.9 * length(puxa))) * (0.85 + 0.35 * f + 0.45 * carga); // até onde ela chega: curta dos lados, comprida para onde corre
float2 torce = K.ru(tN, tNSampler, p * 0.16 - float2(0, t * 0.05)).rg - 0.5, q = float2(dot(p, l), dot(p, s)) + torce * 0.34;
float a = K.ru(tN, tNSampler, float2(q.x * 0.66, q.y * 0.18 - t * 0.15)).r, b = K.ru(tN, tNSampler, float2(q.x * 1.35 + 0.3, q.y * 0.36 - t * 0.27)).g, vez = K.ru(tN, tNSampler, float2(q.x * 0.16 + 0.6, q.y * 0.10 - t * 0.09)).b;
float m = a * 0.6 + b * 0.4, cai = pow(saturate(1 - x / vai), 1.5);
float fio = pow(saturate(1 - abs(m - 0.5) * 5.5), 2), veu = K.sv(0.25, 0.95, m) * cai; // os fios, e um véu fraco entre eles
float h = (fio * 0.60 + veu * 0.28) * cai * (0.38 + 0.62 * K.sv(0.25, 0.75, vez)); // cada pedaço dela acende na sua vez
h *= (1 - K.sv(0.70, 0.98, length(U0))) * f;
float nasce = lerp(0.25, 2.2, saturate(f / 0.24)); h *= 1 - K.sv(nasce * 0.55, nasce, length(p - eixo * 0.45)); // começa pequena no peito, por onde o sol entra, e daí toma o corpo
h *= saturate((FundoCena - Fundo) / 40) * K.sv(0.8, 2.6, U4.x); // some macia onde encosta no chão e quando a câmera chega perto
Alfa = saturate(h * 0.25); return lerp(float3(1, 0.36, 0.05), float3(1, 0.66, 0.24), K.sv(0.05, 0.38, h)) * h * 1.3;
