// o chão em volta do corte: rachaduras em brasa que correm para longe, terra que avermelha e a queimada que fica depois
float2 p = WSDemote(Lugar).xy * 0.01; float4 d = RU.longe(p, Buraco0); float x = max(0, d.z - RU.corte(d.w, Buraco1, Buraco3) * 0.9), alcance = max(Racha, 0.01), onde = RU.fb(float3(p * 0.21, Buraco1.w));
float f = 1 - x / alcance + (onde - 0.5) * 0.5 * saturate(x * 0.3), risco = 0, halo = 0; float2 torto = (float2(RU.n3(float3(p * 0.7, 1)), RU.n3(float3(p * 0.7, 9))) - 0.5) * 0.7;
if (f > 0) // três tamanhos de fenda: as finas só perto, as grandes vão até o fim
{
	float3 e = float3(RU.fenda((p + torto) * 0.8 + Buraco1.w) / 0.8, RU.fenda((p + torto * 1.6) * 0.28 + 5) / 0.28, RU.fenda((p + torto * 3) * 0.085 + 9) / 0.085), larg = float3(0.05 * K.sv(0.45, 1, f), 0.13 * K.sv(0.12, 0.8, f), 0.34 * K.sv(0, 0.7, f)) + 1e-4;
	float3 r = 1 - smoothstep(larg * 0.35, larg, e), b = exp(-e / (larg * 3.5)) * saturate(larg * 40); risco = max(r.x, max(r.y, r.z)); halo = max(b.x * 0.6, max(b.y, b.z));
}
float queima = Queimado * (1 - K.sv(0.3, 1, x / max(Buraco2.x - Buraco1.y, 0.5) + (onde - 0.5) * 0.9));
float4 s = tS.Sample(tSSampler, p * 0.23); float2 ar = tSa.Sample(tSaSampler, p * 0.23).rg; float3 carvao = s.rgb * float3(0.15, 0.11, 0.09) * (0.5 + onde) * saturate(ar.x * 1.4 - 0.3), cor = lerp(carvao, 0.012, risco);
float pulso = lerp(0.88 + 0.12 * sin(t * 3.1 + onde * 25), RU.pisca(t, floor(onde * 11) / 11), Eletrico), k = Acende * saturate(f * 1.6 + 0.15);
float campo = Acende * (exp(-x / max(alcance * 0.3, 0.5)) * (0.1 + 0.32 * onde * onde) + 0.5 * exp(-x / 0.9)) * step(0.02, f + 0.1); // a terra inteira esquenta
float3 luz = RU.arde(saturate(risco * (0.45 + 0.5 * k)) * saturate(k * 1.5), Cor, Quente) * pulso + Cor * (halo * k * 0.9 * pulso + campo * (1 - 0.6 * Eletrico));
Cobre = saturate(max(max(risco * 0.95, queima * 0.92), min(0.35, campo * 0.8 + halo * k * 0.3))); Aspereza = lerp(ar.y, 0.55, risco); float2 re = tSn.Sample(tSnSampler, p * 0.23).xy * 2 - 1; Normal = normalize(float3(re.x, -re.y, 0.75)); Brilho = luz / max(Cobre, 0.03);
return saturate(cor);
