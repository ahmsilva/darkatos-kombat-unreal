// pele do Dedos: igual à textura, e quando Calor sobe o rosto acende em volta dos olhos (visão de calor). U1 é o rosto visto de frente e U2.x diz o que é rosto; vêm de Ferramentas/animar/corpo/9_junta.py.
// tO, feito por dedos/10_olhos.py: vermelho = perto dos olhos, verde = veias, azul = a abertura dos olhos
float3 mapa = tO.Sample(tOSampler, clamp(U1, 0.004, 0.996)).rgb * U2.x;
float perto = mapa.r, longe = 1 - perto, vai = Calor * 1.25, chega = K.sv(0, 0.35, vai - longe); // o calor sai das pálpebras e avança pelo rosto
float pulsa = 1 + 0.10 * sin(T * 31) + 0.06 * sin(T * 53 + 1.3), onda = 0.86 + 0.14 * sin(longe * 20 - T * 11);
float halo = pow(perto, 2.4) * chega * onda * pulsa * Calor;
// as veias são vivas: presas nas pálpebras, serpenteiam mais quanto mais longe; o calor corre por dentro delas, do olho para fora, e engrossa onde passa; as pontas avançam e recuam
float2 anda = float2(sin(U1.y * 47 + T * 4.1) + 0.6 * sin(U1.y * 91 - T * 6.7), sin(U1.x * 53 - T * 3.7) + 0.6 * sin(U1.x * 83 + T * 5.9)) * 0.0028 * saturate(longe * 2);
float corre = pow(0.5 + 0.5 * sin(longe * 17 - T * 8 + 2.2 * sin(U1.x * 9) + 1.7 * sin(U1.y * 11)), 3);
float veia = saturate(tO.Sample(tOSampler, clamp(U1 + anda, 0.004, 0.996)).g * U2.x * (0.95 + 0.9 * corre)) * K.sv(0, 0.12, vai - longe - 0.05 + 0.07 * sin(T * 3.1 + U1.x * 14)) * saturate(Calor * 2);
float solta = K.sv(1.03, 1.17, Calor); // até o disparo o clarão é contido, para o calor e as veias aparecerem; passa de 1 só quando o raio sai
float3 tom = 0.14 + 0.86 * Pele / max(max(Pele.r, max(Pele.g, Pele.b)), 0.25); // barba, cabelo e sobrancelha quase não acendem
Brilho = tom * float3(1.5, 0.07, 0.02) * halo + float3(2.4, 0.38, 0.05) * (1 + solta) * pow(perto, 11) * chega * Calor * pulsa;
Brilho = lerp(Brilho * (1 - 0.78 * veia) + tom * veia * corre * float3(1.7, 0.15, 0.03) * Calor, lerp(float3(4.5, 1.5, 0.7), float3(14, 6.5, 4.2), solta) * K.sv(0.05, 0.7, Calor) * pulsa, mapa.b);
float3 cor = Pele * lerp(1, float3(0.4, 0.09, 0.08), 0.9 * veia) * (1 - float3(0.25, 0.72, 0.8) * saturate(halo * 1.6));
float asp = Orm.g;
cor = DanoCorpo.Aplicar(cor, Antes, Dano, Queimado, Corte, 1.0, asp);
cor = RostoReal.Aplicar(cor, Antes, Boca, Raiva, Dor, asp, Brilho);
Aspereza = asp;
return cor;
