// Movimento da roupa do Mario (calca larga, casaco do uniforme e mangas) ao vento global da arena e a carga de Ki (Vertex Shader WPO). A capa nao passa por aqui: quem a sacode e DKManto.
// Antes: posicao em repouso (cm) -> polainas <36, calca 36..98, cinto 98..105, casaco 105..146, mangas |x| 18..44, gola 144..152, rosto/cabeca >150.
// Vento: vetor de fluxo de ar no mundo em m/s (DKVento::Vetor() + arrasto do movimento/voo); Vento.w: forca global; VentoF: intensidade de Ki/energia.
float z = Antes.z, ax = abs(Antes.x), r = length(Antes.xy);

// 1. Mascara anatomica de tecido: trava cabeca, maos, polainas e cinto
float semCabeca = 1.0 - smoothstep(143.0, 146.5, z);
float semMaos = 1.0 - smoothstep(38.0, 43.0, ax);
float semPes = smoothstep(33.0, 42.0, z);
float cinto = 1.0 - smoothstep(94.0, 98.5, z) * (1.0 - smoothstep(104.5, 109.0, z)) * (1.0 - smoothstep(24.0, 28.0, ax));
float casca = 0.66 + 0.34 * smoothstep(5.0, 13.0, r);

// Regioes da roupa: calca larga (a mais solta), casaco abotoado (abre do cinto para cima, preso nos ombros) e mangas
float saia = smoothstep(37.0, 52.0, z) * (1.0 - smoothstep(76.0, 97.0, z)) * (1.0 - smoothstep(33.0, 38.0, ax));
float calca = smoothstep(34.0, 44.0, z) * (1.0 - smoothstep(88.0, 98.0, z)) * 0.55 * (1.0 - smoothstep(33.0, 38.0, ax));
float botoes = 1.0 - 0.6 * smoothstep(4.0, 1.5, ax) * smoothstep(3.0, 6.0, Antes.y);
float camisa = smoothstep(103.5, 113.0, z) * (1.0 - smoothstep(130.0, 143.0, z)) * 0.80 * botoes * (1.0 - smoothstep(17.0, 22.0, ax));
float manga = smoothstep(17.0, 24.0, ax) * (1.0 - smoothstep(36.0, 42.0, ax)) * smoothstep(98.0, 103.0, z) * 0.62;
float gola = 0.0;

float corpoTecido = saturate((saia * 1.05 + calca + camisa + manga) * casca) * semMaos * semPes * cinto;
// debaixo da capa o uniforme nao ondula: o vento o empurrava alguns centimetros para fora e ele furava o pano. Costas e mangas ficam quietas; a calca, atras, mexe pela metade
float atras = 1.0 - smoothstep(-3.0, 3.0, Antes.y), tronco = 1.0 - smoothstep(19.0, 24.0, ax);
float coberto = max(atras * tronco * smoothstep(96.0, 106.0, z), smoothstep(15.0, 20.0, ax) * smoothstep(95.0, 100.0, z));
float peso = corpoTecido * semCabeca * (1.0 - 0.95 * coberto) * (1.0 - 0.5 * atras * (1.0 - smoothstep(92.0, 104.0, z)));
// e no alto das costas, que a capa nunca descobre, o uniforme se recolhe um centimetro
float recolhe = atras * tronco * smoothstep(114.0, 122.0, z) * (1.0 - smoothstep(138.0, 143.0, z));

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
return desloc * peso - n * recolhe * 1.1 + float3(0.0, 0.0, 0.0) * (Boca + Raiva);
