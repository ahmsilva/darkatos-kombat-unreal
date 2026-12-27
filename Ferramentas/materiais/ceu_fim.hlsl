// o céu do planeta destruído: teto de fumaça e cinza aceso por baixo, colunas de erupção no horizonte e pedras em chamas caindo
float3 v = normalize(WSDemote(Lugar) - WSDemote(Meio)).xzy; float y = max(v.y, 0.0), az = atan2(v.z, v.x);
if (Medindo > 0.5) return lerp(float3(0.62, 0.27, 0.15), float3(0.26, 0.17, 0.16), K.sv(0.0, 0.6, v.y)); // a luz que o céu manda: brasa embaixo, fuligem em cima
float2 p = v.xz / (y + 0.16); float2 dobra = float2(FM.fb(p * 0.8 + T * 0.010), FM.fb(p * 0.8 + 13.0 - T * 0.008)) - 0.5; float2 e = p * 1.15 + dobra * 1.7 + float2(T * 0.012, T * 0.006);
float n = FM.fb(e), fino = FM.fb(e * 3.1 + dobra * 2.0) * 0.62 + FM.fb(e * 8.7 - dobra * 3.0) * 0.38, d = K.sv(0.30, 0.72, n * 0.70 + fino * 0.36);
float luz = saturate((n + fino * 0.4 - FM.fb(e + normalize(p + 0.001) * 0.20) - FM.fb((e + normalize(p + 0.001) * 0.05) * 3.1 + dobra * 2.0) * 0.4) * 3.6 + 0.36); // o fogo está no horizonte: acende o lado da nuvem que olha para lá
float baixo = 1.0 - K.sv(0.0, 0.55, y);
float3 c = lerp(float3(0.17, 0.045, 0.018), float3(0.016, 0.012, 0.013), d) * (0.4 + 1.1 * fino);
c += float3(0.60, 0.125, 0.028) * luz * luz * (0.12 + 0.8 * baixo) * (0.35 + 0.65 * d);
float rasgo = K.sv(0.62, 0.80, 1.0 - n) * K.sv(0.45, 0.7, FM.fb(p * 0.35 + 40.0)); c += float3(1.0, 0.27, 0.05) * rasgo * (0.35 + 0.5 * fino) * (0.4 + 0.6 * baixo); // onde o teto rasga aparece o fogo de cima
float hor = exp(-y * 11.0); c = lerp(c, float3(0.70, 0.150, 0.030) * (0.45 + 0.5 * FM.fb(float2(az * 3.0, y * 9.0 - T * 0.02))), hor * 0.72);
for (int i = 0; i < 6; i++) // colunas de erupção: sobem fervendo, abrem no alto e tombam com o vento
{
	float k = float(i), a0 = k * 1.047 + 0.45 * sin(k * 7.7), sobe = y * (1.0 + 0.3 * sin(k * 3.3)), dx = az - a0; dx -= 6.28318 * floor(dx / 6.28318 + 0.5); dx -= sobe * sobe * 0.7;
	float larg = 0.030 + 0.020 * frac(k * 0.37) + sobe * 0.22 + 0.25 * K.sv(0.32, 0.62, sobe), esc = 13.0; float2 g = float2(dx * esc + k * 9.0, sobe * esc - T * 0.12); g += (float2(K.rn(g * 0.9), K.rn(g * 0.9 + 5.0)) - 0.5) * 0.7; float rolo = FM.fb(g) * 0.7 + FM.fb(g * 3.3) * 0.3, f = 1.0 - abs(dx) / larg + (rolo - 0.5) * 1.9;
	float massa = K.sv(0.0, 0.35, f) * (1.0 - K.sv(0.50, 0.85, sobe)), brasa = exp(-sobe * 6.0), lado = saturate(0.35 + (rolo - FM.fb(g + float2(0.0, -0.28)) * 0.7 - FM.fb((g + float2(0.0, -0.08)) * 3.3) * 0.3) * 4.0);
	float3 fumo = float3(0.030, 0.021, 0.020) * (0.3 + 1.5 * rolo) + float3(0.70, 0.15, 0.030) * lado * (0.13 + 0.9 * brasa) + float3(1.0, 0.33, 0.06) * brasa * brasa * K.sv(0.45, 0.8, rolo + 0.35 * f) * 1.3; c = lerp(c, fumo, massa * 0.94);
}
for (int j = 0; j < 7; j++) // pedaços do planeta voltando em chamas
{
	float k = float(j), dura = 5.0 + 3.0 * frac(k * 0.71), t = T / dura + k * 0.37, vez = floor(t), u = frac(t), r1 = frac(sin(vez * 12.9 + k * 78.2) * 4375.5), r2 = frac(sin(vez * 39.3 + k * 11.1) * 2475.3);
	float2 o = float2(az, v.y) - float2(-3.14159 + 6.28318 * r1, 0.85); o.x -= 6.28318 * floor(o.x / 6.28318 + 0.5); float2 rumo = normalize(float2(r2 - 0.5, -0.75)); float anda = u * 1.25, ao = dot(o, rumo) - anda, de = abs(dot(o, float2(-rumo.y, rumo.x)));
	float cauda = ao < 0.0 ? exp(ao * 24.0) * 0.55 + exp(ao * 160.0) : exp(-ao * 300.0), fio = exp(-de * lerp(230.0, 620.0, saturate(-ao * 9.0))); // cabeça grossa, cauda que afina c += float3(1.0, 0.36, 0.09) * cauda * fio * 2.6 * K.sv(0.0, 0.08, u) * K.sv(0.0, 0.04, v.y);
}
return c;
