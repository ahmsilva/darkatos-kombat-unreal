// pele e uniforme do Mario: igual à textura. Olhos: a íris acende em brasa (0 = apagada, 1 = lutando em chamas, 2 = a ultimate). Chama: a luz do próprio fogo na beira da roupa e da pele, de baixo para cima.
// Antes é o ponto do modelo em repouso, em centímetros: X para a esquerda dele, Y para a frente, Z para cima. O centro das íris foi medido em SK_Mario.glb; se o modelo mudar, meça de novo.
float3 cor = Pele, luz = 0; Aspereza = clamp(Orm.g, 0.36, 0.95);
float olha = min(length(Antes.xz - float2(-3.99, 163.89)), length(Antes.xz - float2(2.73, 163.89)));
float iris = (1 - smoothstep(0.54, 0.66, olha)) * step(8.0, Antes.y), pupila = 1 - smoothstep(0.17, 0.23, olha), vivo = 1 + 0.14 * sin(T * 11) + 0.08 * sin(T * 27);
luz += float3(1.0, 0.24, 0.03) * (cor.r * 1.6 + 0.10) * iris * (1 - pupila) * Olhos * vivo * 1.5;
Aspereza = lerp(Aspereza, 0.12, iris);
float rasa = 1 - saturate(abs(dot(normalize(Face), normalize(Olhar)))), lingua = 0.55 + 0.45 * sin(Antes.z * 0.16 - T * 9 + 2.2 * sin(Antes.x * 0.13 + T * 3.1));
luz += float3(1.0, 0.23, 0.035) * pow(rasa, 2.6) * lingua * (0.35 + 0.65 * K.sv(150.0, 10.0, Antes.z)) * Chama * 1.1 * Orm.r;
Brilho = luz; return cor;
