// os olhos do Marcão do Mal (M_Olho_Lee), sem foto nenhuma: a íris inteira é conta. Fibras que esticam quando a pupila abre, a coroa em ziguezague, criptas, sulcos em arco, pintas e o anel escuro da beira, no fundo da córnea
// U0 = lugar em raios da íris; U1 = quantos cm faltam até a pálpebra de cima e a de baixo, com o olho em repouso; U2.x = 0 no direito, 1 no esquerdo. IrisA = a cor perto da pupila; IrisB = a do meio para fora
// Mira = para onde ele olha; Pupila = 1 comum; Sangue = olho injetado; FechaD e FechaE = quanto cada pálpebra desceu; Arregala = quanto a de cima subiu; Luz = a luz da frente no menu; Brasa = os portões abertos: 1 acende o olho inteiro em branco, sem íris nem pupila; acima de 1 é o clarão de quando ele acende
float3 Vt = mul(Parameters.TangentToWorld, Parameters.CameraVector), Lt = mul(Parameters.TangentToWorld, View.DirectionalLightDirection.xyz);
float vao = U1.x + U1.y, desce = U2.x > 0.5 ? FechaE : FechaD, cima = U1.x - max(vao, 0) * desce * 0.96 + 0.10 * Arregala, baixo = U1.y; // a pálpebra anda e a sombra dela vai junto
float2 d0 = U0 - Mira.xy; float raso = length(d0), passo = max(length(ddx(U0)) + length(ddy(U0)), 0.004);
// a córnea é uma lente (1,376): o raio dobra ao entrar e acha a íris 0,42 raio mais fundo. É isso que faz a íris parecer longe quando o olho é visto de lado
float2 bojo = d0 * 0.55 * (1 - K.sv(0.85, 1.15, raso)); float3 Nc = normalize(float3(bojo, 1)), dobrado = refract(-normalize(Vt), Nc, 1 / 1.376); float funda = 0.42 * sqrt(saturate(1 - raso * raso * 0.92));
float2 d = d0 + dobrado.xy / max(-dobrado.z, 0.4) * funda; float r = length(d), iris = 1 - K.sv(0.92 - passo, 1.07 + passo, raso); float2 rumo = d / max(r, 1e-3);
float lado = U2.x * 37.0, larga = K.rn(rumo * 4.5 + r * 2.2 + 90 + lado), pup = clamp(0.30 * Pupila, 0.12, 0.62), beiraP = pup + 0.014 * (K.rn(rumo * 9 + 20 + lado) - 0.5);
float q = saturate((r - beiraP) / max(1 - beiraP, 0.1)); // de 0 na pupila a 1 na beira: a pupila abre e o desenho inteiro se espreme, como o músculo faz
float coroa = 0.27 + 0.10 * (K.rn(rumo * 11 + 40 + lado) - 0.5) + 0.05 * (larga - 0.5), dentro = 1 - K.sv(coroa - 0.03, coroa + 0.05, q), nitido = 1 - K.sv(0.03, 0.14, passo);
// as fibras correm da pupila para fora, um pouco onduladas; dentro da coroa são mais finas
float2 torto = rumo + float2(-rumo.y, rumo.x) * (K.rn(rumo * 6 + q * 1.3 + 11 + lado) - 0.5) * 0.11;
float f1 = 1 - abs(K.rn(torto * 23 + q * 0.7 + 60 + lado) * 2 - 1), f2 = 1 - abs(K.rn(torto * 47 + q * 1.1 + 13 + lado) * 2 - 1), fibra = lerp(0.48, pow(f1, 1.6) * 0.62 + pow(f2, 2.2) * 0.50, nitido);
// criptas: as covas em losango por onde se vê o fundo escuro, sempre perto da coroa
float cova = K.sv(0.60, 0.78, K.rn(torto * 5.6 + float2(q * 1.9, -q * 1.3) + 77 + lado)) * K.sv(coroa - 0.02, coroa + 0.10, q) * K.sv(0.86, 0.62, q);
float arcos = K.sv(0.55, 0.95, sin(q * 40 + larga * 5) * 0.5 + 0.5) * K.sv(0.55, 0.72, q) * K.sv(0.97, 0.86, q) * nitido; // os sulcos que a pupila deixa de tanto abrir
float3 corI = lerp(IrisB.rgb, IrisA.rgb, max(dentro, 0.55 * K.sv(0.62, 0.20, q))) * (0.34 + 1.30 * fibra);
corI *= 1 + 0.60 * exp(-pow(abs(q - coroa) / 0.055, 2)) * (0.6 + 0.8 * f1); corI *= 1 - 0.62 * cova * lerp(0.6, 1, nitido); corI *= 1 - 0.26 * arcos;
corI = lerp(corI, IrisB.rgb * 0.45, K.sv(0.76, 0.86, K.rn(d * 8.5 + 5 + lado)) * 0.55 * nitido * K.sv(0.25, 0.5, q)); // pintas de pigmento
corI *= 1 - 0.90 * K.sv(0.74 + 0.06 * (larga - 0.5), 1.0, q); // o anel da beira
corI *= 0.72 + 1.7 * pow(saturate(dot(d, -Lt.xy) * 0.9 + 0.12), 1.4) * saturate(Lt.z + 0.35); // a córnea junta a luz e a joga do lado oposto
corI = lerp(float3(0.0012, 0.0010, 0.0010), corI, K.sv(beiraP - 0.012, beiraP + 0.030 + passo, r)); corI = lerp(corI, IrisB.rgb * 0.30, exp(-pow(abs(r - beiraP - 0.012) / 0.016, 2)) * 0.6 * nitido); // o debrum da pupila
// o branco: acinzentado junto da íris, rosado nos cantos, com vasos que vêm dos cantos e se dividem
float longe = abs(U0.x) / 2.6; float3 branco = lerp(float3(0.50, 0.478, 0.460), float3(0.42, 0.315, 0.28), K.sv(0.55, 1.10, longe)); float2 v0 = float2(U0.x * 1.9, U0.y * 4.2) + (K.rn(U0 * 2.6 + lado) - 0.5) * 0.9;
float veia = pow(saturate(1 - abs(K.rn(v0 + 40 + lado) * 2 - 1)), 14) + 0.55 * pow(saturate(1 - abs(K.rn(v0 * 2.3 + 12 + lado) * 2 - 1)), 12); veia *= (0.34 + 0.85 * Sangue) * K.sv(0.42, 0.95, longe + 0.5 * Sangue) * lerp(0.4, 1, nitido);
branco *= lerp(1, float3(1, 0.42, 0.35), saturate(veia)) * lerp(1, float3(1, 0.78, 0.74), Sangue); branco *= 1 - 0.26 * longe * longe - 0.20 * K.sv(0.10, 0.85, abs(U0.y));
branco = lerp(branco, branco * float3(0.62, 0.58, 0.60), exp(-pow(abs(raso - 1.06) / 0.10, 2)) * 0.55); // a íris não acaba num risco: o branco escurece em volta dela
float canto = U2.x > 0.5 ? -U0.x : U0.x, carne = K.sv(2.02, 2.42, canto + 0.12 * (K.rn(U0 * 7 + lado) - 0.5)); branco = lerp(branco, float3(0.34, 0.12, 0.10) * (0.8 + 0.4 * K.rn(U0 * 9 + 5)), carne);
// a pálpebra e os cílios fazem sombra no globo; é ela que põe o olho dentro da cabeça
float sombra = lerp(0.34, 1, K.sv(-0.03, 0.22, cima)) * lerp(0.74, 1, K.sv(-0.02, 0.10, baixo)) * lerp(0.66, 1, K.sv(2.9, 2.1, abs(U0.x))); float3 cor = lerp(branco, corI, iris) * lerp(float3(sombra, sombra, sombra), float3(pow(sombra, 0.80), pow(sombra, 1.05), pow(sombra, 1.12)), 1 - iris);
float agua = exp(-pow(abs(baixo - 0.026) / 0.020, 2)); // a lágrima parada na pálpebra de baixo
// de longe o olho inteiro cabe em poucos pontos da tela. O clarão guarda sempre a mesma quantidade de luz: quanto mais ele se espalha, mais fraco fica. Sem isso ele cobria o olho com a força do sol, e o olho ficava branco
float perto = 0.10 / (0.10 + passo); perto *= perto; float distante = saturate(passo * 1.5 - 0.08);
Aspereza = lerp(lerp(0.22, 0.30, carne), 0.11, iris); Aspereza = lerp(Aspereza, 0.12, agua); Aspereza = lerp(Aspereza, 0.46, distante); Oclusao = lerp(0.45, 1, sombra); // o branco já escureceu na cor: aqui só um pouco, senão some em cena escura
Relevo = normalize(float3(bojo * 0.65 + (K.rn(U0 * 5 + 3) - 0.5) * 0.035 * (1 - iris) + float2(0, 0.55 * agua), 1)); Relevo = normalize(lerp(Relevo, float3(0, 0, 1), distante)); cor *= lerp(1, 0.66, distante); // os cílios, que de longe somem, continuam fazendo sombra
// o clarão do céu na córnea, com a força da luz da cena: escorrega quando a cabeça ou a câmera viram e some embaixo da pálpebra
float2 j = d0 - float2(-0.27, 0.33) - Vt.xy * 0.30, caixa = abs(j) - float2(0.050, 0.034); float janela = 1 - K.sv(0.03, 0.12 + passo, length(max(caixa, 0))); float2 j2 = d0 - float2(0.34, -0.36) - Vt.xy * 0.30; float rebate = exp(-dot(j2, j2) * 34) * 0.10;
float molha = K.sv(0.02, 0.15, cima) * (1 - K.sv(1.0, 1.35, raso)); Brilho = ((janela * 0.95 + rebate) * molha + agua * 0.10 * K.sv(2.3, 1.4, abs(U0.x)) * K.sv(0.0, 0.08, cima)) * perto * (View.DirectionalLightColor.rgb * float3(0.86, 0.94, 1.0) * 0.26 * sombra + Luz * 1.5) + Luz * cor * 1.1;
float aceso = saturate(Brasa); // só a sombra da pálpebra sobra, para ele não virar um adesivo
if (aceso > 0.001)
{
	float vivo = 0.94 + 0.06 * K.rn(float2(U0.x * 1.4 + 3, U0.y * 2.0 + 9)), beirada = lerp(0.50, 1, sombra);
	cor = lerp(cor, float3(0.82, 0.80, 0.78) * beirada, aceso); Aspereza = lerp(Aspereza, 0.16, aceso); Relevo = normalize(lerp(Relevo, float3(0, 0, 1), aceso));
	Brilho = lerp(Brilho, float3(1.0, 0.955, 0.90) * (1.15 + 1.6 * max(Brasa - 1, 0) + 0.4 * Luz) * vivo * beirada, aceso);
}
return cor;
