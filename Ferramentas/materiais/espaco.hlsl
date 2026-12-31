// Contas das cenas finais. As estrelas vieram de src/astros.js; a Terra, a lua e o sol foram refeitos aqui. Os lugares são os do original: x para o lado, y para cima, z para a câmera.
#ifndef ASTRO
#define ASTRO 6000 // raio do astro em centímetros; a lua define o dela, e LUA troca a lava por eletricidade
#endif
struct FEspaco
{
	/** de onde vem o sol que ilumina a Terra */
	float3 sol() { return normalize(float3(-0.62, 0.48, 0.62)); }
	float sv(float a, float b, float x) { float t = saturate((x - a) / (b - a)); return t * t * (3 - 2 * t); } // cópia da de comum.hlsl: uma estrutura não enxerga a outra
	float h3(float3 p) { return frac(sin(dot(p, float3(41.3, 289.1, 97.7))) * 43758.5); }
	float n3(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h3(i), h3(i + e.yxx), f.x), lerp(h3(i + e.xyx), h3(i + e.yyx), f.x), f.y), lerp(lerp(h3(i + e.xxy), h3(i + e.yxy), f.x), lerp(h3(i + e.xyy), h3(i + e.yyy), f.x), f.y), f.z); }
	float fb(float3 p) { return n3(p) * 0.55 + n3(p * 2.1) * 0.3 + n3(p * 4.3) * 0.15; }
	/** cor da tela para cor de luz */
	float3 tela(float3 c) { c = max(c, 0); return lerp(pow(c * 0.9478672986 + 0.0521327014, 2.4), c * 0.0773993808, step(c, 0.04045)); }
	float3 gira(float3 v, float3 k, float a) { return v * cos(a) + cross(k, v) * sin(a) + k * dot(k, v) * (1 - cos(a)); }
	float2 mapa(float3 q) { return float2(atan2(q.x, q.z) / 6.28318 + 0.5, 0.5 - asin(clamp(q.y, -1, 1)) / 3.14159); }
	float2 rumo(float2 q) { return normalize(q + 1e-4); }
	/** calor de 0 a 1, em luz: apagado, vermelho, laranja e quase branco */
#ifdef LUA
	float3 calor(float h) { h = saturate(h); float3 x = lerp(float3(0.26, 0.05, 1), float3(0.5, 0.3, 1), sv(0.28, 0.72, h)); x = lerp(x, float3(0.88, 0.84, 1), sv(0.72, 1, h)); return x * (exp2(h * 4.4) - 1) * 0.42; }
#else
	float3 calor(float h) { h = saturate(h); float3 x = lerp(float3(1, 0.06, 0.006), float3(1, 0.4, 0.07), sv(0.28, 0.72, h)); x = lerp(x, float3(1, 0.84, 0.58), sv(0.72, 1, h)); return x * (exp2(h * 4.4) - 1) * 0.42; }
#endif
	/** para que lado estão o leste e o norte num ponto q do astro; x traz a inclinação do mapa de relevo */
	float3 relevo(float3 q, float2 x) { x = x * 2 - 1; float3 leste = normalize(float3(q.z, 0, -q.x) + float3(1e-5, 0, 0)); return normalize(q * sqrt(saturate(1 - dot(x, x))) + leste * x.x + cross(q, leste) * x.y); }
	/** distância, em ângulo, até onde a visão de calor saiu: o Brasil. É dali que a Terra racha e explode */
#ifdef LUA
	float frente(float3 q) { return acos(clamp(dot(q, float3(0.21, 0.13, 0.969)), -1, 1)); } // na lua, de onde caem os raios
#else
	float frente(float3 q) { return acos(clamp(dot(q, float3(-0.735913, -0.139173, 0.662619)), -1, 1)); }
#endif
	/** segundos desde que a explosão chegou a este lado do planeta */
#ifdef LUA
	float hora(float3 q, float ex) { return max(0, ex - 0.1 * frente(q)); }
#else
	float hora(float3 q, float ex) { return max(0, ex - 0.42 * frente(q)); } // na Terra ela leva 1,3 s para dar a volta: é a demora que mostra o tamanho
	/** a África e o sul da Europa, o lado que fica de frente para a câmera: 1 = placa que não se esfarela, para se reconhecer a Terra até o fim */
	float fica(float3 q) { return sv(0.78, 0.92, dot(q, float3(0.294, 0.309, 0.904))); }
