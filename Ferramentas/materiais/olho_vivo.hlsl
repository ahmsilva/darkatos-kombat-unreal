// o globo do olho, que é uma peça à parte (Ferramentas/animar/corpo/dedos/13_rosto.py). U0 = lugar em raios da íris, a partir do centro dela; U1 = quantos cm faltam até a pálpebra de cima e a de baixo
// Claro = quanto o castanho clareia: o Raff usa mais, para não virar preto atrás dos óculos
// Mira = para onde ele olha, em raios da íris; Pupila = 1 é a comum; Sangue = olho injetado; Calor = o mesmo da pele (calor_olhos.hlsl)
float3 Vt = mul(Parameters.TangentToWorld, Parameters.CameraVector); float2 d0 = U0 - Mira.xy; float raso = length(d0);
float2 fundo = Vt.xy / max(Vt.z, 0.35) * 0.20 * (1 - K.sv(0.7, 1.1, raso)); float2 d = d0 - fundo; float r = length(d), passo = length(ddx(U0)) + length(ddy(U0)); // a íris fica atrás da córnea
float iris = 1 - K.sv(0.93 - passo, 1.06 + passo, raso); float2 rumo = d / max(r, 1e-3);
float fibra = K.rn(rumo * 11 + r * 1.5 + 20) * 0.6 + K.rn(rumo * 27 + r * 2.0 + 60) * 0.4;
float3 cor = float3(0.030, 0.0145, 0.0078) * Claro * (0.45 + 1.25 * fibra) * (1 + 0.8 * exp(-pow(abs(r - 0.48) / 0.14, 2)));
float pup = 0.33 * Pupila; cor = lerp(0.003, cor * (1 - 0.85 * K.sv(0.76, 1, r)), K.sv(pup, pup + 0.07 + passo, r));
float longe = abs(U0.x) / 2.6; float3 branco = float3(0.40, 0.355, 0.335) * lerp(1, float3(0.80, 0.62, 0.58), K.sv(0.5, 1.05, longe));
float veia = pow(saturate(1 - abs(K.rn(float2(U0.x * 2.9, U0.y * 5.2) + 40) * 2 - 1)), 8) * (0.35 + 0.65 * Sangue) * K.sv(0.45, 1.0, longe + 0.5 * Sangue);
branco *= lerp(1, float3(1, 0.42, 0.36), saturate(veia)) * lerp(1, float3(1, 0.82, 0.79), Sangue);
float sombra = lerp(0.24, 1, K.sv(-0.02, 0.34, U1.x)) * lerp(0.62, 1, K.sv(-0.02, 0.14, U1.y)) * lerp(0.55, 1, K.sv(2.75, 2.1, abs(U0.x))); // a pálpebra e os cantos escurecem o globo
cor = lerp(branco, cor, iris) * sombra; Aspereza = lerp(0.16, 0.045, iris); Oclusao = sombra;
Relevo = normalize(float3(d0 * 0.34 * (1 - K.sv(0.85, 1.25, raso)), 1)); // a córnea é mais saltada que o resto
float tudo = 0;
Brilho = 0;
if (Calor > 0.001) // ramo uniforme: fora da visão de calor, pula toda a conta de brasa/rubi
{
	float pulsa = 1 + 0.10 * sin(T * 31) + 0.06 * sin(T * 53 + 1.3), solta = K.sv(1.03, 1.17, Calor);
	// primeiro a íris vira brasa, de dentro para fora; depois os vasos do branco incendeiam; no fim o globo inteiro fica incandescente, mais claro no meio
	float naIris = K.sv(0.02, 0.45, Calor) * iris * (0.35 + 1.1 * fibra) * K.sv(1.15, 0.25, r - 0.5 * Calor), noVaso = K.sv(0.25, 0.75, Calor) * saturate(veia * 2.2) * (1 - iris), meio = exp(-raso * raso * 0.55);
	tudo = K.sv(0.50, 1.0, Calor);
	Brilho = (float3(3.4, 0.62, 0.07) * naIris + float3(2.2, 0.20, 0.03) * noVaso + float3(0.55, 0.035, 0.01) * K.sv(0.15, 0.6, Calor) * (1 - iris) * sombra) * (1 - 0.7 * tudo);
	Brilho += lerp(float3(4.2, 0.85, 0.16), lerp(float3(6.5, 1.9, 0.6), float3(14, 7.2, 4.4), meio), max(solta, 0.55 * meio)) * tudo * lerp(0.45, 1, meio); Brilho *= pulsa;
	// preparando o raio o olho é um rubi aceso: vermelho fundo, com as fibras da íris e a pupila ainda à vista; apagado, ele é castanho
	float3 rubi = float3(0.72, 0.001, 0.014) * min(Brilho.r * 0.30, 1.25) * lerp(1, (0.62 + 0.62 * fibra) * lerp(0.22, 1, K.sv(pup * 0.8, pup + 0.16, r)), iris);
	float miolo = exp(-raso * raso * 1.1); // no disparo o rubi estoura no meio do olho, de onde o raio sai, e continua vermelho em volta
	Brilho = lerp(rubi, float3(2.6, 0.012, 0.055) + float3(7, 2.6, 2.7) * miolo * miolo, solta) * lerp(1, pulsa, solta);
}
// Luz: um fio de luz da frente, só no menu, onde metade do rosto fica na sombra e o olho sumia
if (Luz > 0.001) Brilho += Luz * (cor * 1.1 + 1.4 * exp(-dot(d0 - float2(-0.34, 0.40), d0 - float2(-0.34, 0.40)) * 60)) * (1 - tudo);
return cor;
