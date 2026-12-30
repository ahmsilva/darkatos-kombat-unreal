// a brasa do chão aberto: acende o fundo das fendas de verdade, que estão no mapa de dano (dano.hlsl), e esquenta a terra em volta do corte. As fendas em si são relevo do chão
float2 p = WSDemote(Lugar).xy * 0.01; float4 l = RU.longe(p, Buraco0); float x = max(0, l.z - RU.corte(l.w, Buraco1, Buraco3) * 0.9), alcance = max(Racha, 0.01), onde = RU.fb(float3(p * 0.21, Buraco1.w));
float f = 1 - x / alcance + (onde - 0.5) * 0.5 * saturate(x * 0.3); float3 d = Dano.ler(tD, tDSampler, p, DanoOnde); float dentro = step(0.001, f) * step(d.r, 0.95), risco = Dano.sv(0.62, 0.78, d.r + Dano.dente(p) * 0.2) * dentro, halo = Dano.sv(0.2, 0.66, d.r) * dentro;
float pulso = lerp(0.88 + 0.12 * sin(t * 3.1 + onde * 25), RU.pisca(t, floor(onde * 11) / 11), Eletrico), k = Acende * saturate(f * 1.6 + 0.15);
float campo = Acende * (exp(-x / max(alcance * 0.3, 0.5)) * (0.1 + 0.32 * onde * onde) + 0.5 * exp(-x / 0.9)) * step(0.02, f + 0.1); // a terra inteira esquenta
float3 luz = RU.arde(saturate(risco * (0.45 + 0.5 * k)) * saturate(k * 1.5), Cor, Quente) * pulso + Cor * (halo * halo * k * 0.6 * pulso + campo * (1 - 0.6 * Eletrico));
Cobre = saturate(max(risco * 0.8 * saturate(k * 2), min(0.35, campo * 0.8 + halo * k * 0.3))); Aspereza = 0.7; Brilho = luz / max(Cobre, 0.03);
return float3(0.02, 0.014, 0.01);