#endif
	/** onde está, agora, um ponto da Terra partida. P e sP = meio da placa e a sorte dela; S e sS = do pedaço. As placas saem inteiras e se desfazem no caminho. n gira junto */
	float3 anda(float3 p, float3 P, float sP, float3 S, float sS, float racha, float ex, inout float3 n)
	{
		float r = length(P); float3 dP = P / r, dS = normalize(S), h = float3(frac(sS * 17.3), frac(sS * 41.7), frac(sS * 73.1)) - 0.5, kP = normalize(cross(dP, float3(0.3, 0.9, 0.2) + sP)), kS = normalize(h + 0.01), lP = dP; float lS = sP, foi = sv(0, 0.5, racha * 3.6 - frente(dP)) * racha * racha * step(0.86, r); // lP e lS: a placa enquanto só racha
#ifdef LUA
		float e = hora(dP, ex), g = 1 - exp(-e * 1.9), solta = max(0, e - 0.12 - 0.4 * sS), gs = 1 - exp(-solta * 1.1), junta = 0;
#else
		float junta = fica(dP) * step(0.86, r), e = hora(dP, ex), g = 1 - 0.35 * exp(-e * 2.6) - 0.65 * exp(-e * 0.35), solta = max(0, e - 0.4 - 1.3 * sS), gs = (1 - exp(-solta * 0.5)) * (1 - 0.85 * junta); // um tranco, e depois a deriva lenta de coisa do tamanho de um continente
		dP = normalize(lerp(dP, float3(0.294, 0.309, 0.904), 0.6 * junta)); sP = lerp(sP, 0.2, 0.75 * junta); // as placas da África vão quase juntas
#endif
		float aP = foi * 0.09 * (lS - 0.5) + (g * (0.2 + 0.9 * frac(sP * 5.7)) + e * 0.03) * (1 - 0.8 * junta), aS = gs * (0.5 + 2.8 * frac(sS * 7.3)) + solta * 0.1 * (sS + 0.2) * (1 - 0.9 * junta);
		float3 x = gira(p - S, kS, aS) + (S - P) * (1 + gs * (0.6 + 1.3 * sS)) + (dS * (sS - 0.25) + h * 0.8) * gs * 0.55; n = gira(n, kS, aS);
		x = gira(x, kP, aP); n = gira(n, kP, aP);
		return x + P + lP * foi * (0.008 + 0.045 * lS) + dP * (g * (0.4 + 0.95 * sP) * (0.3 + 0.95 * r) + e * 0.018) + float3(-0.30, 0.24, 0.10) * g * junta; // e saem para o alto, à esquerda: o núcleo aceso aparece no meio
	}
#ifndef LUA
	/** no Fim do Mundo, o que se soma a cada pedaço (já com o giro) para ele abrir para os lados e para trás: vindo para a câmera, ele tamparia o núcleo e o Dedos */
	float3 abre(float3 P, float sP, float ex, float giro)
	{
		float r = length(P), e = hora(P / r, ex), l = 1 - exp(-max(0, e - 0.25) * 0.55), longe = frac(sP * 7.7); float3 w = gira(P / r, float3(0, 1, 0), giro);
		float2 lado = normalize(w.xy + 0.35 * (float2(longe, frac(sP * 23.1)) - 0.5) + 1e-3);
		float3 v = float3(lado * float2(1.35, 0.8) * (0.55 + 0.95 * longe + 0.35 * sv(0.86, 0.5, r)), -1.15 * max(0, w.z) - 0.5 * frac(sP * 13.3));
		return lerp(v, float3(-0.63, -0.29, -1.6), fica(P / r) * step(0.86, r)) * l; // a África para à esquerda dele, inteira e no quadro
	}
#endif
	/** as tempestades e as faixas de Saturno no ponto q do mapa: sem elas não se vê que ele gira */
	float3 manchas(float3 c, float3 q)
	{
		float a = length((q - normalize(float3(0.35, -0.36, 0.86))) * float3(1, 2.1, 1)) / 0.24, b = length((q - normalize(float3(-0.8, 0.42, -0.4))) * float3(1, 1.9, 1)) / 0.15;
		c = lerp(c, float3(0.62, 0.36, 0.17) * (0.55 + 0.6 * fb(float3(a * 5 + n3(q * 9) * 2, 1, 1))), 0.6 * (1 - sv(0.6, 1, a))); c = lerp(c, float3(0.85, 0.78, 0.62), 0.55 * (1 - sv(0.5, 1, b))); return c * (0.9 + 0.2 * fb(q * float3(7, 30, 7) + 3));
	}
	/** a cor de Marte no ponto q do mapa: pó de ferro, planícies de basalto, o grande cânion e o gelo dos polos. foto = o cinza das crateras da lua ali */
	float3 marte(float foto, float3 q)
	{
		float a = fb(q * 2.2 + 3), b = fb(q * 6 + 11); float3 c = lerp(float3(0.60, 0.235, 0.085), float3(0.15, 0.068, 0.042), 0.85 * sv(0.44, 0.64, a * 0.75 + b * 0.25)); c = lerp(c, float3(0.80, 0.43, 0.21), 0.55 * sv(0.5, 0.72, fb(q * 3.3 + 27)));
		float vale = abs(q.y + 0.11 + (b - 0.5) * 0.2), racha_ = (1 - sv(0.006, 0.034, vale)) * sv(0.1, 0.45, q.x); c *= (0.5 + 1.1 * foto) * (1 - 0.7 * racha_); return lerp(c, float3(0.86, 0.83, 0.80), 0.92 * sv(0.90, 0.935, abs(q.y) + (b - 0.5) * 0.09));
	}
	/** o ponto p caindo em espiral no poço: s vai de 0 a 1 e leva todos; sorte separa quem vai antes, e os de perto vão primeiro. resta = quanto do pedaço ainda sobra */
	float3 traga(float3 p, float3 poco, float s, float sorte, out float resta)
	{
		float3 v = p - poco; float k = pow(saturate((s * 2.1 - sorte * 0.55 - 0.14 * length(v)) / 0.9), 1.7) * step(0.0001, s); resta = 1 - sv(0.55, 1, k);
		return poco + gira(v, normalize(float3(0.25, 0.94, 0.3)), k * k * 3.6) * (1 - k);
	}
#if !VERTEXSHADER
	/** foto da rocha pelos três lados, para as paredes não esticarem */
	float3 rocha(Texture2D f, SamplerState s, float3 q, float3 w) { return f.Sample(s, q.yz).rgb * w.x + f.Sample(s, q.xz).rgb * w.y + f.Sample(s, q.xy).rgb * w.z; }
#endif
};
FEspaco E;
