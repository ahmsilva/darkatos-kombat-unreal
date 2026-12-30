// o guarda-corpo das esquinas da Praça Sete (SM_Praca_Grade): aço pintado, gasto na beirada. U0, U1.x = a cor
float3 p = WSDemote(Lugar).xzy * 0.01; float gasto = K.rn(p.xz * 3 + p.y * 5) * 0.6 + K.rn(p.xz * 17 + p.y * 11) * 0.4;
Mascara = Fica; Aspereza = 0.45 + 0.3 * gasto; Normal = normalize(Face); Brilho = 0;
return saturate(float3(U0, U1.x) * (0.75 + 0.5 * gasto));
