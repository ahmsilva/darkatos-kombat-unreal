// O acabamento do corpo dos lutadores, por cima da pele e da roupa de cada um: poros e fios de perto, rugosidade viva, sombra nas frestas e quanto a luz entra na pele.
// Antes dela rodam olhos.hlsl e, no lugar marcado, desgaste.hlsl (quem junta é acabamento(), em importar.py).
// Cor e Asp vêm da conta de cada lutador; Nb = o relevo do modelo; Antes = o ponto no modelo em repouso, em cm; Mede = quantos cm de corpo a imagem inteira cobre; tP e tF vêm de Ferramentas/arena/detalhe.py.
//ROSTO_COR
float rg = Cor.r / (Cor.g + 0.001), gb = Cor.g / (Cor.b + 0.001);
float pele = K.sv(0.05, 0.14, Cor.r) * K.sv(1.18, 1.38, rg) * (1 - K.sv(2.5, 3.6, rg)) * K.sv(1.08, 1.30, gb) * (1 - K.sv(2.6, 3.8, gb)); // pela cor: nem cabelo, nem pano, nem metal passam
pele = lerp(pele, K.sv(0.06, 0.20, Cor.r) * K.sv(1.6, 2.4, rg) * K.sv(171, 167, Antes.z), Rubra); // a pele em brasa do oitavo portão
pele *= 1 - molhado;
float chapa = Orm.b;
#ifdef VIVO_ROVEDA
chapa *= 1 - 0.85 * max(K.sv(1.0, -3.0, Antes.y) * K.sv(40, 46, Antes.z) * K.sv(92, 86, Antes.z), K.sv(-3.5, -5.5, Antes.x) * K.sv(-15.5, -13.0, Antes.x) * K.sv(48, 52, Antes.z) * K.sv(78, 72, Antes.z)); // na calça o mapa traz manchas de metal que são só dobras do pano
pele *= 1 - K.sv(0.30, 0.55, chapa); // a prata quente da armadura tem quase o tom da pele
float prata = K.sv(0.45, 0.70, chapa) * K.sv(0.16, 0.28, Cor.r) * (1 - K.sv(1.7, 2.1, rg)); Cor = lerp(Cor, dot(Cor, float3(0.3, 0.59, 0.11)) * float3(1.10, 1.10, 1.17), prata * 0.8); chapa = lerp(chapa, max(chapa, 0.92), prata);
float cabeca = K.sv(151, 154, Antes.z) * K.sv(11.0, 9.5, abs(Antes.x)), semMetal = 0; // as ombreiras dele passam da altura do queixo, e a cabeça já vem sem metal no mapa
#else
float cabeca = K.sv(144, 147, Antes.z), semMetal = cabeca;
#endif
float pano = (1 - pele) * (1 - cabeca) * lerp(0.45, 1, K.sv(8, 16, Antes.z)), perto = 1 - K.sv(350, 1100, Fundo); // cabelo e barba não têm fio de pano; bota tem menos
float3 p = tP.Sample(tPSampler, UV * Mede / 3.0).rgb, f = tF.Sample(tFSampler, UV * Mede / 2.4).rgb;
float largo = K.rn(Antes.xz * 0.23 + Antes.y * 0.17) * 0.6 + K.rn(Antes.xz * 0.71 - Antes.y * 0.43 + 7.7) * 0.4, fino = K.rn(Antes.xz * 2.3 + Antes.y * 1.7) - 0.5; // manchas de um palmo e de um dedo
//DESGASTE
pano *= 1 - furo; pele = peleTotal;
float2 miudo = ((p.xy * 2 - 1) * 0.62 * pele + (f.xy * 2 - 1) * 0.70 * pano) * perto * (1 - 0.6 * sg) + marca;
Relevo = normalize(float3(Nb.xy * Forte * (1 - 0.6 * furo) + miudo, max(Nb.z, 0.25)));
Relevo = normalize(lerp(Relevo, float3(nOlho, 1), molhado));
//ROSTO_RELEVO
float fresta = lerp(1, lerp(1, p.b, pele * 0.34) * lerp(1, f.b, pano * 0.42), perto);
Oclusao = saturate(Orm.r * lerp(1, fresta, 0.8)) * lerp(1, sombraOlho, molhado);
Metal = saturate(chapa * Metalico) * (1 - pele) * (1 - semMetal) * (1 - furo) * (1 - sg);
Aspereza = saturate(Asp + pele * ((0.5 - p.b) * 0.16 * perto + (largo - 0.5) * 0.14) + pano * ((0.5 - f.b) * 0.16 * perto + (largo - 0.5) * 0.12 + fino * 0.05));
Aspereza = lerp(Aspereza, min(Aspereza, 0.42), Metal);
Aspereza = lerp(Aspereza, 0.90, terra); Aspereza = lerp(Aspereza, 0.62, furo * (1 - pele));
Aspereza = max(Aspereza - 0.15 * min(suor, 1) * (0.7 + 0.6 * largo) - 0.22 * max(suor - 1, 0), 0.16); Aspereza = lerp(lerp(Aspereza, asperezaSangue, sg), 0.07, molhado);
//ROSTO_FIM
Passa = max(pele * 0.9 * (1 - 0.5 * sg), molhado * 0.2); // a pele espalha a luz por dentro (SSP_Pele); o resto, não
float3 sangue = lerp(float3(0.965, 1.025, 1.03), float3(1.045, 0.965, 0.955), largo); // a cor da pele varia com o sangue embaixo dela
return Cor * lerp(1, sangue, pele) * lerp(1, fresta, 0.45) * (1 + pano * (largo - 0.5) * 0.10);
