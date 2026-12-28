// névoa baixa sobre a ilha, em bancos que andam com o vento. Preenche a névoa volumétrica: Extincao = quanto de luz ela barra por metro, Brilho = luz própria por metro
#define RF(x) tR.SampleLevel(tRSampler, x, 2).r
float3 p = WSDemote(Lugar) * 0.01; float2 q = p.xy; float alto = max(p.z, 0);
float n = RF(q * 0.017 + T * float2(0.006, 0.0035)) * 0.6 + RF(q.yx * 0.043 + alto * float2(0.02, 0.013) - T * float2(0.008, 0.011)) * 0.4;
float banco = K.sv(0.36, 0.64, n), borda = 1 - K.sv(95, 132, length(q));
float d = 0.0035 * (0.35 + 1.3 * banco) * exp(-alto / 4) * borda * (1 + 1.2 * Fogo);
// e a poeira fina que fica no ar da ilha inteira, mais alta: é ela que mostra os feixes de sol entre as pedras e os coqueiros
float fino = RF(q * 0.041 + alto * float2(0.031, 0.022) + T * float2(0.0045, -0.003)) * 0.6 + RF(float2(q.x - q.y, alto * 1.9) * 0.063 - T * 0.005) * 0.4;
d += 0.0017 * (0.30 + 1.5 * K.sv(0.32, 0.70, fino)) * exp(-alto / 13) * borda;
float cinza = 0;
if (Fim > 0.5) // o planeta destruído: a fumaça ganha volume. Bancos que se arrastam em volta de quem luta, sem tampar o meio, e colunas grossas que sobem do chão, acesas no pé
{
	float longeM = K.sv(12, 46, length(q)), pe = 0; d = 0.012 * (0.10 + 1.6 * banco * banco) * exp(-alto / 5.5) * lerp(0.30, 1, longeM);
	for (int i = 0; i < 7; i++)
	{
		float k = i, an = k * 0.8976 + 0.4 * sin(k * 5.3), R = 46 + 30 * frac(k * 0.618); float2 eixo = float2(cos(an), sin(an)) * R + float2(0.24, 0.13) * alto + float2(sin(alto * 0.13 + T * 0.35 + k * 2), cos(alto * 0.11 - T * 0.30 + k)) * alto * 0.06; float e = length(q - eixo) / (3.5 + alto * 0.22);
		[branch] if (e < 1) { float m = 1 - e * e, x = saturate(m * 1.5 + (RF(q * 0.035 + float2(k * 0.17, T * 0.030 - alto * 0.026)) - 0.5) * 2.2 - 0.25) * m * (1 - K.sv(42, 70, alto)); cinza += x; pe += x * exp(-alto / 8); }
	}
	d = (d + 0.050 * cinza) * borda; Extincao = d;
	Brilho = (float3(1, 0.24, 0.05) * pe * 0.085 + float3(1, 0.18, 0.03) * 0.0042 * exp(-alto / 2.4) * (0.35 + banco) * lerp(0.45, 1, longeM)) * borda;
	return lerp(float3(0.46, 0.35, 0.31), float3(0.24, 0.20, 0.20), saturate(cinza * 1.5));
}
Extincao = d;
float3 longe = p - OndeFogo; // metros
Brilho = CorFogo * Fogo * 0.045 * exp(-dot(longe, longe) / 256) * (0.45 + 0.9 * banco);
#undef RF
return lerp(lerp(float3(0.86, 0.90, 0.95), float3(0.42, 0.34, 0.72), Tempestade), CorFogo * 0.88 + 0.07, Fogo * 0.8);
