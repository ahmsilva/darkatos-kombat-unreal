// Os carros do trânsito em volta da Praça Sete (Ferramentas/arena/transito.mjs e DKTransito.cpp): os mesmos modelos e fotos de carro.hlsl, sem mossa, vidro quebrado, fogo nem verniz, porque são centenas. U0 a U3 são os de carros_reais.py.
// Tinta = a cor de cada cópia; Estado = freio, quanto a luz da rua pega nele (longe da praça não há poste de verdade) e farol aceso
float parte = floor(U1.y + 0.5), k = U2.x; float3 l = float3(U0, U1.x), n = normalize(Face); float4 a = tA.Sample(tASampler, U3); float3 cor = a.rgb; float luz = dot(a.rgb, float3(0.3, 0.6, 0.1)), longe = Fundo * 0.01;
float fura = min(exp2(max(longe - 140, 0) * NevoaLonge * 0.55), 7); float miudo = saturate(1.3 - longe * 2 * ResolvedView.ClipToView[1][1] * ResolvedView.ViewSizeAndInvSize.w * 6); /* de longe a lâmpada do modelo é menor que um ponto da tela e piscaria: lá, quem brilha é só o halo de transito_luz.hlsl */ Brilho = 0; Aspereza = 0.5; Espelho = 0.5; Metal = 0; float rua = Estado.y;
if (parte < 0.5) // a lataria: o alfa da foto diz onde é tinta; ali o cinza 0,7 é tinta limpa
{
	cor = lerp(cor, max(Tinta, 0.02) * a.rgb / 0.448, a.a); Metal = 0.12 * a.a; Aspereza = lerp(0.55, 0.26, a.a); float po = smoothstep(0.75, 0.22, l.y) * 0.5; cor = lerp(cor, float3(0.10, 0.09, 0.08), po * 0.42); Aspereza = lerp(Aspereza, 0.7, po);
}
else if (parte < 1.5) { Aspereza = k < 0.5 ? 0.88 : 0.36; Metal = k < 0.5 ? 0 : 0.6; cor = k < 0.5 ? max(cor, 0.012) * 0.8 : cor; }
else if (parte < 2.5) { cor = 0.02; Aspereza = 0.9; }
else if (parte < 4.5) { float ceu = saturate(n.z * 0.6 + 0.5); cor = 0.010 + 0.014 * ceu; Aspereza = 0.06; Espelho = 0.7; Brilho = rua * lerp(float3(0.020, 0.012, 0.006), float3(0.010, 0.011, 0.014), ceu); } // o vidro escuro espelha um pouco da rua e do céu
else if (parte < 5.5) { Aspereza = 0.1; Brilho = float3(1, 0.90, 0.74) * Estado.z * (1.4 + 11 * luz * luz) * fura * miudo; }
else if (parte < 6.5) { Aspereza = 0.14; Brilho = float3(1, 0.035, 0.02) * Estado.z * (1.2 + 5 * Estado.x) * saturate(a.r * 1.6 + 0.15) * fura * miudo; }
else if (parte < 7.5) { float2 g = float2(l.x + l.z, l.y) * 9; cor = 0.01; Brilho = float3(1, 0.46, 0.06) * 1.6 * step(0.45, K.hh(floor(g))) * step(0.2, frac(g.y)) * Estado.z * miudo; } // o letreiro do ônibus
else { cor = 0; Aspereza = 1; Espelho = 0; } // a sombra debaixo do carro: o sol e a lua não fazem sombra tão longe, e sem ela o carro boia
if (parte < 4) Brilho += cor * float3(1, 0.60, 0.30) * rua * (0.10 + 0.34 * saturate(n.z * 0.7 + 0.3)) * (parte > 1.5 && parte < 2.5 ? 0 : 1); // os postes, que lá são só desenho
return cor;
