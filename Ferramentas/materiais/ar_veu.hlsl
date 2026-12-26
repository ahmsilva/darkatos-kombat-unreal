// um véu de luz quase invisível, que dá corpo ao ar mesmo contra o céu liso
float z = (0.35 + 0.65 * m * (0.5 + 0.5 * o)) * veu * saturate((FundoCena - Fundo) / 40);
Alfa = z * 0.02; return Vc * Vc * z * 0.03;
