// a pele viva do rosto do Raff, do Mario e do Roveda, por cima de rosto_cor.hlsl: rugas que seguem os músculos, sangue embaixo da pele e a luz que atravessa. É a do Marcão do Mal (pele_viva.hlsl), dentro do acabamento do corpo
// U1.x = quanto a luz atravessa ali (orelha e asa do nariz); U1.y = o quanto o lugar é fechado (animar/corpo/raff/16_luz.py). Franze, Ergue, Fecha, Nariz e Riso: os mesmos músculos que mexem a malha (DKLutador, Expressao). Antes dele vem rugas.hlsl
float vvFino = saturate(U1.x), vvFecha = saturate(U1.y), vvTela = max(length(ddx(Parameters.WorldPosition_CamRelative)), length(ddy(Parameters.WorldPosition_CamRelative)));
// as rugas foram medidas no Marcão: aqui o ponto do Raff vai para o mesmo lugar do rosto dele. Altura no Raff, altura no Marcão e quanto o rosto alarga: boca, base e asa do nariz, olho, sobrancelha, testa
#ifdef VIVO_MARIO
const float3 VVREGUA[6] = { float3(156.92, 155.4, 1.22), float3(159.2, 158.6, 1.25), float3(160.5, 159.8, 1.25), float3(163.78, 163.1, 1.11), float3(165.6, 165.0, 1.08), float3(169.5, 169.6, 1.05) }; const float vvMeio = -0.65; // as alturas da régua de animar/corpo/mario/13_rosto.py; o rosto dele fica um pouco para a direita
#elif defined(VIVO_ROVEDA)
const float3 VVREGUA[6] = { float3(158.15, 155.4, 1.30), float3(160.35, 158.6, 1.31), float3(161.3, 159.8, 1.29), float3(164.85, 163.1, 1.17), float3(166.5, 165.0, 1.14), float3(170.2, 169.6, 1.08) }; const float vvMeio = -0.1; // as da régua de animar/corpo/roveda/13_rosto.py
#else
const float vvMeio = 0;
const float3 VVREGUA[6] = { float3(156.33, 155.4, 1.41), float3(158.5, 158.6, 1.37), float3(159.5, 159.8, 1.33), float3(162.46, 163.1, 1.24), float3(163.94, 165.0, 1.20), float3(168.7, 169.6, 1.10) };
#endif
float2 vvP = float2(VVREGUA[0].z, VVREGUA[0].y + min(Antes.z - VVREGUA[0].x, 0));
[unroll] for (int vvI = 1; vvI < 6; vvI++) { float vvQ = saturate((Antes.z - VVREGUA[vvI - 1].x) / (VVREGUA[vvI].x - VVREGUA[vvI - 1].x)); if (vvQ > 0) vvP = lerp(VVREGUA[vvI - 1].zy, VVREGUA[vvI].zy, vvQ); }
vvP.x = (Antes.x - vvMeio) * vvP.x + 0.3;
float vvDobra = rosto > 0.01 ? Ruga.Quanto(vvP, Franze, Ergue, Fecha, Nariz, Riso) * 0.8 * rosto * (1 - 0.6 * rostoD.a) : 0; vvDobra *= 1 - K.sv(0.10, 0.30, vvTela);
float vvVinco = saturate(vvDobra / 0.042); Cor *= lerp(1, float3(0.80, 0.66, 0.62), vvVinco * 0.5); // no fundo da ruga a pele se aperta: mais escura e mais vermelha
Cor *= lerp(1, float3(1.05, 0.87, 0.82), vvFino * 0.6) * lerp(1, float3(1.04, 0.86, 0.83), saturate(max(Raiva * 0.5, Dor * 0.4)) * vvFino); // orelha e nariz, finos, são corados, e mais ainda com raiva
