// lutador fotografado à parte (DKPalco.cpp): o vazio vem com 1 na transparência. U1: brilho e transparência do desenho; Cinza: retrato apagado
float4 f=Foto.Sample(FotoSampler,U0.xy); float a=saturate(1-f.a); float3 c=f.rgb/max(a,.001); Alfa=a*U1.y; c=lerp(c,dot(c,float3(.2126,.7152,.0722)),Cinza); return c*U1.x;
