// geada que cresce na pele, na roupa e na espada de quem levou o sopro. Cobre, de 0 a 1: do peito para as pontas, cristal por cristal; ao derreter volta pelo mesmo caminho. Com PANO é a capa inteira, sem ele é uma camada por cima do corpo
// a textura fica presa ao corpo parado (Rep e RepFace), por isso não escorrega quando ele volta a se mexer. tF: vermelho = a hora de cada cristal, verde = altura, azul = grãos
#define TRI(q) (tF.Sample(tFSampler, (q).yz).rgb * w.x + tF.Sample(tFSampler, (q).xz).rgb * w.y + tF.Sample(tFSampler, (q).xy).rgb * w.z)
#ifdef PANO
float3 r = float3(UV.x * 1.1 - 0.55, 0, 1.5 - UV.y * 1.35), w = float3(0, 1, 0), n = normalize(Face); n *= sign(dot(n, Olhar) + 1e-4);
#else
float3 r = Rep * 0.01, w = pow(abs(normalize(RepFace)), 4), n = normalize(Face); w /= w.x + w.y + w.z;
#endif
float3 v = normalize(Olhar), q = r * 1.25, g = TRI(q), f = TRI(q * 2.7 + 0.41); float alto = g.g * 0.62 + f.g * 0.38;
float cresce = Cobre * 2 - saturate(length(r - float3(0, 0, 1.25)) / 1.2) * 0.6 - g.r * 0.4, cristal = K.sv(0, 0.12, cresce), manto = K.sv(0.25, 0.95, cresce);
float beira = pow(1 - saturate(dot(n, v)), 2.2), cobre = saturate(cristal * K.sv(0.2, 0.56, alto) * 0.78 + manto * (0.2 + 0.3 * f.b + 0.38 * beira + 0.18 * saturate(n.z)));
float3 cel = r * 150, id = floor(cel); float faz = saturate(1.6 - length(fwidth(cel))), sorte = K.hh(id.xy + id.z * 7.3), acende = pow(saturate(sin(sorte * 97 + dot(v, float3(13, 17, 11)) * (1 + sorte))), 24) * step(0.9, sorte) * faz; // grãos que piscam conforme o olhar
float3 cor = lerp(float3(0.42, 0.56, 0.66), float3(0.86, 0.92, 0.96), saturate(alto * 1.15 + 0.25 * f.b)); float fosco = lerp(0.62, 0.34, alto);
#ifdef PANO
Tecido.ler(tPn, tPnSampler, tPa, tPaSampler, tPg, tPgSampler, UV * float2(102.0, 147.0)); // embaixo do gelo, o mesmo pano de capa.hlsl
Relevo = normalize(float3(float2(Tecido.rel.x, -Tecido.rel.y) * (1 - 0.6 * cobre), 1)); Oclusao = lerp(Tecido.oc, 1, cobre); Espelho = lerp(0.22 * Tecido.oc, 0.5, cobre);
Aspereza = lerp(Tecido.asp, fosco, cobre); Brilho = float3(0.85, 0.95, 1) * acende * cobre * 1.4; cor = lerp(Tecido.noite() * (0.86 + 0.14 * (1.0 - UV.y * 0.4)), cor, cobre);
#else
float2 sobe = float2(dot(TRI(q + ddx(q)) - g, float3(0, 1, 0)), dot(TRI(q + ddy(q)) - g, float3(0, 1, 0))); // o relevo do cristal, tirado da altura dele
float3 P = WSDemote(Lugar) * 0.01, sx = ddx(P), sy = ddy(P), ax = cross(sy, n), ay = cross(n, sx); float d = dot(sx, ax);
Normal = normalize(max(abs(d), 1e-9) * n - sign(d) * (sobe.x * ax + sobe.y * ay) * 0.022); Aspereza = fosco; Alfa = cobre; Brilho = float3(0.85, 0.95, 1) * acende * 1.4;
#endif
#undef TRI
#undef PANO
return cor;
