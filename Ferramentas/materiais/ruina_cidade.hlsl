// Os quarteirões em volta da Praça Sete depois do meteoro do Tengai Shinsei (ADKArena::Arrasar): o mesmo modelo de sempre, que desaba quando a onda chega nele e vira um mar de laje, tijolo e pó, com fogo nas frestas.
// Onda = o lugar da queda (x, y do Unreal) e até onde a onda já foi, em metros. A altura do que sobra é a de Partida::escombro, em Regras/Regras.h: mudou uma, mude a outra
float3 pe = WSDemote(Solto) * 0.01; float anda = Onda.z - length(pe.xy - Onda.xy), cel = K.hh(floor(pe.xy / 15.0) + 3), vai = saturate((anda - 14 * cel) / 78.0), z = max(pe.z, 0), sobra = 0.07 * z + 2.2 * (1 - exp(-z / 4.0)); vai = vai * vai * (1.6 - 0.6 * vai); // cada pedaço de quarteirão cede na sua hora, primeiro devagar e depois de uma vez
#if !DESENHA
float torto = (K.rn(pe.xy * 0.13) - 0.5) * 2, miudo = (K.rn(pe.xy * 0.55 + 7) - 0.5) * 2; float cai = lerp(z, max(sobra + min(sobra, 2.5) * (0.30 * torto + 0.22 * miudo) * step(0.6, z), 0), vai), treme = saturate(anda / 12 + 0.6) * (1 - vai) * saturate(z / 12);
Vai = float3((float2(K.rn(pe.yz * 0.10) - 0.5, K.rn(pe.xz * 0.10 + 5) - 0.5) * 5.0 * sin(vai * 3.14159) + (float2(torto, miudo) * 1.6 * vai) + 0.10 * treme * sin(anda * 9 + pe.xy)) * saturate(z / 6), cai - z) * 100;
#else
float3 p = WSDemote(Lugar).xzy * 0.01, n0 = normalize(cross(ddy(p), ddx(p))); n0 *= dot(n0, Olhar.xzy) < 0 ? -1 : 1; float3 n = normalize(lerp(normalize(Face.xzy), n0, saturate(vai * 3))); float longe = K.sv(60, 220, Fundo * 0.01), caido = saturate(vai * 2.5);
bool deitado = n.y > 0.45 || caido > 0.9; Co.plano(p, deitado ? float3(0, 1, 0) : n);
float3 c, c2, t; float4 r, r2, rt; Co.foto(tQ, tQn, tCSampler, 0.55, 0, c, r); Co.foto(tC, tCn, tCSampler, 0.23, 0.3, c2, r2); Co.foto(tT, tTn, tCSampler, 0.6, 0.1, t, rt); float2 g = Co.u; float a = K.rn(g * 0.8), b = K.rn(g * 2.1 + 7), laje = K.sv(0.56, 0.62, a), barro = K.sv(0.62, 0.70, b) * (1 - laje), grande = K.rn(pe.xy * 0.045);
float3 entulho = lerp(lerp(c * float3(0.25, 0.24, 0.225), c2 * 0.27, laje), t * float3(0.30, 0.115, 0.065), barro) * (0.45 + 0.75 * K.rn(g * 5.3)) * (0.4 + 0.6 * r.w) * (0.55 + 0.75 * grande), inteiro = float3(U0, U1.x) * c2 * (0.35 + 0.5 * r2.w), cor = lerp(inteiro, entulho, caido);
cor *= lerp(1, 0.22, K.sv(0.52, 0.72, K.rn(pe.xy * 0.07 + 20)) * caido); // manchas de queimado
float2 m = lerp(lerp(r.xy * 1.5, r2.xy, laje), rt.xy * 1.2, barro) * (1 - 0.6 * longe); Normal = normalize(n + Co.tg * m.x + Co.bt * m.y); Aspereza = 0.95; Oclusao = 0.35 + 0.65 * r.w;
// janelas: acesas até a onda chegar, e escuras dali em diante; e a brasa viva, que respira nas frestas do entulho
float tipo = floor(U1.y + 0.01), qual = saturate((U1.y - tipo) / 0.9); float acesa = tipo == 3 || tipo == 2 ? saturate(1 - (anda + 25) / 20) : 0; if (tipo == 1 || tipo == 3) cor = lerp(cor * 0.15, cor, caido);
float arde = K.sv(0.50, 0.74, K.rn(pe.xy * 0.085 + 40) * 0.75 + K.rn(pe.xy * 0.33) * 0.25) * caido, fresta = K.sv(0.55, 0.86, K.rn(g * 1.9 + float2(0, T * 0.10)) * 0.6 + K.rn(g * 5.3 - float2(0, T * 0.35)) * 0.4);
Brilho = cor * Co.rua(p.y) * 0.05 + (qual > 0.62 ? float3(0.78, 0.90, 1) : float3(1, 0.70, 0.38)) * acesa * 0.45 * (0.4 + frac(qual * 7.31)) + lerp(float3(1, 0.13, 0.015), float3(1, 0.42, 0.09), fresta) * arde * fresta * (2.4 + 0.9 * sin(T * 2.3 + grande * 30)) * (1 + longe);
Normal = Normal.xzy; return cor;
#endif
return 0;
