// Movimento realista e suave da roupa do Boris (casaco/saia, tunica/camisa, calca, mangas e gola) ao vento global da arena (N/S/L/O) e carga de Ki (Vertex Shader WPO).
// Antes: posicao em repouso (cm) -> botas <26, calca 26..52, saia 44..98, faixa 95..112, camisa/mangas 106..146, gola alta 142..158, rosto/cabeca >156.
// Vento: vetor de fluxo de ar no mundo em m/s (DKVento::Vetor() girando N/S/L/O + arrasto do movimento/voo); Vento.w: forca global; VentoF: intensidade de Ki/energia.
float z = Antes.z, ax = abs(Antes.x), r = length(Antes.xy);

// 1. Mascara anatomica de tecido: trava 100% rosto/olhos/cabeca (Z > 148), pescoco/peito nu, maos/antebracos e botas
float semCabeca = 1.0 - smoothstep(146.5, 148.0, z);
float semMaos = 1.0 - smoothstep(27.5, 32.5, ax);
float semPes = smoothstep(22.0, 30.0, z);
float semPelePeito = 1.0 - (1.0 - smoothstep(3.5, 6.2, ax)) * smoothstep(2.0, 5.5, Antes.y) * smoothstep(120.0, 130.0, z);
float semBracoBaixo = 1.0 - smoothstep(21.5, 26.0, ax) * (1.0 - smoothstep(112.0, 122.0, z));
float casca = 0.58 + 0.42 * smoothstep(5.0, 12.5, r);

// Regioes da roupa: saia/casaco, calca, camisa/tunica + mangas curtas e gola da camisa (Z ~ 132-147, logo abaixo do rosto/queixo)
float saia = smoothstep(42.0, 58.0, z) * (1.0 - smoothstep(78.0, 102.0, z));
float calca = smoothstep(26.0, 38.0, z) * (1.0 - smoothstep(46.0, 58.0, z)) * 0.48;
float camisa = smoothstep(104.0, 115.0, z) * (1.0 - smoothstep(138.0, 147.0, z)) * 0.88 * semPelePeito * semBracoBaixo;
float manga = smoothstep(114.0, 124.0, z) * (1.0 - smoothstep(132.0, 142.0, z)) * smoothstep(15.0, 21.0, ax) * (1.0 - smoothstep(26.5, 30.0, ax)) * 0.55;

float foraPescoco = smoothstep(6.2, 8.5, r);
float ladoOuTras = saturate(smoothstep(4.8, 7.4, ax) + smoothstep(2.5, -2.0, Antes.y));
float gola = smoothstep(131.0, 135.5, z) * (1.0 - smoothstep(145.5, 148.0, z)) * foraPescoco * ladoOuTras;

float corpoTecido = saturate((saia * 1.02 + calca + camisa + manga) * casca) * semMaos * semPes;
float peso = saturate(max(corpoTecido, gola)) * semCabeca;

// 2. Direcao N/S/L/O do vento global (m/s) e curvas de resposta para brisa, rajadas e carga de Ki
float3 posW = WSDemote(Lugar);
float3 vAr = Vento.xyz;
float vel = length(vAr);
float3 dir = vel > 0.005 ? vAr / vel : float3(0.878, 0.479, 0.0);
float2 vH = vAr.xy;
float velH = length(vH);
float3 dirH = velH > 0.005 ? float3(vH / velH, 0.0) : float3(0.878, 0.479, 0.0);
float3 dirLat = float3(-dirH.y, dirH.x, 0.0);

float vNorm = saturate(vel / 7.5);                            // escala real m/s (brisa ~1.4..3, rajada ~5..7, tempestade ~9)
float vSuave = smoothstep(0.0, 1.0, saturate(vel / 5.5));     // curva S suave da brisa ao vento forte
float rajada = smoothstep(0.32, 1.0, vNorm);                  // resposta extra em rajadas fortes / tempestade / voo
float energia = saturate(VentoF * 0.62);                      // 0 = repouso, ~0.55 = aura/poder, 1.0 = carga de Ki forte
float kiCurva = smoothstep(0.14, 0.92, energia);              // curva S de entrada da energia
float kiBrusco = kiCurva * kiCurva;                           // resposta quadratica: calmo no vento, brusco no Ki

