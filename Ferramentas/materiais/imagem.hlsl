// A imagem final: a lente, o filme e a correção de cor. Este material substitui o tonemapper do motor, então vinheta, contraste e saturação do post process não valem aqui: tudo se acerta neste arquivo.
// Cena = a imagem em luz de verdade; Clarao = o brilho que vazou das partes fortes
#define LE(u) max(SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(u, 14), 14), 14, true).rgb, 0)
float2 uv = GetViewportUV(Parameters), d = uv - 0.5; float r2 = dot(d, d) * 2; // 0 no meio, 1 no canto
// lente: nas bordas o vidro separa um pouco as cores
float3 c = max(Cena.rgb, 0); float abre = Lente * 0.0016 * r2;
c.r = LE(0.5 + d * (1 + abre)).r; c.b = LE(0.5 + d * (1 - abre)).b;
// nitidez: o que o TSR reconstrói sai um pouco macio. Cada ponto se afasta da média dos quatro vizinhos, menos onde já há contraste forte, para a borda não ganhar linha branca, e onde a imagem é quase lisa, para o céu, a pele e a sombra não ganharem ruído
#define LU(u) dot(LE(u), float3(0.2126, 0.7152, 0.0722))
float2 px = float2(abs(ddx(uv.x)), abs(ddy(uv.y))); float n0 = dot(c, float3(0.2126, 0.7152, 0.0722)); n0 = n0 / (1 + n0);
float4 nv = float4(LU(uv + float2(px.x, 0)), LU(uv - float2(px.x, 0)), LU(uv + float2(0, px.y)), LU(uv - float2(0, px.y))); nv = nv / (1 + nv);
float nMin = min(n0, min(min(nv.x, nv.y), min(nv.z, nv.w))), nMax = max(n0, max(max(nv.x, nv.y), max(nv.z, nv.w)));
float peso = -0.19 * Nitidez * K.sv(0.012, 0.05, nMax - nMin) * sqrt(saturate(min(nMin, 1 - nMax) / max(nMax, 1e-3))), n1 = clamp((n0 + peso * dot(nv, 1)) / (1 + 4 * peso), nMin * 0.94, min(nMax * 1.06, 0.995));
c *= clamp((n1 / (1 - n1)) / max(n0 / (1 - n0), 1e-4), 0.6, 1.6);
#undef LU
#undef LE
// o clarão volta mais quente, como a luz que atravessa o filme e reflete atrás dele
float3 v = max(Clarao.rgb, 0) * Forca; c += v * lerp(float3(1, 1, 1), float3(1.10, 0.97, 0.88), saturate(dot(v, 0.6)));
float m = max(c.r, max(c.g, c.b)); c += max(0, m - 1.2) * 0.055; // luz forte demais satura a câmera
c *= Exposicao * lerp(1, pow(1 / (1 + r2 * 0.42), 2), Lente * (0.62 + 0.55 * Luto)); // a lente escurece para o canto
// correção de cor, ainda em luz: sombras frias, luzes quentes, e as cores que já são fortes não estouram
float l = dot(c, float3(0.2126, 0.7152, 0.0722)), claro = K.sv(0.04, 0.75, l); c *= lerp(float3(0.955, 1.0, 1.055), float3(1.028, 1.0, 0.958), claro);
m = max(c.r, max(c.g, c.b)); float viva = (m - min(c.r, min(c.g, c.b))) / max(m, 1e-4); c = max(lerp(l.xxx, c, lerp(1.10, 0.93, viva) + 0.10 * K.sv(0.9, 2.5, m)), 0); // a energia dos golpes continua viva
// luto: a cor quase vai embora, a sombra fica azul de aço e a luz, pálida
l = dot(c, float3(0.2126, 0.7152, 0.0722)); c = lerp(c, lerp(l.xxx, c, 0.58) * lerp(float3(0.90, 0.99, 1.12), float3(1.02, 1.0, 0.97), K.sv(0.03, 0.6, l)), Luto);
// filme: pé com contraste, meio reto e ombro que chega devagar ao branco (curva de Uchimura). Dois jeitos misturados: por canal, que desbota as luzes, e pelo mais forte, que guarda a cor
struct FFilme { float3 curva(float3 x) { float3 pe = 0.2 * pow(max(x, 0) / 0.2, 1.22), meio = 0.2 + 1.05 * (x - 0.2), ombro = 1 - 0.464 * exp(-2.263 * (x - 0.52)); float3 w0 = 1 - smoothstep(0, 0.2, x), w2 = step(0.52, x); return pe * w0 + meio * (1 - w0) * (1 - w2) + ombro * (1 - w0) * w2; } };
FFilme Filme; m = max(max(c.r, max(c.g, c.b)), 1e-4); c = lerp(c / m * Filme.curva(m.xxx), Filme.curva(c), 0.72);
c = saturate(c); c = c <= 0.0031308 ? c * 12.92 : 1.055 * pow(max(c, 1e-6), 1 / 2.4) - 0.055;
// grão: muda a cada quadro, aparece nos meios-tons e some no preto e no branco
float2 g = floor(Pixel) + float2(View.StateFrameIndex % 61, View.StateFrameIndex % 53) * float2(17.3, 11.9); float grao = K.hh(g) + K.hh(g + 71.7) - 1; l = dot(c, float3(0.3, 0.6, 0.1));
return saturate(c + grao * (Lente * 0.007 * sqrt(saturate(l * (1 - l) * 4)) + 1.0 / 255));
