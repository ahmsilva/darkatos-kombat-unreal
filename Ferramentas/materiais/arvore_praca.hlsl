// as árvores do pacote na Praça Sete (Ferramentas/arena/arvore.mjs). U0 = o lugar na foto. U1.x < 0: casca, e U1.y = quanto está à sombra da copa; senão folha: U1.x = quanto está para fora da copa e U1.y = o tom dela. Tom.x = o tom desta árvore
float3 p = WSDemote(Lugar).xzy * 0.01, n = normalize(Face), cor; Mascara = Fica; Passa = 0;
if (U1.x < 0)
{
	float3 t = tN.Sample(tNSampler, U0).xyz * 2 - 1; t.z = sqrt(saturate(1 - dot(t.xy, t.xy))); n = normalize(mul(t, (float3x3)Parameters.TangentToWorld));
	cor = tC.Sample(tCSampler, U0).rgb * 0.8 * lerp(1, 0.45, saturate(U1.y)); Aspereza = 0.92; Brilho = cor * float3(1, 0.68, 0.34) * 0.03;
}
else
{
	float fora = saturate(U1.x), tom = U1.y * 0.6 + Tom.x * 0.4; cor = tF.Sample(tFSampler, U0).rgb * lerp(float3(0.52, 0.60, 0.46), float3(0.74, 0.66, 0.46), tom) * (0.25 + 0.85 * fora);
	Aspereza = 0.72; Passa = cor * 0.6; Brilho = cor * float3(1, 0.68, 0.34) * (0.03 + 0.20 * exp(-abs(p.y - 8.5) / 4) * fora); // a luz dos postes, que ficam dentro da copa, atravessa a folha
}
Normal = n;
return saturate(cor);
