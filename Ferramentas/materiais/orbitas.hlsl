// As linhas das órbitas no sistema solar. puxa = de 0 a 1, quanto elas entortam para a massa do Raff, que está em poco, em metros a partir do sol
float2 p = (WSDemote(Lugar) - WSDemote(Centro)).xy * 0.01, m = poco.xz, v = p - m; float longe = length(v), forca = puxa * 1.5 * exp(-longe / 135); float2 de = m + v * (1 + forca); float r = length(de), fino = max(fwidth(r), 0.02), linha = 0; // de = onde este ponto da linha ficava antes de ser puxado
const float R[7] = { 60, 84, 112, 176, 236, 292, 342 };
for (int i = 0; i < 7; i++) { float x = abs(r - R[i]); linha += (1 - smoothstep(fino * 0.6, fino * 1.7, x)) * 0.5 + exp(-x / (fino * 4)) * 0.1; }
linha *= K.sv(0, 40, longe - 60) * (1 - 0.55 * puxa) * K.sv(400, 350, length(p)); float verde = saturate(forca * 1.3); Alfa = 0; return lerp(float3(0.3, 0.42, 0.7), float3(0.15, 1.1, 0.2), verde) * linha * 0.6;
