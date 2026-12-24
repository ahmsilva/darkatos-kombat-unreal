// O raio é um volume: para cada ponto da tela, quanto o olhar passa perto do eixo dele. ponto = na caixa, olho = câmera, os dois no espaço do raio, em metros
float3 ponto = float3(U0, U1.x), olho = float3(U1.y, U2); float t = U3.x, r = U3.y, a0 = U4.x, a1 = U4.y, alfa = U5.x, sem = U6.x; int sinais = round(U5.y); bool preto = (sinais & 1) != 0, cometa = (sinais & 2) != 0;
float casco = (sinais & 4) ? r * 5 + 0.2 : r * 6 + 0.22; float3 cor = Vc * Vc, quente = float3(U6.y, U7);
float3 rd = normalize(ponto - olho); float kk = dot(rd.xy, rd.xy), s = -dot(olho.xy, rd.xy) / max(kk, 1e-6), z = olho.z + s * rd.z;
if (s < 0 || z < a0 || z > a1) { z = clamp(s < 0 ? olho.z : z, a0, a1); s = max(0, dot(float3(0, 0, z) - olho, rd)); }
float3 qq = olho + rd * s - float3(0, 0, z); float d = length(qq); float3 ee = normalize(cross(rd, float3(0, 0, 1)) + 1e-5); float lado = dot(qq, ee), ang = atan2(dot(qq, cross(ee, rd)), lado) * 0.15915;
float noFundo = Fundo * s / max(length(ponto - olho), 1e-3), vale = saturate((FundoCena - noFundo) / 12 + 1); // tapado pelo que estiver na frente do eixo, não da caixa
