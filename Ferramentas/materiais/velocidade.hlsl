// O desfoque de quem voa depressa. O do motor borra pelo que cada ponto andou de verdade, e lá no alto o mar, o céu e as montanhas estão tão longe que quase não andam: a velocidade some.
// Aqui o que passa de Longe borra como se estivesse a essa distância. O que está mais perto (o próprio lutador, o chão embaixo dele) fica com o borrão do motor.
// Vel = o caminho andado com o obturador aberto, em cm, nos eixos da câmera: direita, cima, frente. Alvo = onde o rival está na tela e o raio em volta dele que fica nítido, em alturas de tela
#define CENA(u) max(SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(u, 14), 14), 14, true).rgb, 0)
#define FUNDO(u) SceneTextureLookup(Parameters, ClampSceneTextureUV(ViewportUVToSceneTextureUV(u, 1), 1), 1, false).r
float2 uv = GetViewportUV(Parameters), meia = 1 / float2(View.ViewToClip[0][0], View.ViewToClip[1][1]), prop = float2(meia.x / meia.y, 1);
// quanto cada ponto borra: nada até Longe, crescendo até o horizonte, e quase nada em volta do rival
#define SOLTO(u) (saturate(1 - Longe / max(FUNDO(u), 1)) * lerp(0.08, 1, K.sv(1, 3.2, length(((u) - Alvo.xy) * prop) / max(Alvo.z, 1e-4))))
float3 c = Cena.rgb; float eu = SOLTO(uv);
float2 p = (uv * 2 - 1) * float2(1, -1) * meia, passo = (p * Vel.z - Vel.xy) / Longe / meia * float2(0.5, -0.5); // para onde a imagem corre: foge do ponto para onde se voa
float anda = length(passo * prop); passo *= eu / (1 + anda / Limite);
[branch] if (anda * eu > 0.0008)
{
	const int N = 16; float grao = frac(52.9829189 * frac(dot(floor(Pixel) + 5.588238 * (View.StateFrameIndex % 64), float2(0.06711056, 0.00583715)))); // cada ponto começa num lugar: as cópias viram um borrão liso
	float w0 = 0.02 / (1 + dot(c, 0.3333)); float4 soma = float4(c, 1) * w0;
	[loop] for (int i = 0; i < N; i++)
	{
		float2 u = saturate(uv + passo * ((i + grao) / N - 0.5)); float3 x = CENA(u);
		soma += float4(x, 1) * (SOLTO(u) / (1 + dot(x, 0.3333))); // quem está perto ou é o rival não escorre para o fundo; e luz muito forte pesa menos, para o sol não virar uma barra
	}
	c = soma.rgb / soma.a;
}
#undef SOLTO
#undef FUNDO
#undef CENA
return c;
