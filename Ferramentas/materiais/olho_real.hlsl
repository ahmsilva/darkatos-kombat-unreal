// o globo do olho do Roveda (peça M_Olho de roveda/13_rosto.py); o Mario passou para olho_humano.hlsl e o Raff usa iris.hlsl: íris funda atrás da córnea, branco que não é branco, carne no canto, linha d'água e o reflexo do céu
// U0 = lugar em raios da íris; U1 = quantos cm faltam até a pálpebra de cima e a de baixo; U2.x = 0 no olho direito, 1 no esquerdo. IrisA = a cor perto da pupila; IrisB = a da beira
// Mira = para onde ele olha; Pupila = 1 comum; Sangue = olho injetado; Olhos = a íris em brasa (só o Mario: 1 lutando em chamas, 2 na ultimate); Luz = a luz da frente no menu
float3 Vt = mul(Parameters.TangentToWorld, Parameters.CameraVector), Lt = mul(Parameters.TangentToWorld, View.DirectionalLightDirection.xyz);
float2 d0 = U0 - Mira.xy; float raso = length(d0), passo = max(length(ddx(U0)) + length(ddy(U0)), 0.006);
float2 fundo = Vt.xy / max(Vt.z, 0.35) * 0.27 * sqrt(saturate(1 - raso * raso)); float2 d = d0 - fundo; float r = length(d); // a córnea é uma lente: a íris anda por trás dela quando a câmera anda
float iris = 1 - K.sv(0.90 - passo, 1.08 + passo, raso); float2 rumo = d / max(r, 1e-3);
// a íris: fibras que saem da pupila, a coroa clara em volta dela, covas escuras e a beira escura
float fina = K.rn(rumo * 34 + r * 2.4 + 60), media = K.rn(rumo * 13 + r * 1.3 + 20), larga = K.rn(rumo * 4.5 + r * 2.6 + 90), detalhe = 1 - K.sv(0.03, 0.12, passo);
float fibra = lerp(0.5, media * 0.55 + pow(fina, 1.5) * 0.6, detalhe), coroa = 0.50 + 0.10 * (larga - 0.5);
float3 corI = lerp(IrisA.rgb, IrisB.rgb, K.sv(coroa - 0.12, 0.92, r)) * (0.42 + 1.15 * fibra);
corI *= 1 + 0.55 * exp(-pow(abs(r - coroa) / 0.07, 2)); corI *= 1 - 0.45 * detalhe * K.sv(0.62, 0.85, larga) * K.sv(coroa, coroa + 0.15, r);
corI *= 1 - 0.88 * K.sv(0.72, 1.02, r);
corI *= 0.75 + 1.5 * saturate(dot(d, -Lt.xy)) * saturate(Lt.z + 0.35); // a luz entra pela córnea e acende o lado oposto
float pup = 0.31 * Pupila + 0.012 * (media - 0.5); corI = lerp(0.0015, corI, K.sv(pup - 0.01, pup + 0.055 + passo, r));
// o branco: mais cinza perto da íris, rosado nos cantos, com vasos finos que vêm do canto
float longe = abs(U0.x) / 2.6; float3 branco = lerp(float3(0.385, 0.365, 0.355), float3(0.36, 0.255, 0.225), K.sv(0.45, 1.05, longe));
float veia = pow(saturate(1 - abs(K.rn(float2(U0.x * 2.6, U0.y * 5.0) + 40) * 2 - 1)), 9) + 0.6 * pow(saturate(1 - abs(K.rn(float2(U0.x * 6.0, U0.y * 9.0) + 12) * 2 - 1)), 9); veia *= (0.40 + 0.75 * Sangue) * K.sv(0.42, 0.95, longe + 0.5 * Sangue);
branco *= lerp(1, float3(1, 0.45, 0.38), saturate(veia)) * lerp(1, float3(1, 0.80, 0.76), Sangue);
branco *= 1 - 0.30 * longe * longe - 0.22 * K.sv(0.10, 0.75, abs(U0.y)); // o globo é redondo: escurece para as beiras
float dentro = U2.x > 0.5 ? -U0.x : U0.x, carne = K.sv(2.02, 2.36, dentro + 0.10 * (K.rn(U0 * 7) - 0.5)); branco = lerp(branco, float3(0.33, 0.115, 0.095) * (0.8 + 0.4 * K.rn(U0 * 9 + 5)), carne); // a carne do canto de dentro
// a pálpebra de cima e os cílios fazem sombra no globo; é isso que o põe dentro da cabeça
float sombra = lerp(0.14, 1, K.sv(-0.03, 0.30, U1.x)) * lerp(0.60, 1, K.sv(-0.02, 0.13, U1.y)) * lerp(0.50, 1, K.sv(2.80, 2.05, abs(U0.x)));
float3 cor = lerp(branco, corI, iris) * sombra;
float agua = exp(-pow((U1.y - 0.030) / 0.022, 2)); // a lágrima parada na pálpebra de baixo
// de longe o olho inteiro cabe em poucos pontos da tela. O clarão guarda sempre a mesma quantidade de luz: quanto mais ele se espalha, mais fraco fica. Sem isso ele cobria o olho com a força do sol, e o olho ficava branco
float perto = 0.10 / (0.10 + passo); perto *= perto; float distante = saturate(passo * 1.5 - 0.08);
Aspereza = lerp(lerp(0.22, 0.30, carne), 0.11, iris); Aspereza = lerp(Aspereza, 0.12, agua); Aspereza = lerp(Aspereza, 0.46, distante); Oclusao = sombra; // lisa demais, a córnea devolvia o sol inteiro num ponto só
Relevo = normalize(float3(d0 * 0.36 * (1 - K.sv(0.82, 1.22, raso)) + (K.rn(U0 * 5 + 3) - 0.5) * 0.035 * (1 - iris) + float2(0, 0.55 * agua), 1)); Relevo = normalize(lerp(Relevo, float3(0, 0, 1), distante)); cor *= lerp(1, 0.66, distante); // os cílios, que de longe somem, continuam fazendo sombra
// o reflexo que dá vida: o clarão do céu na córnea, com a força da luz da cena. Ele escorrega quando a cabeça ou a câmera viram e some embaixo da pálpebra
float2 j = d0 - float2(-0.27, 0.33) - Vt.xy * 0.30, caixa = abs(j) - float2(0.045, 0.030); float janela = 1 - K.sv(0.035, 0.135 + passo, length(max(caixa, 0)));
float2 j2 = d0 - float2(0.34, -0.36) - Vt.xy * 0.30; float rebate = exp(-dot(j2, j2) * 34) * 0.10; // a luz que volta do chão
float molha = K.sv(0.02, 0.16, U1.x) * (1 - K.sv(1.0, 1.35, raso)); float3 cena = View.DirectionalLightColor.rgb * 0.26 * sombra;
Brilho = ((janela * 0.95 + rebate) * molha + agua * 0.10 * K.sv(2.3, 1.4, abs(U0.x))) * perto * (cena * float3(0.86, 0.94, 1.0) + Luz * 1.5);
Brilho += Luz * cor * 1.1; // no menu metade do rosto fica na sombra
#ifdef OLHO_FRIO
const float3 acende = float3(0.16, 1.0, 0.34); // o Roveda: verde, e não fogo
#else
const float3 acende = float3(1.0, 0.27, 0.035);
#endif
if (Olhos > 0.001) Brilho += acende * (0.18 + 0.95 * fibra) * iris * K.sv(pup, pup + 0.10, r) * (1 - 0.75 * K.sv(0.70, 1.0, r)) * Olhos * (1 + 0.14 * sin(T * 11) + 0.08 * sin(T * 27)) * 0.75 * lerp(0.4, 1, sombra);
return cor;
