// a pele do rosto do Marcão do Mal (M_Rosto_Lee, M_Rosto_Lee6 e M_Rosto_Lee8), sobre a malha de animar/corpo/lee/13_rosto.py. Antes dela vêm comum.hlsl e rugas.hlsl
// U1.x = quanto a luz atravessa ali (orelha e asa do nariz); U1.y = o quanto está aberto para a luz; Antes = o ponto em repouso, em cm; Rubra = 1 no oitavo portão; Tinge = 1 nos dois portões; Mede = quantos cm de rosto a foto inteira cobre
float3 Cor = lerp(Foto, lerp(dot(Foto, float3(0.30, 0.59, 0.11)).xxx, Foto, 0.72), Tinge), Nm = Parameters.TangentToWorld[2], Vm = Parameters.CameraVector, Lm = View.DirectionalLightDirection.xyz;
float frente = K.sv(1.5, 4.5, Antes.y), perto = 1 - K.sv(300, 900, Fundo), fino = saturate(U1.x), aberto = saturate(U1.y);
// a foto dos portões é um vermelho quase puro: qualquer luz de outra cor a mancha. Com um pouco de cinza ela volta a ser pele, corada (Tinge)
// a foto traz a raiz do cabelo e a sobrancelha pintadas; ali não é pele lisa
float pelo = 1 - K.sv(0.025, 0.10, Cor.r), meio = Antes.x - 0.3, largo = K.rn(Antes.xz * 0.55 + Antes.y * 0.4) * 0.6 + K.rn(Antes.xz * 1.6 - Antes.y + 7.7) * 0.4;
float labio = K.sv(1.15, 0.75, length(float2(meio / 3.9, (Antes.z - 155.35) / 1.45))) * frente, oleo = saturate(K.sv(163.5, 166.5, Antes.z) * K.sv(4.5, 1.5, abs(meio)) + K.sv(1.7, 0.6, abs(meio)) * K.sv(157.8, 159, Antes.z)) * frente; // a testa e o nariz brilham mais
// o sangue embaixo da pele: sobe com a raiva e com a dor, primeiro no nariz, nas maçãs e nas orelhas
float corado = saturate(max(Raiva * 0.55, Dor * 0.45) + 0.35 * Dano) * (0.45 + 0.55 * max(fino, K.sv(2.8, 0.6, length(float2(abs(meio) - 4.2, Antes.z - 159.6))) * frente)) * (1 - pelo);
Cor *= lerp(1, lerp(float3(0.975, 1.02, 1.02), float3(1.035, 0.975, 0.96), largo), 1 - 0.5 * Tinge); Cor *= lerp(1, float3(1.05, 0.80, 0.77), corado * (1 - 0.7 * Tinge)); Cor *= lerp(1, float3(1.05, 0.88, 0.83), fino * 0.6);
// rugas: afundam, escurecem no fundo e ficam mais vermelhas, porque ali a pele se aperta
float dobra = frente > 0.01 ? Ruga.Quanto(Antes.xz, Raiva, Ergue, Fecha, Nariz, Riso) * frente * (1 - labio) : 0, cmTela = max(length(ddx(Parameters.WorldPosition_CamRelative)), length(ddy(Parameters.WorldPosition_CamRelative)));
dobra *= 1 - K.sv(0.10, 0.30, cmTela); float vinco = saturate(dobra / 0.05); Cor *= lerp(1, float3(0.80, 0.66, 0.62), vinco * 0.55);
// a luta: roxo que incha, corte que abre e escorre, fuligem
float sg = 0, roxo = 0, grosso = 0;
if (Dano > 0.05 && Antes.y > 0)
{
	const float4 CORTE[4] = { float4(-6.0, 165.9, -4.7, 166.5), float4(4.6, 160.3, 6.0, 159.5), float4(3.3, 155.5, 3.9, 154.9), float4(-0.4, 161.6, 0.7, 161.2) }; const float HORA[4] = { 0.36, 0.55, 0.70, 0.84 }; float borda = (K.rn(Antes.xz * 5.5) - 0.5) * 0.16;
	[unroll] for (int c = 0; c < 4; c++)
	{
		float idade = K.sv(HORA[c] - 0.08 * Corte, HORA[c] + 0.30, Dano); float2 a = CORTE[c].xy, ab = CORTE[c].zw - a, q = Antes.xz - a; float ao = saturate(dot(q, ab) / dot(ab, ab)), d = length(q - ab * ao) + borda * 0.6;
		float corte = K.sv(0.13, 0.05, d) * step(0.001, idade), volta = K.sv(0.26 + 0.34 * idade, 0.12, d) * idade;
		float2 pinga = a + ab * 0.6; float desce = pinga.y - Antes.z, fio = K.sv(0.05, -0.05, abs(Antes.x - pinga.x - (K.rn(float2(desce * 0.9, c * 7.7)) - K.rn(float2(0, c * 7.7))) * 0.8) - lerp(0.05, 0.17, K.rn(float2(desce * 1.7, c * 3.1 + 4)))) * K.sv(-0.2, 0.1, desce) * K.sv(2.3 * idade + 0.1, 1.6 * idade, desce) * idade;
		sg = max(sg, max(volta * 0.85, max(corte, fio))); grosso = max(grosso, max(corte, fio * 0.7));
	}
	roxo = K.sv(0.45, 0.95, Dano) * (K.sv(2.3, 0.7, length(float2((Antes.x + 4.3) / 1.25, Antes.z - 161.9))) + 0.7 * K.sv(2.0, 0.6, length(float2(Antes.x - 5.2, Antes.z - 157.9)))) * (0.6 + 0.5 * largo) * (1 - sg) * frente;
}
Cor = lerp(Cor, Cor * float3(0.62, 0.42, 0.55), saturate(roxo) * 0.75);
Cor = lerp(Cor, lerp(Cor * float3(0.62, 0.10, 0.085), float3(0.105, 0.006, 0.005), 0.3 + 0.7 * grosso), sg * 0.94);
float fuligem = Queimado * K.sv(0.42, 0.75, largo) * 0.6; Cor = lerp(Cor, float3(0.020, 0.016, 0.014), fuligem);
// relevo: a foto, os poros de perto e as rugas, que são conta e não imagem
float rente = 1 - K.sv(45, 130, Fundo); float3 poro = tP.Sample(tPSampler, U0 * Mede / 3.0).rgb, miudo = tP.Sample(tPSampler, U0.yx * Mede / 1.3 + 0.37).rgb; /* de muito perto o relevo da foto vira escama: ele baixa e entra um poro mais fino */ float liso = (1 - labio * 0.8) * (1 - pelo) * (1 - 0.7 * sg);
float3 Rx = ddx(Parameters.WorldPosition_CamRelative), Ry = ddy(Parameters.WorldPosition_CamRelative), Ra = cross(Ry, Nm), Rb = cross(Nm, Rx); float gr = dot(Rx, Ra), alto = -dobra + grosso * 0.014 * perto; gr = (gr < 0 ? -1 : 1) * max(abs(gr), 1e-9);
float3 puxa = (Ra * ddx(alto) + Rb * ddy(alto)) / gr; puxa *= min(1, 0.9 / max(length(puxa), 1e-4)); float3 nr = TransformWorldVectorToTangent(Parameters.TangentToWorld, normalize(Nm - puxa));
Relevo = normalize(float3(Nb.xy * lerp(1.0, 0.60, perto) + (poro.xy * 2 - 1) * 0.40 * liso * perto + (miudo.xy * 2 - 1) * 0.22 * liso * rente + nr.xy, max(Nb.z, 0.3) * max(nr.z, 0.35)));
float fresta = lerp(1, poro.b, 0.36 * liso * perto);
Oclusao = saturate(Orm.r * lerp(0.30, 1, aberto) * lerp(1, 0.72, vinco) * lerp(1, fresta, 0.8));
// a pele tem dois brilhos (o perfil cuida disso); aqui vai o quanto cada lugar é liso. O suor vem com a surra, menos no oitavo portão, em que ele ferve
float suor = K.sv(0.10, 0.70, Dano) * (1 - Rubra * 0.7) * (1 - sg);
Aspereza = Orm.g * 0.74 - 0.075 * oleo - 0.14 * labio + (0.5 - poro.b) * 0.14 * liso * perto + (largo - 0.5) * 0.10 - 0.16 * suor * (0.7 + 0.6 * largo);
Aspereza = clamp(lerp(lerp(lerp(Aspereza, 0.78, pelo), 0.27, sg), 0.92, fuligem), 0.22, 0.95); Espelho = 0.47 * lerp(0.45, 1, aberto) * fresta * lerp(1, 0.7, vinco);
Passa = 0.94 * (1 - 0.6 * sg) * (1 - 0.5 * pelo) * (1 - fuligem);
// a luz que atravessa: com o sol por trás, a orelha e a asa do nariz acendem em vermelho. O mapa de sombra virtual do Unreal não mede a espessura para este tipo de pele, então quem mede é a malha (U1.x, por raios, em 2_reduz.py)
float tras = saturate(0.35 - 0.65 * dot(Nm, Lm)), contra = pow(saturate(-dot(Vm, Lm)), 3);
Brilho = View.DirectionalLightColor.rgb * Cor * float3(1.0, 0.34, 0.20) * fino * fino * (1 - pelo) * (1 - sg) * tras * (0.10 + 0.55 * contra);
return Cor * lerp(1, fresta, 0.4);