// 3. Ondas viajando na direcao exata N/S/L/O do vento global (sincronizadas com o capim e a capa) + estilo Jump Force
float freqBase = 2.0 + vSuave * 2.1 + rajada * 1.6;
float faseSuave = dot(posW, dirH) * 0.028 - T * freqBase;
float ondaSuave = sin(faseSuave + Antes.x * 0.085 + z * 0.042);
float ondaSec = sin(faseSuave * 1.72 - dot(posW, dirLat) * 0.042 + z * 0.068) * 0.44;
float tremor = sin(faseSuave * 3.1 + z * 0.14 - T * 4.2) * 0.22 * rajada;
float ondaTotal = ondaSuave * 0.62 + ondaSec * 0.38 + tremor;

// Energia de Ki de baixo para cima (+Z): mais rapida, brusca e com tremor intenso na gola da camisa
float faseKi = z * 0.24 - T * (17.5 + kiCurva * 16.5);
float chicote = sin(faseKi + Antes.x * 0.32 + posW.x * 0.07) * 0.68
              + sin(faseKi * 2.15 - Antes.y * 0.42 + T * 9.5) * 0.52
              + sin(faseKi * 3.35 + Antes.x * 0.55 - T * 14.0) * (0.28 + 0.30 * gola);
float rajadaKi = 0.68 + 0.32 * sin(T * 26.0 + z * 0.26);

float3 n = normalize(Face + float3(0.0, 0.0, 1e-4));

// Empurrao direcional claro acompanhando N/S/L/O (mais forte a sotavento) + ondulacao organica do tecido
float sotavento = 0.68 + 0.32 * saturate(dot(n, dir) * 0.5 + 0.5);
float fatorPeca = 0.45 + 0.85 * saia + 0.42 * camisa + 0.35 * calca + 0.42 * gola;
float ampVento = (vSuave * 1.06 + rajada * 0.94) * (0.55 + 0.55 * saia + 0.32 * camisa + 0.28 * calca + 0.32 * gola);
float empurrao = (vSuave * 1.69 + rajada * 1.50) * fatorPeca * sotavento;
float3 movVento = dir * (empurrao + ondaTotal * ampVento * 0.58)
                + dirLat * (ondaSec * ampVento * 0.26)
                + n * (ondaTotal * ampVento * 0.48);

// Deslocamento rapido e brusco ao carregar o Ki (corrente ascendente de baixo para cima + chicoteio forte, incluindo a gola)
float boostGola = 1.0 + 0.35 * gola;
float ampKi = kiCurva * (1.55 + 2.15 * kiBrusco) * rajadaKi * boostGola;
float3 sobeAr = float3(0.0, 0.0, kiCurva * (1.25 + 2.05 * kiBrusco) * (0.45 + 0.65 * saturate(saia + camisa + gola * 1.15)) * (0.72 + 0.38 * sin(faseKi + Antes.x * 0.25)));
float3 movKi = (dir * (0.50 * chicote) + dirLat * (0.35 * chicote) + n * (1.05 * chicote)) * ampKi + sobeAr;

float3 desloc = movVento + movKi;

// Limite dinamico em cm: expressivo na brisa (~3.0 cm), bem legivel em rajadas (~5.2 cm), brusco e dramatico no Ki (~6.4 cm)
float limite = lerp(lerp(3.0, 5.2, rajada), 6.4, kiCurva);
float mag = length(desloc);
if (mag > limite) desloc *= limite / mag;
float mBoca = smoothstep(150.2, 151.8, z) * (1.0 - smoothstep(153.6, 154.8, z)) * smoothstep(4.8, 6.4, Antes.y) * (1.0 - smoothstep(2.6, 4.5, ax));
float mRaiva = smoothstep(160.2, 161.0, z) * (1.0 - smoothstep(162.0, 162.8, z)) * smoothstep(6.0, 7.2, Antes.y) * (1.0 - smoothstep(1.2, 3.0, ax));
return desloc * peso + float3(0.0, 0.0, -1.3 * saturate(Boca) * mBoca - 0.35 * saturate(Raiva) * mRaiva);
