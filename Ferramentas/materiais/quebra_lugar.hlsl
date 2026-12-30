// Onde está cada peça dos oito prédios que se quebram por dentro (DKEstruturas.cpp). tD: 1024 x 28, 256 peças por linha, quatro pontos por peça: lugar em metros e estado (0 presa ao prédio, 1 solta, 2 sumiu), giro, e os dois do quadro anterior. A última peça é o prédio inteiro, que tomba e afunda ao desabar
struct FQuebra
{
	float3 gira(float4 q, float3 v) { return v + 2 * cross(q.xyz, cross(q.xyz, v) + q.w * v); }
	void ler(Texture2D t, int i, int antes, out float4 onde, out float4 giro) { int3 c = int3((i % 256) * 4 + antes * 2, i / 256, 0); onde = t.Load(c); giro = t.Load(c + int3(1, 0, 0)); }
	/** onde.w = 1: a peça já se soltou */
	void peca(Texture2D t, float qual, int antes, out float4 onde, out float4 giro) { ler(t, (int)(qual + 0.5), antes, onde, giro); if (onde.w < 0.5) { ler(t, 256 * 28 - 1, antes, onde, giro); if (onde.w < 1.5) onde.w = 0; } }
	/** quanto o ponto P, em centímetros do pé do prédio, anda */
	float3 empurra(Texture2D t, float qual, int antes, float3 P) { float4 o, g; peca(t, qual, antes, o, g); return o.w > 1.5 ? float3(0, 0, -5000) - P : gira(g, P) + o.xyz * 100 - P; }
};
FQuebra Qb;
