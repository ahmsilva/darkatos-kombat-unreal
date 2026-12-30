// bigode, sobrancelha e cílios do rosto novo: cada fio é uma fita que afina (13_rosto.py). U0 = sorteio do fio e quanto falta até a ponta; U1.x = 1 no bigode. Grisalho: o Soberano; Escuro: o Boris; Louro: o Raff, em que U1.y = 1 na barba e no bigode e 0 na sobrancelha e nos cílios, mais escuros
float grisalho = Grisalho * U1.x * step(0.30, frac(U0.x * 7.31)); float3 cor = lerp(float3(0.020, 0.0115, 0.0070), float3(0.060, 0.036, 0.021), U0.x * U0.x);
cor = lerp(cor, lerp(float3(0.0085, 0.0062, 0.0048), float3(0.028, 0.019, 0.0135), U0.x * U0.x), Escuro);
cor = lerp(cor, lerp(lerp(float3(0.050, 0.027, 0.012), float3(0.135, 0.078, 0.034), U0.x * U0.x), lerp(float3(0.120, 0.064, 0.025), float3(0.360, 0.212, 0.088), U0.x * U0.x), saturate(U1.y)), Louro);
cor = lerp(cor, float3(0.26, 0.245, 0.235) * (0.7 + 0.5 * frac(U0.x * 3.7)), grisalho); cor *= lerp(0.55, 1.15, K.sv(0, 0.7, U0.y));
Aspereza = lerp(0.62, 0.44, U0.y); Oclusao = lerp(0.35, 1, K.sv(0, 0.5, U0.y)); Espelho = 0.35; return cor;
