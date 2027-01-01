// o cartaz de um lutador na tela de carregamento: foto comum, com transparência. U1: brilho e transparência do desenho
float4 f=Foto.Sample(FotoSampler,U0.xy); Alfa=f.a*U1.y; return f.rgb*U1.x;
