// as árvores de reserva da Praça Sete, para quando falta o pacote: tufos com a foto de galhos de verdade. U0, U1.x = cor; U1.y = quanto o tufo está para fora da copa (o de dentro é escuro); U2 = lugar na foto. U1.y acima de 3: o tronco. Fica: some.hlsl
float4 f = tF.Sample(tFSampler, U2); float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face.xzy); float tom = K.rn(p.xz * 0.35) * 0.6 + K.rn(p.xz * 1.9 + p.y) * 0.4, fora = U1.y;
bool tronco = U1.y > 3; if (tronco) fora = 0; Mascara = (tronco ? 1 : f.a) * Fica; float3 cor = f.rgb * float3(U0, U1.x) * 3.0 * (0.7 + 0.6 * tom) * (0.25 + 0.85 * fora * fora);
if (tronco) cor = float3(U0, U1.x) * (0.6 + 0.8 * K.rn(float2(p.x + p.z, p.y * 0.3) * 9));
Normal = normalize(n + float3(K.rn(p.zy * 6) - 0.5, 0.0, K.rn(p.xy * 6 + 5) - 0.5) * 0.7).xzy;
Brilho = cor * float3(1, 0.68, 0.34) * (0.08 + 0.26 * exp(-abs(p.y - 9) / 5) * fora); // a luz dos postes, que ficam logo acima da copa, atravessa a folha
return saturate(cor);
