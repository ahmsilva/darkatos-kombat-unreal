// pele, chifres e olhos do dragão de raios (src/fera.js). U0 e U1 = lugar na peça parada; U2.x = 0 corpo, 1 chifre, 2 olho, 3 pele com escamas
struct FPele
{
	float h(float3 p) { return frac(sin(dot(p, float3(12.9, 78.2, 37.7))) * 43758.5); }
	float n(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h(i), h(i + e.yxx), f.x), lerp(h(i + e.xyx), h(i + e.yyx), f.x), f.y), lerp(lerp(h(i + e.xxy), h(i + e.yxy), f.x), lerp(h(i + e.xyy), h(i + e.yyy), f.x), f.y), f.z); }
};
FPele F; float3 q = float3(U0, U1.x + U1.y); int tipo = round(U2.x);
Mascara = (tipo == 2 || F.n(q * 4 + 3) <= nasce * 1.1) && a > frac(52.9829189 * frac(dot(floor(Pixel.xy), float2(0.06711056, 0.00583715)))) ? 1 : 0; if (tipo == 2) return float3(1, 1, 1);
float b = 1 - abs(dot(normalize(Face), Olhar)), veio = abs(F.n(q * 3 + float3(0, t * 2, -t * 5)) - 0.5), e = 1 - K.sv(0, 0.09, veio) + K.sv(0.45, 0.85, b);
if (tipo == 3) { if (q.y > -0.2) { float2 w = float2(atan2(q.x, q.y) * 3.2, q.z * 5); w.x += 0.5 * K.modu(floor(w.y), 2); float2 f = frac(w) - float2(0.5, 0); e += 0.55 * (1 - K.sv(0, 0.12, abs(length(f) - 0.62))); } else e += 0.45 * (1 - K.sv(0.12, 0.3, abs(frac(q.z * 3.2) - 0.5))); }
#ifdef FOGO
float3 claro = lerp(Cor, 1, 0.8); // o do Mario: os veios clareiam para o amarelo da chama
#else
float3 claro = float3(0.93, 0.86, 1);
#endif
return lerp(Cor * 0.55, claro, saturate(e + (tipo == 1 ? 0.7 : 0))) * (1 + 0.7 * saturate(e));
