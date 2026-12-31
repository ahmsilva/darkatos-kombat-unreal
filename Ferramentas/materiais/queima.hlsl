// A transformação do Dedos: o sol desbota a roupa preta, a chamusca e a consome, do peito para as pontas, e a roupa do Soberano aparece por baixo. Os dois corpos ficam no mesmo lugar e dividem esta conta:
// onde o preto já queimou (NOVA 0), o colorido aparece (NOVA 1). Vem depois do acabamento. Sol: de 0 a 1; Antes: o ponto no modelo em repouso, em cm; Passa: quanto é pele. Quem mexe no Sol é ADKLutador::QueimarTraje
float3 r = Antes * 0.01; r.y -= NOVA * 0.03 * K.sv(0.5, 0.95, r.z); // o tronco do Soberano fica 3 cm à frente do outro
float punho = dot(float3(abs(r.x), r.y, r.z) - float3(0.434, 0.07, 0.97), float3(0.481, 0.384, -0.793)) * step(0.26, abs(r.x)) * step(0.7, r.z); // quanto passou do pulso, em metros
float grosso = saturate((E.fb(r * 9 + 5) - 0.25) * 2), fino = E.fb(r * 34 + 2);
float hora = saturate(length((r - float3(0, 0.10, 1.28)) * float3(1, 0.8, 1)) / 1.35 * 0.60 + (grosso * 0.75 + fino * 0.25) * 0.27 + saturate(0.5 - r.y * 3.5) * 0.13); // começa no peito, que é onde o sol bate; as costas, por último
float falta = hora + 0.34 - Sol * 1.54; float3 c = Cor; Luz = Brilho; Aspero = Asp;
#if NOVA
	float quente = K.sv(-0.24, 0, falta); quente *= quente; // recém-descoberto, o pano ainda está quente
	Mascara = step(falta, 0.04) * step(punho, 0.055) * step(r.z, 1.53);
	c *= 1 + 0.5 * quente; Luz += E.calor(0.14 + 0.40 * quente) * quente * 0.40;
#else
	float pele = max(step(1.52, r.z), max(step(1.36, r.z) * step(0.35, Passa), step(0.055, punho))); pele = max(pele, step(0.001, punho) * step(0.35, Passa)); // cabeça, pescoço e mãos não queimam
	float pano = 1 - pele, desbota = K.sv(0.34, 0.09, falta) * pano, chamusca = K.sv(0.085, 0.02, falta) * pano, brasa = K.sv(0.045, 0, falta) * pano;
	float cinza = dot(c, float3(0.3, 0.59, 0.11)); c = lerp(c, (cinza * 2.6 + 0.09) * (0.7 + 0.6 * fino) * float3(1, 0.87, 0.68), desbota * 0.85) * (1 - 0.88 * chamusca);
	Mascara = max(pele, step(0, falta)); Aspero = lerp(Asp, 0.95, desbota); Luz += E.calor(0.30 + 0.42 * brasa) * brasa * 0.65;
#endif
return c;
