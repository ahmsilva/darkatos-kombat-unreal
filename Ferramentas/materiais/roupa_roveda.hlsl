// As abas do casaco do Roveda ao vento da arena e da carga de Ki (Vertex Shader WPO). A armadura, as mangas e a calça ficam quietas; a capa não passa por aqui: quem a sacode é DKCapa.
// Antes: posição em repouso (cm). As abas caem pelos lados das coxas, de 90 a 48 cm do chão, por fora das pernas. Vento: o ar no mundo em m/s; VentoF: a força do Ki.
float z = Antes.z, ax = abs(Antes.x), fora = lerp(21.0, 18.2, saturate((z - 50.0) / 38.0));
float peso = smoothstep(fora, fora + 2.6, ax) * (1.0 - smoothstep(60.0, 90.0, z)) * smoothstep(46.0, 53.0, z) * (1.0 - smoothstep(28.0, 31.0, ax)); // presa na cintura, solta na barra; a mão passa longe
float3 posW = WSDemote(Lugar), vAr = Vento.xyz, n = normalize(Face + float3(0.0, 0.0, 1e-4));
float vel = length(vAr), forte = smoothstep(0.0, 1.0, saturate(vel / 6.5)), ki = smoothstep(0.14, 0.92, saturate(VentoF * 0.62));
float3 dir = vel > 0.005 ? vAr / vel : float3(0.878, 0.479, 0.0);
float fase = dot(posW, dir) * 0.03 - T * (2.2 + forte * 3.0), onda = sin(fase + z * 0.07) * 0.65 + sin(fase * 1.9 + z * 0.11 + Antes.y * 0.09) * 0.35;
float bate = sin(z * 0.22 - T * (15.0 + ki * 12.0) + Antes.y * 0.25);
float3 desloc = dir * forte * (2.6 + 1.1 * onda) + n * (forte * 0.9 * onda + ki * 1.3 * bate) + float3(0.0, 0.0, 2.2 * ki);
desloc -= n * min(dot(desloc, n), 0.0) * 0.8; // para dentro quase não vai: ali está a perna
float mede = length(desloc), limite = lerp(4.0, 5.5, ki); if (mede > limite) desloc *= limite / mede;
return desloc * peso + float3(0.0, 0.0, 0.0) * (Boca + Raiva);
