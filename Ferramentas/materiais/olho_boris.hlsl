// o globo do olho do Boris (Ferramentas/animar/corpo/boris/13_rosto.py). Normalmente é um olho vivo castanho-escuro; quando Poder sobe, o direito vira o olho vermelho com três vírgulas e o esquerdo vira o olho roxo com anéis e seis vírgulas.
// U0 = lugar em raios da íris; U1 = quantos cm faltam até a pálpebra de cima e a de baixo; U2.x = 0 no direito, 1 no esquerdo.
// Mira = para onde ele olha; Pupila = 1 comum; Sangue = vasos injetados / transformação; Poder = 0 comum, 1 aceso, >1 clarão; FechaD/FechaE = pálpebras (giram as vírgulas na abertura); Luz = brilho de menu.
float3 Vt = mul(Parameters.TangentToWorld, Parameters.CameraVector);
float2 d0 = U0 - Mira.xy; float raso = length(d0);
float2 fundo = Vt.xy / max(Vt.z, 0.35) * 0.20 * (1 - K.sv(0.7, 1.1, raso));
float2 d = d0 - fundo; float r = length(d), passo = max(length(ddx(U0)) + length(ddy(U0)), 0.008); // a íris fica atrás da córnea
float iris = 1 - K.sv(0.93 - passo, 1.06 + passo, raso);
float2 rumo = d / max(r, 1e-3);
float fibra = K.rn(rumo * 11 + r * 1.5 + 20) * 0.6 + K.rn(rumo * 27 + r * 2.0 + 60) * 0.4;
float3 corIris = float3(0.022, 0.0110, 0.0062) * (0.45 + 1.25 * fibra) * (1 + 0.8 * exp(-pow(abs(r - 0.48) / 0.14, 2)));
float pup = 0.33 * Pupila;
corIris = lerp(0.003, corIris * (1 - 0.85 * K.sv(0.76, 1, r)), K.sv(pup, pup + 0.07 + passo, r));
float longe = abs(U0.x) / 2.6;
float3 branco = float3(0.40, 0.355, 0.335) * lerp(1, float3(0.80, 0.62, 0.58), K.sv(0.5, 1.05, longe));
float veia = pow(saturate(1 - abs(K.rn(float2(U0.x * 2.9, U0.y * 5.2) + 40) * 2 - 1)), 8) * (0.35 + 0.65 * Sangue) * K.sv(0.45, 1.0, longe + 0.5 * Sangue);
branco *= lerp(1, float3(1, 0.38, 0.32), saturate(veia)) * lerp(1, float3(1, 0.80, 0.76), Sangue);
float sombra = lerp(0.24, 1, K.sv(-0.02, 0.34, U1.x)) * lerp(0.62, 1, K.sv(-0.02, 0.14, U1.y)) * lerp(0.55, 1, K.sv(2.75, 2.1, abs(U0.x)));
float3 cor = lerp(branco, corIris, iris) * sombra;
Aspereza = lerp(0.16, 0.045, iris); Oclusao = sombra;
Relevo = normalize(float3(d0 * 0.34 * (1 - K.sv(0.85, 1.25, raso)), 1)); // a córnea é mais saltada que o resto

// Olho da Tempestade: quando Poder > 0, o globo direito vira vermelho (3 vírgulas) e o esquerdo roxo (6 anéis + 6 vírgulas)
float liga = K.sv(0.0, 0.5, saturate(Poder));
float3 luz = 0;
if (liga > 0.001)
{
	bool roxo = U2.x > 0.5;
	float fecha = saturate(roxo ? FechaE : FechaD);
	float gira = fecha * 5.0 + T * 0.35; // abre girando e depois roda devagar
	float pulsa = 1.0 + 0.12 * sin(T * 9.0) + 0.06 * sin(T * 23.0), clarao = 2.2 * saturate(Poder - 1.0);
	float2 q = roxo ? (lerp(d0, d, 0.45) * 0.56) : (d * 0.50);
	float rq = length(q), fino = max(passo * 0.50, 0.0045), traco = 0;
	int n = roxo ? 6 : 3; float M = roxo ? 1.0 : 1.75;
	for (int k = 0; k < n; k++)
	{
		bool fora = k > 2; float R = !roxo ? 0.27 : fora ? 0.284 : 0.164;
		float a = 1.5708 + 2.0944 * (k % 3) + (fora ? 3.1416 : 0) + (roxo ? gira : -gira * 1.4), s, c; sincos(a, s, c);
		float2 v = float2(dot(q, float2(-s, c)), dot(q, float2(c, s)) - R) / M;
		float cabeca = length(v) - 0.044, u = saturate(v.x / 0.105);
		float cauda = max(abs(v.y - 0.018 - 0.05 * u * u) - 0.026 * (1 - u), max(-v.x, v.x - 0.105));
		traco = max(traco, 1 - smoothstep(0, fino, min(cabeca, cauda) * M));
	}
	float3 olho;
	if (roxo)
	{
		float raios[6] = { 0.164, 0.284, 0.457, 0.62, 0.79, 0.97 };
		traco = max(traco, 1 - smoothstep(0.050, 0.050 + fino, rq));
		for (int i = 0; i < 6; i++) traco = max(traco, (1 - smoothstep(0.007, 0.007 + fino, abs(rq - raios[i]))) * (i < 2 ? 0.95 : 0.72));
		olho = lerp(float3(0.47, 0.35, 0.63), float3(0.29, 0.19, 0.47), 1 - K.sv(0.15, 0.18, rq)) * (0.90 + 0.20 * fibra);
		olho = lerp(olho, float3(0.012, 0.006, 0.02), traco);
		Aspereza = lerp(Aspereza, 0.055, liga);
	}
	else
	{
		float claro = K.sv(0.16, -0.34, q.y + 0.10 * sin(q.x * 7));
		float3 brancoT = lerp(branco, float3(0.34, 0.03, 0.03), saturate(veia * 0.60 + 0.40 * K.sv(0.25, 0.0, U1.y) * saturate(Sangue * 2.5)));
		float3 rubro = lerp(float3(0.065, 0.004, 0.010), float3(0.75, 0.016, 0.022), claro) * (0.86 + 0.28 * fibra);
		traco = max(traco, 1 - smoothstep(0.105, 0.105 + fino, rq));
		traco = max(traco, (1 - smoothstep(0.008, 0.008 + fino, abs(rq - 0.27))) * 0.92);
		traco = max(traco, smoothstep(0.445, 0.445 + fino * 2, rq));
		olho = lerp(brancoT, lerp(rubro, float3(0.006, 0.002, 0.003), traco), iris);
	}
	olho *= sombra;
	cor = lerp(cor, olho, liga);
	luz += olho * liga * (1 - fecha) * (roxo ? 0.52 + clarao : (0.34 + clarao) * iris) * pulsa;
}
// Luz: um fio de luz da frente no menu (mais suave quando o olho já está aceso)
luz += Luz * (cor * 1.1 + 1.4 * exp(-dot(d0 - float2(-0.34, 0.40), d0 - float2(-0.34, 0.40)) * 60)) * lerp(1.0, 0.25, liga);
Brilho = luz;
return cor;
