// As luzes dos carros do trânsito, que só somam (Ferramentas/arena/transito.mjs explica U0, U1 e U2): o clarão do farol e o da lanterna no asfalto, e o halo de cada lâmpada. Aceso = freio, seta (-1 esquerda, 1 direita) e força.
// O halo olha sempre para a câmera e nunca tem menos de sete pontos da tela de largura, com o miolo suave: é por isso que, de longe, a avenida continua sendo um colar de luzes que anda, em vez de chuvisco
float tipo = floor(U1.x + 0.5), raio = U1.y; float2 q = U0;
#if !DESENHA
if (tipo > 1.5) { float3 f = Olho - Lugar; float d = max(length(f), 1); f /= d; float3 lado = normalize(cross(float3(0, 0, 1), f) + float3(1e-5, 0, 0)), cima = cross(f, lado); float menor = d * 7.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w; Empurra = (lado * q.x + cima * q.y) * max(raio * 100, menor) + f * min(45, d * 0.02); }
#else
float3 cor = 0; float longe = Fundo * 0.01, fura = min(exp2(max(longe - 140, 0) * NevoaLonge * 0.55), 7), freio = Aceso.x;
if (tipo < 1.5) // no asfalto
{
	float x = q.x, y = abs(q.y), larga = tipo < 0.5 ? 0.16 + 0.62 * x : 0.35 + 0.4 * x, f = exp(-y * y / (larga * larga) * 1.6) * smoothstep(0, 0.10, x) * pow(saturate(1 - x), 1.7) * smoothstep(1, 0.8, y); if (tipo < 0.5) f *= 0.75 + 0.25 * smoothstep(0.02, 0.3, y); // dois faróis, um de cada lado
	cor = tipo < 0.5 ? float3(1, 0.90, 0.72) * 0.17 * f : float3(1, 0.05, 0.025) * (0.05 + 0.16 * freio) * f;
}
else
{
	float d2 = dot(q, q), frente = saturate(dot(normalize(Face), Olhar)), menor = Fundo * 7.0 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w, cabe = saturate(raio * 100 / max(raio * 100, menor)), f = (exp(-d2 * 11) * 1.4 + exp(-d2 * 3.2) * 0.22) * smoothstep(1, 0.75, d2) * lerp(0.22, 1, cabe);
	if (tipo < 2.5) cor = float3(1, 0.91, 0.76) * 3.4 * f * frente * frente; else if (tipo < 3.5) cor = float3(1, 0.045, 0.02) * (0.75 + 2.1 * freio) * f * sqrt(frente); else cor = float3(1, 0.42, 0.04) * 2.4 * f * sqrt(frente) * step(0.5, Aceso.y * U2.x) * step(0.45, frac(T * 1.45)) * smoothstep(420, 260, longe); // farol, lanterna e seta. De longe a seta não aparece: centenas delas fariam a avenida piscar
}
cor *= fura * Aceso.z;
return cor;
#endif
return 0;
