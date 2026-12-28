// Rabo animado em tempo real da Transformacao Bestial do Marcao Orelha (M_Orelha2 WPO)
// Antes: PreSkinnedPosition em cm (Z = altura, Y = profundidade, X = lateral)
// T: tempo em segundos; VentoF: intensidade de luta/ki (0..2.2)
float hMask = smoothstep(42.0, 56.0, Antes.z) * (1.0 - smoothstep(92.0, 106.0, Antes.z));
// Detecta os vertices do rabo que se estendem para tras/lado atras do quadril
float distAtras = max(0.0, abs(Antes.y) - 12.0);
float distLado  = max(0.0, abs(Antes.x) - 18.0);
float raboDist  = max(distAtras, distLado);
float raboMask  = hMask * saturate(raboDist / 16.0);
float flex      = raboMask * raboMask;

float freq = 5.2 + VentoF * 4.5;
float amp  = 7.5 + VentoF * 5.0;
float fase = T * freq - raboDist * 0.08;

// Abano principal esquerda/direita + balanco vertical vivo
float abanoX = sin(fase) * amp * flex;
float abanoY = cos(fase * 0.5) * (amp * 0.35) * flex;
float abanoZ = sin(fase * 2.0) * (amp * 0.28) * flex;

return float3(abanoX, abanoY, abanoZ);
