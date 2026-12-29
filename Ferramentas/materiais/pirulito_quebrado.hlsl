// O Pirulito depois do primeiro golpe e os pedaços dele (DKPedras.cpp). U0, U1.x = lugar no Pirulito inteiro, em metros; U1.y, U2 = para onde a face olha; Vc = quanto é quebra nova, brasa e queimado. A casca é a mesma conta do Pirulito inteiro (concreto.hlsl); só a quebra mostra o miolo: brita, vergalhão e pó
float3 p = float3(U0, U1.x), n = normalize(float3(U1.y, U2)), reta = abs(n.y) > 0.72 ? float3(0, sign(n.y), 0) : abs(p.x) > abs(p.z) ? float3(sign(p.x), 0, 0) : float3(0, 0, sign(p.z)); float corte = K.sv(0.25, 0.75, Vc.x);
float escorre = K.rn(float2((p.x + p.z) * 1.7, p.y * 0.16) + 4), larga = K.rn(float2(p.x + p.z * 1.3, p.y) * 0.23), grao = K.rn(float2(p.x - p.z, p.y + p.z * 0.6) * 9) * 0.6 + K.rn(float2(p.x + p.y, p.z - p.y * 0.4) * 23) * 0.4;
float3 nf = n; float af; float3 fora = Co.pirulito(tC, tCn, tCSampler, p, reta, escorre, larga, nf, af); // a face volta a ser reta, como na peça inteira: a quina continua viva
float3 miolo = fora, nm = n; float am = 0.95, funda = 1;
[branch] if (corte > 0.01)
{
	float3 w = pow(abs(n), 4); w /= w.x + w.y + w.z; float3 a = ddx(p), b = ddy(p), q = p * 0.85; miolo = 0; float4 r = 0; float3 vai = 0;
	#define LADO(eu, ev, peso, tx, ty) { float2 uv = float2(q.eu, -q.ev), gx = float2(a.eu, -a.ev) * 0.85, gy = float2(b.eu, -b.ev) * 0.85; miolo += tQ.SampleGrad(tCSampler, uv, gx, gy).rgb * 4 * peso; float4 e = tQn.SampleGrad(tCSampler, uv, gx, gy); r += e * peso; vai += (tx * (e.x * 2 - 1) + ty * (e.y * 2 - 1)) * peso; }
	LADO(z, y, w.x, float3(0, 0, 1), float3(0, 1, 0)) LADO(x, z, w.y, float3(1, 0, 0), float3(0, 0, 1)) LADO(x, y, w.z, float3(1, 0, 0), float3(0, 1, 0))
	#undef LADO
	funda = saturate(r.w * 1.3 - 0.15); nm = normalize(n + vai * 1.7 + (grao - 0.5) * 0.35); miolo *= float3(0.40, 0.385, 0.36) * (0.45 + 0.75 * grao) * (0.35 + 0.65 * funda); // por dentro é mais claro: brita e cimento moído
	float2 f = abs(frac(p.xz / 0.46 + 0.2 * K.rn(p.yy * 0.9)) - 0.5) * 0.46; float fio = max(0.016, length(fwidth(p.xz)) * 0.6), ferro = 1 - smoothstep(fio, fio * 1.7, length(f)); miolo = lerp(miolo, float3(0.115, 0.048, 0.022) * (0.6 + 0.8 * grao), ferro); am = lerp(0.96, 0.6, ferro); // os vergalhões cortados
}
float lasca = corte * (1 - corte) * 4; float3 cA = lerp(fora, miolo, corte) * (1 + 0.35 * lasca * grao); float queima = saturate(Vc.z * 1.25 * (0.55 + 0.9 * larga)); cA *= lerp(1, 0.16 + 0.14 * grao, queima);
Normal = normalize(lerp(nf, nm, corte)); Aspereza = lerp(af, am, corte); Oclusao = lerp(1, 0.4 + 0.6 * funda, corte);
float arde = saturate(Vc.y * Esfria), viva = K.sv(1 - arde, 1.25 - arde, 0.25 + 0.55 * (1 - funda * corte) + 0.35 * grao) * arde; // a brasa apaga por último nas frestas
Fogo = lerp(Cor, lerp(Cor, float3(1, 1, 1), 0.55), viva * viva) * viva * viva * 9 + (cA * Co.rua(p.y) * 0.13 + Co.ouro(cA, p.y, Normal)) * (1 - queima);
Normal = Normal.xzy; // na ordem do Unreal
return cA;
