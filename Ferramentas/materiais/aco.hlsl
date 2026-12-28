// a lâmina do Boris: aço escovado, com riscos finos ao longo do fio e manchas onde ele é mais polido. Cor e Forca: o ki que a acende (DKLutador)
#define RISCO(u) (K.rn((u) * float2(9, 260)) * 0.6 + K.rn((u) * float2(23, 610) + 3.7) * 0.4)
float r = RISCO(UV), mancha = K.rn(UV * float2(6, 11) + 1.9) * 0.6 + K.rn(UV * float2(17, 29)) * 0.4;
Relevo = normalize(float3(0, (r - RISCO(UV + float2(0, 0.0012))) * 0.30, 1));
Aspereza = saturate(0.15 + 0.12 * r + 0.10 * mancha); Brilho = Cor.rgb * Forca;
#undef RISCO
return float3(0.74, 0.77, 0.83) * (0.90 + 0.10 * r) * (0.94 + 0.06 * mancha);
