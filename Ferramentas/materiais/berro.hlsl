// A luz do grito do Raff. Tudo aqui é luz na imagem, sem forma sólida; quem mexe nos números é ADKModo::Berrar.
// Foco = onde está a boca (ou a cúpula) na tela, a proporção da tela e até que distância, em cm, vai o corpo dele. Partes = quanto há de: rosto inundado, leque de luz no escuro, coluna, negativo
// Medidas = raio do círculo do negativo, raio da cúpula, altura na tela em que a coluna toca o chão, meia largura da coluna (em alturas de tela)
#define FUNDO(u) SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(u, 1), 1), 1, false).r
float2 uv = GetViewportUV(Parameters), q = (uv - Foco.xy) * float2(Foco.z, 1), px = float2(abs(ddx(uv.x)), abs(ddy(uv.y)));
float r = length(q); float2 n = q / max(r, 1e-4); float3 c = saturate(Cena.rgb); float l = dot(c, float3(0.30, 0.59, 0.11));
float corpo = 0; for (int i = 0; i < 4; i++) corpo += 1 - K.sv(Foco.w * 0.96, Foco.w, FUNDO(uv + px * (float2(i & 1, i >> 1) * 1.6 - 0.8))); corpo *= 0.25;
// as faixas de luz: largas e macias, cada uma no seu passo; nunca um fio
float t = Tempo, larga = K.rn(n * 2.0 + float2(t * 0.22, 7)), media = K.rn(n * 4.6 + float2(3, t * 0.40)), fina = K.rn(n * 17 + float2(t * 0.8, 21));
float faixa = saturate(K.sv(0.22, 0.66, larga * 0.55 + media * 0.45) * (0.70 + 0.45 * fina)), pulso = 0.93 + 0.07 * sin(t * 37) * sin(t * 13);
// o rosto inundado: a luz nasce no fundo da boca e lava tudo; o desenho do rosto continua, em claro sobre claro
if (Partes.x > 0)
{
	float f = Partes.x, halo = exp(-r * r / pow(0.10 + 0.42 * f, 2)), k = saturate(f * (halo * 1.5 + 0.72 * f)) * lerp(0.75, 1, corpo);
	float3 lavado = lerp(Cor * 0.22, Cor, K.sv(0.0, 0.50, l)); lavado = lerp(lavado, float3(0.90, 1, 0.96), K.sv(0.34, 1.05, l + 0.06 * halo));
	c = lerp(c, lavado, k); c += Cor * (halo * 0.26 + 0.30 * exp(-r * 3.2) * faixa) * f * pulso; c += exp(-r * r / 0.0022) * f * 0.35;
}
// o leque: tudo escuro menos ele, aceso, e faixas de luz abrindo da boca para os dois lados e para cima
if (Partes.y > 0)
{
	float cima = 1 - K.sv(-0.02, 0.16, n.y), lados = K.sv(0.05, 0.42, abs(n.x)), pe = pow(K.rn(float2(n.x * 9 + 4, 2)), 3) * K.sv(0.55, 0.9, n.y) * 0.5;
	float3 fundo = lerp(float3(0.002, 0.004, 0.012), float3(0.01, 0.03, 0.13), K.sv(0.55, 1.05, uv.y)); float luz = (cima * lados * faixa + pe) * exp(-r * 0.12) * K.sv(0.0, 0.10, r) * pulso;
	fundo += Cor * luz * 0.95 + pow(luz, 3) * 0.25;
	float3 dele = lerp(Cor * 0.10, Cor * 0.85, K.sv(0.03, 0.26, l)); dele = lerp(dele, float3(0.90, 1, 0.98), K.sv(0.20, 0.52, l + 0.16 * exp(-r * 2.2)));
	float3 x = lerp(fundo, dele * (1 - 0.92 * K.sv(0.90, 1.02, uv.y)), corpo) + Cor * exp(-r * r / 0.020) * 0.40 * pulso + exp(-r * r / 0.0008) * 0.8; c = lerp(c, x, Partes.y);
}
// a coluna: uma luz larga e macia atrás dele, que vira silhueta
if (Partes.z > 0)
{
	float x = abs(q.x) / Medidas.w, faixaZ = 1 / (1 + pow(x, 5)), chao = 1 - K.sv(Medidas.z - 0.01, Medidas.z + 0.05, uv.y), sobe = lerp(0.62, 1, saturate(1 - uv.y)) * (0.92 + 0.08 * K.rn(float2(q.x * 14, uv.y * 3 + t * 2)));
	float3 frio = lerp(l.xxx, c, 0.45) * float3(0.42, 0.62, 0.95), atras = frio + Cor * (faixaZ * chao * sobe * 1.05 + 0.10 / (1 + x * x)) * pulso; atras += Cor * 0.30 * exp(-pow(q.x / (Medidas.w * 1.5), 2) - pow((uv.y - Medidas.z) / 0.05, 2));
	corpo *= 1 - max(K.sv(Medidas.z - 0.004, Medidas.z + 0.012, uv.y) * K.sv(0.05, 0.09, abs(q.x)), K.sv(Medidas.z + 0.012, Medidas.z + 0.026, uv.y)); float3 dele = c * 0.42 + Cor * 0.16 * K.sv(0.15, 0.6, l); c = lerp(c, lerp(atras, dele, corpo), Partes.z);
}
// o negativo: um círculo que se abre; dentro dele a noite vira dia, fora tudo fica quase preto. No meio, a cúpula de luz pousada no chão
if (Partes.w > 0)
{
	float neg = 1 - l; float3 dia = lerp(float3(0.01, 0.05, 0.16), float3(0.25, 0.55, 0.80), K.sv(0.10, 0.62, neg)); dia = lerp(dia, float3(0.92, 1, 1), K.sv(0.60, 0.92, neg));
	float3 breu = l * float3(0.05, 0.17, 0.46) * 0.85; float dentro = 1 - K.sv(Medidas.x - 0.004, Medidas.x + 0.004, r), aro = exp(-pow((r - Medidas.x) / 0.011, 2));
	float3 x = lerp(breu, dia, dentro) * (1 - 0.92 * aro); float acima = 1 - K.sv(0.0, 0.012, q.y), R = Medidas.y;
	x += Cor * (0.75 * exp(-max(r - R, 0) / (R * 0.9)) * acima + 0.55 * exp(-abs(q.x) / (R * 0.8) - max(q.y, 0) / (R * 1.1)) * (1 - acima)) * pulso;
	x = lerp(x, Cor * 0.95, (1 - K.sv(R * 1.20, R * 1.30, r)) * acima); x = lerp(x, float3(1, 1, 1), (1 - K.sv(R * 0.93, R * 1.03, r)) * acima); c = lerp(c, x, Partes.w);
}
// a forma nova: a noite some em volta dele e só as chamas verdes ficam acesas
if (Breu > 0) { float chama = K.sv(0.02, 0.22, c.g - max(c.r, c.b) * 0.92); float3 noite = lerp(l.xxx, c, 0.4) * float3(0.10, 0.16, 0.42); c = lerp(c, lerp(noite, c * 1.12, max(corpo, chama)), Breu); }
if (Brilho > 0) for (int o = 0; o < 2; o++)
{
	float2 e = (uv - (o ? Olhos.zw : Olhos.xy)) * float2(Foco.z, 1) / Raio; float d2 = dot(e * float2(1, 2.3), e * float2(1, 2.3)); c = lerp(c, float3(0.96, 1, 0.99), saturate(1.5 * exp(-d2 * 1.6)) * Brilho); c += Cor * exp(-dot(e, e) * 0.5) * 0.22 * Brilho;
}
#undef FUNDO
return saturate(c);
