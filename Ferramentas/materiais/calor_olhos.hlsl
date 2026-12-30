// pele do Dedos: igual à textura, e quando Calor sobe o rosto acende em volta dos olhos (visão de calor). U1 é o rosto visto de frente e U2.x diz o que é rosto; vêm de Ferramentas/animar/corpo/9_junta.py.
// tO, feito por dedos/10_olhos.py: vermelho = perto dos olhos, verde = veias, azul = a abertura dos olhos
float3 cor = Pele;
Brilho = 0;
if (Calor > 0.001) // ramo uniforme: fora da visão de calor, pula 3 amostras de tO e toda a conta de veias/brilho
{
	float3 mapa = tO.Sample(tOSampler, clamp(U1, 0.004, 0.996)).rgb * U2.x;
#ifdef ROSTO_NOVO
	mapa.b = 0; // o olho é uma peça à parte (olho_vivo.hlsl), e acende lá
#endif
	float perto = mapa.r, longe = 1 - perto, vai = Calor * 1.25, chega = K.sv(0, 0.35, vai - longe); // o calor sai das pálpebras e avança pelo rosto
	float pulsa = 1 + 0.10 * sin(T * 31) + 0.06 * sin(T * 53 + 1.3), onda = 0.86 + 0.14 * sin(longe * 20 - T * 11);
	float halo = pow(perto, 2.4) * chega * onda * pulsa * Calor;
	// as veias são vivas: presas nas pálpebras, serpenteiam mais quanto mais longe; o calor corre por dentro delas, do olho para fora, e engrossa onde passa; as pontas avançam e recuam
	float2 anda = float2(sin(U1.y * 47 + T * 4.1) + 0.6 * sin(U1.y * 91 - T * 6.7), sin(U1.x * 53 - T * 3.7) + 0.6 * sin(U1.x * 83 + T * 5.9)) * 0.0028 * saturate(longe * 2);
	float corre = pow(0.5 + 0.5 * sin(longe * 17 - T * 8 + 2.2 * sin(U1.x * 9) + 1.7 * sin(U1.y * 11)), 3);
	float veia = saturate(tO.Sample(tOSampler, clamp(U1 + anda, 0.004, 0.996)).g * U2.x * (0.95 + 0.9 * corre)) * K.sv(0, 0.12, vai - longe - 0.05 + 0.07 * sin(T * 3.1 + U1.x * 14)) * saturate(Calor * 2);
	float solta = K.sv(1.03, 1.17, Calor); // até o disparo o clarão é contido, para o calor e as veias aparecerem; passa de 1 só quando o raio sai
#ifdef ROSTO_NOVO
	// o calor de verdade: a luz nasce atrás dos olhos e atravessa a pele. A pálpebra, que é fina, acende primeiro; os vasos aparecem escuros contra essa luz e só depois queimam; mais longe sobra a pele corada
	struct FDKBrasa { float3 Cor(float t) { t = max(t, 0); return float3(1.55 * t * t, 0.62 * t * t * t * t, 0.30 * pow(t, 7)); } } Brasa; // esquenta como ferro: vermelho escuro, laranja, amarelo; ao esfriar faz o caminho de volta
	float veiaLarga = tO.SampleBias(tOSampler, clamp(U1 + anda, 0.004, 0.996), 3.5).g * U2.x * saturate(Calor * 2) * chega, quente = Calor * pulsa;
	float palpebra = pow(perto, 6), beira = pow(perto, 20), manchada = 0.80 + 0.40 * K.rn(U1 * 34) * K.rn(U1 * 71 + 5);
	float acesa = K.sv(0.45, 1.05, Calor) * pow(perto, 1.6); // quanto o vaso já queima, em vez de só fazer sombra
	Brilho = Brasa.Cor(quente * (0.80 * palpebra + 0.34 * pow(perto, 2.6)) * chega * manchada) * 1.25 * (1 - 0.80 * veia * (1 - acesa));
	Brilho += Brasa.Cor(quente * veia * acesa * (0.50 + 0.65 * corre)) * 1.5 + float3(0.34, 0.020, 0.006) * veiaLarga * acesa * (0.35 + 0.65 * corre) * quente; // o miolo e, em volta, a pele que ele ilumina
	Brilho += Brasa.Cor(quente * 1.15 * beira) * (1.2 + 2.4 * solta);
	Brilho = Brilho.r * float3(1, 0.003, 0.017) * lerp(0.42, 0.62, solta); // o rosto inteiro queima em rubi, carregando e disparando; laranja, só o raio (ADKLutador::Raio)
	Brilho *= U2.x;
	float corada = saturate((pow(perto, 2.2) * 0.80 + 0.30 * veiaLarga) * chega * Calor); // só em volta dos olhos: na testa e nas bochechas a pele continua com a cor dela
	cor = Pele * lerp(1, float3(0.97, 0.66, 0.60), corada) * lerp(1, float3(0.52, 0.27, 0.30), 0.85 * veia);
#else
	float3 tom = 0.14 + 0.86 * Pele / max(max(Pele.r, max(Pele.g, Pele.b)), 0.25); // barba, cabelo e sobrancelha quase não acendem
	Brilho = tom * float3(1.5, 0.07, 0.02) * halo + float3(2.4, 0.38, 0.05) * (1 + solta) * pow(perto, 11) * chega * Calor * pulsa;
	Brilho = lerp(Brilho * (1 - 0.78 * veia) + tom * veia * corre * float3(1.7, 0.15, 0.03) * Calor, lerp(float3(4.5, 1.5, 0.7), float3(14, 6.5, 4.2), solta) * K.sv(0.05, 0.7, Calor) * pulsa, mapa.b);
	cor = Pele * lerp(1, float3(0.4, 0.09, 0.08), 0.9 * veia) * (1 - float3(0.25, 0.72, 0.8) * saturate(halo * 1.6));
#endif
}
float asp = Orm.g;
cor = DanoCorpo.Aplicar(cor, Antes, Dano, Queimado, Corte, 1.0, asp);
#ifdef ROSTO_NOVO
{
	float3 semFio = cor; float aspLisa = asp; cor = RostoReal.Aplicar(cor, Antes, Boca, Raiva, Dor, asp, Brilho); // com o calor a pele escurece, e a conta que procura cabelo pela cor riscava a testa com fios: onde o rosto novo vale, ela não entra
	float novo = saturate(U2.y); cor = lerp(cor, semFio, novo); asp = lerp(asp, aspLisa, novo);
}
#else
cor = RostoReal.Aplicar(cor, Antes, Boca, Raiva, Dor, asp, Brilho);
#endif
Aspereza = asp;
return cor;
