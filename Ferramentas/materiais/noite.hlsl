// fundo vulcânico vivo do menu principal: nuvens em movimento, raios caindo no céu, lava pulsando/correndo, fumaça do vulcão e brasa subindo.
#define mix lerp
#define fract frac
#define passa(a,b,x) smoothstep(0.,1.,saturate(((x)-(a))/((b)-(a))))
struct Noite {
  float h2(float2 p){return fract(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
  float n2(float2 p){float2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h2(i),h2(i+float2(1,0)),f.x),mix(h2(i+float2(0,1)),h2(i+float2(1,1)),f.x),f.y);}
  float fb(float2 p){float v=0.,a=.52;for(int k=0;k<4;k++){v+=a*n2(p);p=p*2.07+float2(13.1,7.7);a*=.5;}return v;}
} N;

float2 uv = U0;
float t = Tempo, raio = Raio;
float3 cor = Cor.rgb;

// 1. Distorção sutil de calor sobre a lava no terço inferior
float zonaLava = passa(0.42, 0.72, uv.y);
float calor = (N.n2(float2(uv.x * 18.0, uv.y * 14.0 - t * 1.15)) - 0.5) * 0.0022 * zonaLava;
float2 uvAmostra = saturate(uv + float2(calor, calor * 0.6));
float3 base = Texture2DSample(tF, tFSampler, uvAmostra).rgb;

// 2. Nuvens de tempestade se movendo no céu superior
float ceu = passa(0.54, 0.08, uv.y);
float nuv1 = N.fb(float2(uv.x * 3.6 + t * 0.022, uv.y * 5.2 - t * 0.008));
float nuv2 = N.fb(float2(uv.x * 7.2 - t * 0.015, uv.y * 9.0 + t * 0.012));
float nuv = passa(0.38, 0.78, nuv1 * 0.65 + nuv2 * 0.35) * ceu;
base = mix(base, base * (0.76 + 0.42 * nuv) + float3(0.035, 0.028, 0.075) * nuv, 0.62 * ceu);

// 3. Fumaça viva subindo da cratera do vulcão (cratera ~ (0.675, 0.35))
float2 pVulc = uv - float2(0.675, 0.345);
float sobe = saturate(-pVulc.y / 0.30);
float funil = exp(-pow((pVulc.x - 0.015 * sin(t * 0.8 + sobe * 4.0) - sobe * 0.02) / (0.028 + 0.075 * sobe), 2.0));
float fum = N.fb(float2(pVulc.x * 16.0 - t * 0.08, pVulc.y * 14.0 + t * 0.42));
float masFum = funil * passa(0.0, 0.14, sobe) * passa(1.0, 0.18, sobe) * passa(0.35, 0.78, fum);
base = mix(base, float3(0.045, 0.035, 0.042) + float3(0.18, 0.045, 0.012) * (1.0 - sobe), masFum * 0.58);

// 4. Raios caindo periodicamente em 3 pontos diferentes do céu (puramente visual)
float3 luzRaio = 0.0;
for (int i = 0; i < 3; i++) {
  float fi = (float)i;
  float periodo = 3.8 + fi * 1.65;
  float fase = frac((t + fi * 1.37) / periodo);
  float pulso = (exp(-fase * 34.0) + 0.75 * exp(-abs(fase - 0.055) * 65.0)) * step(fase, 0.14);
  if (pulso > 0.01) {
    float xBase = i == 0 ? 0.81 : (i == 1 ? 0.54 : 0.28);
    float zig = (N.n2(float2(uv.y * 16.0 + fi * 7.0, floor(t / periodo) * 3.1)) - 0.5) * 0.055
              + (N.n2(float2(uv.y * 42.0, fi * 11.0 + floor(t / periodo))) - 0.5) * 0.018;
    float dX = abs(uv.x - (xBase + zig * passa(0.02, 0.42, uv.y)));
    float alc = passa(0.0, 0.05, uv.y) * passa(0.46, 0.24, uv.y);
    float fio = exp(-dX * 320.0) * 1.8 + exp(-dX * 65.0) * 0.45;
    float haloNuv = exp(-length((uv - float2(xBase, 0.18)) * float2(2.6, 4.2)) * 2.4) * (0.45 + 0.55 * nuv1);
    luzRaio += (float3(0.88, 0.72, 1.0) * fio * alc + float3(0.32, 0.18, 0.62) * haloNuv) * pulso;
  }
}
base += luzRaio + (cor * 0.18 + float3(0.14, 0.10, 0.24)) * raio * (0.4 + nuv1);

// 5. Lava pulsando e escorrendo nas rachaduras do chão e no rio de magma
float quente = saturate((base.r - max(base.g * 0.78, base.b * 1.45)) * 3.6) * passa(0.28, 0.48, uv.y);
float fluxo = 0.72 + 0.45 * N.fb(float2(uv.x * 11.0, uv.y * 12.0 - t * 0.55)) + 0.16 * sin(t * 2.6 + uv.x * 12.0);
base += float3(1.0, 0.28, 0.03) * quente * (fluxo - 0.55) * 0.65;

// 6. Brilho esmeralda suave respirando no pedestal flutuante do Raff
float2 pPed = (uv - float2(0.43, 0.50)) * float2(1.4, 2.6);
float auraVerde = exp(-dot(pPed, pPed) * 4.2) * (0.72 + 0.28 * sin(t * 2.1 + N.n2(uv * 8.0 - float2(0.0, t * 0.6)) * 3.0));
base += float3(0.04, 0.24, 0.08) * auraVerde * 0.45;

// 7. Faíscas / brasas subindo devagar no ar
float3 brasa = 0.0;
for (int j = 0; j < 2; j++) {
  float fj = (float)j;
  float2 g = float2(uv.x * (22.0 + fj * 14.0) + sin(t * 0.7 + uv.y * 6.0 + fj) * 0.35, uv.y * (14.0 + fj * 9.0) + t * (0.65 + fj * 0.35));
  float2 id = floor(g), f = fract(g) - 0.5;
  float rnd = N.h2(id + fj * 31.7);
  float2 off = (float2(N.h2(id + 5.1), N.h2(id + 17.3)) - 0.5) * 0.65;
  float d = length(f - off);
  float ponto = exp(-d * d * 190.0) * step(0.84, rnd) * (0.5 + 0.5 * sin(t * 6.0 + rnd * 40.0));
  brasa += float3(1.0, 0.42, 0.10) * ponto * passa(0.18, 0.72, uv.y);
}
base += brasa * 0.75;

// Leitura limpa dos botões à esquerda + vinheta suave
base *= 1.0 - 0.38 * passa(0.38, 0.0, uv.x);
base *= 1.0 - 0.22 * pow(abs(uv.x - 0.5) * 2.0, 3.0);

Alfa = 1.0;
return max(base, 0.0);
