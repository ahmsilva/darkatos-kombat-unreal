// fundo do menu principal: fumaça escura atrás do lutador em close, brasa vindo de baixo e relâmpago dentro das nuvens.
// Frente = 0: o fundo. Frente = 1: o que passa na frente do lutador (fumaça baixa e fagulhas), com transparência. Meio: onde ele está na tela, de 0 a 1
#define passa(a,b,x) smoothstep(0.,1.,saturate(((x)-(a))/((b)-(a))))
struct Noite {
  float h2(float2 p){return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453);}
  float n2(float2 p){float2 i=floor(p),f=frac(p);f=f*f*(3.-2.*f);return lerp(lerp(h2(i),h2(i+float2(1,0)),f.x),lerp(h2(i+float2(0,1)),h2(i+float2(1,1)),f.x),f.y);}
  float fb(float2 p){float v=0.,a=.5;for(int k=0;k<5;k++){v+=a*n2(p);p=float2(p.x*1.62-p.y*1.22,p.x*1.22+p.y*1.62)+float2(13.1,7.7);a*=.5;}return v;}
} N;

float2 uv = U0.xy;
float t = Tempo;
float2 p = float2((uv.x - Meio) * Asp, uv.y);
float3 brasa = float3(0.80, 0.85, 0.93); // as fagulhas, em prata; a luz que vem do chão é da cor da fumaça

// a fumaça se dobra sobre ela mesma e sobe devagar
float2 dobra = float2(N.fb(p * 1.25 + float2(t * 0.018, t * 0.030)), N.fb(p * 1.25 + float2(5.2 - t * 0.014, 1.3 + t * 0.036)));
float f = N.fb(p * float2(1.5, 1.9) + dobra * 1.9 + float2(0.0, t * 0.045));
float fumo = passa(0.34, 0.74, f);

if (Frente > 0.5)
{
  // fagulhas em três distâncias: as de perto são maiores, mais rápidas e fora de foco
  float luz = 0.0, miolo = 0.0;
  for (int j = 0; j < 3; j++)
  {
    float fj = (float)j;
    float2 g = float2(p.x * (13.0 - fj * 4.0) + sin(t * 0.5 + uv.y * 4.0 + fj * 2.0) * 0.35 - t * 0.10, uv.y * (9.0 - fj * 2.6) + t * (0.42 + fj * 0.16));
    float2 id = floor(g), q = frac(g) - 0.5;
    float sorte = N.h2(id + fj * 31.7);
    q -= (float2(N.h2(id + 5.1), N.h2(id + 17.3)) - 0.5) * 0.7;
    q.x += q.y * 0.35; q.y *= 0.62;
    float d2 = dot(q, q), acesa = step(0.80 + fj * 0.05, sorte) * (0.55 + 0.45 * sin(t * (2.0 + sorte * 3.0) + sorte * 40.0));
    luz += exp(-d2 * (620.0 - fj * 190.0)) * acesa * (0.95 - fj * 0.22);
    miolo += exp(-d2 * 2600.0) * acesa;
  }
  luz *= passa(0.10, 0.75, uv.y);
  float baixa = passa(0.60, 1.02, uv.y + (f - 0.5) * 0.42);
  float3 cf = lerp(float3(0.042, 0.028, 0.028), Cor.rgb * 0.60, 0.75 * fumo * passa(0.70, 1.0, uv.y) * exp(-p.x * p.x * 0.9));
  float af = baixa * 0.86, al = saturate(luz);
  float3 cl = lerp(brasa, float3(1.0, 1.0, 1.0), saturate(miolo));
  Alfa = al + af * (1.0 - al);
  float3 frente = (cl * al + cf * af * (1.0 - al)) / max(Alfa, 0.001);
  return pow(max(frente, 0.0), 2.2);
}

// luz do lutador atrás dele e brasa vinda do chão, só onde há fumaça para pegar a luz
float2 pc = (p - float2(0.06, 0.36)) * float2(0.92, 1.10);
float halo = exp(-dot(pc, pc) * 3.4);
float chao = passa(0.30, 1.02, uv.y) * exp(-p.x * p.x * 0.85);
float3 cor = Cor.rgb;
float3 base = float3(0.034, 0.022, 0.024) * (0.7 + 0.6 * fumo);
base += cor * halo * (0.10 + 0.95 * fumo * (0.35 + 0.65 * fumo));
base += cor * chao * (0.12 + 0.95 * fumo * fumo);

// relâmpago dentro das nuvens: clareia a fumaça por trás, sem traço na tela
float clarao = Raio;
for (int i = 0; i < 2; i++)
{
  float fi = (float)i, periodo = 6.5 + fi * 3.7, vez = floor((t + fi * 2.9) / periodo), fase = frac((t + fi * 2.9) / periodo);
  float pulso = exp(-fase * 26.0) + 0.7 * exp(-abs(fase - 0.05) * 70.0) * step(0.03, fase);
  float2 onde = float2(-0.55 + 1.2 * N.h2(float2(vez, fi + 2.0)), 0.10 + 0.22 * N.h2(float2(vez, fi + 6.0)));
  float2 dl = (p - onde) * float2(1.5, 2.1);
  base += (cor * 0.75 + float3(0.16, 0.13, 0.15)) * pulso * exp(-dot(dl, dl) * 2.2) * (0.10 + 1.05 * fumo);
}
base += cor * clarao * (0.08 + 0.55 * fumo) * halo;

// a esquerda fica limpa para os botões; os cantos fecham
base *= 1.0 - 0.55 * passa(0.42, 0.0, uv.x);
base *= 1.0 - 0.45 * passa(0.55, 1.25, length((uv - 0.5) * float2(1.5, 1.35)));
base += (N.h2(uv * 971.0 + frac(t)) - 0.5) * 0.010; // grão fino, contra faixas no escuro

Alfa = 1.0;
// de volta para luz linear, como o Unreal espera
return pow(max(base, 0.0), 2.2);
