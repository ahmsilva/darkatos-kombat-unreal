// Contas das cenas finais, traduzidas de src/terra.js e src/astros.js. Os lugares são os do original: x para o lado, y para cima, z para a câmera.
struct FEspaco
{
	float h3(float3 p) { return frac(sin(dot(p, float3(41.3, 289.1, 97.7))) * 43758.5); }
	float n3(float3 p) { float3 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); float2 e = float2(0, 1); return lerp(lerp(lerp(h3(i), h3(i + e.yxx), f.x), lerp(h3(i + e.xyx), h3(i + e.yyx), f.x), f.y), lerp(lerp(h3(i + e.xxy), h3(i + e.yxy), f.x), lerp(h3(i + e.xyy), h3(i + e.yyy), f.x), f.y), f.z); }
	float fb(float3 p) { return n3(p) * 0.55 + n3(p * 2.1) * 0.3 + n3(p * 4.3) * 0.15; }
	/** cor da tela para cor de luz */
	float3 tela(float3 c) { c = max(c, 0); return lerp(pow(c * 0.9478672986 + 0.0521327014, 2.4), c * 0.0773993808, step(c, 0.04045)); }
	float3 gira(float3 v, float3 k, float a) { return v * cos(a) + cross(k, v) * sin(a) + k * dot(k, v) * (1 - cos(a)); }
	float2 mapa(float3 q) { return float2(atan2(q.x, q.z) / 6.28318 + 0.5, 0.5 - asin(clamp(q.y, -1, 1)) / 3.14159); }
	float2 rumo(float2 q) { return normalize(q + 1e-4); }
};
FEspaco E;
