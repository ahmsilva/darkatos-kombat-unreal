// as formas das telas: a cor vem em cada ponto, já como se vê na tela, para o degradê sair igual ao do navegador
Alfa=saturate(U1.y); float3 c=saturate(float3(U0.xy,U1.x)); return c<=.04045?c/12.92:pow((c+.055)/1.055,2.4);
