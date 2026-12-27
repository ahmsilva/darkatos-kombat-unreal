// pele do Boris: igual à textura e, quando Poder sobe, o olho esquerdo vira o Olho da Tempestade (roxo, com anéis e seis vírgulas). Antes é o ponto do modelo em repouso, em centímetros: X para a esquerda dele, Y para a frente, Z para cima.
// centro do olho e tamanho da abertura foram medidos em SK_Boris.glb; se o modelo mudar, meça de novo.
float2 p = Antes.xz - float2(2.70, 165.30);
float frente = step(7.0, Antes.y), liga = saturate(Poder);
p.y -= 0.07 * p.x; // o canto de fora é um pouco mais alto
float vao = 1 - pow(saturate(abs(p.x) / 1.42), 2.0), borda = min(0.43 * vao - p.y, p.y + 0.45 * vao);
float dentro = K.sv(-0.015, 0.05, borda) * step(abs(p.x), 1.42) * frente * K.sv(0.0, 0.5, liga);
float r = length(p), fino = max(Fundo * 0.0008, 0.004); // de longe os traços engrossam, para não piscar
float gira = (1 - K.sv(0.1, 1, liga)) * 9 + T * 0.35; // chega girando e depois roda devagar
float traco = 1 - smoothstep(0.050, 0.050 + fino, r); // a pupila
float raios[6] = { 0.164, 0.284, 0.457, 0.62, 0.79, 0.97 };
for (int i = 0; i < 6; i++) traco = max(traco, (1 - smoothstep(0.007, 0.007 + fino, abs(r - raios[i]))) * (i < 2 ? 0.95 : 0.7));
for (int k = 0; k < 6; k++)
{
	bool fora = k > 2; float R = fora ? 0.284 : 0.164, a = 1.5708 + 2.0944 * (k % 3) + (fora ? 3.1416 : 0) + gira, s, c; sincos(a, s, c);
	float2 q = float2(dot(p, float2(-s, c)), dot(p, float2(c, s)) - R); // q.x ao longo do anel, q.y para fora
	float cabeca = length(q) - 0.044, u = saturate(q.x / 0.105); // a cauda sai de lado, afina e curva para fora
	float cauda = max(abs(q.y - 0.018 - 0.05 * u * u) - 0.026 * (1 - u), max(-q.x, q.x - 0.105));
	traco = max(traco, 1 - smoothstep(0, fino, min(cabeca, cauda)));
}
float3 roxo = lerp(float3(0.47, 0.35, 0.63), float3(0.29, 0.19, 0.47), 1 - K.sv(0.15, 0.18, r)); // o miolo é mais escuro
roxo *= 0.55 + 0.45 * K.sv(0, 0.14, borda); // sombra das pálpebras
float3 olho = lerp(roxo, float3(0.012, 0.006, 0.02), traco);
float pulsa = 1 + 0.12 * sin(T * 9) + 0.06 * sin(T * 23);
float volta = exp(-max(0, -borda) * 3.2 - max(0, abs(p.x) - 1.3) * 3) * frente * (1 - dentro) * liga; // a pele em volta pega a luz do olho
Brilho = olho * dentro * liga * (0.5 + 2.2 * saturate(Poder - 1)) * pulsa + Pele * float3(0.55, 0.22, 1.1) * volta * 0.7 * pulsa;
return lerp(Pele, olho, dentro);
