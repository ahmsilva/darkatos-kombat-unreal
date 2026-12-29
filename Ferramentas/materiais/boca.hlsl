// dentes, gengiva, língua e o fundo da boca do rosto novo (13_rosto.py). U0.x diz qual: 0 fundo, 1 dente, 2 gengiva, 3 língua; U0.y = quanto está para dentro; U1 = altura no dente e um sorteio
float qual = round(U0.x), dentro = saturate(U0.y), luz = lerp(0.85, 0.05, pow(dentro, 0.55)) * lerp(0.45, 1, saturate(Abre * 1.6)); float3 cor = float3(0.16, 0.018, 0.016); Aspereza = 0.42;
if (qual == 1) { cor = lerp(float3(0.60, 0.545, 0.44), float3(0.52, 0.42, 0.29), K.sv(0.45, 0.95, U1.x)) * (0.93 + 0.10 * U1.y); cor *= lerp(0.88, 1, K.sv(0, 0.12, U1.x)); Aspereza = 0.20; }
else if (qual == 2) { cor = float3(0.33, 0.085, 0.075); Aspereza = 0.28; }
else if (qual == 3) { cor = float3(0.36, 0.105, 0.095) * (0.85 + 0.3 * K.rn(Antes.xy * 9)); Aspereza = 0.36; }
Oclusao = luz; Espelho = 0.5 * luz; return cor * luz;
