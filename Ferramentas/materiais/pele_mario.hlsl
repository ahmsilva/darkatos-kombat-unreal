// pele e uniforme do Mario: igual à textura. Os olhos são uma peça à parte (olho_real.hlsl). Chama: a luz do próprio fogo na beira da roupa e da pele, de baixo para cima.
// Antes é o ponto do modelo em repouso, em centímetros: X para a esquerda dele, Y para a frente, Z para cima.
float3 cor = Pele, luz = 0; Aspereza = clamp(Orm.g, 0.36, 0.95);
float rasa = 1 - saturate(abs(dot(normalize(Face), normalize(Olhar)))), lingua = 0.55 + 0.45 * sin(Antes.z * 0.16 - T * 9 + 2.2 * sin(Antes.x * 0.13 + T * 3.1));
luz += float3(1.0, 0.23, 0.035) * pow(rasa, 2.6) * lingua * (0.35 + 0.65 * K.sv(150.0, 10.0, Antes.z)) * Chama * 1.1 * Orm.r;
Brilho = luz; return cor;
