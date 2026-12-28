// poças da tempestade: até onde a água sobe, em cm. O mesmo cálculo serve à cor do chão (chao.hlsl) e ao relevo dele (chao_alto.hlsl), então a água enche os buracos de verdade e as pedras furam a poça
struct FDKPoca
{
	/** a, b: dois ruídos largos; onde a soma é alta o terreno segura água */
	float nivel(float a, float b, float molhado) { FDK K; return -4.5 + molhado * (2.2 + 4.0 * K.sv(0.50, 0.66, a * 0.62 + b * 0.38)); }
	/** altura do chão em cm, do mapa T_Chao_Altura: terra no vermelho, chão de grama no verde */
	float solo(float terra, float grama, float mt) { return (lerp(grama, terra, mt) - 0.502) * 8; }
};
FDKPoca Poca;
